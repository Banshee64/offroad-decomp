#!/usr/bin/env python3
"""Code-derived default resource bindings for structurally discovered mesh records.

Loader selection slots are not recovered level names. Unresolved records fail
closed; this is not a world assembler or a recreation of per-instance palette changes.
"""
import argparse
from collections import Counter, defaultdict
import hashlib
import json
import math
from pathlib import Path
import struct

from PIL import Image
from validate_vehicle_asset_layout import read_assets
from export_vehicle_lod0_obj import decode_face, decode_face_uv, decode_face_material, write_mesh
from export_vehicle_single_atlas import pack_tiles
from extract_preload_textures import decode_ci4


EVIDENCE = {
    'main_loader': 'src/c_targets/func_80048430.c: selection tables, resource lists and globals',
    'main_constructor': 'src/c_targets/func_80049568.c: object +48/+4c/+50',
    'companion_loader': 'src/c_targets/func_80032B7C.c and func_80034A08.c: resource tables',
    'companion_constructor': 'label 8000F17C inside src/c_targets/func_8000DA7C.c: indexed globals -> +48/+4c/+50; conditional palette +0x20',
    'resource_pair': 'src/c_targets/func_80040DE8.c; func_80040E3C.c and func_80040E4C.c: identity address wrappers',
    'consumer': 'label 80014158 inside src/c_targets/func_80013E7C.c: image + (u16(face+14)<<7), palette + (table[u8(face+1)]<<1)',
}


def words(data, offset, count=1):
    if offset < 0 or offset + count * 4 > len(data):
        raise ValueError('word read outside resource')
    return struct.unpack_from('>' + 'I' * count, data, offset)


def contexts_from_rom(rom):
    assets = read_assets(rom)
    contexts, slots = {}, []

    def static(address):
        return words(rom, address - 0x7FFFF400)[0]

    def add(bank, table, pair, role, slot=None):
        asset = assets[bank]
        data = rom[asset['rom_start']:asset['rom_end']]
        base = asset['dram_dest']
        metadata, palette, image_metadata, image = words(data, pair - base, 4)
        if not base <= table < palette < image < pair < base + len(data):
            raise ValueError(f'invalid resource ordering for {bank:02X}/{pair:08X}')
        key = f'bank_{bank:02X}_{role}'
        if key not in contexts:
            contexts[key] = dict(key=key, bank=bank, role=role, slots=[], table=table,
                                 palette=palette, image=image, pair=pair,
                                 metadata=[metadata, image_metadata],
                                 geometry_start=pair + 16, geometry_end=base + len(data))
        c = contexts[key]
        if (c['table'], c['pair']) != (table, pair):
            raise ValueError('conflicting context')
        if slot is not None:
            c['slots'].append(slot)
        return key

    # Three adjacent 0x24-byte pointer arrays provide nine structurally valid slots.
    for slot in range(9):
        main = static(0x800827AC + slot * 4)
        optional = static(0x80082788 + slot * 4)
        asset = assets[main]
        data = rom[asset['rom_start']:asset['rom_end']]
        base = asset['dram_dest']
        description = static(0x8006E124 + slot * 4)
        desc = words(data, description - base, 4)
        cursor, pairs = desc[1] - base, []
        for _ in range(2):
            count = words(data, cursor)[0]
            if count > 32:
                raise ValueError('unexpected resource list length')
            pairs.extend(words(data, cursor + 4, count))
            cursor += 4 + count * 4
        if len(pairs) != 1:
            raise ValueError('multiple resource pairs need explicit handling')
        mk = add(main, desc[2], pairs[0], 'world', slot)
        prop_bank = main if optional == 0xFFFFFFFF else optional
        pk = add(prop_bank, static(0x8006E16C + slot * 4),
                 static(0x8006E148 + slot * 4), 'props', slot)
        if prop_bank == main:
            contexts[mk]['geometry_end'] = contexts[pk]['table']
        slots.append(dict(slot=slot, main_bank=main, companion_bank=prop_bank,
                          description=description, contexts=[mk, pk]))
    # Bank 24 contains multiple shared resources; do not assign its mesh records
    # to the first pair until their owning templates/region bounds are traced.
    return assets, list(contexts.values()), slots


