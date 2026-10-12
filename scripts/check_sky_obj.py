#!/usr/bin/env python3
"""Independently check sky crops, OBJ references, panel layout and adapter winding."""
import hashlib
import json
import math
from pathlib import Path

from PIL import Image


def main():
    root=Path('assets/sky_obj_export')
    manifest=json.loads((root/'manifest.json').read_text())
    objects=regions_checked=triangles=0
    materials=set()
    for result in manifest['results']:
        folder=root/result['folder']
        with Image.open(folder/'sky_atlas.png') as im:
            atlas=im.convert('RGBA')
        regions={(r['palette'],r['source_row']):r for r in result['regions']}
        for r in regions.values():
            x,y,w,h=r['rectangle']
            tile=atlas.crop((x,y,x+w,y+h))
            assert hashlib.sha256(tile.tobytes()).hexdigest()==r['pixel_sha256']
            with Image.open(r['source_file']) as source:
                assert tile.tobytes()==source.convert('RGBA').crop((0,r['source_row'],w,r['source_row']+h)).tobytes()
            for dx in range(-4,w+4):
                for dy in range(-4,h+4):
                    assert atlas.getpixel((x+dx,y+dy))==tile.getpixel((min(w-1,max(0,dx)),min(h-1,max(0,dy))))
            regions_checked+=1
        first=result['snapshots'][0]['panels']
        assert any(s['panels'][0]['screen_xy']!=first[0]['screen_xy'] for s in result['snapshots'][1:])
        canonical=[]
        for col in range(3):
            canonical.extend([(0,col*154),(1,462+col*105 if result['mode'] else 462)])
        for layout in ('flat_panorama','screen_snapshot','cylinder_adapter'):
            path=folder/f'{layout}.obj'
            verts=[];uvs=[];faces=[];libs=[];used=[]
            for line in path.read_text().splitlines():
                p=line.split()
                if not p:continue
                if p[0]=='v':verts.append(tuple(map(float,p[1:])))
                elif p[0]=='vt':uvs.append(tuple(map(float,p[1:])))
                elif p[0]=='f':faces.append([tuple(int(i)-1 for i in v.split('/')) for v in p[1:]])
                elif p[0]=='mtllib':libs.append(p[1])
                elif p[0]=='usemtl':used.append(p[1])
            assert libs==[path.with_suffix('.mtl').name] and len(used)==1
            assert used[0] not in materials
            materials.add(used[0])
            mtl=path.with_suffix('.mtl').read_text()
            assert f'newmtl {used[0]}\n' in mtl and 'map_Kd sky_atlas.png\n' in mtl
            segments=32 if layout=='cylinder_adapter' else 1
            keys=canonical if layout!='screen_snapshot' else [(p['palette'],p['source_row']) for p in first]
            assert len(verts)==len(uvs)==len(keys)*segments*4
            assert len(faces)==len(keys)*segments*2
            for n,key in enumerate(keys):
                r=regions[key];x,y,w,h=r['rectangle']
                for j in range(segments):
                    index=(n*segments+j)*4
                    for k in range(4):
                        u,v=uvs[index+k]
                        s=u*atlas.width-x-.5;t=(1-v)*atlas.height-y-.5
                        a,b=j/segments,(j+1)/segments
                        expected_s=(w-1)*(a if k in (0,3) else b)
                        expected_t=0 if k<2 else h-1
                        assert abs(s-expected_s)<1e-9 and abs(t-expected_t)<1e-9
                        vx,vy,vz=verts[index+k]
                        if layout=='screen_snapshot':
                            sx,sy=first[n]['screen_xy'][k]
                            assert (vx,vy,vz)==(sx-256,200-sy,0)
                        elif layout=='flat_panorama':
                            assert (vx,vy,vz)==((n//2+(k in (1,2)))*256,-(n%2+(k>=2))*256,0)
                        else:
                            assert abs(math.hypot(vx,vz)-1000)<1e-9
                    assert faces[(n*segments+j)*2]==[(index+k,index+k) for k in (0,2,1)]
                    assert faces[(n*segments+j)*2+1]==[(index+k,index+k) for k in (0,3,2)]
                    if layout=='cylinder_adapter':
                        a,b,c=[verts[index+k] for k in (0,2,1)]
                        u=[b[k]-a[k] for k in range(3)];v=[c[k]-a[k] for k in range(3)]
                        normal=(u[1]*v[2]-u[2]*v[1],u[2]*v[0]-u[0]*v[2],u[0]*v[1]-u[1]*v[0])
                        assert normal[0]*a[0]+normal[2]*a[2]<0
            objects+=1;triangles+=len(faces)
    report=dict(obj_files=objects,triangles=triangles,verified_crop_regions=regions_checked,
                retail_sky_fixtures=sum(len(r['snapshots']) for r in manifest['results']),
                retail_uv_conversion_cases=sum(len(s['panels']) for r in manifest['results'] for s in r['snapshots']),
                checks='Saved atlas crops/gutters, exact source pixels, per-OBJ MTL names, UV mapping, screen/flat positions, cylinder radius and inward winding.',
                limitation='Cylinder dimensions are chosen; screen OBJ is pre-clipping. No RDP rasterization equivalence claimed.')
    (root/'verification.json').write_text(json.dumps(report,indent=2)+'\n')
    print(json.dumps(report,indent=2))


if __name__=='__main__':main()
