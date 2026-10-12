#!/usr/bin/env python3
"""Validate the 80014820 vertex-upload prefix against retail MIPS behavior."""
import argparse
import hashlib
import json
import random
import struct
from pathlib import Path

from unicorn import Uc, UC_ARCH_MIPS, UC_MODE_BIG_ENDIAN, UC_MODE_MIPS32
from unicorn import mips_const as r

ROOT = Path(__file__).resolve().parent.parent
ENTRY, END = 0x80014820, 0x80014954
STACK = 0x807FF000
SOURCE, OUTPUT, DISPLAY, DESCRIPTOR = 0x80300000, 0x80302000, 0x80304000, 0x80306000
ALPHA, VERTEX_CURSOR, DISPLAY_CURSOR = 0x800D5500, 0x800971C4, 0x80103894


def put32(mu, address, value):
    mu.mem_write(address & 0x1FFFFFFF, struct.pack(">I", value & 0xFFFFFFFF))


def get32(mu, address):
    return struct.unpack(">I", mu.mem_read(address & 0x1FFFFFFF, 4))[0]


def expected(source, output, display, last, alpha):
    """Independent model of the prefix; last is constrained to the caller domain >= -1."""
    vertices = bytearray(output)
    commands = bytearray(display)
    remaining, start, vertex_offset, display_offset = last + 1, 0, 0, 0
    while remaining > 0:
        count = min(remaining, 32)
        for index in range(count):
            input_offset = (start + index) * 24
            output_offset = vertex_offset + index * 16
            vertices[output_offset:output_offset + 2] = source[input_offset + 2:input_offset + 4]
            vertices[output_offset + 2:output_offset + 4] = source[input_offset + 6:input_offset + 8]
            vertices[output_offset + 4:output_offset + 6] = source[input_offset + 10:input_offset + 12]
            vertices[output_offset + 8:output_offset + 12] = b"\0\0\0\0"
            vertices[output_offset + 15] = alpha
        word0 = (0x04000000 | (((start << 1) & 0xFF) << 16) |
                 (((count << 10) | (count * 16 - 1)) & 0xFFFF))
        commands[display_offset:display_offset + 8] = struct.pack(">II", word0, OUTPUT + vertex_offset)
        vertex_offset += count * 16
        display_offset += 8
        start += count
        remaining -= count
    return bytes(vertices), bytes(commands), OUTPUT + vertex_offset, DISPLAY + display_offset


def run(code, source, last, alpha):
    mu = Uc(UC_ARCH_MIPS, UC_MODE_MIPS32 | UC_MODE_BIG_ENDIAN)
    mu.mem_map(0, 0x800000)
    mu.mem_write(ENTRY & 0x1FFFFFFF, code)
    output = bytes([0xA5]) * (160 * 16)
    display = bytes([0xA5]) * (8 * 8)
    mu.mem_write(SOURCE & 0x1FFFFFFF, source)
    mu.mem_write(OUTPUT & 0x1FFFFFFF, output)
    mu.mem_write(DISPLAY & 0x1FFFFFFF, display)
    put32(mu, DESCRIPTOR + 0x1C, last)
    put32(mu, VERTEX_CURSOR, OUTPUT)
    put32(mu, DISPLAY_CURSOR, DISPLAY)
    mu.mem_write(ALPHA & 0x1FFFFFFF, bytes([alpha]))
    mu.reg_write(r.UC_MIPS_REG_CP0_STATUS, 1 << 29)
    mu.reg_write(r.UC_MIPS_REG_SP, STACK)
    mu.reg_write(r.UC_MIPS_REG_A0, 0x80307000)
    mu.reg_write(r.UC_MIPS_REG_A1, DESCRIPTOR)
    mu.reg_write(r.UC_MIPS_REG_A2, SOURCE)
    mu.emu_start(ENTRY, END, timeout=1000000, count=20000)
    assert mu.reg_read(r.UC_MIPS_REG_PC) == END, "prefix did not reach its boundary"
    return (bytes(mu.mem_read(OUTPUT & 0x1FFFFFFF, len(output))),
            bytes(mu.mem_read(DISPLAY & 0x1FFFFFFF, len(display))),
            get32(mu, VERTEX_CURSOR), get32(mu, DISPLAY_CURSOR))


def source_fixture(seed):
    rng = random.Random(seed)
    words = []
    for _ in range(160 * 6):
        words.append(rng.getrandbits(32))
    return struct.pack(">" + "I" * len(words), *words)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--report", type=Path, required=True)
    parser.add_argument("--random-cases", type=int, default=128)
    args = parser.parse_args()
    rom = (ROOT / "baseroms/offroad.us.z64").read_bytes()
    offset = ENTRY - 0x80000000 + 0xC00
    reference = rom[offset:offset + (END - ENTRY)]
    cases = [-1, 0, 1, 31, 32, 33, 63, 64, 65, 95, 96, 127, 128, 129]
    rng = random.Random(0x14820)
    cases += [rng.randrange(0, 160) for _ in range(args.random_cases)]
    for case_number, last in enumerate(cases):
        source = source_fixture(case_number)
        alpha = (case_number * 37 + 0x2D) & 0xFF
        observed = run(reference, source, last, alpha)
        want = expected(source, bytes([0xA5]) * (160 * 16), bytes([0xA5]) * (8 * 8), last, alpha)
        assert observed == want, (case_number, last)
    corrupt = bytes.fromhex("00001021 03e00008 00000000") + reference[12:]
    try:
        detected = run(corrupt, source_fixture(0), 1, 0x6D) != expected(
            source_fixture(0), bytes([0xA5]) * (160 * 16), bytes([0xA5]) * (8 * 8), 1, 0x6D)
    except Exception:
        detected = True
    assert detected, "negative control was not detected"
    report = {
        "entry": f"{ENTRY:08X}", "end": f"{END:08X}", "bytes": END - ENTRY,
        "cases": len(cases), "negative_control_detected": detected,
        "rom_sha256": hashlib.sha256(rom).hexdigest(),
        "test_sha256": hashlib.sha256(Path(__file__).read_bytes()).hexdigest(),
        "scope": "Retail prefix output vertices, G_VTX command words, global cursors, chunk boundaries, and untouched output fields. Caller domain is last >= -1; face emission begins at 80014954.",
    }
    args.report.parent.mkdir(parents=True, exist_ok=True)
    args.report.write_text(json.dumps(report, indent=2) + "\n")
    print(f"80014820 upload prefix: {len(cases)} retail/oracle cases passed")


if __name__ == "__main__":
    main()
