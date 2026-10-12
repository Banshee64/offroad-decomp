#!/usr/bin/env python3
"""Audit real LOD0 face bounds and CI4 commands against retail MIPS.

No RDP execution: fractional load origins are reported, not corrected in OBJ.
"""
import argparse
import ctypes as c
import hashlib
import json
import random
import struct
import subprocess
import tempfile
from pathlib import Path

from export_vehicle_lod0_obj import BODY_ASSETS, read_lod
from report_vehicle_lod0_materials import (
    body_descriptors, direct_descriptors, read_resource_pair,
    resource_descriptor_pointer,
)
from validate_vehicle_asset_layout import MODEL_DESCRIPTORS, read_assets, find_descriptor
from test_direct_face_bounds import run as retail_bounds
from test_texture_upload_mips import execute, commands, FUNCTIONS, ROOT


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--report', type=Path, default=ROOT / 'build/reports/vehicle_face_loads.json')
    args = parser.parse_args()
    rom = (ROOT / 'baseroms/offroad.us.z64').read_bytes()
    assets = read_assets(rom)
    entry, size = FUNCTIONS['func_80016FC8']
    retail = rom[entry - 0x80000000 + 0xC00:entry - 0x80000000 + 0xC00 + size]
    sources = [ROOT / 'src/nonmatching/geometry' / name for name in
               ('direct_face_vertices.c', 'ci4_tile_commands.c')]
    rows = []
    U8, U32, S32 = c.c_ubyte, c.c_uint32, c.c_int32
    with tempfile.TemporaryDirectory(prefix='offroad-face-load-') as temp:
        shared = Path(temp) / 'audit.so'
        subprocess.run(['gcc', '-shared', '-fPIC', '-O2', '-Wall', '-Wextra', '-Werror',
                        '-I', str(ROOT / 'include'), *map(str, sources), '-o', str(shared)], check=True)
        lib = c.CDLL(str(shared))
        lib.offroad_direct_face_bounds.argtypes = [c.POINTER(U8), c.POINTER(U8), c.c_int, c.POINTER(S32)]
        lib.offroad_direct_face_texture.argtypes = [c.POINTER(U8), c.POINTER(S32), U32, U32, c.POINTER(U8), c.POINTER(U32)]
        lib.offroad_ci4_tile_commands.argtypes = [c.POINTER(U32), c.POINTER(U32)]
        for name in ('offroad_direct_face_bounds', 'offroad_direct_face_texture', 'offroad_ci4_tile_commands'):
            getattr(lib, name).restype = None

        def check_commands(arguments):
            result = (U32 * 26)()
            lib.offroad_ci4_tile_commands((U32 * 6)(*arguments), result)
            packed = struct.pack('>26I', *result)
            assert packed == execute(retail, entry, *arguments), arguments
            assert packed == b''.join(struct.pack('>II', *(w & 0xFFFFFFFF for w in pair)) for pair in
                                     commands('func_80016FC8', *arguments)), arguments
            return list(result)

        rng = random.Random(0x1D16FC8)
        for _ in range(256):
            check_commands([rng.getrandbits(32) for _ in range(6)])
        for asset_id in BODY_ASSETS:
            asset = assets[asset_id]
            payload = rom[asset['rom_start']:asset['rom_end']]
            template = MODEL_DESCRIPTORS[asset_id]
            descriptor = struct.unpack_from('>17I', payload, find_descriptor(payload, asset, template))
            pair = read_resource_pair(payload, asset, resource_descriptor_pointer(rom, template))
            models = [('body', descriptor[1])] + [(f'wheel_{i}', descriptor[j]) for i, j in enumerate((6, 7, 10, 11))]
            for part, model in models:
                _, _, count, pointer = read_lod(payload, asset['dram_dest'], model, 0)
                records = (body_descriptors(payload, asset, pointer, count) if part == 'body' else
                           direct_descriptors(payload, asset['dram_dest'], pointer, count))
                for face, record in enumerate(records):
                    count = 3 if record[18:20] == record[20:22] else 4
                    uv = [(record[s], record[t]) for s, t in ((7, 6), (5, 4), (11, 10), (9, 8))]
                    vertices = bytearray(96)
                    for i, (s, t) in enumerate(uv):
                        struct.pack_into('>2h', vertices, 24 + i * 16, s * 32, t * 32)
                    expected = retail_bounds(rom, record, bytes(vertices), count,
                                             pair['texture_base'], pair['palette_base'], payload[:1024])
                    desc_c = (U8 * 24).from_buffer_copy(record)
                    verts_c = (U8 * 96).from_buffer_copy(vertices)
                    bounds, arguments = (S32 * 4)(), (U32 * 6)()
                    lib.offroad_direct_face_bounds(desc_c, c.cast(c.byref(verts_c, 16), c.POINTER(U8)), count, bounds)
                    lib.offroad_direct_face_texture(desc_c, bounds, pair['texture_base'], pair['palette_base'],
                                                   (U8 * 1024).from_buffer_copy(payload[:1024]), arguments)
                    assert (list(bounds), list(arguments), bytes(desc_c)) == expected, (asset_id, part, face)
                    words = check_commands(list(arguments))
                    top, left, bottom, right = list(arguments)[1:5]
                    tight = [min(t for s, t in uv[:count]), min(s for s, t in uv[:count]),
                             max(t for s, t in uv[:count]), max(s for s, t in uv[:count])]
                    rows.append(dict(asset=f'{asset_id:02X}', part=part, face=face,
                        selector_before=record[0], selector_after=desc_c[0],
                        palette=record[1], image_row=struct.unpack_from('>H', record, 14)[0],
                        bounds=[top, left, bottom, right], tight_bounds=tight,
                        load_s_10_2=(words[6] >> 12) & 4095,
                        fractional_byte_origin=bool(left & 1),
                        line_texels=((words[2] >> 9) & 511) * 16,
                        width_exceeds_line=right - left + 1 > ((words[2] >> 9) & 511) * 16,
                        commands=[f'{w:08X}' for w in words]))
            print(f'asset {asset_id:02X}: retail/C face and command checks passed', flush=True)
    report = dict(scope='Real LOD0 descriptors through retail/C bounds, arguments and command emission. '
                        'Synthetic uploaded vertex UVs, not a live frame capture. No RDP sampling or new byte-match credit.',
                  rom_sha256=hashlib.sha256(rom).hexdigest(),
                  sources={str(p.relative_to(ROOT)): hashlib.sha256(p.read_bytes()).hexdigest() for p in sources},
                  faces=len(rows), random_command_cases=256, mismatches=0,
                  nonzero_initial_selectors=sum(row['selector_before'] != 0 for row in rows),
                  non_tight_bounds=sum(row['bounds'] != row['tight_bounds'] for row in rows),
                  fractional_byte_origins=sum(row['fractional_byte_origin'] for row in rows), records=rows)
    report['width_exceeds_line'] = sum(row['width_exceeds_line'] for row in rows)
    args.report.parent.mkdir(parents=True, exist_ok=True)
    args.report.write_text(json.dumps(report, indent=2) + '\n')
    print(json.dumps({k: v for k, v in report.items() if k != 'records'}, indent=2))


if __name__ == '__main__':
    main()
