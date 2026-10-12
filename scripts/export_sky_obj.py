#!/usr/bin/env python3
"""Code-traced 2D sky panels, plus an explicitly approximate cylindrical adapter."""
import argparse
import hashlib
import json
import math
from pathlib import Path
import struct

from PIL import Image
from unicorn import UC_HOOK_CODE
from unicorn import mips_const as regs

from track_scene_runtime import RetailScene
from validate_vehicle_asset_layout import read_assets
from extract_preload_textures import decode_ci4


def capture(rom, descriptor, mode, yaw=0, pitch=0, roll=0):
    rt=RetailScene(rom)
    assets=read_assets(rom)
    owner=assets[descriptor['owner_asset']]
    rt.write(owner['dram_dest'],rom[owner['rom_start']:owner['rom_end']])
    draws=[]
    def hook(uc,address,size,user):
        if address==0x8004DFE8:
            asset=assets[rt.reg(4)]
            rt.write(asset['dram_dest'],rom[asset['rom_start']:asset['rom_end']])
            uc.reg_write(regs.UC_MIPS_REG_PC,rt.reg(31))
        elif address==0x80015160:
            ptr=rt.reg(4)
            raw=bytes(uc.mem_read(ptr&0x1FFFFFFF,60))
            draws.append(dict(address=ptr,words=list(struct.unpack('>15I',raw))))
            uc.reg_write(regs.UC_MIPS_REG_PC,rt.reg(31))
    handle=rt.mu.hook_add(UC_HOOK_CODE,hook)
    try:
        rt.call(0x800175C0,descriptor['selector_index'])
        rt.put(0x8006D0A0,0)
        rt.put(0x80094A70,pitch,yaw,roll)
        rt.write(0x801033F0,struct.pack('>f',0))
        rt.call(0x8001775C,mode)
    finally:
        rt.mu.hook_del(handle)
    panels=[]
    for draw in draws:
        w=draw['words']
        if draw['address']==0x80101D10:
            draw['role']='solid_fill'
            continue
        index=(draw['address']-0x80101B30)//60
        assert 0<=index<8
        pal=(w[1]-descriptor['primary_ram'])//32
        assert pal==index%2
        offset=w[14]-descriptor['secondary_ram']
        assert offset>=0 and offset%128==0
        # Execute the real quad consumer's UV conversion with a visible copy
        # of the quad. Coordinates alone change to bypass offscreen rejection.
        fixture=list(w)
        fixture[2:10]=[0,0,256,0,256,256,0,256]
        rt.put(rt.object,*fixture)
        rt.reg(4,rt.object);rt.reg(29,rt.stack)
        reached=[]
        def stop(uc,address,size,user):
            if address==0x800153C8:
                reached.append(True);uc.emu_stop()
        handle=rt.mu.hook_add(UC_HOOK_CODE,stop)
        try:
            rt.mu.emu_start(0x80015160,rt.stop,count=2000)
        finally:
            rt.mu.hook_del(handle)
        assert reached
        stack=rt.reg(29)
        uvwords=struct.unpack('>8i',bytes(rt.mu.mem_read((stack+0x18)&0x1FFFFFFF,32)))
        uv=list(zip(uvwords[:4],uvwords[4:]))
        xy=[list(struct.unpack('>2i',struct.pack('>2I',*w[2+i*2:4+i*2]))) for i in range(4)]
        panels.append(dict(record_index=index,palette=pal,image_offset=offset,
                           source_row=offset//128,uv=uv,screen_xy=xy,raw_words=w))
    assert len(panels)==8
    return dict(mode=mode,yaw=yaw,pitch=pitch,roll=roll,draws=draws,panels=panels)


def write_obj(path, panels, regions, width, height, layout, material):
    with path.open('w') as f:
        f.write('# Sky is a 2D background; this is an offline representation.\n'
                f'# Layout: {layout}\nmtllib {path.with_suffix(".mtl").name}\n'
                f'usemtl {material}\ns off\n')
        count=0
        for i,panel in enumerate(panels):
            region=regions[(panel['palette'],panel['source_row'])]
            x0,y0,w,h=region['rectangle']
            uv=panel['uv']
            f.write(f'o panel_{i:02d}\n')
            if layout=='screen_snapshot':
                coords=[(x-256,200-y,0) for x,y in panel['screen_xy']]
                segments=1
            elif layout=='flat_panorama':
                column=i//2;band=i%2
                coords=[(column*256,-band*256,0),((column+1)*256,-band*256,0),
                        ((column+1)*256,-(band+1)*256,0),(column*256,-(band+1)*256,0)]
                segments=1
            else:
                # Viewer adapter only. Radius/height are chosen, not ROM geometry.
                segments=32
            for seg in range(segments):
                if layout=='cylinder_adapter':
                    a,b=seg/segments,(seg+1)/segments
                    angles=[(i//2+a)*2*math.pi/3,(i//2+b)*2*math.pi/3]
                    top,bottom=(1000,0) if i%2==0 else (0,-1000)
                    coords=[(1000*math.sin(angles[0]),top,-1000*math.cos(angles[0])),
                            (1000*math.sin(angles[1]),top,-1000*math.cos(angles[1])),
                            (1000*math.sin(angles[1]),bottom,-1000*math.cos(angles[1])),
                            (1000*math.sin(angles[0]),bottom,-1000*math.cos(angles[0]))]
                    samples=[(uv[0][0]+(uv[1][0]-uv[0][0])*a,uv[0][1]),
                             (uv[0][0]+(uv[1][0]-uv[0][0])*b,uv[1][1]),
                             (uv[3][0]+(uv[2][0]-uv[3][0])*b,uv[2][1]),
                             (uv[3][0]+(uv[2][0]-uv[3][0])*a,uv[3][1])]
                else:
                    samples=uv
                for x,y,z in coords:f.write(f'v {x:.17g} {y:.17g} {z:.17g}\n')
                for s,t in samples:
                    f.write(f'vt {(x0+s+.5)/width:.17g} {1-(y0+t+.5)/height:.17g}\n')
                for tri in ((0,2,1),(0,3,2)):
                    f.write('f '+' '.join(f'{count+j+1}/{count+j+1}' for j in tri)+'\n')
                count+=4
    path.with_suffix('.mtl').write_text(f'newmtl {material}\nKa 1 1 1\nKd 1 1 1\nKs 0 0 0\n'
                                       'illum 0\nmap_Kd sky_atlas.png\n')


def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--rom',type=Path,default=Path('baseroms/offroad.us.z64'))
    p.add_argument('--preloads',type=Path,default=Path('assets/preload_textures'))
    p.add_argument('--output',type=Path,default=Path('assets/sky_obj_export'))
    args=p.parse_args()
    rom=args.rom.read_bytes()
    source=json.loads((args.preloads/'manifest.json').read_text())
    digest=hashlib.sha256(rom).hexdigest()
    assert source['rom_sha256']==digest
    args.output.mkdir(parents=True,exist_ok=False)
    results=[]
    for desc in source['descriptors']:
        slot=desc['selector_index']
        mode=1 if slot==12 else 0
        snapshots=[capture(rom,desc,mode,yaw=y) for y in (0,0x40000000,0x80000000,0xC0000000)]
        snapshots.append(capture(rom,desc,mode,yaw=0x12345678,pitch=0x08000000,roll=0x04000000))
        folder=args.output/f'slot_{slot:02d}_asset_{desc["owner_asset"]:02X}'
        folder.mkdir()
        unique={}
        for snapshot in snapshots:
            for panel in snapshot['panels']:
                key=panel['palette'],panel['source_row']
                bounds=(max(u for u,v in panel['uv'])+1,max(v for u,v in panel['uv'])+1)
                assert bounds==((160,154) if key[0]==0 else (160,105))
                unique[key]=panel
        assert {row for pal,row in unique if pal==0}=={0,154,308}
        expected_lower={462,567,672} if mode else {462}
        assert {row for pal,row in unique if pal==1}==expected_lower
        atlas=Image.new('RGBA',(3*168,154+105+16))
        regions={}
        for pal,row in sorted(unique):
            column=row//154 if pal==0 else (row-462)//105
            height=154 if pal==0 else 105
            x,y=column*168+4,(4 if pal==0 else 166)
            # Use the requested existing preload PNG, and independently compare
            # the visible crop against direct ROM palette/index bytes.
            png=args.preloads/desc['previews'][pal]
            with Image.open(png) as im:tile=im.convert('RGBA').crop((0,row,160,row+height))
            offset=desc['secondary_rom']+row*128
            pixels=decode_ci4(rom[offset:offset+height*128],rom[desc['primary_rom']+pal*32:desc['primary_rom']+pal*32+32])
            direct=Image.frombytes('RGBA',(256,height),pixels).crop((0,0,160,height))
            assert tile.tobytes()==direct.tobytes()
            atlas.paste(tile,(x,y))
            # Extruded four-pixel edges preserve texel-center mapping.
            for dx in range(-4,164):
                for dy in range(-4,height+4):
                    if not (0<=dx<160 and 0<=dy<height):
                        atlas.putpixel((x+dx,y+dy),tile.getpixel((min(159,max(0,dx)),min(height-1,max(0,dy)))))
            regions[pal,row]=dict(palette=pal,source_row=row,rectangle=[x,y,160,height],
                                  source_file=str(png),pixel_sha256=hashlib.sha256(tile.tobytes()).hexdigest())
        atlas.save(folder/'sky_atlas.png')
        canonical=[]
        for col in range(3):
            canonical.extend([unique[0,col*154],unique[1,462+(col*105 if mode else 0)]])
        for layout,panels in [('flat_panorama',canonical),('cylinder_adapter',canonical),
                              ('screen_snapshot',snapshots[0]['panels'])]:
            write_obj(folder/f'{layout}.obj',panels,regions,atlas.width,atlas.height,layout,f'sky_{slot:02d}_{layout}')
        results.append(dict(slot=slot,mode=mode,folder=folder.name,regions=list(regions.values()),snapshots=snapshots))
        print('exported sky',slot,'regions',len(regions),flush=True)
    report=dict(rom_sha256=digest,results=results,
                evidence=['800175C0 alternates palettes in eight 60-byte records',
                          '8001775C..80017F0C computes screen-space scrolling/rotation and calls 80015160',
                          '80015358..800153C4 scales U by 0.625 and V by 0.6 then truncates'],
                limitations=['Sky is screen-space; there is no recovered 3D skybox mesh.',
                             'Flat panorama preserves the three-column panel order and 256-unit display heights.',
                             'Cylinder is an optional viewer adapter: radius 1000, upper/lower heights 1000; these are not ROM dimensions.',
                             'Camera mode 0 used for normal preloads, mode 1 for slot 12 to inspect its distinct lower strips; actual gameplay slot/mode pairing is not traced.',
                             'Screen snapshot preserves pre-clipping draw quads; fill, clipping, RDP filtering and subdivision are not reproduced.',
                             'No top/bottom caps, invented sky texels or scene placement.'])
    (args.output/'manifest.json').write_text(json.dumps(report,indent=2)+'\n')
    (args.output/'README.txt').write_text('SKY PANEL OBJ STUDY\n\n'
        'flat_panorama.obj: three code-selected sky panels with the corresponding lower palette panels.\n'
        'screen_snapshot.obj: all eight pre-clipping draw quads for a level, unrolled camera fixture.\n'
        'cylinder_adapter.obj: optional inward-facing viewer approximation, NOT an original game sky mesh.\n'
        'Each OBJ has its own MTL. sky_atlas.png uses verified crops of preload_textures PNGs.\n'
        'The game draws scrolling 2D panels. OBJ cannot recreate their camera-dependent behavior.\n'
        'Slot folders are preload selector indices, not track names. See manifest.json for evidence and limits.\n')


if __name__=='__main__':main()
