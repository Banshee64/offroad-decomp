#!/usr/bin/env python3
"""Compare relative projection C and MIPS against an independent memory oracle."""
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
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "scripts"))
from c_modules import function_source, resolve_includes  # functions merged into modules

ROOT = Path(__file__).resolve().parents[1]
ENTRY, SIZE, CALL = 0x8004A4A8, 148, 0x80042868
ARENA, STACK, STOP = 0x80200000, 0x807FF000, 0x80700000


def pack(words):
    return struct.pack('>' + 'I' * len(words), *words)


def float_bits(value):
    return struct.unpack('>I', struct.pack('>f', value))[0]


def mutate(words, step, mode):
    if mode & 1:
        words[15] ^= 0x7FFFFFFF
        words[17] ^= 0x12345678
    if mode & 2:
        words[32 + 6] = float_bits(step * 1.25)
        words[32 + 7] = float_bits(step * -3.5)


def oracle(initial, outputs, returns, mode):
    words, calls = initial.copy(), []
    for step, index in enumerate((8, 6), 1):
        calls.append([words[32 + index], words[32 + 7]])
        mutate(words, step, mode)
    a = c.c_int32(returns[0] - words[15]).value
    b = c.c_int32(returns[1] - words[17]).value
    words[outputs[0]] = float_bits(a)
    words[outputs[1]] = float_bits(b)
    return words, calls


def mips(code, initial, outputs, returns, mode):
    mu = Uc(UC_ARCH_MIPS, UC_MODE_MIPS32 | UC_MODE_BIG_ENDIAN)
    mu.mem_map(0, 0x800000)
    mu.mem_write(ENTRY & 0x1FFFFFFF, code)
    mu.mem_write(CALL & 0x1FFFFFFF, bytes.fromhex('03e0000800000000'))
    mu.mem_write(ARENA & 0x1FFFFFFF, pack(initial))
    for reg, value in ((r.UC_MIPS_REG_A0, ARENA), (r.UC_MIPS_REG_A1, ARENA + 128),
                       (r.UC_MIPS_REG_A2, ARENA + outputs[0] * 4),
                       (r.UC_MIPS_REG_A3, ARENA + outputs[1] * 4),
                       (r.UC_MIPS_REG_SP, STACK), (r.UC_MIPS_REG_RA, STOP)):
        mu.reg_write(reg, value)
    saved = {reg: 0x13570000 + reg for reg in
             (r.UC_MIPS_REG_S0, r.UC_MIPS_REG_S1, r.UC_MIPS_REG_S2, r.UC_MIPS_REG_S3)}
    for reg, value in saved.items():
        mu.reg_write(reg, value)
    calls = []

    def callback(uc, pc, size, unused):
        if pc != CALL:
            return
        calls.append([uc.reg_read(r.UC_MIPS_REG_F12), uc.reg_read(r.UC_MIPS_REG_F14)])
        words = list(struct.unpack('>96I', uc.mem_read(ARENA & 0x1FFFFFFF, 384)))
        mutate(words, len(calls), mode)
        uc.mem_write(ARENA & 0x1FFFFFFF, pack(words))
        uc.reg_write(r.UC_MIPS_REG_V0, returns[len(calls) - 1])
        for reg in (r.UC_MIPS_REG_A0, r.UC_MIPS_REG_A1, r.UC_MIPS_REG_A2,
                    r.UC_MIPS_REG_A3, r.UC_MIPS_REG_V1, r.UC_MIPS_REG_F0):
            uc.reg_write(reg, 0x12345678)

    mu.hook_add(UC_HOOK_CODE, callback)
    mu.emu_start(ENTRY, STOP, count=200)
    assert mu.reg_read(r.UC_MIPS_REG_PC) == STOP
    assert mu.reg_read(r.UC_MIPS_REG_SP) == STACK
    assert all(mu.reg_read(reg) == value for reg, value in saved.items())
    return list(struct.unpack('>96I', mu.mem_read(ARENA & 0x1FFFFFFF, 384))), calls


