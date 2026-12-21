#!/usr/bin/env python3
"""ROM/C/oracle tests for translation setup and the two-pass vertex projector."""
import argparse
import ctypes
import hashlib
import json
import random
import struct
import subprocess
from pathlib import Path

from unicorn import Uc, UC_ARCH_MIPS, UC_MODE_MIPS32, UC_MODE_BIG_ENDIAN, UC_HOOK_CODE
from unicorn import mips_const as r
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "scripts"))
from c_modules import function_source, resolve_includes  # functions merged into modules

ROOT = Path(__file__).resolve().parent.parent
STACK, STOP = 0x807FF000, 0x80700000
MATRIX, POSITION, SOURCE, DEST = 0x80300000, 0x80301000, 0x80302000, 0x80303000
LEFT, PRODUCT = 0x80103BB8, 0x80102070
SOURCE_CURSOR, DEST_CURSOR, SCALE = 0x8007F7D4, 0x8007F7D0, 0x8006D090
SIZES = {0x80013238: 40, 0x80013260: 44, 0x8001328C: 452,
         0x8001317C: 188, 0x80017370: 592}


def f32(value):
    return struct.unpack(">f", struct.pack(">f", value))[0]


def putf(memory, address, value):
    memory[address] = struct.pack(">f", value)


def puti(memory, address, value):
    memory[address] = struct.pack(">I", value & 0xFFFFFFFF)


def getf(memory, address):
    return struct.unpack(">f", memory[address])[0]


def geti(memory, address):
    return struct.unpack(">I", memory[address])[0]


def dot(a, b):
    return f32(f32(f32(a[0] * b[0]) + f32(a[1] * b[1])) + f32(a[2] * b[2]))


def half_integer(value):
    assert -2147483648 <= value < 2147483648, "fixture outside conversion domain"
    return int(value) >> 1


def project(memory, matrix, last):
    source, destination = geti(memory, SOURCE_CURSOR), geti(memory, DEST_CURSOR)
    basis = [[getf(memory, matrix + row * 16 + col * 4) for col in range(3)] for row in range(3)]
    for i in range(max(0, last + 1)):
        xyz = [getf(memory, source + col * 4) for col in range(3)]
        transformed = [dot(xyz, row) for row in basis]
        for col, value in enumerate(transformed):
            putf(memory, destination + col * 4, value)
        source += 12
        destination += 24
    puti(memory, SOURCE_CURSOR, source)
    destination = geti(memory, DEST_CURSOR)
    translation = [getf(memory, matrix + row * 16 + 12) for row in range(3)]
    scale = getf(memory, SCALE)
    for i in range(max(0, last + 1)):
        x, y, depth = [f32(getf(memory, destination + col * 4) + translation[col]) for col in range(3)]
        if abs(depth) < 1:
            depth = -1.0 if x < 0 else 1.0
        factor = f32(scale / depth)
        values = [half_integer(x), half_integer(y), min(half_integer(depth), 32767),
                  half_integer(f32(x * factor)), half_integer(f32(y * factor))]
        for col, value in enumerate(values):
            assert -2147483648 <= value <= 2147483647, "fixture outside conversion domain"
            puti(memory, destination + col * 4, value)
        destination += 24
    puti(memory, DEST_CURSOR, destination)


def caller(memory, position, height, mode):
    first = getf(memory, position)
    second = getf(memory, position + (4 if mode == 0 else 16))
    putf(memory, MATRIX + 12, first)
    putf(memory, MATRIX + 28, second)
    putf(memory, MATRIX + 44, height)
    if mode == 0:
        second = getf(memory, position + 16)
    pivot = [-first, -second, -height]
    shifted = [f32(dot([getf(memory, MATRIX + row * 16 + col * 4) for col in range(3)], pivot) +
                   getf(memory, MATRIX + row * 16 + 12)) for row in range(3)]
    for row, value in enumerate(shifted):
        putf(memory, MATRIX + row * 16 + 12, value)
    right = [[getf(memory, MATRIX + row * 16 + col * 4) for col in range(4)] for row in range(3)]
    for row in range(3):
        left = [getf(memory, LEFT + row * 16 + col * 4) for col in range(3)]
        for col in range(4):
            putf(memory, PRODUCT + row * 16 + col * 4, dot(left, [right[k][col] for k in range(3)]))
    for row in range(3):
        address = PRODUCT + row * 16 + 12
        putf(memory, address, f32(getf(memory, address) + getf(memory, LEFT + row * 16 + 12)))
    project(memory, PRODUCT, 3 if mode else 23)


