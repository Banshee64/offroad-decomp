#!/usr/bin/env python3
"""Compare 80048CA4 C and MIPS against an independent oracle.

The wrapper truncates two floats, calls 8004904C on a 16-byte record selected
from D_80103AFC, then returns word 1 of the block D_8015E5CC points to *after*
the call. The callee double may retarget D_8015E5CC to prove the late read.
"""
import ctypes as c
import hashlib
import json
import math
import random
import struct
import subprocess
import tempfile
from pathlib import Path
from unicorn import Uc, UC_ARCH_MIPS, UC_MODE_MIPS32, UC_MODE_BIG_ENDIAN, UC_HOOK_CODE
from unicorn import mips_const as r
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "scripts"))
from c_modules import function_source, resolve_includes  # functions merged into modules

ROOT = Path(__file__).resolve().parents[1]
ENTRY, SIZE, CALL = 0x80048CA4, 84, 0x8004904C
TABLE_PTR, RESULT_PTR = 0x80103AFC, 0x8015E5CC
TABLE, BLOCK_A, BLOCK_B = 0x80200000, 0x80300000, 0x80300100
STACK, STOP = 0x807FF000, 0x80700000


def s32(v):
    v &= 0xFFFFFFFF
    return v - (1 << 32) if v & 0x80000000 else v


def oracle(x, z, index, words, retarget):
    record = (TABLE + index * 16) & 0xFFFFFFFF
    block = BLOCK_B if retarget else BLOCK_A
    return [record, s32(math.trunc(x)), s32(math.trunc(z))], words[block][1]


def fbits(v):
    return struct.unpack('>I', struct.pack('>f', v))[0]


def mips(code, x, z, index, words, retarget):
    mu = Uc(UC_ARCH_MIPS, UC_MODE_MIPS32 | UC_MODE_BIG_ENDIAN)
    mu.mem_map(0, 0x800000)
    mu.mem_write(ENTRY & 0x1FFFFFFF, code)
    mu.mem_write(CALL & 0x1FFFFFFF, bytes.fromhex('03e0000800000000'))
    mu.mem_write(TABLE_PTR & 0x1FFFFFFF, struct.pack('>I', TABLE))
    mu.mem_write(RESULT_PTR & 0x1FFFFFFF, struct.pack('>I', BLOCK_A))
    for base, ws in words.items():
        mu.mem_write(base & 0x1FFFFFFF, struct.pack('>4I', *ws))
    mu.reg_write(r.UC_MIPS_REG_F12, fbits(x))
    mu.reg_write(r.UC_MIPS_REG_F14, fbits(z))
    mu.reg_write(r.UC_MIPS_REG_A2, index & 0xFFFFFFFF)
    mu.reg_write(r.UC_MIPS_REG_SP, STACK)
    mu.reg_write(r.UC_MIPS_REG_RA, STOP)
    calls = []

    def hook(uc, pc, size, unused):
        if pc == CALL:
            calls.append([uc.reg_read(x) for x in (r.UC_MIPS_REG_A0, r.UC_MIPS_REG_A1, r.UC_MIPS_REG_A2)])
            if retarget:
                uc.mem_write(RESULT_PTR & 0x1FFFFFFF, struct.pack('>I', BLOCK_B))
            uc.reg_write(r.UC_MIPS_REG_V0, 0xBADC0DE)

    mu.hook_add(UC_HOOK_CODE, hook)
    mu.emu_start(ENTRY, STOP, count=100)
    assert mu.reg_read(r.UC_MIPS_REG_PC) == STOP and mu.reg_read(r.UC_MIPS_REG_SP) == STACK
    assert len(calls) == 1
    call = calls[0]
    return [call[0], s32(call[1]), s32(call[2])], mu.reg_read(r.UC_MIPS_REG_V0)


HARNESS = r'''
#include <stdint.h>
uint32_t *D_80103AFC, *D_8015E5CC;
static uint32_t *retarget_to, *seen_record; static int32_t seen_x, seen_z;
int32_t func_8004904C(uint32_t *record, int32_t x, int32_t z) {
    seen_record = record; seen_x = x; seen_z = z;
    if (retarget_to) D_8015E5CC = retarget_to;
    return 0;
}
extern uint32_t func_80048CA4(float, float, int32_t);
uint32_t run(float x, float z, int32_t index, uint32_t *table, uint32_t *a, uint32_t *b,
             int32_t *out) {
    uint32_t value;
    D_80103AFC = table; D_8015E5CC = a; retarget_to = b;
    value = func_80048CA4(x, z, index);
    out[0] = (int32_t)(seen_record - table); out[1] = seen_x; out[2] = seen_z;
    return value;
}
'''


