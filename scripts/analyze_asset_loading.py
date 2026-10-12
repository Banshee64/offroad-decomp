#!/usr/bin/env python3
"""Validate the ROM asset table and summarize the proven DMA load model."""

from __future__ import annotations

import argparse
import csv
import json
import struct
from pathlib import Path


ASSET_TABLE_ROM = 0x06E310
ASSET_COUNT = 0x29
ENTRY_SIZE = 0x10
DMA_CHUNK_SIZE = 0x6000
RAM_TO_ROM = 0x7FFFF400

# These arrays are addressed indirectly by the loader callers.  Counts are
# limited to the selector prefixes established by their call sites: the
# remaining bytes belong to adjacent static data or have not been bounded.
SELECTOR_TABLES = (
    {
        "name": "mode_assets",
        "caller": "func_80040E84 (tail at 80040F88)",
        "ram": 0x8006EBE0,
        "count": 12,
        "role": "mode/track asset selector",
    },
    {
        "name": "preload_assets",
        "caller": "func_800175C0",
        "ram": 0x8006D13C,
        "count": 13,
        "role": "state preload asset selector; slot 12 is a skip sentinel",
        "allow_skip": True,
    },
    {
        "name": "state_first_assets",
        "caller": "func_80048430",
        "ram": 0x80082788,
        "count": 6,
        "role": "state-specific optional asset selector",
        "allow_skip": True,
    },
    {
        "name": "state_second_assets",
        "caller": "func_80048430",
        "ram": 0x800827AC,
        "count": 6,
        "role": "state-specific required asset selector",
    },
)

COMPANION_TABLE = {
    "name": "preload_companion_pointers",
    "caller": "func_800175C0",
    "ram": 0x8006D0E0,
    "count": 13,
    "role": "state-specific four-word bundle trailer pointers",
}


def classify(dram_dest: int, size: int) -> str:
    if dram_dest == 0x801BE990 and size == 0x11BD0:
        return "track_or_sky_bundle"
    if dram_dest in {0x8015E700, 0x80170400, 0x801826E0, 0x80194880, 0x801ECF20}:
        return "geometry_or_offset_table"
    if dram_dest in {0x801F1B00, 0x801F4830, 0x801F7050, 0x8024F7C0}:
        return "large_bundle"
    if dram_dest == 0x8030CA40:
        return "code_overlay_candidate"
    return "unknown"


def read_entries(rom: bytes) -> tuple[list[dict], list[dict], list[dict]]:
    table_end = ASSET_TABLE_ROM + ASSET_COUNT * ENTRY_SIZE
    if table_end > len(rom):
        raise ValueError("asset table exceeds ROM")

    entries = []
    for index in range(ASSET_COUNT):
        offset = ASSET_TABLE_ROM + index * ENTRY_SIZE
        rom_start, rom_end, dram_dest, flags = struct.unpack_from(">IIII", rom, offset)
        if rom_end <= rom_start:
            raise ValueError(f"asset {index:02X} has an empty or reversed range")
        if rom_end > len(rom):
            raise ValueError(f"asset {index:02X} exceeds ROM")
        size = rom_end - rom_start
        payload = rom[rom_start:rom_end]
        first_word = int.from_bytes(payload[:4], "big") if len(payload) >= 4 else 0
        entries.append(
            {
                "index": index,
                "rom_start": rom_start,
                "rom_end": rom_end,
                "size": size,
                "dram_dest": dram_dest,
                "flags": flags,
                "chunk_count": (size + DMA_CHUNK_SIZE - 1) // DMA_CHUNK_SIZE,
                "last_chunk_size": size % DMA_CHUNK_SIZE or DMA_CHUNK_SIZE,
                "first_word": first_word,
                "class": classify(dram_dest, size),
            }
        )

    previous = sorted(entries, key=lambda entry: int(entry["rom_start"]))
    overlaps = []
    gaps = []
    for left, right in zip(previous, previous[1:]):
        left_end = int(left["rom_end"])
        right_start = int(right["rom_start"])
        if right_start < left_end:
            overlaps.append({"left": left["index"], "right": right["index"]})
        elif right_start > left_end:
            gaps.append({"start": left_end, "end": right_start, "size": right_start - left_end})
    for entry in entries:
        entry["rom_start_hex"] = f"0x{int(entry['rom_start']):08X}"
        entry["rom_end_hex"] = f"0x{int(entry['rom_end']):08X}"
        entry["size_hex"] = f"0x{int(entry['size']):X}"
        entry["dram_dest_hex"] = f"0x{int(entry['dram_dest']):08X}"
        entry["flags_hex"] = f"0x{int(entry['flags']):X}"
        entry["first_word_hex"] = f"0x{int(entry['first_word']):08X}"
    return entries, overlaps, gaps


