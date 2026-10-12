#!/usr/bin/env python3
"""Recover game-region function boundaries from ROM code and compare with the index.

Linear sweep from the first indexed game function. Within a function, every
conditional branch, plain `j` and jump-table case extends the furthest pending
target. A `jr $ra` ends the function when no pending target lies beyond its
delay slot; following zero words are alignment padding. A `jal` target or
stored/constructed code address that is reached while nothing is pending also
starts a function (covers routines that never return).

Jump tables: a `jr $reg` (not $ra) uses the nearest preceding `lui`+`lw`
pair; consecutive table words that point inside the current function's
plausible extent are added as targets.

Read-only. Prints index starts the sweep considers internal (`INTERNAL`) and
recovered starts missing from the index (`MISSING`).

usage: derive_function_starts.py [--end ADDR] [--dump]
"""
import argparse
import bisect
import csv
from pathlib import Path

from audit_split_functions import branch_target

ROOT = Path(__file__).resolve().parents[1]
ROM_BASE = 0xC00
JR_RA = 0x03E00008


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument('--end', type=lambda x: int(x, 0), default=0x80050000)
    ap.add_argument('--dump', action='store_true', help='print recovered functions')
    args = ap.parse_args()
    rom = (ROOT / 'baseroms/offroad.us.z64').read_bytes()
    rows = list(csv.DictReader(open(ROOT / 'configs/offroad.c_replacements.tsv'), delimiter='\t'))
    ranges = sorted((int(r['name'][5:], 16), int(r['byte_count'], 16), r['name']) for r in rows)
    text_end = ranges[-1][0] + ranges[-1][1]
    first = ranges[0][0]

    def word(addr):
        off = addr - 0x80000000 + ROM_BASE
        return int.from_bytes(rom[off:off + 4], 'big')

    in_text = lambda v: first <= v < text_end and v % 4 == 0  # noqa: E731

    jal_targets = set()
    for addr in range(first, text_end, 4):
        w = word(addr)
        if w >> 26 == 3:
            jal_targets.add((addr & 0xF0000000) | ((w & 0x3FFFFFF) << 2))
    data_ptrs = set()
    for off in range(0, len(rom) - 3, 4):
        ram = off - ROM_BASE + 0x80000000
        if first <= ram < text_end:
            continue
        v = int.from_bytes(rom[off:off + 4], 'big')
        if in_text(v):
            data_ptrs.add(v)

    def table_targets(pc):
        """Targets of a `jr $reg` jump table: lui rX,hi ... lw rY,lo(rX)."""
        his = {}
        base = None
        for back in range(pc - 4 * 12, pc, 4):
            w = word(back)
            op, rs, rt, imm = w >> 26, (w >> 21) & 31, (w >> 16) & 31, w & 0xFFFF
            if op == 0xF:
                his[rt] = imm
            elif op == 0x23 and rs in his:
                base = ((his[rs] << 16) + (imm - 0x10000 if imm & 0x8000 else imm)) & 0xFFFFFFFF
        if base is None or not (0x80000000 <= base < 0x80400000):
            return []
        out = []
        addr = base
        while True:
            off = addr - 0x80000000 + ROM_BASE
            if off + 4 > len(rom):
                break
            v = int.from_bytes(rom[off:off + 4], 'big')
            if not in_text(v) or abs(v - pc) > 0x8000:
                break
            out.append(v)
            addr += 4
        return out

    funcs = []
    pc = first
    while pc < min(args.end, text_end):
        start = pc
        pending = start
        while pc < text_end:
            if pc > pending and pc != start and (pc in jal_targets or pc in data_ptrs) and word(pc - 8) == JR_RA:
                break
            w = word(pc)
            bt = branch_target(w, pc)
            if bt and bt[0] != 'bal' and bt[1] > pending:
                pending = bt[1]
            if (w & 0xFC1FFFFF) == 0x00000008 and (w >> 21) & 31 != 31:
                for t in table_targets(pc):
                    pending = max(pending, t)
            if w == JR_RA and pending <= pc + 4:
                pc += 8
                break
            pc += 4
        # trailing alignment padding
        while pc < text_end and word(pc) == 0 and pc % 16 != 0 and pc not in jal_targets:
            pc += 4
        funcs.append((start, pc))

    derived = {s for s, _ in funcs}
    index_starts = [s for s, _, _ in ranges if s < args.end]
    names = {s: n for s, _, n in ranges}
    if args.dump:
        for s, e in funcs:
            print(f'{s:08X}\t{e - s:X}')
        return 0
    internal = [s for s in index_starts if s not in derived]
    missing = [s for s in sorted(derived) if s not in names]
    for s in internal:
        # index start that is padding just before a derived start is benign
        tag = 'PAD' if all(word(a) == 0 for a in range(s, min((d for d in derived if d > s), default=s))) else 'INTERNAL'
        print(f'{tag}\t{names[s]}')
    for s in missing:
        print(f'MISSING\t{s:08X}\t{"jal" if s in jal_targets else ("ptr" if s in data_ptrs else "-")}')
    print(f'# derived {len(funcs)} index {len(index_starts)} internal {len(internal)} missing {len(missing)}')
    return 0


if __name__ == '__main__':
    raise SystemExit(main())
