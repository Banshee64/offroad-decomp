#!/usr/bin/env python3
"""Validate the compact 3x3 orientation basis builder against ROM behavior."""
import argparse
import hashlib
import json
import random
import struct
import subprocess
import tempfile
from pathlib import Path

from unicorn import Uc, UC_ARCH_MIPS, UC_MODE_MIPS32, UC_MODE_BIG_ENDIAN, UC_HOOK_CODE
from unicorn import mips_const as r
import test_basis_builder_mips as basis
from test_transform_pipeline_mips import f32, putf, puti, geti
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "scripts"))
from c_modules import function_source, resolve_includes  # functions merged into modules

ROOT = Path(__file__).resolve().parent.parent
ENTRY, END, LOOKUP, STUB = 0x800433A4, 0x800434E0, 0x8004239C, 0x80600000
STOP, SP = 0x80700000, 0x807FF000
PARAMETERS, OUTPUT = 0x80300000, 0x80302000


def bits(value):
    return struct.unpack(">I", struct.pack(">f", value))[0]


def fixture(seed):
    rng, memory = random.Random(seed), {}
    for base, size in ((PARAMETERS, 12), (OUTPUT, 48)):
        for at in range(base - 16, base + size + 16, 4):
            puti(memory, at, rng.getrandbits(32))
    for offset in (-128, -124, -120, -116, 0, 4, 8, 12, 16, 20):
        puti(memory, SP + offset, rng.getrandbits(32))
    return memory


def oracle(memory):
    result, values, companions = dict(memory), [], []
    for number in range(3):
        value, companion = basis.pair(geti(result, PARAMETERS + number * 4))
        values.append(value)
        companions.append(companion)
    a, b, c = values
    p, q, t = companions
    mul = lambda x, y: f32(x * y)
    add = lambda x, y: f32(x + y)
    sub = lambda x, y: f32(x - y)
    matrix = (
        (add(mul(q, t), mul(mul(b, a), c)), sub(mul(q, c), mul(mul(b, a), t)), mul(b, p)),
        (mul(-p, c), mul(p, t), a),
        (sub(mul(mul(q, a), c), mul(b, t)), sub(mul(-b, c), mul(mul(q, a), t)), mul(q, p)),
    )
    for row in range(3):
        for column in range(3):
            putf(result, OUTPUT + row * 16 + column * 4, matrix[row][column])
    return result, [(geti(memory, PARAMETERS + i * 4), i * 4) for i in range(3)]


