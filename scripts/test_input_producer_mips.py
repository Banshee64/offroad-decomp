#!/usr/bin/env python3
"""Compare the complete input producer against ROM and an independent oracle."""
import argparse
import hashlib
import json
import random
import struct
from pathlib import Path

from unicorn import Uc, UC_ARCH_MIPS, UC_MODE_MIPS32, UC_MODE_BIG_ENDIAN, UC_HOOK_CODE
from unicorn import mips_const as r

ROOT = Path(__file__).resolve().parent.parent
BASE, END = 0x8004D910, 0x8004DB48
SAMPLES, TABLE, OUTPUT = 0x80103988, 0x800827FC, 0x80300000
STACK, STOP = 0x807FF000, 0x80700000


def phys(a):
    return a & 0x1FFFFFFF


def oracle(samples, table):
    data = bytearray(samples)
    outputs = []
    for index in range(2):
        offset = index * 6
        buttons, x, y, error, _ = struct.unpack_from(">HbbBB", data, offset)
        result = 0
        if error not in (4, 8):
            for mask, flag, axis, value in (
                (0x100, 0x80000, 2, 80), (0x200, 0x40000, 2, -80),
                (0x800, 0x10000, 3, 80), (0x400, 0x20000, 3, -80)
            ):
                if buttons & mask:
                    result = flag
                    data[offset + axis] = value & 255
                    break
            else:
                if x > 20:
                    buttons |= 0x100
                elif x < -20:
                    buttons |= 0x200
            y = struct.unpack_from("b", data, offset + 3)[0]
            if y > 20:
                buttons |= 0x800
            elif y < -20:
                buttons |= 0x400
            struct.pack_into(">H", data, offset, buttons)
            for source, destination in struct.iter_unpack(">HH", table):
                if buttons & source:
                    result |= destination
        outputs.append(result)
    return outputs, bytes(data)


def execute(code, samples, table, seed):
    mu = Uc(UC_ARCH_MIPS, UC_MODE_MIPS32 | UC_MODE_BIG_ENDIAN)
    mu.mem_map(0, 0x800000)
    mu.mem_write(phys(BASE), code)
    mu.mem_write(phys(SAMPLES) - 8, b"\xa5" * 40)
    mu.mem_write(phys(TABLE), table)
    mu.mem_write(phys(OUTPUT) - 4, b"\xcc" * 12)
    mu.reg_write(r.UC_MIPS_REG_A0, OUTPUT)
    mu.reg_write(r.UC_MIPS_REG_SP, STACK)
    mu.reg_write(r.UC_MIPS_REG_RA, STOP)
    saved = {getattr(r, f"UC_MIPS_REG_{i}"): 0x13570000 + i
             for i in (*range(16, 24), 28, 30)}
    for reg, value in saved.items():
        mu.reg_write(reg, value)
    calls = []

    def hook(uc, address, size, user):
        if address not in (0x800623F0, 0x8005E5B0):
            return
        count = 3 if address == 0x800623F0 else 1
        args = [uc.reg_read(getattr(r, f"UC_MIPS_REG_{4+i}")) for i in range(count)]
        calls.append([address, args])
        if address == 0x8005E5B0:
            uc.mem_write(phys(args[0]), samples)
        resume = uc.reg_read(r.UC_MIPS_REG_RA)
        for i in (1, *range(2, 16), 24, 25):
            uc.reg_write(getattr(r, f"UC_MIPS_REG_{i}"), 0xDEAD0000 + i)
        uc.reg_write(r.UC_MIPS_REG_V0, (seed % 3 - 1) & 0xFFFFFFFF)
        uc.reg_write(r.UC_MIPS_REG_PC, resume)

    mu.hook_add(UC_HOOK_CODE, hook)
    mu.emu_start(BASE, STOP, timeout=1000000, count=10000)
    assert mu.reg_read(r.UC_MIPS_REG_PC) == STOP
    assert mu.reg_read(r.UC_MIPS_REG_SP) == STACK
    assert all(mu.reg_read(reg) == value for reg, value in saved.items())
    assert calls == [[0x800623F0, [0x801067D8, 0, 1]], [0x8005E5B0, [SAMPLES]]]
    assert bytes(mu.mem_read(phys(TABLE), 56)) == table
    assert bytes(mu.mem_read(phys(SAMPLES)-8, 8)) == b"\xa5" * 8
    assert bytes(mu.mem_read(phys(SAMPLES)+24, 8)) == b"\xa5" * 8
    assert bytes(mu.mem_read(phys(OUTPUT)-4, 4)) == b"\xcc" * 4
    assert bytes(mu.mem_read(phys(OUTPUT)+4, 4)) == b"\xcc" * 4
    return ([mu.reg_read(r.UC_MIPS_REG_V0),
             struct.unpack(">I", mu.mem_read(phys(OUTPUT), 4))[0]],
            bytes(mu.mem_read(phys(SAMPLES), 24)))


