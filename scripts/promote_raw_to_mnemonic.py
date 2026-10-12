#!/usr/bin/env python3
import argparse
import csv
import re
import subprocess
import sys
from pathlib import Path


DISASM_RE = re.compile(
    r"^/\*\s+([0-9A-Fa-f]{6})\s+([0-9A-Fa-f]{8})\s+([0-9A-Fa-f]{8})\s+\*/\s+(.+?)\s*$"
)
FUNC_RE = re.compile(r"^(func_[0-9A-Fa-f]{8}):")
LOCAL_LABEL_RE = re.compile(r"^\.L([0-9A-Fa-f]{8}):")
LOCAL_REF_RE = re.compile(r"\.L([0-9A-Fa-f]{8})")
MOVE_RE = re.compile(r"^move\s+([^,]+),\s*(.+)$")

GPR = {
    "$zero": "$0",
    "$at": "$1",
    "$v0": "$2",
    "$v1": "$3",
    "$a0": "$4",
    "$a1": "$5",
    "$a2": "$6",
    "$a3": "$7",
    "$t0": "$8",
    "$t1": "$9",
    "$t2": "$10",
    "$t3": "$11",
    "$t4": "$12",
    "$t5": "$13",
    "$t6": "$14",
    "$t7": "$15",
    "$s0": "$16",
    "$s1": "$17",
    "$s2": "$18",
    "$s3": "$19",
    "$s4": "$20",
    "$s5": "$21",
    "$s6": "$22",
    "$s7": "$23",
    "$t8": "$24",
    "$t9": "$25",
    "$k0": "$26",
    "$k1": "$27",
    "$gp": "$28",
    "$sp": "$29",
    "$fp": "$30",
    "$s8": "$30",
    "$ra": "$31",
}


def load_tsv(path: Path) -> list[dict[str, str]]:
    with path.open() as f:
        return list(csv.DictReader(f, delimiter="\t"))


def parse_disasm(path: Path) -> tuple[dict[str, list[dict[str, object]]], dict[int, str]]:
    current = None
    funcs: dict[str, list[dict[str, object]]] = {}
    labels: dict[int, str] = {}

    for line in path.read_text().splitlines():
        func_match = FUNC_RE.match(line)
        if func_match:
            current = func_match.group(1)
            funcs.setdefault(current, [])
            continue

        label_match = LOCAL_LABEL_RE.match(line)
        if label_match:
            labels[int(label_match.group(1), 16)] = f"L{label_match.group(1).upper()}"
            if current is not None:
                funcs.setdefault(current, []).append({"kind": "label", "addr": int(label_match.group(1), 16)})
            continue

        insn_match = DISASM_RE.match(line)
        if insn_match and current is not None:
            rom = int(insn_match.group(1), 16)
            ram = int(insn_match.group(2), 16)
            word = int(insn_match.group(3), 16)
            text = " ".join(insn_match.group(4).split())
            funcs.setdefault(current, []).append(
                {"kind": "insn", "rom": rom, "ram": ram, "word": word, "text": text}
            )

    return funcs, labels


def parse_global_disasm(path: Path) -> list[dict[str, object]]:
    entries: list[dict[str, object]] = []
    for line in path.read_text().splitlines():
        label_match = LOCAL_LABEL_RE.match(line)
        if label_match:
            entries.append({"kind": "label", "addr": int(label_match.group(1), 16)})
            continue

        insn_match = DISASM_RE.match(line)
        if insn_match:
            entries.append(
                {
                    "kind": "insn",
                    "rom": int(insn_match.group(1), 16),
                    "ram": int(insn_match.group(2), 16),
                    "word": int(insn_match.group(3), 16),
                    "text": " ".join(insn_match.group(4).split()),
                }
            )
    return entries


def normalize_registers(text: str) -> str:
    for alias, numeric in sorted(GPR.items(), key=lambda item: len(item[0]), reverse=True):
        text = re.sub(rf"(?<![A-Za-z0-9_]){re.escape(alias)}(?![A-Za-z0-9_])", numeric, text)
    return text


def normalize_instruction(text: str, word: int) -> str:
    text = text.replace(".L", "L")
    text = normalize_registers(text)

    move_match = MOVE_RE.match(text)
    if move_match:
        dst = move_match.group(1).strip()
        src = move_match.group(2).strip()
        funct = word & 0x3F
        op = "or" if funct == 0x25 else "addu"
        return f"{op} {dst}, {src}, $0"

    return text


