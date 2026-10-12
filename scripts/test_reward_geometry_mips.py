#!/usr/bin/env python3
"""Differentially execute ROM and experimental KMC code in Unicorn, not an N64 emulator."""
import argparse
import hashlib
import json
import random
import struct
from pathlib import Path

from unicorn import Uc, UC_ARCH_MIPS, UC_MODE_MIPS32, UC_MODE_BIG_ENDIAN, UC_HOOK_CODE
from unicorn.mips_const import (
    UC_MIPS_REG_A0, UC_MIPS_REG_A1, UC_MIPS_REG_A2, UC_MIPS_REG_PC,
    UC_MIPS_REG_RA, UC_MIPS_REG_SP, UC_MIPS_REG_CP0_STATUS,
)
from unicorn import mips_const as regs

ROOT = Path(__file__).resolve().parent.parent
ENTRY, END = 0x80010330, 0x80010A7C
ENTITY, OBJECTS, PROGRESS, SHAPE = 0x80300000, 0x80301000, 0x80302000, 0x80303000
STOP, STACK = 0x80700000, 0x807FF000


def physical(address):
    return address & 0x1FFFFFFF


def put_word(mu, address, value):
    mu.mem_write(physical(address), struct.pack(">I", value & 0xFFFFFFFF))


def put_float(mu, address, value):
    mu.mem_write(physical(address), struct.pack(">f", value))


def execute(code, reciprocal, case):
    mu = Uc(UC_ARCH_MIPS, UC_MODE_MIPS32 | UC_MODE_BIG_ENDIAN)
    mu.mem_map(0, 0x800000)
    mu.mem_write(physical(ENTRY), code)
    mu.mem_write(physical(0x80042A30), reciprocal)
    mu.reg_write(UC_MIPS_REG_CP0_STATUS, 1 << 29)
    mu.reg_write(UC_MIPS_REG_A0, ENTITY)
    mu.reg_write(UC_MIPS_REG_SP, STACK)
    mu.reg_write(UC_MIPS_REG_RA, STOP)
    saved = {getattr(regs, f"UC_MIPS_REG_{r}"): 0x13570000 + r for r in range(16, 24)}
    saved[regs.UC_MIPS_REG_FP] = 0x13570030
    for register, value in saved.items():
        mu.reg_write(register, value)
    put_word(mu, ENTITY, case["flags"])
    put_float(mu, ENTITY + 0x70, case["entity_x"])
    put_float(mu, ENTITY + 0x78, case["entity_z"])
    put_word(mu, 0x801067BC, OBJECTS if case["objects"] else 0)
    put_word(mu, 0x80105FA4, PROGRESS)
    put_word(mu, PROGRESS + 0x34, case["progress"])
    put_word(mu, 0x80101F5C, case["stage"])
    put_word(mu, 0x8012C264, SHAPE)
    put_word(mu, 0x8007F954, 3)
    put_float(mu, 0x8015E5D8, case["distance"])
    put_float(mu, 0x80103948, case["c"])
    put_float(mu, 0x8010010C, case["s"])
    for offset, value in zip((4, 0x10, 0xC, 0x18), case["shape"]):
        put_float(mu, SHAPE + offset, value)
    for i, obj in enumerate(case["objects"]):
        address = OBJECTS + i * 0x100
        put_word(mu, address + 4, address + 0x100 if i + 1 < len(case["objects"]) else 0)
        mu.mem_write(physical(address + 0x19), bytes([obj["stage"]]))
        put_word(mu, address + 0x1C, obj["kind"])
        put_float(mu, address + 0x30, obj["x"])
        put_float(mu, address + 0x38, obj["z"])
    events = []
    calls = [0]

    def hook(uc, address, size, user):
        if address == 0x80042A30:
            calls[0] += 1
        elif address in (0x800464AC, 0x8004C658):
            a0 = uc.reg_read(UC_MIPS_REG_A0)
            if address == 0x800464AC:
                events.append(["reward", a0, uc.reg_read(UC_MIPS_REG_A1), uc.reg_read(UC_MIPS_REG_A2)])
            else:
                events.append(["remove", a0])
                put_word(uc, a0 + 4, 0)
            return_pc = uc.reg_read(UC_MIPS_REG_RA)
            for r in (*range(2, 16), 24, 25):
                uc.reg_write(getattr(regs, f"UC_MIPS_REG_{r}"), 0xDEAD0000 + r)
            uc.reg_write(UC_MIPS_REG_PC, return_pc)

    mu.hook_add(UC_HOOK_CODE, hook)
    mu.emu_start(ENTRY, STOP, timeout=1000000, count=100000)
    assert mu.reg_read(UC_MIPS_REG_PC) == STOP, "execution limit or missing return"
    assert mu.reg_read(UC_MIPS_REG_SP) == STACK, "stack not restored"
    assert all(mu.reg_read(r) == v for r, v in saved.items()), "callee-saved GPR not restored"
    return {"events": events, "reciprocals": calls[0],
            "scratch": bytes(mu.mem_read(0x880F0, 0x70)).hex(),
            "objects": bytes(mu.mem_read(physical(OBJECTS), 0x400)).hex()}


