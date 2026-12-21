#!/usr/bin/env python3
"""ROM/compiled dispatcher comparison on MIPS32, with scheduler call doubles."""
import argparse
import hashlib
import itertools
import json
import random
import struct
from pathlib import Path

from unicorn import Uc, UC_ARCH_MIPS, UC_MODE_MIPS32, UC_MODE_BIG_ENDIAN, UC_HOOK_CODE
from unicorn import mips_const as r
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "scripts"))
from c_modules import function_source, resolve_includes  # functions merged into modules

ROOT = Path(__file__).resolve().parent.parent
ENTRY, END = 0x800110B0, 0x800111EC
MODE, ENABLED, COUNT, FLAGS = 0x80102210, 0x8006D008, 0x8006DA10, 0x800903BC
ITEMS, STACK, STOP = 0x80300000, 0x807FF000, 0x80700000
ALLOCATE, OPTIONAL = 0x80043CF0, 0x80043E28


def physical(address):
    return address & 0x1FFFFFFF


def word(mu, address, value):
    mu.mem_write(physical(address), struct.pack(">I", value & 0xFFFFFFFF))


def read_word(mu, address):
    return struct.unpack(">I", mu.mem_read(physical(address), 4))[0]


def execute(code, case):
    mu = Uc(UC_ARCH_MIPS, UC_MODE_MIPS32 | UC_MODE_BIG_ENDIAN)
    mu.mem_map(0, 0x800000)
    mu.mem_write(physical(ENTRY), code)
    mu.mem_write(physical(ITEMS) - 16, b"\xa5" * (8 * 0x80 + 32))
    mu.mem_write(physical(FLAGS) - 16, b"\x5a" * 64)
    for address, value in ((MODE, case["mode"]), (ENABLED, case["enabled"]),
                           (COUNT, case["count"])):
        word(mu, address, value)
    for i, value in enumerate(case["flags"]):
        word(mu, FLAGS + i * 4, value)
    mu.reg_write(r.UC_MIPS_REG_SP, STACK)
    mu.reg_write(r.UC_MIPS_REG_RA, STOP)
    saved = {getattr(r, f"UC_MIPS_REG_{i}"): 0x13570000 + i
             for i in (*range(16, 24), 28, 30)}
    for register, value in saved.items():
        mu.reg_write(register, value)
    events = []
    allocated = 0

    def hook(uc, address, size, user):
        nonlocal allocated
        if address not in (ALLOCATE, OPTIONAL):
            return
        callback = uc.reg_read(r.UC_MIPS_REG_A0)
        mask = uc.reg_read(r.UC_MIPS_REG_A1)
        events.append([address, callback, mask, read_word(uc, COUNT)])
        result = 0
        mutation = case["mutation"]
        if address == ALLOCATE:
            assert allocated < 8, "allocation limit"
            result = ITEMS + allocated * 0x80
            if allocated == 0:
                if mutation == "shrink":
                    word(uc, COUNT, 1)
                elif mutation == "grow":
                    word(uc, COUNT, 8)
                elif mutation == "set_optional":
                    word(uc, FLAGS, read_word(uc, FLAGS) | 0x20000)
                elif mutation == "clear_optional":
                    word(uc, FLAGS, read_word(uc, FLAGS) & ~0x20000)
                elif mutation == "disable":
                    word(uc, MODE, 0)
                    word(uc, ENABLED, 0)
            allocated += 1
        elif mutation == "stop_optional":
            word(uc, COUNT, 0)
        return_pc = uc.reg_read(r.UC_MIPS_REG_RA)
        # Enforce the caller's ABI assumptions instead of preserving scratch GPRs.
        for i in (1, *range(2, 16), 24, 25):
            uc.reg_write(getattr(r, f"UC_MIPS_REG_{i}"), 0xDEAD0000 + i)
        uc.reg_write(r.UC_MIPS_REG_V0, result)
        uc.reg_write(r.UC_MIPS_REG_PC, return_pc)

    mu.hook_add(UC_HOOK_CODE, hook)
    mu.emu_start(ENTRY, STOP, timeout=1000000, count=10000)
    assert mu.reg_read(r.UC_MIPS_REG_PC) == STOP, "missing return or instruction limit"
    assert mu.reg_read(r.UC_MIPS_REG_SP) == STACK, "stack not restored"
    assert all(mu.reg_read(k) == v for k, v in saved.items()), "callee-saved register changed"
    return {"events": events, "allocated": allocated,
            "items": bytes(mu.mem_read(physical(ITEMS) - 16, 8 * 0x80 + 32)).hex(),
            "flags": bytes(mu.mem_read(physical(FLAGS) - 16, 64)).hex(),
            "globals": [read_word(mu, a) for a in (MODE, ENABLED, COUNT)]}


