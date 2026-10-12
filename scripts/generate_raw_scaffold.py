#!/usr/bin/env python3
import argparse
import csv
import re
from dataclasses import dataclass
from pathlib import Path


@dataclass(frozen=True)
class Function:
    name: str
    next_label: str
    rom_start: int
    ram_start: int
    size: int


def int_auto(text: str) -> int:
    return int(text, 0)


def find_label(text: str, label: str, addresses: dict[str, int]) -> bool:
    if f"\n{label}:\n" in text:
        return True
    if label.startswith("func_"):
        fallback = "D_" + label.removeprefix("func_")
        if f"\n{fallback}:\n" in text:
            return True
    address = addresses.get(label)
    if address is None and label.startswith("D_"):
        address = addresses.get("func_" + label.removeprefix("D_"))
    if address is not None:
        return re.search(rf"\n/\* [0-9A-F]{{6}} {address:08X} ", text) is not None
    return False


def read_functions(path: Path) -> list[Function]:
    with path.open() as f:
        rows = list(csv.DictReader(f, delimiter="\t"))

    out: list[Function] = []
    for i, row in enumerate(rows):
        next_label = rows[i + 1]["name"] if i + 1 < len(rows) else "D_80069C60"
        out.append(
            Function(
                name=row["name"],
                next_label=next_label,
                rom_start=int(row["rom_start"], 16),
                ram_start=int(row["ram_start"], 16),
                size=int(row["rom_size"], 16),
            )
        )
    return out


def read_manifest(path: Path) -> list[dict[str, str]]:
    with path.open() as f:
        return list(csv.DictReader(f, delimiter="\t"))


def write_manifest(path: Path, rows: list[dict[str, str]], order: dict[str, int]) -> None:
    rows = sorted(rows, key=lambda row: order[row["name"]])
    with path.open("w", newline="") as f:
        writer = csv.DictWriter(f, fieldnames=["name", "next_label", "byte_count"], delimiter="\t")
        writer.writeheader()
        writer.writerows(rows)


def write_raw_source(path: Path, func: Function, rom: bytes) -> str:
    data = rom[func.rom_start : func.rom_start + func.size]
    words = [int.from_bytes(data[i : i + 4], "big") for i in range(0, len(data), 4)]
    asm_lines = "\n".join(f'        ".word 0x{word:08X}\\n"' for word in words)
    path.write_text(
        f"void {func.name}(void) {{\n"
        "    __asm__ volatile(\n"
        f"{asm_lines}\n"
        "    );\n"
        "}\n"
    )
    return " ".join(f"{word:08X}" for word in words)


def main() -> None:
    parser = argparse.ArgumentParser(description="Generate raw .word C scaffold for Off Road functions.")
    parser.add_argument("--min-size", required=True, type=int_auto)
    parser.add_argument("--max-size", required=True, type=int_auto)
    parser.add_argument("--report", required=True, type=Path)
    parser.add_argument("--only-existing", action="store_true")
    parser.add_argument("--replace-existing", action="store_true")
    parser.add_argument("--archive-existing-dir", type=Path)
    parser.add_argument("--dry-run", action="store_true")
    args = parser.parse_args()

    repo = Path(__file__).resolve().parent.parent
    funcs_path = repo / "notes" / "offroad.us.functions.tsv"
    manifest_path = repo / "configs" / "offroad.c_replacements.tsv"
    source_dir = repo / "src" / "c_targets"
    split_source = repo / "split" / "offroad.us" / "offroad.us.s"
    baserom_path = repo / "baseroms" / "offroad.us.z64"

    funcs = read_functions(funcs_path)
    func_by_name = {f.name: f for f in funcs}
    addresses = {f.name: f.ram_start for f in funcs}
    order = {f.name: i for i, f in enumerate(funcs)}
    manifest_rows = read_manifest(manifest_path)
    linked = {row["name"] for row in manifest_rows}
    existing_sources = {p.stem for p in source_dir.glob("func_*.c")}
    split_text = split_source.read_text()
    rom = baserom_path.read_bytes()

    report_rows: list[dict[str, str]] = []
    new_rows: list[dict[str, str]] = []

    for func in funcs:
        if not (args.min_size <= func.size <= args.max_size):
            continue
        if func.name in linked:
            continue
        if args.only_existing and func.name not in existing_sources:
            continue

        status = "generated"
        words = ""
        if func.size == 0:
            status = "skip_zero_size"
        elif func.size % 4 != 0:
            status = "skip_unaligned_size"
        elif func.name in existing_sources and not args.replace_existing:
            status = "skip_existing_source"
        elif not find_label(split_text, func.name, addresses):
            status = "skip_missing_target_label"
        elif not find_label(split_text, func.next_label, addresses):
            status = "skip_missing_next_label"

        if status == "generated":
            source_path = source_dir / f"{func.name}.c"
            if not args.dry_run:
                if func.name in existing_sources and args.archive_existing_dir is not None:
                    archive_dir = args.archive_existing_dir
                    if not archive_dir.is_absolute():
                        archive_dir = repo / archive_dir
                    archive_dir.mkdir(parents=True, exist_ok=True)
                    archive_path = archive_dir / source_path.name
                    if not archive_path.exists():
                        archive_path.write_text(source_path.read_text())
                words = write_raw_source(source_path, func, rom)
            else:
                data = rom[func.rom_start : func.rom_start + func.size]
                words = " ".join(f"{int.from_bytes(data[i:i+4], 'big'):08X}" for i in range(0, len(data), 4))
            new_rows.append(
                {
                    "name": func.name,
                    "next_label": func.next_label,
                    "byte_count": f"0x{func.size:X}",
                }
            )

        report_rows.append(
            {
                "name": func.name,
                "ram_start": f"0x{func.ram_start:08X}",
                "rom_start": f"0x{func.rom_start:06X}",
                "byte_count": f"0x{func.size:X}",
                "status": status,
                "next_label": func.next_label,
                "words": words,
            }
        )

    if not args.dry_run and new_rows:
        known = {row["name"] for row in manifest_rows}
        manifest_rows.extend(row for row in new_rows if row["name"] not in known)
        write_manifest(manifest_path, manifest_rows, order)

    if not args.dry_run:
        args.report.parent.mkdir(parents=True, exist_ok=True)
        with args.report.open("w", newline="") as f:
            writer = csv.DictWriter(
                f,
                fieldnames=["name", "ram_start", "rom_start", "byte_count", "status", "next_label", "words"],
                delimiter="\t",
            )
            writer.writeheader()
            writer.writerows(report_rows)

    counts: dict[str, int] = {}
    for row in report_rows:
        counts[row["status"]] = counts.get(row["status"], 0) + 1
    print(f"range=0x{args.min_size:X}-0x{args.max_size:X}")
    print(f"candidates={len(report_rows)}")
    for status, count in sorted(counts.items()):
        print(f"{status}={count}")
    print(f"new_manifest_rows={len(new_rows)}")
    if args.dry_run:
        print("dry_run=1")


if __name__ == "__main__":
    main()
