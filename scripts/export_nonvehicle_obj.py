#!/usr/bin/env python3
"""Diagnostic direct-face meshes from asset banks outside known vehicle bundles.

Discovery is structural, not a recovered object directory or level assembler.
No guessed connectivity, texture bindings, LOD numbers or placements are emitted.
"""
import argparse
import hashlib
import json
import math
import struct
from collections import Counter
from pathlib import Path

from validate_vehicle_asset_layout import MODEL_DESCRIPTORS, read_assets, in_asset, face_is_plausible
from export_vehicle_lod0_obj import decode_face, decode_face_material


def discover(payload, asset):
    accepted, rejected = [], Counter()
    for offset in range(0, len(payload) - 19, 4):
        last, vp, extra, face_last, fp = struct.unpack_from('>5I', payload, offset)
        if not (2 <= last < 20000 and 0 <= face_last < 30000 and
                vp % 4 == 0 and fp % 4 == 0 and
                in_asset(asset, vp, (last + 1) * 12) and
                in_asset(asset, fp, (face_last + 1) * 24)):
            continue
        vo, fo = vp - asset['dram_dest'], fp - asset['dram_dest']
        vend, fend = vo + (last + 1) * 12, fo + (face_last + 1) * 24
        if max(vo, fo) < min(vend, fend):
            rejected['overlapping_vertices_faces'] += 1
            continue
        vertices = list(struct.iter_unpack('>3f', payload[vo:vend]))
        if not all(math.isfinite(x) and abs(x) <= 1e7 for v in vertices for x in v):
            rejected['nonfinite_or_extreme_vertices'] += 1
            continue
        records = list(struct.iter_unpack('>6I', payload[fo:fend]))
        if not all(face_is_plausible(words, last * 3) for words in records):
            rejected['invalid_face_flags_or_indices'] += 1
            continue
        triangles, groups = [], []
        for words in records:
            face = decode_face(words, last + 1)
            order = ((1, 0, 2),) if len(face) == 3 else ((1, 0, 3), (1, 3, 2))
            triangles.extend(tuple(face[i] for i in t) for t in order)
            groups.extend([decode_face_material(words)] * len(order))
        area_count = 0
        for triangle in triangles:
            a, b, c = [vertices[i] for i in triangle]
            u, v = [b[i] - a[i] for i in range(3)], [c[i] - a[i] for i in range(3)]
            cross = (u[1]*v[2]-u[2]*v[1], u[2]*v[0]-u[0]*v[2], u[0]*v[1]-u[1]*v[0])
            area_count += any(x != 0 for x in cross)
        if not area_count:
            rejected['entirely_degenerate'] += 1
            continue
        digest = hashlib.sha256(struct.pack('>II', last + 1, face_last + 1) +
                                payload[vo:vend] + payload[fo:fend]).hexdigest()
        accepted.append(dict(record_offset=offset, vertex_pointer=vp, face_pointer=fp,
                             vertex_count=last+1, face_count=face_last+1, extra=extra,
                             triangles=triangles, vertices=vertices, groups=groups,
                             degenerate_triangles=len(triangles)-area_count, sha256=digest))
    return accepted, dict(rejected)


def write_obj(path, mesh):
    with path.open('w') as f:
        f.write('# Structurally validated mesh candidate; not an assembled level.\n'
                '# Source XYZ mapped to X,Y,-Z; no guessed placement, UVs or normals.\n'
                '# Material groups preserve source palette/material IDs, not texture bindings.\n')
        f.write(f'o {path.stem}\ns off\n')
        for x, y, z in mesh['vertices']:
            f.write(f'v {x:.9g} {y:.9g} {-z:.9g}\n')
        previous = None
        for face, group in zip(mesh['triangles'], mesh['groups']):
            if group != previous:
                f.write(f'g palette_{group[0]:02X}_material_{group[1]:04X}\n')
                previous = group
            f.write('f ' + ' '.join(str(i+1) for i in face) + '\n')


def export(rom, output):
    assets = read_assets(rom)
    output.mkdir(parents=True, exist_ok=False)
    meshes_dir = output / 'meshes'
    meshes_dir.mkdir()
    unique, rows = {}, []
    for asset_id, asset in assets.items():
        if asset_id in MODEL_DESCRIPTORS:
            continue
        if not 0 <= asset['rom_start'] <= asset['rom_end'] <= len(rom):
            raise ValueError(f'asset {asset_id:02X} is outside ROM')
        payload = rom[asset['rom_start']:asset['rom_end']]
        candidates, rejected = discover(payload, asset)
        entries = []
        for mesh in candidates:
            digest = mesh['sha256']
            if digest not in unique:
                name = f'asset_{asset_id:02X}_record_{mesh["record_offset"]:06X}.obj'
                write_obj(meshes_dir / name, mesh)
                unique[digest] = f'meshes/{name}'
            entries.append({key: value for key, value in mesh.items()
                            if key not in ('vertices', 'triangles', 'groups')} | {
                'file': unique[digest], 'triangle_count': len(mesh['triangles']),
                'record_rom_offset': asset['rom_start'] + mesh['record_offset'],
                'material_groups': [list(x) for x in sorted(set(mesh['groups']))],
                'source_bounds': [[min(v[i] for v in mesh['vertices']) for i in range(3)],
                                  [max(v[i] for v in mesh['vertices']) for i in range(3)]]})
        rows.append(dict(asset=f'{asset_id:02X}', **asset, candidates=entries, rejected=rejected))
        print(f'Asset {asset_id:02X}: {len(entries)} validated record candidates')
    report = dict(rom_sha256=hashlib.sha256(rom).hexdigest(),
                  status='structural_candidates_not_semantically_identified_objects',
                  excluded_known_vehicle_banks=[f'{i:02X}' for i in MODEL_DESCRIPTORS],
                  unique_meshes=len(unique), candidate_records=sum(len(r['candidates']) for r in rows),
                  deduplication='identical vertex and complete face-record bytes across all scanned banks',
                  limitations=['Direct 24-byte face arrays only; grouped meshes are not scanned.',
                               'No inferred LOD level, world placement, object name or level completeness.',
                               'No textures, normalized UVs or source normals in this diagnostic batch.',
                               'Non-vehicle bank selection does not prove every embedded object is non-vehicle.',
                               'Candidates require visual validation; structurally valid is not semantic proof.'],
                  assets=rows)
    (output / 'manifest.json').write_text(json.dumps(report, indent=2) + '\n')
    (output / 'README.txt').write_text(
        'NON-VEHICLE ASSET BANK MESH CANDIDATES\n\n'
        'Open individual OBJ files in meshes/. These are untextured diagnostic exports.\n'
        'Names identify the source bank and five-word geometry record offset, not an object name.\n'
        'Exact duplicates share one OBJ; manifest.json lists every source occurrence.\n'
        'Coordinates are source-local X,Y,-Z, with retail triangle ordering. No placement was invented.\n'
        'Do not treat all meshes imported together as an assembled level.\n'
        'No guessed triangles were made from the previously noted float-grid prefixes.\n'
        'Material group names retain palette/material IDs. UVs, textures and normals are not exported.\n'
        'Visual validation is still needed. Known vehicle banks were excluded; embedded vehicles may remain.\n')
    print(f'{len(unique)} unique OBJ files; {report["candidate_records"]} source records; {output}')
    return report


if __name__ == '__main__':
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('rom', type=Path)
    p.add_argument('--output', type=Path, default=Path('assets/nonvehicle_obj_test'))
    a = p.parse_args()
    export(a.rom.read_bytes(), a.output)