def face_data(data, asset, rec, context):
    base = asset['dram_dest']
    vp, fp = rec['vertex_pointer'], rec['face_pointer']
    vc, fc = rec['vertex_count'], rec['face_count']
    normal_base = vp + vc * 12
    if not (context['geometry_start'] <= vp < normal_base <= context['geometry_end'] and
            context['geometry_start'] <= fp and
            fp + fc * 24 <= context['geometry_end'] and
            context['geometry_start'] <= base + rec['record_offset'] < context['geometry_end']):
        raise ValueError('geometry_outside_binding_region')
    # Some models share an earlier face array. Their packed normals still
    # follow vertices and end before the model header (LOD0 record - 0x1c).
    normal_end = fp if fp >= normal_base else base + rec['record_offset'] - 0x1C
    if max(vp, fp) < min(normal_base, fp + fc * 24):
        raise ValueError('overlapping_vertices_faces')
    vertices = list(struct.iter_unpack('>3f', data[vp-base:normal_base-base]))
    faces, normals, normal_bytes, min_dot = [], [], [], 1.0
    for i in range(fc):
        offset = fp - base + i * 24
        w = words(data, offset, 6)
        face, uv, key = decode_face(w, vc), decode_face_uv(w, vc), decode_face_material(w)
        p, material = key
        table_addr = context['table'] + p * 4
        if table_addr + 4 > context['palette']:
            raise ValueError('palette_selector_outside_table')
        palette = context['palette'] + words(data, table_addr - base)[0] * 2
        if not context['palette'] <= palette <= context['image'] - 32:
            raise ValueError('palette_outside_palette_region')
        if context['image'] + (material + max(t for s, t in uv) + 1) * 128 > context['pair']:
            raise ValueError('image_rows_outside_image_region')
        ni = struct.unpack_from('>H', data, offset + 12)[0]
        np = normal_base + ni * 4
        if not normal_base <= np <= normal_end - 4:
            raise ValueError('normal_outside_normal_region')
        raw = data[np-base:np-base+4]
        _, z, y, x = struct.unpack('>4b', raw)
        length = math.hypot(x, y, z)
        if not length:
            raise ValueError('zero_source_normal')
        normal = (x / length, y / length, -z / length)
        # Check the packed plane normal against each non-degenerate emitted triangle.
        for order in (((1, 0, 2),) if len(face) == 3 else ((1, 0, 3), (1, 3, 2))):
            a, b, c = [(vertices[face[j]][0], vertices[face[j]][1], -vertices[face[j]][2]) for j in order]
            u, v = [b[j]-a[j] for j in range(3)], [c[j]-a[j] for j in range(3)]
            cross = (u[1]*v[2]-u[2]*v[1], u[2]*v[0]-u[0]*v[2], u[0]*v[1]-u[1]*v[0])
            size = math.hypot(*cross)
            if size > 1e-8:
                min_dot = min(min_dot, sum(cross[j]*normal[j] for j in range(3))/size)
        normals.append(normal)
        normal_bytes.append(raw)
        faces.append((face, uv, key))
    return vertices, faces, normals, b''.join(normal_bytes), min_dot


