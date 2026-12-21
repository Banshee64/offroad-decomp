#!/usr/bin/env python3
"""Check component conversion with stateful callbacks in C and retail MIPS."""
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
from test_relative_projection import pack, float_bits
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "scripts"))
from c_modules import function_source, resolve_includes  # functions merged into modules

ROOT = Path(__file__).resolve().parents[1]
ENTRY, SIZE = 0x8004A53C, 260
PROJECT, ROUND, FACTOR = 0x8004A4A8, 0x8002837C, 0x80042A30
ARENA, STACK, STOP = 0x80200000, 0x807FF000, 0x80700000
SCALE = 2.0 ** -30


def floating(bits):
    return struct.unpack('>f', struct.pack('>I', bits))[0]


def f32(value):
    return floating(float_bits(value))


def mutate_pair(pair, step, mode):
    if mode & 1:
        pair[0] = float_bits(f32(floating(pair[0]) + step * 0.125))
        pair[1] = float_bits(f32(floating(pair[1]) - step * 0.25))


def oracle(initial, coordinates, returns, factor, mode):
    words, calls = initial.copy(), [0]
    pair = [float_bits(f32(floating(x) * SCALE)) for x in coordinates]
    for index in range(2):
        calls.extend([index + 1, pair[index]])
        mutate_pair(pair, index + 1, mode)
        if mode & 2:
            words[51] ^= 0x12345678
    value = c.c_int32(words[51]).value
    pair = [float_bits(f32(f32(floating(pair[i]) - f32(c.c_int32(returns[i]).value)) * SCALE)) for i in range(2)]
    calls.extend([3, float_bits(value), *pair])
    mutate_pair(pair, 3, mode)
    if mode & 2:
        words[51] ^= 0x76543210
    words[41] = float_bits(f32(floating(pair[0]) * floating(factor)))
    words[43] = float_bits(f32(floating(pair[1]) * floating(factor)))
    return words, calls, value & 0xFFFFFFFF


def mips(code, initial, coordinates, returns, factor, mode):
    mu = Uc(UC_ARCH_MIPS, UC_MODE_MIPS32 | UC_MODE_BIG_ENDIAN)
    mu.mem_map(0, 0x800000)
    mu.mem_write(ENTRY & 0x1FFFFFFF, code)
    for address in (PROJECT, ROUND, FACTOR):
        mu.mem_write(address & 0x1FFFFFFF, bytes.fromhex('03e0000800000000'))
    mu.mem_write(ARENA & 0x1FFFFFFF, pack(initial))
    for reg, value in ((r.UC_MIPS_REG_A0, ARENA), (r.UC_MIPS_REG_A1, ARENA + 128),
                       (r.UC_MIPS_REG_SP, STACK), (r.UC_MIPS_REG_RA, STOP)):
        mu.reg_write(reg, value)
    saved = {reg: 0x12340000 + reg for reg in
             (r.UC_MIPS_REG_S0, r.UC_MIPS_REG_S1, r.UC_MIPS_REG_F20, r.UC_MIPS_REG_F21)}
    for reg, value in saved.items():
        mu.reg_write(reg, value)
    calls, pointers, rounds = [], [], []

    def readword(address):
        return struct.unpack('>I', mu.mem_read(address & 0x1FFFFFFF, 4))[0]

    def callback(uc, pc, size, unused):
        if pc == PROJECT:
            assert uc.reg_read(r.UC_MIPS_REG_A0) == ARENA
            assert uc.reg_read(r.UC_MIPS_REG_A1) == ARENA + 128
            pointers.extend([uc.reg_read(r.UC_MIPS_REG_A2), uc.reg_read(r.UC_MIPS_REG_A3)])
            assert pointers == [STACK - 0x20, STACK - 0x1C]
            for address, value in zip(pointers, coordinates):
                uc.mem_write(address & 0x1FFFFFFF, pack([value]))
            calls.append(0)
        elif pc == ROUND:
            index = len(rounds)
            assert uc.reg_read(r.UC_MIPS_REG_A0) == pointers[index]
            calls.extend([index + 1, readword(pointers[index])])
            pair = [readword(p) for p in pointers]
            mutate_pair(pair, index + 1, mode)
            for p, value in zip(pointers, pair):
                uc.mem_write(p & 0x1FFFFFFF, pack([value]))
            if mode & 2:
                address = ARENA + 51 * 4
                uc.mem_write(address & 0x1FFFFFFF, pack([readword(address) ^ 0x12345678]))
            uc.reg_write(r.UC_MIPS_REG_V0, returns[index])
            rounds.append(index)
        elif pc == FACTOR:
            pair = [readword(p) for p in pointers]
            calls.extend([3, uc.reg_read(r.UC_MIPS_REG_F12), *pair])
            mutate_pair(pair, 3, mode)
            for p, value in zip(pointers, pair):
                uc.mem_write(p & 0x1FFFFFFF, pack([value]))
            if mode & 2:
                address = ARENA + 51 * 4
                uc.mem_write(address & 0x1FFFFFFF, pack([readword(address) ^ 0x76543210]))
            uc.reg_write(r.UC_MIPS_REG_F0, factor)
            uc.reg_write(r.UC_MIPS_REG_V0, 0xFEDCBA98)
        else:
            return
        for reg in (r.UC_MIPS_REG_A0, r.UC_MIPS_REG_A1, r.UC_MIPS_REG_A2,
                    r.UC_MIPS_REG_A3, r.UC_MIPS_REG_V1):
            uc.reg_write(reg, 0x12345678)

    mu.hook_add(UC_HOOK_CODE, callback)
    mu.emu_start(ENTRY, STOP, count=400)
    assert mu.reg_read(r.UC_MIPS_REG_PC) == STOP
    assert mu.reg_read(r.UC_MIPS_REG_SP) == STACK
    assert all(mu.reg_read(reg) == value for reg, value in saved.items())
    return list(struct.unpack('>96I', mu.mem_read(ARENA & 0x1FFFFFFF, 384))), calls, mu.reg_read(r.UC_MIPS_REG_V0)


