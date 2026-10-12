#!/usr/bin/env python3
"""Validate the recovered vehicle descriptor and face layout in a ROM.

This intentionally emits metadata only.  It checks pointer relationships,
LOD stride fields, source-vertex alignment, and face records without treating
heuristic face scans as a complete model export.
"""

from __future__ import annotations

import argparse
import hashlib
import json
import struct
from pathlib import Path


ASSET_TABLE_ROM = 0x06E310
ASSET_COUNT = 0x29
ENTRY_SIZE = 0x10

# These descriptor addresses were recovered from the earlier model analysis
# and are validated below against the current ROM asset table.
MODEL_DESCRIPTORS = {
    0x03: 0x8016E2B0,
    0x08: None,
    0x09: None,
    0x0A: None,
    0x0B: None,
    0x0C: 0x80194830,
    0x11: 0x80192D64,
    0x13: 0x80182694,
    0x19: 0x801810DC,
    0x1B: 0x801A6A60,
    0x1D: 0x801A6444,
    0x26: 0x801703B0,
}


def read_assets(rom: bytes) -> dict[int, dict[str, int]]:
    assets = {}
    for index in range(ASSET_COUNT):
        start, end, dram, flags = struct.unpack_from(
            ">IIII", rom, ASSET_TABLE_ROM + index * ENTRY_SIZE)
        assets[index] = {"rom_start": start, "rom_end": end, "dram_dest": dram,
                         "size": end - start, "flags": flags}
    return assets


def in_asset(asset: dict[str, int], pointer: int, length: int = 4) -> bool:
    offset = pointer - asset["dram_dest"]
    return 0 <= offset and offset + length <= asset["size"]


def face_is_plausible(words: tuple[int, ...], max_index: int = 4500) -> bool:
    if len(words) != 6 or not (words[0] & 0x100) or (words[0] >> 16) > 0xFF:
        return False
    raw = (words[4] & 0xFFFF, words[4] >> 16,
           words[5] & 0xFFFF, words[5] >> 16)
    return all(value % 3 == 0 and value <= max_index for value in raw)


def scan_faces(payload: bytes, start: int, end: int) -> int:
    count = 0
    for offset in range(start & ~3, max(start & ~3, end - 24), 4):
        if offset + 24 > len(payload):
            break
        words = struct.unpack_from(">6I", payload, offset)
        if face_is_plausible(words):
            count += 1
    return count


