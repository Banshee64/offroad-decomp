#!/usr/bin/env python3
"""Report the validated LOD0 face material selectors for vehicle assets.

The renderer uses descriptor byte 1 to index a u32 palette-offset table at the
loaded asset base, then uses descriptor bytes 14:15 as a 128-byte texture-image
offset.  This script records those two independently recovered selectors for
the grouped bodies and their four direct wheel models.  It intentionally does
not assign a ROM texture file or infer texture dimensions.
"""
from __future__ import annotations

import argparse
import json
import struct
from pathlib import Path

from export_vehicle_lod0_obj import BODY_ASSETS, read_lod
from validate_vehicle_asset_layout import (
    MODEL_DESCRIPTORS,
    find_descriptor,
    in_asset,
    inspect_indirect_face_table,
    read_assets,
)


MAIN_RAM_BASE = 0x80000400
MAIN_ROM_START = 0x1000
VEHICLE_RESOURCE_REGISTRY = 0x8006E190


def ram_to_main_rom(address: int) -> int:
    return address - MAIN_RAM_BASE + MAIN_ROM_START


def resource_descriptor_pointer(rom: bytes, body_descriptor: int) -> int:
    """Find the static registry's resource pair for one vehicle template."""
    registry_offset = ram_to_main_rom(VEHICLE_RESOURCE_REGISTRY)
    for index in range(12):
        model_pointer, resource_pointer = struct.unpack_from(">II", rom, registry_offset + index * 16)
        if model_pointer == body_descriptor:
            return resource_pointer
    raise ValueError(f"vehicle descriptor 0x{body_descriptor:08X} has no resource registry entry")


def read_resource_pair(payload: bytes, asset: dict[str, int], pointer: int) -> dict[str, int]:
    """Read the primary/palette and secondary/texture addresses used by 80040DE8."""
    offset = pointer - asset["dram_dest"]
    if not in_asset(asset, pointer, 16) or offset + 16 > len(payload):
        raise ValueError(f"resource pair 0x{pointer:08X} is outside vehicle asset")
    primary_metadata, palette_base, secondary_metadata, texture_base = struct.unpack_from(">4I", payload, offset)
    if not in_asset(asset, palette_base) or not in_asset(asset, texture_base):
        raise ValueError("resource bases do not both resolve inside vehicle asset")
    return {
        "pointer": pointer,
        "primary_metadata": primary_metadata,
        "palette_base": palette_base,
        "secondary_metadata": secondary_metadata,
        "texture_base": texture_base,
    }


def selector_record(descriptor: bytes, palette_table: tuple[int, ...]) -> tuple[int, int, int, int]:
    palette_selector = descriptor[1]
    if palette_selector >= len(palette_table):
        raise ValueError(f"palette selector {palette_selector} exceeds inspected table")
    palette_offset_words = palette_table[palette_selector]
    material_index = struct.unpack_from(">H", descriptor, 14)[0]
    return palette_selector, palette_offset_words, material_index, material_index << 7


def body_descriptors(payload: bytes, asset: dict[str, int], pointer: int,
                     face_count: int) -> list[bytes]:
    layout = inspect_indirect_face_table(payload, asset, pointer, face_count)
    if not layout["valid"]:
        raise ValueError("invalid grouped body layout: " + "; ".join(layout["errors"]))
    records = []
    for group in layout["groups"]:
        start = int(group["offset"], 16)
        for index in range(group["record_count"]):
            offset = start + index * 0x1C
            marker = struct.unpack_from(">h", payload, offset)[0]
            if -4 <= marker <= -1:
                continue
            records.append(payload[offset:offset + 24])
    return records


def direct_descriptors(payload: bytes, dram_dest: int, pointer: int, count: int) -> list[bytes]:
    offset = pointer - dram_dest
    if offset < 0 or offset + count * 24 > len(payload):
        raise ValueError("wheel face table is outside its asset")
    return [payload[offset + index * 24:offset + (index + 1) * 24]
            for index in range(count)]


def summarize(records: list[bytes], palette_table: tuple[int, ...]) -> list[dict[str, int]]:
    usage: dict[tuple[int, int, int, int], dict[str, int]] = {}
    for record in records:
        key = selector_record(record, palette_table)
        fields = ((7, 6), (5, 4), (11, 10), (9, 8))
        uv = [(record[s], record[t]) for s, t in fields]
        entry = usage.setdefault(key, {"face_count": 0, "left": 256, "top": 256,
                                       "right": 0, "bottom": 0})
        entry["face_count"] += 1
        entry["left"] = min(entry["left"], *(s for s, _ in uv))
        entry["top"] = min(entry["top"], *(t for _, t in uv))
        entry["right"] = max(entry["right"], *(s for s, _ in uv))
        entry["bottom"] = max(entry["bottom"], *(t for _, t in uv))
    return [
        {
            "palette_selector": palette_selector,
            "palette_offset_words": palette_offset_words,
            "palette_byte_offset": palette_offset_words << 1,
            "material_index": material_index,
            "image_byte_offset": image_byte_offset,
            "face_count": entry["face_count"],
            "uv_bounds_texels": {
                "left": entry["left"], "top": entry["top"],
                "right": entry["right"], "bottom": entry["bottom"],
            },
        }
        for (palette_selector, palette_offset_words, material_index, image_byte_offset), entry
        in sorted(usage.items())
    ]


