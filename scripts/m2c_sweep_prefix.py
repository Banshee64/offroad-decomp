#!/usr/bin/env python3
"""Find sweep candidates whose complete compiled function equals a retail prefix
while the indexed span continues with more code: likely missed function starts."""
import json
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
JR_RA = bytes.fromhex('03e00008')


def main():
    sweep = Path(sys.argv[1])
    rom = (ROOT / 'baseroms/offroad.us.z64').read_bytes()
    for line in (sweep / 'results.jsonl').read_text().splitlines():
        rec = json.loads(line)
        if rec['status'] != 'diff':
            continue
        name, size = rec['name'], rec['bytes']
        off = int(name[5:], 16) - 0x80000000 + 0xC00
        ref = rom[off:off + size]
        got = (sweep / f'{name}.text.bin').read_bytes()[:size]
        body = got.rstrip(b'\0')
        end = (len(body) + 3) // 4 * 4
        # Complete candidate: ends with jr ra + delay slot, all later bytes zero.
        if end < 8 or JR_RA not in [got[i:i + 4] for i in range(end - 8, end, 4)]:
            continue
        end = max(i for i in range(0, end, 4) if got[i:i + 4] == JR_RA) + 8
        if got[:end] == ref[:end] and any(ref[end:]):
            rest = ref[end:]
            print(f'{name}\tspan={size}\tfunction={end}\tnext=0x{int(name[5:], 16) + end:08X}\trest={rest[:8].hex()}')


if __name__ == '__main__':
    main()
