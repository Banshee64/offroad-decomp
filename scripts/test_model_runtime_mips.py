#!/usr/bin/env python3
"""Execute the retail model initializer and freshly compiled C on identical RAM.

Requires the local ROM, KMC toolchain, asm-differ and Unicorn. No asset bytes
are embedded in this test or its metadata-only report.
"""
import hashlib
import json
import random
import struct
import subprocess
import sys
from pathlib import Path

from unicorn import Uc, UC_ARCH_MIPS, UC_MODE_MIPS32, UC_MODE_BIG_ENDIAN
from unicorn import mips_const as r

from validate_vehicle_asset_layout import MODEL_DESCRIPTORS, read_assets, find_descriptor

ROOT = Path(__file__).resolve().parent.parent
import sys
sys.path.insert(0, str(ROOT / "scripts"))
from c_modules import function_source, resolve_includes  # functions merged into modules
ENTRY, SIZE = 0x80044598, 388
RESET, RESET_SIZE = 0x8004471C, 164
OBJECT, TEMPLATE, AUX = 0x80300010, 0x80301000, 0x80302000
HEAD, LATEST = 0x8007F838, 0x8012C334
STOP, STACK = 0x80700000, 0x807FF000
TEMPLATE_FIELDS = (0x14, 0x54, 0x48, 0x60, 0x6C, 0x70, 0x88, 0x9C,
                   0x78, 0x7C, 0xB0, 0xC4, 0x80, 0x94, 0xA8, 0xBC, 0xD0)
ZERO_FIELDS = (0, 4, 8, 12, 0x10, 0x18, 0x1C, 0x30, 0x34, 0x38,
               0x3C, 0x40, 0x44, 0x58, 0x64, 0x68, 0x74, 0x8C, 0xA0,
               0xB4, 0xC8, 0xD4, 0xD8, 0xDC, 0xE0, 0xE4, 0xE8)
HEIGHT_FIELDS = ((0x84, 0x90, 0x98, 0xA4), (0xAC, 0xB8, 0xC0, 0xCC))


def word(value):
    return struct.pack(">I", value & 0xFFFFFFFF)


def execute(code, memory, template, entry=ENTRY):
    mu = Uc(UC_ARCH_MIPS, UC_MODE_MIPS32 | UC_MODE_BIG_ENDIAN)
    mu.mem_map(0, 0x800000)
    mu.mem_write(entry & 0x1FFFFFFF, code)
    for address, data in memory.items():
        mu.mem_write(address & 0x1FFFFFFF, bytes(data))
    mu.reg_write(r.UC_MIPS_REG_CP0_STATUS, 1 << 29)
    mu.reg_write(r.UC_MIPS_REG_SP, STACK)
    mu.reg_write(r.UC_MIPS_REG_RA, STOP)
    mu.reg_write(r.UC_MIPS_REG_A0, template)
    saved = {getattr(r, f"UC_MIPS_REG_{i}"): 0x12340000 + i
             for i in (*range(16, 24), 28, 30)}
    saved.update({getattr(r, f"UC_MIPS_REG_F{i}"): 0x3F000000 + i
                  for i in range(20, 32, 2)})
    for register, value in saved.items():
        mu.reg_write(register, value)
    mu.emu_start(entry, STOP, timeout=1000000, count=1000)
    assert mu.reg_read(r.UC_MIPS_REG_PC) == STOP, "execution limit"
    assert mu.reg_read(r.UC_MIPS_REG_SP) == STACK
    assert all(mu.reg_read(reg) == value for reg, value in saved.items())
    if entry == ENTRY:
        assert mu.reg_read(r.UC_MIPS_REG_V0) == OBJECT
    return {address: bytes(mu.mem_read(address & 0x1FFFFFFF, len(data)))
            for address, data in memory.items()}


def expected(memory, template_words=None):
    result = dict(memory)
    object_data = bytearray(memory[OBJECT - 16])
    if template_words is not None:
        result[HEAD] = bytes(object_data[16:20])
        result[LATEST] = word(OBJECT)
        for index, offset in enumerate(TEMPLATE_FIELDS):
            object_data[16 + offset:20 + offset] = word(template_words[index])
        zero_fields = ZERO_FIELDS
        object_data[16 + 0x5C:20 + 0x5C] = word(255)
        auxiliary = template_words[3]
    else:
        zero_fields = set(ZERO_FIELDS) - {0, 0x18, 0x1C}
        flags = struct.unpack_from(">I", object_data, 16 + 0x14)[0]
        object_data[16 + 0x14:20 + 0x14] = word(flags & ~0x20000000)
        auxiliary = struct.unpack_from(">I", object_data, 16 + 0x60)[0]
    for offset in zero_fields:
        object_data[16 + offset:20 + offset] = word(0)
    # Read the auxiliary source at each of the two retail load points. This
    # also covers an auxiliary pointer into the partially initialized object.
    for index, fields in enumerate(HEIGHT_FIELDS):
        result[OBJECT - 16] = bytes(object_data)
        address = auxiliary + index * 4
        source = next(data[address - base:address - base + 4]
                      for base, data in result.items()
                      if base <= address and address + 4 <= base + len(data))
        for offset in fields:
            object_data[16 + offset:20 + offset] = source
    result[OBJECT - 16] = bytes(object_data)
    return result