HARNESS = r'''
#include <stdint.h>
#include <string.h>
static uint32_t *arena, coords[2], ret[2], scale, mode, step, trace[16], used;
static float *pair[2];
extern int32_t func_8004A53C(uint32_t *, float *);
static uint32_t bits(float f) { uint32_t b; memcpy(&b, &f, 4); return b; }
static void mutate(unsigned n) {
    if (mode & 1) { *pair[0] += n * .125f; *pair[1] -= n * .25f; }
}
void func_8004A4A8(uint32_t *object, float *vector, float *a, float *b) {
    (void)object; (void)vector; pair[0] = a; pair[1] = b;
    memcpy(a, coords, 4); memcpy(b, coords + 1, 4); trace[used++] = 0;
}
int32_t func_8002837C(float *p) {
    unsigned i = step++;
    trace[used++] = i + 1; trace[used++] = bits(*p);
    mutate(i + 1); if (mode & 2) arena[51] ^= 0x12345678;
    return (int32_t)ret[i];
}
float func_80042A30(float value) {
    float f;
    trace[used++] = 3; trace[used++] = bits(value);
    trace[used++] = bits(*pair[0]); trace[used++] = bits(*pair[1]);
    mutate(3); if (mode & 2) arena[51] ^= 0x76543210;
    memcpy(&f, &scale, 4); return f;
}
uint32_t run(uint32_t *words, uint32_t *inputs, uint32_t *out) {
    uint32_t answer;
    arena = words; memcpy(coords, inputs, 8); memcpy(ret, inputs + 2, 8);
    scale = inputs[4]; mode = inputs[5]; step = used = 0;
    answer = (uint32_t)func_8004A53C(words, (float *)(words + 32));
    memcpy(out, trace, used * 4); out[15] = used; return answer;
}
'''


def main():
    active = function_source("func_8004A53C")
    source = active if 'OFFROAD_GAS_EXACT' not in active.read_text() else ROOT / 'src/nonmatching/state/func_8004A53C.c'
    build = ROOT / 'build/asm-differ/func_8004A53C'
    assert source.read_bytes() == (build / 'source.c').read_bytes()
    full = (build / 'candidate.full.bin').read_bytes()
    offset = ENTRY - 0x80000000 + 0xC00
    retail = (ROOT / 'baseroms/offroad.us.z64').read_bytes()[offset:offset + SIZE]
    assert len(full) >= SIZE and not any(full[SIZE:]) and full[:SIZE] == retail
    rng = random.Random(0x4A53C)
    with tempfile.TemporaryDirectory(prefix='offroad-components-') as temp:
        wrapper, shared = Path(temp) / 'harness.c', Path(temp) / 'test.so'
        wrapper.write_text(HARNESS)
        subprocess.run(['cc', '-shared', '-fPIC', '-O2', '-Wall', '-Wextra', '-Werror',
                        '-fno-strict-aliasing', '-ffp-contract=off', '-DOFFROAD_HOST_TEST',
                        '-I', str(ROOT / 'include'), str(source), str(wrapper), '-o', str(shared)], check=True)
        lib = c.CDLL(str(shared))
        lib.run.argtypes = [c.POINTER(c.c_uint32)] * 3
        lib.run.restype = c.c_uint32
        for case in range(256):
            words = [rng.getrandbits(32) for _ in range(96)]
            words[51] = [0, 1, 0xFFFFFFFF, 0x7FFFFFFF, 0x80000000, 0x1000001][case % 6]
            coordinates = [float_bits(rng.uniform(-2**40, 2**40)) for _ in range(2)]
            returns = [rng.getrandbits(32) for _ in range(2)]
            factor = float_bits([0.0, -0.0, 1.0, -1.0, 0.125, 32768.0][case % 6])
            expected = oracle(words, coordinates, returns, factor, case & 3)
            assert mips(retail, words, coordinates, returns, factor, case & 3) == expected, ('retail', case)
            assert mips(full[:SIZE], words, coordinates, returns, factor, case & 3) == expected, ('candidate', case)
            arena, inputs, trace = (c.c_uint32 * 96)(*words), (c.c_uint32 * 6)(*coordinates, *returns, factor, case & 3), (c.c_uint32 * 16)()
            result = lib.run(arena, inputs, trace)
            assert (list(arena), list(trace[:trace[15]]), result) == expected, ('native', case)
        broken = bytearray(retail)
        broken[0x70 + 3] ^= 1  # Change first subtraction to addition.
        words = [1] * 96
        assert mips(bytes(broken), words, [float_bits(100), float_bits(200)], [10, 20], float_bits(1), 0) != oracle(words, [float_bits(100), float_bits(200)], [10, 20], float_bits(1), 0)
    report = {'function': 'func_8004A53C', 'bytes': SIZE, 'matching': True,
              'fixtures': 256, 'executions': 768, 'mutations_rejected': 1,
              'source_sha256': hashlib.sha256(source.read_bytes()).hexdigest()}
    path = ROOT / 'build/reports/projection_components.json'
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(json.dumps(report, indent=2) + '\n')
    print(json.dumps(report, indent=2))


if __name__ == '__main__':
    main()
