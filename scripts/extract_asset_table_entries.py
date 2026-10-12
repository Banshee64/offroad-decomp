#!/usr/bin/env python3
"""Extract Off Road Challenge asset-table entries into separate binary files."""

from __future__ import annotations

import argparse
import csv
import struct
from pathlib import Path


ASSET_TABLE_ROM = 0x06E310
ASSET_COUNT = 41
ENTRY_SIZE = 16


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("rom", type=Path)
    parser.add_argument("out_dir", type=Path)
    args = parser.parse_args()

    rom = args.rom.read_bytes()
    args.out_dir.mkdir(parents=True, exist_ok=True)

    manifest_path = args.out_dir / "manifest.tsv"
    with manifest_path.open("w", newline="") as fp:
        writer = csv.writer(fp, delimiter="\t")
        writer.writerow(["index", "filename", "rom_start", "rom_end", "size", "dram_dest", "flags"])
        for index in range(ASSET_COUNT):
            table_off = ASSET_TABLE_ROM + index * ENTRY_SIZE
            rom_start, rom_end, dram_dest, flags = struct.unpack_from(">IIII", rom, table_off)
            size = rom_end - rom_start
            name = f"asset_{index:02X}_rom{rom_start:08X}_dram{dram_dest:08X}.bin"
            payload = rom[rom_start:rom_end]
            if len(payload) != size:
                raise ValueError(f"asset {index:02X} range exceeds ROM")
            (args.out_dir / name).write_bytes(payload)
            writer.writerow(
                [
                    f"0x{index:02X}",
                    name,
                    f"0x{rom_start:08X}",
                    f"0x{rom_end:08X}",
                    f"0x{size:08X}",
                    f"0x{dram_dest:08X}",
                    f"0x{flags:08X}",
                ]
            )

    print(f"wrote {ASSET_COUNT} assets and {manifest_path}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
