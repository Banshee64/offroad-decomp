#!/usr/bin/env python3
"""Index n64split function labels from the generated assembly."""

from __future__ import annotations

import argparse
import csv
import re
from pathlib import Path


COMMENT_RE = re.compile(r"/\*\s*([0-9A-Fa-f]{6})\s+([0-9A-Fa-f]{8})\s+[0-9A-Fa-f]{8}\s*\*/")
FUNC_RE = re.compile(r"^(func_[0-9A-Fa-f]{8}|[A-Za-z_][A-Za-z0-9_]*):$")


def read_overrides(path: Path) -> dict[int, str]:
    if not path.exists():
        return {}

    with path.open() as f:
        return {
            int(row["ram_start"], 16): row["name"]
            for row in csv.DictReader(f, delimiter="\t")
            if row.get("ram_start") and row.get("name")
        }


def read_ignored_labels(path: Path) -> set[str]:
    if not path.exists():
        return set()

    ignored = set()
    for line in path.read_text().splitlines():
        line = line.split("#", 1)[0].strip()
        if line:
            ignored.add(line)
    return ignored


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("asm", type=Path)
    parser.add_argument(
        "--function-starts",
        type=Path,
        help="TSV of additional confirmed function starts with ram_start and name columns",
    )
    parser.add_argument(
        "--ignore-labels",
        type=Path,
        help="List of labels to ignore as function starts",
    )
    args = parser.parse_args()

    functions: list[dict[str, int | str]] = []
    pending_label: str | None = None
    overrides = read_overrides(args.function_starts) if args.function_starts else {}
    ignored_labels = read_ignored_labels(args.ignore_labels) if args.ignore_labels else set()
    seen_ram_starts: set[int] = set()

    for line in args.asm.read_text().splitlines():
        comment = COMMENT_RE.search(line)
        if comment:
            ram_start = int(comment.group(2), 16)
            if ram_start in overrides and ram_start not in seen_ram_starts:
                functions.append(
                    {
                        "name": overrides[ram_start],
                        "rom_start": int(comment.group(1), 16),
                        "ram_start": ram_start,
                    }
                )
                seen_ram_starts.add(ram_start)
                pending_label = None
                continue

        stripped = line.strip()
        match = FUNC_RE.match(stripped)
        if match and not stripped.startswith(".L"):
            label = match.group(1)
            if label.startswith("D_") or label.endswith("_end") or label in {"boot"} or label in ignored_labels:
                pending_label = None
                continue
            pending_label = label
            continue

        if pending_label:
            if comment:
                ram_start = int(comment.group(2), 16)
                if ram_start in seen_ram_starts:
                    pending_label = None
                    continue
                functions.append(
                    {
                        "name": pending_label,
                        "rom_start": int(comment.group(1), 16),
                        "ram_start": ram_start,
                    }
                )
                seen_ram_starts.add(ram_start)
                pending_label = None

    for idx, item in enumerate(functions):
        if idx + 1 < len(functions):
            item["rom_end"] = functions[idx + 1]["rom_start"]
            item["ram_end"] = functions[idx + 1]["ram_start"]
        else:
            item["rom_end"] = item["rom_start"]
            item["ram_end"] = item["ram_start"]

    print("name\trom_start\trom_end\trom_size\tram_start\tram_end\tram_size")
    for item in functions:
        rom_size = int(item["rom_end"]) - int(item["rom_start"])
        ram_size = int(item["ram_end"]) - int(item["ram_start"])
        print(
            f"{item['name']}\t"
            f"0x{int(item['rom_start']):06X}\t"
            f"0x{int(item['rom_end']):06X}\t"
            f"0x{rom_size:X}\t"
            f"0x{int(item['ram_start']):08X}\t"
            f"0x{int(item['ram_end']):08X}\t"
            f"0x{ram_size:X}"
        )

    return 0


if __name__ == "__main__":
    raise SystemExit(main())
