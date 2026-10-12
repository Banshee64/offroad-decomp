#!/usr/bin/env python3
"""Integration-test the polygon renderer face loop with retail MIPS control flow."""
import argparse
import hashlib
import json
import struct
from pathlib import Path

from unicorn import (Uc, UC_ARCH_MIPS, UC_MODE_BIG_ENDIAN, UC_MODE_MIPS32,
                     UC_HOOK_CODE, UC_HOOK_MEM_INVALID)
from unicorn import mips_const as r

ROOT = Path(__file__).resolve().parent.parent
ENTRY, END = 0x800149F0, 0x80014EC0
BOUNDS, WINDING, TEXTURE = 0x80014F90, 0x80015084, 0x80016FC8
STACK, CONTEXT, DESCRIPTORS, SOURCE, DISPLAY = (0x807FF000, 0x80300000,
                                                  0x80301000, 0x80304000, 0x80308000)
CURSOR = 0x80103894
TRAMPOLINE = 0x806FF000


def put32(mu, address, value):
    mu.mem_write(address & 0x1FFFFFFF, struct.pack(">I", value & 0xFFFFFFFF))


def get32(mu, address):
    return struct.unpack(">I", mu.mem_read(address & 0x1FFFFFFF, 4))[0]


def put16(buffer, offset, value):
    buffer[offset:offset + 2] = struct.pack(">H", value & 0xFFFF)


def descriptor(active=True, triangle=False, selector=0):
    data = bytearray(24)
    data[0] = selector
    if active:
        data[2] |= 1
    data[1] = 2
    data[4:12] = bytes((16, 32, 48, 64, 80, 96, 112, 128))
    data[14:16] = bytes((0, 3))
    # Logical renderer order is +18,+16,+22,+20, and values are divided by 3.
    values = (3, 6, 9, 3 if triangle else 12)
    for offset, value in zip((18, 16, 22, 20), values):
        put16(data, offset, value * 3)
    return data


def run(code, descriptors, bounds_results, winding_results):
    mu = Uc(UC_ARCH_MIPS, UC_MODE_MIPS32 | UC_MODE_BIG_ENDIAN)
    mu.mem_map(0, 0x800000)
    mu.mem_write(ENTRY & 0x1FFFFFFF, code)
    mu.mem_write(TRAMPOLINE & 0x1FFFFFFF, bytes.fromhex("03e00008 00000000"))
    blob = b"".join(bytes(item) for item in descriptors)
    mu.mem_write(DESCRIPTORS & 0x1FFFFFFF, blob)
    initial = bytes([0xA5]) * 512
    mu.mem_write(DISPLAY & 0x1FFFFFFF, initial)
    put32(mu, CURSOR, DISPLAY)
    put32(mu, CONTEXT + 0x48, 0x80302000)
    put32(mu, CONTEXT + 0x4C, 0x80303000)
    put32(mu, CONTEXT + 0x50, 0x80306000)
    for index in range(256):
        put32(mu, 0x80302000 + index * 4, index * 16)
    put32(mu, CONTEXT + 0x28, len(descriptors) - 1)
    put32(mu, CONTEXT + 0x2C, DESCRIPTORS)
    mu.reg_write(r.UC_MIPS_REG_CP0_STATUS, 1 << 29)
    mu.reg_write(r.UC_MIPS_REG_SP, STACK)
    put32(mu, STACK + 0x2C, CONTEXT)
    put32(mu, STACK + 0x34, CONTEXT)
    put32(mu, STACK + 0x3C, SOURCE)
    put32(mu, STACK + 0x44, 0xFF)
    assert get32(mu, STACK + 0x2C) == CONTEXT
    calls = {"bounds": 0, "winding": 0, "texture": 0}
    trace = []

    def hook(uc, address, size, data):
        trace.append(address)
        if len(trace) > 24:
            trace.pop(0)
        if address not in (BOUNDS, WINDING, TEXTURE):
            return
        name = {BOUNDS: "bounds", WINDING: "winding", TEXTURE: "texture"}[address]
        calls[name] += 1
        if address == BOUNDS:
            result = bounds_results[calls[name] - 1]
        elif address == WINDING:
            result = winding_results[calls[name] - 1]
        else:
            result = 1
        uc.reg_write(r.UC_MIPS_REG_V0, result)
        uc.reg_write(r.UC_MIPS_REG_PC, TRAMPOLINE)

    mu.hook_add(UC_HOOK_CODE, hook)
    invalid = []
    mu.hook_add(UC_HOOK_MEM_INVALID,
                lambda uc, access, address, size, value, data: invalid.append(
                    (uc.reg_read(r.UC_MIPS_REG_PC), address)) or False)
    try:
        mu.emu_start(ENTRY, END, timeout=3000000, count=30000)
    except Exception as error:
        raise AssertionError(f"face-loop emulation failed at {mu.reg_read(r.UC_MIPS_REG_PC):08X}, t6={mu.reg_read(r.UC_MIPS_REG_14):08X}, {invalid}, {calls}, {[hex(x) for x in trace]}") from error
    assert mu.reg_read(r.UC_MIPS_REG_PC) in (END - 4, END), "face loop did not complete"
    return bytes(mu.mem_read(DISPLAY & 0x1FFFFFFF, len(initial))), get32(mu, CURSOR), calls