def export(rom, source, output, audit_only=False, extra_contexts=()):
    old = json.loads(source.read_text())
    digest = hashlib.sha256(rom).hexdigest()
    if old['rom_sha256'] != digest:
        raise ValueError('source manifest uses another ROM')
    assets, contexts, slots = contexts_from_rom(rom)
    contexts.extend(extra_contexts)
    output.mkdir(parents=True, exist_ok=False)
    by_bank = defaultdict(list)
    for ctx in contexts:
        by_bank[ctx['bank']].append(ctx)
    records, unresolved, totals = [], [], Counter()
    for bank_row in old['assets']:
        bank = int(bank_row['asset'], 16)
        asset = assets[bank]
        data = rom[asset['rom_start']:asset['rom_end']]
        grouped = defaultdict(list)
        for rec in bank_row['candidates']:
            valid, errors = [], []
            for ctx in by_bank[bank]:
                try:
                    decoded = face_data(data, asset, rec, ctx)
                    valid.append((ctx, decoded))
                except ValueError as e:
                    errors.append(f"{ctx['key']}: {e}")
            if len(valid) != 1:
                unresolved.append(dict(bank=bank, record_offset=rec['record_offset'],
                                       previous_file=rec['file'], reasons=errors or ['no_code_derived_binding'],
                                       valid_contexts=len(valid)))
                continue
            ctx, decoded = valid[0]
            grouped[ctx['key']].append((rec, decoded))
        for ctx in by_bank[bank]:
            entries = grouped[ctx['key']]
            if not entries:
                continue
            prefix = ('selection_' + '_'.join(f'{s:02d}' for s in ctx['slots'])) if ctx['slots'] else 'shared'
            folder = output / prefix / ctx['key']
            specs = {}
            for _, (_, faces, _, _, _) in entries:
                for _, uv, key in faces:
                    s, t = zip(*uv)
                    bounds = [int(min(s)), int(min(t)), int(max(s)), int(max(t))]
                    if key in specs:
                        a = specs[key]
                        bounds = [min(a[0],bounds[0]),min(a[1],bounds[1]),max(a[2],bounds[2]),max(a[3],bounds[3])]
                    specs[key] = bounds
            tiles, regions = [], []
            for key, (left, top, right, bottom) in sorted(specs.items()):
                palette = ctx['palette'] + words(data, ctx['table']-asset['dram_dest']+key[0]*4)[0]*2
                image = ctx['image'] + key[1]*128
                po, io = palette-asset['dram_dest'], image-asset['dram_dest']
                rgba = decode_ci4(data[io:io+(bottom+1)*128], data[po:po+32])
                tile = Image.frombytes('RGBA',(256,bottom+1),rgba).crop((left,top,right+1,bottom+1))
                tiles.append((key,tile))
                regions.append(dict(palette_selector=key[0], image_row=key[1], palette_address=palette,
                                    image_address=image, source_bounds=[left,top,right,bottom],
                                    rgba_sha256=hashlib.sha256(tile.tobytes()).hexdigest()))
            atlas, positions = pack_tiles(tiles)
            converted = {}
            for region, (key, tile) in zip(regions, tiles):
                x,y = positions[key]
                left,top,right,bottom = specs[key]
                converted[key] = dict(left=left, top=top, right=right, bottom=bottom,
                                      atlas_x=x, atlas_y=y, atlas_width=atlas.width,
                                      atlas_height=atlas.height, name='atlas')
                region['atlas_rectangle'] = [x,y,tile.width,tile.height]
                if atlas.crop((x,y,x+tile.width,y+tile.height)).tobytes() != tile.tobytes():
                    raise ValueError('atlas changed texels')
            if not audit_only:
                folder.mkdir(parents=True)
                atlas.save(folder/'atlas.png')
            emitted, rows = {}, []
            for rec, (vertices, faces, normals, raw_normals, min_dot) in entries:
                identity = hashlib.sha256(bytes.fromhex(rec['sha256'])+raw_normals).hexdigest()
                if identity not in emitted:
                    path = folder/f'parts_{len(emitted)//100:03d}'/f"record_{rec['record_offset']:06X}.obj"
                    if not audit_only:
                        path.parent.mkdir(exist_ok=True)
                        material = f"{ctx['key']}_{path.stem}"
                        path.with_suffix('.mtl').write_text(
                            f'newmtl {material}\nKd 1 1 1\nKa 0 0 0\nKs 0 0 0\n'
                            'Ns 0\nd 1\nillum 1\nmap_Kd ../atlas.png\n')
                        mesh_specs = {key: dict(spec, name=material) for key, spec in converted.items()}
                        with path.open('w') as f:
                            f.write('# Source-local mesh; default resource binding, not scene placement.\n'
                                    f'mtllib {path.with_suffix(".mtl").name}\n')
                            write_mesh(f,path.stem,vertices,faces,mesh_specs,1,1,'source',normals,1)
                    emitted[identity] = str(path.relative_to(output))
                rows.append(dict(record_offset=rec['record_offset'], file=emitted[identity],
                                 source_sha256=rec['sha256'], normal_sha256=hashlib.sha256(raw_normals).hexdigest(),
                                 minimum_normal_dot=min_dot, face_count=rec['face_count'], vertex_count=rec['vertex_count']))
            records.append(dict(context=ctx, unique_meshes=len(emitted), source_records=len(rows),
                                atlas_size=list(atlas.size), regions=regions, records=rows))
            totals['exported_unique_meshes'] += len(emitted)
            totals['bound_source_records'] += len(rows)
            print(f"{ctx['key']}: {len(rows)} records, {len(emitted)} unique; {atlas.size}; min normal dot {min(r['minimum_normal_dot'] for r in rows):.4f}",flush=True)
    report = dict(rom_sha256=digest, audit_only=audit_only, totals=dict(totals),
                  material_layout='one adjacent MTL and unique material name per OBJ; shared atlas PNG per resource group',
                  unresolved_count=len(unresolved), code_evidence=EVIDENCE, loader_slots=slots,
                  groups=records, unresolved=unresolved,
                  limitations=['Structural mesh candidates, not assembled or placed levels.',
                               'Slot numbers are loader table indices, not identified level names; runtime use of slots 6-8 not established.',
                               'Default resource binding only: instance palette overrides (including +0x20 in 8000F17C) are not reconstructed.',
                               'Bank-region membership is structural evidence; every mesh was not traced from a live object instance.',
                               'RGBA atlas retains texels, not original CI4 indices; ROM and metadata remain authoritative.',
                               'OBJ/MTL does not reproduce RDP filtering, per-face clamp, alpha combine or lighting.',
                               'Unresolved records remain in the previous untextured export; no guessed replacements.'])
    (output/'manifest.json').write_text(json.dumps(report,indent=2)+'\n')
    (output/'README.txt').write_text('NON-VEHICLE CODE-BOUND ATLAS EXPORT\n\n'
        'selection_NN folders use numeric resource-loader table slots, not guessed level names.\n'
        'Shared companion banks list both slots. Each group has one palette-resolved atlas PNG.\n'
        'Each OBJ has its own adjacent MTL and unique material name referencing ../atlas.png.\n'
        'parts_NNN folders contain at most 100 OBJ files. Keep relative folder paths intact.\n'
        'Normals are normalized packed source face normals, not generated smooth normals.\n'
        'Source local coordinates X,Y,-Z; original triangle split; source UV texel-center conversion.\n'
        'Default palettes only; instance-specific palette overrides and placement are not resolved.\n'
        'manifest.json records code evidence, exact addresses, all source occurrences and exclusions.\n'
        'Unresolved records are deliberately omitted; consult their previous_file in the old export.\n')
    print(dict(totals), 'unresolved', len(unresolved))
    return report


if __name__ == '__main__':
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('rom', type=Path)
    p.add_argument('--source', type=Path, default=Path('assets/nonvehicle_obj_test/manifest.json'))
    p.add_argument('--output', type=Path, default=Path('assets/nonvehicle_atlas_per_obj_test'))
    p.add_argument('--audit-only', action='store_true')
    a = p.parse_args()
    export(a.rom.read_bytes(), a.source, a.output, a.audit_only)
