#!/usr/bin/env python3
"""Triage m2c_g_sweep matches: independent entry + own return + references.

usage: m2c_sweep_triage.py SWEEP_DIR
"""
import json
import re
import struct
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


def main():
    sweep = Path(sys.argv[1])
    disasm = (ROOT / 'notes/offroad.us.main.disasm.s').read_text()
    rom = (ROOT / 'baseroms/offroad.us.z64').read_bytes()
    # Function pointers stored as data words anywhere in the ROM image.
    words = set(struct.unpack('>%dI' % (len(rom) // 4), rom[:len(rom) // 4 * 4]))
    # Callback addresses built in code with lui + addiu/ori.
    his = {}
    for off in range(0x1050, 0x80069C60 - 0x80000000 + 0xC00, 4):  # main code ROM span
        word = int.from_bytes(rom[off:off + 4], 'big')
        op, rs, rt, imm = word >> 26, (word >> 21) & 31, (word >> 16) & 31, word & 0xFFFF
        if op == 0xF:
            his[rt] = (off, imm)
        elif op in (9, 0xD) and rs in his and off - his[rs][0] <= 64:
            low = imm if op == 0xD else (imm - 0x10000 if imm & 0x8000 else imm)
            words.add(((his[rs][1] << 16) + low) & 0xFFFFFFFF)
    out = []
    for line in (sweep / 'results.jsonl').read_text().splitlines():
        rec = json.loads(line)
        if rec['status'] != 'match':
            continue
        name = rec['name']
        addr = int(name[5:], 16)
        jal = len(re.findall(rf'\bjal\s+{name}\b', disasm))
        jump = len(re.findall(rf'\bj\s+{name}\b', disasm))
        internal = bool(re.search(rf'^\.L{name[5:]}:', disasm, re.M))
        asm = (sweep / f'{name}.s').read_text()
        has_return = 'jr $ra' in asm
        pointer = addr in words
        ok = has_return and not internal and (jal or pointer)
        out.append((ok, name, rec['bytes'], jal, jump, pointer, internal, has_return))
    for row in sorted(out, key=lambda r: (not r[0], r[1])):
        print('%-5s %s %5d jal=%d j=%d ptr=%d internal=%d return=%d' % ((('OK' if row[0] else 'SKIP'),) + row[1:]))
    good = [r for r in out if r[0]]
    print('OK', len(good), 'bytes', sum(r[2] for r in good), 'of', len(out), 'matches')


if __name__ == '__main__':
    main()
