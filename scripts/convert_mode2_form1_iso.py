#!/usr/bin/env python3
import argparse
from pathlib import Path


RAW_SECTOR_SIZE = 2352
FORM1_DATA_OFFSET = 24
FORM1_DATA_SIZE = 2048


def main():
    parser = argparse.ArgumentParser(description="Convert raw Mode 2 Form 1 CD sectors to a 2048-byte-sector ISO.")
    parser.add_argument("input", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()

    data = args.input.read_bytes()
    if len(data) % RAW_SECTOR_SIZE != 0:
        raise SystemExit(f"{args.input} is not an integral {RAW_SECTOR_SIZE}-byte sector image")

    args.output.parent.mkdir(parents=True, exist_ok=True)
    with args.output.open("wb") as out:
        for offset in range(0, len(data), RAW_SECTOR_SIZE):
            sector = data[offset : offset + RAW_SECTOR_SIZE]
            out.write(sector[FORM1_DATA_OFFSET : FORM1_DATA_OFFSET + FORM1_DATA_SIZE])

    print(f"{args.output}\t{args.output.stat().st_size}\t{len(data) // RAW_SECTOR_SIZE} sectors")


if __name__ == "__main__":
    main()
