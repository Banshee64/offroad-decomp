#!/usr/bin/env python3
"""Compare the complete table-driven helper against ROM on MIPS32 with FPU."""
import argparse
import hashlib
import json
import random
import struct
from pathlib import Path

from unicorn import (Uc, UC_ARCH_MIPS, UC_MODE_MIPS32, UC_MODE_BIG_ENDIAN,
                     UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE, UC_MEM_READ)
from unicorn import mips_const as r

ROOT = Path(__file__).resolve().parent.parent
ENTRY, END = 0x80011748, 0x800119FC
WORDS, ROWS, STACK, STOP = 0x80400000, 0x80401000, 0x807FF000, 0x80700000
AXES, THRESHOLDS, INDICES = 0x8010398A, 0x80096134, 0x8006D9B4
SCALE, CURVE, OUTPUT, FLAGS = 0x8006D054, 0x8006D014, 0x80103A68, 0x801021FC
MODE, OVERRIDE = 0x80322C70, 0x8006EC20


def physical(address):
    return address & 0x1FFFFFFF


def word(mu, address, value):
    mu.mem_write(physical(address), struct.pack(">I", value & 0xFFFFFFFF))


def floating(mu, address, value):
    mu.mem_write(physical(address), struct.pack(">f", value))


def execute(code, case):
    mu = Uc(UC_ARCH_MIPS, UC_MODE_MIPS32 | UC_MODE_BIG_ENDIAN)
    mu.mem_map(0, 0x800000)
    mu.mem_write(physical(ENTRY), code)
    regions = ((WORDS, 16), (ROWS, 40), (AXES, 24), (THRESHOLDS, 4),
               (INDICES, 16), (SCALE, 4 * len(case["scales"])), (CURVE, 64), (OUTPUT, 64),
               (FLAGS, 16), (MODE, 4), (OVERRIDE, 4))
    for address, size in regions:
        mu.mem_write(physical(address), b"\xa5" * size)
    index = case["index"]
    for i in range(4):
        word(mu, WORDS + i * 4, case["word"] if i == index else 0xDEADBEEF)
        word(mu, FLAGS + i * 4, case["flags"])
        word(mu, INDICES + i * 4, case["scale_index"])
        mu.mem_write(physical(THRESHOLDS + i), bytes([case["threshold"]]))
        mu.mem_write(physical(AXES + i * 6), struct.pack("bb", case["x"], case["y"]))
        mu.mem_write(physical(ROWS + i * 10), bytes(case["bits"]))
    for i, value in enumerate(case["scales"]):
        floating(mu, SCALE + i * 4, value)
    for i in range(16):
        floating(mu, CURVE + i * 4, case["curve"][i])
    word(mu, MODE, case["mode"])
    word(mu, OVERRIDE, case["override"])
    before = {address: bytes(mu.mem_read(physical(address), size)) for address, size in regions}
    mu.reg_write(r.UC_MIPS_REG_CP0_STATUS, 1 << 29)
    mu.reg_write(r.UC_MIPS_REG_A0, WORDS)
    mu.reg_write(r.UC_MIPS_REG_A1, index)
    mu.reg_write(r.UC_MIPS_REG_A2, ROWS)
    mu.reg_write(r.UC_MIPS_REG_SP, STACK)
    mu.reg_write(r.UC_MIPS_REG_RA, STOP)
    saved = {getattr(r, f"UC_MIPS_REG_{i}"): 0x13570000 + i
             for i in (*range(16, 24), 28, 30)}
    for register, value in saved.items():
        mu.reg_write(register, value)
    accesses = []

    def memory_access(uc, access, address, size, value, user):
        address = physical(address)
        if access == UC_MEM_READ and physical(AXES) <= address < physical(AXES) + 24:
            accesses.append(["axis_read", address - physical(AXES), size,
                             bytes(uc.mem_read(address, size)).hex()])
        elif access != UC_MEM_READ:
            for target in (OUTPUT, FLAGS):
                if physical(target) <= address < physical(target) + (64 if target == OUTPUT else 16):
                    accesses.append(["write", target, address - physical(target), size,
                                     value & ((1 << (size * 8)) - 1)])

    mu.hook_add(UC_HOOK_MEM_READ | UC_HOOK_MEM_WRITE, memory_access)
    mu.emu_start(ENTRY, STOP, timeout=1000000, count=10000)
    assert mu.reg_read(r.UC_MIPS_REG_PC) == STOP, "missing return or execution limit"
    assert mu.reg_read(r.UC_MIPS_REG_SP) == STACK, "stack not restored"
    assert all(mu.reg_read(k) == v for k, v in saved.items()), "callee-saved GPR changed"
    after = {address: bytes(mu.mem_read(physical(address), size)) for address, size in regions}
    for address, data in before.items():
        if address not in (OUTPUT, FLAGS):
            assert data == after[address], f"input overwritten at {address:08X}"
        else:
            offset = index * (16 if address == OUTPUT else 4)
            assert data[:offset] == after[address][:offset]
            assert data[offset + 4:] == after[address][offset + 4:], "unrelated output lane changed"
    return {"output": after[OUTPUT].hex(), "flags": after[FLAGS].hex(), "accesses": accesses}


