#!/usr/bin/env python3
"""Check scalar phase interpolation and the real paired-lookup/matrix pipeline."""
import argparse
import hashlib
import json
import random
import struct
import subprocess
import tempfile
from pathlib import Path

from unicorn import Uc, UC_ARCH_MIPS, UC_MODE_MIPS32, UC_MODE_BIG_ENDIAN, UC_HOOK_CODE
from unicorn import mips_const as r
import test_basis_builder_mips as basis
import test_phase_lookup_mips as phase

ROOT = Path(__file__).resolve().parent.parent
SCALAR, PAIRED, BUILDER = 0x800422D8, 0x8004239C, 0x80042A80
ENDS = {SCALAR: PAIRED, PAIRED: 0x80042540, BUILDER: 0x80042BD8}
PIPELINE_TABLE = 0x80500004


def unpack_bits(word):
    return struct.unpack(">f", struct.pack(">I", word))[0]


def scalar_oracle(word, table):
    _, magnitude, direction = phase.indices(word)
    return (phase.oracle(word, table, phase.OUTPUT)[0], 0xA5A5A5A5,
            [("read", phase.POINTER, 4), ("read", phase.TABLE + 4 * magnitude, 4),
             ("read", phase.TABLE + 4 * (magnitude + direction), 4)])