def fixture(seed, identity=False, alias=False):
    rng = random.Random(seed)
    memory = {}
    for base, size in ((MATRIX, 64), (POSITION, 32), (LEFT, 48), (PRODUCT, 48),
                       (SOURCE, 768), (DEST, 768)):
        for address in range(base - 16, base + size + 16, 4):
            puti(memory, address, 0xC1234567)
    for base in (MATRIX, LEFT):
        for row in range(3):
            for col in range(4):
                value = (float(row == col) if col < 3 else 0.0) if identity else rng.uniform(-2, 2)
                putf(memory, base + row * 16 + col * 4, value)
    position = MATRIX + 12 if alias else POSITION
    if not identity:
        for i in range(5):
            putf(memory, position + i * 4, rng.uniform(-2, 2))
    for i in range(24):
        putf(memory, SOURCE + i * 12, rng.choice([-1.75, 1.75, -0.0, 0.0, -4.5, 4.5]))
        putf(memory, SOURCE + i * 12 + 4, rng.choice([-2.75, 0.0, 3.75]))
        putf(memory, SOURCE + i * 12 + 8,
             rng.choice([-65536.0, 65536.0, -1.0, -0.9, -0.0, 0.0, 0.9, 1.0, 2.0]) if identity
             else rng.uniform(-4, 4))
    puti(memory, SOURCE_CURSOR, SOURCE)
    puti(memory, DEST_CURSOR, DEST)
    putf(memory, SCALE, rng.choice([0.0, 64.0, 128.0, -32.0]))
    return memory, position, f32(rng.uniform(-2, 2))


def execute(rom, overrides, memory, entry, position=POSITION, height=0.0, mode=0, last=0):
    mu = Uc(UC_ARCH_MIPS, UC_MODE_MIPS32 | UC_MODE_BIG_ENDIAN)
    mu.mem_map(0, 0x800000)
    for address, size in SIZES.items():
        offset = address - 0x80000000 + 0xC00
        mu.mem_write(address & 0x1FFFFFFF, overrides.get(address, rom[offset:offset + size]))
    for address, value in memory.items():
        mu.mem_write(address & 0x1FFFFFFF, value)
    mu.reg_write(r.UC_MIPS_REG_CP0_STATUS, 1 << 29)
    mu.reg_write(r.UC_MIPS_REG_SP, STACK)
    mu.reg_write(r.UC_MIPS_REG_RA, STOP)
    saved = {getattr(r, f"UC_MIPS_REG_{i}"): 0x13570000 + i for i in (*range(16, 24), 30)}
    saved.update({getattr(r, f"UC_MIPS_REG_F{i}"): 0x3F123400 + i for i in range(20, 32, 2)})
    for register, value in saved.items():
        mu.reg_write(register, value)
    if entry == 0x80017370:
        arguments = (MATRIX, SOURCE_CURSOR, last & 0xFFFFFFFF, DEST_CURSOR)
    else:
        arguments = (0, position, MATRIX, 0x13579)
        mu.reg_write(r.UC_MIPS_REG_F12, struct.unpack(">I", struct.pack(">f", height))[0])
        mu.mem_write((STACK + 16) & 0x1FFFFFFF, struct.pack(">II", 0x24680, mode & 0xFFFFFFFF))
    for i, value in enumerate(arguments):
        mu.reg_write(getattr(r, f"UC_MIPS_REG_{4+i}"), value)
    events = []

    def hook(uc, address, size, data):
        if address == 0x8001328C and entry != address:
            sp = uc.reg_read(r.UC_MIPS_REG_SP) & 0x1FFFFFFF
            extra, selected = struct.unpack(">II", uc.mem_read(sp + 16, 8))
            assert extra == 0x24680 and uc.reg_read(r.UC_MIPS_REG_A3) == 0x13579
            assert selected == (entry == 0x80013260)
        elif address == 0x8001317C:
            assert (uc.reg_read(r.UC_MIPS_REG_A0), uc.reg_read(r.UC_MIPS_REG_A1),
                    uc.reg_read(r.UC_MIPS_REG_A2)) == (LEFT, MATRIX, PRODUCT)
            events.append("matrix")
        elif address == 0x80017370 and entry != address:
            expected_mode = mode if entry == 0x8001328C else int(entry == 0x80013260)
            assert uc.reg_read(r.UC_MIPS_REG_A2) == (3 if expected_mode else 23)
            events.append("project")

    mu.hook_add(UC_HOOK_CODE, hook)
    mu.emu_start(entry, STOP, timeout=3000000, count=50000)
    assert mu.reg_read(r.UC_MIPS_REG_PC) == STOP, "execution limit"
    assert mu.reg_read(r.UC_MIPS_REG_SP) == STACK, "stack restoration"
    assert all(mu.reg_read(k) == v for k, v in saved.items()), "callee-saved registers"
    assert events == ([] if entry == 0x80017370 else ["matrix", "project"])
    return {address: bytes(mu.mem_read(address & 0x1FFFFFFF, 4)) for address in memory}