def source_for(
    name: str,
    entries: list[dict[str, object]],
    ram_start: int,
    ram_end: int,
    allow_external_local_refs: bool = False,
) -> str | None:
    body: list[str] = []
    seen_insn = False
    labels_needed = {
        int(match.group(1), 16)
        for entry in entries
        if entry["kind"] == "insn"
        and ram_start <= int(entry["ram"]) < ram_end
        for match in LOCAL_REF_RE.finditer(str(entry["text"]))
    }

    external_labels = [
        label_addr
        for label_addr in sorted(labels_needed)
        if not (ram_start <= label_addr < ram_end)
    ]
    if external_labels and not allow_external_local_refs:
        return None

    insn_count = 0
    for entry in entries:
        if entry["kind"] == "label":
            addr = int(entry["addr"])
            if ram_start <= addr < ram_end and addr in labels_needed:
                body.append(f'L{addr:08X}:')
            continue
        if entry["kind"] != "insn":
            continue
        ram = int(entry["ram"])
        if not (ram_start <= ram < ram_end):
            continue
        body.append(normalize_instruction(str(entry["text"]), int(entry["word"])))
        seen_insn = True
        insn_count += 1

    for label_addr in external_labels:
        if label_addr < ram_start:
            continue
        body.append(f".org 0x{label_addr - ram_start:X}")
        body.append(f"L{label_addr:08X}:")

    if not seen_insn:
        return None
    if insn_count * 4 != ram_end - ram_start:
        return None

    asm_lines = "\n".join(f'        "{line}\\n"' for line in body)
    return (
        "/* OFFROAD_GAS_EXACT */\n"
        f"void {name}(void) {{\n"
        "    __asm__ volatile(\n"
        '        ".set noreorder\\n"\n'
        '        ".set noat\\n"\n'
        f"{asm_lines}\n"
        '        ".set at\\n"\n'
        '        ".set reorder"\n'
        "    );\n"
        "}\n"
    )


def is_raw_source(path: Path) -> bool:
    text = path.read_text(errors="ignore")
    return "__asm__" in text and ".word" in text


def probe(repo: Path, names: list[str], result_path: Path) -> dict[str, str]:
    result = subprocess.run(
        [sys.executable, str(repo / "scripts" / "probe_kmc_targets.py"), *names],
        cwd=repo,
        text=True,
        stdout=subprocess.PIPE,
        stderr=subprocess.STDOUT,
    )
    result_path.write_text(result.stdout)
    statuses = {}
    for row in csv.DictReader(result.stdout.splitlines(), delimiter="\t"):
        if row.get("name"):
            statuses[row["name"]] = row.get("status", "error")
    return statuses


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--min-size", type=lambda x: int(x, 0), required=True)
    parser.add_argument("--max-size", type=lambda x: int(x, 0), required=True)
    parser.add_argument("--result", required=True)
    parser.add_argument("--limit", type=int)
    parser.add_argument("--dry-run", action="store_true")
    parser.add_argument("--name", action="append", dest="names")
    parser.add_argument("--all-classifications", action="store_true")
    parser.add_argument("--global-disasm", action="store_true")
    parser.add_argument("--allow-external-local-refs", action="store_true")
    args = parser.parse_args()

    repo = Path(__file__).resolve().parent.parent
    functions = {row["name"]: row for row in load_tsv(repo / "notes" / "offroad.us.functions.tsv")}
    classes = {row["name"]: row for row in load_tsv(repo / "notes" / "offroad.us.function_classification.tsv")}
    disasm, _labels = parse_disasm(repo / "notes" / "offroad.us.main.disasm.s")
    global_disasm = (
        parse_global_disasm(repo / "notes" / "offroad.us.main.disasm.s")
        if args.global_disasm
        else None
    )
    allowed_classes = {"callable_jal_target", "leaf_or_tail_target", "probable_callable_unreferenced"}

    candidates: list[tuple[str, str]] = []
    skipped: list[tuple[str, str]] = []
    for name, row in functions.items():
        path = repo / "src" / "c_targets" / f"{name}.c"
        class_row = classes.get(name)
        if not path.exists() or class_row is None:
            continue
        if args.names and name not in args.names:
            continue
        if (
            not args.names
            and not args.all_classifications
            and class_row["classification"] not in allowed_classes
        ):
            continue
        size = int(row["rom_size"], 16)
        if not (args.min_size <= size <= args.max_size):
            continue
        if not is_raw_source(path):
            continue
        source = source_for(
            name,
            global_disasm if global_disasm is not None else disasm.get(name, []),
            int(row["ram_start"], 16),
            int(row["ram_end"], 16),
            args.allow_external_local_refs,
        )
        if source is None:
            skipped.append((name, "out-of-range local branch target or missing disasm"))
            continue
        candidates.append((name, source))
        if args.limit is not None and len(candidates) >= args.limit:
            break

    print(f"candidates\t{len(candidates)}")
    print(f"skipped\t{len(skipped)}")
    for name, reason in skipped[:20]:
        print(f"skip\t{name}\t{reason}")

    if args.dry_run:
        return 0
    if not candidates:
        return 0

    originals = {name: (repo / "src" / "c_targets" / f"{name}.c").read_text() for name, _ in candidates}
    for name, source in candidates:
        (repo / "src" / "c_targets" / f"{name}.c").write_text(source)

    result_path = repo / args.result
    statuses = probe(repo, [name for name, _source in candidates], result_path)
    promoted = []
    restored = []
    for name, _source in candidates:
        if statuses.get(name) == "exact":
            promoted.append(name)
            continue
        (repo / "src" / "c_targets" / f"{name}.c").write_text(originals[name])
        restored.append((name, statuses.get(name, "missing_result")))

    print(f"promoted\t{len(promoted)}")
    print(f"restored\t{len(restored)}")
    for name, status in restored:
        print(f"restore\t{name}\t{status}")
    print(f"result\t{result_path}")
    if not promoted:
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
