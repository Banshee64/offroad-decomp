#!/usr/bin/env python3
"""Validate the full 8004239C paired phase lookup, including its edge samples."""
import argparse
import hashlib
import json
import math
import random
import struct
import subprocess
import tempfile
from pathlib import Path

from unicorn import Uc, UC_ARCH_MIPS, UC_MODE_MIPS32, UC_MODE_BIG_ENDIAN
from unicorn import UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE
from unicorn import mips_const as r
from test_transform_pipeline_mips import f32

ROOT = Path(__file__).resolve().parent.parent
ENTRY, END, POINTER = 0x8004239C, 0x80042540, 0x8007F668
TABLE, OUTPUT, STOP, SP = 0x80300004, 0x80400000, 0x80700000, 0x807FF000
SCALE = struct.unpack(">f", bytes.fromhex("37000040"))[0]


def bits(value):
    return struct.unpack(">I", struct.pack(">f", value))[0]


def indices(phase):
    high = (phase >> 16) & 0x7FFF
    index = high - 0x8000 if high & 0x4000 else high
    magnitude = abs(index)
    direction = -1 if index < 0 else 1
    return index, magnitude, direction


def oracle(phase, table, output):
    index, magnitude, direction = indices(phase)
    reverse = 0x3FFF - magnitude
    fraction = f32((phase & 0x1FFFF) * SCALE)
    sample = lambda i: table[i + 1]  # Include the real -1 and 16384 samples.
    negative = bool(phase & 0x80000000)
    def interpolate(base, adjacent, negate):
        if negate:
            return f32(f32(f32(base - adjacent) * fraction) - base)
        return f32(base + f32(f32(adjacent - base) * fraction))
    companion = interpolate(sample(reverse), sample(reverse - direction), negative ^ (index < 0))
    base = sample(magnitude)
    # Retail reads the return's base before the output store, its neighbor after.
    adjacent_address = TABLE + 4 * (magnitude + direction)
    adjacent = companion if output == adjacent_address else sample(magnitude + direction)
    result = interpolate(base, adjacent, negative)
    accesses = [("read", POINTER, 4), ("read", POINTER, 4),
                ("read", TABLE + 4 * reverse, 4),
                ("read", TABLE + 4 * (reverse - direction), 4),
                ("read", TABLE + 4 * magnitude, 4),
                ("write", output, 4, bits(companion)),
                ("read", adjacent_address, 4)]
    return bits(result), bits(companion), accesses


class Runner:
    def __init__(self, code, entry=ENTRY):
        self.entry = entry
        self.mu = Uc(UC_ARCH_MIPS, UC_MODE_MIPS32 | UC_MODE_BIG_ENDIAN)
        self.mu.mem_map(0, 0x800000)
        self.mu.mem_write(entry & 0x1FFFFFFF, code)
        self.mu.mem_write(POINTER & 0x1FFFFFFF, struct.pack(">I", TABLE))
        self.accesses = []
        def read(mu, access, address, size, value, data):
            self.accesses.append(("read", address | 0x80000000, size))
        def write(mu, access, address, size, value, data):
            self.accesses.append(("write", address | 0x80000000, size, value))
        self.mu.hook_add(UC_HOOK_MEM_READ, read)
        self.mu.hook_add(UC_HOOK_MEM_WRITE, write)

    def execute(self, phase, table_bytes, output):
        mu = self.mu
        mu.mem_write((TABLE - 4) & 0x1FFFFFFF, table_bytes)
        mu.mem_write((OUTPUT - 16) & 0x1FFFFFFF, bytes([0xA5]) * 36)
        mu.reg_write(r.UC_MIPS_REG_CP0_STATUS, 1 << 29)
        mu.reg_write(r.UC_MIPS_REG_FCSR, 0)
        for register, value in ((r.UC_MIPS_REG_A0, phase), (r.UC_MIPS_REG_A1, output),
                                (r.UC_MIPS_REG_RA, STOP), (r.UC_MIPS_REG_SP, SP)):
            mu.reg_write(register, value)
        saved = {getattr(r, f"UC_MIPS_REG_{i}"): 0x13570000 + i for i in (*range(16, 24), 28, 30)}
        saved.update({getattr(r, f"UC_MIPS_REG_F{i}"): 0x3F123400 + i for i in range(20, 32)})
        for register, value in saved.items():
            mu.reg_write(register, value)
        self.accesses.clear()
        mu.emu_start(self.entry, STOP, timeout=1000000, count=1000)
        assert mu.reg_read(r.UC_MIPS_REG_PC) == STOP, "execution limit"
        assert mu.reg_read(r.UC_MIPS_REG_SP) == SP, "stack restoration"
        assert all(mu.reg_read(k) == v for k, v in saved.items()), "callee-saved register corruption"
        companion = struct.unpack(">I", mu.mem_read(output & 0x1FFFFFFF, 4))[0]
        return mu.reg_read(r.UC_MIPS_REG_F0), companion, list(self.accesses)


