#!/usr/bin/env python3
"""Check the matching slot reset against retail, native C and an oracle."""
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
ENTRY, TABLE, CALLBACK, STOP, STACK = 0x80048068, 0x80103380, 0x80054718, 0x80700000, 0x807FF000


def run_mips(code, initial, handle):
    mu = Uc(UC_ARCH_MIPS, UC_MODE_MIPS32 | UC_MODE_BIG_ENDIAN)
    mu.mem_map(0, 0x800000)
    mu.mem_write(ENTRY & 0x1FFFFFFF, code)
    mu.mem_write(TABLE & 0x1FFFFFFF, initial)
    mu.mem_write(CALLBACK & 0x1FFFFFFF, bytes.fromhex('03e0000800000000'))
    for reg, value in ((r.UC_MIPS_REG_A0, handle), (r.UC_MIPS_REG_SP, STACK), (r.UC_MIPS_REG_RA, STOP)):
        mu.reg_write(reg, value)
    events = []
    def callback(uc, address, size, data):
        if address == CALLBACK:
            events.append((uc.reg_read(r.UC_MIPS_REG_A0), bytes(uc.mem_read(TABLE & 0x1FFFFFFF, len(initial)))))
            uc.mem_write((TABLE + handle * 16 + 2) & 0x1FFFFFFF, b'\x12\x34')
    mu.hook_add(UC_HOOK_CODE, callback)
    mu.emu_start(ENTRY, STOP, count=100)
    assert mu.reg_read(r.UC_MIPS_REG_PC) == STOP
    assert mu.reg_read(r.UC_MIPS_REG_SP) == STACK
    return events, bytes(mu.mem_read(TABLE & 0x1FFFFFFF, len(initial)))


def main():
    source = function_source("func_80048068")
    build = ROOT / 'build/asm-differ/func_80048068'
    assert source.read_bytes() == (build / 'source.c').read_bytes(), 'Rebuild active source first'
    rom = (ROOT / 'baseroms/offroad.us.z64').read_bytes()
    retail = rom[0x48C68:0x48CC0]
    compiled = (build / 'candidate.full.bin').read_bytes()
    candidate = compiled[:88]
    assert not any(compiled[88:]), 'Unexpected nonzero alignment tail'
    assert candidate == retail and len(retail) == 88
    rng = random.Random(0x48068)
    with tempfile.TemporaryDirectory(prefix='offroad-slot-reset-') as temp:
        library = Path(temp) / 'slot.so'
        shim = '#include "src/c_targets/func_80048068.c"\nvolatile SoundSlot D_80103380[32];\n' \
               'void (*slot_hook)(u32);\nvoid func_80054718(s32 h){slot_hook(h);}\n'
        subprocess.run(['gcc', '-shared', '-fPIC', '-O2', '-Wall', '-Wextra', '-Werror',
                        '-DOFFROAD_HOST_TEST', '-I', str(ROOT / 'include'), '-I', str(ROOT),
                        '-x', 'c', '-', '-o', str(library)], input=shim, text=True, check=True)
        lib = c.CDLL(str(library))
        table = (c.c_ubyte * 512).in_dll(lib, 'D_80103380')
        lib.func_80048068.argtypes = [c.c_uint32]
        lib.func_80048068.restype = None
        for case in range(256):
            handle = case % 32
            values = [tuple(rng.getrandbits(16) for _ in range(4)) +
                      tuple(rng.getrandbits(32) for _ in range(2)) for _ in range(32)]
            for endian in ('>', '='):
                initial = b''.join(struct.pack(endian + '4H2I', *v) for v in values)
                expected = bytearray(initial)
                struct.pack_into(endian + 'H', expected, handle * 16 + 2, 65535)
                struct.pack_into(endian + 'H', expected, handle * 16 + 6, 0)
                struct.pack_into(endian + 'I', expected, handle * 16 + 12, 0x3F800000)
                final = bytearray(expected)
                struct.pack_into(endian + 'H', final, handle * 16 + 2, 0x1234)
                if endian == '>':
                    for code in (retail, candidate):
                        assert run_mips(code, initial, handle) == ([(handle + 1, bytes(expected))], bytes(final))
                else:
                    c.memmove(table, initial, 512)
                    events = []
                    @c.CFUNCTYPE(None, c.c_uint32)
                    def hook(argument):
                        events.append((argument, bytes(table)))
                        replacement = struct.pack('=H', 0x1234)
                        c.memmove(c.addressof(table) + handle * 16 + 2, replacement, 2)
                    c.c_void_p.in_dll(lib, 'slot_hook').value = c.cast(hook, c.c_void_p).value
                    lib.func_80048068(handle)
                    assert events == [(handle + 1, bytes(expected))] and bytes(table) == bytes(final)
    # Deliberately redirect the retail sentinel store to the neighboring field.
    bad = bytearray(retail)
    bad[36:40] = bytes.fromhex('a4233380')
    initial = bytes(512)
    assert run_mips(bytes(bad), initial, 0) != run_mips(retail, initial, 0)
    report = dict(cases=256, executions=768, byte_match=True, mutation_detected=True,
                  source_sha256=hashlib.sha256(source.read_bytes()).hexdigest(),
                  scope='32 synthetic in-bounds slots, full table preservation, callback arguments and callback mutation. '
                        'Callback stubbed; no downstream audio/hardware claim.')
    path = ROOT / 'build/reports/runtime_slot_reset.json'
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(json.dumps(report, indent=2) + '\n')
    print(json.dumps(report, indent=2))


if __name__ == '__main__':
    main()