def main():
    source = function_source("func_80048CA4")
    if 'OFFROAD_GAS_EXACT' in source.read_text():
        source = ROOT / 'src/nonmatching/state/func_80048CA4.c'
    build = ROOT / 'build/asm-differ/func_80048CA4'
    assert source.read_bytes() == (build / 'source.c').read_bytes()
    candidate = (build / 'candidate.full.bin').read_bytes()[:SIZE]
    off = ENTRY - 0x80000000 + 0xC00
    retail = (ROOT / 'baseroms/offroad.us.z64').read_bytes()[off:off + SIZE]
    rng = random.Random(ENTRY)
    edges = [0.0, -0.0, 0.5, -0.5, 0.99999, -0.99999, 1.0, -1.0, 123.75, -123.75,
             32767.9, -32768.9, 2.0e9, -2.0e9]
    with tempfile.TemporaryDirectory(prefix='offroad-query-') as temp:
        wrapper, shared = Path(temp) / 'harness.c', Path(temp) / 'test.so'
        wrapper.write_text(HARNESS)
        subprocess.run(['cc', '-shared', '-fPIC', '-O2', '-Wall', '-Wextra', '-Werror',
                        '-fno-strict-aliasing', '-ffp-contract=off', '-DOFFROAD_HOST_TEST',
                        '-I', str(ROOT / 'include'), str(source), str(wrapper), '-o', str(shared)],
                       check=True)
        lib = c.CDLL(str(shared))
        lib.run.argtypes = [c.c_float, c.c_float, c.c_int32] + [c.POINTER(c.c_uint32)] * 3 + [c.POINTER(c.c_int32)]
        lib.run.restype = c.c_uint32
        for case in range(256):
            if case < len(edges) ** 2 // 2:
                x, z = edges[case % len(edges)], edges[(case // len(edges)) % len(edges)]
            else:
                x, z = rng.uniform(-1e6, 1e6), rng.uniform(-1e6, 1e6)
            x, z = struct.unpack('>2f', struct.pack('>2f', x, z))  # round to float32
            index = rng.choice([0, 1, 7, 255, rng.randrange(0, 1024)])
            retarget = bool(case & 1)
            words = {BLOCK_A: [rng.getrandbits(32) for _ in range(4)],
                     BLOCK_B: [rng.getrandbits(32) for _ in range(4)]}
            expected = oracle(x, z, index, words, retarget)
            assert mips(retail, x, z, index, words, retarget) == expected, ('retail', case)
            assert mips(candidate, x, z, index, words, retarget) == expected, ('candidate', case)
            table = (c.c_uint32 * (1024 * 4))()
            a, b = (c.c_uint32 * 4)(*words[BLOCK_A]), (c.c_uint32 * 4)(*words[BLOCK_B])
            out = (c.c_int32 * 3)()
            value = lib.run(x, z, index, table, a, b if retarget else None, out)
            assert value == expected[1], ('native', case)
            assert list(out) == [index * 4, expected[0][1], expected[0][2]], ('native', case)
        broken = bytearray(retail)
        assert broken[0x40:0x44] == bytes.fromhex('8c420004')
        broken[0x43] = 0x08  # Return word 2 instead of word 1.
        words = {BLOCK_A: [1, 2, 3, 4], BLOCK_B: [5, 6, 7, 8]}
        assert mips(bytes(broken), 1.0, 2.0, 3, words, False) != oracle(1.0, 2.0, 3, words, False)
    report = {'function': 'func_80048CA4', 'bytes': SIZE, 'byte_matching': candidate == retail,
              'fixtures': 256, 'executions': 768, 'mutations_rejected': 1,
              'source': str(source.relative_to(ROOT)),
              'source_sha256': hashlib.sha256(source.read_bytes()).hexdigest(),
              'scope': 'Finite float32 inputs within s32 range; callee is a controlled double.'}
    path = ROOT / 'build/reports/record_query_wrapper.json'
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(json.dumps(report, indent=2) + '\n')
    print(json.dumps(report, indent=2))


if __name__ == '__main__':
    main()
