#!/usr/bin/env python3
"""Differentially test the texture preload initializer against retail MIPS."""
import argparse
import ctypes
import hashlib
import json
import random
import struct
import subprocess
import tempfile
from pathlib import Path

from unicorn import Uc, UC_ARCH_MIPS, UC_MODE_BIG_ENDIAN, UC_MODE_MIPS32, UC_HOOK_CODE
from unicorn import mips_const as r
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "scripts"))
from c_modules import function_source, resolve_includes  # functions merged into modules


ROOT = Path(__file__).resolve().parent.parent
ENTRY = 0x800175C0
SIZE = 0x19C
STOP = 0x80700000
STACK = 0x807FF000
SELECTORS = 0x8006D13C
DESCRIPTORS = 0x8006D0E0
METADATA = 0x8006D114
SECONDARY = 0x80096348
PRIMARY = 0x80103B74
PRELOAD = 0x80101B30
COLOR0 = 0x8012C170
COLOR1 = 0x800971CC
COLOR2 = 0x80102328
SKIP_LOADER = 0x8004DFE8
LOAD_DESCRIPTOR = 0x80040DE8
FLAGS = 0x80087258
SCALE = 0x80094B60


def put_u32(memory, address, value):
    memory[address] = struct.pack(">I", value & 0xFFFFFFFF)


def get_u32(memory, address):
    return struct.unpack(">I", memory[address])[0]


def get_u8(memory, address):
    word = get_u32(memory, address & ~3)
    return (word >> (24 - (address & 3) * 8)) & 0xFF


def put_u8(memory, address, value):
    aligned = address & ~3
    shift = 24 - (address & 3) * 8
    word = get_u32(memory, aligned)
    put_u32(memory, aligned, (word & ~(0xFF << shift)) | ((value & 0xFF) << shift))


def fixture(index, selector, seed):
    memory = {}
    rng = random.Random(seed)
    for address in range(SELECTORS, SELECTORS + 13 * 4, 4):
        put_u32(memory, address, 0xFFFFFFFF)
        put_u32(memory, DESCRIPTORS + address - SELECTORS, 0x81230000 + address - SELECTORS)
    for address in range(METADATA, METADATA + 40, 4):
        put_u32(memory, address, rng.getrandbits(32))
    for address in range(PRELOAD - 0x40, PRELOAD + 0x400, 4):
        put_u32(memory, address, rng.getrandbits(32))
    for address in (PRIMARY, COLOR0, COLOR1, COLOR2, SECONDARY, SCALE):
        put_u32(memory, address, 0xDEADBEEF)
    put_u32(memory, FLAGS + index * 4, rng.getrandbits(32))
    put_u32(memory, SELECTORS + index * 4, selector)
    return memory


def expected(memory, index, selector, primary):
    result = dict(memory)
    put_u32(result, PRIMARY, primary)
    for address, offset in zip((COLOR0, COLOR1, COLOR2), range(3)):
        put_u8(result, address, get_u8(result, METADATA + index * 3 + offset))
    put_u32(result, SECONDARY, primary + 0x40)
    for record in range(8):
        base = PRELOAD + record * 0x3C
        put_u32(result, base + 0x00, 0x100)
        put_u32(result, base + 0x04, primary + (0x20 if record & 1 else 0))
        put_u32(result, base + 0x28, 0)
        put_u32(result, base + 0x2C, 0xFF)
        put_u32(result, base + 0x30, 0xAEFF if record & 1 else 0xFFFF)
        put_u32(result, base + 0x34, 0xAE00 if record & 1 else 0xFF00)
    put_u32(result, PRELOAD + 0x1E0, get_u32(memory, FLAGS + index * 4) | 0x1000)
    put_u32(result, PRELOAD + 0x1E4, primary)
    put_u32(result, SCALE, 0x3C01AC1D)
    return result


