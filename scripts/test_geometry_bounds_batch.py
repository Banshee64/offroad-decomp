#!/usr/bin/env python3
"""Validate four bounds helpers against retail, native C and float32 oracles."""
import ctypes as c
import hashlib
import json
import random
import struct
import subprocess
import tempfile
from pathlib import Path

from unicorn import Uc, UC_ARCH_MIPS, UC_MODE_MIPS32, UC_MODE_BIG_ENDIAN
from unicorn import mips_const as r

ROOT = Path(__file__).resolve().parents[1]
BASE, STOP, STACK = 0x100000, 0x80700000, 0x807FF000
TARGETS = {0x8004C190: 428, 0x8004C33C: 100, 0x8004C3A0: 100, 0x8004C404: 100}
AXES = {0x8004C33C: 0, 0x8004C3A0: 1, 0x8004C404: 2}


def f32(value):
    return struct.unpack('>f', struct.pack('>f', value))[0]


def packed(values):
    return struct.pack('>%df' % len(values), *values)


def oracle(entry, initial, count, destination, minimum):
    data = initial.copy()
    if entry in AXES:
        result = 0.0
        for index in range(max(0, count)):
            value = data[index * 3 + AXES[entry]]
            if value < 0:
                value = -value
            if result < value:
                result = value
        return packed(data), packed([result])
    # Source bounds at index 0, matrix at 32, corner scratch at 64.
    selectors = [(1, 2, 3), (4, 2, 3), (4, 2, 6), (1, 2, 6),
                 (1, 5, 3), (4, 5, 3), (4, 5, 6), (1, 5, 6)]
    for vertex, indices in enumerate(selectors):
        for axis, source in enumerate(indices):
            data[64 + vertex * 3 + axis] = data[source]
    best = destination
    for vertex in range(8):
        for axis in range(3):
            products = [f32(data[64 + vertex * 3 + k] * data[32 + axis * 4 + k]) for k in range(3)]
            data[destination + vertex * 3 + axis] = f32(f32(products[0] + products[1]) + products[2])
        y = data[destination + vertex * 3 + 1]
        if y < minimum:
            minimum = y
            best = destination + vertex * 3
    return packed(data), best


def run_mips(entry, code, initial, count, destination, minimum):
    mu = Uc(UC_ARCH_MIPS, UC_MODE_MIPS32 | UC_MODE_BIG_ENDIAN)
    mu.mem_map(0, 0x800000)
    mu.mem_write(entry & 0x1FFFFFFF, code)
    mu.mem_write(BASE, packed(initial))
    mu.mem_write(0x7F87C, struct.pack('>II', BASE + 64 * 4, BASE + destination * 4))
    mu.mem_write(0x6EDC0, packed([minimum]))
    for reg, value in ((r.UC_MIPS_REG_A0, BASE),
                       (r.UC_MIPS_REG_A1, (count & 0xFFFFFFFF) if entry in AXES else BASE + 32 * 4),
                       (r.UC_MIPS_REG_SP, STACK), (r.UC_MIPS_REG_RA, STOP)):
        mu.reg_write(reg, value)
    mu.emu_start(entry, STOP, count=3000)
    assert mu.reg_read(r.UC_MIPS_REG_PC) == STOP
    assert mu.reg_read(r.UC_MIPS_REG_SP) == STACK
    if entry in AXES:
        result = struct.pack('>I', mu.reg_read(r.UC_MIPS_REG_F0))
    else:
        result = (mu.reg_read(r.UC_MIPS_REG_V0) - BASE) // 4
    return bytes(mu.mem_read(BASE, len(initial) * 4)), result


