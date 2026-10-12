#!/usr/bin/env python3
"""Validate zero-mode face UV extrema selection in the retail renderer."""
import argparse
import hashlib
import json
import random
import struct
from pathlib import Path

from unicorn import Uc, UC_ARCH_MIPS, UC_MODE_BIG_ENDIAN, UC_MODE_MIPS32
from unicorn import mips_const as r

ROOT = Path(__file__).resolve().parent.parent
ENTRY, END = 0x80014C74, 0x80014D84
STACK, DESCRIPTOR = 0x807FF000, 0x80300000


def put32(mu, address, value):
    mu.mem_write(address & 0x1FFFFFFF, struct.pack(">I", value & 0xFFFFFFFF))


def oracle(uv):
    min_s = min_t = 0x2000
    max_s = max_t = flags = 0
    for index, (s, t) in enumerate(uv):
        if t < min_t:
            min_t, flags = t, (flags & ~0xC0) | (index << 6)
        if t > max_t:
            max_t, flags = t, (flags & ~0x0C) | (index << 2)
        if s < min_s:
            min_s, flags = s, (flags & ~0x30) | (index << 4)
        if s > max_s:
            max_s, flags = s, (flags & ~0x03) | index
    return min_s, min_t, max_s, max_t, flags


def run(code, uv):
    mu = Uc(UC_ARCH_MIPS, UC_MODE_MIPS32 | UC_MODE_BIG_ENDIAN)
    mu.mem_map(0, 0x800000)
    mu.mem_write(ENTRY & 0x1FFFFFFF, code)
    descriptor = bytes(24)
    mu.mem_write(DESCRIPTOR & 0x1FFFFFFF, descriptor)
    for index, (s, t) in enumerate(uv):
        mu.mem_write((STACK + 0x18 + index * 2) & 0x1FFFFFFF, struct.pack(">h", s))
        mu.mem_write((STACK + 0x20 + index * 2) & 0x1FFFFFFF, struct.pack(">h", t))
    mu.reg_write(r.UC_MIPS_REG_CP0_STATUS, 1 << 29)
    mu.reg_write(r.UC_MIPS_REG_SP, STACK)
    mu.reg_write(r.UC_MIPS_REG_23, DESCRIPTOR)  # s7
    mu.reg_write(r.UC_MIPS_REG_21, len(uv))     # s5
    put32(mu, STACK + 0x8C, STACK + 0x18)
    mu.emu_start(ENTRY, END, timeout=1000000, count=3000)
    assert mu.reg_read(r.UC_MIPS_REG_PC) in (END - 4, END)
    min_s, min_t, max_s, max_t, flags = oracle(uv)
    assert mu.reg_read(r.UC_MIPS_REG_A1) == (min_t & 0xFFFFFFFF), (
        uv, (min_s, min_t, max_s, max_t, flags),
        [hex(mu.reg_read(register)) for register in (r.UC_MIPS_REG_A1, r.UC_MIPS_REG_A2,
                                                      r.UC_MIPS_REG_A3, r.UC_MIPS_REG_10)])
    assert mu.reg_read(r.UC_MIPS_REG_A2) == (min_s & 0xFFFFFFFF)
    assert mu.reg_read(r.UC_MIPS_REG_A3) == (max_t & 0xFFFFFFFF)
    assert mu.reg_read(r.UC_MIPS_REG_10) == (max_s & 0xFFFFFFFF)
    assert struct.unpack(">I", mu.mem_read(DESCRIPTOR & 0x1FFFFFFF, 4))[0] == flags << 24


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--report", type=Path, required=True)
    parser.add_argument("--random-cases", type=int, default=256)
    args = parser.parse_args()
    rom = (ROOT / "baseroms/offroad.us.z64").read_bytes()
    offset = ENTRY - 0x80000000 + 0xC00
    code = rom[offset:offset + END - ENTRY]
    rng = random.Random(0x14C74)
    cases = [[(64, 160), (32, 96), (128, 224)],
             [(64, 160), (32, 96), (128, 224), (16, 96)]]
    for _ in range(args.random_cases):
        count = rng.choice((3, 4))
        cases.append([(rng.randrange(0, 0x2000), rng.randrange(0, 0x2000))
                      for _ in range(count)])
    for uv in cases:
        run(code, uv)
    corrupt = code.replace(bytes.fromhex("00081180"), bytes.fromhex("00000000"), 1)
    assert corrupt != code
    try:
        run(corrupt, cases[1])
        detected = False
    except AssertionError:
        detected = True
    assert detected, "negative control was not detected"
    report = {
        "entry": f"{ENTRY:08X}", "end": f"{END:08X}", "bytes": END - ENTRY,
        "cases": len(cases), "negative_control_detected": detected,
        "rom_sha256": hashlib.sha256(rom).hexdigest(),
        "test_sha256": hashlib.sha256(Path(__file__).read_bytes()).hexdigest(),
        "scope": "Zero-mode signed UV extrema, packed extrema-index byte, descriptor update, and argument registers at the texture adapter boundary. Nonzero alternate branch excluded.",
    }
    args.report.parent.mkdir(parents=True, exist_ok=True)
    args.report.write_text(json.dumps(report, indent=2) + "\n")
    print(f"polygon zero-mode UV bounds: {len(cases)} retail/oracle cases passed")


if __name__ == "__main__":
    main()
