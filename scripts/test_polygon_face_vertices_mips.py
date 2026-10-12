#!/usr/bin/env python3
"""Validate the RDP vertex-command writer inside the polygon renderer."""
import argparse
import hashlib
import json
import random
import struct
from pathlib import Path

from unicorn import Uc, UC_ARCH_MIPS, UC_MODE_BIG_ENDIAN, UC_MODE_MIPS32
from unicorn import mips_const as r

ROOT = Path(__file__).resolve().parent.parent
ENTRY, END = 0x80014B44, 0x80014C74
STACK, DESCRIPTOR, DISPLAY, CURSOR = 0x807FF000, 0x80300000, 0x80302000, 0x80103894
S_OFFSETS, T_OFFSETS = (7, 5, 11, 9), (6, 4, 10, 8)


def put32(mu, address, value):
    mu.mem_write(address & 0x1FFFFFFF, struct.pack(">I", value & 0xFFFFFFFF))


def get32(mu, address):
    return struct.unpack(">I", mu.mem_read(address & 0x1FFFFFFF, 4))[0]


def run(code, descriptor, vertices, count):
    mu = Uc(UC_ARCH_MIPS, UC_MODE_MIPS32 | UC_MODE_BIG_ENDIAN)
    mu.mem_map(0, 0x800000)
    mu.mem_write(ENTRY & 0x1FFFFFFF, code)
    initial = bytes([0xA5]) * 40
    mu.mem_write(DESCRIPTOR & 0x1FFFFFFF, descriptor)
    mu.mem_write(DISPLAY & 0x1FFFFFFF, initial)
    put32(mu, CURSOR, DISPLAY)
    mu.reg_write(r.UC_MIPS_REG_CP0_STATUS, 1 << 29)
    mu.reg_write(r.UC_MIPS_REG_SP, STACK)
    mu.reg_write(r.UC_MIPS_REG_20, DESCRIPTOR + 12)  # s4
    mu.reg_write(r.UC_MIPS_REG_21, count)            # s5
    mu.reg_write(r.UC_MIPS_REG_22, vertices[0])      # s6
    mu.reg_write(r.UC_MIPS_REG_30, vertices[1])      # fp
    put32(mu, STACK + 0x7C, vertices[2])
    put32(mu, STACK + 0x84, vertices[3])
    mu.emu_start(ENTRY, END, timeout=1000000, count=2000)
    assert mu.reg_read(r.UC_MIPS_REG_PC) in (END - 4, END)
    expected = bytearray(initial)
    for index in range(count):
        word0 = 0xB2140000 | (vertices[index] & 0xFFFF)
        word1 = (descriptor[S_OFFSETS[index]] << 21) | (descriptor[T_OFFSETS[index]] << 5)
        expected[index * 8:index * 8 + 8] = struct.pack(">II", word0, word1)
    assert bytes(mu.mem_read(DISPLAY & 0x1FFFFFFF, len(initial))) == bytes(expected)
    assert get32(mu, CURSOR) == DISPLAY + count * 8


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--report", type=Path, required=True)
    parser.add_argument("--random-cases", type=int, default=128)
    args = parser.parse_args()
    rom = (ROOT / "baseroms/offroad.us.z64").read_bytes()
    offset = ENTRY - 0x80000000 + 0xC00
    code = rom[offset:offset + END - ENTRY]
    rng = random.Random(0x14B44)
    cases = [(bytes(range(24)), [0, 2, 4, 6], 3),
             (bytes(range(23, -1, -1)), [0x1FFFE, 0x1234, 0x8000, 0xFFFF], 4)]
    for _ in range(args.random_cases):
        cases.append((bytes(rng.getrandbits(8) for _ in range(24)),
                      [rng.getrandbits(32) for _ in range(4)], rng.choice((3, 4))))
    for descriptor, vertices, count in cases:
        run(code, descriptor, vertices, count)
    corrupt = code.replace(bytes.fromhex("3c0db214"), bytes.fromhex("00000000"), 1)
    assert corrupt != code
    try:
        run(corrupt, bytes(range(24)), [0, 2, 4, 6], 3)
        detected = False
    except AssertionError:
        detected = True
    assert detected, "negative control was not detected"
    report = {
        "entry": f"{ENTRY:08X}", "end": f"{END:08X}", "bytes": END - ENTRY,
        "cases": len(cases), "negative_control_detected": detected,
        "rom_sha256": hashlib.sha256(rom).hexdigest(),
        "test_sha256": hashlib.sha256(Path(__file__).read_bytes()).hexdigest(),
        "scope": "Three/four B214 vertex commands, UV-byte field placement, display cursor, and output guard bytes. Excludes culling and texture/primitive commands.",
    }
    args.report.parent.mkdir(parents=True, exist_ok=True)
    args.report.write_text(json.dumps(report, indent=2) + "\n")
    print(f"polygon face vertex commands: {len(cases)} retail/oracle cases passed")


if __name__ == "__main__":
    main()