def cases(count):
    rng = random.Random(0x10330)
    for index in range(count):
        yield {"flags": rng.choice([0, 2]) if index % 17 else 0x20,
               "entity_x": rng.uniform(-4, 4), "entity_z": rng.uniform(-4, 4),
               "stage": 10, "progress": rng.choice([8, 10, 10, 10, 12]),
               "c": (1, 0, 0.6, -0.8)[(index // 4) % 4],
               "s": (0, 1, 0.8, 0.6)[(index // 4) % 4],
               "distance": rng.choice([0, 4, 1000, 1000, 1000]),
               "shape": [rng.uniform(-3, 0), rng.uniform(0, 3), rng.uniform(-3, 0), rng.uniform(0, 3)],
               "objects": [{"x": rng.uniform(-6, 6), "z": rng.uniform(-6, 6),
                            "stage": rng.choice([8, 9, 10, 10, 10, 11, 12, 255]), "kind": rng.randrange(256)}
                           for _ in range(index % 5)]}


def directed_cases():
    for flags in (0, 2):
        for c, s in ((1, 0), (0, 1), (0.6, 0.8), (2, 0.25)):
            for shape in ((-1, 1, -1, 1), (0, 0, -1, 1), (0, 0, 0, 0)):
                for x, z in ((0, 0), (-1.75, 1.4), (1.75, -1.4), (1, 0), (10, 10)):
                    yield {"flags": flags, "entity_x": 0, "entity_z": 0,
                           "stage": 10, "progress": 10, "c": c, "s": s,
                           "distance": 1000, "shape": shape,
                           "objects": [{"x": x, "z": z, "stage": 10, "kind": 0xA3},
                                       {"x": 0, "z": 0, "stage": 8, "kind": 0xA0},
                                       {"x": 0, "z": 0, "stage": 11, "kind": 0xA1}]}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--candidate", type=Path, required=True, help="Relocation-patched KMC .full.bin")
    parser.add_argument("--cases", type=int, default=200)
    parser.add_argument("--source", type=Path, default=ROOT / "src/nonmatching/geometry/func_80010330.c")
    parser.add_argument("--report", type=Path, required=True)
    args = parser.parse_args()
    if args.cases < 1:
        parser.error("--cases must be positive")
    snapshot = args.candidate.parent / "source.c"
    if snapshot.read_bytes() != args.source.read_bytes():
        parser.error("candidate source snapshot differs from current source; recompile first")
    rom = (ROOT / "baseroms/offroad.us.z64").read_bytes()
    original = rom[physical(ENTRY) + 0xC00:physical(END) + 0xC00]
    reciprocal = rom[0x43630:0x43680]
    candidate = args.candidate.read_bytes()
    # Prove that the fixture catches a wrong reward amount, not just successful returns.
    amount = bytes.fromhex("24060001")
    assert candidate.count(amount) == 1, "negative-control instruction is ambiguous"
    corrupted = candidate.replace(amount, bytes.fromhex("24060002"))
    control = next(directed_cases())
    assert execute(original, reciprocal, control) != execute(corrupted, reciprocal, control), "negative control was not detected"
    mismatches = []
    outcomes = {"reward_events": 0, "removal_events": 0, "geometry_cases": 0}
    inputs = list(directed_cases()) + list(cases(args.cases))
    for index, case in enumerate(inputs):
        expected = execute(original, reciprocal, case)
        outcomes["reward_events"] += sum(e[0] == "reward" for e in expected["events"])
        outcomes["removal_events"] += sum(e[0] == "remove" for e in expected["events"])
        outcomes["geometry_cases"] += bool(expected["reciprocals"])
        actual = execute(candidate, reciprocal, case)
        if actual != expected:
            mismatches.append({"index": index, "input": case, "rom": expected, "candidate": actual})
    report = {"cases": len(inputs), "random_cases": args.cases,
              "negative_control_detected": True,
              "candidate": str(args.candidate), "mismatches": mismatches,
              "outcomes": outcomes, "rom_sha256": hashlib.sha256(rom).hexdigest(),
              "candidate_sha256": hashlib.sha256(candidate).hexdigest(),
              "source_sha256": hashlib.sha256(args.source.read_bytes()).hexdigest(),
              "scope": "MIPS32 instruction execution; reward/removal are doubles; not N64 hardware validation."}
    args.report.parent.mkdir(parents=True, exist_ok=True)
    args.report.write_text(json.dumps(report, indent=2) + "\n")
    print(f"{len(inputs)} MIPS differential cases: {len(mismatches)} mismatches; negative control detected")
    raise SystemExit(bool(mismatches))


if __name__ == "__main__":
    main()
