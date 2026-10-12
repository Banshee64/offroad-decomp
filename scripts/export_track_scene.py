#!/usr/bin/env python3
"""Recover section/object placement records from the retail level directories."""
import argparse
from collections import Counter
import hashlib
import json
import math
from pathlib import Path
import struct

from export_nonvehicle_atlas import contexts_from_rom


def rigid_kind(flags):
    # Branch order from 800120D4. Other branches depend on camera/special state.
    if flags & (4 | 2 | 0x2008):
        return None
    if flags & 1:
        return 'translation'
    if flags & 0x10:
        return 'yaw'
    return None


def assemble(scene, mesh_root, output, runtime):
    folder = output/f"selection_{scene['slot']:02d}"
    folder.mkdir(parents=True,exist_ok=True)
    obj = folder/f"track_{scene['slot']:02d}_rigid.obj"
    material = f"track_{scene['slot']:02d}_atlas"
    cache, seen, exported, skipped = {}, {}, [], []
    counts = [0,0,0]
    atlas_path = None
    with obj.open('w') as f:
        f.write('# Partial rigid scene; not a complete rendered level.\n'
                f'mtllib {obj.with_suffix(".mtl").name}\nusemtl {material}\ns off\n')
        for instance in scene['instances']:
            kind = rigid_kind(instance['flags'])
            mesh = instance['lods'][0]['mesh_file']
            if kind is None or mesh is None:
                skipped.append(dict(source_address=instance['source_address'],origin=instance['origin'],
                                    reason='special_transform' if kind is None else 'lod0_not_in_mesh_export'))
                continue
            # Section visibility lists repeat objects. Keep occurrences in the
            # scene manifest, but do not overlay byte-identical object records.
            key = tuple(instance['source_words'])
            if key in seen:
                exported[seen[key]]['occurrences'].append(instance['source_address'])
                continue
            if mesh not in cache:
                vertices,uvs,normals,faces = [],[],[],[]
                path = mesh_root/mesh
                for line in path.read_text().splitlines():
                    p = line.split()
                    if not p: continue
                    if p[0] == 'v': vertices.append(tuple(map(float,p[1:])))
                    elif p[0] == 'vt': uvs.append(line)
                    elif p[0] == 'vn': normals.append(tuple(map(float,p[1:])))
                    elif p[0] == 'f': faces.append([tuple(map(int,item.split('/'))) for item in p[1:]])
                cache[mesh] = vertices,uvs,normals,faces
                candidate = path.parent.parent/'atlas.png'
                if atlas_path is not None and candidate != atlas_path:
                    raise ValueError('mixed resource atlases need explicit material handling')
                atlas_path = candidate
            vertices,uvs,normals,faces = cache[mesh]
            sine,cosine = runtime.phase(instance['orientation_word']) if kind == 'yaw' else (0.0,1.0)
            px,py,pz = instance['position']
            name = f"{instance['origin']}_instance_{len(exported):05d}"
            f.write(f'o {name}\n')
            for x,y,z in vertices:
                # Inputs already use OBJ X,Y,-Z. Conjugate the retail basis by
                # that axis conversion; apply translation once, not twice.
                f.write(f'v {cosine*x-sine*z+px:.17g} {y+py:.17g} {sine*x+cosine*z-pz:.17g}\n')
            for line in uvs:
                f.write(line+'\n')
            for x,y,z in normals:
                nx,ny,nz = cosine*x-sine*z,y,sine*x+cosine*z
                length = math.hypot(nx,ny,nz)
                f.write(f'vn {nx/length:.9g} {ny/length:.9g} {nz/length:.9g}\n')
            for face in faces:
                f.write('f '+' '.join('/'.join(str(index+counts[j]) for j,index in enumerate(corner))
                                      for corner in face)+'\n')
            counts = [counts[0]+len(vertices),counts[1]+len(uvs),counts[2]+len(normals)]
            seen[key] = len(exported)
            exported.append(dict(name=name,source_address=instance['source_address'],mesh_file=mesh,
                                 kind=kind, sine=sine,cosine=cosine,position=instance['position'],
                                 vertex_count=len(vertices),triangle_count=len(faces),
                                 occurrences=[instance['source_address']]))
    if atlas_path is None:
        raise ValueError('no rigid meshes were resolved')
    (folder/'atlas.png').write_bytes(atlas_path.read_bytes())
    obj.with_suffix('.mtl').write_text(f'newmtl {material}\nKd 1 1 1\nKa 0 0 0\nKs 0 0 0\n'
                                     'Ns 0\nd 1\nillum 1\nmap_Kd atlas.png\n')
    return dict(file=str(obj.relative_to(output)),objects=exported,skipped=skipped,
                unique_instances=len(exported),included_occurrences=sum(len(e['occurrences']) for e in exported),
                vertices=counts[0],triangles=sum(e['triangle_count'] for e in exported))


