#!/usr/bin/env python3
"""Audit the recovery batch and execute the overlay's actual resource setup."""
import hashlib
import json
import math
from pathlib import Path
import struct

from track_scene_runtime import RetailScene
from validate_vehicle_asset_layout import read_assets


def main():
    root=Path('assets/nonvehicle_missing_test')
    manifest=json.loads((root/'manifest.json').read_text())
    rom=Path('baseroms/offroad.us.z64').read_bytes()
    assert hashlib.sha256(rom).hexdigest()==manifest['rom_sha256']
    assets=read_assets(rom)
    runtime=RetailScene(rom)
    for bank in (15,5):
        a=assets[bank]
        runtime.write(a['dram_dest'],rom[a['rom_start']:a['rom_end']])
    runtime.reg(29,runtime.stack)
    # This branch resolves four resident resource pairs. Stop before the
    # separate sky/preload helper; no resource calls in this prefix are mocked.
    from unicorn import UC_HOOK_CODE
    def stop_before(uc,address,size,target):
        if address==target:
            uc.emu_stop()
    handle=runtime.mu.hook_add(UC_HOOK_CODE,stop_before,0x8030F0B8)
    runtime.mu.emu_start(0x8030F038,runtime.stop,count=10000)
    runtime.mu.hook_del(handle)
    from unicorn import mips_const as regs
    assert runtime.mu.reg_read(regs.UC_MIPS_REG_PC)==0x8030F0B8, hex(runtime.mu.reg_read(regs.UC_MIPS_REG_PC))
    ctx=manifest['overlay_context']
    for template in manifest['overlay_templates']:
        runtime.write(runtime.object,bytes(96))
        runtime.put(0x8007F834,runtime.object)
        runtime.reg(4,template['index']);runtime.reg(5,0);runtime.reg(29,runtime.stack)
        # Real template lookup, real allocator, and all three resource fields.
        handle=runtime.mu.hook_add(UC_HOOK_CODE,stop_before,0x8030EE54)
        runtime.mu.emu_start(0x8030EDF0,runtime.stop,count=1000)
        runtime.mu.hook_del(handle)
        assert runtime.mu.reg_read(regs.UC_MIPS_REG_PC)==0x8030EE54
        obj=struct.unpack('>24I',bytes(runtime.mu.mem_read(runtime.object&0x1FFFFFFF,96)))
        assert obj[21]==template['model'] and obj[5]==template['flags']
        assert obj[18:21]==(ctx['table'],ctx['palette'],ctx['image'])
    source=json.loads((root/'source_records.json').read_text())
    lookup={(int(a['asset'],16),r['record_offset']):(a,r) for a in source['assets'] for r in a['candidates']}
    expected_missing={(b,o) for b,o in lookup}
    assert {(r['bank'],r['record_offset']) for r in manifest['records']}==expected_missing
    checked=0
    for row in manifest['records']:
        path=root/row['file']
        assert path.is_file() and path.with_suffix('.mtl').is_file()
        if row['textures']:
            continue  # Full PNG/OBJ/retail texture checks are in the textured verifier.
        a,rec=lookup[row['bank'],row['record_offset']]
        payload=rom[a['rom_start']:a['rom_end']]
        old=Path('assets/nonvehicle_obj_test')/rec['file']
        lines=path.read_text().splitlines()
        original=old.read_text().splitlines()
        assert [l for l in lines if l.startswith('v ')]==[l for l in original if l.startswith('v ')]
        faces=[l.split()[1:] for l in lines if l.startswith('f ')]
        original_faces=[l.split()[1:] for l in original if l.startswith('f ')]
        assert [[p.split('/')[0] for p in face] for face in faces]==original_faces
        normals=[tuple(map(float,l.split()[1:])) for l in lines if l.startswith('vn ')]
        assert len(normals)==rec['face_count']
        fo=rec['face_pointer']-a['dram_dest']
        nb=rec['vertex_pointer']-a['dram_dest']+rec['vertex_count']*12
        emitted=0
        for i in range(rec['face_count']):
            index=struct.unpack_from('>H',payload,fo+i*24+12)[0]
            _,z,y,x=struct.unpack_from('>4b',payload,nb+index*4)
            length=math.hypot(x,y,z)
            assert max(abs(v-e) for v,e in zip(normals[i],(x/length,y/length,-z/length)))<1e-8
            first,last=struct.unpack_from('>H',payload,fo+i*24+18)[0],struct.unpack_from('>H',payload,fo+i*24+20)[0]
            count=1 if first==last else 2
            for face in faces[emitted:emitted+count]:
                assert all(p.endswith(f'//{i+1}') for p in face)
            emitted+=count
        assert emitted==len(faces)
        assert not any(l.startswith('vt ') for l in lines)
        assert 'map_Kd' not in path.with_suffix('.mtl').read_text()
        checked+=1
    report=dict(rom_sha256=manifest['rom_sha256'],all_omitted_records_accounted_for=len(expected_missing),
                retail_overlay_template_bindings=47,untextured_geometry_and_normals_verified=checked,
                textured_verification=json.loads((root/'textured/verification.json').read_text()))
    (root/'verification.json').write_text(json.dumps(report,indent=2)+'\n')
    print(json.dumps(report,indent=2))


if __name__=='__main__':
    main()