def check_case(rom_code, candidate, memory, template, label):
    descriptor = next(data[template - base:template - base + 68]
                      for base, data in memory.items()
                      if base <= template and template + 68 <= base + len(data))
    words = struct.unpack(">17I", descriptor)
    oracle = expected(memory, words)
    for name, code in (("ROM", rom_code), ("C", candidate)):
        actual = execute(code, memory, template)
        for address in memory:
            assert actual[address] == oracle[address], (label, name, hex(address))
    return {"case": label, "main_submesh": hex(words[1]),
            "auxiliary_submesh": hex(words[16]),
            "distinct_submeshes": words[1] != words[16]}


def main():
    for name in ("func_80044598", "func_8004471C"):
        subprocess.run([sys.executable, str(ROOT / "scripts/asm_diff.py"),
                        name, "--check"], cwd=ROOT, check=True)
    rom = (ROOT / "baseroms/offroad.us.z64").read_bytes()
    candidate = (ROOT / "build/asm-differ/func_80044598/current.bin").read_bytes()
    retail = rom[ENTRY - 0x80000000 + 0xC00:ENTRY - 0x80000000 + 0xC00 + SIZE]
    assert candidate == retail
    reset_c = (ROOT / "build/asm-differ/func_8004471C/current.bin").read_bytes()
    reset_rom = rom[RESET - 0x80000000 + 0xC00:RESET - 0x80000000 + 0xC00 + RESET_SIZE]
    assert reset_c == reset_rom
    rng = random.Random(0x44598)
    cases = []
    for seed in range(128):
        words = [rng.getrandbits(32) for _ in range(17)]
        words[3] = AUX if seed % 4 == 0 else OBJECT + (0x28, 0x84, 0xA4)[seed % 3]
        memory = {OBJECT - 16: rng.randbytes(0x10C), TEMPLATE: struct.pack(">17I", *words),
                  AUX: rng.randbytes(8), HEAD: word(OBJECT), LATEST: word(0x87654321)}
        # Include null and nonnull free-list successors; template remains valid.
        data = bytearray(memory[OBJECT - 16])
        data[16:20] = word(0 if seed % 2 else 0x80304000)
        memory[OBJECT - 16] = bytes(data)
        check_case(retail, candidate, memory, TEMPLATE, f"synthetic-{seed}")
        # Test resets of arbitrary objects, not just constructor outputs.
        data[16 + 0x60:20 + 0x60] = word(words[3])
        memory[OBJECT - 16] = bytes(data)
        oracle = expected(memory)
        for name, code in (("ROM", reset_rom), ("C", reset_c)):
            assert execute(code, memory, OBJECT, RESET) == oracle, ("reset", seed, name)
    assets = read_assets(rom)
    for asset_id, known in MODEL_DESCRIPTORS.items():
        asset = assets[asset_id]
        payload = rom[asset["rom_start"]:asset["rom_end"]]
        offset = find_descriptor(payload, asset, known)
        assert offset is not None
        template = asset["dram_dest"] + offset
        memory = {OBJECT - 16: rng.randbytes(0x10C), asset["dram_dest"]: payload,
                  HEAD: word(OBJECT), LATEST: word(0x87654321)}
        cases.append(check_case(retail, candidate, memory, template, f"asset-{asset_id:02X}"))
    report = {"rom_sha256": hashlib.sha256(rom).hexdigest(),
              "source_sha256": hashlib.sha256(
                  function_source("func_80044598").read_bytes()).hexdigest(),
              "reset_source_sha256": hashlib.sha256(
                  function_source("func_8004471C").read_bytes()).hexdigest(),
              "matched_bytes": SIZE + RESET_SIZE, "initializer_synthetic_cases": 128,
              "reset_synthetic_cases": 128, "asset_cases": cases,
              "scope": "Initializer/reset only; no claim of complete model export or game emulation"}
    path = ROOT / "notes/cmatch/model_runtime_validation.json"
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(json.dumps(report, indent=2) + "\n")
    print(f"model runtime: 256 synthetic + {len(cases)} ROM asset cases passed; {path}")


if __name__ == "__main__":
    main()