def execute(code, memory, index, selector, primary):
    mu = Uc(UC_ARCH_MIPS, UC_MODE_MIPS32 | UC_MODE_BIG_ENDIAN)
    mu.mem_map(0, 0x800000)
    mu.mem_write(ENTRY & 0x1FFFFFFF, code)
    for address, value in memory.items():
        mu.mem_write(address & 0x1FFFFFFF, value)
    mu.reg_write(r.UC_MIPS_REG_SP, STACK)
    mu.reg_write(r.UC_MIPS_REG_RA, STOP)
    mu.reg_write(r.UC_MIPS_REG_A0, index)
    saved = {getattr(r, f"UC_MIPS_REG_{name}"): 0x13570000 + name
             for name in (*range(16, 24), 30)}
    for register, value in saved.items():
        mu.reg_write(register, value)
    calls = []

    def clobber_callers(uc):
        for number in (*range(2, 16), 24, 25):
            uc.reg_write(getattr(r, f"UC_MIPS_REG_{number}"), 0xCA110000 + number)

    def hook(uc, address, _size, _data):
        virtual = address | 0x80000000
        if virtual == SKIP_LOADER:
            calls.append(("skip", uc.reg_read(r.UC_MIPS_REG_A0), uc.reg_read(r.UC_MIPS_REG_A1)))
            clobber_callers(uc)
            uc.reg_write(r.UC_MIPS_REG_PC, uc.reg_read(r.UC_MIPS_REG_RA))
        elif virtual == LOAD_DESCRIPTOR:
            calls.append(("load", uc.reg_read(r.UC_MIPS_REG_A0), uc.reg_read(r.UC_MIPS_REG_A1)))
            uc.mem_write(uc.reg_read(r.UC_MIPS_REG_A1) & 0x1FFFFFFF,
                         struct.pack(">I", primary + 0x40))
            clobber_callers(uc)
            uc.reg_write(r.UC_MIPS_REG_V0, primary)
            uc.reg_write(r.UC_MIPS_REG_PC, uc.reg_read(r.UC_MIPS_REG_RA))

    mu.hook_add(UC_HOOK_CODE, hook)
    mu.emu_start(ENTRY, STOP, timeout=3000000, count=10000)
    assert mu.reg_read(r.UC_MIPS_REG_PC) == STOP, (hex(mu.reg_read(r.UC_MIPS_REG_PC)), calls)
    assert mu.reg_read(r.UC_MIPS_REG_SP) == STACK
    assert all(mu.reg_read(register) == value for register, value in saved.items())
    expected_calls = [] if selector == 0xFFFFFFFF else [("skip", selector, 0)]
    expected_calls.append(("load", get_u32(memory, DESCRIPTORS + index * 4), SECONDARY))
    assert calls == expected_calls, (calls, expected_calls)
    return {address: bytes(mu.mem_read(address & 0x1FFFFFFF, 4)) for address in memory}


