#!/usr/bin/env python3
"""Check the input-counter pair against ROM and an independent state oracle."""
import argparse
import hashlib
import itertools
import json
import random
import struct
from pathlib import Path

from unicorn import Uc, UC_ARCH_MIPS, UC_MODE_MIPS32, UC_MODE_BIG_ENDIAN, UC_HOOK_CODE
from unicorn import mips_const as r

ROOT = Path(__file__).resolve().parent.parent
PREDICATE, CALLER, END = 0x80011A1C, 0x80011A3C, 0x80011BD0
STOP, STACK, NOTIFY = 0x80700000, 0x807FF000, 0x800476BC
ADDRESSES = (0x800903D0, 0x8006D080, 0x8006D084,
             0x80082748, 0x80082740, 0x8008273C, 0x80082744)
MASKS, LIMITS, STEPS = (0xA, 0x2008, 0x108, 0x8002, 0x102), (20, 10, 9, 20), (5, 2, 1, 5)


def u32(value):
    return value & 0xFFFFFFFF


def word(mu, address, value):
    mu.mem_write(address & 0x1FFFFFFF, struct.pack(">I", u32(value)))


def execute(code, entry, values, arguments=(), mutate=False):
    mu = Uc(UC_ARCH_MIPS, UC_MODE_MIPS32 | UC_MODE_BIG_ENDIAN)
    mu.mem_map(0, 0x800000)
    mu.mem_write(PREDICATE & 0x1FFFFFFF, code)
    mu.reg_write(r.UC_MIPS_REG_SP, STACK)
    mu.reg_write(r.UC_MIPS_REG_RA, STOP)
    saved = {getattr(r, f"UC_MIPS_REG_{i}"): 0x13570000 + i for i in (*range(16, 24), 30)}
    for register, value in saved.items():
        mu.reg_write(register, value)
    for i, value in enumerate(arguments):
        mu.reg_write(getattr(r, f"UC_MIPS_REG_{4+i}"), value)
    for address, value in zip(ADDRESSES, values):
        word(mu, address, value)
        word(mu, address + 0x100, 0xCAFE1234)
    events = []

    def hook(uc, address, size, data):
        if address != NOTIFY:
            return
        events.append(uc.reg_read(r.UC_MIPS_REG_A0))
        if mutate:
            word(uc, ADDRESSES[0], 0xA5A51234)
        return_pc = uc.reg_read(r.UC_MIPS_REG_RA)
        for i in (*range(2, 16), 24, 25):
            uc.reg_write(getattr(r, f"UC_MIPS_REG_{i}"), 0xDEAD0000 + i)
        uc.reg_write(r.UC_MIPS_REG_PC, return_pc)

    mu.hook_add(UC_HOOK_CODE, hook)
    mu.emu_start(entry, STOP, timeout=1000000, count=2000)
    assert mu.reg_read(r.UC_MIPS_REG_PC) == STOP, "missing return"
    assert mu.reg_read(r.UC_MIPS_REG_SP) == STACK, "stack restoration"
    assert all(mu.reg_read(k) == v for k, v in saved.items()), "saved registers"
    assert all(bytes(mu.mem_read((a + 0x100) & 0x1FFFFFFF, 4)) == bytes.fromhex("cafe1234")
               for a in ADDRESSES), "memory guard"
    result = [struct.unpack(">I", mu.mem_read(a & 0x1FFFFFFF, 4))[0] for a in ADDRESSES]
    return (result, events, mu.reg_read(r.UC_MIPS_REG_V0) if entry == PREDICATE else None)


def oracle(values, mutate):
    current, previous, enabled, *counters = values
    events = []
    if enabled:
        # Newly completed combinations: all bits down now, but not all down before.
        for i, mask in enumerate(MASKS):
            if current & mask != mask or previous & mask == mask:
                continue
            if i < 4:
                if counters[i] >= LIMITS[i]:
                    continue
                counters[i] += STEPS[i]
            else:
                enabled = 0
            events.append(0x447)
            if mutate:
                current = 0xA5A51234
            break
        previous = current
    return ([u32(v) for v in (current, previous, enabled, *counters)], events, None)


def cases():
    bits = (2, 8, 0x100, 0x2000, 0x8000)
    for subset, history, caps, enabled, mutate in itertools.product(
            range(32), range(4), range(4), (0, 1), (False, True)):
        current = sum(bit for i, bit in enumerate(bits) if subset & (1 << i))
        previous = (0, current, current ^ 0xFFFFFFFF, 0xFFFFFFFF)[history]
        counters = ([0, 0, 0, 0], [19, 9, 8, 19], [20, 10, 9, 20],
                    [-2147483648, -3, -1, 2147483647])[caps]
        yield [current, previous, enabled, *counters], mutate


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--candidates", type=Path, required=True)
    parser.add_argument("--sources", type=Path, default=ROOT / "src/c_targets")
    parser.add_argument("--report", type=Path, required=True)
    args = parser.parse_args()
    rom = (ROOT / "baseroms/offroad.us.z64").read_bytes()
    reference = rom[PREDICATE - 0x80000000 + 0xC00:END - 0x80000000 + 0xC00]
    candidate = b""
    hashes = {}
    for address, length in ((PREDICATE, 32), (CALLER, 404)):
        name = f"func_{address:08X}"
        directory = args.candidates / name
        source = (args.sources / (name + ".c")).read_bytes()
        assert source == (directory / "source.c").read_bytes(), "stale candidate source"
        full = (directory / "candidate.full.bin").read_bytes()
        assert len(full) >= length and not any(full[length:]), "unexpected candidate tail"
        candidate += full[:length]
        hashes[name] = {"source_sha256": hashlib.sha256(source).hexdigest(),
                        "full_binary_sha256": hashlib.sha256(full).hexdigest()}
    assert candidate == reference, "exact-byte gate"
    rng = random.Random(0x11A1C)
    predicates = list(itertools.product(range(8), repeat=3))
    predicates += [tuple(rng.getrandbits(32) for _ in range(3)) for _ in range(256)]
    for changed, current, mask in predicates:
        expected = ([0] * 7, [], int(bool(changed & mask) and current & mask == mask))
        for code in (reference, candidate):
            assert execute(code, PREDICATE, [0] * 7, (changed, current, mask)) == expected
    count = 0
    for values, mutate in cases():
        expected = oracle(values, mutate)
        for code in (reference, candidate):
            assert execute(code, CALLER, values, mutate=mutate) == expected, (values, mutate)
        count += 1
    # Removing the actual notification call must fail the independent oracle.
    jal = struct.pack(">I", 0x0C000000 | ((NOTIFY >> 2) & 0x03FFFFFF))
    assert candidate.count(jal) == 1
    corrupt = candidate.replace(jal, bytes(4))
    values = [0xA, 0, 1, 0, 0, 0, 0]
    assert execute(corrupt, CALLER, values) != oracle(values, False)
    report = {"predicate_cases": len(predicates), "caller_cases": count,
              "mismatches": 0, "negative_control_detected": True, "artifacts": hashes,
              "rom_sha256": hashlib.sha256(rom).hexdigest(),
              "scope": "ROM/C/oracle; real mask predicate; notification double; MIPS32, not N64 hardware."}
    args.report.parent.mkdir(parents=True, exist_ok=True)
    args.report.write_text(json.dumps(report, indent=2) + "\n")
    print(json.dumps(report, indent=2))


if __name__ == "__main__":
    main()
