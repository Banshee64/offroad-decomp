#!/usr/bin/env python3
"""Check the packed-corner leaf against retail, including aliased buffers."""
import hashlib
import json
import random
import struct
from pathlib import Path

from unicorn import Uc, UC_ARCH_MIPS, UC_MODE_MIPS32, UC_MODE_BIG_ENDIAN, UC_HOOK_MEM_WRITE
from unicorn import mips_const as r

ROOT = Path(__file__).resolve().parent.parent
ENTRY, END, STOP, SP = 0x800436F8, 0x80043784, 0x80700000, 0x807FF000
INPUT, OUTPUT = 0x80300000, 0x80301000
MASK = 0xFFFFFFFF


def fixture(seed, displacement):
    rng = random.Random(seed)
    output = OUTPUT if displacement is None else INPUT + displacement
    memory = {at: rng.getrandbits(32) for base in (INPUT, output)
              for at in range(base - 16, base + 96, 4)}
    memory.update({0x80103A5C: rng.getrandbits(32),
                   0x800963B0: rng.getrandbits(32), 0x8010600C: output})
    return memory, output, rng.getrandbits(32), rng.getrandbits(32)


def oracle(memory, output, field4, field38):
    result, writes = dict(memory), []

    def store(offset, value):
        value &= MASK
        result[output + offset] = value
        writes.append((output + offset, 4, value))

    base = ((result[0x80103A5C] << 8) |
            ((result[0x800963B0] + result[INPUT + 0x38]) & MASK)) & MASK
    store(0x28, base)
    store(0x2C, base + result[INPUT + 0x3C])
    store(0x30, base + ((result[INPUT + 0x40] << 8) | result[INPUT + 0x3C]))
    # Retail reads height before writing the command, significant under aliasing.
    height = result[INPUT + 0x40]
    store(0, 0x4900)
    store(0x34, base + (height << 8))
    store(4, field4 + (result[INPUT + 0x44] << 1))
    store(0x38, field38 + (result[INPUT + 0x48] << 8))
    return result, writes


def execute(code, memory, field4, field38):
    mu = Uc(UC_ARCH_MIPS, UC_MODE_MIPS32 | UC_MODE_BIG_ENDIAN)
    mu.mem_map(0, 0x800000)
    mu.mem_write(ENTRY & 0x1FFFFFFF, code)
    for at, value in memory.items():
        mu.mem_write(at & 0x1FFFFFFF, struct.pack(">I", value))
    saved = {getattr(r, f"UC_MIPS_REG_{i}"): 0x12160000 + i
             for i in (*range(16, 24), 28, 30)}
    saved.update({r.UC_MIPS_REG_SP: SP, r.UC_MIPS_REG_RA: STOP})
    for register, value in saved.items():
        mu.reg_write(register, value)
    mu.reg_write(r.UC_MIPS_REG_A0, INPUT)
    mu.reg_write(r.UC_MIPS_REG_A1, field4)
    mu.reg_write(r.UC_MIPS_REG_A2, field38)
    writes = []
    mu.hook_add(UC_HOOK_MEM_WRITE, lambda uc, access, at, size, value, data:
                writes.append((at | 0x80000000, size, value & MASK)))
    mu.emu_start(ENTRY, STOP, timeout=1000000, count=1000)
    assert mu.reg_read(r.UC_MIPS_REG_PC) == STOP
    assert all(mu.reg_read(register) == value for register, value in saved.items())
    result = {at: struct.unpack(">I", mu.mem_read(at & 0x1FFFFFFF, 4))[0] for at in memory}
    return result, writes


def main():
    directory = ROOT / "build/asm-differ/func_800436F8"
    metadata = json.loads((directory / "metadata.json").read_text())
    source = ROOT / metadata["source"]
    assert source.read_bytes() == (directory / "source.c").read_bytes(), "stale candidate"
    candidate = (directory / "candidate.full.bin").read_bytes()
    rom = (ROOT / "baseroms/offroad.us.z64").read_bytes()
    retail = rom[ENTRY - 0x80000000 + 0xC00:END - 0x80000000 + 0xC00]
    assert candidate[:len(retail)] == retail
    assert candidate[len(retail):] in (b"", bytes(4), bytes(8), bytes(12))
    cases = 0
    for displacement in (None, *range(-64, 81, 4)):
        for seed in range(32):
            memory, output, a1, a2 = fixture(seed, displacement)
            want = oracle(memory, output, a1, a2)
            for label, code in (("ROM", retail), ("C", candidate)):
                assert execute(code, memory, a1, a2) == want, (label, seed, displacement)
            cases += 1
    mutation = bytearray(retail)
    # Replace the command constant with a different packet command.
    struct.pack_into(">I", mutation, 0x8004374C - ENTRY, 0x24034901)
    memory, output, a1, a2 = fixture(0, None)
    assert execute(bytes(mutation), memory, a1, a2) != oracle(memory, output, a1, a2)
    report = {"cases": cases, "mismatches": 0, "ordered_writes_checked": True,
              "overlap_displacements": list(range(-64, 81, 4)),
              "negative_control_rejected": True, "matched_bytes": len(retail),
              "source_sha256": hashlib.sha256(source.read_bytes()).hexdigest(),
              "rom_sha256": hashlib.sha256(rom).hexdigest()}
    path = Path("/tmp/offroad-corner-packet.json")
    path.write_text(json.dumps(report, indent=2) + "\n")
    print(f"corner packet: {cases} ROM/C/oracle cases passed; report {path}")


if __name__ == "__main__":
    main()
