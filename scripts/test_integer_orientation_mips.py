#!/usr/bin/env python3
"""Check 800434E0 against retail and a float32 oracle with real phase lookups."""
import argparse
import hashlib
import json
import random
import struct
from pathlib import Path

from unicorn import Uc, UC_ARCH_MIPS, UC_MODE_MIPS32, UC_MODE_BIG_ENDIAN, UC_HOOK_CODE
from unicorn import mips_const as r
import test_phase_lookup_mips as phase

ROOT = Path(__file__).resolve().parent.parent
ENTRY, END = 0x800434E0, 0x800436F8
INPUT, OUTPUT, ANGLES = 0x80300000, 0x80301000, 0x80302000
TABLE, SP, STOP = 0x80500004, 0x807FF000, 0x80700000
offset = lambda address: address - 0x80000000 + 0xC00
pack = lambda value: struct.pack('>I', value & 0xFFFFFFFF)
unfloat = lambda value: struct.unpack('>f', pack(value))[0]


def fixture(seed):
    rng = random.Random(seed)
    memory = {}
    for base in (INPUT, OUTPUT, ANGLES):
        for at in range(base - 16, base + 28, 4):
            memory[at] = pack(rng.getrandbits(32))
    for i in range(3):
        memory[INPUT + 4 * i] = pack(rng.randint(-100000, 100000))
    boundaries = (0, 0xFFFFFFFF, 0x80000000, 0x40000000, 0x3FFFFFFF, 0x80008000)
    if seed % 8 < 6:
        for i in range(3):
            memory[ANGLES + 4 * i] = pack(boundaries[(seed + i) % 6])
    return memory, (OUTPUT, INPUT, INPUT + 4, INPUT - 4)[seed % 4]


def oracle(memory, destination, table):
    result = dict(memory)
    words = [struct.unpack('>I', memory[ANGLES + i * 4])[0] for i in range(3)]
    pairs = [tuple(unfloat(v) for v in phase.oracle(w, table, phase.OUTPUT)[:2]) for w in words]
    (a, p), (b, q), (c, t) = pairs
    mul = lambda x, y: phase.f32(x * y)
    add = lambda x, y: phase.f32(x + y)
    sub = lambda x, y: phase.f32(x - y)
    rows = ((add(mul(q, t), mul(mul(b, a), c)), sub(mul(q, c), mul(mul(b, a), t)), mul(b, p)),
            (-mul(p, c), mul(p, t), a),
            (sub(mul(mul(q, a), c), mul(b, t)), sub(-mul(b, c), mul(mul(q, a), t)), mul(q, p)))
    # Each retail output store precedes the next row's input loads, including aliases.
    for row, coefficients in enumerate(rows):
        vector = [phase.f32(struct.unpack('>i', result[INPUT + i * 4])[0]) for i in range(3)]
        value = add(add(add(mul(vector[0], coefficients[0]), mul(vector[1], coefficients[1])),
                        mul(vector[2], coefficients[2])), phase.f32(0.01))
        assert -2147483648 <= value < 2147483648
        result[destination + row * 4] = pack(int(value))
    return result, [(word, SP - 0x50 + i * 4) for i, word in enumerate(words)]


