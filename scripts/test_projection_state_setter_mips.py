#!/usr/bin/env python3
"""Validate the six-field projection-state setter against retail instructions."""
import hashlib
import json
import random
import struct
import subprocess
import tempfile
from pathlib import Path

from unicorn import Uc, UC_ARCH_MIPS, UC_MODE_MIPS32, UC_MODE_BIG_ENDIAN
from unicorn import mips_const as r

ROOT = Path(__file__).resolve().parent.parent
ENTRY, END, STOP, SP = 0x80043C08, 0x80043C48, 0x80700000, 0x807FF000
GLOBALS = (0x801038AC, 0x800969B4, 0x80090488, 0x8012C494, 0x80103A18, 0x8012C504)


def words(seed):
    rng = random.Random(seed)
    return [rng.getrandbits(32) for _ in range(6)]


def execute(code, values, initial):
    mu = Uc(UC_ARCH_MIPS, UC_MODE_MIPS32 | UC_MODE_BIG_ENDIAN)
    mu.mem_map(0, 0x800000)
    mu.mem_write(ENTRY & 0x1FFFFFFF, code)
    for address, value in zip(GLOBALS, initial):
        mu.mem_write(address & 0x1FFFFFFF, struct.pack(">I", value))
    mu.mem_write((SP + 0x10) & 0x1FFFFFFF, struct.pack(">II", values[4], values[5]))
    saved = {getattr(r, f"UC_MIPS_REG_{number}"): 0x1A200000 + number
             for number in (*range(16, 24), 28, 30)}
    saved.update({r.UC_MIPS_REG_SP: SP, r.UC_MIPS_REG_RA: STOP})
    for register, value in saved.items():
        mu.reg_write(register, value)
    for register, value in zip((r.UC_MIPS_REG_A0, r.UC_MIPS_REG_A1,
                                r.UC_MIPS_REG_A2, r.UC_MIPS_REG_A3), values):
        mu.reg_write(register, value)
    mu.emu_start(ENTRY, STOP, timeout=1000000, count=1000)
    assert mu.reg_read(r.UC_MIPS_REG_PC) == STOP
    assert all(mu.reg_read(register) == value for register, value in saved.items())
    return [struct.unpack(">I", mu.mem_read(address & 0x1FFFFFFF, 4))[0]
            for address in GLOBALS]


def main():
    directory = ROOT / "build/asm-differ/func_80043C08"
    metadata = json.loads((directory / "metadata.json").read_text())
    source = ROOT / metadata["source"]
    assert source.read_bytes() == (directory / "source.c").read_bytes(), "stale candidate"
    candidate = (directory / "candidate.full.bin").read_bytes()
    rom = (ROOT / "baseroms/offroad.us.z64").read_bytes()
    retail = rom[ENTRY - 0x80000000 + 0xC00:END - 0x80000000 + 0xC00]
    assert candidate == retail, "candidate must exactly match retail"
    for seed in range(1024):
        values, initial = words(seed), words(seed + 10000)
        for label, code in (("ROM", retail), ("C", candidate)):
            assert execute(code, values, initial) == values, (label, seed)
    mutation = bytearray(retail)
    # Redirect the first store from the X global to its adjacent word.
    struct.pack_into(">I", mutation, 0xC, 0xAC2438B0)
    assert execute(bytes(mutation), words(0), words(10000)) != words(0)
    with tempfile.TemporaryDirectory(prefix="offroad-projection-state-host-") as temp:
        subprocess.run(["gcc", "-O2", "-DOFFROAD_HOST_TEST", "-I", str(ROOT / "include"),
                        "-fsyntax-only", str(source)], cwd=temp, check=True)
    report = {"cases": 1024, "mismatches": 0, "stack_arguments_checked": 2,
              "callee_saved_registers_checked": True, "negative_control_rejected": True,
              "matched_bytes": len(retail),
              "source_sha256": hashlib.sha256(source.read_bytes()).hexdigest(),
              "rom_sha256": hashlib.sha256(rom).hexdigest()}
    path = Path("/tmp/offroad-projection-state-setter.json")
    path.write_text(json.dumps(report, indent=2) + "\n")
    print(f"projection state setter: {report['cases']} ROM/C cases passed; report {path}")


if __name__ == "__main__":
    main()
