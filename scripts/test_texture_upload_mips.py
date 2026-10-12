#!/usr/bin/env python3
"""Compare retail and recovered CI texture upload command emission."""
import argparse
import hashlib
import json
import random
import struct
from pathlib import Path

from unicorn import Uc, UC_ARCH_MIPS, UC_MODE_BIG_ENDIAN, UC_MODE_MIPS32
from unicorn import mips_const as r


ROOT = Path(__file__).resolve().parent.parent
STOP, STACK, COMMANDS, COMMAND_CURSOR = 0x80700000, 0x807FF000, 0x80300000, 0x80103894
FUNCTIONS = {"func_80016FC8": (0x80016FC8, 0x1E8), "func_800171B0": (0x800171B0, 0x1C0)}


def u32(value):
    return value & 0xFFFFFFFF


def s32(value):
    value = u32(value)
    return value - 0x100000000 if value & 0x80000000 else value


def put(memory, address, value):
    memory[address] = struct.pack(">I", u32(value))


def commands(variant, image, top, left, bottom, right, palette):
    if variant == "func_80016FC8":
        half = s32(u32(right - left + 1)) >> 1
        line = (s32(u32(half + 7)) >> 3 & 0x1FF) << 9
        first_shift, second_shift, tile = 1, 2, 0xF5400000
    else:
        line = (s32(u32(right - left + 8)) >> 3 & 0x1FF) << 9
        first_shift, second_shift, tile = 2, 2, 0xF5480000
    top = u32(top << 2) & 0xFFF
    bottom = u32(bottom << 2) & 0xFFF
    first_left = ((u32(left << first_shift) & 0xFFF) << 12) | top
    first_right = ((u32(right << first_shift) & 0xFFF) << 12) | bottom
    second_left = ((u32(left << second_shift) & 0xFFF) << 12) | top
    second_right = ((u32(right << second_shift) & 0xFFF) << 12) | bottom
    return [
        (0xFD48007F if variant == "func_80016FC8" else 0xFD4800FF, image - 0x80000000),
        (0xF5480000 | line, 0x07000000), (0xE6000000, 0),
        (0xF4000000 | first_left, 0x07000000 | first_right), (0xE7000000, 0),
        (tile | line, 0), (0xF2000000 | second_left, second_right),
        (0xFD100000, palette - 0x80000000), (0xE8000000, 0),
        (0xF5000100, 0x07000000), (0xE6000000, 0),
        (0xF0000000, 0x073FC000), (0xE7000000, 0),
    ]


def execute(code, entry, image, top, left, bottom, right, palette):
    mu = Uc(UC_ARCH_MIPS, UC_MODE_MIPS32 | UC_MODE_BIG_ENDIAN)
    mu.mem_map(0, 0x800000)
    mu.mem_write(entry & 0x1FFFFFFF, code)
    mu.mem_write(COMMAND_CURSOR & 0x1FFFFFFF, struct.pack(">I", COMMANDS))
    mu.mem_write((STACK + 0x10) & 0x1FFFFFFF, struct.pack(">II", u32(right), u32(palette)))
    mu.reg_write(r.UC_MIPS_REG_SP, STACK)
    mu.reg_write(r.UC_MIPS_REG_RA, STOP)
    for register, value in zip((r.UC_MIPS_REG_A0, r.UC_MIPS_REG_A1, r.UC_MIPS_REG_A2, r.UC_MIPS_REG_A3),
                               (image, top, left, bottom)):
        mu.reg_write(register, u32(value))
    mu.emu_start(entry, STOP, timeout=3000000, count=10000)
    assert mu.reg_read(r.UC_MIPS_REG_PC) == STOP
    assert mu.reg_read(r.UC_MIPS_REG_V0) == 1
    cursor = struct.unpack(">I", mu.mem_read(COMMAND_CURSOR & 0x1FFFFFFF, 4))[0]
    assert cursor == COMMANDS + 13 * 8
    return bytes(mu.mem_read(COMMANDS & 0x1FFFFFFF, 13 * 8))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--candidates", type=Path, default=ROOT / "build/asm-differ")
    parser.add_argument("--cases", type=int, default=128)
    parser.add_argument("--report", type=Path, required=True)
    args = parser.parse_args()
    rom = (ROOT / "baseroms/offroad.us.z64").read_bytes()
    rng = random.Random(0x16FC8)
    hashes, counts = {}, {}
    for name, (entry, size) in FUNCTIONS.items():
        source = ROOT / "src/nonmatching/geometry" / f"{name}.c"
        if not source.exists():
            source = ROOT / "src/c_targets" / f"{name}.c"
        directory = args.candidates / name
        assert source.read_bytes() == (directory / "source.c").read_bytes(), "stale source"
        candidate = (directory / "candidate.full.bin").read_bytes()
        start = entry - 0x80000000 + 0xC00
        retail = rom[start:start + size]
        assert len(candidate) >= size and len(retail) == size
        for _ in range(args.cases):
            image = 0x80000000 + rng.randrange(0, 0x100000, 8)
            palette = 0x80000000 + rng.randrange(0, 0x100000, 8)
            top, bottom = rng.randrange(-1024, 1024), rng.randrange(-1024, 1024)
            left, right = rng.randrange(-2048, 2048), rng.randrange(-2048, 2048)
            expected = b"".join(struct.pack(">II", *pair)
                                for pair in commands(name, image, top, left, bottom, right, palette))
            for label, code in (("ROM", retail), ("C", candidate)):
                assert execute(code, entry, image, top, left, bottom, right, palette) == expected, (name, label)
        counts[name] = args.cases
        hashes[name] = {"source_sha256": hashlib.sha256(source.read_bytes()).hexdigest(),
                        "candidate_sha256": hashlib.sha256(candidate).hexdigest()}
        print(f"{name}: {args.cases} ROM/C/oracle cases passed")
    report = {"cases": counts, "mismatches": 0, "artifacts": hashes,
              "rom_sha256": hashlib.sha256(rom).hexdigest(),
              "scope": "Retail/C command-word emission and cursor updates; no RDP execution."}
    args.report.parent.mkdir(parents=True, exist_ok=True)
    args.report.write_text(json.dumps(report, indent=2) + "\n")


if __name__ == "__main__":
    main()