class Runner:
    def __init__(self, body, lookup):
        self.mu = Uc(UC_ARCH_MIPS, UC_MODE_MIPS32 | UC_MODE_BIG_ENDIAN)
        self.mu.mem_map(0, 0x800000)
        self.mu.mem_write(ENTRY & 0x1FFFFFFF, body)
        self.mu.mem_write(phase.ENTRY & 0x1FFFFFFF, lookup)
        self.mu.mem_write(phase.POINTER & 0x1FFFFFFF, pack(TABLE))
        self.calls = []
        def observe(mu, address, size, data):
            self.calls.append((mu.reg_read(r.UC_MIPS_REG_A0), mu.reg_read(r.UC_MIPS_REG_A1)))
        self.mu.hook_add(UC_HOOK_CODE, observe, begin=phase.ENTRY, end=phase.ENTRY)

    def execute(self, memory, destination, table):
        mu = self.mu
        mu.mem_write((TABLE - 4) & 0x1FFFFFFF, table)
        for at, value in memory.items():
            mu.mem_write(at & 0x1FFFFFFF, value)
        mu.reg_write(r.UC_MIPS_REG_CP0_STATUS, 1 << 29)
        mu.reg_write(r.UC_MIPS_REG_FCSR, 0)
        for register, value in ((r.UC_MIPS_REG_SP, SP), (r.UC_MIPS_REG_RA, STOP),
                                (r.UC_MIPS_REG_A0, destination), (r.UC_MIPS_REG_A1, INPUT),
                                (r.UC_MIPS_REG_A2, ANGLES)):
            mu.reg_write(register, value)
        saved = {getattr(r, f'UC_MIPS_REG_{i}'): 0x12340000 + i for i in (*range(16, 24), 28, 30)}
        saved.update({getattr(r, f'UC_MIPS_REG_F{i}'): 0x3F123400 + i for i in range(20, 32)})
        for register, value in saved.items():
            mu.reg_write(register, value)
        self.calls.clear()
        mu.emu_start(ENTRY, STOP, timeout=1000000, count=2000)
        assert mu.reg_read(r.UC_MIPS_REG_PC) == STOP
        assert mu.reg_read(r.UC_MIPS_REG_SP) == SP
        assert all(mu.reg_read(k) == v for k, v in saved.items()), 'ABI'
        assert bytes(mu.mem_read((TABLE - 4) & 0x1FFFFFFF, len(table))) == table
        assert bytes(mu.mem_read(phase.POINTER & 0x1FFFFFFF, 4)) == pack(TABLE)
        return {at: bytes(mu.mem_read(at & 0x1FFFFFFF, 4)) for at in memory}, list(self.calls)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--cases', type=int, default=1024)
    parser.add_argument('--report', type=Path, default=Path('/tmp/offroad-integer-orientation.json'))
    args = parser.parse_args()
    if args.cases < 32:
        parser.error('--cases must be at least 32')
    args.report.unlink(missing_ok=True)
    directory = ROOT / 'build/asm-differ/func_800434E0'
    metadata = json.loads((directory / 'metadata.json').read_text())
    source = ROOT / metadata['source']
    snapshots = {source: source.read_bytes(), Path(__file__): Path(__file__).read_bytes(),
                 Path(phase.__file__): Path(phase.__file__).read_bytes(),
                 directory / 'candidate.full.bin': (directory / 'candidate.full.bin').read_bytes()}
    assert snapshots[source] == (directory / 'source.c').read_bytes(), 'stale source'
    assert hashlib.sha256(snapshots[source]).hexdigest() == metadata['source_sha256']
    rom = (ROOT / 'baseroms/offroad.us.z64').read_bytes()
    retail = rom[offset(ENTRY):offset(END)]
    candidate = snapshots[directory / 'candidate.full.bin']
    assert candidate[:len(retail)] == retail
    assert 0 <= len(candidate) - len(retail) <= 15 and not any(candidate[len(retail):])
    lookup = rom[offset(phase.ENTRY):offset(phase.END)]
    table_at = struct.unpack_from('>I', rom, offset(phase.POINTER))[0]
    real = rom[offset(table_at - 4):offset(table_at + 4 * 16385)]
    synthetic = struct.pack('>16386f', *(phase.f32(((i * 37) % 8192 - 4096) / 4096) for i in range(16386)))
    tables = (real, synthetic)
    unpacked = [struct.unpack('>16386f', data) for data in tables]
    runners = [('ROM', Runner(retail, lookup)), ('C', Runner(candidate[:len(retail)], lookup))]
    for seed in range(args.cases):
        memory, destination = fixture(seed)
        kind = (seed // 4) % 2
        want = oracle(memory, destination, unpacked[kind])
        for label, runner in runners:
            assert runner.execute(memory, destination, tables[kind]) == want, (label, seed)
    rejected = {}
    for name, at, word in (('wrong_third_phase', 0x80043534, 0x8E040004),
                           ('missing_bias', 0x80043630, 0x46000006),
                           ('wrong_output_row', 0x8004367C, 0xE6420008)):
        altered = bytearray(retail)
        assert struct.unpack_from('>I', altered, at - ENTRY)[0] != word
        struct.pack_into('>I', altered, at - ENTRY, word)
        runner = Runner(bytes(altered), lookup)
        for seed in range(1024):
            memory, destination = fixture(seed)
            kind = (seed // 4) % 2
            if runner.execute(memory, destination, tables[kind]) != oracle(memory, destination, unpacked[kind]):
                rejected[name] = seed
                break
        assert name in rejected, ('accepted mutation', name)
    for path, data in snapshots.items():
        assert path.read_bytes() == data, ('changed artifact', path)
    report = {'cases_per_implementation': args.cases, 'lookup_calls_per_implementation': args.cases * 3,
              'mismatches': 0, 'negative_controls_rejected': rejected, 'body_bytes': len(retail),
              'source': str(source.relative_to(ROOT)), 'source_sha256': metadata['source_sha256'],
              'test_sha256': hashlib.sha256(snapshots[Path(__file__)]).hexdigest(),
              'rom_sha256': hashlib.sha256(rom).hexdigest(),
              'scope': 'Real lookup instructions; real and synthetic finite tables; disjoint, in-place and shifted input/output buffers; float32 polynomial and sequential truncation oracle; guards, table immutability and ABI. Excludes NaNs, overflow, phase/output alias and hardware timing.'}
    args.report.parent.mkdir(parents=True, exist_ok=True)
    args.report.write_text(json.dumps(report, indent=2) + '\n')
    print(f'integer orientation: {args.cases} ROM/C/oracle cases, {len(rejected)} negative controls passed')


if __name__ == '__main__':
    main()
