#!/usr/bin/env python3
import argparse
import csv
import re
import shutil
import subprocess
from pathlib import Path


ROM_LOAD_BASE = 0x80000400
ROM_TEXT_OFFSET = 0x1000


def run(args):
    return subprocess.check_output(args, text=True, stderr=subprocess.STDOUT)


def ram_to_rom(addr):
    return addr - ROM_LOAD_BASE + ROM_TEXT_OFFSET


def parse_labels(path):
    with open(path, newline="") as f:
        reader = csv.DictReader(f, delimiter="\t")
        for row in reader:
            addr = int(row["addr"], 16)
            name = row["name"].strip()
            if name:
                yield addr, name


def parse_archive_symbols(archive):
    out = run(["mips64-elf-nm", "-A", "--defined-only", str(archive)])
    patterns = (
        re.compile(r"^(.+)\(([^)]+)\):([0-9a-fA-F]+)\s+([A-Za-z])\s+(.+)$"),
        re.compile(r"^.+:([^:]+):([0-9a-fA-F]+)\s+([A-Za-z])\s+(.+)$"),
    )
    symbols = {}
    for line in out.splitlines():
        m = None
        for pattern in patterns:
            m = pattern.match(line)
            if m:
                break
        if not m:
            continue
        if len(m.groups()) == 5:
            member = m.group(2)
            value = int(m.group(3), 16)
            sym_type = m.group(4)
            name = m.group(5).strip()
        else:
            member = m.group(1)
            value = int(m.group(2), 16)
            sym_type = m.group(3)
            name = m.group(4).strip()
        if sym_type.upper() in {"T", "D", "B", "R", "S"}:
            symbols.setdefault(name, set()).add((member, value))
    return symbols


def extract_members(archive, workdir):
    workdir.mkdir(parents=True, exist_ok=True)
    members = run(["mips64-elf-ar", "t", str(archive)]).splitlines()
    if len(members) != len(set(members)):
        raise SystemExit("archive has duplicate member names; extraction needs duplicate-aware handling")
    subprocess.check_call(["mips64-elf-ar", "x", str(archive.resolve())], cwd=workdir)
    extracted = {member: [workdir / member] for member in members}
    return extracted


def dump_text(obj_path, out_path):
    try:
        subprocess.check_call(
            ["mips64-elf-objcopy", "-O", "binary", "--only-section=.text", str(obj_path), str(out_path)],
            stdout=subprocess.DEVNULL,
            stderr=subprocess.DEVNULL,
        )
    except subprocess.CalledProcessError:
        return b""
    if not out_path.exists():
        return b""
    return out_path.read_bytes()


def main():
    parser = argparse.ArgumentParser(description="Compare SDK archive object .text against ROM candidate addresses.")
    parser.add_argument("rom", type=Path)
    parser.add_argument("archive", type=Path)
    parser.add_argument("labels_tsv", type=Path)
    parser.add_argument("output_tsv", type=Path)
    parser.add_argument("--workdir", type=Path, default=Path("build/sdk-object-matches"))
    args = parser.parse_args()

    rom = args.rom.read_bytes()
    if args.workdir.exists():
        shutil.rmtree(args.workdir)
    args.workdir.mkdir(parents=True)

    symbols = parse_archive_symbols(args.archive)
    extracted = extract_members(args.archive, args.workdir / "objects")

    rows = []
    for addr, name in parse_labels(args.labels_tsv):
        rom_off = ram_to_rom(addr)
        candidates = sorted(symbols.get(name, []))
        if not candidates:
            rows.append((f"0x{addr:08X}", name, "", "", "", "", "no_symbol", ""))
            continue

        best_status = "mismatch"
        best_member = ""
        best_symbol_offset = 0
        best_len = 0
        best_sha1 = ""
        for member, symbol_offset in candidates:
            for obj_path in extracted.get(member, []):
                text_path = args.workdir / "text" / f"{obj_path.name}.text.bin"
                text_path.parent.mkdir(parents=True, exist_ok=True)
                text = dump_text(obj_path, text_path)
                if not text:
                    status = "empty_text"
                elif symbol_offset >= len(text):
                    status = "symbol_outside_text"
                elif rom_off < 0 or rom_off + len(text) - symbol_offset > len(rom):
                    status = "out_of_rom"
                elif rom[rom_off : rom_off + len(text) - symbol_offset] == text[symbol_offset:]:
                    status = "exact"
                else:
                    status = "mismatch"

                if status == "exact" or best_member == "":
                    best_status = status
                    best_member = member
                    best_symbol_offset = symbol_offset
                    best_len = len(text)
                    best_sha1 = run(["sha1sum", str(text_path)]).split()[0] if text else ""
                if status == "exact":
                    break
            if best_status == "exact":
                break
        rows.append((
            f"0x{addr:08X}",
            name,
            f"0x{rom_off:06X}",
            best_member,
            f"0x{best_symbol_offset:X}" if best_member else "",
            str(best_len),
            best_status,
            best_sha1,
        ))

    args.output_tsv.parent.mkdir(parents=True, exist_ok=True)
    with open(args.output_tsv, "w", newline="") as f:
        writer = csv.writer(f, delimiter="\t")
        writer.writerow(["addr", "name", "rom_offset", "archive_member", "symbol_offset", "text_size", "status", "text_sha1"])
        writer.writerows(rows)

    counts = {}
    for row in rows:
        counts[row[6]] = counts.get(row[6], 0) + 1
    for status, count in sorted(counts.items()):
        print(f"{status}\t{count}")
    print(args.output_tsv)


if __name__ == "__main__":
    main()