def find_descriptor(payload: bytes, asset: dict[str, int], pointer: int | None) -> int | None:
    if pointer is not None:
        offset = pointer - asset["dram_dest"]
        return offset if 0 <= offset and offset + 68 <= len(payload) else None
    # Wheels do not have a stable external descriptor table entry.  Search
    # their trailing region for the same [model_ptr, submesh_ptr, dram_base]
    # relationship used by the body descriptors.
    start = max(0, len(payload) - len(payload) // 3) & ~3
    for offset in range(start, len(payload) - 68, 4):
        words = struct.unpack_from(">17I", payload, offset)
        submesh_offset = words[1] - asset["dram_dest"]
        if (words[2] == asset["dram_dest"] and 0 <= submesh_offset and
                submesh_offset + 88 <= len(payload)):
            return offset
    return None


def inspect_indirect_face_table(
        payload: bytes, asset: dict[str, int], pointer: int,
        declared_face_count: int) -> dict:
    """Summarize the pointer table used by body LOD 0/1 records."""
    table_offset = pointer - asset["dram_dest"]
    # 80012F28 visits exactly 27 slots; 8001364C interprets their targets
    # directly as 28-byte tree nodes, not as a normalized 24-byte array.
    errors = []
    targets = []
    slots = []
    if not in_asset(asset, pointer, 27 * 4) or table_offset + 27 * 4 > len(payload):
        errors.append("truncated 27-entry table")
    else:
        for index, value in enumerate(struct.unpack_from(">27I", payload, table_offset)):
            if value == 0:
                continue
            offset = value - asset["dram_dest"]
            if not in_asset(asset, value, 28) or offset % 4 or offset >= table_offset:
                errors.append(f"invalid group pointer at slot {index}")
            targets.append(offset)
            slots.append(index)
    if any(right <= left for left, right in zip(targets, targets[1:])):
        errors.append("group boundaries not strictly increasing")
    groups = []
    group_boundaries = targets[1:] + [table_offset]
    for slot, start, end in zip(slots, targets, group_boundaries):
        if start < 0 or end > len(payload) or end <= start or (end - start) % 0x1C:
            errors.append(f"invalid 28-byte interval at slot {slot}")
            continue
        record_count = (end - start) // 0x1C
        face_like_records = 0
        extra_words = []
        markers = []
        children = []
        for record in range(record_count):
            record_offset = start + record * 0x1C
            words6 = struct.unpack_from(">6I", payload, record_offset)
            if face_is_plausible(words6):
                face_like_records += 1
            extra_words.append(struct.unpack_from(">I", payload, record_offset + 0x18)[0])
            children.append((extra_words[-1] >> 16, extra_words[-1] & 0xFFFF))
            marker = struct.unpack_from(">h", payload, record_offset)[0]
            if -4 <= marker <= -1:
                markers.append({"node": record, "wheel_slot": ~marker})
        # Zero is a null child, while node zero is the entry root. Checking
        # both branches is independent of camera-dependent traversal order.
        pending, visited = [0], set()
        topology_valid = True
        while pending:
            node = pending.pop()
            if node >= record_count or node in visited:
                topology_valid = False
                break
            visited.add(node)
            pending.extend(child for child in children[node] if child != 0)
        topology_valid = topology_valid and len(visited) == record_count
        if not topology_valid:
            errors.append(f"invalid or disconnected tree at slot {slot}")
        groups.append({
            "table_slot": slot,
            "offset": f"0x{start:X}",
            "record_count": record_count,
            "face_like_records": face_like_records,
            "extra_words": [f"0x{word:08X}" for word in extra_words],
            "child_links": children,
            "tree_valid": topology_valid,
            "wheel_markers": markers,
        })
    group_record_count = sum(group["record_count"] for group in groups)
    return {
        "table_offset": f"0x{table_offset:X}",
        "table_entries": 27,
        "pointer_target_count": len(targets),
        "pointer_targets_are_28_byte_spaced": bool(targets) and all(
            (right - left) % 0x1C == 0 for left, right in zip(targets, targets[1:])),
        "pointer_target_offsets": [f"0x{target:X}" for target in targets],
        "group_record_stride": 0x1C,
        "group_count": len(groups),
        "group_record_count": group_record_count,
        "declared_face_count": declared_face_count,
        "group_records_match_declared_count": (
            group_record_count == declared_face_count),
        "valid": not errors and bool(groups) and group_record_count == declared_face_count,
        "errors": errors,
        "groups": groups,
    }


def validate(rom: bytes) -> dict:
    assets = read_assets(rom)
    records = []
    for asset_id, descriptor_pointer in MODEL_DESCRIPTORS.items():
        asset = assets[asset_id]
        payload = rom[asset["rom_start"]:asset["rom_end"]]
        descriptor_offset = find_descriptor(payload, asset, descriptor_pointer)
        valid = descriptor_offset is not None and descriptor_offset >= 0
        descriptor = struct.unpack_from(">17I", payload, descriptor_offset) if valid else ()
        if valid:
            valid = descriptor[2] == asset["dram_dest"] and descriptor_offset + 68 <= len(payload)
        submesh_pointer = descriptor[1] if valid else None
        submesh_offset = (submesh_pointer - asset["dram_dest"]
                          if submesh_pointer is not None else None)
        valid = (valid and submesh_offset is not None and
                 0 <= submesh_offset and submesh_offset + 88 <= len(payload))
        lods = []
        earliest_vertex = len(payload)
        if valid:
            for lod in range(3):
                base = submesh_offset + (7 + lod * 5) * 4
                vertex_last, vertex_pointer, extra, face_count_minus_one, face_pointer = (
                    struct.unpack_from(">5I", payload, base))
                vertex_offset = vertex_pointer - asset["dram_dest"]
                face_offset = face_pointer - asset["dram_dest"]
                vertex_valid = (in_asset(asset, vertex_pointer, (vertex_last + 1) * 12)
                                and vertex_offset % 4 == 0)
                face_valid = in_asset(asset, face_pointer, 24) and face_offset % 4 == 0
                first_face_valid = (face_valid and face_is_plausible(
                    struct.unpack_from(">6I", payload, face_offset)))
                if vertex_valid:
                    earliest_vertex = min(earliest_vertex, vertex_offset)
                indirect_table = (
                    inspect_indirect_face_table(
                        payload, asset, face_pointer, face_count_minus_one + 1)
                    if lod < 2 and face_valid and not first_face_valid else None)
                if (indirect_table and
                        indirect_table["valid"]):
                    face_representation = "indirect_grouped_28"
                elif first_face_valid:
                    face_representation = "direct_24"
                else:
                    face_representation = "unresolved"
                lods.append({
                    "lod": lod,
                    "vertex_last": vertex_last,
                    "vertex_count": vertex_last + 1,
                    "extra": extra,
                    "declared_face_count": face_count_minus_one + 1,
                    "vertex_pointer": f"0x{vertex_pointer:08X}",
                    "face_pointer": f"0x{face_pointer:08X}",
                    "vertex_offset": f"0x{vertex_offset:X}",
                    "face_offset": f"0x{face_offset:X}",
                    "vertex_stride": 12,
                    "face_stride": 28 if face_representation == "indirect_grouped_28" else 24,
                    "vertex_pointer_valid": vertex_valid,
                    "face_pointer_valid": face_valid,
                    "first_face_valid": first_face_valid,
                    "face_representation": face_representation,
                    "valid": vertex_valid and (bool(indirect_table and indirect_table["valid"])
                        or (face_representation == "direct_24" and
                            in_asset(asset, face_pointer, (face_count_minus_one + 1) * 24))),
                    "indirect_face_table": indirect_table,
                })
        scanned_faces = scan_faces(payload, earliest_vertex, len(payload)) if valid else 0
        records.append({
            "asset": f"0x{asset_id:02X}",
            "dram_dest": f"0x{asset['dram_dest']:08X}",
            "size": f"0x{asset['size']:X}",
            "descriptor_pointer": (f"0x{descriptor_pointer:08X}"
                                    if descriptor_pointer is not None else None),
            "descriptor_offset": f"0x{descriptor_offset:X}" if valid else None,
            "submesh_pointer": f"0x{submesh_pointer:08X}" if submesh_pointer else None,
            "submesh_offset": f"0x{submesh_offset:X}" if valid else None,
            "descriptor_and_submesh_valid": bool(valid),
            "lods": lods,
            "earliest_vertex_offset": (f"0x{earliest_vertex:X}"
                                        if earliest_vertex < len(payload) else None),
            "plausible_scanned_face_records": scanned_faces,
        })
    return {
        "scope": "Vehicle and wheel assets; descriptor pointers validated against the ROM asset table",
        "rom_sha256": hashlib.sha256(rom).hexdigest(),
        "confirmed_layout": {
            "model_descriptor_words": 17,
            "submesh_lod_count": 3,
            "lod_record_words": 5,
            "source_vertex_stride": 12,
            "direct_face_record_stride": 24,
            "body_lod_0_1_group_spacing": 0x1C,
            "body_group_table_entries": 27,
            "group_node_tail": "two u16 child indices; zero denotes a null child",
            "face_index_encoding": "four 16-bit source indices stored as values divisible by 3",
        },
        "assets": records,
    }


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("rom", type=Path)
    parser.add_argument("--json", type=Path)
    args = parser.parse_args()
    report = validate(args.rom.read_bytes())
    serialized = json.dumps(report, indent=2) + "\n"
    if args.json:
        args.json.parent.mkdir(parents=True, exist_ok=True)
        args.json.write_text(serialized)
    for asset in report["assets"]:
        valid_lods = sum(lod["first_face_valid"] for lod in asset["lods"])
        print(f"{asset['asset']} descriptor={asset['descriptor_and_submesh_valid']} "
              f"lod_first_faces={valid_lods}/3 scanned_faces={asset['plausible_scanned_face_records']}")
    if args.json:
        print(f"Report: {args.json}")
    return 0 if all(row["descriptor_and_submesh_valid"] and
                    all(lod["valid"] for lod in row["lods"])
                    for row in report["assets"]) else 1


if __name__ == "__main__":
    raise SystemExit(main())
