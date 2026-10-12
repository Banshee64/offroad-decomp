#!/usr/bin/env python3
"""Validate coefficient mixing and the low-word wrapper against ROM and oracles."""
import argparse
import hashlib
import json
import random
import struct
from pathlib import Path

from unicorn import Uc, UC_ARCH_MIPS, UC_MODE_MIPS32, UC_MODE_BIG_ENDIAN, UC_HOOK_CODE
from unicorn import mips_const as r

ROOT = Path(__file__).resolve().parent.parent
STACK, STOP = 0x807FF000, 0x80700000
OUTPUTS = (0x800970F0, 0x800970F4, 0x800970F8, 0x80097100, 0x80097104,
           0x80097108, 0x80097110, 0x80097114, 0x80097118)


def f32(value):
    return struct.unpack(">f", struct.pack(">f", value))[0]


def create(entry, code):
    mu = Uc(UC_ARCH_MIPS, UC_MODE_MIPS32 | UC_MODE_BIG_ENDIAN)
    mu.mem_map(0, 0x800000)
    mu.mem_write(entry & 0x1FFFFFFF, code)
    mu.reg_write(r.UC_MIPS_REG_CP0_STATUS, 1 << 29)
    mu.reg_write(r.UC_MIPS_REG_SP, STACK)
    mu.reg_write(r.UC_MIPS_REG_RA, STOP)
    for i in (*range(16, 24), 30):
        mu.reg_write(getattr(r, f"UC_MIPS_REG_{i}"), 0x13570000 + i)
    return mu


def run(mu, entry):
    mu.emu_start(entry, STOP, timeout=1000000, count=3000)
    assert mu.reg_read(r.UC_MIPS_REG_PC) == STOP
    assert mu.reg_read(r.UC_MIPS_REG_SP) == STACK
    assert all(mu.reg_read(getattr(r, f"UC_MIPS_REG_{i}")) == 0x13570000 + i
               for i in (*range(16, 24), 30))


def basis(code, seed):
    rng = random.Random(seed)
    mu = create(0x80012F90, code)
    matrix = 0x80300000 if seed % 2 else 0x800970E4
    index = seed % 16
    memory = {a: f32(rng.uniform(-8, 8)) for a in range(0x800970D0, 0x80097140, 4)}
    memory.update({matrix + i * 4: f32(rng.uniform(-8, 8)) for i in range(16)})
    a, b = f32(rng.uniform(-2, 2)), f32(rng.uniform(-2, 2))
    if seed % 8 == 0:
        a, b = (-0.0, 1.0)
    memory[0x8012C210 + 4 * index] = a
    memory[0x80106798 + 4 * index] = b
    for address, value in memory.items():
        mu.mem_write(address & 0x1FFFFFFF, struct.pack(">f", value))
    for address, value in ((0x8006D0A0, index), (0x80100100, matrix)):
        mu.mem_write(address & 0x1FFFFFFF, struct.pack(">I", value))
    expected = dict(memory)
    for row in range(3):
        start = matrix + 12 + row * 16
        dest = OUTPUTS[row * 3:row * 3 + 3]
        expected[dest[0]] = f32(f32(expected[start] * a) - f32(expected[start + 8] * b))
        expected[dest[1]] = expected[start + 4]
        expected[dest[2]] = f32(f32(expected[start] * b) + f32(expected[start + 8] * a))
    run(mu, 0x80012F90)
    actual = {address: bytes(mu.mem_read(address & 0x1FFFFFFF, 4)) for address in memory}
    target = {address: struct.pack(">f", value) for address, value in expected.items()}
    return actual == target


def wrapper(code, high, low):
    mu = create(0x800119FC, code)
    events = []

    def hook(uc, address, size, data):
        if address == 0x80062010:
            events.append(address)
            pc = uc.reg_read(r.UC_MIPS_REG_RA)
            for i in (*range(2, 16), 24, 25):
                uc.reg_write(getattr(r, f"UC_MIPS_REG_{i}"), 0xDEAD0000 + i)
            uc.reg_write(r.UC_MIPS_REG_V0, high)
            uc.reg_write(r.UC_MIPS_REG_V1, low)
            uc.reg_write(r.UC_MIPS_REG_PC, pc)

    mu.hook_add(UC_HOOK_CODE, hook)
    run(mu, 0x800119FC)
    return events == [0x80062010] and mu.reg_read(r.UC_MIPS_REG_V0) == low


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--candidates", type=Path, required=True)
    parser.add_argument("--sources", type=Path, default=ROOT / "src/c_targets")
    parser.add_argument("--report", type=Path, required=True)
    args = parser.parse_args()
    rom = (ROOT / "baseroms/offroad.us.z64").read_bytes()
    results = []
    for entry, length in ((0x80012F90, 304), (0x800119FC, 32)):
        name = f"func_{entry:08X}"
        source = (args.sources / (name + ".c")).read_bytes()
        directory = args.candidates / name
        assert source == (directory / "source.c").read_bytes(), "stale source snapshot"
        candidate = (directory / "candidate.full.bin").read_bytes()
        reference = rom[entry - 0x80000000 + 0xC00:entry - 0x80000000 + 0xC00 + length]
        assert candidate[:length] == reference and not any(candidate[length:]), "exact-byte gate"
        rng = random.Random(entry)
        for i in range(512):
            if entry == 0x80012F90:
                assert basis(reference, i) and basis(candidate, i), (name, i)
            else:
                high, low = rng.getrandbits(32), rng.getrandbits(32)
                if i < 4:
                    high, low = (0xFFFFFFFF, 0, 0x80000000, 1)[i], (0, 0xFFFFFFFF, 1, 0x80000000)[i]
                assert wrapper(reference, high, low) and wrapper(candidate, high, low), (name, i)
        corrupt = bytearray(reference)
        if entry == 0x80012F90:
            # Change the first subtract to add, leaving all memory accesses intact.
            corrupt[0x47] &= 0xC0
            detected = not basis(bytes(corrupt), 1)
        else:
            # Remove the low-word move so the high return word would escape instead.
            corrupt[20:24] = bytes(4)
            detected = not wrapper(bytes(corrupt), 1, 2)
        assert detected, "negative control"
        results.append({"function": name, "cases": 512, "mismatches": 0,
                        "negative_control_detected": detected,
                        "source_sha256": hashlib.sha256(source).hexdigest(),
                        "candidate_sha256": hashlib.sha256(candidate).hexdigest()})
    report = {"results": results, "rom_sha256": hashlib.sha256(rom).hexdigest(),
              "scope": "MIPS32 ROM/C/oracle; finite floats and overlapping basis source; 64-bit producer double; not hardware validation."}
    args.report.parent.mkdir(parents=True, exist_ok=True)
    args.report.write_text(json.dumps(report, indent=2) + "\n")
    print(json.dumps(report, indent=2))


if __name__ == "__main__":
    main()