def cases(random_cases):
    for mode, enabled, count, bits in itertools.product(
            (0, 2, 3, 4, -1), (0, 1, 2, 3), (-1, 0, 1, 2, 4, 8), range(16)):
        flags = []
        for i in range(8):
            pattern = (bits + i * 3) & 15
            flags.append(((pattern & 7) << 20) | (0x20000 if pattern & 8 else 0))
        yield {"mode": mode, "enabled": enabled, "count": count,
               "flags": flags, "mutation": "none"}
    for mutation in ("shrink", "grow", "set_optional", "clear_optional",
                     "disable", "stop_optional"):
        yield {"mode": 3, "enabled": 1,
               "count": 4 if mutation in ("shrink", "disable") else 1,
               "flags": [0x100000 | (0 if mutation == "set_optional" else 0x20000)] * 8,
               "mutation": mutation}
    rng = random.Random(0x110B0)
    for _ in range(random_cases):
        yield {"mode": 3, "enabled": rng.getrandbits(32) | 1,
               "count": rng.randint(1, 8), "flags": [rng.getrandbits(32) for _ in range(8)],
               "mutation": "none"}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--candidate", type=Path, required=True)
    parser.add_argument("--source", type=Path,
                        default=function_source("func_800110B0"))
    parser.add_argument("--random-cases", type=int, default=1000)
    parser.add_argument("--report", type=Path, required=True)
    args = parser.parse_args()
    if args.random_cases < 0:
        parser.error("--random-cases cannot be negative")
    source = args.source.read_bytes()
    if source != (args.candidate.parent / "source.c").read_bytes():
        parser.error("candidate source snapshot is stale")
    rom = (ROOT / "baseroms/offroad.us.z64").read_bytes()
    original = rom[physical(ENTRY) + 0xC00:physical(END) + 0xC00]
    candidate = args.candidate.read_bytes()
    # Change the index store to result+0x18, leaving execution valid.
    store = bytes.fromhex("ac510014")
    assert candidate.count(store) == 1, "ambiguous negative control"
    corrupt = candidate.replace(store, bytes.fromhex("ac510018"))
    control = {"mode": 3, "enabled": 1, "count": 2,
               "flags": [0x100000] * 8, "mutation": "none"}
    assert execute(original, control) != execute(corrupt, control), "negative control undetected"
    mismatches = []
    inputs = list(cases(args.random_cases))
    for i, case in enumerate(inputs):
        expected, actual = execute(original, case), execute(candidate, case)
        if expected != actual:
            mismatches.append({"case": i, "input": case, "rom": expected, "candidate": actual})
    report = {"function": "func_800110B0", "cases": len(inputs),
              "mismatches": mismatches, "negative_control_detected": True,
              "source_sha256": hashlib.sha256(source).hexdigest(),
              "candidate_sha256": hashlib.sha256(candidate).hexdigest(),
              "rom_sha256": hashlib.sha256(rom).hexdigest(),
              "scope": "MIPS32 only; scheduler allocator doubles, no entry callbacks executed; not N64 hardware validation."}
    args.report.parent.mkdir(parents=True, exist_ok=True)
    args.report.write_text(json.dumps(report, indent=2) + "\n")
    print(f"{len(inputs)} dispatcher MIPS cases, {len(mismatches)} mismatches; negative control detected")
    raise SystemExit(bool(mismatches))


if __name__ == "__main__":
    main()
