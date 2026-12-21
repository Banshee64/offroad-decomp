#!/usr/bin/env python3
"""Compare the indexed vertex projector's ROM and C implementations with an oracle."""
import argparse
import ctypes
import hashlib
import json
import random
import struct
import subprocess
import tempfile
from pathlib import Path

from unicorn import Uc, UC_ARCH_MIPS, UC_MODE_MIPS32, UC_MODE_BIG_ENDIAN
from unicorn import mips_const as r
from test_transform_pipeline_mips import f32, putf, puti, getf, geti, half_integer
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "scripts"))
from c_modules import function_source, resolve_includes  # functions merged into modules

ROOT = Path(__file__).resolve().parent.parent
ENTRY, SIZE = 0x80013450, 0x1FC
STOP, STACK = 0x80700000, 0x807FF000
MATRIX, VERTICES, DEST, STREAM, CURSOR = (0x80300000, 0x80301000, 0x80302000,
                                       0x80303000, 0x80304000)
MATRIX_PTR, DEST_PTR, SCALE = 0x8007F89C, 0x8007F87C, 0x8006D090
HEADERS = (-1, 0, 1, 2, 3, 5, 7, 15)
BUFFERS = ((MATRIX, 48), (VERTICES, 16 * 12), (DEST, 16 * 24), (STREAM, 128))


def fixture(seed, last):
    rng = random.Random(seed)
    memory = {}
    for base, size in (*BUFFERS, (CURSOR, 4)):
        for address in range(base - 16, base + size + 16, 4):
            puti(memory, address, rng.getrandbits(32))
    for i in range(12):
        putf(memory, MATRIX + 4 * i, f32(rng.uniform(-4, 4)))
    # Include negative/near-plane depths and depths beyond the other projector's cap.
    if seed % 8 != 7:
        for i in range(8, 11):
            putf(memory, MATRIX + i * 4, 0.0)
        putf(memory, MATRIX + 44, (-8.0, 0.0, 0.5, 1.0, 1.5, 65536.0, 131072.0)[seed % 8])
    for i in range(16 * 3):
        putf(memory, VERTICES + i * 4, f32(rng.uniform(-100, 100)))
    puti(memory, STREAM, last)
    indices = [rng.randrange(16) for _ in range(max(1, last + 1))]
    if len(indices) > 1:
        indices[-1] = indices[0]
    for i, index in enumerate(indices):
        puti(memory, STREAM + 4 + i * 4, index)
    puti(memory, CURSOR, STREAM)
    puti(memory, MATRIX_PTR, MATRIX)
    puti(memory, DEST_PTR, DEST)
    putf(memory, SCALE, (64.0, 0.0, -32.0, 128.0)[seed % 4])
    return memory, f32((seed % 9 - 4) * 0.75), indices


def oracle(memory, height, indices):
    result = dict(memory)
    for index in indices:
        x, y, z = [getf(result, VERTICES + index * 12 + i * 4) for i in range(3)]
        y = f32(y + height)
        m = [getf(result, MATRIX + i * 4) for i in range(12)]
        tx = f32(f32(f32(f32(m[0] * x) + m[3]) + f32(m[1] * y)) + f32(m[2] * z))
        ty = f32(f32(f32(f32(m[6] * z) + m[7]) + f32(m[5] * y)) + f32(m[4] * x))
        depth = f32(f32(f32(m[9] * y) + m[11]) + f32(f32(m[10] * z) + f32(m[8] * x)))
        depth = max(depth, 1.0)
        factor = f32(getf(result, SCALE) / depth)
        values = (tx, ty, depth, f32(tx * factor), f32(ty * factor))
        for word, value in enumerate(values):
            puti(result, DEST + index * 24 + word * 4, half_integer(value))
    puti(result, CURSOR, STREAM + 4 * (1 + len(indices)))
    return result


