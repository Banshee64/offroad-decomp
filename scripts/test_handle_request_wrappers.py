#!/usr/bin/env python3
"""Compare 80046A50/80046AD4 C and MIPS against an independent argument oracle.

Both wrappers resolve a handle through 800469E0 and, unless it is -1, call
8004DC50 with nine arguments. Callees are controlled doubles.
"""
import ctypes as c
import hashlib
import json
import random
import struct
import subprocess
import sys
import tempfile
from pathlib import Path
from unicorn import Uc, UC_ARCH_MIPS, UC_MODE_MIPS32, UC_MODE_BIG_ENDIAN, UC_HOOK_CODE
from unicorn import mips_const as r

ROOT = Path(__file__).resolve().parents[1]
LOOKUP, REQUEST = 0x800469E0, 0x8004DC50
ARENA, STACK, STOP = 0x80200000, 0x807FF000, 0x80700000
FUNCS = {'func_80046A50': (0x80046A50, 132), 'func_80046AD4': (0x80046AD4, 164)}


def s16(value):
    value &= 0xFFFF
    return value - 0x10000 if value & 0x8000 else value


def s32(value):
    value &= 0xFFFFFFFF
    return value - 0x100000000 if value & 0x80000000 else value


def oracle(name, handle, value, field):
    if handle == -1:
        return []
    if name == 'func_80046A50':
        quotient = int(value / 3)  # C division truncates toward zero.
        return [[handle, s16(value), s16(quotient), 2, 1, 1, 1, 1, 1]]
    if field < 16:
        return []
    level = min(field - 15, 150)
    return [[handle, 60, s16(int(level / 8) + 2), 3, 1, 1, 1, 4, 4]]


def mips(code, entry, handle, value, field):
    mu = Uc(UC_ARCH_MIPS, UC_MODE_MIPS32 | UC_MODE_BIG_ENDIAN)
    mu.mem_map(0, 0x800000)
    mu.mem_write(entry & 0x1FFFFFFF, code)
    for stub in (LOOKUP, REQUEST):
        mu.mem_write(stub & 0x1FFFFFFF, bytes.fromhex('03e0000800000000'))
    mu.mem_write((ARENA + 0x104) & 0x1FFFFFFF, struct.pack('>I', field & 0xFFFFFFFF))
    for reg, val in ((r.UC_MIPS_REG_A0, ARENA), (r.UC_MIPS_REG_A1, value & 0xFFFFFFFF),
                     (r.UC_MIPS_REG_SP, STACK), (r.UC_MIPS_REG_RA, STOP)):
        mu.reg_write(reg, val)
    saved = {reg: 0x24680000 + reg for reg in (r.UC_MIPS_REG_S0, r.UC_MIPS_REG_S1)}
    for reg, val in saved.items():
        mu.reg_write(reg, val)
    calls, lookups = [], []

    def hook(uc, pc, size, unused):
        if pc == LOOKUP:
            lookups.append(uc.reg_read(r.UC_MIPS_REG_A0))
            uc.reg_write(r.UC_MIPS_REG_V0, handle & 0xFFFFFFFF)
            for reg in (r.UC_MIPS_REG_A1, r.UC_MIPS_REG_A2, r.UC_MIPS_REG_A3, r.UC_MIPS_REG_V1):
                uc.reg_write(reg, 0xDEADBEEF)
        elif pc == REQUEST:
            sp = uc.reg_read(r.UC_MIPS_REG_SP)
            regs = [uc.reg_read(x) for x in (r.UC_MIPS_REG_A0, r.UC_MIPS_REG_A1,
                                              r.UC_MIPS_REG_A2, r.UC_MIPS_REG_A3)]
            stack = struct.unpack('>5I', uc.mem_read((sp + 0x10) & 0x1FFFFFFF, 20))
            calls.append([s32(x) for x in regs + list(stack)])

    mu.hook_add(UC_HOOK_CODE, hook)
    mu.emu_start(entry, STOP, count=200)
    assert mu.reg_read(r.UC_MIPS_REG_PC) == STOP
    assert mu.reg_read(r.UC_MIPS_REG_SP) == STACK
    assert all(mu.reg_read(reg) == val for reg, val in saved.items())
    assert lookups == [ARENA]
    return calls


HARNESS = r'''
#include <stdint.h>
static int32_t handle, calls[2][9], count;
static uint32_t *expected_object;
int32_t func_800469E0(uint32_t *object) { return object == expected_object ? handle : -2; }
void func_8004DC50(int32_t a, int32_t b, int32_t c, int32_t d, int32_t e,
                   int32_t f, int32_t g, int32_t h, int32_t i) {
    int32_t args[9] = {a, b, c, d, e, f, g, h, i}, k;
    for (k = 0; k < 9; k++) calls[count][k] = args[k];
    count++;
}
extern void func_80046A50(uint32_t *, int32_t);
extern void func_80046AD4(uint32_t *);
int32_t run(int which, int32_t h, int32_t value, uint32_t *object, int32_t *out) {
    int k;
    handle = h; count = 0; expected_object = object;
    if (which == 0) func_80046A50(object, value); else func_80046AD4(object);
    for (k = 0; k < 18; k++) out[k] = calls[k / 9][k % 9];
    return count;
}
'''


