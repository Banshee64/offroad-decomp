#!/usr/bin/env python3
"""Validate active-face packed index decoding before renderer culling."""
import argparse
import hashlib
import json
import random
import struct
from pathlib import Path

from unicorn import Uc, UC_ARCH_MIPS, UC_MODE_BIG_ENDIAN, UC_MODE_MIPS32
from unicorn import mips_const as r

ROOT = Path(__file__).resolve().parent.parent
ENTRY, END = 0x80014A1C, 0x80014B14
STACK, DESCRIPTOR, SOURCE = 0x807FF000, 0x80300000, 0x80302000


def put32(mu, address, value):
    mu.mem_write(address & 0x1FFFFFFF, struct.pack(">I", value & 0xFFFFFFFF))


def run(code, values):
    descriptor = bytearray(24)
    descriptor[2] = 1  # big-endian word +0 has active bit 0x100
    for index, value in enumerate(values):
        descriptor[16 + index * 2:18 + index * 2] = struct.pack(">H", value)
    mu = Uc(UC_ARCH_MIPS, UC_MODE_MIPS32 | UC_MODE_BIG_ENDIAN)
    mu.mem_map(0, 0x800000)
    mu.mem_write(ENTRY & 0x1FFFFFFF, code)
    mu.mem_write(DESCRIPTOR & 0x1FFFFFFF, bytes(descriptor))
    mu.reg_write(r.UC_MIPS_REG_CP0_STATUS, 1 << 29)
    mu.reg_write(r.UC_MIPS_REG_SP, STACK)
    mu.reg_write(r.UC_MIPS_REG_23, DESCRIPTOR)       # s7
    mu.reg_write(r.UC_MIPS_REG_20, DESCRIPTOR + 12)  # s4
    put32(mu, STACK + 0x3C, SOURCE)
    put32(mu, STACK + 0x74, 0x55555556)
    mu.emu_start(ENTRY, END, timeout=1000000, count=3000)
    assert mu.reg_read(r.UC_MIPS_REG_PC) in (END - 4, END)
    indices = [values[index] // 3 for index in (1, 0, 3, 2)]
    assert mu.reg_read(r.UC_MIPS_REG_17) == SOURCE + indices[0] * 24  # s1
    assert mu.reg_read(r.UC_MIPS_REG_19) == SOURCE + indices[1] * 24  # s3
    assert mu.reg_read(r.UC_MIPS_REG_18) == SOURCE + indices[2] * 24  # s2
    assert mu.reg_read(r.UC_MIPS_REG_16) == SOURCE + indices[3] * 24  # s0
    assert mu.reg_read(r.UC_MIPS_REG_22) == indices[0] * 2            # s6
    assert mu.reg_read(r.UC_MIPS_REG_30) == indices[1] * 2            # fp
    assert struct.unpack(">I", mu.mem_read((STACK + 0x7C) & 0x1FFFFFFF, 4))[0] == indices[2] * 2
    assert struct.unpack(">I", mu.mem_read((STACK + 0x84) & 0x1FFFFFFF, 4))[0] == indices[3] * 2
    assert mu.reg_read(r.UC_MIPS_REG_21) == (3 if indices[0] == indices[3] else 4)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--report", type=Path, required=True)
    parser.add_argument("--random-cases", type=int, default=256)
    args = parser.parse_args()
    rom = (ROOT / "baseroms/offroad.us.z64").read_bytes()
    offset = ENTRY - 0x80000000 + 0xC00
    code = rom[offset:offset + END - ENTRY]
    rng = random.Random(0x14A1C)
    cases = [[0, 1, 2, 0], [3, 6, 9, 12], [0x2FF, 0x300, 0x301, 0x2FF]]
    cases += [[rng.randrange(0, 0x300) for _ in range(4)] for _ in range(args.random_cases)]
    for values in cases:
        run(code, values)
    corrupt = code.replace(bytes.fromhex("0007b040"), bytes.fromhex("00000000"), 1)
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
        "scope": "Active descriptor packed-index division, projected-record addresses, triangle/quad selection, and derived primitive fields. Culling calls and later command emission excluded.",
    }
    args.report.parent.mkdir(parents=True, exist_ok=True)
    args.report.write_text(json.dumps(report, indent=2) + "\n")
    print(f"polygon face decode: {len(cases)} retail/oracle cases passed")


if __name__ == "__main__":
    main()
