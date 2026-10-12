#!/usr/bin/env python3
"""Exercise recovered state helpers against retail MIPS and host C."""
import argparse
import ctypes
import hashlib
import json
import random
import subprocess
from pathlib import Path

from unicorn import Uc, UC_ARCH_MIPS, UC_MODE_MIPS32, UC_MODE_BIG_ENDIAN
from unicorn import mips_const as r

ROOT = Path(__file__).resolve().parent.parent
STACK, STOP = 0x807FF000, 0x80700000
FUNCTIONS = {
    0x80007894: (16, (), {0x800CF614: 0}),
    0x80007904: (16, (), {0x80101F7C: 0}),
    0x80007914: (28, (), {0x800CF614: 1, 0x80101F7C: 1}),
    0x800489A8: (36, (), {}),
    0x80051324: (16, (), {}),
    0x80046ED0: (16, ('value',), {}),
    0x8004DFD0: (24, ('first', 'second'), {}),
    0x800598A0: (16, (), {}),
    0x8005B5BC: (16, (), {}),
    0x8004FBC0: (16, ('value',), {}),
}
GLOBALS = (0x800CF614, 0x80101F7C, 0x8008B67C, 0x80090428, 0x800839A0,
           0x800839A4, 0x80084CE8, 0x8008DF38, 0x80088390)


def word(mu, address):
    return int.from_bytes(mu.mem_read(address & 0x1FFFFFFF, 4), 'big')


def put_word(mu, address, value):
    mu.mem_write(address & 0x1FFFFFFF, (value & 0xFFFFFFFF).to_bytes(4, 'big'))


def execute(code, entry, args, initial):
    mu = Uc(UC_ARCH_MIPS, UC_MODE_MIPS32 | UC_MODE_BIG_ENDIAN)
    mu.mem_map(0, 0x800000)
    mu.mem_write(entry & 0x1FFFFFFF, code)
    mu.reg_write(r.UC_MIPS_REG_CP0_STATUS, 1 << 29)
    for address, value in initial.items():
        put_word(mu, address, value)
    clear = 0x80105DA8
    mu.mem_write((clear - 16) & 0x1FFFFFFF, bytes([0xA5] * 288))
    for address, value in initial.items():
        put_word(mu, address, value)
    mu.reg_write(r.UC_MIPS_REG_SP, STACK)
    mu.reg_write(r.UC_MIPS_REG_RA, STOP)
    for i, value in enumerate(args):
        mu.reg_write(getattr(r, f'UC_MIPS_REG_{4+i}'), value & 0xFFFFFFFF)
    saved = {getattr(r, f'UC_MIPS_REG_{i}'): 0x13570000 + i for i in (*range(16, 24), 30)}
    for reg, value in saved.items(): mu.reg_write(reg, value)
    mu.emu_start(entry, STOP, timeout=1000000, count=5000)
    assert mu.reg_read(r.UC_MIPS_REG_PC) == STOP
    assert mu.reg_read(r.UC_MIPS_REG_SP) == STACK
    assert all(mu.reg_read(reg) == value for reg, value in saved.items())
    state = {address: word(mu, address) for address in GLOBALS}
    cleared = bytes(mu.mem_read((clear - 16) & 0x1FFFFFFF, 288))
    return mu.reg_read(r.UC_MIPS_REG_V0), state, cleared


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--candidates', type=Path, required=True)
    parser.add_argument('--report', type=Path, required=True)
    args = parser.parse_args()
    rom = (ROOT / 'baseroms/offroad.us.z64').read_bytes()
    rng = random.Random(0x5A7E)
    results = []
    for entry, (size, arg_names, expected_writes) in FUNCTIONS.items():
        name = f'func_{entry:08X}'
        directory = args.candidates / name
        source = ROOT / 'src/nonmatching/state' / f'{name}.c'
        if not source.exists(): source = ROOT / 'src/c_targets' / f'{name}.c'
        assert source.read_bytes() == (directory / 'source.c').read_bytes(), 'stale snapshot'
        candidate = (directory / 'candidate.full.bin').read_bytes()
        offset = entry - 0x80000000 + 0xC00
        reference = rom[offset:offset + size]
        assert candidate[:size] == reference and not any(candidate[size:]), 'exact-byte gate'
        count = 0
        for _ in range(128):
            initial = {address: rng.getrandbits(32) for address in GLOBALS}
            values = {'value': rng.getrandbits(32), 'first': rng.getrandbits(32),
                      'second': rng.getrandbits(32)}
            expected = dict(initial)
            expected.update(expected_writes)
            if entry == 0x80046ED0: expected[0x80090428] = values['value']
            if entry == 0x8004DFD0:
                expected[0x800839A4], expected[0x800839A0] = values['first'], values['second']
            if entry == 0x8004FBC0: expected[0x80088390] = values['value']
            arguments = [values[key] for key in arg_names]
            original = execute(reference, entry, arguments, initial)
            rebuilt = execute(candidate, entry, arguments, initial)
            assert original == rebuilt, (name, count, 'candidate divergence')
            result, state, cleared = rebuilt
            assert state == expected, (name, count, 'state contract')
            if entry == 0x800489A8:
                assert cleared[:16] == bytes([0xA5] * 16)
                assert cleared[16:272] == bytes(256)
                assert cleared[272:] == bytes([0xA5] * 16)
            count += 1
        results.append({'function': name, 'cases': count,
                        'source_sha256': hashlib.sha256(source.read_bytes()).hexdigest(),
                        'candidate_sha256': hashlib.sha256(candidate).hexdigest()})
        print(f'{name}: {count} retail/candidate state cases passed', flush=True)
    args.report.parent.mkdir(parents=True, exist_ok=True)
    args.report.write_text(json.dumps({'results': results,
        'rom_sha256': hashlib.sha256(rom).hexdigest(),
        'scope': 'State effects, return values, cleared-buffer guards, register and stack preservation. Host-C linkage is intentionally separate because retail globals are absolute addresses.'}, indent=2) + '\n')


if __name__ == '__main__':
    main()
