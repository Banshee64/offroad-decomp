"""Compare direct-face UV bounds and texture-call arguments with retail MIPS."""
import argparse
import ctypes
import hashlib
import json
import random
import struct
import subprocess
import tempfile
from pathlib import Path

from unicorn import Uc, UC_ARCH_MIPS, UC_MODE_BIG_ENDIAN, UC_MODE_MIPS32, UC_HOOK_CODE
from unicorn import mips_const as r
from test_direct_face_vertices import ROOT, DESC, OUTPUT, CURSOR

CONTEXT, TABLE, STACK = 0x80303000, 0x80304000, 0x807FE000


def run(rom, descriptor, vertices, count, image_base, palette_base, table, corrupt=False):
    mu = Uc(UC_ARCH_MIPS, UC_MODE_MIPS32 | UC_MODE_BIG_ENDIAN)
    mu.mem_map(0, 0x800000)
    start, end = 0x80014038, 0x800141A4
    code = bytearray(rom[start - 0x80000000 + 0xC00:end - 0x80000000 + 0xC00])
    if corrupt:
        code[0x80014194 - start:0x80014198 - start] = bytes.fromhex('00031880')
    def write(address, data):
        mu.mem_write(address & 0x1FFFFFFF, bytes(data))
    write(start, code)
    write(DESC, descriptor)
    write(OUTPUT - 16, vertices)
    write(CURSOR, struct.pack('>I', OUTPUT))
    write(CONTEXT + 0x48, struct.pack('>3I', TABLE, palette_base, image_base))
    write(TABLE, table)
    for reg, value in ((19, DESC), (22, count), (23, CONTEXT), (29, STACK)):
        mu.reg_write(getattr(r, f'UC_MIPS_REG_{reg}'), value)
    def reg(number):
        return mu.reg_read(getattr(r, f'UC_MIPS_REG_{number}')) & 0xFFFFFFFF
    def stop(uc, address, size, data):
        if address == data:
            uc.emu_stop()
    hook = mu.hook_add(UC_HOOK_CODE, stop, 0x80014158)
    mu.emu_start(start, end, count=1000)
    assert mu.reg_read(r.UC_MIPS_REG_PC) == 0x80014158
    bounds = [ctypes.c_int32(reg(i)).value for i in (5, 6, 7, 12)]
    mu.hook_del(hook)
    mu.hook_add(UC_HOOK_CODE, stop, 0x80016FC8)
    mu.emu_start(0x80014158, 0x80016FCC, count=100)
    assert mu.reg_read(r.UC_MIPS_REG_PC) == 0x80016FC8
    arguments = [reg(i) for i in (4, 5, 6, 7)]
    arguments.extend(struct.unpack('>2I', mu.mem_read((STACK + 16) & 0x1FFFFFFF, 8)))
    assert bytes(mu.mem_read((OUTPUT - 16) & 0x1FFFFFFF, len(vertices))) == vertices
    assert bytes(mu.mem_read(CURSOR & 0x1FFFFFFF, 4)) == struct.pack('>I', OUTPUT)
    return bounds, arguments, bytes(mu.mem_read(DESC & 0x1FFFFFFF, 24))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--report', required=True, type=Path)
    args = parser.parse_args()
    rom = (ROOT / 'baseroms/offroad.us.z64').read_bytes()
    source = ROOT / 'src/nonmatching/geometry/direct_face_vertices.c'
    rng = random.Random(0x14038)
    total = 0
    with tempfile.TemporaryDirectory(prefix='offroad-face-bounds-') as temp:
        library = Path(temp) / 'model.so'
        subprocess.run(['gcc', '-shared', '-fPIC', '-O2', '-Wall', '-Wextra', '-Werror',
                        '-I', str(ROOT / 'include'), str(source), '-o', str(library)], check=True)
        lib = ctypes.CDLL(str(library))
        byte_ptr = ctypes.POINTER(ctypes.c_ubyte)
        signed_ptr = ctypes.POINTER(ctypes.c_int32)
        lib.offroad_direct_face_bounds.argtypes = [byte_ptr, byte_ptr, ctypes.c_int, signed_ptr]
        lib.offroad_direct_face_bounds.restype = None
        lib.offroad_direct_face_texture.argtypes = [byte_ptr, signed_ptr, ctypes.c_uint32,
                                                   ctypes.c_uint32, byte_ptr,
                                                   ctypes.POINTER(ctypes.c_uint32)]
        lib.offroad_direct_face_texture.restype = None
        # Every packed selector with triangles/quads, then uncached signed and
        # descriptor-reachable UVs, including equal extrema and sentinel edges.
        for count in (3, 4):
            for case in range(512):
                descriptor = bytearray(rng.randbytes(24))
                descriptor[0] = case if case < 256 else 0
                vertices = bytearray(rng.randbytes(96))
                if case >= 256:
                    for i in range(4):
                        uv = [rng.randrange(256) * 32 for _ in range(2)] if case % 2 else [rng.randrange(-32768, 32768) for _ in range(2)]
                        if case < 264:
                            uv = [(0, 32, -32, 8160, 8192, 32767, -32768, -1)[case - 256]] * 2
                        struct.pack_into('>2h', vertices, 16 + i * 16 + 8, *uv)
                image_base, palette_base = rng.getrandbits(32), rng.getrandbits(32)
                table = rng.randbytes(1024)
                actual = run(rom, bytes(descriptor), bytes(vertices), count, image_base, palette_base, table)
                desc_c = (ctypes.c_ubyte * 24).from_buffer_copy(descriptor)
                vertices_c = (ctypes.c_ubyte * 96).from_buffer_copy(vertices)
                table_c = (ctypes.c_ubyte * 1024).from_buffer_copy(table)
                bounds_c = (ctypes.c_int32 * 4)()
                args_c = (ctypes.c_uint32 * 6)()
                lib.offroad_direct_face_bounds(desc_c, ctypes.cast(ctypes.byref(vertices_c, 16), byte_ptr), count, bounds_c)
                lib.offroad_direct_face_texture(desc_c, bounds_c, image_base, palette_base, table_c, args_c)
                assert (list(bounds_c), list(args_c), bytes(desc_c)) == actual, (count, case)
                assert bytes(vertices_c) == vertices
                assert bytes(table_c) == table
                total += 1
        assert run(rom, bytes(descriptor), bytes(vertices), count, image_base, palette_base, table, True) != actual
    report = {'cases': total, 'negative_control_detected': True,
              'source_sha256': hashlib.sha256(source.read_bytes()).hexdigest(),
              'rom_sha256': hashlib.sha256(rom).hexdigest(),
              'scope': 'Retail 80014038..800141A0 vs host C: UV bounds, selector mutation and six texture-call arguments. Callee execution and target byte matching excluded.'}
    args.report.parent.mkdir(parents=True, exist_ok=True)
    args.report.write_text(json.dumps(report, indent=2) + '\n')
    print(json.dumps(report, indent=2))


if __name__ == '__main__':
    main()