def host_projection(directory, count):
    # Catch MIPS-only constraints accidentally exposed by the wrapper's host mode.
    subprocess.run(["gcc", "-O2", "-DOFFROAD_HOST_TEST", "-I", str(ROOT / "include"),
                    "-c", str(ROOT / "src/nonmatching/geometry/func_8001328C.c"),
                    "-o", str(directory / "transform-wrapper-host.o")], check=True)
    library = directory / "projection-host.so"
    source = function_source("func_80017370")
    subprocess.run(["gcc", "-shared", "-fPIC", "-O2", "-DOFFROAD_HOST_TEST",
                    "-ffp-contract=off", "-fno-fast-math", "-I", str(ROOT / "include"),
                    str(source), str(ROOT / "tests/projection_host_globals.c"),
                    "-o", str(library)], check=True)
    native_library = ctypes.CDLL(str(library.resolve()))
    native = native_library.func_80017370
    native.argtypes = [ctypes.c_void_p, ctypes.POINTER(ctypes.c_void_p),
                       ctypes.c_int, ctypes.POINTER(ctypes.c_void_p)]
    native.restype = None
    for seed in range(count):
        memory, _, _ = fixture(seed, identity=bool(seed % 2))
        expected = dict(memory)
        last = (-2, -1, 0, 1, 3, 23)[seed % 6]
        project(expected, MATRIX, last)
        buffers = {}
        for base, size in ((MATRIX, 64), (SOURCE, 768), (DEST, 768)):
            addresses = list(range(base - 16, base + size + 16, 4))
            buffer = (ctypes.c_uint32 * len(addresses))(*(geti(memory, a) for a in addresses))
            buffers[base] = (buffer, addresses, ctypes.addressof(buffer) + 16)
        ctypes.c_float.in_dll(native_library, "D_8006D090").value = getf(memory, SCALE)
        source_cursor = ctypes.c_void_p(buffers[SOURCE][2])
        dest_cursor = ctypes.c_void_p(buffers[DEST][2])
        native(buffers[MATRIX][2], ctypes.byref(source_cursor), last, ctypes.byref(dest_cursor))
        assert source_cursor.value - buffers[SOURCE][2] == max(0, last + 1) * 12
        assert dest_cursor.value - buffers[DEST][2] == max(0, last + 1) * 24
        for buffer, addresses, _ in buffers.values():
            assert all(value == geti(expected, a) for value, a in zip(buffer, addresses)), ("host", seed)
    print(f"host projection: {count} C/oracle cases passed", flush=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--candidates", type=Path, default=ROOT / "build/asm-differ")
    parser.add_argument("--cases", type=int, default=256)
    parser.add_argument("--report", type=Path, required=True)
    args = parser.parse_args()
    args.report.unlink(missing_ok=True)
    if args.cases < 24:
        parser.error("at least 24 cases required")
    rom = (ROOT / "baseroms/offroad.us.z64").read_bytes()
    candidates, hashes = {}, {}
    for address in (0x80013238, 0x80013260, 0x8001328C, 0x80017370):
        name = f"func_{address:08X}"
        source = ROOT / "src/nonmatching/geometry" / (name + ".c")
        if not source.exists():
            source = ROOT / "src/c_targets" / (name + ".c")
        directory = args.candidates / name
        assert source.read_bytes() == (directory / "source.c").read_bytes(), "stale source"
        candidates[address] = (directory / "candidate.full.bin").read_bytes()
        if address in (0x80013238, 0x80013260, 0x80017370):
            start = address - 0x80000000 + 0xC00
            assert candidates[address][:SIZES[address]] == rom[start:start + SIZES[address]]
            assert not any(candidates[address][SIZES[address]:])
        hashes[name] = {"source_sha256": hashlib.sha256(source.read_bytes()).hexdigest(),
                        "candidate_sha256": hashlib.sha256(candidates[address]).hexdigest()}
    counts = {}
    for entry in (0x80017370, 0x8001328C, 0x80013238, 0x80013260):
        for i in range(args.cases):
            memory, position, height = fixture(i, identity=entry == 0x80017370, alias=bool((i // 4) % 2))
            if entry == 0x80017370 and (i // 6) % 2:
                puti(memory, DEST_CURSOR, SOURCE)
            expected = dict(memory)
            last = (-2, -1, 0, 1, 3, 23)[i % 6]
            mode = (0, 1, -1, 2)[i % 4]
            if entry == 0x80017370:
                project(expected, MATRIX, last)
            else:
                caller(expected, position, height, mode if entry == 0x8001328C else int(entry == 0x80013260))
            for label, overrides in (("ROM", {}), ("C", candidates)):
                actual = execute(rom, overrides, memory, entry, position, height, mode, last)
                mismatches = [hex(a) for a in memory if actual[a] != expected[a]]
                assert not mismatches, (hex(entry), i, label, mismatches[:8])
        counts[f"func_{entry:08X}"] = args.cases
        print(f"{entry:08X}: {args.cases} ROM/C/oracle cases passed", flush=True)
    memory, position, height = fixture(29)
    expected = dict(memory)
    caller(expected, position, height, 0)
    # Change the final cursor write to a nop; arithmetic stays untouched.
    corrupt = bytearray(candidates[0x8001328C])
    stores = [i for i in range(0, len(corrupt), 4) if int.from_bytes(corrupt[i:i+4], "big") & 0xFC00FFFF == 0xAC00F7D0]
    assert len(stores) == 1
    corrupt[stores[0]:stores[0]+4] = bytes(4)
    altered = dict(candidates)
    altered[0x8001328C] = bytes(corrupt)
    assert execute(rom, altered, memory, 0x8001328C, position, height) != expected
    memory, position, height = fixture(29, identity=True)
    # An odd X crosses an integer-half boundary under the deliberate +1 error.
    putf(memory, SOURCE, 7.0)
    putf(memory, SOURCE + 8, 2.0)
    putf(memory, SCALE, 128.0)
    expected = dict(memory)
    project(expected, MATRIX, 0)
    corrupt = bytearray(candidates[0x80017370])
    multiply = next(i for i in range(0, len(corrupt), 4)
                    if int.from_bytes(corrupt[i:i+4], "big") & 0xFFE0003F == 0x46000002)
    corrupt[multiply + 3] &= 0xC0
    altered = dict(candidates)
    altered[0x80017370] = bytes(corrupt)
    assert execute(rom, altered, memory, 0x80017370, last=0) != expected
    host_projection(args.candidates, args.cases)
    report = {"cases": counts, "mismatches": 0, "negative_controls_detected": 2,
              "host_wrapper_compile_passed": True,
              "host_projection_cases": args.cases,
              "artifacts": hashes, "rom_sha256": hashlib.sha256(rom).hexdigest(),
              "test_sha256": hashlib.sha256(Path(__file__).read_bytes()).hexdigest(),
              "header_sha256": hashlib.sha256((ROOT / "include/offroad_projection.h").read_bytes()).hexdigest(),
              "scope": "Real matrix and projection instructions; ROM/C/oracle, ABI, full fixture memory; finite conversion-safe inputs, not hardware timing/exception validation."}
    args.report.parent.mkdir(parents=True, exist_ok=True)
    args.report.write_text(json.dumps(report, indent=2) + "\n")


if __name__ == "__main__":
    main()
