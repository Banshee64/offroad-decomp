#!/usr/bin/env python3
"""Decompile game-region scaffolds with m2c, compile with KMC -g, compare to ROM.

Exploratory only: writes candidates and results under OUT_DIR, never touches
src/ or the ROM build. Exact byte matches still need cleanup, behavior tests and
`make c-verify` before promotion. Run serially (KMC writes into its bin dir).

usage: m2c_g_sweep.py OUT_DIR [--max-bytes N] [--limit N] [--only func_X ...]
                      [--retry STATUS] [--unprototype]

--retry STATUS reruns entries whose recorded status is STATUS (e.g.
compile-error); --unprototype turns m2c's guessed extern function prototypes
into old-style `()` declarations (m2c often guesses wrong arity; note that
unprototyped float arguments are promoted to double).
"""
import argparse
import csv
import json
import os
import re
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
M2C = ROOT / 'tools/venv-m2c/bin/m2c'
GAME_END = 0x80050000

PRELUDE = '''/* kmc-flags: -g */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_types.h"
typedef float f32;
typedef double f64;
#define NULL 0
typedef signed char s8;
typedef s32 M2C_UNK;
typedef s32 M2C_UNK32;
typedef s16 M2C_UNK16;
typedef s8 M2C_UNK8;
#define M2C_FIELD(expr, type, offset) (*(type)((u8 *)(expr) + (offset)))
#define M2C_BITWISE(type, expr) (((union { __typeof__(expr) a; type b; }){ .a = (expr) }).b)
'''


def fix_signature(body: str, name: str) -> str:
    """m2c omits unused leading parameters (e.g. `f(arg3, arg4)`); restore their
    positions so the remaining arguments land in the right registers/stack slots."""
    match = re.search(rf'^([^\n;]*\b{name})\(([^)]*)\) \{{', body, re.M)
    if not match or match.group(2).strip() in ('', 'void'):
        return body
    params = [p.strip() for p in match.group(2).split(',')]
    named = {}
    for param in params:
        arg = re.search(r'\barg(\d+)$', param)
        if not arg:
            return body
        named[int(arg.group(1))] = param
    if sorted(named) == list(range(len(named))):
        return body
    full = ', '.join(named.get(i, f's32 arg{i}') for i in range(max(named) + 1))
    return body[:match.start(2)] + full + body[match.end(2):]


def unprototype(body: str) -> str:
    """`T func_X(args); /* extern */` -> `T func_X();`."""
    return re.sub(r'^([^\n;()]*\bfunc_[0-9A-F]{8})\([^;\n]*\);(\s*/\* extern \*/)?',
                  r'\1();', body, flags=re.M)


def spurious_failure(comp) -> bool:
    """Wine sometimes dies before cc1 runs (only loader/page-fault noise)."""
    if comp.returncode == 0:
        return False
    lines = [x for x in comp.stdout.splitlines()
             if x.strip() and 'page fault' not in x and 'radv is not' not in x]
    return not lines


def rom_slice(rom: bytes, name: str, size: int) -> bytes:
    off = int(name[5:], 16) - 0x80000000 + 0xC00
    return rom[off:off + size]


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument('out_dir', type=Path)
    ap.add_argument('--max-bytes', type=int, default=1 << 30)
    ap.add_argument('--limit', type=int, default=0)
    ap.add_argument('--only', nargs='*')
    ap.add_argument('--retry')
    ap.add_argument('--unprototype', action='store_true')
    args = ap.parse_args()
    out = args.out_dir.resolve()
    out.mkdir(parents=True, exist_ok=True)
    rom = (ROOT / 'baseroms/offroad.us.z64').read_bytes()
    rows = list(csv.DictReader(open(ROOT / 'configs/offroad.c_replacements.tsv'), delimiter='\t'))
    todo = []
    for row in rows:
        name, size = row['name'], int(row['byte_count'], 16)
        src = ROOT / f'src/c_targets/{name}.c'
        if args.only and name not in args.only:
            continue
        if 'OFFROAD_GAS_EXACT' not in src.read_text() or int(name[5:], 16) >= GAME_END:
            continue
        if size > args.max_bytes or size < 12:
            continue
        todo.append((size, name, row['byte_count']))
    todo.sort()
    if args.limit:
        todo = todo[:args.limit]
    results_path = out / 'results.jsonl'
    done = set()
    if results_path.exists():
        records = [json.loads(line) for line in results_path.read_text().splitlines() if line]
        if args.retry:
            kept = [r for r in records if r.get('status') != args.retry]
            results_path.write_text(''.join(json.dumps(r) + '\n' for r in kept))
            records = kept
        done = {r['name'] for r in records}
    with results_path.open('a') as results:
        for size, name, byte_count in todo:
            if name in done:
                continue
            rec = {'name': name, 'bytes': size}
            asm = out / f'{name}.s'
            conv = subprocess.run([sys.executable, str(ROOT / 'scripts/scaffold_to_m2c_asm.py'),
                                   str(ROOT / f'src/c_targets/{name}.c'), name],
                                  capture_output=True, text=True)
            if conv.returncode:
                rec['status'] = 'convert-error'
            else:
                asm.write_text(conv.stdout)
                dec = subprocess.run([str(M2C), '-t', 'mips-gcc-c', '--valid-syntax', str(asm)],
                                     capture_output=True, text=True, timeout=120)
                body = dec.stdout
                if dec.returncode or 'Decompilation failure' in body or 'M2C_ERROR' in body or not body.strip():
                    rec['status'] = 'm2c-error'
                else:
                    csrc = out / f'{name}.c'
                    body = fix_signature(body, name)
                    if args.unprototype:
                        body = unprototype(body)
                    csrc.write_text(PRELUDE + body)
                    binp = out / f'{name}.text.bin'
                    binp.unlink(missing_ok=True)
                    for _attempt in range(3):
                        comp = subprocess.run([sys.executable, str(ROOT / 'scripts/kmc_text_blob.py'), str(csrc),
                                               name, byte_count, str(out / f'{name}.wrapper.s'), str(binp)],
                                              stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
                        if not spurious_failure(comp):
                            break
                    if comp.returncode or not binp.exists():
                        rec['status'] = 'compile-error'
                        rec['log'] = comp.stdout[-400:]
                    else:
                        got, ref = binp.read_bytes()[:size], rom_slice(rom, name, size)
                        words = sum(got[i:i + 4] != ref[i:i + 4] for i in range(0, size, 4))
                        rec['status'] = 'match' if got == ref else 'diff'
                        rec['diff_words'] = words
            results.write(json.dumps(rec) + '\n')
            results.flush()
            print(name, size, rec['status'], rec.get('diff_words', ''), flush=True)
    return 0


if __name__ == '__main__':
    raise SystemExit(main())
