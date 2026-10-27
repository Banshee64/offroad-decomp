#!/usr/bin/env python3
"""Compare companion C, compiled MIPS and retail against independent state oracles.

Callbacks are stubbed; this does not test allocation or release internals.
"""
import ctypes as c
import hashlib
import json
import random
import struct
import subprocess
import tempfile
from pathlib import Path

from unicorn import Uc, UC_ARCH_MIPS, UC_MODE_MIPS32, UC_MODE_BIG_ENDIAN, UC_HOOK_CODE
from unicorn import mips_const as r

ROOT = Path(__file__).resolve().parents[1]
BASE, CHILD, PARENT = 0x100000, 0x101000, 0x102000
SIZE, STOP, STACK = 0x3000, 0x80700000, 0x807FF000
TARGETS = {0x800408D0: 124, 0x8004094C: 68, 0x80040990: 232}


def words(data):
    return list(struct.unpack('>3072I', data))


def packed(data):
    return struct.pack('>3072I', *data)


def main():
    rng = random.Random(0x40990)
    rom = (ROOT / 'baseroms/offroad.us.z64').read_bytes()
    libc = c.CDLL(None)
    libc.mmap.restype = c.c_void_p
    libc.mmap.argtypes = [c.c_void_p, c.c_size_t, c.c_int, c.c_int, c.c_int, c.c_long]
    # A non-fixed hint never overwrites an existing mapping. Refuse a different
    # address so 32-bit native pointers and emulated pointers remain identical.
    address = libc.mmap(BASE, SIZE, 3, 0x22, -1, 0)
    assert address == BASE, 'Low-address native test arena unavailable'
    arena = (c.c_uint32 * (SIZE // 4)).from_address(BASE)
    total = 0
    hashes = {}
    with tempfile.TemporaryDirectory(prefix='offroad-companions-') as temp:
        shim = '\n'.join('#include "src/c_targets/func_%08X.c"' % entry for entry in TARGETS)
        shim += '\nvoid (*companion_hook)(unsigned);\n'
        shim += 'u32 *func_800447C0(u32 a){companion_hook(a);return (u32 *)0x101000;}\n'
        shim += 'void func_8004C4AC(u32 *a){companion_hook((unsigned long)a);}\n'
        library = Path(temp) / 'companion.so'
        subprocess.run(['gcc', '-shared', '-fPIC', '-O2', '-Wall', '-Wextra', '-Werror',
                        '-fno-strict-aliasing', '-ffp-contract=off', '-DOFFROAD_HOST_TEST',
                        '-Wno-int-to-pointer-cast', '-Wno-pointer-to-int-cast',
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
            fn.argtypes = [c.c_void_p, c.c_uint32]
            fn.restype = c.c_void_p if entry == 0x800408D0 else None
            for case in range(256):
                initial = [rng.getrandbits(32) for _ in range(SIZE // 4)]
                # Finite float encodings; arbitrary integer orientation words.
                initial[0x2000 // 4 + 12:0x2000 // 4 + 15] = [0x3F800000, 0xC0200000, 0x40800000]
                initial[12:15] = [0xBF800000, 0x40200000, 0x40A00000]
                initial[0x1000 // 4 + 2] = PARENT
                initial[19] = CHILD
                for i in range(4):
                    initial[(0x16C + i * 0x68) // 4] = CHILD if case & (1 << i) else PARENT
                    initial[(0x118 + i * 0x68) // 4] = (initial[(0x118 + i * 0x68) // 4] & 0x7FFFFFFF) | (0x80000000 if case & (16 << i) else 0)
                value = rng.getrandbits(32)
                expected = initial.copy()
                expected_events = []

                def mutate(data):
                    # Constructor must observe callback changes. Cleanup must
                    # scan live references but retain the original child value.
                    if entry == 0x800408D0:
                        data[6] ^= 0x13579BDF
                        data[12] = 0x3F000000
                    else:
                        data[0] ^= 0x2468ACE0
                        data[19] = PARENT
                        data[0x16C // 4] = CHILD
                        data[(0x16C + 0x68) // 4] = PARENT

                if entry == 0x800408D0:
                    expected_events.append((0, expected.copy()))
                    mutate(expected)
                    expected[0x1000 // 4 + 12:0x1000 // 4 + 18] = expected[12:18]
                    expected[0x1000 // 4 + 7] = 6
                    expected[0x1000 // 4 + 2] = BASE
                    expected[0x1000 // 4 + 6] = expected[6] & 0xFF00FFFF
                elif entry == 0x8004094C:
                    for i in range(4):
                        slot = (0x160 + i * 0x68) // 4
                        expected[slot + 4] = 0
                        expected[slot + 6] = 0xFFFFFFFF
                        expected[slot] = value
                        expected[slot + 3] = initial[19]
                    expected[0] |= 0x02000000
                elif (case & 15) & (case >> 4):
                    expected[0x1000 // 4 + 12:0x1000 // 4 + 18] = initial[0x2000 // 4 + 12:0x2000 // 4 + 18]
                else:
                    expected[0] &= 0xFDFFFFFF
                    expected_events.append((CHILD, expected.copy()))
                    mutate(expected)
                    expected[19] = 0
                    for i in range(4):
                        slot = (0x16C + i * 0x68) // 4
                        if expected[slot] == CHILD:
                            expected[slot] = 0
                            expected[slot + 3] = 0xFFFFFFFF

                for code in (retail, compiled[:size], None):
                    events = []
                    if code is None:
                        arena[:] = initial

                        @c.CFUNCTYPE(None, c.c_uint32)
                        def hook(arg):
                            data = list(arena)
                            events.append((arg, data.copy()))
                            mutate(data)
                            arena[:] = data

                        c.c_void_p.in_dll(lib, 'companion_hook').value = c.cast(hook, c.c_void_p).value
                        result = fn(BASE, value)
                        actual = list(arena)
                    else:
                        mu = Uc(UC_ARCH_MIPS, UC_MODE_MIPS32 | UC_MODE_BIG_ENDIAN)
                        mu.mem_map(0, 0x800000)
                        mu.mem_write(entry & 0x1FFFFFFF, code)
                        mu.mem_write(BASE, packed(initial))
                        callback = 0x800447C0 if entry == 0x800408D0 else 0x8004C4AC
                        mu.mem_write(callback & 0x1FFFFFFF, bytes.fromhex('03e0000800000000'))
                        for reg, val in ((r.UC_MIPS_REG_A0, BASE), (r.UC_MIPS_REG_A1, value),
                                         (r.UC_MIPS_REG_SP, STACK), (r.UC_MIPS_REG_RA, STOP),
                                         (r.UC_MIPS_REG_S0, 0x12345678), (r.UC_MIPS_REG_S1, 0x34567890)):
                            mu.reg_write(reg, val)

                        def callback_hook(uc, pc, length, unused):
                            if pc == callback:
                                data = words(uc.mem_read(BASE, SIZE))
                                events.append((uc.reg_read(r.UC_MIPS_REG_A0), data.copy()))
                                mutate(data)
                                uc.mem_write(BASE, packed(data))
                                uc.reg_write(r.UC_MIPS_REG_V0, CHILD)

                        mu.hook_add(UC_HOOK_CODE, callback_hook)
                        mu.emu_start(entry, STOP, count=300)
                        assert mu.reg_read(r.UC_MIPS_REG_PC) == STOP
                        assert mu.reg_read(r.UC_MIPS_REG_SP) == STACK
                        assert mu.reg_read(r.UC_MIPS_REG_S0) == 0x12345678
                        assert mu.reg_read(r.UC_MIPS_REG_S1) == 0x34567890
                        result = mu.reg_read(r.UC_MIPS_REG_V0)
                        actual = words(mu.mem_read(BASE, SIZE))
                    assert actual == expected, (hex(entry), case, 'memory')
                    assert events == expected_events, (hex(entry), case, 'callback')
                    if entry == 0x800408D0:
                        assert result == CHILD
                    total += 1
    report = dict(cases=768, executions=total, byte_matches=3, source_sha256=hashes,
                  scope='Synthetic separate objects; all 256 reference/active masks; callback mutations; full arena preservation; finite floats. No allocator/release internals or exhaustive aliasing proof.')
    path = ROOT / 'build/reports/companion_batch.json'
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(json.dumps(report, indent=2) + '\n')
    print(json.dumps(report, indent=2))


if __name__ == '__main__':
    main()
