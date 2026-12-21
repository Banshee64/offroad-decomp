#!/usr/bin/env python3
"""Compare the 80042A80 matrix builder with retail and an explicit polynomial oracle."""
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
from test_transform_pipeline_mips import f32, putf, puti, getf, geti
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "scripts"))
from c_modules import function_source, resolve_includes  # functions merged into modules

ROOT = Path(__file__).resolve().parent.parent
ENTRY, END, LOOKUP, STUB = 0x80042A80, 0x80042BD8, 0x8004239C, 0x80600000
STOP, SP = 0x80700000, 0x807FF000
PARAMETERS, POSITION, OUTPUT = 0x80300000, 0x80301000, 0x80302000


def bits(value):
    return struct.unpack(">I", struct.pack(">f", value))[0]


def fixture(seed):
    rng, memory = random.Random(seed), {}
    for base, size in ((PARAMETERS, 12), (POSITION, 12), (OUTPUT, 48)):
        for at in range(base - 16, base + size + 16, 4):
            puti(memory, at, rng.getrandbits(32))
    for i in range(3):
        putf(memory, POSITION + i * 4, f32(rng.uniform(-128, 128)))
    if seed % 16 < 5:
        special = (0x80008000, 0, 0xFFFFFFFF, 0x80000000, 0x00008000)
        for i in range(3):
            puti(memory, PARAMETERS + i * 4, special[(seed % 16 + i) % len(special)])
    for offset in (-128, -124, -120, -116, 0, 4, 8, 12, 16, 20):
        puti(memory, SP + offset, rng.getrandbits(32))
    return memory


def pair(word):
    # Independent finite components exercise the polynomial without claiming
    # the retail lookup's trigonometric convention or angle encoding.
    def component(value):
        return f32(((value & 65535) - 32768) / 32768.0)
    return component(word), component(word >> 16)


def mutate(memory, companions, seed, number):
    if not seed & 1:
        return
    if number < 2:
        at = PARAMETERS + (number + 1) * 4
        puti(memory, at, geti(memory, at) ^ 0xA57C1832)
    for i in range(3):
        putf(memory, POSITION + i * 4, f32((number + 1) * 2.25 + i))
    # Earlier out-parameters are read only after the third call.
    if number:
        companions[0] = f32(-0.75 + number * 0.125)
    if number == 2:
        companions[1] = f32(0.375)


def oracle(memory, seed, lookup=pair):
    result, returns, companions, calls = dict(memory), [], [], []
    for number in range(3):
        word = geti(result, PARAMETERS + number * 4)
        value, companion = lookup(word)
        returns.append(value)
        companions.append(companion)
        calls.append((word, number * 4))
        mutate(result, companions, seed, number)
    a, b, c = returns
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
        for col in range(3):
            putf(result, OUTPUT + row * 16 + col * 4, matrix[row][col])
        result[OUTPUT + row * 16 + 12] = result[POSITION + row * 4]
    return result, calls


