#!/usr/bin/env python3
"""Dump Off Road Challenge's provisional 41-entry asset table as TSV."""

from __future__ import annotations

import argparse
import struct
from pathlib import Path


ASSET_TABLE_ROM = 0x06E310
ASSET_COUNT = 41
ENTRY_SIZE = 16


def classify(dram_dest: int, size: int) -> str:
    if size == 0:
        return "empty"
    if dram_dest == 0x801BE990 and size == 0x11BD0:
        return "track_geometry_or_sky"
    if dram_dest in {0x8015E700, 0x80170400, 0x801826E0, 0x80194880, 0x801ECF20}:
        return "geometry_or_offset_table"
    if dram_dest in {0x801F1B00, 0x801F4830, 0x801F7050, 0x8024F7C0}:
        return "large_bundle"
    if dram_dest == 0x8030CA40:
        return "code_overlay_candidate"
    return "unknown"


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("rom", type=Path)
    args = parser.parse_args()

    data = args.rom.read_bytes()
    print("index\trom_start\trom_end\tsize\tdram_dest\tflags\tclass")
    for index in range(ASSET_COUNT):
        off = ASSET_TABLE_ROM + index * ENTRY_SIZE
        rom_start, rom_end, dram_dest, flags = struct.unpack_from(">IIII", data, off)
        size = rom_end - rom_start
        print(
            f"0x{index:02X}\t"
            f"0x{rom_start:08X}\t"
            f"0x{rom_end:08X}\t"
            f"0x{size:08X}\t"
            f"0x{dram_dest:08X}\t"
            f"0x{flags:08X}\t"
            f"{classify(dram_dest, size)}"
        )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