def base():
    return {"index": 0, "x": -80, "y": 0, "threshold": 4,
            "word": 0x8000, "bits": [15, 13], "flags": 0x80000001,
            "mode": 0, "override": 0, "scale_index": 1,
            "scales": [0.0, 1.0, -2.0, 2.0], "curve": [i / 8 for i in range(16)]}


def rom_tables(rom):
    # The resident image maps RAM 80000400 to ROM 1000: offset +C00.
    curve_bytes = rom[physical(CURVE) + 0xC00:physical(CURVE) + 0xC00 + 64]
    scale_bytes = rom[physical(SCALE) + 0xC00:physical(SCALE) + 0xC00 + 20]
    return struct.unpack(">16f", curve_bytes), struct.unpack(">5f", scale_bytes)


def cases(count, rom):
    # Boundary pairs include equal magnitudes, signed extremes and +/-25.
    values = [-128, -80, -75, -71, -26, -25, -24, -1, 0, 1, 24, 25, 26, 71, 75, 80, 127]
    for x in values:
        for y in values:
            for mode in (0, 5, 8, 10):
                case = base()
                case.update(x=x, y=y, mode=mode)
                yield case
    rng = random.Random(0x11748)
    for i in range(count):
        case = base()
        case.update(index=i % 4, x=rng.randint(-128, 127), y=rng.randint(-128, 127),
                    threshold=rng.randrange(256), word=rng.getrandbits(32),
                    bits=[rng.randrange(256), rng.randrange(256)], flags=rng.getrandbits(32),
                    mode=rng.choice([0, 3, 5, 8, 10, -1]), override=rng.choice([0, 0, 1, -1]),
                    scale_index=rng.randrange(4),
                    scales=[rng.choice([-4.0, -0.0, 0.0, 0.25, 0.5, 1.0, 4.0]) for _ in range(4)],
                    curve=[rng.choice([-2.0, -0.0, 0.0, 0.125, 0.75, 1.0, 2.0]) for _ in range(16)])
        yield case

    curve, scales = rom_tables(rom)
    # Five sampled scale words, not a claim that the original array has length five.
    for scale_index in range(len(scales)):
        for threshold in (0, 4, 75, 255):
            for x in range(-128, 128):
                case = base()
                case.update(index=(x + 128) % 4, x=x, y=-25, mode=8,
                            threshold=threshold, curve=curve, scales=scales,
                            scale_index=scale_index)
                yield case


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--candidate", type=Path, required=True)
    parser.add_argument("--source", type=Path, default=ROOT / "src/nonmatching/input/func_80011748.c")
    parser.add_argument("--random-cases", type=int, default=3000)
    parser.add_argument("--report", type=Path, required=True)
    args = parser.parse_args()
    if args.random_cases < 0:
        parser.error("--random-cases must be nonnegative")
    source = args.source.read_bytes()
    if source != (args.candidate.parent / "source.c").read_bytes():
        parser.error("candidate source snapshot is stale")
    rom = (ROOT / "baseroms/offroad.us.z64").read_bytes()
    original = rom[physical(ENTRY) + 0xC00:physical(END) + 0xC00]
    candidate = args.candidate.read_bytes()
    negate = bytes.fromhex("46000007")
    assert candidate.count(negate) == 1, "ambiguous negative control"
    corrupt = candidate.replace(negate, bytes.fromhex("46000006"))
    assert execute(original, base()) != execute(corrupt, base()), "missing-sign negative control undetected"
    inputs = list(cases(args.random_cases, rom))
    mismatches = []
    for i, case in enumerate(inputs):
        expected, actual = execute(original, case), execute(candidate, case)
        if expected != actual:
            mismatches.append({"case": i, "input": case, "rom": expected, "candidate": actual})
    report = {"function": "func_80011748", "cases": len(inputs), "mismatches": mismatches,
              "negative_control_detected": True,
              "axis_reads_and_output_writes_compared": True,
              "source_sha256": hashlib.sha256(source).hexdigest(),
              "candidate_sha256": hashlib.sha256(candidate).hexdigest(),
              "rom_sha256": hashlib.sha256(rom).hexdigest(),
              "rom_table_cases": 5120,
              "rom_table_samples": {
                  "curve_ram": f"0x{CURVE:08X}", "curve_rom": f"0x{physical(CURVE) + 0xC00:X}",
                  "scale_ram": f"0x{SCALE:08X}", "scale_rom": f"0x{physical(SCALE) + 0xC00:X}",
                  "curve_values": rom_tables(rom)[0], "scale_values": rom_tables(rom)[1]},
              "scope": "MIPS32/FPU; complete leaf with synthetic finite tables and exact ROM table samples; not N64 hardware validation, array-capacity proof, or exceptional-float coverage."}
    args.report.parent.mkdir(parents=True, exist_ok=True)
    args.report.write_text(json.dumps(report, indent=2) + "\n")
    print(f"{len(inputs)} input-helper MIPS cases, {len(mismatches)} mismatches; negative control detected")
    raise SystemExit(bool(mismatches))


if __name__ == "__main__":
    main()
