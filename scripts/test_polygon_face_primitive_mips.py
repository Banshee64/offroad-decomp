#!/usr/bin/env python3
"""Validate the renderer's final triangle/quad primitive command branch."""
import argparse
import hashlib
import json
import random
import struct
from pathlib import Path

from unicorn import Uc, UC_ARCH_MIPS, UC_MODE_BIG_ENDIAN, UC_MODE_MIPS32
from unicorn import mips_const as r

ROOT = Path(__file__).resolve().parent.parent
ENTRY, END = 0x80014DD4, 0x80014E9C
STACK, DISPLAY, CURSOR = 0x807FF000, 0x80302000, 0x80103894


def put32(mu, address, value):
    mu.mem_write(address & 0x1FFFFFFF, struct.pack(">I", value & 0xFFFFFFFF))


def get32(mu, address):
    return struct.unpack(">I", mu.mem_read(address & 0x1FFFFFFF, 4))[0]


def expected(vertices, count):
    first, second, third, fourth = (value & 0xFFFF for value in vertices)
    second_field = ((second << 1) & 0xFF) << 16
    first_field = (first << 9) & 0xFE00
    third_field = (third << 1) & 0xFF
    if count == 3:
        return 0xBF000000, second_field | first_field | third_field
    fourth_field = (fourth << 1) & 0xFF
    return (0xB1000000 | second_field | first_field | fourth_field,
            second_field | (fourth_field << 8) | third_field)


def run(code, vertices, count):
    mu = Uc(UC_ARCH_MIPS, UC_MODE_MIPS32 | UC_MODE_BIG_ENDIAN)
    mu.mem_map(0, 0x800000)
    mu.mem_write(ENTRY & 0x1FFFFFFF, code)
    initial = bytes([0xA5]) * 16
    mu.mem_write(DISPLAY & 0x1FFFFFFF, initial)
    put32(mu, CURSOR, DISPLAY)
    mu.reg_write(r.UC_MIPS_REG_CP0_STATUS, 1 << 29)
    mu.reg_write(r.UC_MIPS_REG_SP, STACK)
    mu.reg_write(r.UC_MIPS_REG_21, count)  # s5
    put32(mu, STACK + 0x54, vertices[0])
    put32(mu, STACK + 0x5C, vertices[1])
    put32(mu, STACK + 0x64, vertices[2])
    put32(mu, STACK + 0x6C, vertices[3])
    mu.emu_start(ENTRY, END, timeout=1000000, count=1000)
    assert mu.reg_read(r.UC_MIPS_REG_PC) in (END - 4, END)
    output = bytes(mu.mem_read(DISPLAY & 0x1FFFFFFF, len(initial)))
    assert output[:8] == struct.pack(">II", *expected(vertices, count))
    assert output[8:] == initial[8:]
    assert get32(mu, CURSOR) == DISPLAY + 8


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--report", type=Path, required=True)
    parser.add_argument("--random-cases", type=int, default=256)
    args = parser.parse_args()
    rom = (ROOT / "baseroms/offroad.us.z64").read_bytes()
    offset = ENTRY - 0x80000000 + 0xC00
    code = rom[offset:offset + END - ENTRY]
    rng = random.Random(0x14DD4)
    cases = [([0, 1, 2, 3], 3), ([0xFFFF, 0x8000, 0x7FFF, 0x1234], 4)]
    cases += [([rng.getrandbits(32) for _ in range(4)], rng.choice((3, 4)))
              for _ in range(args.random_cases)]
    for vertices, count in cases:
        run(code, vertices, count)
    corrupt = code.replace(bytes.fromhex("3c02bf00"), bytes.fromhex("00000000"), 1)
    assert corrupt != code
    try:
        run(corrupt, [0, 1, 2, 3], 3)
        detected = False
    except AssertionError:
        detected = True
    assert detected, "negative control was not detected"
    report = {
        "entry": f"{ENTRY:08X}", "end": f"{END:08X}", "bytes": END - ENTRY,
        "cases": len(cases), "negative_control_detected": detected,
        "rom_sha256": hashlib.sha256(rom).hexdigest(),
        "test_sha256": hashlib.sha256(Path(__file__).read_bytes()).hexdigest(),
        "scope": "Triangle/quad primitive words, all packed-index fields, display cursor, and guard bytes. Texture setup and owner loop excluded.",
    }
    args.report.parent.mkdir(parents=True, exist_ok=True)
    args.report.write_text(json.dumps(report, indent=2) + "\n")
    print(f"polygon face primitives: {len(cases)} retail/oracle cases passed")


if __name__ == "__main__":
    main()