def execute(code, memory, height):
    mu = Uc(UC_ARCH_MIPS, UC_MODE_MIPS32 | UC_MODE_BIG_ENDIAN)
    mu.mem_map(0, 0x800000)
    mu.mem_write(ENTRY & 0x1FFFFFFF, code)
    for address, value in memory.items():
        mu.mem_write(address & 0x1FFFFFFF, value)
    mu.reg_write(r.UC_MIPS_REG_CP0_STATUS, 1 << 29)
    mu.reg_write(r.UC_MIPS_REG_SP, STACK)
    mu.reg_write(r.UC_MIPS_REG_RA, STOP)
    saved = {getattr(r, f"UC_MIPS_REG_{i}"): 0x13570000 + i for i in (*range(16, 24), 30)}
    saved.update({getattr(r, f"UC_MIPS_REG_F{i}"): 0x3F123400 + i for i in range(20, 32, 2)})
    for register, value in saved.items():
        mu.reg_write(register, value)
    mu.reg_write(r.UC_MIPS_REG_F12, struct.unpack(">I", struct.pack(">f", height))[0])
    mu.reg_write(r.UC_MIPS_REG_A1, VERTICES)
    mu.reg_write(r.UC_MIPS_REG_A2, CURSOR)
    mu.emu_start(ENTRY, STOP, timeout=3000000, count=50000)
    assert mu.reg_read(r.UC_MIPS_REG_PC) == STOP, "execution limit"
    assert mu.reg_read(r.UC_MIPS_REG_SP) == STACK, "stack restoration"
    assert mu.reg_read(r.UC_MIPS_REG_RA) == STOP, "return address preservation"
    assert all(mu.reg_read(k) == v for k, v in saved.items()), "callee-saved registers"
    return {address: bytes(mu.mem_read(address & 0x1FFFFFFF, 4)) for address in memory}


