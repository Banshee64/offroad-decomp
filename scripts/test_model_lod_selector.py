#!/usr/bin/env python3
"""Compare the threshold model with the retail LOD selector in Unicorn.

The C helper consumes an already adjusted distance. The ROM test includes
the preceding context guard, distance subtraction and two conditional biases.
"""

from __future__ import annotations

import ctypes
import os
import shlex
import subprocess
import tempfile
import struct
import itertools
from pathlib import Path

from unicorn import Uc, UC_ARCH_MIPS, UC_MODE_MIPS32, UC_MODE_BIG_ENDIAN, UC_HOOK_CODE
from unicorn import mips_const as r

ROOT = Path(__file__).resolve().parent.parent


def retail(rom, flags, distance, context, slot, adjustment):
    entry, stop = 0x80011FBC, 0x800120D4
    entity, submesh = 0x80300000, 0x80301000
    subtract, threshold1, bias1, threshold2, bias2 = adjustment
    mu = Uc(UC_ARCH_MIPS, UC_MODE_MIPS32 | UC_MODE_BIG_ENDIAN)
    mu.mem_map(0, 0x800000)
    offset = entry - 0x80000000 + 0xC00
    mu.mem_write(entry & 0x1FFFFFFF, rom[offset:offset + stop - entry + 4])
    memory = {entity + 0x14: flags, entity + 0x20: distance, entity + 0x24: 0x12345678,
              0x8006D0A0: slot, 0x801001A0 + slot * 4: subtract,
              0x80105978 + slot * 4: 7 if context else 8, 0x801067A4: 7,
              0x8010205C: threshold1, 0x8012C250: bias1,
              0x80094A68: threshold2, 0x800903E4: bias2}
    for address, value in memory.items():
        mu.mem_write(address & 0x1FFFFFFF, struct.pack(">I", value & 0xFFFFFFFF))
    mu.reg_write(r.UC_MIPS_REG_S4, entity)
    mu.reg_write(r.UC_MIPS_REG_S5, submesh)
    # Stop on instruction entry: Unicorn's MIPS end-address handling can
    # otherwise report the preceding block's PC on the LOD2 fallthrough.
    mu.hook_add(UC_HOOK_CODE, lambda uc, address, size, data: uc.emu_stop(),
                begin=stop, end=stop)
    mu.emu_start(entry, 0x80700000, timeout=1000000, count=500)
    assert mu.reg_read(r.UC_MIPS_REG_PC) == stop, (
        hex(flags), distance, context, adjustment, hex(mu.reg_read(r.UC_MIPS_REG_PC)))
    stored = struct.unpack(">i", mu.mem_read((entity + 0x24) & 0x1FFFFFFF, 4))[0]
    return (mu.reg_read(r.UC_MIPS_REG_A1),
            mu.reg_read(r.UC_MIPS_REG_S5) - submesh, stored)


def main() -> None:
    rom = (ROOT / "baseroms/offroad.us.z64").read_bytes()
    cc = shlex.split(os.environ.get("CC", "cc"))
    source = ROOT / "src/nonmatching/geometry/model_lod_selector.c"
    with tempfile.TemporaryDirectory(prefix="offroad-lod-selector-") as directory:
        library = Path(directory) / "selector.so"
        subprocess.run(cc + ["-shared", "-fPIC", "-O2", "-Wall", "-Wextra",
                             "-Werror", "-I", str(ROOT / "include"),
                             str(source), "-o", str(library)], check=True)
        native = ctypes.CDLL(str(library)).offroad_select_model_lod
        native.argtypes = [ctypes.c_uint, ctypes.c_int]
        native.restype = ctypes.c_int

        flags = [sum(bit for bit, enabled in zip((0x20, 0x40, 0x80, 0x2000), mask)
                     if enabled) for mask in itertools.product((False, True), repeat=4)]
        distances = [-0x80000000, -1, 0, 0x7FFFFFFF]
        distances += [value + delta for value in (0x1000, 0x1C00, 0x2400, 0x2C00, 0x3400)
                      for delta in (-1, 0, 1)]
        adjustments = [(0, 0, 0, 0, 0), (13, 0x1000, 0x800, 0x2400, -0x1000),
                       (-0x7FFFFFFF, -1, 0x7FFFFFFF, -1, -0x7FFFFFFF)]
        cases = 0
        for flag, distance, context, adjustment in itertools.product(
                flags, distances, (False, True), adjustments):
            delta = ctypes.c_int32(distance - adjustment[0]).value
            bias = adjustment[2] if delta > adjustment[1] else 0
            if delta <= adjustment[3]:
                bias = adjustment[4]
            adjusted = ctypes.c_int32(delta + bias).value
            active = context and bool(flag & 0x20)
            lod, pointer_delta, stored = retail(rom, flag | 0x10000008, distance,
                                                 context, cases % 4, adjustment)
            expected = native(flag, adjusted) if active else 0
            assert lod == expected, (hex(flag), distance, adjustment, lod, expected)
            assert pointer_delta == lod * 0x14
            assert stored == (adjusted if active else 0x12345678)
            cases += 1

        offset = ctypes.CDLL(str(library)).offroad_model_lod_offset
        offset.argtypes = [ctypes.c_int]
        offset.restype = ctypes.c_uint
        assert [offset(index) for index in range(3)] == [0x1C, 0x30, 0x44]
    print(f"model LOD selector: {cases} ROM/C cases, context/bias guards and record offsets passed")


if __name__ == "__main__":
    main()
