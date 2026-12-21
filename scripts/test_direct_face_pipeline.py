"""Run the direct-face renderer path and compare its recovered C stages."""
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
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "scripts"))
from c_modules import function_source, resolve_includes  # functions merged into modules

ROOT = Path(__file__).resolve().parent.parent
DESC, SOURCE, OUTPUT = 0x80300000, 0x80400000, 0x80301000
CONTEXT, TABLE, DISPLAY = 0x80303000, 0x80304000, 0x80500000
VERTEX_CURSOR, DL_CURSOR, ALPHA = 0x800971C4, 0x80103894, 0x800D5500
STACK, STOP = 0x807FF000, 0x80700000
START, TEXTURE_ENTRY = 0x80013E7C, 0x80016FC8


def be16(value):
    return struct.pack(">H", value & 0xFFFF)


def write_word(buffer, offset, value):
    struct.pack_into(">I", buffer, offset, value & 0xFFFFFFFF)


def retail(rom, descriptor, source, initial, table, image_base, palette_base, corrupt=False):
    mu = Uc(UC_ARCH_MIPS, UC_MODE_MIPS32 | UC_MODE_BIG_ENDIAN)
    mu.mem_map(0, 0x800000)
    code_end = TEXTURE_ENTRY + 4
    code = bytearray(rom[START - 0x80000000 + 0xC00:code_end - 0x80000000 + 0xC00])
    if corrupt:
        offset = 0x80014194 - START
        code[offset:offset + 4] = bytes.fromhex("00031880")
    mu.mem_write(START & 0x1FFFFFFF, bytes(code))
    def put(address, data):
        mu.mem_write(address & 0x1FFFFFFF, bytes(data))
    put(DESC, descriptor)
    put(SOURCE, source)
    put(OUTPUT - 16, initial)
    put(VERTEX_CURSOR, struct.pack(">I", OUTPUT))
    put(ALPHA, b"\xff")
    put(CONTEXT + 0x48, struct.pack(">3I", TABLE, palette_base, image_base))
    put(TABLE, table)
    put(DL_CURSOR, struct.pack(">I", DISPLAY))
    mu.reg_write(r.UC_MIPS_REG_SP, STACK)
    mu.reg_write(r.UC_MIPS_REG_RA, STOP)
    mu.reg_write(r.UC_MIPS_REG_A0, CONTEXT)
    mu.reg_write(r.UC_MIPS_REG_A1, DESC)
    mu.reg_write(r.UC_MIPS_REG_A2, SOURCE)
    mu.reg_write(r.UC_MIPS_REG_A3, 0)
    mu.reg_write(r.UC_MIPS_REG_S7, CONTEXT)
    def stop_at_texture(uc, address, size, data):
        if address in (TEXTURE_ENTRY, 0x80014354) or address < START or address > TEXTURE_ENTRY:
            uc.emu_stop()
    hook = mu.hook_add(UC_HOOK_CODE, stop_at_texture)
    mu.emu_start(START, TEXTURE_ENTRY + 4, count=100000)
    mu.hook_del(hook)
    if mu.reg_read(r.UC_MIPS_REG_PC) == 0x80014354:
        return (bytes(mu.mem_read(DESC & 0x1FFFFFFF, 24)),
                bytes(mu.mem_read((OUTPUT - 16) & 0x1FFFFFFF, len(initial))),
                None, True)
    assert mu.reg_read(r.UC_MIPS_REG_PC) == TEXTURE_ENTRY
    sp = mu.reg_read(r.UC_MIPS_REG_SP) & 0x1FFFFFFF
    arguments = [mu.reg_read(getattr(r, f"UC_MIPS_REG_{name}")) & 0xFFFFFFFF
                 for name in ("A0", "A1", "A2", "A3")]
    arguments.extend(struct.unpack(">2I", mu.mem_read(sp + 16, 8)))
    return (bytes(mu.mem_read(DESC & 0x1FFFFFFF, 24)),
            bytes(mu.mem_read((OUTPUT - 16) & 0x1FFFFFFF, len(initial))),
            arguments, False)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--cases", type=int, default=256)
    parser.add_argument("--report", required=True, type=Path)
    args = parser.parse_args()
    rom = (ROOT / "baseroms/offroad.us.z64").read_bytes()
    source_path = ROOT / "src/nonmatching/geometry/direct_face_vertices.c"
    winding_source = function_source("func_80015084")
    rng = random.Random(0x13E7C)
    source_size = 0x80000
    with tempfile.TemporaryDirectory(prefix="offroad-direct-face-pipeline-") as temp:
        library_path = Path(temp) / "model.so"
        subprocess.run(["gcc", "-shared", "-fPIC", "-O2", "-Wall", "-Wextra", "-Werror",
                        "-DOFFROAD_HOST_TEST", "-I", str(ROOT / "include"),
                        str(source_path), str(function_source("func_80014F90")),
                        str(winding_source),
                        "-o", str(library_path)],
                       check=True)
        lib = ctypes.CDLL(str(library_path))
        byte_ptr = ctypes.POINTER(ctypes.c_ubyte)
        signed_ptr = ctypes.POINTER(ctypes.c_int32)
        lib.offroad_direct_face_offsets.argtypes = [byte_ptr, ctypes.POINTER(ctypes.c_uint32)]
        lib.offroad_direct_face_upload.argtypes = [byte_ptr, byte_ptr, byte_ptr, ctypes.c_ubyte]
        lib.offroad_direct_face_bounds.argtypes = [byte_ptr, byte_ptr, ctypes.c_int, signed_ptr]
        lib.offroad_direct_face_texture.argtypes = [byte_ptr, signed_ptr, ctypes.c_uint32,
                                                    ctypes.c_uint32, byte_ptr,
                                                    ctypes.POINTER(ctypes.c_uint32)]
        lib.func_80014F90.argtypes = [ctypes.POINTER(ctypes.c_int32)] * 4
        lib.func_80014F90.restype = ctypes.c_int
        lib.func_80015084.argtypes = [ctypes.POINTER(ctypes.c_int32)] * 4
        lib.func_80015084.restype = ctypes.c_int
        counts = {"triangle": 0, "quad": 0, "cached": 0, "scanned": 0,
                  "accepted": 0, "outside_rejected": 0, "winding_rejected": 0}
        control_expected = None
        control_fixture = None
        for case in range(args.cases):
            descriptor = bytearray(rng.randbytes(24))
            descriptor[0] = 0 if case % 8 == 0 else rng.randrange(1, 256)
            descriptor[2] |= 1  # 80013E7C entry gate: descriptor word0 bit 0x100.
            values = [0, 3, 6, 9]
            if case % 3 == 0:
                values[3] = values[0]
            for field, value in zip((18, 16, 22, 20), values):
                descriptor[field:field + 2] = be16(value)
            source = bytearray(rng.randbytes(source_size))
            # Alternate accepted, outside-screen and winding-invalid projected
            # fixtures while retaining the same descriptor/source layout.
            scenario = case % 4
            points = (((0, 0), (0, 1), (1, 0), (1, 1)) if scenario == 0 else
                      ((200, 200), (201, 200), (200, 201), (201, 201)) if scenario == 1 else
                      ((0, 120), (1, 120), (0, 121), (1, 121)) if scenario == 2 else
                      ((0, 0), (1, 0), (0, 1), (-1, 1)))
            for index, value in enumerate(values):
                x, y = points[0] if index == 3 and value == values[0] else points[index]
                record = value * 8
                write_word(source, record + 8, 1)
                write_word(source, record + 12, x)
                write_word(source, record + 16, y)
                write_word(source, record + 0, rng.getrandbits(32))
                write_word(source, record + 4, rng.getrandbits(32))
            initial = rng.randbytes(96)
            table = rng.randbytes(1024)
            image_base, palette_base = rng.getrandbits(32), rng.getrandbits(32)
            actual_desc, actual_vertices, actual_args, retail_rejected = retail(
                rom, bytes(descriptor), bytes(source), initial, table, image_base, palette_base)

            desc_c = (ctypes.c_ubyte * 24).from_buffer_copy(descriptor)
            source_c = (ctypes.c_ubyte * len(source)).from_buffer_copy(source)
            vertices_c = (ctypes.c_ubyte * 96).from_buffer_copy(initial)
            records = []
            for index, value in enumerate(values):
                x, y = points[0] if index == 3 and value == values[0] else points[index]
                records.append((ctypes.c_int32 * 6)(0, 0, 1, x, y, 0))
            pointers = [ctypes.cast(records[index], ctypes.POINTER(ctypes.c_int32))
                        for index in range(4)]
            outside = bool(lib.func_80014F90(*pointers))
            winding = bool(lib.func_80015084(*pointers))
            assert retail_rejected == (outside or winding), case
            if retail_rejected:
                assert actual_args is None
                assert actual_desc == bytes(descriptor)
                assert actual_vertices == initial
                counts["outside_rejected" if outside else "winding_rejected"] += 1
                continue
            offsets = (ctypes.c_uint32 * 4)()
            count = lib.offroad_direct_face_offsets(desc_c, offsets)
            lib.offroad_direct_face_upload(desc_c, source_c,
                                           ctypes.cast(ctypes.byref(vertices_c, 16), byte_ptr), 0xFF)
            bounds = (ctypes.c_int32 * 4)()
            lib.offroad_direct_face_bounds(
                desc_c, ctypes.cast(ctypes.byref(vertices_c, 16), byte_ptr), count, bounds)
            table_c = (ctypes.c_ubyte * len(table)).from_buffer_copy(table)
            arguments = (ctypes.c_uint32 * 6)()
            lib.offroad_direct_face_texture(desc_c, bounds, image_base, palette_base,
                                            table_c, arguments)
            assert (bytes(desc_c), bytes(vertices_c), list(arguments)) == (
                actual_desc, actual_vertices, actual_args), case
            counts["triangle" if count == 3 else "quad"] += 1
            counts["cached" if descriptor[0] else "scanned"] += 1
            counts["accepted"] += 1
            control_fixture = (bytes(descriptor), bytes(source), initial, table, image_base, palette_base)
            control_expected = (actual_desc, actual_vertices, actual_args, False)
        corrupted = retail(rom, *control_fixture, corrupt=True)
        negative_control_detected = corrupted != control_expected
        assert negative_control_detected
    report = {"cases": args.cases, **counts, "negative_control_detected": negative_control_detected,
              "source_sha256": hashlib.sha256(source_path.read_bytes()).hexdigest(),
              "rom_sha256": hashlib.sha256(rom).hexdigest(),
              "scope": "Full retail 80013E7C direct-face path through culling, upload, UV bounds and 80016FC8 call boundary; display-list builder execution and target byte matching excluded."}
    args.report.parent.mkdir(parents=True, exist_ok=True)
    args.report.write_text(json.dumps(report, indent=2) + "\n")
    print(json.dumps(report, indent=2))


if __name__ == "__main__":
    main()
