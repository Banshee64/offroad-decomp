#!/usr/bin/env python3
"""Exercise the exact indexed span of the small model-object allocator."""
import random
import struct
import subprocess
import sys
from pathlib import Path

from unicorn import Uc, UC_ARCH_MIPS, UC_MODE_MIPS32, UC_MODE_BIG_ENDIAN
from unicorn import mips_const as r

ROOT = Path(__file__).resolve().parent.parent
ENTRY, SIZE, STUB = 0x80044510, 128, 0x80044590
OBJECT, TEMPLATE, STOP, STACK = 0x80300000, 0x80301000, 0x80700000, 0x807FF000
FREE, LAST_ALLOCATED, LAST_TEMPLATE, FAILURES, LATEST = (
    0x8007F834, 0x80092950, 0x800D426C, 0x8007F9BC, 0x8012C334)
ZERO_FIELDS = (0, 4, 8, 12, 0x10, 0x58)


def word(value):
    return struct.pack(">I", value & 0xFFFFFFFF)


def execute(code, stub, memory):
    mu = Uc(UC_ARCH_MIPS, UC_MODE_MIPS32 | UC_MODE_BIG_ENDIAN)
    mu.mem_map(0, 0x800000)
    mu.mem_write(ENTRY & 0x1FFFFFFF, code)
    mu.mem_write(STUB & 0x1FFFFFFF, stub)
    for address, data in memory.items():
        mu.mem_write(address & 0x1FFFFFFF, bytes(data))
    mu.reg_write(r.UC_MIPS_REG_A0, TEMPLATE)
    mu.reg_write(r.UC_MIPS_REG_SP, STACK)
    mu.reg_write(r.UC_MIPS_REG_RA, STOP)
    mu.emu_start(ENTRY, STOP, timeout=1000000, count=1000)
    assert mu.reg_read(r.UC_MIPS_REG_PC) == STOP
    return mu.reg_read(r.UC_MIPS_REG_V0), {
        address: bytes(mu.mem_read(address & 0x1FFFFFFF, len(data)))
        for address, data in memory.items()}


def expected(memory, allocated):
    result = dict(memory)
    if not allocated:
        failures = struct.unpack(">I", result[FAILURES])[0]
        result[FAILURES] = word(failures + 1)
        return 0, result
    template = struct.unpack(">2I", result[TEMPLATE])
    object_data = bytearray(result[OBJECT])
    result[FREE] = object_data[:4]
    result[LAST_ALLOCATED] = word(OBJECT)
    result[LAST_TEMPLATE] = word(TEMPLATE)
    result[LATEST] = word(OBJECT)
    struct.pack_into(">I", object_data, 0x14, template[0])
    struct.pack_into(">I", object_data, 0x54, template[1])
    for offset in ZERO_FIELDS:
        struct.pack_into(">I", object_data, offset, 0)
    struct.pack_into(">I", object_data, 0x5C, 255)
    result[OBJECT] = bytes(object_data)
    return OBJECT, result


def main():
    subprocess.run([sys.executable, str(ROOT / "scripts/asm_diff.py"),
                    "func_80044510"], cwd=ROOT, check=True,
                   stdout=subprocess.DEVNULL)
    rom = (ROOT / "baseroms/offroad.us.z64").read_bytes()
    offset = ENTRY - 0x80000000 + 0xC00
    retail = rom[offset:offset + SIZE]
    stub = rom[offset + SIZE:offset + SIZE + 8]
    candidate = (ROOT / "build/asm-differ/func_80044510/candidate.full.bin").read_bytes()[:SIZE]
    assert candidate == retail, "the replacement wrapper consumes only the declared indexed span"
    rng = random.Random(0x44510)
    for index in range(128):
        allocated = bool(index % 2)
        memory = {
            OBJECT: rng.randbytes(0x60), TEMPLATE: struct.pack(">2I", rng.getrandbits(32), rng.getrandbits(32)),
            FREE: word(OBJECT if allocated else 0), LAST_ALLOCATED: word(rng.getrandbits(32)),
            LAST_TEMPLATE: word(rng.getrandbits(32)), FAILURES: word(rng.getrandbits(32)),
            LATEST: word(rng.getrandbits(32)),
        }
        target_result, oracle = expected(memory, allocated)
        for name, code in (("retail", retail), ("C", candidate)):
            result, actual = execute(code, stub, memory)
            assert result == target_result, (index, name, "return")
            assert actual == oracle, (index, name)
    print("small model allocator: 128 retail/C/oracle cases passed")


if __name__ == "__main__":
    main()