def source_for(name):
    active = ROOT / f'src/c_targets/{name}.c'
    if active.exists() and 'OFFROAD_GAS_EXACT' not in active.read_text():
        return active
    return ROOT / f'src/nonmatching/state/{name}.c'


def fixtures(rng):
    handles = [-1, 0, 1, 7, 0x7FFFFFFF, -2]
    edges = [0, 1, 2, 3, -1, -2, -3, -4, 15, 16, 17, 23, 24, 165, 166, 167, 1000,
             0x7FFF, 0x8000, -0x8000, 0x7FFFFFFF, -0x80000000, 0x5555, 0x30000, -0x30001]
    out = [(h, v) for h in handles for v in edges]
    while len(out) < 256:
        out.append((rng.choice(handles + [rng.randrange(-2**31, 2**31)]),
                    rng.randrange(-2**31, 2**31) if rng.random() < .5 else rng.randrange(-400, 400)))
    return out


def main():
    retail_rom = (ROOT / 'baseroms/offroad.us.z64').read_bytes()
    use_candidate = '--candidate' in sys.argv
    report = {'functions': {}}
    with tempfile.TemporaryDirectory(prefix='offroad-handle-') as temp:
        wrapper, shared = Path(temp) / 'harness.c', Path(temp) / 'test.so'
        wrapper.write_text(HARNESS)
        sources = [source_for(n) for n in FUNCS]
        subprocess.run(['cc', '-shared', '-fPIC', '-O2', '-Wall', '-Wextra', '-Werror',
                        '-Wno-unused-parameter', '-fno-strict-aliasing', '-fwrapv',
                        '-DOFFROAD_HOST_TEST', '-I', str(ROOT / 'include'),
                        *map(str, sources), str(wrapper), '-o', str(shared)], check=True)
        lib = c.CDLL(str(shared))
        lib.run.argtypes = [c.c_int, c.c_int32, c.c_int32, c.POINTER(c.c_uint32), c.POINTER(c.c_int32)]
        lib.run.restype = c.c_int32
        for which, (name, (entry, size)) in enumerate(FUNCS.items()):
            off = entry - 0x80000000 + 0xC00
            retail = retail_rom[off:off + size]
            images = [('retail', retail)]
            if use_candidate:
                build = ROOT / f'build/asm-differ/{name}'
                full = (build / 'candidate.full.bin').read_bytes()
                images.append(('candidate', full[:size]))
                report['functions'].setdefault(name, {})['candidate_matches_retail'] = full[:size] == retail
            rng = random.Random(entry)
            for case, (handle, value) in enumerate(fixtures(rng)):
                field = value
                expected = oracle(name, handle, value, field)
                for label, code in images:
                    assert mips(code, entry, handle, value, field) == expected, (name, label, case, handle, value)
                arena = (c.c_uint32 * 128)()
                arena[0x104 // 4] = field & 0xFFFFFFFF
                out = (c.c_int32 * 18)()
                count = lib.run(which, handle, value, arena, out)
                assert [list(out[:9])][:count] == expected, (name, 'native', case, handle, value)
            # Mutation: break the quotient/level computation and require rejection.
            broken = bytearray(retail)
            index = 0x60 if name == 'func_80046A50' else 0x54  # subu -> addu / sra 3 -> sra 2
            if name == 'func_80046A50':
                assert broken[index:index + 4] == bytes.fromhex('00663023')
                broken[index + 3] = 0x21
            else:
                assert broken[index:index + 4] == bytes.fromhex('000230c3')
                broken[index + 2:index + 4] = bytes.fromhex('3083')
            assert mips(bytes(broken), entry, 5, -100, -100 if which == 0 else 100) != \
                oracle(name, 5, -100, -100 if which == 0 else 100)
            report['functions'].setdefault(name, {}).update({
                'bytes': size, 'fixtures': 256, 'executions': 256 * (len(images) + 1),
                'mutations_rejected': 1,
                'source': str(sources[which].relative_to(ROOT)),
                'source_sha256': hashlib.sha256(sources[which].read_bytes()).hexdigest()})
    path = ROOT / 'build/reports/handle_request_wrappers.json'
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(json.dumps(report, indent=2) + '\n')
    print(json.dumps(report, indent=2))


if __name__ == '__main__':
    main()
