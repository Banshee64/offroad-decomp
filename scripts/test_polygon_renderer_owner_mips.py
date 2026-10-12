#!/usr/bin/env python3
"""Execute the full retail polygon-renderer owner with verified call-boundary doubles."""
import argparse
import hashlib
import json
import struct
from pathlib import Path

from unicorn import (Uc, UC_ARCH_MIPS, UC_MODE_BIG_ENDIAN, UC_MODE_MIPS32,
                     UC_HOOK_CODE)
from unicorn import mips_const as r

ROOT = Path(__file__).resolve().parent.parent
ENTRY, END, STOP = 0x80014820, 0x80014F90, 0x80700000
BOUNDS, WINDING, TEXTURE, TRAMPOLINE = 0x80014F90, 0x80015084, 0x80016FC8, 0x806FF000
STACK, CONTEXT, BATCH, DESCRIPTOR = 0x807FF000, 0x80300000, 0x80301000, 0x80302000
SOURCE, VERTICES, DISPLAY, TABLE = 0x80304000, 0x80306000, 0x80308000, 0x8030A000
VERTEX_CURSOR, DISPLAY_CURSOR = 0x800971C4, 0x80103894
ALPHA, COLOR_HIGH, COLOR_MID_HIGH, COLOR_MID_LOW = 0x800D5500, 0x8012C170, 0x800971CC, 0x80102328


def put32(mu, address, value):
    mu.mem_write(address & 0x1FFFFFFF, struct.pack(">I", value & 0xFFFFFFFF))


def get32(mu, address):
    return struct.unpack(">I", mu.mem_read(address & 0x1FFFFFFF, 4))[0]


