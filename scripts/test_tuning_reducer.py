#!/usr/bin/env python3
"""Check the tuning reducer against retail MIPS and an independent callback oracle."""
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
from test_tuning_sample_batch import f32, packed
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "scripts"))
from c_modules import function_source, resolve_includes  # functions merged into modules

ROOT = Path(__file__).resolve().parents[1]
ENTRY, CALL, STOP, STACK = 0x80031DE4, 0x80046964, 0x80700000, 0x807FF000
TABLE, OBJECTS, VALUES = 0x800D5310, 0x80103BF0, 0x8012C498
COUNT, STRIDE = 8, 0x2F4 // 4


def signed(value):
    return c.c_int32(value).value


def mutation(values, index, step, case):
    if case & 1:
        values[index * 6 + step] ^= 0x7FFFFFFF
    if case & 2 and step < 4:
        values[index * 6 + step + 1] ^= 0x12345678


def oracle(table, objects, initial, index, samples, case):
    out, calls = initial.copy(), []
    out[index * 6] = objects[table[index] * STRIDE + 0x2C8 // 4]
    for step in range(1, 5):
        amount = int(f32(f32(f32(signed(out[index * 6 + step])) * f32(.17776)) + f32(.001)))
        calls.append(amount & 0xFFFFFFFF)
        mutation(out, index, step, case)
        current = signed(out[index * 6 + step])
        fixed = int(f32(f32(current) * f32(.13)))
        remaining = signed(current - samples[step - 1] - fixed)
        out[index * 6 + step] = max(0, remaining)
    return out, calls


def mips(code, table, objects, initial, index, samples, case):
    mu = Uc(UC_ARCH_MIPS, UC_MODE_MIPS32 | UC_MODE_BIG_ENDIAN)
    mu.mem_map(0, 0x800000)
    mu.mem_write(ENTRY & 0x1FFFFFFF, code)
    mu.mem_write(CALL & 0x1FFFFFFF, bytes.fromhex('03e0000800000000'))
    for address, data in ((TABLE, table), (OBJECTS, objects), (VALUES, initial)):
        mu.mem_write(address & 0x1FFFFFFF, packed(data))
    mu.reg_write(r.UC_MIPS_REG_A0, index)
    mu.reg_write(r.UC_MIPS_REG_SP, STACK)
    mu.reg_write(r.UC_MIPS_REG_RA, STOP)
    saved = {reg: 0x12345678 + reg for reg in
             (r.UC_MIPS_REG_S0, r.UC_MIPS_REG_S1, r.UC_MIPS_REG_F20,
              r.UC_MIPS_REG_F21, r.UC_MIPS_REG_F22, r.UC_MIPS_REG_F23,
              r.UC_MIPS_REG_F24, r.UC_MIPS_REG_F25)}
    for reg, value in saved.items():
        mu.reg_write(reg, value)
    calls = []

    def callback(uc, pc, size, unused):
        if pc != CALL:
            return
        calls.append(uc.reg_read(r.UC_MIPS_REG_A0))
        step = len(calls)
        data = list(struct.unpack('>48I', uc.mem_read(VALUES & 0x1FFFFFFF, 192)))
        mutation(data, index, step, case)
        uc.mem_write(VALUES & 0x1FFFFFFF, packed(data))
        uc.reg_write(r.UC_MIPS_REG_V0, samples[step - 1] & 0xFFFFFFFF)
        for reg in (r.UC_MIPS_REG_A0, r.UC_MIPS_REG_A1, r.UC_MIPS_REG_V1, r.UC_MIPS_REG_F0):
            uc.reg_write(reg, 0x23456789)

    mu.hook_add(UC_HOOK_CODE, callback)
    mu.emu_start(ENTRY, STOP, count=500)
    assert mu.reg_read(r.UC_MIPS_REG_PC) == STOP and mu.reg_read(r.UC_MIPS_REG_SP) == STACK
    assert all(mu.reg_read(reg) == value for reg, value in saved.items())
    assert bytes(mu.mem_read(TABLE & 0x1FFFFFFF, len(table) * 4)) == packed(table)
    assert bytes(mu.mem_read(OBJECTS & 0x1FFFFFFF, len(objects) * 4)) == packed(objects)
    return list(struct.unpack('>48I', mu.mem_read(VALUES & 0x1FFFFFFF, 192))), calls


def main():
    draft = ROOT / 'src/nonmatching/state/func_80031DE4.c'
    source = function_source("func_80031DE4")
    if 'OFFROAD_GAS_EXACT' in source.read_text():
        source = draft
    build = ROOT / 'build/asm-differ/func_80031DE4'
    assert source.read_bytes() == (build / 'source.c').read_bytes()
    rom = (ROOT / 'baseroms/offroad.us.z64').read_bytes()
    retail = rom[0x329E4:0x32B10]
    compiled = (build / 'candidate.full.bin').read_bytes()
    assert compiled[:300] == retail and not any(compiled[300:])
    rng = random.Random(ENTRY)
    with tempfile.TemporaryDirectory(prefix='offroad-reducer-') as temporary:
        so = Path(temporary) / 'test.so'
        shim = f'#include <stddef.h>\n#include "{source}"\nu32 D_800D5310[8]; Racer D_80103BF0[8]; s32 D_8012C498[8][6];\n'
        shim += 'const unsigned long racer_size = sizeof(Racer), nitro_offset = offsetof(Racer, nitroCount);\n'
        shim += 's32 (*hook)(u32); s32 func_80046964(u32 x) {return hook(x);}\n'
        subprocess.run(['gcc', '-shared', '-fPIC', '-O2', '-Wall', '-Wextra', '-Werror',
                        '-fno-strict-aliasing', '-ffp-contract=off', '-DOFFROAD_HOST_TEST',
                        '-I', str(ROOT / 'include'), '-x', 'c', '-', '-o', str(so)],
                       input=shim, text=True, check=True)
        lib = c.CDLL(str(so))
        native_table = (c.c_uint32 * COUNT).in_dll(lib, 'D_800D5310')
        racer_size = c.c_ulong.in_dll(lib, 'racer_size').value
        nitro_offset = c.c_ulong.in_dll(lib, 'nitro_offset').value
        native_objects = (c.c_uint8 * (COUNT * racer_size)).in_dll(lib, 'D_80103BF0')
        native_values = (c.c_uint32 * (COUNT * 6)).in_dll(lib, 'D_8012C498')
        fn = lib.func_80031DE4
        fn.argtypes, fn.restype = [c.c_uint32], None
        for case in range(256):
            index = case % COUNT
            table = [rng.randrange(COUNT) for _ in range(COUNT)]
            objects = [rng.getrandbits(32) for _ in range(COUNT * STRIDE)]
            values = [rng.getrandbits(32) for _ in range(COUNT * 6)]
            edges = [0, 1, 0xFFFFFFFF, 0x7FFFFFFF, 0x80000000, 1000]
            values[index * 6 + 1:index * 6 + 5] = [edges[(case + i) % len(edges)] for i in range(4)]
            samples = [signed(rng.getrandbits(32)) for _ in range(4)]
            expected = oracle(table, objects, values, index, samples, case)
            for code in (retail, compiled[:300]):
                assert mips(code, table, objects, values, index, samples, case) == expected, case
            image = bytearray(rng.getrandbits(8) for _ in range(COUNT * racer_size))
            for i in range(COUNT):
                struct.pack_into('=I', image, i * racer_size + nitro_offset, objects[i * STRIDE + 0x2C8 // 4])
            native_table[:], native_objects[:], native_values[:] = table, image, values
            calls = []

            @c.CFUNCTYPE(c.c_int32, c.c_uint32)
            def hook(value):
                calls.append(value)
                data = list(native_values)
                mutation(data, index, len(calls), case)
                native_values[:] = data
                return samples[len(calls) - 1]

            c.c_void_p.in_dll(lib, 'hook').value = c.cast(hook, c.c_void_p).value
            fn(index)
            assert (list(native_values), calls) == expected, case
            assert list(native_table) == table and bytes(native_objects) == image
        broken = bytearray(compiled[:300])
        broken[0xE8 + 3] ^= 2  # subu -> addu at 80031ECC
        assert mips(bytes(broken), table, objects, values, index, samples, case) != expected
    report = dict(cases=256, executions=768, mutations_detected=1,
                  source_sha256=hashlib.sha256(source.read_bytes()).hexdigest(),
                  scope='Synthetic tables, signed boundary values, callback mutations and return values; no sample-generator internals.')
    output = ROOT / 'build/reports/tuning_reducer.json'
    output.parent.mkdir(parents=True, exist_ok=True)
    output.write_text(json.dumps(report, indent=2) + '\n')
    print(json.dumps(report, indent=2))


if __name__ == '__main__':
    main()
