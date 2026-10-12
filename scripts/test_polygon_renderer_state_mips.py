#!/usr/bin/env python3
"""Validate the conditional RDP state blocks around renderer face emission."""
import argparse
import hashlib
import json
import struct
from pathlib import Path

from unicorn import Uc, UC_ARCH_MIPS, UC_MODE_BIG_ENDIAN, UC_MODE_MIPS32
from unicorn import mips_const as r

ROOT = Path(__file__).resolve().parent.parent
STACK, DISPLAY = 0x807FF000, 0x80304000
CURSOR = 0x80103894
COLOR_HIGH, COLOR_MID_HIGH, COLOR_MID_LOW = 0x8012C170, 0x800971CC, 0x80102328
BLOCKS = ((0x80014954, 0x800149F0, 0x00504240, False),
          (0x80014EC0, 0x80014F5C, 0x0F0A7008, True))


def put32(mu, address, value):
    mu.mem_write(address & 0x1FFFFFFF, struct.pack(">I", value & 0xFFFFFFFF))


def get32(mu, address):
    return struct.unpack(">I", mu.mem_read(address & 0x1FFFFFFF, 4))[0]


def run(code, entry, end, mode, final_alpha, high, mid_high, mid_low, alpha):
    mu = Uc(UC_ARCH_MIPS, UC_MODE_MIPS32 | UC_MODE_BIG_ENDIAN)
    mu.mem_map(0, 0x800000)
    mu.mem_write(entry & 0x1FFFFFFF, code)
    initial = bytes([0xA5]) * 40
    mu.mem_write(DISPLAY & 0x1FFFFFFF, initial)
    put32(mu, CURSOR, DISPLAY)
    mu.mem_write(COLOR_HIGH & 0x1FFFFFFF, bytes([high]))
    mu.mem_write(COLOR_MID_HIGH & 0x1FFFFFFF, bytes([mid_high]))
    mu.mem_write(COLOR_MID_LOW & 0x1FFFFFFF, bytes([mid_low]))
    mu.reg_write(r.UC_MIPS_REG_CP0_STATUS, 1 << 29)
    mu.reg_write(r.UC_MIPS_REG_SP, STACK)
    mu.mem_write((STACK + 0x44) & 0x1FFFFFFF, struct.pack(">I", alpha))
    mu.emu_start(entry, end, timeout=1000000, count=1000)
    # Unicorn may report the last executed store rather than the exclusive stop.
    assert mu.reg_read(r.UC_MIPS_REG_PC) in (end - 4, end), (
        f"state block did not reach its boundary: {mu.reg_read(r.UC_MIPS_REG_PC):08X}")
    output = bytes(mu.mem_read(DISPLAY & 0x1FFFFFFF, len(initial)))
    if alpha == 0xFF:
        assert output == initial and get32(mu, CURSOR) == DISPLAY
        return
    expected = bytearray(initial)
    words = (0xE7000000, 0, 0xFA00FFFF,
             (high << 24) | (mid_high << 16) | (mid_low << 8) |
             (0xFF if final_alpha else alpha), 0xB900031D, mode)
    expected[:24] = struct.pack(">" + "I" * len(words), *words)
    assert output == bytes(expected), (f"{entry:08X}", alpha,
                                       [f"{word:08X}" for word in struct.unpack(">10I", output)],
                                       [f"{word:08X}" for word in struct.unpack(">10I", expected)])
    assert get32(mu, CURSOR) == DISPLAY + 24


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--report", type=Path, required=True)
    args = parser.parse_args()
    rom = (ROOT / "baseroms/offroad.us.z64").read_bytes()
    cases = [(0, 0, 0, 0), (0x12, 0x34, 0x56, 1), (0xFF, 0x80, 0x7F, 0x7E),
             (0xA5, 0x5A, 0x3C, 0xFE), (1, 2, 3, 0xFF)]
    checked = 0
    negative_control_detected = True
    for entry, end, mode, final_alpha in BLOCKS:
        offset = entry - 0x80000000 + 0xC00
        code = rom[offset:offset + end - entry]
        for case in cases:
            run(code, entry, end, mode, final_alpha, *case)
            checked += 1
        corrupt = code.replace(bytes.fromhex("3c02e700"), bytes.fromhex("00000000"), 1)
        assert corrupt != code
        try:
            run(corrupt, entry, end, mode, final_alpha, 0x12, 0x34, 0x56, 0x78)
            negative_control_detected = False
        except AssertionError:
            pass
    assert negative_control_detected, "negative control was not detected"
    report = {
        "blocks": [{"entry": f"{entry:08X}", "end": f"{end:08X}", "bytes": end - entry}
                   for entry, end, _, _ in BLOCKS],
        "cases": checked,
        "negative_control_detected": negative_control_detected,
        "rom_sha256": hashlib.sha256(rom).hexdigest(),
        "test_sha256": hashlib.sha256(Path(__file__).read_bytes()).hexdigest(),
        "scope": "Conditional pre/post-face state commands, display cursor, global color bytes, and final-alpha override. Excludes surrounding owner stack and face loop.",
    }
    args.report.parent.mkdir(parents=True, exist_ok=True)
    args.report.write_text(json.dumps(report, indent=2) + "\n")
    print(f"polygon renderer state blocks: {checked} retail/oracle cases passed")


if __name__ == "__main__":
    main()
