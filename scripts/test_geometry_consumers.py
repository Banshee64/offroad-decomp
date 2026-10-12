#!/usr/bin/env python3
"""Compare geometry consumers with retail MIPS, compiled C, and independent oracles."""
import argparse
import ctypes
import hashlib
import itertools
import json
import random
import struct
import subprocess
from pathlib import Path

from unicorn import Uc, UC_ARCH_MIPS, UC_MODE_MIPS32, UC_MODE_BIG_ENDIAN
from unicorn import mips_const as r

ROOT = Path(__file__).resolve().parent.parent
BASE, STACK, STOP, CURSOR = 0x80300000, 0x807FF000, 0x80700000, 0x80103894
SIZES = {0x80014F90: 244, 0x80015084: 220, 0x80016FC8: 488, 0x800171B0: 448}


def signed(value):
    value &= 0xFFFFFFFF
    return value - 0x100000000 if value & 0x80000000 else value


def packed(words):
    return struct.pack('>' + 'I' * len(words), *(v & 0xFFFFFFFF for v in words))


def predicate(entry, records, indices):
    points = [records[i] for i in indices]
    if entry == 0x80014F90:
        return int(any(all(p[axis] > limit for p in points) or
                       all(p[axis] < -limit for p in points)
                       for axis, limit in ((3, 128), (4, 100))))
    if any(p[2] < 0 for p in points):
        return 0
    a, b, c, d = points
    def area(p, q, t):
        return signed((p[3] - q[3]) * (t[4] - q[4]) -
                      (p[4] - q[4]) * (t[3] - q[3]))
    return int(area(a, b, c) < 0 and area(a, d, c) >= 0)


def texture(entry, arguments):
    image, top, left, bottom, right, palette = arguments
    four_bit = entry == 0x80016FC8
    if four_bit:
        half = signed(right - left + 1) >> 1
        pitch = signed(half + 7) >> 3
    else:
        pitch = signed(right - left + 8) >> 3
    pitch = (pitch & 511) << 9
    def rectangle(opcode, shift, tile):
        return [opcode | (((left << shift) & 4095) << 12) | ((top << 2) & 4095),
                (tile << 24) | (((right << shift) & 4095) << 12) | ((bottom << 2) & 4095)]
    words = [0xFD48007F if four_bit else 0xFD4800FF, image ^ 0x80000000,
             0xF5480000 | pitch, 0x07000000, 0xE6000000, 0]
    words += rectangle(0xF4000000, 1 if four_bit else 2, 7)
    words += [0xE7000000, 0, (0xF5400000 if four_bit else 0xF5480000) | pitch, 0]
    words += rectangle(0xF2000000, 2, 0)
    words += [0xFD100000, palette ^ 0x80000000, 0xE8000000, 0,
              0xF5000100, 0x07000000, 0xE6000000, 0, 0xF0000000,
              0x073FC000, 0xE7000000, 0]
    return packed(words)


def execute(code, entry, arguments, data, output=False):
    mu = Uc(UC_ARCH_MIPS, UC_MODE_MIPS32 | UC_MODE_BIG_ENDIAN)
    mu.mem_map(0, 0x800000)
    mu.mem_write(entry & 0x1FFFFFFF, code)
    mu.mem_write(BASE & 0x1FFFFFFF, data)
    mu.mem_write(CURSOR & 0x1FFFFFFF, packed([BASE + 16]))
    mu.reg_write(r.UC_MIPS_REG_SP, STACK)
    mu.reg_write(r.UC_MIPS_REG_RA, STOP)
    for i, value in enumerate(arguments[:4]):
        mu.reg_write(getattr(r, f'UC_MIPS_REG_{4+i}'), value & 0xFFFFFFFF)
    if len(arguments) > 4:
        mu.mem_write((STACK + 16) & 0x1FFFFFFF, packed(arguments[4:]))
    saved = {getattr(r, f'UC_MIPS_REG_{i}'): 0x24680000 + i for i in (*range(16, 24), 30)}
    for register, value in saved.items():
        mu.reg_write(register, value)
    mu.emu_start(entry, STOP, timeout=1000000, count=5000)
    assert mu.reg_read(r.UC_MIPS_REG_PC) == STOP, 'execution limit or missing return'
    assert mu.reg_read(r.UC_MIPS_REG_SP) == STACK, 'stack restoration'
    assert all(mu.reg_read(k) == v for k, v in saved.items()), 'callee-saved registers'
    result = mu.reg_read(r.UC_MIPS_REG_V0)
    memory = bytes(mu.mem_read(BASE & 0x1FFFFFFF, len(data)))
    cursor = int.from_bytes(mu.mem_read(CURSOR & 0x1FFFFFFF, 4), 'big')
    assert cursor == BASE + 16 + (104 if output else 0), 'display-list cursor'
    return result, memory


