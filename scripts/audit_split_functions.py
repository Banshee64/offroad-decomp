#!/usr/bin/env python3
"""List indexed game-region ranges whose branches or `j` jumps leave the range.

A conditional branch or plain `j` (not `jal`) into another indexed range usually
means a function was split at an internal label (or a tail jump/shared tail).
Read-only: prints candidates for manual boundary review.

usage: audit_split_functions.py [--all] [--only func_X ...]
"""
import argparse
import csv
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
GAME_END = 0x80050000
ROM_BASE = 0xC00


def branch_target(word: int, pc: int):
    op = word >> 26
    rs = (word >> 21) & 31
    rt = (word >> 16) & 31
    imm = word & 0xFFFF
    rel = pc + 4 + ((imm - 0x10000 if imm & 0x8000 else imm) << 2)
    if op in (4, 5, 6, 7, 0x14, 0x15, 0x16, 0x17):
        return 'b', rel
    if op == 1 and rt in (0, 1, 2, 3, 0x10, 0x11, 0x12, 0x13):
        return ('bal' if rt >= 0x10 else 'b'), rel
    if op == 0x11 and rs == 8:  # bc1f/bc1t(l)
        return 'b', rel
    if op == 2:
        return 'j', (pc & 0xF0000000) | ((word & 0x3FFFFFF) << 2)
    return None


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument('--all', action='store_true', help='include ranges already semantic C')
    ap.add_argument('--only', nargs='*')
    args = ap.parse_args()
    rom = (ROOT / 'baseroms/offroad.us.z64').read_bytes()
    rows = list(csv.DictReader(open(ROOT / 'configs/offroad.c_replacements.tsv'), delimiter='\t'))
    ranges = sorted((int(r['name'][5:], 16), int(r['byte_count'], 16), r['name']) for r in rows)
    starts = [s for s, _, _ in ranges]

    def owner(addr):
        import bisect
        i = bisect.bisect_right(starts, addr) - 1
        if i >= 0 and addr < ranges[i][0] + ranges[i][1]:
            return ranges[i]
        return None

    for start, size, name in ranges:
        if start >= GAME_END or (args.only and name not in args.only):
            continue
        src = ROOT / f'src/c_targets/{name}.c'
        if not args.all and src.exists() and 'OFFROAD_GAS_EXACT' not in src.read_text():
            continue
        hits = []
        for off in range(0, size, 4):
            pc = start + off
            word = int.from_bytes(rom[pc - 0x80000000 + ROM_BASE:][:4], 'big')
            bt = branch_target(word, pc)
            if not bt or bt[0] == 'bal':
                continue
            kind, tgt = bt
            if start <= tgt < start + size:
                continue
            dest = owner(tgt)
            where = f'{dest[2]}+0x{tgt - dest[0]:X}' if dest else 'unindexed'
            hits.append(f'{kind}@{pc:08X}->{tgt:08X} ({where})')
        if hits:
            print(f'{name}\t0x{size:X}\t' + '; '.join(hits))
    return 0


if __name__ == '__main__':
    raise SystemExit(main())