def execute(code, memory, seed):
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
    def snapshot():
        return {at: bytes(mu.mem_read(at & 0x1FFFFFFF, 4)) for at in memory}
    mu.reg_write(r.UC_MIPS_REG_CP0_STATUS, 1 << 29)
    for register, value in ((r.UC_MIPS_REG_SP, SP), (r.UC_MIPS_REG_RA, STOP),
                            (r.UC_MIPS_REG_A0, PARAMETERS), (r.UC_MIPS_REG_A1, POSITION),
                            (r.UC_MIPS_REG_A2, OUTPUT)):
        mu.reg_write(register, value)
    saved = {getattr(r, f"UC_MIPS_REG_{i}"): 0x12560000 + i for i in (*range(16, 24), 30)}
    saved.update({getattr(r, f"UC_MIPS_REG_F{i}"): 0x3F246800 + i for i in range(20, 32)})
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
        value, companion = pair(word)
        uc.mem_write(slot & 0x1FFFFFFF, struct.pack(">f", companion))
        before = snapshot()
        after = dict(before)
        companions = [struct.unpack(">f", uc.mem_read(at & 0x1FFFFFFF, 4))[0] for at in slots]
        mutate(after, companions, seed, number)
        for at, item in after.items():
            if item != before[at]:
                uc.mem_write(at & 0x1FFFFFFF, item)
        for at, component in zip(slots, companions):
            uc.mem_write(at & 0x1FFFFFFF, struct.pack(">f", component))
        for i in (*range(2, 16), 24, 25):
            uc.reg_write(getattr(r, f"UC_MIPS_REG_{i}"), 0xACCE0000 + i)
        for i in range(20):
            uc.reg_write(getattr(r, f"UC_MIPS_REG_F{i}"), 0xBF100000 + i)
        uc.reg_write(r.UC_MIPS_REG_F0, bits(value))
    mu.hook_add(UC_HOOK_CODE, callback, begin=STUB, end=STUB)
    mu.emu_start(ENTRY, STOP, timeout=3000000, count=50000)
    assert mu.reg_read(r.UC_MIPS_REG_PC) == STOP, "execution limit"
    assert mu.reg_read(r.UC_MIPS_REG_SP) == SP, "stack restoration"
    assert all(mu.reg_read(k) == v for k, v in saved.items()), "callee-saved registers"
    return snapshot(), calls


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--cases", type=int, default=512)
    parser.add_argument("--report", type=Path, default=Path("/tmp/offroad-basis-builder.json"))
    args = parser.parse_args()
    if args.cases < 1:
        parser.error("--cases must be positive")
    args.report.unlink(missing_ok=True)
    directory = ROOT / "build/asm-differ/func_80042A80"
    metadata = json.loads((directory / "metadata.json").read_text())
    source = function_source("func_80042A80")
    assert ROOT / metadata["source"] == source, "candidate must use active source"
    source_bytes, test_bytes = source.read_bytes(), Path(__file__).read_bytes()
    assert source_bytes == (directory / "source.c").read_bytes(), "stale candidate"
    candidate = (directory / "candidate.full.bin").read_bytes()
    rom = (ROOT / "baseroms/offroad.us.z64").read_bytes()
    offset = ENTRY - 0x80000000 + 0xC00
    retail = rom[offset:offset + END - ENTRY]
    assert candidate[:len(retail)] == retail, "active builder must match the complete retail body"
    assert candidate[len(retail):] in (b"", bytes(8)), "unexpected compiler tail"
    for seed in range(args.cases):
        memory = fixture(seed)
        want, calls = oracle(memory, seed)
        for label, code in (("ROM", retail), ("C", candidate)):
            got, actual_calls = execute(code, memory, seed)
            assert calls == actual_calls, (label, seed, "callbacks", calls, actual_calls)
            differences = [hex(at) for at in memory if got[at] != want[at]]
            assert not differences, (label, seed, differences[:8])
    negation = struct.unpack_from(">I", retail, 0x80042B20 - ENTRY)[0]
    assert negation & 63 == 7
    mutations = {"missing_negation": (0x80042B20, negation ^ 1),
                 "wrong_basis_destination": (0x80042B58, 0xE63A0004),
                 "wrong_translation_component": (0x80042B9C, 0xC6400004),
                 "wrong_companion_slot": (0x80042B00, 0xC7AC0014),
                 "wrong_third_parameter": (0x80042AD4, 0x8E040004)}
    rejected = {}
    for name, (at, word) in mutations.items():
        code = bytearray(retail)
        assert struct.unpack_from(">I", code, at - ENTRY)[0] != word
        struct.pack_into(">I", code, at - ENTRY, word)
        for seed in range(32):
            memory = fixture(seed)
            want, calls = oracle(memory, seed)
            got, actual_calls = execute(bytes(code), memory, seed)
            if got != want or calls != actual_calls:
                rejected[name] = seed
                break
        assert name in rejected, ("accepted negative control", name)
    with tempfile.TemporaryDirectory(prefix="offroad-basis-host-") as tmp:
        subprocess.run(["gcc", "-O2", "-DOFFROAD_HOST_TEST", "-I", str(ROOT / "include"),
                        "-c", str(source), "-o", str(Path(tmp) / "candidate.o")], check=True)
    assert source.read_bytes() == source_bytes, "source changed during validation"
    assert Path(__file__).read_bytes() == test_bytes, "test changed during validation"
    assert (directory / "candidate.full.bin").read_bytes() == candidate, "candidate changed during validation"
    report = {"cases": args.cases, "callbacks": args.cases * 3, "mismatches": 0,
              "negative_controls_rejected": rejected, "host_compile_passed": True,
              "indexed_bytes_match": True, "retail_bytes": END - ENTRY,
              "compiler_alignment_bytes": len(candidate) - len(retail),
              "candidate_bytes": len(candidate), "source_sha256": hashlib.sha256(source_bytes).hexdigest(),
              "candidate_sha256": hashlib.sha256(candidate).hexdigest(),
              "test_sha256": hashlib.sha256(test_bytes).hexdigest(), "rom_sha256": hashlib.sha256(rom).hexdigest(),
              "scope": "Finite independent lookup pairs, disjoint buffers, callback mutation and ABI. Lookup is mocked; not its angle encoding/trigonometry, NaNs, aliasing or hardware timing. Host compile only."}
    args.report.parent.mkdir(parents=True, exist_ok=True)
    args.report.write_text(json.dumps(report, indent=2) + "\n")
    print(f"basis builder: {args.cases} ROM/C/oracle cases, {args.cases * 3} callbacks passed")


if __name__ == "__main__":
    main()
