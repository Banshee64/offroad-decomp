#!/usr/bin/env python3
"""Export validated static LOD0 vehicle body and wheel geometry as OBJ files.

The body uses the recovered 27-entry grouped face table.  Wheel locations and
models come from the same static descriptor consumed by func_80044598 and
func_8001364C.  The retail renderer applies additional runtime transforms, so
these files preserve a static pose rather than the animated in-game pose.
Coordinates are converted to right-handed OBJ space and faces use the retail
triangle corner order, with their original material and UV associations.
"""
from __future__ import annotations

import argparse
import json
import math
import os
import struct
from pathlib import Path

from validate_vehicle_asset_layout import (
    MODEL_DESCRIPTORS,
    face_is_plausible,
    find_descriptor,
    inspect_indirect_face_table,
    read_assets,
)


BODY_ASSETS = tuple(asset for asset, pointer in MODEL_DESCRIPTORS.items()
                    if pointer is not None and asset not in (0x08, 0x09, 0x0A, 0x0B))
UV_MODES = ("source", "mirror_u", "mirror_v", "mirror_uv")


def read_lod(payload: bytes, dram_dest: int, model_pointer: int, lod: int) -> tuple[int, int, int, int]:
    """Return LOD vertex count/pointer and face count/pointer from a model."""
    model_offset = model_pointer - dram_dest
    if model_offset < 0 or model_offset + 0x58 > len(payload):
        raise ValueError(f"model pointer 0x{model_pointer:08X} is outside its asset")
    vertex_last, vertex_pointer, _, face_last, face_pointer = struct.unpack_from(
        ">5I", payload, model_offset + 0x1C + lod * 0x14)
    vertex_offset = vertex_pointer - dram_dest
    if vertex_offset < 0 or vertex_offset + (vertex_last + 1) * 12 > len(payload):
        raise ValueError(f"LOD{lod} vertex table is outside its asset")
    return vertex_last + 1, vertex_pointer, face_last + 1, face_pointer


