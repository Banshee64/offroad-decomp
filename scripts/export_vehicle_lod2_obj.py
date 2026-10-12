#!/usr/bin/env python3
"""Export verified direct LOD2 vehicle geometry as an OBJ validation aid.

This intentionally exports positions and topology only. It does not claim to
decode material, texture, wheel placement, or the grouped LOD0/1 trees.
"""
from __future__ import annotations

import argparse
import struct
from pathlib import Path

from validate_vehicle_asset_layout import (
    MODEL_DESCRIPTORS,
    face_is_plausible,
    find_descriptor,
    read_assets,
)


def export(rom: bytes, asset_id: int, destination: Path) -> tuple[int, int]:
    assets = read_assets(rom)
    asset = assets[asset_id]
    payload = rom[asset["rom_start"]:asset["rom_end"]]
    descriptor_offset = find_descriptor(payload, asset, MODEL_DESCRIPTORS[asset_id])
    if descriptor_offset is None:
        raise ValueError(f"asset {asset_id:02X} has no validated model descriptor")
    descriptor = struct.unpack_from(">17I", payload, descriptor_offset)
    submesh_offset = descriptor[1] - asset["dram_dest"]
    vertex_last, vertex_pointer, _, face_last, face_pointer = struct.unpack_from(
        ">5I", payload, submesh_offset + (7 + 2 * 5) * 4)
    vertex_offset = vertex_pointer - asset["dram_dest"]
    face_offset = face_pointer - asset["dram_dest"]
    vertices = [struct.unpack_from(">3f", payload, vertex_offset + index * 12)
                for index in range(vertex_last + 1)]
    faces = []
    for record_index in range(face_last + 1):
        words = struct.unpack_from(">6I", payload, face_offset + record_index * 24)
        if not face_is_plausible(words, vertex_last * 3):
            raise ValueError(f"asset {asset_id:02X} LOD2 face {record_index} violates renderer contract")
        encoded = (words[4] & 0xFFFF, words[4] >> 16,
                   words[5] & 0xFFFF, words[5] >> 16)
        indices = tuple(value // 3 for value in encoded)
        # Retail treats a repeated fourth projected record as a triangle.
        faces.append(indices[:3] if indices[3] == indices[0] else indices)
    destination.parent.mkdir(parents=True, exist_ok=True)
    with destination.open("w") as stream:
        stream.write("# Off Road Challenge N64: validated direct LOD2 geometry\n")
        stream.write(f"# Asset 0x{asset_id:02X}; {len(vertices)} vertices; {len(faces)} faces\n")
        stream.write("# No material/UV claim. Grouped LOD0/1 and wheel transforms are excluded.\n\n")
        for x, y, z in vertices:
            stream.write(f"v {x:.9g} {y:.9g} {z:.9g}\n")
        stream.write("\n")
        for face in faces:
            stream.write("f " + " ".join(str(index + 1) for index in face) + "\n")
    return len(vertices), len(faces)


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("--assets", nargs="+", type=lambda value: int(value, 0), default=(0x03, 0x13))
    args = parser.parse_args()
    rom = args.rom.read_bytes()
    for asset_id in args.assets:
        if asset_id not in MODEL_DESCRIPTORS:
            raise ValueError(f"asset {asset_id:02X} is outside the validated vehicle set")
        path = args.output / f"vehicle_{asset_id:02X}_lod2_direct.obj"
        vertices, faces = export(rom, asset_id, path)
        print(f"asset {asset_id:02X}: {vertices} vertices, {faces} faces -> {path}")


if __name__ == "__main__":
    main()
