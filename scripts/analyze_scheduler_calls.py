#!/usr/bin/env python3
import csv
import re
import sys
from bisect import bisect_right
from pathlib import Path


COMMENT_RE = re.compile(r"/\*\s*([0-9A-Fa-f]{6})\s+([0-9A-Fa-f]{8})\s+([0-9A-Fa-f]{8})\s*\*/\s*(.*)$")
JAL_RE = re.compile(r"\bjal\s+(func_[0-9A-Fa-f]{8}|[A-Za-z_][A-Za-z0-9_]*)")
IMM_ARG_RE = re.compile(
    r"\b(?:addiu|ori)\s+\$(a[0-3]),\s+\$(?:zero|0),\s+(-?0x[0-9A-Fa-f]+|-?\d+)"
)
MOVE_ARG_RE = re.compile(r"\bmove\s+\$(a[0-3]),\s+\$([A-Za-z0-9]+)")
LUI_RE = re.compile(r"\blui\s+\$(a[0-3]),\s+(0x[0-9A-Fa-f]+)")
ADDIU_SAME_RE = re.compile(r"\baddiu\s+\$(a[0-3]),\s+\$(a[0-3]),\s+(-?0x[0-9A-Fa-f]+|-?\d+)")


SCHEDULER_TARGETS = {
    "func_80043CF0": ("createSchedulerItem", 2),
    "func_80043D68": ("createSchedulerItemAfterCurrent", 2),
    "func_80043DBC": ("schedulerCallbackTrampoline", 0),
    "func_80043E28": ("createSchedulerCallbackTask", 2),
    "func_80043E6C": ("createSchedulerCallbackTaskAfterCurrent", 2),
    "func_80043EBC": ("setCurrentSchedulerCallbackAndDelay", 2),
    "func_80043EFC": ("tickSchedulerItems", 0),
    "func_80043FBC": ("yieldCurrentSchedulerItem", 2),
    "func_80043FF0": ("destroyCurrentSchedulerItem", 0),
    "func_8004407C": ("destroySchedulerItem", 1),
    "func_800440E8": ("destroySchedulerItemsByMask", 2),
    "func_80044158": ("findSchedulerItemByMask", 2),
    "func_800441A8": ("findSchedulerItemByMaskPredicate", 3),
    "func_8004424C": ("findSchedulerItemByEntry", 1),
    "func_80044278": ("findSchedulerItemByEntryPredicate", 2),
}


def parse_int(text: str) -> int:
    return int(text, 0)


def load_functions(path: Path) -> tuple[list[int], list[dict[str, str]]]:
    with path.open() as f:
        rows = list(csv.DictReader(f, delimiter="\t"))
    rows.sort(key=lambda row: int(row["ram_start"], 16))
    starts = [int(row["ram_start"], 16) for row in rows]
    return starts, rows


def find_caller(starts: list[int], rows: list[dict[str, str]], addr: int) -> str:
    idx = bisect_right(starts, addr) - 1
    if idx < 0:
        return "<before-functions>"
    row = rows[idx]
    if addr < int(row["ram_end"], 16):
        return row["name"]
    return "<unknown>"


def summarize_args(window: list[str], arg_count: int) -> str:
    args: dict[str, str] = {}
    hi_parts: dict[str, int] = {}
    for asm in window:
        if match := LUI_RE.search(asm):
            hi_parts[match.group(1)] = parse_int(match.group(2)) << 16
        if match := ADDIU_SAME_RE.search(asm):
            dst, src, imm = match.groups()
            if dst == src and src in hi_parts:
                args[dst] = f"ptr:{hi_parts[src] + parse_int(imm):#010x}"
        if match := IMM_ARG_RE.search(asm):
            args[match.group(1)] = f"imm:{parse_int(match.group(2)):#x}"
        if match := MOVE_ARG_RE.search(asm):
            args[match.group(1)] = f"move:{match.group(2)}"
    wanted = {f"a{i}" for i in range(arg_count)}
    return ",".join(f"{reg}={args[reg]}" for reg in sorted(args) if reg in wanted) if args else ""


def main() -> int:
    repo = Path(__file__).resolve().parent.parent
    disasm = repo / "notes" / "offroad.us.main.disasm.s"
    functions_path = repo / "notes" / "offroad.us.functions.tsv"
    if len(sys.argv) == 3:
        disasm = Path(sys.argv[1])
        functions_path = Path(sys.argv[2])
    elif len(sys.argv) != 1:
        raise SystemExit("usage: scripts/analyze_scheduler_calls.py [disasm functions.tsv]")

    starts, functions = load_functions(functions_path)
    parsed_lines: list[tuple[int, int, str]] = []
    for line in disasm.read_text().splitlines():
        match = COMMENT_RE.search(line)
        if match:
            parsed_lines.append((int(match.group(1), 16), int(match.group(2), 16), match.group(4).strip()))

    print("call_rom\tcall_ram\tcaller\ttarget\tmeaning\tnearby_args")
    for idx, (rom, ram, asm) in enumerate(parsed_lines):
        match = JAL_RE.search(asm)
        if not match:
            continue
        target = match.group(1)
        if target not in SCHEDULER_TARGETS:
            continue
        meaning, arg_count = SCHEDULER_TARGETS[target]
        window = [item[2] for item in parsed_lines[max(0, idx - 8) : idx]]
        if idx + 1 < len(parsed_lines):
            window.append(parsed_lines[idx + 1][2])
        print(
            f"0x{rom:06X}\t0x{ram:08X}\t{find_caller(starts, functions, ram)}\t"
            f"{target}\t{meaning}\t{summarize_args(window, arg_count)}"
        )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