def read_selectors(rom: bytes, entries: list[dict[str, int | str]]) -> list[dict[str, int | str]]:
    by_index = {int(entry["index"]): entry for entry in entries}
    selectors = []
    for table in SELECTOR_TABLES:
        rom_start = int(table["ram"]) - RAM_TO_ROM
        count = int(table["count"])
        if rom_start < 0 or rom_start + count * 4 > len(rom):
            raise ValueError(f"selector table {table['name']} exceeds ROM")
        for index in range(count):
            asset_id = int.from_bytes(rom[rom_start + index * 4:rom_start + index * 4 + 4], "big")
            entry = by_index.get(asset_id)
            skip = asset_id == 0xFFFFFFFF and table.get("allow_skip", False)
            selectors.append(
                {
                    "table": table["name"],
                    "caller": table["caller"],
                    "role": table["role"],
                    "table_ram": int(table["ram"]),
                    "table_rom": rom_start,
                    "selector_index": index,
                    "asset_id": asset_id,
                    "asset_valid": asset_id in by_index or skip,
                    "skip_sentinel": skip,
                    "asset_dram_dest": int(entry["dram_dest"]) if entry else None,
                    "asset_class": entry["class"] if entry else "skip" if skip else "invalid",
                }
            )
    return selectors


def read_companion_table(rom: bytes) -> list[dict[str, int | str]]:
    rom_start = int(COMPANION_TABLE["ram"]) - RAM_TO_ROM
    count = int(COMPANION_TABLE["count"])
    if rom_start < 0 or rom_start + count * 4 > len(rom):
        raise ValueError("companion table exceeds ROM")
    return [
        {
            "table": COMPANION_TABLE["name"],
            "caller": COMPANION_TABLE["caller"],
            "role": COMPANION_TABLE["role"],
            "table_ram": int(COMPANION_TABLE["ram"]),
            "table_rom": rom_start,
            "selector_index": index,
            "pointer": int.from_bytes(rom[rom_start + index * 4:rom_start + index * 4 + 4], "big"),
        }
        for index in range(count)
    ]