HARNESS = r'''
#include <stdint.h>
#include <string.h>
static uint32_t *arena, result[2], trace[4], mode, step;
extern void func_8004A4A8(uint32_t *, float *, float *, float *);
int32_t func_80042868(float a, float b) {
    float x, y;
    memcpy(trace + step * 2, &a, 4);
    memcpy(trace + step * 2 + 1, &b, 4);
    ++step;
    if (mode & 1) { arena[15] ^= 0x7FFFFFFF; arena[17] ^= 0x12345678; }
    if (mode & 2) {
        x = step * 1.25f; y = step * -3.5f;
        memcpy(arena + 38, &x, 4); memcpy(arena + 39, &y, 4);
    }
    return (int32_t)result[step - 1];
}
void run(uint32_t *words, uint32_t out1, uint32_t out2,
         uint32_t ret1, uint32_t ret2, uint32_t flags, uint32_t *calls) {
    arena = words; result[0] = ret1; result[1] = ret2; mode = flags; step = 0;
    func_8004A4A8(words, (float *)(words + 32),
                  (float *)(words + out1), (float *)(words + out2));
    memcpy(calls, trace, sizeof(trace)); calls[4] = step;
}
'''


def main():
    active = function_source("func_8004A4A8")
    source = active if 'OFFROAD_GAS_EXACT' not in active.read_text() else ROOT / 'src/nonmatching/state/func_8004A4A8.c'
    build = ROOT / 'build/asm-differ/func_8004A4A8'
    assert source.read_bytes() == (build / 'source.c').read_bytes()
    full = (build / 'candidate.full.bin').read_bytes()
    retail = (ROOT / 'baseroms/offroad.us.z64').read_bytes()[ENTRY - 0x80000000 + 0xC00:ENTRY - 0x80000000 + 0xC00 + SIZE]
    assert len(full) >= SIZE and not any(full[SIZE:])
    assert full[:SIZE] == retail
    rng = random.Random(0x4A4A8)
    with tempfile.TemporaryDirectory(prefix='offroad-projection-') as temp:
        wrapper, shared = Path(temp) / 'harness.c', Path(temp) / 'test.so'
        wrapper.write_text(HARNESS)
        subprocess.run(['cc', '-shared', '-fPIC', '-O2', '-Wall', '-Wextra', '-Werror',
                        '-fno-strict-aliasing', '-ffp-contract=off', '-DOFFROAD_HOST_TEST',
                        '-I', str(ROOT / 'include'), str(source), str(wrapper), '-o', str(shared)], check=True)
        lib = c.CDLL(str(shared))
        lib.run.argtypes = [c.POINTER(c.c_uint32)] + [c.c_uint32] * 5 + [c.POINTER(c.c_uint32)]
        for case in range(256):
            words = [rng.getrandbits(32) for _ in range(96)]
            for i in range(32, 64):
                words[i] = float_bits(rng.uniform(-10000, 10000))
            outputs = ((80, 81), (80, 80), (15, 17), (17, 15), (38, 39), (39, 39))[case % 6]
            edges = [0, 1, 0xFFFFFFFF, 0x7FFFFFFF, 0x80000000, 0x1000001]
            returns = [edges[case % 6], edges[(case // 6) % 6]] if case < 36 else [rng.getrandbits(32), rng.getrandbits(32)]
            expected = oracle(words, outputs, returns, case & 3)
            assert mips(retail, words, outputs, returns, case & 3) == expected, ('retail', case)
            assert mips(full[:SIZE], words, outputs, returns, case & 3) == expected, ('candidate', case)
            arena, trace = (c.c_uint32 * 96)(*words), (c.c_uint32 * 5)()
            lib.run(arena, *outputs, *returns, case & 3, trace)
            assert trace[4] == 2
            assert (list(arena), [list(trace[:2]), list(trace[2:4])]) == expected, ('native', case)
        broken = bytearray(retail)
        broken[0x4C + 3] ^= 2  # First wrapped subtraction changed to addition.
        words = [float_bits(1)] * 96
        assert mips(bytes(broken), words, (80, 81), [1234, 5678], 0) != oracle(words, (80, 81), [1234, 5678], 0)
    report = {'function': 'func_8004A4A8', 'bytes': SIZE, 'matching': True,
              'fixtures': 256, 'executions': 768, 'mutations_rejected': 1,
              'source_sha256': hashlib.sha256(source.read_bytes()).hexdigest()}
    path = ROOT / 'build/reports/relative_projection.json'
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(json.dumps(report, indent=2) + '\n')
    print(json.dumps(report, indent=2))


if __name__ == '__main__':
    main()
