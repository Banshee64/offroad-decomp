#!/usr/bin/env python3
"""Plan index boundary fixes from derive_function_starts.py --dump output.

Recovered starts are trusted only when referenced (jal target, stored code
pointer, lui/addiu or lui/ori constructed address) or confirmed in
function_starts.tsv; untrusted ones are folded into the previous function.
For each recovered function F, inner index labels become ignore candidates and
an unindexed start becomes a new function_starts row. F is left untouched when
any index range overlapping it is semantic C, an absorbed inner label has a
src/nonmatching draft or is named in Makefile/scripts, is a confirmed start, or when an inner label with
code is not a branch/jump target inside F.

usage: plan_function_boundaries.py DERIVED_TSV OUT_DIR [--include-unreferenced]

--include-unreferenced also trusts recovered starts with no reference; the
sweep only produces those right after a completed function (`jr ra` + delay
slot, no pending branch/jump-table target), e.g. dead code or routines reached
through computed tables.
writes OUT_DIR/ignore_labels.txt, OUT_DIR/new_starts.tsv, OUT_DIR/skipped.tsv
"""
import bisect
import csv
import re
import sys
from pathlib import Path

from audit_split_functions import branch_target

ROOT = Path(__file__).resolve().parents[1]
ROM_BASE = 0xC00


def main() -> int:
    derived_path, out_dir = Path(sys.argv[1]), Path(sys.argv[2])
    include_unreferenced = '--include-unreferenced' in sys.argv[3:]
    out_dir.mkdir(parents=True, exist_ok=True)
    rom = (ROOT / 'baseroms/offroad.us.z64').read_bytes()

    def word(addr):
        off = addr - 0x80000000 + ROM_BASE
        return int.from_bytes(rom[off:off + 4], 'big')

    rows = list(csv.DictReader(open(ROOT / 'configs/offroad.c_replacements.tsv'), delimiter='\t'))
    ranges = sorted((int(r['name'][5:], 16), int(r['byte_count'], 16), r['name']) for r in rows)
    starts = [s for s, _, _ in ranges]
    text_end = ranges[-1][0] + ranges[-1][1]

    refs, his = set(), {}
    for a in range(starts[0], text_end, 4):
        x = word(a)
        op, rs, rt, imm = x >> 26, (x >> 21) & 31, (x >> 16) & 31, x & 0xFFFF
        if op == 3:
            refs.add((a & 0xF0000000) | ((x & 0x3FFFFFF) << 2))
        if op == 0xF:
            his[rt] = (a, imm)
        elif op in (9, 0xD) and rs in his and a - his[rs][0] <= 64:
            lo = imm if op == 0xD else (imm - 0x10000 if imm & 0x8000 else imm)
            refs.add(((his[rs][1] << 16) + lo) & 0xFFFFFFFF)
    for off in range(0, len(rom) - 3, 4):
        refs.add(int.from_bytes(rom[off:off + 4], 'big'))
    confirmed = {int(r['ram_start'], 16)
                 for r in csv.DictReader(open(ROOT / 'configs/offroad.us.function_starts.tsv'), delimiter='\t')}

    named = set()
    for path in [ROOT / 'Makefile', *ROOT.glob('scripts/*.py')]:
        named |= set(re.findall(r'func_[0-9A-F]{8}', path.read_text()))
    named |= {p.stem for p in ROOT.glob('src/nonmatching/**/func_*.c')}

    derived = []
    for line in derived_path.read_text().split('\n'):
        if not line.strip():
            continue
        s, size = line.split('\t')
        s, e = int(s, 16), int(s, 16) + int(size, 16)
        if derived and s not in refs and s not in confirmed and not include_unreferenced:
            derived[-1] = (derived[-1][0], e)
        else:
            derived.append((s, e))

    ignore, new_starts, skipped = [], [], []
    for s, e in derived:
        lo = bisect.bisect_right(starts, s) - 1
        hi = bisect.bisect_left(starts, e)
        overlap = [ranges[k] for k in range(max(lo, 0), hi)]
        inner = [r for r in overlap if s < r[0] < e]
        if s in starts and not inner:
            continue
        targets = set()
        for pc in range(s, e, 4):
            bt = branch_target(word(pc), pc)
            if bt and bt[0] != 'bal':
                targets.add(bt[1])
        reasons = []
        for start, _size, name in overlap:
            src = ROOT / f'src/c_targets/{name}.c'
            if 'OFFROAD_GAS_EXACT' not in src.read_text():
                reasons.append(f'{name} semantic')
        for start, _size, name in inner:
            if name in named:
                reasons.append(f'{name} named')
            if start in confirmed:
                reasons.append(f'{name} confirmed')
            elif start not in targets and word(start) != 0:
                reasons.append(f'{name} not a branch target')
            elif start in refs:
                reasons.append(f'{name} referenced')
        if reasons:
            skipped.append(f'{s:08X}\t{e - s:X}\t' + '; '.join(sorted(set(reasons))))
            continue
        ignore.extend(name for _s, _z, name in inner)
        if s not in starts:
            new_starts.append(s)

    (out_dir / 'ignore_labels.txt').write_text(''.join(f'{n}\n' for n in ignore))
    (out_dir / 'new_starts.tsv').write_text(''.join(f'0x{s:08X}\tfunc_{s:08X}\n' for s in new_starts))
    (out_dir / 'skipped.tsv').write_text(''.join(f'{x}\n' for x in skipped))
    print(f'functions {len(derived)} ignore {len(ignore)} new_starts {len(new_starts)} skipped {len(skipped)}')
    return 0


if __name__ == '__main__':
    raise SystemExit(main())