def fixtures(count):
    # Sample either side of quadrant boundaries and the overlapping bit 16.
    boundaries = [((quadrant << 30) + delta) & 0xFFFFFFFF
                  for quadrant in range(4)
                  for delta in (-0x20000, -0x10001, -0x10000, -1, 0, 1,
                                0xFFFF, 0x10000, 0x10001, 0x1FFFF, 0x20000)]
    rng = random.Random(0x4239C)
    for number in range(count):
        phase = boundaries[number // 8] if number < len(boundaries) * 8 else rng.getrandbits(32)
        _, magnitude, direction = indices(phase)
        reverse = 0x3FFF - magnitude
        choices = (OUTPUT, TABLE + magnitude * 4, TABLE + (magnitude + direction) * 4,
                   TABLE + reverse * 4)
        yield phase, choices[(number // 2) % len(choices)], number % 2


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--cases", type=int, default=4096)
    parser.add_argument("--report", type=Path, default=Path("/tmp/offroad-phase-lookup.json"))
    args = parser.parse_args()
    if args.cases < 352:
        parser.error("--cases must be at least 352 for all boundary/table/alias combinations")
    args.report.unlink(missing_ok=True)
    directory = ROOT / "build/asm-differ/func_8004239C"
    metadata = json.loads((directory / "metadata.json").read_text())
    source = ROOT / metadata["source"]
    source_bytes, test_bytes = source.read_bytes(), Path(__file__).read_bytes()
    assert source_bytes == (directory / "source.c").read_bytes(), "stale candidate"
    assert hashlib.sha256(source_bytes).hexdigest() == metadata["source_sha256"]
    candidate = (directory / "candidate.full.bin").read_bytes()
    rom = (ROOT / "baseroms/offroad.us.z64").read_bytes()
    rom_offset = lambda address: address - 0x80000000 + 0xC00
    retail = rom[rom_offset(ENTRY):rom_offset(END)]
    assert candidate[:len(retail)] == retail, "lookup must match its complete retail body"
    assert candidate[len(retail):] in (b"", bytes(12)), "unexpected compiler tail"
    table_address = struct.unpack_from(">I", rom, rom_offset(POINTER))[0]
    assert table_address == 0x8006EE54
    table_bytes = rom[rom_offset(table_address - 4):rom_offset(table_address + 4 * 16385)]
    tables = [struct.unpack(">16386f", table_bytes),
              tuple(f32(((i * 37) % 8192 - 4096) / 4096) for i in range(16386))]
    packed_tables = [table_bytes, struct.pack(">16386f", *tables[1])]
    assert tables[0][0] == -tables[0][2] and tables[0][-1] == 1.0
    sine_error = max(abs(value - math.sin(i * math.pi / (2 * 16383)))
                     for i, value in enumerate(tables[0][1:-1]))
    assert sine_error < 3e-8, sine_error
    runners = [("ROM", Runner(retail)), ("C", Runner(candidate))]
    quadrants, aliases = [0] * 4, 0
    for phase, output, table_kind in fixtures(args.cases):
        want = oracle(phase, tables[table_kind], output)
        for label, runner in runners:
            got = runner.execute(phase, packed_tables[table_kind], output)
            assert got == want, (label, hex(phase), hex(output), table_kind, got, want)
        quadrants[phase >> 30] += 1
        aliases += output != OUTPUT
    mutations = {
        "wrong_fraction_mask": (0x8004239C, 0x3C020000),
        "wrong_index_shift": (0x800423D8, 0x00022403),
        "wrong_interpolation_scale": (0x800423C8, 0x34210000),
        "wrong_companion_neighbor": (0x80042408, 0xC4C00004),
        "wrong_return_neighbor": (0x80042524, 0xC4E00004),
        "wrong_companion_sign": (0x80042518, 0x46020000),
    }
    rejected = {}
    for name, (address, word) in mutations.items():
        code = bytearray(retail)
        assert struct.unpack_from(">I", code, address - ENTRY)[0] != word
        struct.pack_into(">I", code, address - ENTRY, word)
        runner = Runner(bytes(code))
        for phase, output, kind in fixtures(352):
            if runner.execute(phase, packed_tables[kind], output) != oracle(phase, tables[kind], output):
                rejected[name] = hex(phase)
                break
        assert name in rejected, ("accepted negative control", name)
    with tempfile.TemporaryDirectory(prefix="offroad-phase-host-") as tmp:
        subprocess.run(["gcc", "-O2", "-DOFFROAD_HOST_TEST", "-I", str(ROOT / "include"),
                        "-c", str(source), "-o", str(Path(tmp) / "candidate.o")], check=True)
    assert source.read_bytes() == source_bytes, "source changed during validation"
    assert Path(__file__).read_bytes() == test_bytes, "test changed during validation"
    assert (directory / "candidate.full.bin").read_bytes() == candidate, "candidate changed during validation"
    report = {"cases": args.cases, "mismatches": 0, "quadrant_cases": quadrants,
              "alias_cases": aliases, "negative_controls_rejected": rejected,
              "host_compile_passed": True, "retail_bytes": len(retail),
              "compiler_alignment_bytes": len(candidate) - len(retail),
              "table_ram": hex(table_address), "table_rom": hex(rom_offset(table_address)),
              "main_table_entries": 16384, "max_quarter_sine_error": sine_error,
              "source": str(source.relative_to(ROOT)),
              "source_sha256": hashlib.sha256(source_bytes).hexdigest(),
              "candidate_sha256": hashlib.sha256(candidate).hexdigest(),
              "test_sha256": hashlib.sha256(test_bytes).hexdigest(),
              "rom_sha256": hashlib.sha256(rom).hexdigest(),
              "scope": "Exact float32 outputs and ordered memory accesses; real and finite synthetic tables, quadrant boundaries, output/table aliasing, ABI. No mocked calls. Host compile only; not NaNs, hardware timing or proof of caller angle units."}
    args.report.parent.mkdir(parents=True, exist_ok=True)
    args.report.write_text(json.dumps(report, indent=2) + "\n")
    print(f"phase lookup: {args.cases} ROM/C/oracle cases, {aliases} alias cases, {len(rejected)} negative controls passed")


if __name__ == "__main__":
    main()
