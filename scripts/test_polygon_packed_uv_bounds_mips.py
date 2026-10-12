#!/usr/bin/env python3
"""Validate nonzero descriptor UV-selector decoding in the polygon renderer."""
import argparse
import hashlib
import json
import random
import struct
from pathlib import Path

from unicorn import Uc, UC_ARCH_MIPS, UC_MODE_BIG_ENDIAN, UC_MODE_MIPS32
from unicorn import mips_const as r

ROOT = Path(__file__).resolve().parent.parent
ENTRY, END = 0x80014D3C, 0x80014D84
STACK = 0x807FF000


def run(code, uv, selector):
    mu = Uc(UC_ARCH_MIPS, UC_MODE_MIPS32 | UC_MODE_BIG_ENDIAN)
    mu.mem_map(0, 0x800000)
    mu.mem_write(ENTRY & 0x1FFFFFFF, code)
    for index, (s, t) in enumerate(uv):
        mu.mem_write((STACK + 0x18 + index * 2) & 0x1FFFFFFF, struct.pack(">h", s))
        mu.mem_write((STACK + 0x20 + index * 2) & 0x1FFFFFFF, struct.pack(">h", t))
    mu.reg_write(r.UC_MIPS_REG_CP0_STATUS, 1 << 29)
    mu.reg_write(r.UC_MIPS_REG_SP, STACK)
    mu.reg_write(r.UC_MIPS_REG_2, selector & 3)  # v0, C74 branch-delay result
    mu.reg_write(r.UC_MIPS_REG_3, selector)      # v1, C78 result
    mu.mem_write((STACK + 0x8C) & 0x1FFFFFFF, struct.pack(">I", STACK + 0x18))
    mu.emu_start(ENTRY, END, timeout=1000000, count=1000)
    assert mu.reg_read(r.UC_MIPS_REG_PC) in (END - 4, END)
    assert mu.reg_read(r.UC_MIPS_REG_A1) == (uv[(selector >> 6) & 3][1] & 0xFFFFFFFF)
    assert mu.reg_read(r.UC_MIPS_REG_A2) == (uv[(selector >> 4) & 3][0] & 0xFFFFFFFF)
    assert mu.reg_read(r.UC_MIPS_REG_A3) == (uv[(selector >> 2) & 3][1] & 0xFFFFFFFF)
    assert mu.reg_read(r.UC_MIPS_REG_10) == (uv[selector & 3][0] & 0xFFFFFFFF)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--report", type=Path, required=True)
    parser.add_argument("--random-cases", type=int, default=256)
    args = parser.parse_args()
    rom = (ROOT / "baseroms/offroad.us.z64").read_bytes()
    offset = ENTRY - 0x80000000 + 0xC00
    code = rom[offset:offset + END - ENTRY]
    rng = random.Random(0x14D3C)
    cases = [([(10, 100), (20, 200), (30, 300), (40, 400)], 0x6C)]
    cases += [([(rng.randrange(-0x2000, 0x2000), rng.randrange(-0x2000, 0x2000))
               for _ in range(4)], rng.randrange(1, 256)) for _ in range(args.random_cases)]
    for uv, selector in cases:
        run(code, uv, selector)
    corrupt = code.replace(bytes.fromhex("00031883"), bytes.fromhex("00000000"), 1)
    assert corrupt != code
    try:
        run(corrupt, *cases[0])
        detected = False
    except AssertionError:
        detected = True
    assert detected, "negative control was not detected"
    report = {
        "entry": f"{ENTRY:08X}", "end": f"{END:08X}", "bytes": END - ENTRY,
        "cases": len(cases), "negative_control_detected": detected,
        "rom_sha256": hashlib.sha256(rom).hexdigest(),
        "test_sha256": hashlib.sha256(Path(__file__).read_bytes()).hexdigest(),
        "scope": "Nonzero selector byte decoding, parallel S/T stack arrays, and texture-adapter argument registers. Selector construction and texture call excluded.",
    }
    args.report.parent.mkdir(parents=True, exist_ok=True)
    args.report.write_text(json.dumps(report, indent=2) + "\n")
    print(f"polygon packed UV bounds: {len(cases)} retail/oracle cases passed")


if __name__ == "__main__":
    main()
