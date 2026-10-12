#!/usr/bin/env python3
"""Check the unpromoted initializer's behavior, not its byte-match status."""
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
from test_tuning_sample_batch import bits, floating, f32, packed

ROOT = Path(__file__).resolve().parents[1]
BASE, MODEL, DESC, SIZE = 0x200000, 0x201000, 0x202000, 0x3000
ENTRY, END, STOP, STACK = 0x80031F10, 0x800323F4, 0x80700000, 0x807FF000
GLOBALS = (0x8010394C, 0x8012C348, 0x80096A8C, 0x80101B1C)


def oracle(initial, kind, index, globals_):
    out = initial.copy()
    descriptor = DESC + kind * 0x80
    zeros = [0, 0xC, 0x60, 0x104, 0x108, 0x130, 0x198, 0x200,
             0x268, 0x278, 0x2CC, 0x2E4]
    for start, end in ((0x14, 0x30), (0x38, 0x4C), (0x70, 0xB4),
                       (0xD0, 0xF8), (0x110, 0x120), (0x148, 0x174),
                       (0x17C, 0x188), (0x1B0, 0x1DC), (0x1E4, 0x1F0),
                       (0x218, 0x244), (0x24C, 0x258), (0x280, 0x2AC),
                       (0x2B4, 0x2C4), (0x2E8, 0x2F0)):
        zeros.extend(range(start, end + 4, 4))
    for offset in zeros:
        out[offset // 4] = 0
    out[0] = 0x100000 if (1 << kind) & 0xA0 else 0x200000 if (1 << kind) & 0x204 else 0
    for offset, value in ((4, kind), (8, index), (0x10, MODEL),
                          (0x34, globals_[1]), (0x50, globals_[2]),
                          (0x54, globals_[2]), (0x58, bits(.5)), (0x5C, bits(.5)),
                          (0x64, (globals_[3] - index - 1) & 0xFFFFFFFF),
                          (0x68, 0xFFFFFFFF), (0x6C, descriptor), (0xC8, 15),
                          (0xCC, 15), (0x2C8, 2)):
        out[offset // 4] = value
    for offset in range(0x20, 0x30, 4):
        out[(MODEL - BASE + offset) // 4] = 0
    suspension = bits(f32(f32(floating(initial[(descriptor - BASE + 0x64) // 4]) * -.25) * f32(1.1)))
    for offset in (0xB8, 0xBC, 0xC0, 0xC4):
        out[offset // 4] = suspension
    for offset in (0xFC, 0x100, 0x144, 0x1AC, 0x214, 0x27C, 0x2D4, 0x2D8, 0x2E0):
        out[offset // 4] = bits(1.)
    for offset in (0x10C, 0x178, 0x1E0, 0x248, 0x2B0):
        out[offset // 4] = 0xFFFFFFFF
    out[0x140 // 4] = out[0x1A8 // 4] = out[0x210 // 4] = 0
    width = floating(initial[(MODEL - BASE + 0x80) // 4])
    for slot, length in enumerate((0x80, 0x94, 0xA8, 0xBC)):
        at = 0x124 + slot * 0x68
        out[at // 4] = initial[(MODEL - BASE + length) // 4]
        out[(at + 4) // 4] = initial[(descriptor - BASE + (0 if slot < 2 else 12)) // 4]
        out[(at + 8) // 4] = initial[(MODEL - BASE + (0x70 if slot < 2 else 0x7C)) // 4]
        out[(at + 16) // 4] = bits(0. + width if slot % 2 == 0 else 0. - width)
        out[(at + 20) // 4] = bits(0.)
        z = floating(initial[(MODEL - BASE + (0x6C if slot < 2 else 0x78)) // 4])
        out[(at + 24) // 4] = bits(0. + z if slot < 2 else 0. - z)
    out[0x2D0 // 4] = out[0x2DC // 4] = bits(.9)
    return out, [globals_[0] | (1 << (index & 31)), *globals_[1:]]


def main():
    source = ROOT / 'src/nonmatching/state/func_80031F10.c'
    build = ROOT / 'build/asm-differ/func_80031F10'
    assert source.read_bytes() == (build / 'source.c').read_bytes()
    rom = (ROOT / 'baseroms/offroad.us.z64').read_bytes()
    offset, size = ENTRY - 0x80000000 + 0xC00, END - ENTRY
    retail = rom[offset:offset + size]
    candidate = (build / 'candidate.full.bin').read_bytes()[:size]
    assert len(candidate) == size
    libc = c.CDLL(None)
    libc.mmap.restype = c.c_void_p
    libc.mmap.argtypes = [c.c_void_p, c.c_size_t, c.c_int, c.c_int, c.c_int, c.c_long]
    address = libc.mmap(BASE, SIZE, 3, 0x22, -1, 0)
    assert address == BASE, 'Low-address native arena unavailable'
    arena = (c.c_uint32 * (SIZE // 4)).from_address(BASE)
    rng = random.Random(ENTRY)
    with tempfile.TemporaryDirectory(prefix='offroad-initializer-') as temp:
        library = Path(temp) / 'initializer.so'
        shim = '#include "src/nonmatching/state/func_80031F10.c"\n'
        shim += 'u32 D_8010394C,D_8012C348,D_80096A8C,D_80101B1C;\nu32 D_8006CD84[32];\n'
        subprocess.run(['gcc', '-shared', '-fPIC', '-O2', '-Wall', '-Wextra', '-Werror',
                        '-fno-strict-aliasing', '-ffp-contract=off', '-DOFFROAD_HOST_TEST',
                        '-I', str(ROOT / 'include'), '-I', str(ROOT), '-x', 'c', '-',
                        '-o', str(library)], input=shim, text=True, check=True)
        lib = c.CDLL(str(library))
        fn = lib.func_80031F10
        fn.argtypes, fn.restype = [c.c_void_p, c.c_void_p, c.c_uint32], None
        globals_native = [c.c_uint32.in_dll(lib, 'D_%08X' % a) for a in GLOBALS]
        table = (c.c_uint32 * 32).in_dll(lib, 'D_8006CD84')
        table[:] = [DESC + kind * 0x80 for kind in range(32)]
        for case in range(256):
            initial = [rng.getrandbits(32) for _ in range(SIZE // 4)]
            kind, index = case % 32, rng.getrandbits(32)
            initial[(MODEL - BASE + 0x1C) // 4] = kind
            for base, offsets in ((MODEL, (0x6C, 0x70, 0x78, 0x7C, 0x80, 0x94, 0xA8, 0xBC)),
                                  (DESC + kind * 0x80, (0, 12, 0x64))):
                for field in offsets:
                    initial[(base - BASE + field) // 4] = bits(rng.uniform(-100, 100))
            globals_ = [rng.getrandbits(32) for _ in GLOBALS]
            expected, expected_globals = oracle(initial, kind, index, globals_)
            for mode, code in (('retail', retail), ('candidate', candidate), ('native', None)):
                if code is None:
                    arena[:] = initial
                    for ref, value in zip(globals_native, globals_):
                        ref.value = value
                    fn(BASE, MODEL, index)
                    actual, actual_globals = list(arena), [x.value for x in globals_native]
                else:
                    mu = Uc(UC_ARCH_MIPS, UC_MODE_MIPS32 | UC_MODE_BIG_ENDIAN)
                    mu.mem_map(0, 0x800000)
                    mu.mem_write(0, rom[0xC00:0x90C00])
                    mu.mem_write(ENTRY & 0x1FFFFFFF, code)
                    mu.mem_write(BASE, packed(initial))
                    for at, value in zip(GLOBALS, globals_):
                        mu.mem_write(at & 0x1FFFFFFF, packed([value]))
                    mu.mem_write(0x6CD84, packed(list(table)))
                    for reg, value in ((r.UC_MIPS_REG_A0, BASE), (r.UC_MIPS_REG_A1, MODEL),
                                       (r.UC_MIPS_REG_A2, index), (r.UC_MIPS_REG_SP, STACK),
                                       (r.UC_MIPS_REG_RA, STOP)):
                        mu.reg_write(reg, value)
                    mu.emu_start(ENTRY, STOP, count=500)
                    assert mu.reg_read(r.UC_MIPS_REG_PC) == STOP
                    assert mu.reg_read(r.UC_MIPS_REG_SP) == STACK
                    actual = list(struct.unpack('>%dI' % (SIZE // 4), mu.mem_read(BASE, SIZE)))
                    actual_globals = [struct.unpack('>I', mu.mem_read(at & 0x1FFFFFFF, 4))[0] for at in GLOBALS]
                mismatch = [(hex(i * 4), hex(x), hex(y)) for i, (x, y) in enumerate(zip(actual, expected)) if x != y]
                assert not mismatch, (case, mode, mismatch[:8])
                assert actual_globals == expected_globals, (case, mode, 'globals')
    report = {'cases': 256, 'executions': 768, 'byte_matching': candidate == retail,
              'source_sha256': hashlib.sha256(source.read_bytes()).hexdigest(),
              'scope': 'Finite inputs; all 32 valid type indices; separate state/model/description buffers. No aliasing or hardware claim.'}
    path = ROOT / 'build/reports/vehicle_initializer_draft.json'
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(json.dumps(report, indent=2) + '\n')
    print(json.dumps(report, indent=2))


if __name__ == '__main__':
    main()