def test_host(source, seeds):
    class GuardedCursor(ctypes.Structure):
        _fields_ = [("before", ctypes.c_uint32 * 4), ("cursor", ctypes.c_void_p),
                    ("after", ctypes.c_uint32 * 4)]

    with tempfile.TemporaryDirectory(prefix="offroad-indexed-host-") as tmp:
        library_path = Path(tmp) / "candidate.so"
        subprocess.run(["gcc", "-O2", "-ffp-contract=off", "-shared", "-fPIC",
                        "-DOFFROAD_HOST_TEST", "-I", str(ROOT / "include"), str(source),
                        str(ROOT / "tests/indexed_projection_host_globals.c"),
                        "-o", str(library_path)], check=True)
        library = ctypes.CDLL(str(library_path))
        native = library.func_80013450
        native.argtypes = [ctypes.c_float, ctypes.c_void_p, ctypes.POINTER(ctypes.c_void_p)]
        native.restype = None
        matrix_pointer = ctypes.c_void_p.in_dll(library, "D_8007F89C")
        destination_pointer = ctypes.c_void_p.in_dll(library, "D_8007F87C")
        scale = ctypes.c_float.in_dll(library, "D_8006D090")
        cases = 0
        for seed in range(seeds):
            for last in HEADERS:
                memory, height, indices = fixture(seed, last)
                want = oracle(memory, height, indices)
                # Translate numeric words, not raw bytes, across host endianness.
                buffers = {}
                for base, size in BUFFERS:
                    addresses = range(base - 16, base + size + 16, 4)
                    buffers[base] = (ctypes.c_uint32 * len(addresses))(
                        *(struct.unpack(">I", memory[address])[0] for address in addresses))
                pointers = {base: ctypes.addressof(buffer) + 16 for base, buffer in buffers.items()}
                matrix_pointer.value = pointers[MATRIX]
                destination_pointer.value = pointers[DEST]
                scale.value = getf(memory, SCALE)
                cursor = GuardedCursor()
                cursor.before[:] = [struct.unpack(">I", memory[CURSOR - 16 + i * 4])[0]
                                    for i in range(4)]
                cursor.after[:] = [struct.unpack(">I", memory[CURSOR + 4 + i * 4])[0]
                                   for i in range(4)]
                cursor.cursor = pointers[STREAM]
                before, after = list(cursor.before), list(cursor.after)
                cursor_address = ctypes.cast(ctypes.byref(cursor, GuardedCursor.cursor.offset),
                                             ctypes.POINTER(ctypes.c_void_p))
                native(height, pointers[VERTICES], cursor_address)
                assert cursor.cursor == pointers[STREAM] + 4 * (1 + len(indices)), "host cursor"
                assert list(cursor.before) == before and list(cursor.after) == after, "host cursor guards"
                assert matrix_pointer.value == pointers[MATRIX], "host matrix global"
                assert destination_pointer.value == pointers[DEST], "host destination global"
                assert struct.pack(">f", scale.value) == memory[SCALE], "host scale global"
                for base, buffer in buffers.items():
                    for index, value in enumerate(buffer):
                        address = base - 16 + index * 4
                        assert struct.pack(">I", value) == want[address], ("host", seed, last, hex(address))
                cases += 1
    return cases


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--report", type=Path, default=Path("/tmp/offroad-indexed-projection.json"))
    parser.add_argument("--seeds", type=int, default=64)
    args = parser.parse_args()
    if args.seeds < 1:
        parser.error("--seeds must be positive")
    args.report.unlink(missing_ok=True)
    source = function_source("func_80013450")
    directory = ROOT / "build/asm-differ/func_80013450"
    assert source.read_bytes() == (directory / "source.c").read_bytes(), "stale candidate"
    candidate = (directory / "candidate.full.bin").read_bytes()
    rom = (ROOT / "baseroms/offroad.us.z64").read_bytes()
    offset = ENTRY - 0x80000000 + 0xC00
    retail = rom[offset:offset + SIZE]
    assert len(retail) == SIZE and candidate[:SIZE] == retail, "indexed projector no longer matches"
    assert len(candidate) - SIZE < 16 and not any(candidate[SIZE:]), "unexpected code tail"
    cases = 0
    for seed in range(args.seeds):
        for last in HEADERS:
            memory, height, indices = fixture(seed, last)
            want = oracle(memory, height, indices)
            for label, code in (("ROM", retail), ("C", candidate)):
                got = execute(code, memory, height)
                differences = [hex(address) for address in memory if got[address] != want[address]]
                assert not differences, (label, seed, last, differences[:8])
            cases += 1
    memory, height, indices = fixture(0, 3)
    want = oracle(memory, height, indices)
    mutants = {
        "single_vertex_only": (0x80013478, 0x24090000),
        "height_ignored": (0x800134D8, 0x46000306),
        "missing_positive_depth_clamp": (0x800135A4, 0),
    }
    for label, (address, word) in mutants.items():
        mutant = bytearray(retail)
        mutant[address - ENTRY:address - ENTRY + 4] = struct.pack(">I", word)
        assert execute(bytes(mutant), memory, height) != want, ("accepted negative control", label)
    host_cases = test_host(source, args.seeds)
    report = {"cases": cases, "seeds": args.seeds, "mismatches": 0, "retail_bytes": SIZE,
              "negative_controls_rejected": list(mutants), "host_compile_passed": True,
              "host_cases": host_cases, "indexed_bytes_match": True,
              "source_sha256": hashlib.sha256(source.read_bytes()).hexdigest(),
              "test_sha256": hashlib.sha256(Path(__file__).read_bytes()).hexdigest(),
              "candidate_sha256": hashlib.sha256(candidate).hexdigest(),
              "rom_sha256": hashlib.sha256(rom).hexdigest(),
              "scope": "Finite conversion-safe inputs; disjoint buffers; repeated/sparse indices, positive depth clamp, no depth saturation, word-five preservation, cursor and ABI. No hardware timing or NaN/overflow validation."}
    args.report.parent.mkdir(parents=True, exist_ok=True)
    args.report.write_text(json.dumps(report, indent=2) + "\n")
    print(f"indexed projector: {cases} ROM/C/oracle cases and {len(mutants)} negative controls passed")
    print(f"host indexed projector: {host_cases} C/oracle cases passed")


if __name__ == "__main__":
    main()
