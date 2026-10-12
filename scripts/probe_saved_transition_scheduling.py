#!/usr/bin/env python3
"""Probe identity-only delay scheduling; never promote diagnostic candidates."""
import json
from pathlib import Path
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[1]


def main():
    source = (ROOT / 'src/nonmatching/state/func_8004976C.c').read_text()
    old = '''#ifndef OFFROAD_HOST_TEST
        __asm__("nop" : "=r"(converted)
                : "0"(converted) : "$4");
#endif
        coordinate = origin - converted;
        object[15] = coordinate;
        if (progress >= term) break;'''
    assert source.count(old) == 1
    destination = ROOT / 'build/saved-transition-scheduling'
    destination.mkdir(exist_ok=True)
    out = Path(tempfile.mkdtemp(prefix='probe-', dir=destination))
    reference = (ROOT / 'baseroms/offroad.us.z64').read_bytes()[0x4A36C:0x4A510]
    rows = []
    variants = {}
    for nops in ('', 'nop', 'nop\\n\\tnop'):
        marker = f'__asm__("{nops}" : "=r"(converted) : "0"(converted));'
        body = marker + ' coordinate = origin - converted; object[15] = coordinate;'
        variants['duplicated-' + nops] = ('if (progress >= term) { ' + body + ' break; } ' + body)
        variants['duplicated-volatile-' + nops] = variants['duplicated-' + nops].replace('__asm__(', '__asm__ volatile(')
    variants['coordinate-identity'] = '''coordinate = origin;
        __asm__("nop\\n\\tnop" : "=r"(coordinate) : "0"(coordinate), "f"(term));
        coordinate -= converted; object[15] = coordinate;
        if (progress >= term) break;'''
    variants['converted-early'] = '''__asm__("nop\\n\\tnop" : "=r"(converted) : "0"(converted));
        coordinate = origin - converted; object[15] = coordinate;
        if (progress >= term) break;'''
    for name, replacement in variants.items():
        candidate = source.replace(old, replacement)
        stem = out / f'variant{len(rows):02d}'
        src = stem.with_suffix('.c')
        src.write_text(candidate)
        result = subprocess.run([
            sys.executable, str(ROOT / 'scripts/kmc_text_blob.py'), str(src),
            'func_8004976C', '0', str(stem.with_suffix('.s')),
            str(stem.with_suffix('.bin'))], capture_output=True, text=True)
        stem.with_suffix('.log').write_text(result.stdout + result.stderr)
        if result.returncode:
            raise SystemExit(f'compile failed: {stem}')
        body = stem.with_suffix('.full.bin').read_bytes()
        same = sum(body[i:i+4] == reference[i:i+4] for i in range(0, len(reference), 4))
        exact = body[:len(reference)] == reference and not any(body[len(reference):])
        row = dict(source=str(src), variant=name, equal_words=same, exact=exact)
        rows.append(row)
        print(json.dumps(row), flush=True)
        (out / 'report.json').write_text(json.dumps(rows, indent=2) + '\n')
        if exact:
            break


if __name__ == '__main__':
    main()