def cases(entry):
    rng = random.Random(entry)
    if entry >= 0x80016FC8:
        boundaries = [-2147483648, -4097, -1024, -1, 0, 1, 7, 8, 15, 127,
                      128, 255, 1023, 1024, 4095, 2147483647]
        for i in range(1024):
            coords = [rng.choice(boundaries) if i < 512 else signed(rng.getrandbits(32))
                      for _ in range(4)]
            args = [rng.getrandbits(32), *coords, rng.getrandbits(32)]
            data = bytes([0xA5] * 160)
            yield args, data, (1, data[:16] + texture(entry, args) + data[120:]), None
        return
    fixtures = []
    for axis, limit in ((3, 128), (4, 100)):
        for coordinate in (-limit-1, -limit, -limit+1, limit-1, limit, limit+1):
            records = [[0, 0, 1, 0, 0, 0x13579] for _ in range(4)]
            for record in records:
                record[axis] = coordinate
            fixtures.append(records)
            mixed = [list(p) for p in records]
            mixed[0][axis] = -coordinate
            fixtures.append(mixed)
    fixtures += [[[0, 0, 1, x, y, 0x13579] for x, y in
                  ((-1, -1), (1, -1), (1, 1), (-1, 1))]]
    for records in fixtures:
        for indices in itertools.permutations(range(4)):
            data = bytes([0xA5] * 16) + packed(sum(records, [])) + bytes([0xA5] * 16)
            args = [BASE + 16 + i * 24 for i in indices]
            yield args, data, (predicate(entry, records, indices), data), (records, indices)
    for i in range(1024):
        records = [[signed(rng.getrandbits(32)) for _ in range(6)] for _ in range(4)]
        for p in records:
            p[2] = rng.choice([-1, 0, 1, 32767]) if i % 4 == 0 else rng.randrange(32768)
            if i % 2 == 0:
                p[3], p[4] = rng.randrange(-256, 257), rng.randrange(-200, 201)
        indices = [rng.randrange(4) for _ in range(4)] if i % 3 == 0 else list(range(4))
        data = bytes([0xA5] * 16) + packed(sum(records, [])) + bytes([0xA5] * 16)
        args = [BASE + 16 + j * 24 for j in indices]
        yield args, data, (predicate(entry, records, indices), data), (records, indices)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--candidates', type=Path, required=True)
    parser.add_argument('--report', type=Path, required=True)
    args = parser.parse_args()
    rom = (ROOT / 'baseroms/offroad.us.z64').read_bytes()
    results = []
    for entry, size in SIZES.items():
        name = f'func_{entry:08X}'
        directory = args.candidates / name
        source = ROOT / 'src/nonmatching/geometry' / (name + '.c')
        if not source.exists():
            source = ROOT / 'src/c_targets' / (name + '.c')
        assert source.read_bytes() == (directory / 'source.c').read_bytes(), 'stale snapshot'
        code = (directory / 'candidate.full.bin').read_bytes()
        offset = entry - 0x80000000 + 0xC00
        reference = rom[offset:offset + size]
        exact = code[:size] == reference and not any(code[size:])
        library = directory / 'host.so'
        command = ['gcc', '-shared', '-fPIC', '-O2', '-DOFFROAD_HOST_TEST',
                   '-I', str(ROOT / 'include'), str(source), '-o', str(library)]
        output = entry >= 0x80016FC8
        if output:
            command += [str(ROOT / 'tests/texture_command_host_globals.c')]
        subprocess.run(command, check=True)
        lib = ctypes.CDLL(str(library.resolve()))
        native = getattr(lib, name)
        native.restype = ctypes.c_int
        native.argtypes = ([ctypes.c_uint32, ctypes.c_uint32, ctypes.c_int32,
                            ctypes.c_uint32, ctypes.c_int32, ctypes.c_uint32] if output
                           else [ctypes.POINTER(ctypes.c_int32)] * 4)
        count = 0
        outcomes = set()
        detected = False
        # A forced-zero return must be caught by a positive case for every helper.
        corrupt = bytes.fromhex('00001021 03e00008 00000000')
        for arguments, data, expected, fixture in cases(entry):
            for binary in (reference, code):
                assert execute(binary, entry, arguments, data, output) == expected, (name, count)
            if output:
                buffer = (ctypes.c_uint32 * 40)(*([0xA5A5A5A5] * 40))
                cursor = ctypes.c_void_p.in_dll(lib, 'D_80103894')
                cursor.value = ctypes.addressof(buffer) + 16
                result = native(*arguments)
                assert cursor.value == ctypes.addressof(buffer) + 120
                observed = packed(list(buffer))
            else:
                records, indices = fixture
                buffer = (ctypes.c_int32 * 32)(*struct.unpack('>32i', data))
                pointers = [ctypes.cast(ctypes.byref(buffer, 16 + i * 24),
                                       ctypes.POINTER(ctypes.c_int32)) for i in indices]
                result = native(*pointers)
                observed = packed(list(buffer))
            assert (result, observed) == expected, (name, count, 'host')
            outcomes.add(result)
            if expected[0] and not detected:
                # For emitters the missing output/cursor is also a failure.
                try:
                    detected = execute(corrupt, entry, arguments, data, output) != expected
                except AssertionError:
                    detected = True
            count += 1
        assert detected, (name, 'negative control not detected')
        assert outcomes == ({1} if output else {0, 1}), (name, 'missing return path')
        results.append({'function': name, 'cases': count, 'exact': exact,
                        'negative_control_detected': detected,
                        'source_sha256': hashlib.sha256(source.read_bytes()).hexdigest(),
                        'candidate_sha256': hashlib.sha256(code).hexdigest()})
        print(f'{name}: {count} ROM/C/host/oracle cases passed; exact={exact}', flush=True)
    report = {'results': results, 'rom_sha256': hashlib.sha256(rom).hexdigest(),
              'test_sha256': hashlib.sha256(Path(__file__).read_bytes()).hexdigest(),
              'scope': 'Return values, preserved registers/SP, input/output guards, pointer aliasing for predicates; texture buffers do not alias the global cursor. Not RDP execution or timing.'}
    args.report.parent.mkdir(parents=True, exist_ok=True)
    args.report.write_text(json.dumps(report, indent=2) + '\n')


if __name__ == '__main__':
    main()
