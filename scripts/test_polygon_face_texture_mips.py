#!/usr/bin/env python3
"""Validate descriptor-to-texture arguments passed by the polygon renderer."""
import argparse
import hashlib
import json
import random
import struct
from pathlib import Path

from unicorn import Uc, UC_ARCH_MIPS, UC_MODE_BIG_ENDIAN, UC_MODE_MIPS32, UC_HOOK_CODE
from unicorn import mips_const as r

ROOT = Path(__file__).resolve().parent.parent
ENTRY, CALL = 0x80014D84, 0x80016FC8
STACK, CONTEXT, DESCRIPTOR = 0x807FF000, 0x80300000, 0x80301000
PALETTE_OFFSETS, PALETTE_BASE, TEXTURE_BASE = 0x80302000, 0x80303000, 0x80304000


def signed(value):
    value &= 0xFFFFFFFF
    return value - 0x100000000 if value & 0x80000000 else value


def put32(mu, address, value):
    mu.mem_write(address & 0x1FFFFFFF, struct.pack(">I", value & 0xFFFFFFFF))


def run(code, descriptor, offsets, coordinates):
    mu = Uc(UC_ARCH_MIPS, UC_MODE_MIPS32 | UC_MODE_BIG_ENDIAN)
    mu.mem_map(0, 0x800000)
    mu.mem_write(ENTRY & 0x1FFFFFFF, code)
    mu.mem_write(DESCRIPTOR & 0x1FFFFFFF, descriptor)
    for index, value in enumerate(offsets):
        put32(mu, PALETTE_OFFSETS + index * 4, value)
    put32(mu, CONTEXT + 0x48, PALETTE_OFFSETS)
    put32(mu, CONTEXT + 0x4C, PALETTE_BASE)
    put32(mu, CONTEXT + 0x50, TEXTURE_BASE)
    mu.reg_write(r.UC_MIPS_REG_CP0_STATUS, 1 << 29)
    mu.reg_write(r.UC_MIPS_REG_SP, STACK)
    mu.reg_write(r.UC_MIPS_REG_20, DESCRIPTOR + 12)  # s4
    mu.reg_write(r.UC_MIPS_REG_23, DESCRIPTOR)       # s7
    for register, value in zip((r.UC_MIPS_REG_A1, r.UC_MIPS_REG_A2,
                                r.UC_MIPS_REG_A3, r.UC_MIPS_REG_10), coordinates):
        mu.reg_write(register, value & 0xFFFFFFFF)
    put32(mu, STACK + 0x2C, CONTEXT)
    observed = []

    def hook(uc, address, size, data):
        if address == CALL:
            sp = uc.reg_read(r.UC_MIPS_REG_SP)
            observed.extend([uc.reg_read(r.UC_MIPS_REG_A0), uc.reg_read(r.UC_MIPS_REG_A1),
                             uc.reg_read(r.UC_MIPS_REG_A2), uc.reg_read(r.UC_MIPS_REG_A3),
                             struct.unpack(">I", uc.mem_read((sp + 16) & 0x1FFFFFFF, 4))[0],
                             struct.unpack(">I", uc.mem_read((sp + 20) & 0x1FFFFFFF, 4))[0]])
            uc.emu_stop()

    mu.hook_add(UC_HOOK_CODE, hook)
    mu.emu_start(ENTRY, 0x80700000, timeout=1000000, count=1000)
    assert len(observed) == 6, "texture call was not reached"
    material = (descriptor[14] << 8) | descriptor[15]
    expected = [TEXTURE_BASE + (material << 7),
                signed(coordinates[0]) >> 5, signed(coordinates[1]) >> 5,
                signed(coordinates[2]) >> 5, signed(coordinates[3]) >> 5,
                PALETTE_BASE + (offsets[descriptor[1]] << 1)]
    assert [value & 0xFFFFFFFF for value in observed] == [value & 0xFFFFFFFF for value in expected]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--report", type=Path, required=True)
    parser.add_argument("--random-cases", type=int, default=128)
    args = parser.parse_args()
    rom = (ROOT / "baseroms/offroad.us.z64").read_bytes()
    offset = ENTRY - 0x80000000 + 0xC00
    code = rom[offset:offset + 0x50]
    rng = random.Random(0x14D84)
    cases = []
    for index in range(args.random_cases + 2):
        descriptor = bytearray(rng.getrandbits(8) for _ in range(24))
        if index == 0:
            descriptor[1], descriptor[14], descriptor[15] = 0x34, 0x12, 0x34
        offsets = [rng.getrandbits(20) for _ in range(256)]
        coordinates = [rng.getrandbits(32) for _ in range(4)]
        cases.append((bytes(descriptor), offsets, coordinates))
    for case in cases:
        run(code, *case)
    corrupt = code.replace(bytes.fromhex("000421c0"), bytes.fromhex("00000000"), 1)
    assert corrupt != code
    try:
        run(corrupt, *cases[0])
        detected = False
    except AssertionError:
        detected = True
    assert detected, "negative control was not detected"
    report = {
        "entry": f"{ENTRY:08X}", "call": f"{CALL:08X}", "bytes_before_call": 0x50,
        "cases": len(cases), "negative_control_detected": detected,
        "rom_sha256": hashlib.sha256(rom).hexdigest(),
        "test_sha256": hashlib.sha256(Path(__file__).read_bytes()).hexdigest(),
        "scope": "Texture image/palette address selection and signed fixed-point coordinate conversion at the 80016FC8 call boundary. Texture commands and surrounding face control flow excluded.",
    }
    args.report.parent.mkdir(parents=True, exist_ok=True)
    args.report.write_text(json.dumps(report, indent=2) + "\n")
    print(f"polygon face texture adapter: {len(cases)} retail call-boundary cases passed")


if __name__ == "__main__":
    main()