def main():
    rng = random.Random(0x4C190)
    rom = (ROOT / 'baseroms/offroad.us.z64').read_bytes()
    hashes, mutations = {}, 0
    with tempfile.TemporaryDirectory(prefix='offroad-bounds-') as temp:
        shim = '\n'.join('#include "src/c_targets/func_%08X.c"' % entry for entry in TARGETS)
        shim += '\nRacerVec3 *D_8007F87C; Vec3f *D_8007F880; float D_8006EDC0[1];\n'
        library = Path(temp) / 'bounds.so'
        subprocess.run(['gcc', '-shared', '-fPIC', '-O2', '-Wall', '-Wextra', '-Werror',
                        '-fno-strict-aliasing', '-ffp-contract=off', '-DOFFROAD_HOST_TEST',
                        '-I', str(ROOT / 'include'), '-I', str(ROOT), '-x', 'c', '-',
                        '-o', str(library)], input=shim, text=True, check=True)
        lib = c.CDLL(str(library))
        for entry, size in TARGETS.items():
            source = ROOT / ('src/c_targets/func_%08X.c' % entry)
            build = ROOT / ('build/asm-differ/func_%08X' % entry)
            assert source.read_bytes() == (build / 'source.c').read_bytes()
            hashes[source.name] = hashlib.sha256(source.read_bytes()).hexdigest()
            retail = rom[entry - 0x80000000 + 0xC00:entry - 0x80000000 + 0xC00 + size]
            compiled = (build / 'candidate.full.bin').read_bytes()
            assert compiled[:size] == retail and not any(compiled[size:])
            fn = getattr(lib, 'func_%08X' % entry)
            fn.argtypes = [c.c_void_p, c.c_int32 if entry in AXES else c.c_void_p]
            fn.restype = c.c_float if entry in AXES else c.c_void_p
            for case in range(256):
                initial = [f32(rng.uniform(-10, 10)) for _ in range(256)]
                count = [-5, 0, 1, 2, 8, 16, 32][case % 7]
                destination = [128, 64, 65, 0, 32][case % 5]
                minimum = -1e30 if case % 11 == 0 else 1e30
                minimum = f32(minimum)
                if case % 13 == 0:
                    # Ties and signed-zero input, with a zero linear transform.
                    initial = [-0.0 if i & 1 else 0.0 for i in range(256)]
                elif case % 13 == 1:
                    initial[32:44] = [1., 0., 0., 999., 0., 1., 0., 999., 0., 0., 1., 999.]
                expected = oracle(entry, initial, count, destination, minimum)
                for code in (retail, compiled[:size]):
                    assert run_mips(entry, code, initial, count, destination, minimum) == expected, (hex(entry), case, 'MIPS')
                arena = (c.c_float * 256)(*initial)
                address = c.addressof(arena)
                c.c_void_p.in_dll(lib, 'D_8007F87C').value = address + 64 * 4
                c.c_void_p.in_dll(lib, 'D_8007F880').value = address + destination * 4
                c.c_float.in_dll(lib, 'D_8006EDC0').value = minimum
                result = fn(address, count if entry in AXES else address + 32 * 4)
                result = packed([result]) if entry in AXES else (result - address) // 4
                assert (packed(list(arena)), result) == expected, (hex(entry), case, 'native')
                if case == 5:
                    bad = bytearray(retail)
                    # Wrong matrix coefficient or wrong coordinate axis.
                    offset = 0xE8 if entry == 0x8004C190 else 0x18
                    word = struct.unpack_from('>I', bad, offset)[0]
                    struct.pack_into('>I', bad, offset, (word & 0xFFFF0000) | ((word + 4) & 0xFFFF))
                    assert run_mips(entry, bytes(bad), initial, count, destination, minimum) != expected
                    mutations += 1
    report = dict(cases=1024, executions=3072, byte_matches=4, mutations_detected=mutations,
                  source_sha256=hashes,
                  scope='Finite float32 fixtures, signed zero, nonpositive counts, ties, sentinel fallback, identity/random matrices, and five destination overlap layouts. No exhaustive NaN/exception or hardware claim.')
    path = ROOT / 'build/reports/geometry_bounds_batch.json'
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(json.dumps(report, indent=2) + '\n')
    print(json.dumps(report, indent=2))


if __name__ == '__main__':
    main()