def test_host(source):
    # Include the actual source so fixture globals use its record/triplet types.
    harness = '''
#include "SOURCE_PATH"
u32 D_8006D13C[13], D_8006D0E0[13], D_80087258[13];
PreloadTriplet D_8006D114[13];
PreloadRecord D_80101B30[9];
u32 D_80096348, D_80103B74;
u8 D_8012C170, D_800971CC, D_80102328;
float D_80094B60;
u32 test_primary, call_words[6], call_count;
void func_8004DFE8(int index, int override) {
    call_words[call_count++] = 0;
    call_words[call_count++] = index;
    call_words[call_count++] = override;
}
u32 func_80040DE8(const void *descriptor, u32 *secondary) {
    call_words[call_count++] = 1;
    call_words[call_count++] = (u32)(unsigned long)descriptor;
    call_words[call_count++] = secondary == &D_80096348;
    *secondary = test_primary + 0x40;
    return test_primary;
}
'''.replace("SOURCE_PATH", source.as_posix())
    with tempfile.TemporaryDirectory(prefix="offroad-preload-host-") as tmp:
        fixture_source = Path(tmp) / "fixture.c"
        library_path = Path(tmp) / "fixture.so"
        fixture_source.write_text(harness)
        subprocess.run(["gcc", "-shared", "-fPIC", "-O2", "-DOFFROAD_HOST_TEST",
                        "-I", str(ROOT / "include"), str(fixture_source),
                        "-o", str(library_path)], check=True)
        library = ctypes.CDLL(str(library_path))
        native = library.func_800175C0
        native.argtypes = [ctypes.c_int]
        native.restype = None
        blocks = []
        for address, count in ((SELECTORS, 13), (DESCRIPTORS, 13), (FLAGS, 13),
                               (PRELOAD, 9 * 15), (SECONDARY, 1), (PRIMARY, 1), (SCALE, 1)):
            blocks.append((address, 4, (ctypes.c_uint32 * count).in_dll(library, f"D_{address:08X}")))
        for address, count in ((METADATA, 39), (COLOR0, 1), (COLOR1, 1), (COLOR2, 1)):
            blocks.append((address, 1, (ctypes.c_uint8 * count).in_dll(library, f"D_{address:08X}")))
        primary_value = ctypes.c_uint32.in_dll(library, "test_primary")
        call_count = ctypes.c_uint32.in_dll(library, "call_count")
        call_words = (ctypes.c_uint32 * 6).in_dll(library, "call_words")

        def value(memory, address, width):
            word = memory.get(address & ~3, bytes(4))
            return int.from_bytes(word, "big") if width == 4 else word[address & 3]

        cases = 0
        for index in range(13):
            for selector in (0xFFFFFFFF, 0, 0x12345678):
                for seed in range(8):
                    primary = 0x80200000 + index * 0x40 + seed * 0x100 + (selector & 0x3C)
                    memory = fixture(index, selector, seed)
                    want = expected(memory, index, selector, primary)
                    for address, width, block in blocks:
                        for i in range(len(block)):
                            block[i] = value(memory, address + i * width, width)
                    primary_value.value = primary
                    call_count.value = 0
                    native(index)
                    calls = [] if selector == 0xFFFFFFFF else [0, selector, 0]
                    calls += [1, get_u32(memory, DESCRIPTORS + index * 4), 1]
                    assert call_count.value == len(calls) and list(call_words)[:len(calls)] == calls
                    for address, width, block in blocks:
                        for i, got in enumerate(block):
                            at = address + i * width
                            assert got == value(want, at, width), ("host", index, selector, seed, hex(at))
                    cases += 1
    return cases


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--candidates", type=Path, default=ROOT / "build/asm-differ")
    parser.add_argument("--report", type=Path, required=True)
    args = parser.parse_args()
    args.report.unlink(missing_ok=True)
    source = function_source("func_800175C0")
    directory = args.candidates / "func_800175C0"
    assert source.read_bytes() == (directory / "source.c").read_bytes(), "stale source"
    candidate = (directory / "candidate.full.bin").read_bytes()
    rom = (ROOT / "baseroms/offroad.us.z64").read_bytes()
    start = ENTRY - 0x80000000 + 0xC00
    retail = rom[start:start + SIZE]
    assert len(retail) == SIZE and candidate
    assert candidate[:SIZE] == retail, "active preload initializer no longer matches"
    assert len(candidate) - SIZE < 16 and not any(candidate[SIZE:]), "unexpected code tail"
    cases = 0
    for index in range(13):
        for selector in (0xFFFFFFFF, 0, 0x12345678):
            for seed in range(8):
                primary = 0x80200000 + index * 0x40 + seed * 0x100 + (selector & 0x3C)
                memory = fixture(index, selector, seed)
                want = expected(memory, index, selector, primary)
                for name, code in (("ROM", retail), ("C", candidate)):
                    got = execute(code, memory, index, selector, primary)
                    mismatches = [hex(address) for address in memory if got[address] != want[address]]
                    assert not mismatches, (name, index, hex(selector), seed, mismatches[:8])
                cases += 1
    # Prove the expanded oracle rejects errors hidden by the old prefix test.
    memory = fixture(0, 0xFFFFFFFF, 0)
    primary = 0x80200000
    want = expected(memory, 0, 0xFFFFFFFF, primary)
    negative_controls = {
        "seven_records": (0x800176F4, bytes.fromhex("29020007")),
        "wrong_odd_field": (0x80017610, bytes.fromhex("3410aefe")),
        "missing_final_scale": (0x80017740, bytes(4)),
    }
    for name, (address, instruction) in negative_controls.items():
        mutant = bytearray(retail)
        mutant[address - ENTRY:address - ENTRY + 4] = instruction
        got = execute(bytes(mutant), memory, 0, 0xFFFFFFFF, primary)
        assert got != want, ("oracle accepted negative control", name)
    host_cases = test_host(source)
    report = {
        "cases": cases,
        "mismatches": 0,
        "retail_bytes": SIZE,
        "exact_bytes_match": True,
        "host_cases": host_cases,
        "records_per_case": 8,
        "caller_saved_registers_clobbered": True,
        "source": str(source.relative_to(ROOT)),
        "negative_controls_rejected": list(negative_controls),
        "source_sha256": hashlib.sha256(source.read_bytes()).hexdigest(),
        "candidate_sha256": hashlib.sha256(candidate).hexdigest(),
        "rom_sha256": hashlib.sha256(rom).hexdigest(),
        "scope": "Complete eight-record initializer through 8001775C, including final state and ABI; external loader contracts stubbed, no DMA or RDP execution.",
    }
    args.report.parent.mkdir(parents=True, exist_ok=True)
    args.report.write_text(json.dumps(report, indent=2) + "\n")
    print(f"preload initializer: {cases} ROM/C/oracle cases passed")
    print(f"host preload initializer: {host_cases} C/oracle cases passed")


if __name__ == "__main__":
    main()
