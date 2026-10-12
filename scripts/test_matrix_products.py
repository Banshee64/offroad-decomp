#!/usr/bin/env python3
"""Check matrix products against float32 oracles, host C, and original MIPS."""
import argparse
import ctypes
import hashlib
import json
import random
import struct
import subprocess
from pathlib import Path

from unicorn import Uc, UC_ARCH_MIPS, UC_MODE_MIPS32, UC_MODE_BIG_ENDIAN
from unicorn import mips_const as r

ROOT = Path(__file__).resolve().parent.parent
BASE, STACK, STOP = 0x80300000, 0x807FF000, 0x80700000


def f32(value):
    return struct.unpack(">f", struct.pack(">f", value))[0]


def oracle(values, left, right, output, columns):
    result = list(values)
    saved = [[result[right + row * 4 + col] for col in range(columns)] for row in range(3)]
    for row in range(3):
        x, y, z = result[left + row * 4:left + row * 4 + 3]
        for col in range(columns):
            result[output + row * 4 + col] = f32(f32(f32(x * saved[0][col]) +
                                                          f32(y * saved[1][col])) +
                                                     f32(z * saved[2][col]))
    return result


def pack(values, endian):
    return struct.pack(endian + "f" * len(values), *values)


def execute(code, entry, values, offsets):
    mu = Uc(UC_ARCH_MIPS, UC_MODE_MIPS32 | UC_MODE_BIG_ENDIAN)
    mu.mem_map(0, 0x800000)
    mu.mem_write(entry & 0x1FFFFFFF, code)
    mu.mem_write(BASE & 0x1FFFFFFF, pack(values, ">"))
    mu.reg_write(r.UC_MIPS_REG_CP0_STATUS, 1 << 29)
    mu.reg_write(r.UC_MIPS_REG_SP, STACK)
    mu.reg_write(r.UC_MIPS_REG_RA, STOP)
    for i, offset in enumerate(offsets):
        mu.reg_write(getattr(r, f"UC_MIPS_REG_{4+i}"), BASE + offset * 4)
    saved = {getattr(r, f"UC_MIPS_REG_{i}"): 0x24680000 + i for i in (*range(16, 24), 30)}
    for register, value in saved.items():
        mu.reg_write(register, value)
    mu.emu_start(entry, STOP, timeout=1000000, count=5000)
    assert mu.reg_read(r.UC_MIPS_REG_PC) == STOP, "execution limit or missing return"
    assert mu.reg_read(r.UC_MIPS_REG_SP) == STACK, "stack restoration"
    assert all(mu.reg_read(k) == v for k, v in saved.items()), "callee-saved registers"
    return bytes(mu.mem_read(BASE & 0x1FFFFFFF, len(values) * 4))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--candidates", type=Path, required=True)
    parser.add_argument("--sources", type=Path, default=ROOT / "src/c_targets")
    parser.add_argument("--report", type=Path, required=True)
    args = parser.parse_args()
    rom = (ROOT / "baseroms/offroad.us.z64").read_bytes()
    results = []
    for entry, columns in ((0x800130C0, 3), (0x8001317C, 4)):
        name = f"func_{entry:08X}"
        directory = args.candidates / name
        source = args.sources / (name + ".c")
        assert source.read_bytes() == (directory / "source.c").read_bytes(), "stale snapshot"
        code = (directory / "candidate.full.bin").read_bytes()
        reference = rom[entry - 0x80000000 + 0xC00:entry - 0x80000000 + 0xC00 + 188]
        assert code[:188] == reference and not any(code[188:]), "exact-byte gate"
        library = directory / "host.so"
        subprocess.run(["gcc", "-shared", "-fPIC", "-O2", "-DOFFROAD_HOST_TEST",
                        "-ffp-contract=off", "-fno-fast-math", "-I", str(ROOT / "include"),
                        str(source), "-o", str(library)], check=True)
        native = getattr(ctypes.CDLL(str(library.resolve())), name)
        native.argtypes = [ctypes.POINTER(ctypes.c_float)] * 3
        native.restype = None
        rng = random.Random(entry)
        modes = ((4, 24, 44), (4, 24, 4), (4, 24, 24), (4, 4, 4),
                 (4, 24, 8), (4, 24, 25), (4, 24, 5), (4, 4, 44))
        count = 0
        for offsets in modes:
            for seed in range(128):
                values = [f32(rng.uniform(-32, 32)) for _ in range(64)]
                if seed % 4 == 0:
                    values = [rng.choice([-0.0, 0.0, -1.0, 1.0, 2.0, 0.25]) for _ in values]
                expected = pack(oracle(values, *offsets, columns), ">")
                for binary in (reference, code):
                    assert execute(binary, entry, values, offsets) == expected, (name, offsets, seed)
                buffer = (ctypes.c_float * len(values))(*values)
                pointers = [ctypes.cast(ctypes.byref(buffer, offset * 4),
                                       ctypes.POINTER(ctypes.c_float)) for offset in offsets]
                native(*pointers)
                assert pack(list(buffer), ">") == expected, (name, "host", offsets, seed)
                count += 1
        # Changing the first multiply to a subtract must invalidate the oracle.
        instruction = next(i for i in range(0, 188, 4)
                           if int.from_bytes(reference[i:i+4], "big") & 0xFFE0003F == 0x46000002)
        corrupt = bytearray(reference)
        corrupt[instruction + 3] = (corrupt[instruction + 3] & 0xC0) | 1
        values = [float(i + 1) / 4 for i in range(64)]
        offsets = modes[0]
        assert execute(bytes(corrupt), entry, values, offsets) != pack(oracle(values, *offsets, columns), ">")
        results.append({"function": name, "cases": count, "mismatches": 0,
                        "negative_control_detected": True,
                        "source_sha256": hashlib.sha256(source.read_bytes()).hexdigest(),
                        "candidate_sha256": hashlib.sha256(code).hexdigest()})
        print(f"{name}: {count} ROM/C/host/oracle cases passed", flush=True)
    report = {"results": results, "rom_sha256": hashlib.sha256(rom).hexdigest(),
              "scope": "Finite float32 values, signed zero, eight alias layouts, full buffer guards; not hardware exceptions or timing."}
    args.report.parent.mkdir(parents=True, exist_ok=True)
    args.report.write_text(json.dumps(report, indent=2) + "\n")


if __name__ == "__main__":
    main()