def read_scene(rom, slot, asset, atlas_group):
    base = asset['dram_dest']
    data = rom[asset['rom_start']:asset['rom_end']]
    def words(address, count):
        offset = address-base
        if offset < 0 or offset+count*4 > len(data):
            raise ValueError(f'pointer outside bank: {address:08X} ({count} words)')
        return struct.unpack_from('>'+'I'*count,data,offset)
    header = words(slot['description'],18)
    directory, static_list = header[3:5]
    count, remainder = divmod(header[5]-directory,16)
    if remainder or not 0 < count <= 256 or count != header[6]:
        raise ValueError('section directory extent/count disagreement')
    meshes = {base+r['record_offset']:r for r in atlas_group['records']}
    placements = []
    def instance(address, origin, encoded):
        raw = words(address,9)
        xyz = struct.unpack('>3f',struct.pack('>3I',*raw[5:8]))
        if not all(math.isfinite(v) for v in xyz):
            raise ValueError('nonfinite object position')
        model = raw[1]
        lods = []
        for lod in range(3):
            geometry = model+0x1C+lod*0x14
            match = meshes.get(geometry)
            lods.append(dict(lod=lod, record_address=geometry,
                             mesh_file=match['file'] if match else None))
        placements.append(dict(source_address=address, origin=origin, encoded_id=encoded,
                               flags=raw[0], model=model, source_words=list(raw),
                               position=list(xyz), orientation_word=raw[8], lods=lods))
    sections = []
    for i in range(count):
        entry = words(directory+i*16,4)
        block = words(entry[3],17)
        n = block[16]
        if n > 10000:
            raise ValueError('implausible section instance count')
        sections.append(dict(index=i, directory_address=directory+i*16,
                             flags=entry[0], id=entry[1], packed_field=entry[2],
                             block_address=entry[3], instance_count=n))
        for j in range(n):
            instance(entry[3]+68+j*36,f'section_{i:03d}',
                     (entry[1]<<16)|0x8000|((n-1-j)<<24))
    n = words(static_list,1)[0]
    if n > 10000:
        raise ValueError('implausible persistent instance count')
    for i in range(n):
        pointer, encoded = words(static_list+4+i*8,2)
        instance(pointer,'persistent',encoded)
    return dict(slot=slot['slot'], bank=slot['main_bank'], description=slot['description'],
                header=list(header), sections=sections, instances=placements,
                summary=dict(sections=count, persistent_instances=n, instances=len(placements),
                             matched_lod0=sum(p['lods'][0]['mesh_file'] is not None for p in placements),
                             unique_models=len({p['model'] for p in placements}),
                             orientation_words=dict(Counter(hex(p['orientation_word']) for p in placements)),
                             flags=dict(Counter(hex(p['flags']) for p in placements))))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--rom',type=Path,default=Path('baseroms/offroad.us.z64'))
    parser.add_argument('--meshes',type=Path,default=Path('assets/nonvehicle_atlas_per_obj_test'))
    parser.add_argument('--output',type=Path,default=Path('assets/track_scene_test'))
    parser.add_argument('--assemble',action='store_true',help='Validate retail constructors and export the supported rigid LOD0 subset (requires Unicorn)')
    args = parser.parse_args()
    rom = args.rom.read_bytes()
    atlas = json.loads((args.meshes/'manifest.json').read_text())
    digest = hashlib.sha256(rom).hexdigest()
    if atlas['rom_sha256'] != digest:
        raise ValueError('mesh export ROM differs')
    assets, contexts, slots = contexts_from_rom(rom)
    groups = {g['context']['key']:g for g in atlas['groups']}
    scenes = [read_scene(rom,s,assets[s['main_bank']],groups[s['contexts'][0]]) for s in slots]
    args.output.mkdir(parents=True,exist_ok=True)
    verification = {}
    if args.assemble:
        from track_scene_runtime import RetailScene
        runtime = RetailScene(rom)
        checked = 0
        phases = set()
        for scene,s in zip(scenes,slots):
            asset = assets[s['main_bank']]
            checked += runtime.validate(scene,rom[asset['rom_start']:asset['rom_end']],asset['dram_dest'],
                                        groups[s['contexts'][0]]['context'])
            phases.update(p['orientation_word'] for p in scene['instances'] if rigid_kind(p['flags']) == 'yaw')
        for phase in sorted(phases):
            runtime.validate_yaw(phase)
        for scene in scenes:
            scene['export'] = assemble(scene,args.meshes,args.output,runtime)
        verification = dict(retail_constructor_instances=checked,retail_yaw_branches=len(phases),
                            scope='Initial object fields with visibility filters disabled; registration/state callbacks skipped. Real allocator, resource wrapper, constructors and yaw branch executed.')
    (args.output/'scene_manifest.json').write_text(json.dumps(dict(
        rom_sha256=digest, mesh_root=str(args.meshes.resolve()), scenes=scenes, verification=verification,
        evidence=['80048430 description[3]/[4]/[5]/[6] directory and persistent list',
                  '80048C14 passes section[3] and section[1] to 800493CC',
                  '800493CC: block[16] instances at block+68, stride 36',
                  '80049210: counted persistent (description pointer, encoded ID) list',
                  '80044510: description[1] -> object[0x54], description[0] -> flags'],
        limitations=['Initial ROM records, not a simulation of dynamic visibility or object state.',
                     'LOD0 pointer correspondence is checked against the previous mesh export.',
                     'Only translation/yaw rigid branches exported; billboard and special transforms omitted.',
                     'LOD0 subset; no claim of complete levels, collision, live visibility, animated props or instance palette overrides.',
                     'Identical nine-word object records are merged for the static OBJ, but all occurrences remain in this manifest.',
                     'Uses retail interpolated phase values; world arithmetic is offline floating point, not a bit-exact RDP simulation.']
    ),indent=2)+'\n')
    (args.output/'README.txt').write_text(
        'PARTIAL TRACK SCENE EXPORT\n\n'
        'selection_NN/track_NN_rigid.obj: initial rigid LOD0 geometry placed from ROM records.\n'
        'Each OBJ has an adjacent MTL and atlas.png. Numeric slots are not recovered level names.\n'
        'scene_manifest.json retains all section and persistent object records, raw source words,\n'
        'LOD links, transforms, exclusions, and retail execution validation counts.\n'
        'Only confirmed translation/yaw renderer paths are assembled. Billboard and special\n'
        'transform paths, unresolved LOD0 meshes, dynamic state and extra spawned props are omitted.\n'
        'All section records are considered together: this is not a gameplay visibility snapshot.\n'
        'Do not interpret the included-object percentage as level completeness or matching C coverage.\n'
        'Run scripts/check_track_scene.py after assembly for verification.json and track_overview.png.\n')
    for scene in scenes:
        print(scene['slot'],{k:v for k,v in scene['summary'].items() if k not in ('flags','orientation_words')},
              {k:v for k,v in scene.get('export',{}).items() if k not in ('objects','skipped')},flush=True)


if __name__ == '__main__':
    main()
