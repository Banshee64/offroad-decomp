#!/usr/bin/env python3
"""Recover the explicitly excluded nonvehicle records without guessed bindings."""
import hashlib
import json
import math
from pathlib import Path
import struct

from export_nonvehicle_atlas import export, words
from export_vehicle_lod0_obj import decode_face, decode_face_material
from validate_vehicle_asset_layout import read_assets


def overlay_context(rom, assets):
    a = assets[0x0F]
    data = rom[a['rom_start']:a['rom_end']]
    base = a['dram_dest']
    pair, table = 0x802FC0A0, 0x802E18D0
    meta,palette,image_meta,image = words(data,pair-base,4)
    assert base <= table < palette < image < pair
    # 8030EDF0 indexes 8-byte templates at 8030C8C8. This directory reaches
    # exactly the bank end and provides an explicit model pointer for each.
    start = 0x8030C8C8
    assert (base+len(data)-start)%8 == 0
    templates = [dict(index=i, template=start+i*8, flags=w[0],model=w[1],
                      record_offset=w[1]+0x1C-base)
                 for i,w in enumerate(struct.iter_unpack('>2I',data[start-base:]))]
    context = dict(key='bank_0F_overlay_05',bank=15,role='overlay_05',slots=[],table=table,
                   palette=palette,image=image,pair=pair,metadata=[meta,image_meta],
                   geometry_start=pair+16,geometry_end=start,
                   evidence='8030F090..8030F0B4 resolves 802FC0A0; 8030EDF0..8030EE50 installs resources and table 802E18D0')
    return context,templates


def fallback(rom, asset, rec, path):
    data = rom[asset['rom_start']:asset['rom_end']]
    base = asset['dram_dest']
    vp,fp,vc,fc = rec['vertex_pointer'],rec['face_pointer'],rec['vertex_count'],rec['face_count']
    vo,fo = vp-base,fp-base
    vertices = list(struct.iter_unpack('>3f',data[vo:vo+vc*12]))
    faces = [words(data,fo+i*24,6) for i in range(fc)]
    normal_base = vo+vc*12
    normal_end = fo if fo >= normal_base else rec['record_offset']-0x1C
    normals,reason = [],None
    for face in faces:
        index = (face[3]>>16)&0xFFFF
        p = normal_base+index*4
        if not 0 <= normal_base <= p <= normal_end-4 <= len(data)-4:
            reason='normal_bounds_unresolved'; break
        _,z,y,x = struct.unpack_from('>4b',data,p)
        length = math.hypot(x,y,z)
        if not length:
            reason='zero_source_normal'; break
        normals.append((x/length,y/length,-z/length))
    if reason:
        normals=[]
    path.parent.mkdir(parents=True,exist_ok=True)
    material=f'{path.parent.name}_{path.stem}_untextured'
    path.with_suffix('.mtl').write_text(f'newmtl {material}\nKd 0.65 0.65 0.65\nKs 0 0 0\nillum 1\n')
    triangles=0
    with path.open('w') as f:
        f.write('# Geometry recovery only: texture/palette ownership unresolved.\n'
                f'mtllib {path.with_suffix(".mtl").name}\nusemtl {material}\ns off\n')
        for x,y,z in vertices:
            f.write(f'v {x:.9g} {y:.9g} {-z:.9g}\n')
        for x,y,z in normals:
            f.write(f'vn {x:.9g} {y:.9g} {z:.9g}\n')
        for i,w in enumerate(faces):
            face=decode_face(w,vc)
            palette,image=decode_face_material(w)
            f.write(f'g palette_{palette:02X}_image_{image:04X}\n')
            for order in (((1,0,2),) if len(face)==3 else ((1,0,3),(1,3,2))):
                f.write('f '+' '.join(f'{face[j]+1}//{i+1}' if normals else str(face[j]+1) for j in order)+'\n')
                triangles+=1
    return dict(normals=bool(normals),normal_issue=reason,triangles=triangles)


def main():
    root=Path('assets/nonvehicle_missing_test')
    root.mkdir(parents=True,exist_ok=False)
    rom=Path('baseroms/offroad.us.z64').read_bytes()
    assets=read_assets(rom)
    previous=json.loads(Path('assets/nonvehicle_atlas_per_obj_test/manifest.json').read_text())
    source=json.loads(Path('assets/nonvehicle_obj_test/manifest.json').read_text())
    digest=hashlib.sha256(rom).hexdigest()
    assert previous['rom_sha256']==source['rom_sha256']==digest
    missing={(r['bank'],r['record_offset']):r for r in previous['unresolved']}
    subset=dict(source)
    subset['assets']=[dict(a,candidates=[r for r in a['candidates'] if (int(a['asset'],16),r['record_offset']) in missing])
                      for a in source['assets']]
    subset_path=root/'source_records.json'
    subset_path.write_text(json.dumps(subset,indent=2)+'\n')
    context,templates=overlay_context(rom,assets)
    expected={t['record_offset'] for t in templates}
    actual={offset for bank,offset in missing if bank==15}
    assert expected==actual and len(expected)==47
    textured=export(rom,subset_path,root/'textured',extra_contexts=[context])
    recovered={}
    for group in textured['groups']:
        for rec in group['records']:
            recovered[group['context']['bank'],rec['record_offset']]='textured/'+rec['file']
    rows=[]
    for a in subset['assets']:
        bank=int(a['asset'],16)
        for rec in a['candidates']:
            key=bank,rec['record_offset']
            if key in recovered:
                file=recovered[key];details=dict(normals=True,textures=True)
            else:
                path=root/'untextured'/f'bank_{bank:02X}'/f"parts_{sum(r['bank']==bank and not r['textures'] for r in rows)//100:03d}"/f"record_{rec['record_offset']:06X}.obj"
                details=dict(textures=False,**fallback(rom,a,rec,path));file=str(path.relative_to(root))
            rows.append(dict(bank=bank,record_offset=rec['record_offset'],file=file,
                             previous_exclusion=missing[key]['reasons'],**details))
    summary=dict(records=len(rows),textured=sum(r['textures'] for r in rows),
                 with_source_normals=sum(r['normals'] for r in rows))
    (root/'manifest.json').write_text(json.dumps(dict(rom_sha256=digest,summary=summary,records=rows,
        overlay_templates=templates,overlay_context=context,
        caveats=['Untextured models deliberately have no UV/atlas assignment; raw selectors are retained as OBJ groups.',
                 'Normals are decoded from source bytes, not regenerated; source face-plane quality is not guaranteed.',
                 'Old batches and assembled tracks are unchanged.']),indent=2)+'\n')
    (root/'README.txt').write_text('RECOVERY OF OMITTED NONVEHICLE MODELS\n\n'
        'textured/: recovered code-bound models with an individual MTL per OBJ and a shared atlas.\n'
        'untextured/: geometry and available source normals, but no guessed texture/palette mapping.\n'
        'Each bank is split into folders of at most 100 models.\n'
        'manifest.json lists every prior omission and its new output. Previous exports are untouched.\n'
        'Requested 0AE47C: textured/shared/bank_0F_overlay_05/parts_000/record_0AE47C.obj\n')
    print(summary)


if __name__=='__main__':
    main()