def cases(rom):
    table = rom[phys(TABLE)+0xC00:phys(TABLE)+0xC00+56]
    rng = random.Random(0x4D910)
    edge = (-128, -81, -80, -61, -60, -21, -20, -19, 0, 19, 20, 21, 60, 61, 80, 127)
    for bits in range(16):
        for x in edge:
            for y in edge:
                first = struct.pack(">HbbBB", bits << 8, x, y, 0, 0xA5)
                second = struct.pack(">HbbBB", (15-bits) << 8, y, x, 0, 0x5A)
                yield first + second + rng.randbytes(12), table
    for error in range(256):
        sample = struct.pack(">HbbBB", 0xFFFF, -128, 127, error, 0xA5)
        yield sample * 2 + rng.randbytes(12), table
    for i in range(1024):
        # Include arbitrary combinations and synthetic overlapping/zero mappings.
        samples = bytearray(rng.randbytes(24))
        samples[4] = samples[10] = (0, 4, 8, 12)[i % 4]
        yield bytes(samples), table if i % 2 else rng.randbytes(56)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--candidate", type=Path, required=True)
    parser.add_argument("--source", type=Path, required=True)
    parser.add_argument("--report", type=Path, required=True)
    args = parser.parse_args()
    rom = (ROOT / "baseroms/offroad.us.z64").read_bytes()
    original = rom[phys(BASE)+0xC00:phys(END)+0xC00]
    candidate = args.candidate.read_bytes()
    source = args.source.read_bytes()
    assert source == (args.candidate.parent / "source.c").read_bytes(), "stale compiler snapshot"
    count = 0
    for seed, (samples, table) in enumerate(cases(rom)):
        expected = oracle(samples, table)
        assert execute(original, samples, table, seed) == expected, ("ROM/oracle", seed)
        assert execute(candidate, samples, table, seed) == expected, ("C/oracle", seed)
        count += 1
        if count % 1024 == 0:
            print(f"{count} producer comparisons passed", flush=True)
    # A one-unit change to the ROM's synthesized positive axis must be detected.
    needle = bytes.fromhex("240a0050")
    assert original.count(needle) == 1
    sample = struct.pack(">HbbBB", 0x100, 0, 0, 0, 0) * 4
    table = bytes(56)
    assert execute(original.replace(needle, bytes.fromhex("240a004f")), sample, table, 0) != oracle(sample, table)
    report = {"cases": count, "mismatches": 0, "negative_control_detected": True,
              "source_sha256": hashlib.sha256(source).hexdigest(),
              "candidate_sha256": hashlib.sha256(candidate).hexdigest(),
              "rom_sha256": hashlib.sha256(rom).hexdigest(),
              "exact_bytes": candidate == original, "candidate_bytes": len(candidate),
              "rom_bytes": len(original),
              "scope": "Two processed records, four-record buffer, SDK doubles, ABI, final memory and independent oracle; not hardware or interrupt timing."}
    args.report.parent.mkdir(parents=True, exist_ok=True)
    args.report.write_text(json.dumps(report, indent=2) + "\n")
    print(json.dumps(report, indent=2))


if __name__ == "__main__":
    main()
