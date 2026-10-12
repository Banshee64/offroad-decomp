"""Compare direct-face decode/upload retail instructions with portable semantic C."""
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

ROOT = Path(__file__).resolve().parent.parent
DESC, SOURCE, OUTPUT, CURSOR = 0x80300000, 0x80400000, 0x80301000, 0x800971C4
REGISTERS = (16, 17, 18, 20)


def run(rom, descriptor, source, initial, alpha, corrupt=False):
    mu = Uc(UC_ARCH_MIPS, UC_MODE_MIPS32 | UC_MODE_BIG_ENDIAN)
    mu.mem_map(0, 0x800000)
    start, end = 0x80013EC0, 0x80014038
    code = bytearray(rom[start - 0x80000000 + 0xC00:end - 0x80000000 + 0xC00])
    if corrupt:
        code[0x80013ED0 - start:0x80013ED4 - start] = bytes.fromhex('00021080')
    mu.mem_write(start & 0x1FFFFFFF, bytes(code))
    mu.mem_write(DESC & 0x1FFFFFFF, descriptor)
    mu.mem_write(SOURCE & 0x1FFFFFFF, source)
    mu.mem_write((OUTPUT - 16) & 0x1FFFFFFF, initial)
    mu.mem_write(CURSOR & 0x1FFFFFFF, struct.pack('>I', OUTPUT))
    mu.reg_write(r.UC_MIPS_REG_19, DESC)
    mu.reg_write(r.UC_MIPS_REG_A2, SOURCE)
    mu.reg_write(r.UC_MIPS_REG_21, alpha)
    def stop_at_decode(uc, address, size, data):
        if address == 0x80013F04:
            uc.emu_stop()
    hook = mu.hook_add(UC_HOOK_CODE, stop_at_decode)
    mu.emu_start(start, end, count=200)
    mu.hook_del(hook)
    assert mu.reg_read(r.UC_MIPS_REG_PC) == 0x80013F04
    offsets = [mu.reg_read(getattr(r, f'UC_MIPS_REG_{reg}')) - SOURCE for reg in REGISTERS]
    count = mu.reg_read(r.UC_MIPS_REG_22)
    # Predicates are outside this stage's scope; resume at accepted-face upload.
    def stop_at_upload(uc, address, size, data):
        if address == end:
            uc.emu_stop()
    mu.hook_add(UC_HOOK_CODE, stop_at_upload)
    mu.emu_start(0x80013F38, end + 4, count=500)
    assert mu.reg_read(r.UC_MIPS_REG_PC) == end
    assert bytes(mu.mem_read(CURSOR & 0x1FFFFFFF, 4)) == struct.pack('>I', OUTPUT)
    assert bytes(mu.mem_read(DESC & 0x1FFFFFFF, 24)) == descriptor
    return offsets, count, bytes(mu.mem_read((OUTPUT - 16) & 0x1FFFFFFF, len(initial)))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--report', required=True, type=Path)
    args = parser.parse_args()
    rom = (ROOT / 'baseroms/offroad.us.z64').read_bytes()
    c_source = ROOT / 'src/nonmatching/geometry/direct_face_vertices.c'
    rng = random.Random(0x13E7C)
    source = rng.randbytes(0x80010)
    counts = {3: 0, 4: 0}
    with tempfile.TemporaryDirectory(prefix='offroad-direct-face-') as temp:
        library = Path(temp) / 'model.so'
        subprocess.run(['gcc', '-shared', '-fPIC', '-O2', '-Wall', '-Wextra', '-Werror',
                        '-I', str(ROOT / 'include'), str(c_source), '-o', str(library)], check=True)
        lib = ctypes.CDLL(str(library))
        ptr = ctypes.POINTER(ctypes.c_ubyte)
        lib.offroad_direct_face_offsets.argtypes = [ptr, ctypes.POINTER(ctypes.c_uint32)]
        lib.offroad_direct_face_offsets.restype = ctypes.c_int
        lib.offroad_direct_face_upload.argtypes = [ptr, ptr, ptr, ctypes.c_ubyte]
        lib.offroad_direct_face_upload.restype = None
        source_c = (ctypes.c_ubyte * len(source)).from_buffer_copy(source)
        for case in range(512):
            values = [rng.randrange(65536) for _ in range(4)]
            if case % 2 == 0:
                values = [value // 3 * 3 for value in values]
            if case % 3 == 0:
                values[2] = values[1]
            descriptor = bytearray(rng.randbytes(24))
            struct.pack_into('>4H', descriptor, 16, *values)
            initial = rng.randbytes(96)
            alpha = case % 256
            offsets, count, actual = run(rom, bytes(descriptor), source, initial, alpha)
            logical = [values[i] for i in (1, 0, 3, 2)]
            assert offsets == [value * 8 for value in logical]
            assert count == (3 if logical[0] == logical[3] else 4)
            assert [offset - (value // 3) * 24 for offset, value in zip(offsets, logical)] == [8 * (value % 3) for value in logical]
            desc_c = (ctypes.c_ubyte * 24).from_buffer_copy(descriptor)
            out_c = (ctypes.c_ubyte * 96).from_buffer_copy(initial)
            offsets_c = (ctypes.c_uint32 * 4)()
            assert lib.offroad_direct_face_offsets(desc_c, offsets_c) == count
            assert list(offsets_c) == offsets
            lib.offroad_direct_face_upload(desc_c, source_c,
                ctypes.cast(ctypes.byref(out_c, 16), ptr), alpha)
            assert bytes(out_c) == actual, case
            counts[count] += 1
        assert run(rom, bytes(descriptor), source, initial, alpha, True) != (offsets, count, actual)
    report = {'cases': 512, 'triangles': counts[3], 'quads': counts[4],
              'negative_control_detected': True,
              'source_sha256': hashlib.sha256(c_source.read_bytes()).hexdigest(),
              'rom_sha256': hashlib.sha256(rom).hexdigest(),
              'scope': 'Retail decode and accepted-face upload vs host C; culling, UV bounds, commands and target compiler matching excluded.'}
    args.report.parent.mkdir(parents=True, exist_ok=True)
    args.report.write_text(json.dumps(report, indent=2) + '\n')
    print(json.dumps(report, indent=2))


if __name__ == '__main__':
    main()