def report_vehicle(rom: bytes, asset_id: int) -> dict:
    assets = read_assets(rom)
    asset = assets[asset_id]
    payload = rom[asset["rom_start"]:asset["rom_end"]]
    descriptor_offset = find_descriptor(payload, asset, MODEL_DESCRIPTORS[asset_id])
    if descriptor_offset is None:
        raise ValueError(f"asset {asset_id:02X} has no validated body descriptor")
    descriptor = struct.unpack_from(">17I", payload, descriptor_offset)
    resource_pair = read_resource_pair(
        payload, asset, resource_descriptor_pointer(rom, MODEL_DESCRIPTORS[asset_id]))

    _, _, body_face_count, body_face_pointer = read_lod(payload, asset["dram_dest"], descriptor[1], 0)
    body = body_descriptors(payload, asset, body_face_pointer, body_face_count)
    wheel_models = (descriptor[6], descriptor[7], descriptor[10], descriptor[11])
    wheels = []
    all_records = list(body)
    max_palette_selector = max(record[1] for record in body)
    for slot, model_pointer in enumerate(wheel_models):
        _, _, face_count, face_pointer = read_lod(payload, asset["dram_dest"], model_pointer, 0)
        records = direct_descriptors(payload, asset["dram_dest"], face_pointer, face_count)
        all_records.extend(records)
        max_palette_selector = max(max_palette_selector, *(record[1] for record in records))
        wheels.append((slot, model_pointer, records))

    table_count = max_palette_selector + 1
    palette_table = struct.unpack_from(f">{table_count}I", payload)
    max_palette_offset_words = max(palette_table)
    max_material_index = max(struct.unpack_from(">H", record, 14)[0] for record in all_records)
    palette_end = resource_pair["palette_base"] + (max_palette_offset_words << 1)
    image_last_start = resource_pair["texture_base"] + (max_material_index << 7)
    if not in_asset(asset, palette_end) or not in_asset(asset, image_last_start):
        raise ValueError("selected palette or image base escapes the vehicle asset")
    return {
        "asset": f"0x{asset_id:02X}",
        "descriptor": f"0x{MODEL_DESCRIPTORS[asset_id]:08X}",
        "palette_table": {
            "asset_offset": "0x0",
            "entry_count_used": table_count,
            "entries_words": list(palette_table),
            "evidence": "owner+0x48 indexed by descriptor[1], then selected word << 1",
        },
        "image_selector": {
            "descriptor_offset": "0x0E",
            "stride_bytes": 128,
            "evidence": "descriptor[14:16] << 7 added to owner+0x50",
        },
        "resource_pair": {
            "registry": f"0x{VEHICLE_RESOURCE_REGISTRY:08X}",
            "descriptor": f"0x{resource_pair['pointer']:08X}",
            "palette_base": f"0x{resource_pair['palette_base']:08X}",
            "texture_base": f"0x{resource_pair['texture_base']:08X}",
            "primary_metadata": f"0x{resource_pair['primary_metadata']:08X}",
            "secondary_metadata": f"0x{resource_pair['secondary_metadata']:08X}",
            "max_selected_palette_address": f"0x{palette_end:08X}",
            "max_selected_image_address": f"0x{image_last_start:08X}",
            "evidence": "80040DE8 returns primary to owner+0x4C and stores secondary at owner+0x50; 80014158 uses those as palette and image bases.",
        },
        "body": {"face_count": len(body), "material_uses": summarize(body, palette_table)},
        "wheels": [
            {"slot": slot, "model_pointer": f"0x{model_pointer:08X}",
             "face_count": len(records), "material_uses": summarize(records, palette_table)}
            for slot, model_pointer, records in wheels
        ],
        "combined_material_uses": summarize(all_records, palette_table),
    }


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("--assets", nargs="+", type=lambda value: int(value, 0), default=BODY_ASSETS)
    args = parser.parse_args()
    rom = args.rom.read_bytes()
    records = [report_vehicle(rom, asset_id) for asset_id in args.assets]
    args.output.parent.mkdir(parents=True, exist_ok=True)
    args.output.write_text(json.dumps(records, indent=2) + "\n")
    for record in records:
        print(f"{record['asset']}: {record['body']['face_count']} body faces, "
              f"{len(record['combined_material_uses'])} palette/material pairs -> {args.output}")


if __name__ == "__main__":
    main()
