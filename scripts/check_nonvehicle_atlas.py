#!/usr/bin/env python3
"""Independent ROM/OBJ/PNG roundtrip and retail MIPS resource-address checks."""
import argparse
from collections import Counter
import hashlib
import json
import math
from pathlib import Path
import struct

from PIL import Image
from unicorn import Uc, UC_ARCH_MIPS, UC_MODE_MIPS32, UC_MODE_BIG_ENDIAN, UC_HOOK_CODE
from unicorn import mips_const as r


def check(rom, root):
    report = json.loads((root/'manifest.json').read_text())
    assert report['rom_sha256'] == hashlib.sha256(rom).hexdigest()
    original = json.loads(Path('assets/nonvehicle_obj_test/manifest.json').read_text())
    banks = {int(a['asset'],16):a for a in original['assets']}
    stats = Counter()
    # KSEG0 translates to physical RAM in Unicorn MIPS32.
    mu = Uc(UC_ARCH_MIPS, UC_MODE_MIPS32 | UC_MODE_BIG_ENDIAN)
    mu.mem_map(0,0x800000)
    def write(addr,data):
        mu.mem_write(addr & 0x1fffffff,bytes(data))
    def read(addr,count):
        return bytes(mu.mem_read(addr & 0x1fffffff,count))
    def reg(n,value=None):
        key = getattr(r,f'UC_MIPS_REG_{n}')
        if value is not None:
            mu.reg_write(key,value)
        return mu.reg_read(key) & 0xffffffff
    def put(addr,*values):
        write(addr,struct.pack('>'+'I'*len(values),*values))
    def u32(addr):
        return struct.unpack('>I',read(addr,4))[0]
    write(0x80000000,rom[0xC00:0x90C00])
    scratch,stack,stop = 0x807E0000,0x807FC000,0x807FF000
    # Execute the real loader, substituting only DMA I/O and the unrelated
    # post-load routine. Resource-list processing and pointer wrappers run intact.
    groups = {g['context']['key']:g['context'] for g in report['groups']}
    loaded = []
    def loader_hook(uc,address,size,user):
        if address == 0x8004DFE8:
            bank_id = reg(4)
            start,end,destination,flags = struct.unpack_from('>4I',rom,0x6E310+bank_id*16)
            write(destination,rom[start:end])
            loaded.append(bank_id)
            uc.reg_write(r.UC_MIPS_REG_PC,reg(31))
        elif address == 0x8003CD20:
            uc.reg_write(r.UC_MIPS_REG_PC,reg(31))
        elif address == 0x80044510:
            reg(2,scratch)
            uc.reg_write(r.UC_MIPS_REG_PC,reg(31))
    hook = mu.hook_add(UC_HOOK_CODE,loader_hook)
    for slot in report['loader_slots']:
        if slot['contexts'][0] not in groups:
            continue  # Targeted recovery batches need not include every world bank.
        loaded.clear()
        put(0x8006DA10,0)
        reg(4,slot['slot']); reg(29,stack); reg(31,stop)
        mu.emu_start(0x80048430,stop,count=20000)
        assert mu.reg_read(r.UC_MIPS_REG_PC) == stop
        ctx = groups[slot['contexts'][0]]
        assert loaded[-1] == slot['main_bank']
        assert u32(0x8012C200) == ctx['table']
        assert u32(0x80090430) == ctx['palette']
        assert u32(0x801001D8) == ctx['image']
        write(scratch,bytes(0x100))
        reg(4,slot['description']); reg(29,stack); reg(31,stop)
        mu.emu_start(0x80049568,stop,count=200)
        assert mu.reg_read(r.UC_MIPS_REG_PC) == stop
        assert struct.unpack('>3I',read(scratch+0x48,12)) == (ctx['table'],ctx['palette'],ctx['image'])
        stats['retail_loader_and_constructor_cases'] += 1
    mu.hook_del(hook)
    executed = set()
    material_names = set()
    for group in report['groups']:
        ctx = group['context']
        bank = banks[ctx['bank']]
        base = bank['dram_dest']
        payload = rom[bank['rom_start']:bank['rom_end']]
        write(base,payload)
        reg(4,ctx['pair']); reg(5,scratch); reg(29,stack); reg(31,stop)
        mu.emu_start(0x80040DE8,stop,count=200)
        assert mu.reg_read(r.UC_MIPS_REG_PC) == stop
        assert reg(2) == ctx['palette'] and u32(scratch) == ctx['image']
        stats['retail_resource_pair_cases'] += 1
        regions = {(v['palette_selector'],v['image_row']):v for v in group['regions']}
        records = {rec['record_offset']:rec for rec in bank['candidates']}
        any_obj = root/group['records'][0]['file']
        folder = any_obj.parent.parent
        atlas = Image.open(folder/'atlas.png').convert('RGBA')
        assert list(atlas.size) == group['atlas_size']
        for key,region in regions.items():
            palette = region['palette_address']-base
            image = region['image_address']-base
            left,top,right,bottom = region['source_bounds']
            x,y,w,h = region['atlas_rectangle']
            # Decode independently of the exporter's CI4 helper.
            # Reconstruct the exact RGB5 bit-replicated representation.
            expected = bytearray()
            for t in range(top,bottom+1):
                for s in range(left,right+1):
                    packed = payload[image+t*128+s//2]
                    index = packed & 15 if s&1 else packed>>4
                    color = int.from_bytes(payload[palette+2*index:palette+2*index+2],'big')
                    for shift in (11,6,1):
                        channel = (color>>shift)&31
                        expected.append((channel<<3)|(channel>>2))
                    expected.append(255 if color&1 else 0)
            assert atlas.crop((x,y,x+w,y+h)).tobytes() == bytes(expected)
            assert hashlib.sha256(expected).hexdigest() == region['rgba_sha256']
            stats['verified_atlas_regions'] += 1
        seen = set()
        for row in group['records']:
            if row['file'] in seen:
                continue
            seen.add(row['file'])
            rec = records[row['record_offset']]
            path = root/row['file']
            mtl_path = path.with_suffix('.mtl')
            mtl = mtl_path.read_text().splitlines()
            names = [line.split()[1] for line in mtl if line.startswith('newmtl ')]
            assert len(names) == 1 and names[0] not in material_names
            material_names.add(names[0])
            textures = [line.split(maxsplit=1)[1] for line in mtl if line.startswith('map_Kd ')]
            assert len(textures) == 1
            assert (mtl_path.parent/textures[0]).resolve() == (folder/'atlas.png').resolve()
            libraries, uses = [], []
            verts,uvs,normals,triangles = [],[],[],[]
            for line in path.read_text().splitlines():
                parts = line.split()
                if not parts:
                    continue
                if parts[0] == 'v': verts.append(tuple(map(float,parts[1:])))
                elif parts[0] == 'vt': uvs.append(tuple(map(float,parts[1:])))
                elif parts[0] == 'vn': normals.append(tuple(map(float,parts[1:])))
                elif parts[0] == 'f': triangles.append(tuple(tuple(int(v)-1 for v in p.split('/')) for p in parts[1:]))
                elif parts[0] == 'mtllib': libraries.append((path.parent/parts[1]).resolve())
                elif parts[0] == 'usemtl': uses.append(parts[1])
            assert libraries == [mtl_path.resolve()] and uses == names
            vc,fc = rec['vertex_count'],rec['face_count']
            assert len(verts) == vc and len(normals) == fc
            vo,fo = rec['vertex_pointer']-base,rec['face_pointer']-base
            expected_vertices = list(struct.iter_unpack('>3f',payload[vo:vo+vc*12]))
            for actual,expected in zip(verts,expected_vertices):
                assert struct.pack('>3f',actual[0],actual[1],-actual[2]) == struct.pack('>3f',*expected)
            uv_index,tri_index = 0,0
            for i in range(fc):
                face = payload[fo+i*24:fo+(i+1)*24]
                raw_indices = [int.from_bytes(face[j:j+2],'big')//3 for j in (18,16,22,20)]
                count = 3 if raw_indices[3] == raw_indices[0] else 4
                key = (face[1],int.from_bytes(face[14:16],'big'))
                region = regions[key]
                x,y,_,_ = region['atlas_rectangle']
                left,top,_,_ = region['source_bounds']
                for j,(so,to) in enumerate(((7,6),(5,4),(11,10),(9,8))[:count]):
                    u,v = uvs[uv_index+j]
                    assert abs(u*atlas.width-x+left-.5-face[so]) < 1e-5
                    assert abs((1-v)*atlas.height-y+top-.5-face[to]) < 1e-5
                ni = int.from_bytes(face[12:14],'big')
                _,z,y0,x0 = struct.unpack_from('>4b',payload,vo+vc*12+ni*4)
                length = math.hypot(x0,y0,z)
                assert max(abs(a-b) for a,b in zip(normals[i],(x0/length,y0/length,-z/length))) < 1e-8
                orders = ((1,0,2),) if count == 3 else ((1,0,3),(1,3,2))
                for order in orders:
                    expected = tuple((raw_indices[j],uv_index+j,i) for j in order)
                    assert triangles[tri_index] == expected
                    tri_index += 1
                uv_index += count
                # Execute the actual retail texture-address consumer for every
                # distinct palette/image pair, with a real source face record.
                fixture = (ctx['key'],key)
                if fixture not in executed:
                    put(scratch+0x48,ctx['table'],ctx['palette'],ctx['image'])
                    write(scratch+0x100,face)
                    reg(23,scratch); reg(19,scratch+0x100); reg(29,stack)
                    for n in (5,6,7,12): reg(n,0)
                    mu.emu_start(0x80014158,0x80016FC8,count=100)
                    assert mu.reg_read(r.UC_MIPS_REG_PC) == 0x80016FC8
                    assert reg(4) == region['image_address']
                    assert u32(stack+0x14) == region['palette_address']
                    executed.add(fixture)
            assert uv_index == len(uvs) and tri_index == len(triangles)
            stats['verified_obj_files'] += 1
            stats['verified_triangles'] += len(triangles)
        assert all(len(list(p.glob('*.obj'))) <= 100 for p in folder.glob('parts_*'))
        print(ctx['key'], 'verified', len(seen), flush=True)
    stats['retail_texture_consumer_cases'] = len(executed)
    stats['unique_per_obj_materials'] = len(material_names)
    result = dict(rom_sha256=report['rom_sha256'],checks=dict(stats),
                  scope='All emitted unique OBJ vertices/UVs/normals/triangles and atlas texels; retail resource-pair and texture-address execution. Does not prove live instance palette overrides or placement.')
    (root/'verification.json').write_text(json.dumps(result,indent=2)+'\n')
    print(json.dumps(result,indent=2))


if __name__ == '__main__':
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--rom',type=Path,default=Path('baseroms/offroad.us.z64'))
    p.add_argument('--output',type=Path,default=Path('assets/nonvehicle_atlas_per_obj_test'))
    a = p.parse_args()
    check(a.rom.read_bytes(),a.output)