class Pipeline:
    def __init__(self, code):
        self.mu = Uc(UC_ARCH_MIPS, UC_MODE_MIPS32 | UC_MODE_BIG_ENDIAN)
        self.mu.mem_map(0, 0x800000)
        for address, body in code.items():
            self.mu.mem_write(address & 0x1FFFFFFF, body)
        self.mu.mem_write(phase.POINTER & 0x1FFFFFFF, struct.pack(">I", PIPELINE_TABLE))
        self.calls, self.slots = [], []
        def observe(mu, address, size, data):
            slot = mu.reg_read(r.UC_MIPS_REG_A1)
            assert basis.SP - 96 <= slot <= basis.SP - 4 and slot % 4 == 0
            self.slots.append(slot)
            self.calls.append((mu.reg_read(r.UC_MIPS_REG_A0), slot - self.slots[0]))
        # Observation only: JALs and the callee's instructions are untouched.
        self.mu.hook_add(UC_HOOK_CODE, observe, begin=PAIRED, end=PAIRED)

    def execute(self, memory, table_bytes):
        mu = self.mu
        mu.mem_write((PIPELINE_TABLE - 4) & 0x1FFFFFFF, table_bytes)
        for address, value in memory.items():
            mu.mem_write(address & 0x1FFFFFFF, value)
        mu.reg_write(r.UC_MIPS_REG_CP0_STATUS, 1 << 29)
        mu.reg_write(r.UC_MIPS_REG_FCSR, 0)
        for register, value in ((r.UC_MIPS_REG_SP, basis.SP), (r.UC_MIPS_REG_RA, basis.STOP),
                                (r.UC_MIPS_REG_A0, basis.PARAMETERS),
                                (r.UC_MIPS_REG_A1, basis.POSITION), (r.UC_MIPS_REG_A2, basis.OUTPUT)):
            mu.reg_write(register, value)
        saved = {getattr(r, f"UC_MIPS_REG_{i}"): 0x15260000 + i for i in (*range(16, 24), 28, 30)}
        saved.update({getattr(r, f"UC_MIPS_REG_F{i}"): 0x3F123400 + i for i in range(20, 32)})
        for register, value in saved.items():
            mu.reg_write(register, value)
        self.calls.clear()
        self.slots.clear()
        mu.emu_start(BUILDER, basis.STOP, timeout=1000000, count=2000)
        assert mu.reg_read(r.UC_MIPS_REG_PC) == basis.STOP, "execution limit"
        assert mu.reg_read(r.UC_MIPS_REG_SP) == basis.SP, "stack restoration"
        assert all(mu.reg_read(k) == v for k, v in saved.items()), "callee-saved registers"
        assert bytes(mu.mem_read((PIPELINE_TABLE - 4) & 0x1FFFFFFF, len(table_bytes))) == table_bytes
        assert bytes(mu.mem_read(phase.POINTER & 0x1FFFFFFF, 4)) == struct.pack(">I", PIPELINE_TABLE)
        snapshot = {at: bytes(mu.mem_read(at & 0x1FFFFFFF, 4)) for at in memory}
        return snapshot, list(self.calls)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--cases", type=int, default=4096)
    parser.add_argument("--matrix-cases", type=int, default=1024)
    parser.add_argument("--report", type=Path, default=Path("/tmp/offroad-orientation-pipeline.json"))
    args = parser.parse_args()
    if args.cases < 352 or args.matrix_cases < 352:
        parser.error("both case counts must be at least 352")
    args.report.unlink(missing_ok=True)
    rom = (ROOT / "baseroms/offroad.us.z64").read_bytes()
    offset = lambda address: address - 0x80000000 + 0xC00
    snapshots = {Path(__file__): Path(__file__).read_bytes()}
    for module in (phase, basis):
        path = Path(module.__file__)
        snapshots[path] = path.read_bytes()
    retail, compiled, artifacts = {}, {}, {}
    for start, end in ENDS.items():
        name = f"func_{start:08X}"
        directory = ROOT / "build/asm-differ" / name
        metadata = json.loads((directory / "metadata.json").read_text())
        source = ROOT / metadata["source"]
        snapshots[source] = source.read_bytes()
        snapshots[directory / "candidate.full.bin"] = (directory / "candidate.full.bin").read_bytes()
        assert snapshots[source] == (directory / "source.c").read_bytes(), (name, "stale candidate")
        assert hashlib.sha256(snapshots[source]).hexdigest() == metadata["source_sha256"]
        retail[start] = rom[offset(start):offset(end)]
        full = snapshots[directory / "candidate.full.bin"]
        assert full[:end - start] == retail[start], (name, "full body must match")
        extra = len(full) - (end - start)
        assert 0 <= extra <= 15 and not any(full[end - start:]), (name, "unexpected alignment")
        # External compiler alignment must not overwrite the adjacent routine.
        compiled[start] = full[:end - start]
        artifacts[name] = {"source": str(source.relative_to(ROOT)),
                           "source_sha256": hashlib.sha256(snapshots[source]).hexdigest(),
                           "body_sha256": hashlib.sha256(compiled[start]).hexdigest(),
                           "body_bytes": end - start, "external_alignment_bytes": extra}
    table_address = struct.unpack_from(">I", rom, offset(phase.POINTER))[0]
    assert table_address == 0x8006EE54
    real = rom[offset(table_address - 4):offset(table_address + 4 * 16385)]
    tables = [struct.unpack(">16386f", real),
              tuple(phase.f32(((i * 37) % 8192 - 4096) / 4096) for i in range(16386))]
    packed = [real, struct.pack(">16386f", *tables[1])]
    scalar_runners = [("ROM", phase.Runner(retail[SCALAR], entry=SCALAR)),
                      ("C", phase.Runner(compiled[SCALAR], entry=SCALAR))]
    paired_runner = phase.Runner(compiled[PAIRED])
    quadrants = [0] * 4
    for word, _, kind in phase.fixtures(args.cases):
        want = scalar_oracle(word, tables[kind])
        for label, runner in scalar_runners:
            assert runner.execute(word, packed[kind], phase.OUTPUT) == want, (label, hex(word), kind)
        assert paired_runner.execute(word, packed[kind], phase.OUTPUT)[0] == want[0], ("paired return", hex(word))
        quadrants[word >> 30] += 1
    pipelines = [("ROM", Pipeline(retail)), ("C", Pipeline(compiled))]
    def matrix_case(seed, word, kind):
        memory = basis.fixture(seed)
        rng = random.Random(seed ^ 0x422D8)
        words = (word, (word + 0x40000000) & 0xFFFFFFFF, rng.getrandbits(32))
        for i, value in enumerate(words):
            basis.puti(memory, basis.PARAMETERS + i * 4, value)
        lookup = lambda value: tuple(unpack_bits(x) for x in phase.oracle(value, tables[kind], phase.OUTPUT)[:2])
        # Seed zero disables the mocked-callback mutation scenario; these calls
        # execute the real lookup and cannot rewrite the input buffers.
        return memory, basis.oracle(memory, 0, lookup=lookup)
    for seed, (word, _, kind) in enumerate(phase.fixtures(args.matrix_cases)):
        memory, want = matrix_case(seed, word, kind)
        for label, runner in pipelines:
            assert runner.execute(memory, packed[kind]) == want, (label, "matrix", seed, hex(word), kind)
    mutations = {
        "scalar_fraction_mask": (SCALAR, 0x800422D8, 0x3C020000),
        "scalar_index_shift": (SCALAR, 0x80042314, 0x00022403),
        "scalar_neighbor": (SCALAR, 0x80042380, 0xC4A00004),
        "scalar_negative_sign": (SCALAR, 0x80042358, 0x46020000),
        "matrix_companion_component": (PAIRED, 0x80042518, 0x46020000),
        "matrix_return_component": (PAIRED, 0x80042524, 0xC4E00004),
        "matrix_third_phase": (BUILDER, 0x80042AD4, 0x8E040004),
    }
    rejected = {}
    for name, (start, address, instruction) in mutations.items():
        code = bytearray(retail[start])
        assert struct.unpack_from(">I", code, address - start)[0] != instruction
        struct.pack_into(">I", code, address - start, instruction)
        runner = phase.Runner(bytes(code), entry=SCALAR) if start == SCALAR else Pipeline({**retail, start: bytes(code)})
        for seed, (word, _, kind) in enumerate(phase.fixtures(352)):
            if start == SCALAR:
                got = runner.execute(word, packed[kind], phase.OUTPUT)
                want = scalar_oracle(word, tables[kind])
            else:
                memory, want = matrix_case(seed, word, kind)
                got = runner.execute(memory, packed[kind])
            if got != want:
                rejected[name] = seed
                break
        assert name in rejected, ("accepted negative control", name)
    with tempfile.TemporaryDirectory(prefix="offroad-scalar-host-") as tmp:
        source = ROOT / artifacts[f"func_{SCALAR:08X}"]["source"]
        subprocess.run(["gcc", "-O2", "-DOFFROAD_HOST_TEST", "-I", str(ROOT / "include"),
                        "-c", str(source), "-o", str(Path(tmp) / "scalar.o")], check=True)
    for path, original in snapshots.items():
        assert path.read_bytes() == original, ("artifact changed during test", str(path))
    report = {"scalar_cases": args.cases, "scalar_quadrants": quadrants,
              "paired_return_agreements": args.cases, "matrix_cases": args.matrix_cases,
              "lookup_calls_per_implementation": args.matrix_cases * 3, "mismatches": 0,
              "negative_controls_rejected": rejected, "scalar_host_compile_passed": True,
              "artifacts": artifacts, "rom_sha256": hashlib.sha256(rom).hexdigest(),
              "test_sha256": hashlib.sha256(snapshots[Path(__file__)]).hexdigest(),
              "scope": "Scalar ROM/C/float32 oracle and paired-return agreement, ordered leaf memory accesses and no stores; real builder-to-lookup calls, matrix bits, input/output guards, table immutability and ABI. Real and synthetic finite tables; no mocked calls. Disjoint pipeline buffers, host compile only, no NaNs or hardware timing."}
    args.report.parent.mkdir(parents=True, exist_ok=True)
    args.report.write_text(json.dumps(report, indent=2) + "\n")
    print(f"orientation: {args.cases} scalar cases and paired returns, {args.matrix_cases} real-call matrix cases, {len(rejected)} negative controls passed")


if __name__ == "__main__":
    main()