def decode_face(words: tuple[int, ...], vertex_count: int) -> tuple[int, ...]:
    if not face_is_plausible(words, (vertex_count - 1) * 3):
        raise ValueError("face record violates the renderer index contract")
    raw = (words[4] & 0xFFFF, words[4] >> 16, words[5] & 0xFFFF, words[5] >> 16)
    indices = tuple(value // 3 for value in raw)
    return indices[:3] if indices[3] == indices[0] else indices


def decode_face_uv(words: tuple[int, ...], vertex_count: int) -> tuple[tuple[float, float], ...]:
    """Decode the renderer's per-corner S/T byte pairing in texel units."""
    descriptor = struct.pack(">6I", *words)
    indices = decode_face(words, vertex_count)
    s_offsets = (7, 5, 11, 9)
    t_offsets = (6, 4, 10, 8)
    return tuple((descriptor[s_offsets[index]], descriptor[t_offsets[index]])
                 for index in range(len(indices)))


def decode_face_material(words: tuple[int, ...]) -> tuple[int, int]:
    descriptor = struct.pack(">6I", *words)
    return descriptor[1], struct.unpack_from(">H", descriptor, 14)[0]


def read_vertices(payload: bytes, dram_dest: int, pointer: int, count: int) -> list[tuple[float, float, float]]:
    offset = pointer - dram_dest
    return [struct.unpack_from(">3f", payload, offset + index * 12) for index in range(count)]


def direct_faces(payload: bytes, dram_dest: int, pointer: int, count: int,
                 vertex_count: int):
    offset = pointer - dram_dest
    if offset < 0 or offset + count * 24 > len(payload):
        raise ValueError("direct face table is outside its asset")
    faces = []
    for index in range(count):
        words = struct.unpack_from(">6I", payload, offset + index * 24)
        faces.append((decode_face(words, vertex_count), decode_face_uv(words, vertex_count),
                      decode_face_material(words)))
    return faces


def grouped_body_faces(payload: bytes, asset: dict[str, int], pointer: int,
                       declared_count: int, vertex_count: int):
    """Decode all geometric records from a validated body LOD0 group table."""
    layout = inspect_indirect_face_table(payload, asset, pointer, declared_count)
    if not layout["valid"]:
        raise ValueError("body LOD0 grouped table failed validation: " + "; ".join(layout["errors"]))
    faces = []
    markers = 0
    for group in layout["groups"]:
        start = int(group["offset"], 16)
        for record in range(group["record_count"]):
            offset = start + record * 0x1C
            marker = struct.unpack_from(">h", payload, offset)[0]
            if -4 <= marker <= -1:
                markers += 1
                continue
            words = struct.unpack_from(">6I", payload, offset)
            faces.append((decode_face(words, vertex_count), decode_face_uv(words, vertex_count),
                          decode_face_material(words)))
    return faces, markers


def collect_material_specs(face_sets) -> dict[tuple[int, int], dict[str, int]]:
    specs: dict[tuple[int, int], dict[str, int]] = {}
    for faces in face_sets:
        for _, uv, key in faces:
            spec = specs.setdefault(key, {"left": 256, "top": 256, "right": 0, "bottom": 0})
            spec["left"] = min(spec["left"], *(s for s, _ in uv))
            spec["top"] = min(spec["top"], *(t for _, t in uv))
            spec["right"] = max(spec["right"], *(s for s, _ in uv))
            spec["bottom"] = max(spec["bottom"], *(t for _, t in uv))
    return specs


def read_face_normals(payload, asset, model_pointer, grouped=False):
    """Read packed face-plane normals following the LOD0 vertex stream."""
    count, vertices, face_count, faces = read_lod(payload, asset['dram_dest'], model_pointer, 0)
    normal_base = vertices - asset['dram_dest'] + count * 12
    offsets = []
    if grouped:
        layout = inspect_indirect_face_table(payload, asset, faces, face_count)
        if not layout['valid']:
            raise ValueError('invalid normal-index group table')
        for group in layout['groups']:
            for index in range(group['record_count']):
                offset = int(group['offset'], 16) + index * 28
                if not -4 <= struct.unpack_from('>h', payload, offset)[0] <= -1:
                    offsets.append(offset)
    else:
        offsets = [faces - asset['dram_dest'] + index * 24 for index in range(face_count)]
    normals = []
    for offset in offsets:
        index = struct.unpack_from('>H', payload, offset + 12)[0]
        position = normal_base + index * 4
        if not 0 <= position <= len(payload) - 4:
            raise ValueError('packed normal lies outside asset')
        _, z, y, x = struct.unpack_from('>4b', payload, position)
        length = math.hypot(x, y, z)
        if not length:
            raise ValueError('zero packed face normal')
        normals.append((x / length, y / length, -z / length))
    return normals


def write_material_library(destination: Path, asset_id: int,
                           specs: dict[tuple[int, int], dict[str, int]], atlas=None) -> Path:
    mtl_path = destination.with_suffix(".mtl")
    if atlas is not None and 'regions' in atlas:
        texture = Path(os.path.relpath(atlas['image'], destination.parent)).as_posix()
        for key, spec in specs.items():
            spec.update(atlas['regions'][key])
            spec.update(name='vehicle_atlas', atlas_width=atlas['width'],
                        atlas_height=atlas['height'])
        mtl_path.write_text('# One palette-resolved RGBA atlas; static appearance.\n'
                            'newmtl vehicle_atlas\nKd 1 1 1\nKa 0 0 0\nKs 0 0 0\n'
                            'Ns 0\nd 1\nillum 1\n' + f'map_Kd {texture}\n')
        return mtl_path
    assets_root = next((parent for parent in destination.parents if parent.name == "assets"),
                       destination.parent.parent)
    texture_directory = assets_root / "vehicle_material_tiles"
    manifest = json.loads((texture_directory / 'manifest.json').read_text())
    vehicle = next(v for v in manifest['vehicles'] if int(v['asset'], 16) == asset_id)
    crops = {(p['palette_selector'], p['material_index']): p for p in vehicle['previews']}
    with mtl_path.open("w") as stream:
        stream.write("# Diagnostic material bindings recovered from Off Road Challenge N64 LOD0 faces.\n")
        stream.write("# Local CI4 images; alpha, filtering, and tile state remain unresolved.\n\n")
        for (palette_selector, material_index), spec in sorted(specs.items()):
            texture_name = (f"vehicle_{asset_id:02X}_material_{material_index:04X}_"
                            f"palette_{palette_selector:02X}.png")
            texture_path = texture_directory / texture_name
            if not texture_path.is_file():
                raise ValueError(f"missing material preview: {texture_path}")
            crop = crops[(palette_selector, material_index)]
            header = texture_path.read_bytes()[:24]
            if header[:8] != b'\x89PNG\r\n\x1a\n':
                raise ValueError(f'invalid PNG: {texture_path}')
            width, height = struct.unpack('>II', header[16:24])
            if (width, height) != (crop['width'], crop['height']):
                raise ValueError(f'crop dimensions disagree with PNG: {texture_path}')
            spec.update(crop['uv_bounds_texels'])
            if atlas is not None:
                texture_path = atlas['images'][palette_selector]
                spec.update(left=0, right=255, top=-material_index,
                            bottom=atlas['height'] - material_index - 1)
            spec["name"] = f"mat_{material_index:04X}_palette_{palette_selector:02X}"
            spec["texture"] = Path(os.path.relpath(texture_path, destination.parent))
            stream.write(f"newmtl {spec['name']}\nKd 1.0 1.0 1.0\nKa 0.0 0.0 0.0\n")
            stream.write(f"Ks 0.0 0.0 0.0\nNs 0.0\nd 1.0\nillum 1\nmap_Kd {spec['texture'].as_posix()}\n\n")
    return mtl_path


def write_mesh(stream, name: str, vertices: list[tuple[float, float, float]],
               faces, specs: dict[tuple[int, int], dict[str, int]], base_index: int, base_uv_index: int,
               uv_mode: str, normals, base_normal_index: int,
               translate: tuple[float, float, float] = (0.0, 0.0, 0.0)) -> tuple[int, int]:
    stream.write(f"o {name}\n")
    stream.write("s off\n")
    if len(normals) != len(faces):
        raise ValueError('face/normal count mismatch')
    for x, y, z in normals:
        stream.write(f"vn {x:.9g} {y:.9g} {z:.9g}\n")
    for x, y, z in vertices:
        # Convert positive-depth source coordinates to right-handed OBJ space.
        stream.write(f"v {x + translate[0]:.9g} {y + translate[1]:.9g} {-(z + translate[2]):.9g}\n")
    # Each map_Kd is a UV-bounded crop from a 256-texel CI4 source row. The
    # source mode preserves recovered U and converts V to OBJ's bottom-up form.
    for _, uv, key in faces:
        spec = specs[key]
        for s, t in uv:
            u, v = crop_uv(s, t, spec)
            if uv_mode in ("mirror_u", "mirror_uv"):
                u = 1.0 - u
            if uv_mode in ("mirror_v", "mirror_uv"):
                v = 1.0 - v
            stream.write(f"vt {u:.9g} {v:.9g}\n")
    uv_index = base_uv_index
    current_material = None
    for face_index, (face, uv, key) in enumerate(faces):
        material = specs[key]["name"]
        if material != current_material:
            stream.write(f"usemtl {material}\n")
            current_material = material
        # 80014158 emits BF00/00020004 or B1020006/00020604.
        # Keep source corner/UV pairs together, including the quad's 1--3 diagonal.
        triangles = ((1, 0, 2),) if len(face) == 3 else ((1, 0, 3), (1, 3, 2))
        for triangle in triangles:
            stream.write("f " + " ".join(
                f"{base_index + face[index]}/{uv_index + index}/{base_normal_index + face_index}"
                for index in triangle) + "\n")
        uv_index += len(uv)
    stream.write("\n")
    return base_index + len(vertices), uv_index


def crop_uv(s, t, spec):
    """Adapt source texel coordinates to normalized image pixel centers."""
    width = spec['right'] - spec['left'] + 1
    height = spec['bottom'] - spec['top'] + 1
    if width <= 0 or height <= 0:
        raise ValueError('invalid material crop extent')
    if not (spec['left'] <= s <= spec['right'] and spec['top'] <= t <= spec['bottom']):
        raise ValueError('face UV outside material crop')
    if 'atlas_width' in spec:
        return ((spec['atlas_x'] + s - spec['left'] + 0.5) / spec['atlas_width'],
                1.0 - (spec['atlas_y'] + t - spec['top'] + 0.5) / spec['atlas_height'])
    return ((s - spec['left'] + 0.5) / width,
            1.0 - (t - spec['top'] + 0.5) / height)


def export_vehicle(rom: bytes, asset_id: int, destination: Path, uv_mode: str = "source", atlas=None) -> dict:
    if uv_mode not in UV_MODES:
        raise ValueError(f"unknown UV mode {uv_mode}")
    assets = read_assets(rom)
    asset = assets[asset_id]
    payload = rom[asset["rom_start"]:asset["rom_end"]]
    descriptor_pointer = MODEL_DESCRIPTORS[asset_id]
    descriptor_offset = find_descriptor(payload, asset, descriptor_pointer)
    if descriptor_offset is None:
        raise ValueError(f"asset {asset_id:02X} has no validated body descriptor")
    descriptor = struct.unpack_from(">17I", payload, descriptor_offset)

    body_vertices_count, body_vertex_pointer, body_faces_count, body_face_pointer = read_lod(
        payload, asset["dram_dest"], descriptor[1], 0)
    body_vertices = read_vertices(payload, asset["dram_dest"], body_vertex_pointer, body_vertices_count)
    body_faces, wheel_markers = grouped_body_faces(
        payload, asset, body_face_pointer, body_faces_count, body_vertices_count)
    body_normals = read_face_normals(payload, asset, descriptor[1], grouped=True)

    aux_offset = descriptor[3] - asset["dram_dest"]
    if aux_offset < 0 or aux_offset + 8 > len(payload):
        raise ValueError("wheel Y-offset table is outside the body asset")
    front_y, rear_y = struct.unpack_from(">2f", payload, aux_offset)
    wheel_models = (descriptor[6], descriptor[7], descriptor[10], descriptor[11])
    wheel_x = tuple(struct.unpack(">f", struct.pack(">I", descriptor[index]))[0]
                    for index in (12, 13, 14, 15))
    wheel_y = (front_y, front_y, rear_y, rear_y)
    wheel_height = tuple(struct.unpack(">f", struct.pack(">I", descriptor[index]))[0]
                        for index in (4, 4, 8, 8))

    wheels = []
    for slot, model_pointer in enumerate(wheel_models):
        count, vertex_pointer, face_count, face_pointer = read_lod(
            payload, asset["dram_dest"], model_pointer, 0)
        vertices = read_vertices(payload, asset["dram_dest"], vertex_pointer, count)
        faces = direct_faces(payload, asset["dram_dest"], face_pointer, face_count, count)
        wheels.append({
            "slot": slot,
            "model_pointer": f"0x{model_pointer:08X}",
            "translation": [wheel_x[slot], wheel_y[slot], wheel_height[slot]],
            "vertices": vertices,
            "faces": faces,
            "normals": read_face_normals(payload, asset, model_pointer),
        })

    destination.parent.mkdir(parents=True, exist_ok=True)
    specs = collect_material_specs([body_faces] + [wheel["faces"] for wheel in wheels])
    material_path = write_material_library(destination, asset_id, specs, atlas)
    with destination.open("w") as stream:
        stream.write("# Off Road Challenge N64: validated static LOD0 vehicle diagnostic export\n")
        stream.write(f"# Body asset 0x{asset_id:02X}; grouped body plus four descriptor-linked wheels.\n")
        stream.write(f"mtllib {material_path.name}\n")
        stream.write("# Right-handed OBJ: (x,y,-z), including wheel translations; retail triangle corner order.\n")
        stream.write(f"# UV mode: {uv_mode}; normalized to recovered material crops.\n")
        stream.write("# Runtime rotations and final RDP tile behavior remain unresolved.\n\n")
        base_index, base_uv_index = write_mesh(
            stream, "body_lod0", body_vertices, body_faces, specs, 1, 1, uv_mode, body_normals, 1)
        normal_index = 1 + len(body_normals)
        for wheel in wheels:
            base_index, base_uv_index = write_mesh(
                stream, f"wheel_{wheel['slot']}_lod0", wheel["vertices"], wheel["faces"],
                specs, base_index, base_uv_index, uv_mode, wheel['normals'], normal_index,
                tuple(wheel["translation"]))
            normal_index += len(wheel['normals'])

    return {
        "asset": f"0x{asset_id:02X}",
        "path": str(destination),
        "body": {"vertices": len(body_vertices), "faces": len(body_faces),
                 "uv_corners": sum(len(uv) for _, uv, _ in body_faces),
                 "group_records": body_faces_count, "wheel_markers": wheel_markers},
        "wheels": [{key: value for key, value in wheel.items() if key not in ("vertices", "faces", "normals")} |
                    {"vertices": len(wheel["vertices"]), "faces": len(wheel["faces"]),
                     "uv_corners": sum(len(uv) for _, uv, _ in wheel["faces"])}
                   for wheel in wheels],
        "materials": len({spec['name'] for spec in specs.values()}),
        "source_materials": len(specs),
        "texture_layout": "shared atlas" if atlas is not None else "material crops",
        "uv_sampling": "PNG pixel centers, inclusive image extents; sampler clamping is not guaranteed by OBJ/MTL",
        "normals": {"count": normal_index - 1, "source": "ROM packed face-plane normals, normalized and Z-reflected"},
        "coordinate_conversion": "source (x,y,z) -> OBJ (x,y,-z)",
        "triangulation": "retail corners: triangle (1,0,2); quad (1,0,3),(1,3,2)",
        "uv_mode": uv_mode,
        "caveat": "Static geometry, material selectors, CI4 crop bindings, and UVs are decoded; "
                  "runtime component rotation and final RDP tile orientation/state remain unresolved.",
    }


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("--assets", nargs="+", type=lambda value: int(value, 0), default=BODY_ASSETS)
    parser.add_argument("--uv-mode", choices=UV_MODES, default="source")
    args = parser.parse_args()
    rom = args.rom.read_bytes()
    manifest = []
    for asset_id in args.assets:
        if asset_id not in BODY_ASSETS:
            raise ValueError(f"asset {asset_id:02X} is not a validated vehicle body")
        path = args.output / f"vehicle_{asset_id:02X}_lod0_static.obj"
        record = export_vehicle(rom, asset_id, path, args.uv_mode)
        manifest.append(record)
        print(f"asset {asset_id:02X}: body {record['body']['vertices']} vertices, "
              f"{record['body']['faces']} faces; four wheels -> {path}")
    manifest_path = args.output / "manifest.json"
    manifest_path.write_text(json.dumps(manifest, indent=2) + "\n")
    print(f"manifest -> {manifest_path}")


if __name__ == "__main__":
    main()
