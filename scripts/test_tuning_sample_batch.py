#!/usr/bin/env python3
"""Validate unsigned tuning conversions and sample wrappers, including pools."""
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
from audit_compiler_pools import POOL_PAYLOAD_SIZES

ROOT = Path(__file__).resolve().parents[1]
BASE, STOP, STACK = 0x100000, 0x80700000, 0x807FF000
TARGETS = {0x80031B08: (404, 0x80087798, 40),
           0x80046814: (116, 0x800879D0, 8), 0x80046964: (116, 0x800879D8, 8)}


def f32(x):
    return struct.unpack('>f', struct.pack('>f', x))[0]


def bits(x):
    return struct.unpack('>I', struct.pack('>f', x))[0]


def floating(x):
    return struct.unpack('>f', struct.pack('>I', x))[0]


def packed(data):
    return struct.pack('>%dI' % len(data), *data)


def tuning_oracle(initial, source):
    out = initial.copy()
    out[0x2C8 // 4] = out[source]
    for field, index, coefficient in ((0x2D0, 4, 0.06), (0x2CC, 3, 0.085),
                                       (0x2DC, 3, -0.04), (0x2D8, 1, 0.015)):
        product = f32(f32(out[source + index]) * f32(abs(coefficient)))
        old = floating(out[field // 4])
        out[field // 4] = bits(f32(old + product if coefficient > 0 else old - product))
    out[0x2E4 // 4] = bits(f32(f32(out[source + 2]) * floating(0x40162FC9)))
    if floating(out[0x2DC // 4]) < 0.5:
        out[0x2DC // 4] = bits(0.5)
    return packed(out)


def run_mips(entry, code, rom, initial, source, limit, sample):
    mu = Uc(UC_ARCH_MIPS, UC_MODE_MIPS32 | UC_MODE_BIG_ENDIAN)
    mu.mem_map(0, 0x800000)
    mu.mem_write(0, rom[0xC00:0x90C00])
    mu.mem_write(entry & 0x1FFFFFFF, code)
    mu.mem_write(BASE, packed(initial))
    mu.reg_write(r.UC_MIPS_REG_A0, BASE if entry == 0x80031B08 else limit)
    mu.reg_write(r.UC_MIPS_REG_A1, BASE + source * 4)
    mu.reg_write(r.UC_MIPS_REG_SP, STACK)
    mu.reg_write(r.UC_MIPS_REG_RA, STOP)
    mu.reg_write(r.UC_MIPS_REG_F20, bits(13.5))
    callback = 0x80046738 if entry == 0x80046814 else 0x80046888
    mu.mem_write(callback & 0x1FFFFFFF, bytes.fromhex('03e0000800000000'))
    events = []

    def hook(uc, pc, size, unused):
        if pc == callback:
            events.append(pc)
            for reg in (r.UC_MIPS_REG_A0, r.UC_MIPS_REG_A1, r.UC_MIPS_REG_V0, r.UC_MIPS_REG_V1):
                uc.reg_write(reg, 0x12345678)
            uc.reg_write(r.UC_MIPS_REG_F0, bits(sample))

    mu.hook_add(UC_HOOK_CODE, hook)
    mu.emu_start(entry, STOP, count=400)
    assert mu.reg_read(r.UC_MIPS_REG_PC) == STOP
    assert mu.reg_read(r.UC_MIPS_REG_SP) == STACK
    assert mu.reg_read(r.UC_MIPS_REG_F20) == bits(13.5)
    result = mu.reg_read(r.UC_MIPS_REG_V0)
    return bytes(mu.mem_read(BASE, len(initial) * 4)), result, events


def main():
    rom = (ROOT / 'baseroms/offroad.us.z64').read_bytes()
    rng = random.Random(0x31B08)
    hashes, pool_checks, mutations = {}, {}, 0
    with tempfile.TemporaryDirectory(prefix='offroad-tuning-') as temp:
        shim = '\n'.join('#include "src/c_targets/func_%08X.c"' % entry for entry in TARGETS)
        shim += '\nfloat sample; unsigned calls, channel;\n'
        shim += 'float func_80046738(void){calls++;channel=0;return sample;}\n'
        shim += 'float func_80046888(void){calls++;channel=1;return sample;}\n'
        library = Path(temp) / 'tuning.so'
        subprocess.run(['gcc', '-shared', '-fPIC', '-O2', '-Wall', '-Wextra', '-Werror',
                        '-fno-strict-aliasing', '-ffp-contract=off', '-DOFFROAD_HOST_TEST',
                        '-I', str(ROOT / 'include'), '-I', str(ROOT), '-x', 'c', '-',
                        '-o', str(library)], input=shim, text=True, check=True)
        lib = c.CDLL(str(library))
        for entry, (size, pool_address, pool_size) in TARGETS.items():
            name = 'func_%08X' % entry
            assert POOL_PAYLOAD_SIZES[name] == pool_size
            source_path = ROOT / ('src/c_targets/' + name + '.c')
            build = ROOT / ('build/asm-differ/' + name)
            assert source_path.read_bytes() == (build / 'source.c').read_bytes()
            hashes[name] = hashlib.sha256(source_path.read_bytes()).hexdigest()
            offset = entry - 0x80000000 + 0xC00
            retail = rom[offset:offset + size]
            compiled = (build / 'candidate.full.bin').read_bytes()
            assert compiled[:size] == retail and not any(compiled[size:])
            pool_file = Path(temp) / (name + '.rodata')
            subprocess.run(['mips64-elf-objcopy', '--dump-section', '.rodata=' + str(pool_file),
                            str(build / 'candidate.kmc.o'), str(Path(temp) / 'pool-copy.o')], check=True)
            pool = pool_file.read_bytes()
            at = pool_address - 0x80000000 + 0xC00
            assert pool[:pool_size] == rom[at:at + pool_size] == struct.pack('>d', 4294967296.) * (pool_size // 8)
            assert not any(pool[pool_size:])
            pool_checks[name] = pool_size
            fn = getattr(lib, name)
            fn.argtypes = [c.c_void_p, c.c_void_p] if entry == 0x80031B08 else [c.c_uint32]
            fn.restype = None if entry == 0x80031B08 else c.c_int32
            for case in range(256):
                initial = [rng.getrandbits(32) for _ in range(512)]
                for field in range(0x2C8 // 4, 0x2E8 // 4):
                    initial[field] = bits(f32(rng.uniform(-10, 10)))
                source = [256, 0x2C8 // 4, 0x2D0 // 4][case % 3]
                edge = [0, 1, 0xFFFFFF, 0x1000001, 0x7FFFFFFF, 0x80000000, 0xFFFFFFFF]
                for index in range(5):
                    # Alias fixtures keep preexisting float fields finite.
                    initial[source + index] = edge[(case + index) % 7] if source == 256 else [0, 1, 0x3F800000, 0xBF000000][(case + index) % 4]
                limit = edge[case % 7] if case < 64 else rng.getrandbits(32)
                sample = f32([-.49, -.1, -0., 0., .1, .49][case % 6])
                expected = tuning_oracle(initial, source) if entry == 0x80031B08 else packed(initial)
                result = int(abs(f32(f32(f32(limit) + f32(.99999)) * sample)))
                for code in (retail, compiled[:size]):
                    actual, returned, events = run_mips(entry, code, rom, initial, source, limit, sample)
                    assert actual == expected, (name, case, 'memory')
                    assert len(events) == (entry != 0x80031B08)
                    if entry != 0x80031B08:
                        assert returned == result, (name, case, returned, result)
                arena = (c.c_uint32 * 512)(*initial)
                c.c_float.in_dll(lib, 'sample').value = sample
                c.c_uint32.in_dll(lib, 'calls').value = 0
                returned = fn(c.addressof(arena), c.addressof(arena) + source * 4) if entry == 0x80031B08 else fn(limit)
                assert packed(list(arena)) == expected, (name, case, 'native')
                assert c.c_uint32.in_dll(lib, 'calls').value == (entry != 0x80031B08)
                if entry != 0x80031B08:
                    assert returned == result
                    assert c.c_uint32.in_dll(lib, 'channel').value == (entry == 0x80046964)
                if case == 10:
                    bad = bytearray(retail)
                    mutation_offset = 0 if entry == 0x80031B08 else 0x44
                    word = int.from_bytes(bad[mutation_offset:mutation_offset + 4], 'big')
                    bad[mutation_offset:mutation_offset + 4] = (word ^ 4).to_bytes(4, 'big')
                    actual, returned, _ = run_mips(entry, bytes(bad), rom, initial, source, limit, sample)
                    assert actual != expected if entry == 0x80031B08 else returned != result
                    mutations += 1
    report = dict(cases=768, executions=2304, mutations_detected=mutations,
                  source_sha256=hashes, verified_pool_bytes=pool_checks,
                  scope='Finite floats, full-u32 conversion boundaries, separate/overlapping tuning values, stubbed sample callbacks, safe float-to-s32 ranges. No hardware or exceptional-float claim.')
    path = ROOT / 'build/reports/tuning_sample_batch.json'
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(json.dumps(report, indent=2) + '\n')
    print(json.dumps(report, indent=2))


if __name__ == '__main__':
    main()