def command_words(data, count):
    return list(struct.unpack(">" + "I" * count, data[:count * 4]))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--report", type=Path, required=True)
    args = parser.parse_args()
    rom = (ROOT / "baseroms/offroad.us.z64").read_bytes()
    offset = ENTRY - 0x80000000 + 0xC00
    code = rom[offset:offset + END - ENTRY]
    # Inactive, bounds-rejected, winding-rejected, accepted triangle, accepted quad.
    faces = [descriptor(False), descriptor(), descriptor(), descriptor(triangle=True), descriptor()]
    output, cursor, calls = run(code, faces, [1, 0, 0, 0], [1, 0, 0])
    assert calls == {"bounds": 4, "winding": 3, "texture": 2}
    assert cursor == DISPLAY + 72  # three B214 + BF, then four B214 + B100
    words = command_words(output, 18)
    assert [words[index] >> 16 for index in (0, 2, 4, 8, 10, 12, 14)] == [0xB214] * 7
    assert words[6] == 0xBF000000 and (words[16] & 0xFF000000) == 0xB1000000
    assert output[72:] == bytes([0xA5]) * (len(output) - 72)
    # Nonzero selector uses the alternate UV path but still emits an accepted triangle.
    output, cursor, calls = run(code, [descriptor(triangle=True, selector=0x6C)], [0], [0])
    assert calls == {"bounds": 1, "winding": 1, "texture": 1}
    assert cursor == DISPLAY + 32 and command_words(output, 8)[6] == 0xBF000000
    corrupt = code.replace(bytes.fromhex("30420100"), bytes.fromhex("00000000"), 1)
    assert corrupt != code
    try:
        run(corrupt, [descriptor(False)], [], [])
        detected = False
    except (AssertionError, IndexError):
        detected = True
    assert detected, "negative control was not detected"
    report = {
        "entry": f"{ENTRY:08X}", "end": f"{END:08X}", "bytes": END - ENTRY,
        "cases": 2, "negative_control_detected": detected,
        "rom_sha256": hashlib.sha256(rom).hexdigest(),
        "test_sha256": hashlib.sha256(Path(__file__).read_bytes()).hexdigest(),
        "scope": "Retail descriptor-loop active gating, predicate order, UV branch choice, descriptor progression, RDP vertex/primitive writes, and cursor. Predicate and texture-builder internals are call-boundary doubles.",
    }
    args.report.parent.mkdir(parents=True, exist_ok=True)
    args.report.write_text(json.dumps(report, indent=2) + "\n")
    print("polygon face loop: 2 retail integration scenarios passed")


if __name__ == "__main__":
    main()