def put16(data, offset, value):
    data[offset:offset + 2] = struct.pack(">H", value & 0xFFFF)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--report", type=Path, required=True)
    args = parser.parse_args()
    rom = (ROOT / "baseroms/offroad.us.z64").read_bytes()
    offset = ENTRY - 0x80000000 + 0xC00
    code = rom[offset:offset + END - ENTRY]
    mu = Uc(UC_ARCH_MIPS, UC_MODE_MIPS32 | UC_MODE_BIG_ENDIAN)
    mu.mem_map(0, 0x800000)
    mu.mem_write(ENTRY & 0x1FFFFFFF, code)
    mu.mem_write(TRAMPOLINE & 0x1FFFFFFF, bytes.fromhex("03e00008 00000000"))
    descriptor = bytearray(24)
    descriptor[2] = 1
    descriptor[1] = 2
    descriptor[4:12] = bytes((16, 32, 48, 64, 80, 96, 112, 128))
    descriptor[14:16] = bytes((0, 3))
    for field, value in zip((18, 16, 22, 20), (0, 3, 6, 0)):
        put16(descriptor, field, value * 3)
    mu.mem_write(DESCRIPTOR & 0x1FFFFFFF, bytes(descriptor))
    source_words = []
    for index in range(4):
        source_words += [index + 1, index + 11, index + 21, 0, 0, 0]
    mu.mem_write(SOURCE & 0x1FFFFFFF, struct.pack(">" + "I" * len(source_words), *source_words))
    mu.mem_write(VERTICES & 0x1FFFFFFF, bytes([0xA5]) * 128)
    mu.mem_write(DISPLAY & 0x1FFFFFFF, bytes([0xA5]) * 160)
    put32(mu, BATCH + 0x1C, 3)
    put32(mu, BATCH + 0x28, 0)
    put32(mu, BATCH + 0x2C, DESCRIPTOR)
    put32(mu, CONTEXT + 0x48, TABLE)
    put32(mu, CONTEXT + 0x4C, TABLE + 0x400)
    put32(mu, CONTEXT + 0x50, TABLE + 0x800)
    for index in range(256):
        put32(mu, TABLE + index * 4, index * 16)
    put32(mu, VERTEX_CURSOR, VERTICES)
    put32(mu, DISPLAY_CURSOR, DISPLAY)
    for address, value in ((ALPHA, 0x6D), (COLOR_HIGH, 0x12),
                           (COLOR_MID_HIGH, 0x34), (COLOR_MID_LOW, 0x56)):
        mu.mem_write(address & 0x1FFFFFFF, bytes([value]))
    mu.reg_write(r.UC_MIPS_REG_CP0_STATUS, 1 << 29)
    mu.reg_write(r.UC_MIPS_REG_SP, STACK)
    mu.reg_write(r.UC_MIPS_REG_RA, STOP)
    mu.reg_write(r.UC_MIPS_REG_A0, CONTEXT)
    mu.reg_write(r.UC_MIPS_REG_A1, BATCH)
    mu.reg_write(r.UC_MIPS_REG_A2, SOURCE)
    saved = {getattr(r, f"UC_MIPS_REG_{index}"): 0x13570000 + index
             for index in (*range(16, 24), 30)}
    for register, value in saved.items():
        mu.reg_write(register, value)
    calls = {"bounds": 0, "winding": 0, "texture": 0}

    def hook(uc, address, size, data):
        if address not in (BOUNDS, WINDING, TEXTURE):
            return
        name = {BOUNDS: "bounds", WINDING: "winding", TEXTURE: "texture"}[address]
        calls[name] += 1
        uc.reg_write(r.UC_MIPS_REG_V0, 0 if address != TEXTURE else 1)
        uc.reg_write(r.UC_MIPS_REG_PC, TRAMPOLINE)

    mu.hook_add(UC_HOOK_CODE, hook)
    mu.emu_start(ENTRY, STOP, timeout=3000000, count=50000)
    assert mu.reg_read(r.UC_MIPS_REG_PC) == STOP
    assert mu.reg_read(r.UC_MIPS_REG_SP) == STACK
    assert all(mu.reg_read(register) == value for register, value in saved.items())
    assert calls == {"bounds": 1, "winding": 1, "texture": 1}
    assert get32(mu, VERTEX_CURSOR) == VERTICES + 64
    assert get32(mu, DISPLAY_CURSOR) == DISPLAY + 88
    vertex = bytes(mu.mem_read(VERTICES & 0x1FFFFFFF, 64))
    for index in range(4):
        x, y, z = struct.unpack(">hhh", vertex[index * 16:index * 16 + 6])
        assert (x, y, z) == (index + 1, index + 11, index + 21)
        assert vertex[index * 16 + 15] == 0x6D
    words = struct.unpack(">22I", mu.mem_read(DISPLAY & 0x1FFFFFFF, 88))
    assert words[:8] == (0x0400103F, VERTICES, 0xE7000000, 0, 0xFA00FFFF,
                          0x1234566D, 0xB900031D, 0x00504240)
    assert [words[index] >> 16 for index in (8, 10, 12)] == [0xB214] * 3
    assert words[14] == 0xBF000000
    assert words[16:] == (0xE7000000, 0, 0xFA00FFFF, 0x123456FF,
                           0xB900031D, 0x0F0A7008)
    report = {
        "entry": f"{ENTRY:08X}", "end": f"{END:08X}", "bytes": END - ENTRY,
        "cases": 1, "rom_sha256": hashlib.sha256(rom).hexdigest(),
        "test_sha256": hashlib.sha256(Path(__file__).read_bytes()).hexdigest(),
        "scope": "Full owner prologue/upload/state/one-face/cleanup, global cursors, display output, and callee-saved restoration. Bounds, winding, and texture functions are ABI call-boundary doubles; their internal behavior is covered separately.",
    }
    args.report.parent.mkdir(parents=True, exist_ok=True)
    args.report.write_text(json.dumps(report, indent=2) + "\n")
    print("polygon renderer owner: 1 retail end-to-end scenario passed")


if __name__ == "__main__":
    main()
