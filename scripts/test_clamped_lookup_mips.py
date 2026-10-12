#!/usr/bin/env python3
"""Validate the nonmatching 80042540 candidate over its complete return span."""
import argparse
import hashlib
import json
import struct
from pathlib import Path

from unicorn import Uc, UC_ARCH_MIPS, UC_MODE_MIPS32, UC_MODE_BIG_ENDIAN, UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE
from unicorn import mips_const as r

ROOT = Path(__file__).resolve().parent.parent
ENTRY, END, TABLE = 0x80042540, 0x80042600, 0x8007EE5C
STOP, SP = 0x80700000, 0x807FF000
f32 = lambda value: struct.unpack('>f', struct.pack('>f', value))[0]
bits = lambda value: struct.unpack('>I', struct.pack('>f', value))[0]


class Runner:
    def __init__(self, code, entry=ENTRY, table_start=TABLE):
        self.entry = entry
        self.table_start = table_start
        self.mu = Uc(UC_ARCH_MIPS, UC_MODE_MIPS32 | UC_MODE_BIG_ENDIAN)
        self.mu.mem_map(0, 0x800000)
        self.mu.mem_write(entry & 0x1FFFFFFF, code)
        self.reads, self.writes = [], []
        self.mu.hook_add(UC_HOOK_MEM_READ, lambda mu, access, at, size, value, data: self.reads.append((at, size)))
        self.mu.hook_add(UC_HOOK_MEM_WRITE, lambda mu, access, at, size, value, data: self.writes.append((at, size)))

    def execute(self, value, table):
        mu = self.mu
        mu.mem_write(self.table_start & 0x1FFFFFFF, table)
        mu.reg_write(r.UC_MIPS_REG_CP0_STATUS, 1 << 29)
        mu.reg_write(r.UC_MIPS_REG_FCSR, 0)
        mu.reg_write(r.UC_MIPS_REG_F12, bits(value))
        mu.reg_write(r.UC_MIPS_REG_RA, STOP)
        mu.reg_write(r.UC_MIPS_REG_SP, SP)
        saved = {getattr(r, f'UC_MIPS_REG_{i}'): 0x12340000 + i for i in (*range(16, 24), 28, 30)}
        saved.update({getattr(r, f'UC_MIPS_REG_F{i}'): 0x3F123400 + i for i in range(20, 32)})
        for register, initial in saved.items():
            mu.reg_write(register, initial)
        self.reads.clear()
        self.writes.clear()
        mu.emu_start(self.entry, STOP, timeout=1000000, count=200)
        assert mu.reg_read(r.UC_MIPS_REG_PC) == STOP
        assert mu.reg_read(r.UC_MIPS_REG_SP) == SP
        assert all(mu.reg_read(k) == v for k, v in saved.items())
        assert not self.writes, self.writes
        return mu.reg_read(r.UC_MIPS_REG_V0), list(self.reads)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--interpolated', action='store_true')
    args = parser.parse_args()
    entry, end = (0x80042600, 0x800426E8) if args.interpolated else (ENTRY, END)
    table_count = 259 if args.interpolated else 257
    first_index = -1 if args.interpolated else 0
    table_start = TABLE + first_index * 4
    label = 'interpolated' if args.interpolated else 'clamped'
    report_path = Path(f'/tmp/offroad-{label}-lookup.json')
    report_path.unlink(missing_ok=True)
    directory = ROOT / f'build/asm-differ/func_{entry:08X}'
    metadata = json.loads((directory / 'metadata.json').read_text())
    source = ROOT / metadata['source']
    source_bytes = source.read_bytes()
    assert source_bytes == (directory / 'source.c').read_bytes(), 'stale source'
    assert hashlib.sha256(source_bytes).hexdigest() == metadata['source_sha256']
    candidate = (directory / 'candidate.full.bin').read_bytes()
    rom = (ROOT / 'baseroms/offroad.us.z64').read_bytes()
    offset = lambda at: at - 0x80000000 + 0xC00
    retail = rom[offset(entry):offset(end)]
    real = rom[offset(table_start):offset(table_start) + table_count * 4]
    synthetic = struct.pack(f'>{table_count}f', *(f32(i * 1301.25 + 0.75) for i in range(first_index, first_index + table_count)))
    words = {bits(v) for v in (0.0, -0.0, -2.0, 2.0, float('inf'), -float('inf'))}
    for i in range(1, 257):
        boundary = bits(i / 256.0)
        for delta in (-1, 0, 1):
            words.update((boundary + delta, (boundary + delta) | 0x80000000))
    values = [struct.unpack('>f', struct.pack('>I', word))[0] for word in sorted(words)]
    def expected(value, data):
        scaled = f32(max(-1.0, min(1.0, value)) * 256.0)
        index = abs(int(scaled))
        sample = struct.unpack_from('>f', data, (index - first_index) * 4)[0]
        reads = [((TABLE + index * 4) & 0x1FFFFFFF, 4)]
        if args.interpolated:
            neighbor = index - 1 if scaled < 0 else index + 1
            adjacent = struct.unpack_from('>f', data, (neighbor - first_index) * 4)[0]
            reads.append(((TABLE + neighbor * 4) & 0x1FFFFFFF, 4))
            fraction = f32(scaled - int(scaled))
            if scaled < 0:
                sample = f32(-sample - f32(f32(-sample + adjacent) * fraction))
            else:
                sample = f32(sample + f32(f32(adjacent - sample) * fraction))
            return int(sample) & 0xFFFFFFFF, reads
        result = -int(sample) if scaled < 0 else int(sample)
        return result & 0xFFFFFFFF, reads
    runners = [('ROM', Runner(retail, entry, table_start)), ('C', Runner(candidate, entry, table_start))]
    for table in (real, synthetic):
        for value in values:
            want = expected(value, table)
            for implementation, runner in runners:
                got = runner.execute(value, table)
                assert got == want, (implementation, value, got, want)
    altered = bytearray(retail)
    mutation_at = 0x8004269C if args.interpolated else 0x800425DC
    mutation_word = 0x46000106 if args.interpolated else 0
    assert struct.unpack_from('>I', altered, mutation_at - entry)[0] != mutation_word
    struct.pack_into('>I', altered, mutation_at - entry, mutation_word)
    mutation = Runner(bytes(altered), entry, table_start)
    assert any(mutation.execute(value, synthetic) != expected(value, synthetic) for value in values), 'missed sign mutation'
    assert source.read_bytes() == source_bytes
    assert (directory / 'candidate.full.bin').read_bytes() == candidate
    report_path.write_text(json.dumps({'cases_per_implementation': len(values) * 2,
        'mismatches': 0, 'sign_mutation_rejected': True, 'source_sha256': metadata['source_sha256'],
        'candidate_sha256': hashlib.sha256(candidate).hexdigest(), 'full_bytes_match': candidate == retail,
        'interpolated': args.interpolated,
        'scope': 'All signed table-index boundaries and adjacent floats, signed zero, clamps and infinities; real/synthetic tables; exact table reads, no stores and ABI. Excludes NaNs and hardware timing.'}, indent=2) + '\n')
    print(f'{label} lookup: {len(values) * 2} ROM/C/oracle cases and sign mutation passed')


if __name__ == '__main__':
    main()
