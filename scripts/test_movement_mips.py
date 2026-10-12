#!/usr/bin/env python3
"""Compare movement callers on MIPS32; this is not full N64 hardware validation."""
import argparse
import hashlib
import json
import random
import struct
from pathlib import Path

from unicorn import Uc, UC_ARCH_MIPS, UC_MODE_MIPS32, UC_MODE_BIG_ENDIAN, UC_HOOK_CODE
from unicorn import mips_const as r

ROOT = Path(__file__).resolve().parent.parent
ENTITY, DESCRIPTOR, SHAPE = 0x80300000, 0x80301000, 0x80302000
STAGES, DATA, RECORDS = 0x80303000, 0x80304000, 0x80305000
STACK, STOP = 0x807FF000, 0x80700000
CHECKS = (0x80009C68, 0x8000FC1C, 0x80007B5C, 0x8000B570, 0x8000AB34, 0x8000DA7C)
GLOBALS = (0x80101F5C, 0x8012C2D4, 0x8012C264, 0x80090490,
           0x80103AF0, 0x80095F9C, 0x8015E5D8, 0x80103948, 0x8010010C)


def physical(address):
    return address & 0x1FFFFFFF


def word(mu, address, value):
    mu.mem_write(physical(address), struct.pack(">I", value & 0xFFFFFFFF))


def floating(mu, address, value):
    mu.mem_write(physical(address), struct.pack(">f", value))


def read_float(mu, address):
    return struct.unpack(">f", mu.mem_read(physical(address), 4))[0]


def execute(rom, entry, code, case):
    mu = Uc(UC_ARCH_MIPS, UC_MODE_MIPS32 | UC_MODE_BIG_ENDIAN)
    mu.mem_map(0, 0x800000)
    mu.mem_write(physical(entry), code)
    # Execute the actual position-step helper; angle/check/reward calls are doubles.
    mu.mem_write(0x10A7C, rom[0x1167C:0x1181C])
    mu.mem_write(0x4239C, bytes.fromhex("3c013f4c3421cccd4481000003e0000800000000"))
    mu.reg_write(r.UC_MIPS_REG_CP0_STATUS, 1 << 29)
    mu.reg_write(r.UC_MIPS_REG_A0, ENTITY)
    mu.reg_write(r.UC_MIPS_REG_SP, STACK)
    mu.reg_write(r.UC_MIPS_REG_RA, STOP)
    saved = {getattr(r, f"UC_MIPS_REG_{i}"): 0x13570000 + i for i in (*range(16, 24), 30)}
    for register, value in saved.items():
        mu.reg_write(register, value)
    word(mu, ENTITY, case["flags"])
    word(mu, ENTITY + 8, case["index"])
    word(mu, ENTITY + 0x10, DESCRIPTOR)
    word(mu, ENTITY + 0x34, case["stage"])
    word(mu, DESCRIPTOR + 0x40, case["angle"])
    word(mu, DESCRIPTOR + 0x54, SHAPE)
    word(mu, 0x80103AFC, STAGES)
    word(mu, STAGES + 16 * case["stage"] + 12, DATA)
    word(mu, 0x8007F8C8, RECORDS)
    floating(mu, SHAPE, case["radius"])
    floating(mu, 0x80105EA8, case["scale"])
    for i in range(3):
        floating(mu, ENTITY + 0x70 + i * 4, case["position"][i])
        floating(mu, ENTITY + 0x7C + i * 4, case["motion"][i])
    events = []

    def hook(uc, address, size, user):
        a0, a1 = uc.reg_read(r.UC_MIPS_REG_A0), uc.reg_read(r.UC_MIPS_REG_A1)
        if address == 0x8004239C:
            assert (a0, a1) == (case["angle"], 0x80103948)
            events.append(["angle", a0, [bytes(uc.mem_read(physical(a), 4)).hex() for a in GLOBALS[:7]]])
            floating(uc, a1, 0.6)
        elif address == 0x80010A7C:
            assert a0 == ENTITY and a1 in (0x80096310, ENTITY + 0x70)
            events.append(["step", a1])
        elif address in CHECKS or address == 0x80010330:
            assert a0 == ENTITY
            result = 0
            if address in CHECKS:
                assert a1 == 0x80096310
                i = CHECKS.index(address)
                events.append(["check", i, bytes(uc.mem_read(0x96310, 12)).hex()])
                if case["mutate"]:
                    p = a1 + (i % 3) * 4
                    v = ENTITY + 0x7C + ((i + 1) % 3) * 4
                    floating(uc, p, read_float(uc, p) + (i + 1) * 0.25)
                    floating(uc, v, read_float(uc, v) + (i + 1) * 0.5)
                result = case["results"][i]
            else:
                events.append(["reward", bytes(uc.mem_read(physical(ENTITY + 0x70), 12)).hex()])
                word(uc, ENTITY + 0xC, 0x1234)
            return_pc = uc.reg_read(r.UC_MIPS_REG_RA)
            for i in (*range(2, 16), 24, 25):
                uc.reg_write(getattr(r, f"UC_MIPS_REG_{i}"), 0xDEAD0000 + i)
            uc.reg_write(r.UC_MIPS_REG_V0, result & 0xFFFFFFFF)
            uc.reg_write(r.UC_MIPS_REG_PC, return_pc)

    mu.hook_add(UC_HOOK_CODE, hook)
    mu.emu_start(entry, STOP, timeout=1000000, count=10000)
    assert mu.reg_read(r.UC_MIPS_REG_PC) == STOP, "execution limit or missing return"
    assert mu.reg_read(r.UC_MIPS_REG_SP) == STACK, "stack restoration"
    assert all(mu.reg_read(k) == v for k, v in saved.items()), "callee-saved GPR restoration"
    return {"return": mu.reg_read(r.UC_MIPS_REG_V0), "events": events,
            "entity": bytes(mu.mem_read(physical(ENTITY), 0x88)).hex(),
            "proposed": bytes(mu.mem_read(0x96310, 12)).hex(),
            "globals": [bytes(mu.mem_read(physical(a), 4)).hex() for a in GLOBALS]}