def read_preload_descriptors(rom: bytes, entries: list[dict],
                             selectors: list[dict], companions: list[dict]) -> list[dict]:
    """Resolve trailers only within assets known loaded by this call path.

    Slot 12's residency comes from static tracing of overlay 05's entry,
    not from a runtime memory capture. Never select an arbitrary overlapping
    RAM destination from the global asset table.
    """
    by_index = {entry["index"]: entry for entry in entries}
    preloads = {row["selector_index"]: row for row in selectors
                if row["table"] == "preload_assets"}
    result = []
    for companion in companions:
        slot = companion["selector_index"]
        selector = preloads[slot]
        if not selector["asset_valid"]:
            raise ValueError(f"invalid preload selector {slot}")
        if selector["skip_sentinel"]:
            if slot != 12:
                raise ValueError(f"untraced preload skip slot {slot}")
            resident = [by_index[0x0F], by_index[0x0E]]
        else:
            resident = [by_index[selector["asset_id"]]]
        pointer = companion["pointer"]
        owners = [entry for entry in resident if entry["dram_dest"] <= pointer
                  and pointer + 16 <= entry["dram_dest"] + entry["size"]]
        if len(owners) != 1:
            raise ValueError(f"preload {slot}: trailer has {len(owners)} resident owners")
        owner = owners[0]
        offset = pointer - owner["dram_dest"] + owner["rom_start"]
        if pointer + 16 != owner["dram_dest"] + owner["size"]:
            raise ValueError(f"preload {slot}: descriptor is not the bundle trailer")
        if offset < 0 or offset + 16 > len(rom):
            raise ValueError(f"preload {slot}: descriptor exceeds ROM")
        primary_meta, primary, secondary_meta, secondary = struct.unpack_from(">4I", rom, offset)
        if not owner["dram_dest"] <= primary < secondary < pointer:
            raise ValueError(f"preload {slot}: pointer pair is outside its resident payload")
        result.append({
            "selector_index": slot, "selected_asset": selector["asset_id"],
            "owner_asset": owner["index"],
            "residency_evidence": "overlay 05 entry branch" if selector["skip_sentinel"]
                                  else "selector DMA",
            "descriptor_ram": pointer, "descriptor_rom": offset,
            "primary_metadata": primary_meta, "primary_ram": primary,
            "primary_rom": owner["rom_start"] + primary - owner["dram_dest"],
            "secondary_metadata": secondary_meta, "secondary_ram": secondary,
            "secondary_rom": owner["rom_start"] + secondary - owner["dram_dest"],
            "primary_span": secondary - primary,
            "secondary_span": pointer - secondary,
        })
    return result


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("rom", type=Path)
    parser.add_argument("--tsv", type=Path)
    parser.add_argument("--selectors-tsv", type=Path)
    parser.add_argument("--json", type=Path)
    args = parser.parse_args()

    rom = args.rom.read_bytes()
    entries, overlaps, gaps = read_entries(rom)
    selectors = read_selectors(rom, entries)
    companions = read_companion_table(rom)
    descriptors = read_preload_descriptors(rom, entries, selectors, companions)
    destination_groups = {}
    for entry in entries:
        destination_groups.setdefault(f"0x{int(entry['dram_dest']):08X}", []).append(entry["index"])

    report = {
        "rom_size": len(rom),
        "asset_table_rom": ASSET_TABLE_ROM,
        "asset_table_ram": 0x8006D710,
        "asset_count": ASSET_COUNT,
        "dma_chunk_size": DMA_CHUNK_SIZE,
        "ram_to_rom": RAM_TO_ROM,
        "loader": {
            "table_initializer": "func_8004DFD0",
            "indexed_loader": "func_8004DFE8",
            "chunker": "func_8004EBF0",
            "request_builder": "func_8004ECF8",
            "request_processor": "func_8004EE74",
            "pi_submit": "func_800613C0",
            "default_cache_flags": 0x06,
            "index_guard": "unsigned count < index; equality is accepted by retail code",
        },
        "overlaps": overlaps,
        "gaps": gaps,
        "destination_groups": destination_groups,
        "entries": entries,
        "selectors": selectors,
        "companions": companions,
        "preload_descriptors": descriptors,
        "overlay_evidence": {
            "asset_id": 5,
            "ram_base": 0x8030CA40,
            "known_entry": "func_8030EF04",
            "known_entry_offset": 0x24C4,
            "evidence_kind": "static disassembly trace, not runtime validation",
            "preloads_in_entry": [0x0F, 0x0E],
            "post_preload_call_is_conditional": True,
            "post_preload_selector": 0x0C,
            "post_preload_asset": 0xFFFFFFFF,
            "post_preload_companion_pointer": 0x8024F7B0,
            "post_preload_companion_owner": 0x0E,
        },
    }

    if args.tsv:
        args.tsv.parent.mkdir(parents=True, exist_ok=True)
        fields = [
            "index", "rom_start_hex", "rom_end_hex", "size_hex", "dram_dest_hex",
            "flags_hex", "chunk_count", "last_chunk_size", "first_word_hex", "class",
        ]
        with args.tsv.open("w", newline="") as stream:
            writer = csv.DictWriter(stream, fieldnames=fields, delimiter="\t")
            writer.writeheader()
            writer.writerows({field: entry[field] for field in fields} for entry in entries)
    if args.selectors_tsv:
        args.selectors_tsv.parent.mkdir(parents=True, exist_ok=True)
        fields = [
            "table", "caller", "role", "table_ram", "table_rom", "selector_index",
            "asset_id", "asset_valid", "skip_sentinel", "asset_dram_dest", "asset_class",
        ]
        with args.selectors_tsv.open("w", newline="") as stream:
            writer = csv.DictWriter(stream, fieldnames=fields, delimiter="\t")
            writer.writeheader()
            writer.writerows({field: row[field] for field in fields} for row in selectors)
    if args.json:
        args.json.parent.mkdir(parents=True, exist_ok=True)
        args.json.write_text(json.dumps(report, indent=2) + "\n")

    print(f"ROM bytes: 0x{len(rom):X}")
    print(f"asset table: RAM 0x8006D710 / ROM 0x{ASSET_TABLE_ROM:X}, {ASSET_COUNT} entries")
    print(f"DMA chunk size: 0x{DMA_CHUNK_SIZE:X}")
    print(f"ROM range overlaps: {len(overlaps)}")
    print(f"ROM gaps between asset ranges: {len(gaps)}")
    print(f"destination groups: {len(destination_groups)}")
    print(f"total DMA requests if every entry is loaded: {sum(int(e['chunk_count']) for e in entries)}")
    invalid_selectors = [row for row in selectors if not row["asset_valid"]]
    skip_selectors = [row for row in selectors if row["skip_sentinel"]]
    print(f"validated selector entries: {len(selectors)}")
    print(f"resolved preload trailers: {len(descriptors)}")
    print(f"invalid selector entries: {len(invalid_selectors)}")
    print(f"intentional skip sentinels: {len(skip_selectors)}")
    for table in SELECTOR_TABLES:
        rows = [row for row in selectors if row["table"] == table["name"]]
        ids = ", ".join(f"0x{int(row['asset_id']):02X}" for row in rows)
        print(f"{table['name']}: {ids}")
    print("preload_companion[0x0C]: 0x%08X" % companions[12]["pointer"])
    if args.tsv:
        print(f"TSV: {args.tsv}")
    if args.selectors_tsv:
        print(f"selector TSV: {args.selectors_tsv}")
    if args.json:
        print(f"JSON: {args.json}")
    if overlaps or invalid_selectors:
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
