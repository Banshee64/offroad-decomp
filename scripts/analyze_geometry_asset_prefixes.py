#!/usr/bin/env python3
"""Inventory the first structured regions of the ROM's geometry candidates.

This is an evidence report, not a model exporter.  It records two strong
prefix signatures seen in the loaded destination groups: 0x10-spaced integer
headers and 12-byte float vertex-like streams.  It deliberately stops at the
first signature break instead of assigning a complete asset format.
"""

from __future__ import annotations

import argparse
import hashlib
import json
import math
import struct
from pathlib import Path


ASSET_TABLE_ROM = 0x06E310
ASSET_COUNT = 0x29
ENTRY_SIZE = 0x10
GEOMETRY_DESTINATIONS = {
    0x8015E700,
    0x80170400,
    0x801826E0,
    0x80194880,
    0x801ECF20,
}


def read_entries(rom: bytes) -> list[dict[str, int]]:
    entries = []
    for index in range(ASSET_COUNT):
        offset = ASSET_TABLE_ROM + index * ENTRY_SIZE
        start, end, dram, flags = struct.unpack_from(">IIII", rom, offset)
        entries.append({"index": index, "rom_start": start, "rom_end": end,
                        "dram_dest": dram, "flags": flags})
    return entries


def unit16_header_prefix(words: tuple[int, ...]) -> dict[str, int | None]:
    """Return the longest exact +0x10 run from the first word.

    Some records restart at zero or repeat an offset.  Those breaks are kept
    visible in the report rather than folded into a guessed table length.
    """
    if not words:
        return {"start": None, "count": 0, "end": None}
    count = 1
    for left, right in zip(words, words[1:]):
        if right != left + 0x10:
            break
        count += 1
    return {"start": words[0], "count": count,
            "end": words[0] + (count - 1) * 0x10}


def float_vertex_prefix(payload: bytes, limit: int = 0x10000) -> dict[str, int | float | None]:
    """Measure an initial 3-float stream with the observed 1024-unit stride."""
    count = min(len(payload), limit) // 12
    if count < 2:
        return {"triplets": 0, "first_break": None, "x": None,
                "z_step": None, "y_range": None}
    values = [struct.unpack_from(">3f", payload, index * 12) for index in range(count)]
    first_x, first_y, first_z = values[0]
    run = 1
    for previous, current in zip(values, values[1:]):
        finite = all(math.isfinite(value) for value in current)
        if (not finite or abs(current[0] - first_x) > 0.001 or
                abs((current[2] - previous[2]) - 1024.0) > 0.05 or
                abs(current[1] - previous[1]) > 0.1):
            break
        run += 1
    y_values = values[:run]
    return {"triplets": run, "first_break": run * 12,
            "x": first_x, "z_step": 1024.0,
            "y_range": [min(value[1] for value in y_values),
                        max(value[1] for value in y_values)]}


def analyze(rom: bytes) -> dict:
    records = []
    for entry in read_entries(rom):
        if entry["dram_dest"] not in GEOMETRY_DESTINATIONS:
            continue
        payload = rom[entry["rom_start"]:entry["rom_end"]]
        words = struct.unpack(">%dI" % min(len(payload) // 4, 32), payload[:128])
        header = unit16_header_prefix(words)
        vertices = float_vertex_prefix(payload)
        if vertices["triplets"] >= 8:
            signature = "float_vertex_like_prefix"
        elif header["count"] >= 4:
            signature = "unit16_offset_like_prefix"
        else:
            signature = "unclassified_prefix"
        records.append({
            "asset": f"0x{entry['index']:02X}",
            "rom_start": f"0x{entry['rom_start']:08X}",
            "size": f"0x{len(payload):X}",
            "dram_dest": f"0x{entry['dram_dest']:08X}",
            "signature": signature,
            "header_prefix": header,
            "float_vertex_prefix": vertices,
            "first_words": [f"0x{word:08X}" for word in words[:16]],
            "size_mod_12": len(payload) % 12,
            "size_mod_16": len(payload) % 16,
        })
    return {
        "scope": "First prefixes of assets loaded into recurring geometry/offset destinations",
        "rom_sha256": hashlib.sha256(rom).hexdigest(),
        "asset_table_rom": f"0x{ASSET_TABLE_ROM:08X}",
        "geometry_destinations": [f"0x{value:08X}" for value in sorted(GEOMETRY_DESTINATIONS)],
        "interpretation": {
            "float_vertex_like_prefix": "At least eight 12-byte triples with fixed X, approximately fixed Y, and +1024 Z progression; not yet a complete mesh format.",
            "unit16_offset_like_prefix": "At least four initial words increasing by 0x10; breaks and repeated offsets remain recorded.",
        },
        "assets": records,
    }


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("rom", type=Path)
    parser.add_argument("--json", type=Path)
    args = parser.parse_args()
    report = analyze(args.rom.read_bytes())
    serialized = json.dumps(report, indent=2) + "\n"
    if args.json:
        args.json.parent.mkdir(parents=True, exist_ok=True)
        args.json.write_text(serialized)
    for asset in report["assets"]:
        prefix = asset["float_vertex_prefix"]["triplets"]
        header = asset["header_prefix"]["count"]
        print(f"{asset['asset']} {asset['dram_dest']} {asset['signature']} "
              f"header_run={header} float_triplets={prefix}")
    if args.json:
        print(f"Report: {args.json}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