def cases(count):
    rng = random.Random(0x10C1C)
    for i in range(count):
        yield {"flags": (0x04000000 if i % 2 else 0) | (0, 1, 2, 0x20, 0x40)[i % 5],
               "index": i % 4, "stage": i % 3, "angle": rng.getrandbits(32),
               "radius": rng.choice([-3.0, 0.0, 2.5, 100.0]),
               "scale": rng.choice([0, 0.25, 0.5, 1, -0.5]),
               "position": [rng.uniform(-20, 20) for _ in range(3)],
               "motion": [rng.choice([-3, -1, -0.0, 0.0, 1, 1.01, 3]) for _ in range(3)],
               "results": [rng.choice([0, 0, 1, 4, 0x80000000]) if i % 4 else 0 for _ in CHECKS],
               "mutate": bool((i // 2) % 2)}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--candidates", type=Path, required=True)
    parser.add_argument("--sources", type=Path, default=ROOT / "src/nonmatching/movement")
    parser.add_argument("--cases", type=int, default=500)
    parser.add_argument("--report", type=Path, required=True)
    args = parser.parse_args()
    if args.cases < 4:
        parser.error("--cases must be at least 4")
    rom = (ROOT / "baseroms/offroad.us.z64").read_bytes()
    reports = []
    for entry, end in ((0x80010C1C, 0x80010E04), (0x80010E04, 0x80010FB0)):
        name = f"func_{entry:08X}"
        directory = args.candidates / name
        source = (args.sources / (name + ".c")).read_bytes()
        if source != (directory / "source.c").read_bytes():
            parser.error(f"stale source snapshot: {name}")
        candidate = (directory / "candidate.full.bin").read_bytes()
        original = rom[physical(entry) + 0xC00:physical(end) + 0xC00]
        inputs = list(cases(args.cases))
        reward_jal = bytes.fromhex("0c0040cc")
        assert candidate.count(reward_jal) == 1, "ambiguous negative control"
        corrupt = candidate.replace(reward_jal, bytes(4))
        assert execute(rom, entry, original, inputs[0]) != execute(rom, entry, corrupt, inputs[0]), "negative control undetected"
        mismatches = []
        for i, case in enumerate(inputs):
            expected = execute(rom, entry, original, case)
            actual = execute(rom, entry, candidate, case)
            if expected != actual:
                mismatches.append({"case": i, "input": case, "rom": expected, "candidate": actual})
        reports.append({"function": name, "cases": len(inputs), "mismatches": mismatches,
                        "negative_control_detected": True,
                        "source_sha256": hashlib.sha256(source).hexdigest(),
                        "candidate_sha256": hashlib.sha256(candidate).hexdigest()})
        print(f"{name}: {len(inputs)} MIPS cases, {len(mismatches)} mismatches; negative control detected")
    report = {"rom_sha256": hashlib.sha256(rom).hexdigest(), "results": reports,
              "scope": "MIPS32; actual ROM position step; angle/check/reward doubles; not N64 hardware validation."}
    args.report.parent.mkdir(parents=True, exist_ok=True)
    args.report.write_text(json.dumps(report, indent=2) + "\n")
    raise SystemExit(any(item["mismatches"] for item in reports))


if __name__ == "__main__":
    main()