def execute(code, memory):
    mu = Uc(UC_ARCH_MIPS, UC_MODE_MIPS32 | UC_MODE_BIG_ENDIAN)
    mu.mem_map(0, 0x800000)
    loaded, sites = bytearray(code), 0
    for offset in range(0, len(code), 4):
        word = struct.unpack_from(">I", code, offset)[0]
        if word >> 26 == 3 and (0x80000000 | ((word & 0x03FFFFFF) << 2)) == LOOKUP:
            struct.pack_into(">I", loaded, offset, (3 << 26) | ((STUB >> 2) & 0x03FFFFFF))
            sites += 1
    assert sites == 3, sites
    mu.mem_write(ENTRY & 0x1FFFFFFF, bytes(loaded))
    mu.mem_write(STUB & 0x1FFFFFFF, struct.pack(">II", 0x03E00008, 0))
    for at, value in memory.items():
        mu.mem_write(at & 0x1FFFFFFF, value)
    mu.reg_write(r.UC_MIPS_REG_CP0_STATUS, 1 << 29)
    for register, value in ((r.UC_MIPS_REG_SP, SP), (r.UC_MIPS_REG_RA, STOP),
                            (r.UC_MIPS_REG_A0, PARAMETERS), (r.UC_MIPS_REG_A1, OUTPUT)):
        mu.reg_write(register, value)
    saved = {getattr(r, f"UC_MIPS_REG_{i}"): 0x12160000 + i for i in (*range(16, 24), 30)}
    saved.update({getattr(r, f"UC_MIPS_REG_F{i}"): 0x3F365400 + i for i in range(20, 32)})
    for register, value in saved.items():
        mu.reg_write(register, value)
    calls, slots = [], []

    def callback(uc, address, size, data):
        number = len(calls)
        assert number < 3, "extra lookup"
        word, slot = uc.reg_read(r.UC_MIPS_REG_A0), uc.reg_read(r.UC_MIPS_REG_A1)
        assert SP - 96 <= slot <= SP - 4 and slot % 4 == 0, "out-parameter outside frame"
        slots.append(slot)
        calls.append((word, slot - slots[0]))
        value, companion = basis.pair(word)
        uc.mem_write(slot & 0x1FFFFFFF, struct.pack(">f", companion))
        for i in (*range(2, 16), 24, 25):
            uc.reg_write(getattr(r, f"UC_MIPS_REG_{i}"), 0xACCD0000 + i)
        for i in range(20):
            uc.reg_write(getattr(r, f"UC_MIPS_REG_F{i}"), 0xBEF00000 + i)
        uc.reg_write(r.UC_MIPS_REG_F0, bits(value))

    mu.hook_add(UC_HOOK_CODE, callback, begin=STUB, end=STUB)
    mu.emu_start(ENTRY, STOP, timeout=3000000, count=50000)
    assert mu.reg_read(r.UC_MIPS_REG_PC) == STOP, "execution limit"
    assert mu.reg_read(r.UC_MIPS_REG_SP) == SP, "stack restoration"
    assert all(mu.reg_read(k) == v for k, v in saved.items()), "callee-saved registers"
    return {at: bytes(mu.mem_read(at & 0x1FFFFFFF, 4)) for at in memory}, calls


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--cases", type=int, default=512)
    parser.add_argument("--report", type=Path, default=Path("/tmp/offroad-compact-basis.json"))
    args = parser.parse_args()
    if args.cases < 1:
        parser.error("--cases must be positive")
    directory = ROOT / "build/asm-differ/func_800433A4"
    metadata = json.loads((directory / "metadata.json").read_text())
    source = function_source("func_800433A4")
    assert ROOT / metadata["source"] == source, "candidate must use active source"
    source_bytes = source.read_bytes()
    assert source_bytes == (directory / "source.c").read_bytes(), "stale candidate"
    candidate = (directory / "candidate.full.bin").read_bytes()
    rom = (ROOT / "baseroms/offroad.us.z64").read_bytes()
    retail = rom[ENTRY - 0x80000000 + 0xC00:END - 0x80000000 + 0xC00]
    assert candidate[:len(retail)] == retail, "active compact builder must match retail"
    assert candidate[len(retail):] in (b"", bytes(4), bytes(8)), "unexpected compiler tail"
    for seed in range(args.cases):
        memory = fixture(seed)
        want, calls = oracle(memory)
        for label, code in (("ROM", retail), ("C", candidate)):
            got, actual_calls = execute(code, memory)
            assert actual_calls == calls, (label, seed, actual_calls, calls)
            differences = [hex(at) for at in memory if got[at] != want[at]]
            assert not differences, (label, seed, differences[:8])
    mutation = bytearray(retail)
    at, wrong = 0x800434A0, 0xE6200004
    assert struct.unpack_from(">I", mutation, at - ENTRY)[0] != wrong
    struct.pack_into(">I", mutation, at - ENTRY, wrong)
    rejected = False
    for seed in range(32):
        memory = fixture(seed)
        want, calls = oracle(memory)
        got, actual_calls = execute(bytes(mutation), memory)
        if got != want or actual_calls != calls:
            rejected = True
            break
    assert rejected, "accepted negative control"
    with tempfile.TemporaryDirectory(prefix="offroad-compact-basis-host-") as tmp:
        subprocess.run(["gcc", "-O2", "-DOFFROAD_HOST_TEST", "-I", str(ROOT / "include"),
                        "-c", str(source), "-o", str(Path(tmp) / "candidate.o")], check=True)
    report = {"cases": args.cases, "callbacks": args.cases * 3, "mismatches": 0,
              "negative_control_rejected": True, "host_compile_passed": True,
              "indexed_bytes_match": True, "retail_bytes": END - ENTRY,
              "source_sha256": hashlib.sha256(source_bytes).hexdigest(),
              "candidate_sha256": hashlib.sha256(candidate).hexdigest(),
              "rom_sha256": hashlib.sha256(rom).hexdigest()}
    args.report.parent.mkdir(parents=True, exist_ok=True)
    args.report.write_text(json.dumps(report, indent=2) + "\n")
    print(f"compact basis: {args.cases} ROM/C/oracle cases, {args.cases * 3} callbacks passed")


if __name__ == "__main__":
    main()
