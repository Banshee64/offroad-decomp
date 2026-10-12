#!/usr/bin/env python3
"""Validate the plane-gated model dispatcher against ROM and a float32 oracle."""
import argparse
import hashlib
import json
import random
import struct
import subprocess
import tempfile
from pathlib import Path

from unicorn import Uc, UC_ARCH_MIPS, UC_MODE_MIPS32, UC_MODE_BIG_ENDIAN, UC_HOOK_CODE, UC_HOOK_MEM_WRITE
from unicorn import mips_const as r
from test_transform_pipeline_mips import f32, putf, puti, getf, geti

ROOT = Path(__file__).resolve().parent.parent
ENTRY, END = 0x80013AC8, 0x80013C70
MUL, PROJECT, FACE = 0x8001317C, 0x80017370, 0x80013E7C
STUBS = {target: 0x80600000 + i * 0x100 for i, target in enumerate((MUL, PROJECT, FACE))}
STOP, SP = 0x80700000, 0x807FF000
CAMERAS, MODEL, OWNER = (0x80300000, 0x80300100), 0x80301000, 0x80302000
VERTICES, OTHER_VERTICES, FACES, OTHER_FACES = 0x80303000, 0x80303400, 0x80304000, 0x80304400
CAMERA_POINTER, TRANSFORM, PRODUCT, OUTPUT, STATE = 0x80100100, 0x801067F0, 0x80102070, 0x801033F8, 0x800D5500


def state(memory):
    return memory[STATE][0]


def set_state(memory, value):
    memory[STATE] = bytes([value & 255]) + memory[STATE][1:]


def fixture(seed):
    rng, memory = random.Random(seed), {}
    for base, size in (*((at, 72) for at in CAMERAS), (MODEL, 88), (OWNER, 96),
                       (VERTICES, 256), (OTHER_VERTICES, 256), (FACES, 192), (OTHER_FACES, 192),
                       (TRANSFORM, 48), (PRODUCT, 48), (OUTPUT, 8 * 24), (STATE, 4), (CAMERA_POINTER, 4)):
        for at in range(base - 16, base + size + 16, 4):
            puti(memory, at, rng.getrandbits(32))
    for base, size in (*((at, 72) for at in CAMERAS), (TRANSFORM, 48), (PRODUCT, 48)):
        for at in range(base, base + size, 4):
            putf(memory, at, f32(rng.uniform(-8, 8)))
    if seed % 8 != 7:
        terms = ((1.0, 2.0, 3.0), (-1.0, -2.0, -3.0), (0.0, 0.0, 0.0),
                 (0.0, 0.0, 2.0 ** -20), (0.0, 0.0, -(2.0 ** -20)),
                 (2.0 ** 24, -(2.0 ** 24), -0.25), (-0.0, -0.0, -0.0))[seed % 8]
        for row in range(3):
            putf(memory, TRANSFORM + row * 16 + 4, 1.0)
            putf(memory, TRANSFORM + row * 16 + 12, 0.0)
            putf(memory, CAMERAS[0] + 60 + row * 4, terms[row])
    puti(memory, CAMERA_POINTER, CAMERAS[0])
    puti(memory, MODEL + 28, (-1, 0, 3, 7)[(seed // 8) % 4])
    puti(memory, MODEL + 32, VERTICES)
    puti(memory, MODEL + 40, (-1, 0, 1, 4)[(seed // 32) % 4])
    puti(memory, MODEL + 44, FACES)
    for offset in (-80, -76, -72, -68, 0, 4, 8, 12, 16, 20, 24, 28):
        puti(memory, SP + offset, rng.getrandbits(32))
    return memory


def plane_value(memory):
    camera = geti(memory, CAMERA_POINTER)
    terms = []
    for row in range(3):
        delta = f32(getf(memory, camera + 60 + row * 4) - getf(memory, TRANSFORM + row * 16 + 12))
        terms.append(f32(delta * getf(memory, TRANSFORM + row * 16 + 4)))
    return f32(terms[2] + f32(terms[0] + terms[1]))


def matrix_product(memory, left, right, product):
    a = [getf(memory, left + i * 4) for i in range(12)]
    b = [getf(memory, right + i * 4) for i in range(12)]
    for row in range(3):
        for col in range(4):
            value = f32(f32(f32(a[row * 4] * b[col]) + f32(a[row * 4 + 1] * b[4 + col]))
                        + f32(a[row * 4 + 2] * b[8 + col]))
            putf(memory, product + row * 16 + col * 4, value)


def effect(memory, target, seed, number):
    if target == PROJECT:
        puti(memory, OUTPUT, 0xC0110000 + seed)
    if not seed & 8:
        return
    if target == MUL:
        puti(memory, CAMERA_POINTER, CAMERAS[1])
        puti(memory, MODEL + 28, 3)
        puti(memory, MODEL + 32, OTHER_VERTICES)
        set_state(memory, 0x91)
    elif target == PROJECT:
        puti(memory, MODEL + 40, (-1, 0, 2, 4)[(seed // 16) % 4])
        puti(memory, MODEL + 44, OTHER_FACES)
        set_state(memory, 0x92)
    else:
        puti(memory, MODEL + 40, -1)
        puti(memory, MODEL + 44, FACES)
        set_state(memory, 0xA0 + number)


def signed(memory, at):
    return struct.unpack(">i", memory[at])[0]


def oracle(memory, seed):
    result, events = dict(memory), []
    original_state = state(result)
    plane = plane_value(result)
    set_state(result, 128)
    if not plane < 0.0:
        left = geti(result, CAMERA_POINTER) + 12
        events.append(("matrix", left, TRANSFORM, PRODUCT, state(result)))
        matrix_product(result, left, TRANSFORM, PRODUCT)
        effect(result, MUL, seed, 0)
        camera = geti(result, CAMERA_POINTER)
        for row in range(3):
            at = PRODUCT + row * 16 + 12
            putf(result, at, f32(getf(result, at) + getf(result, camera + 24 + row * 16)))
        events.append(("project", PRODUCT, geti(result, MODEL + 32), signed(result, MODEL + 28), OUTPUT,
                       tuple(geti(result, PRODUCT + i * 4) for i in range(12)), state(result)))
        effect(result, PROJECT, seed, 0)
        count, face = signed(result, MODEL + 40), geti(result, MODEL + 44)
        for i in range(count + 1):
            events.append(("face", OWNER, face + i * 24, OUTPUT, state(result)))
            effect(result, FACE, seed, i)
    set_state(result, original_state)
    return result, events, [128, original_state]


def execute(code, memory, seed):
    mu = Uc(UC_ARCH_MIPS, UC_MODE_MIPS32 | UC_MODE_BIG_ENDIAN)
    mu.mem_map(0, 0x800000)
    loaded, counts = bytearray(code), dict.fromkeys(STUBS, 0)
    for offset in range(0, len(code), 4):
        word = struct.unpack_from(">I", code, offset)[0]
        target = (ENTRY & 0xF0000000) | ((word & 0x03FFFFFF) << 2)
        if word >> 26 == 3 and target in STUBS:
            struct.pack_into(">I", loaded, offset, (3 << 26) | ((STUBS[target] >> 2) & 0x03FFFFFF))
            counts[target] += 1
    assert all(count == 1 for count in counts.values()), counts
    mu.mem_write(ENTRY & 0x1FFFFFFF, bytes(loaded))
    for stub in STUBS.values():
        mu.mem_write(stub & 0x1FFFFFFF, struct.pack(">II", 0x03E00008, 0))
    for at, value in memory.items():
        mu.mem_write(at & 0x1FFFFFFF, value)
    def read(at):
        return struct.unpack(">I", mu.mem_read(at & 0x1FFFFFFF, 4))[0]
    def write(at, value):
        mu.mem_write(at & 0x1FFFFFFF, struct.pack(">I", value & 0xFFFFFFFF))
    def snapshot():
        return {at: bytes(mu.mem_read(at & 0x1FFFFFFF, 4)) for at in memory}
    mu.reg_write(r.UC_MIPS_REG_CP0_STATUS, 1 << 29)
    for register, value in ((r.UC_MIPS_REG_SP, SP), (r.UC_MIPS_REG_RA, STOP),
                            (r.UC_MIPS_REG_A0, OWNER),
                            (r.UC_MIPS_REG_A1, 0xDEAD0000 if plane_value(memory) < 0.0 else MODEL)):
        mu.reg_write(register, value)
    saved = {getattr(r, f"UC_MIPS_REG_{i}"): 0x12560000 + i for i in (*range(16, 24), 30)}
    saved.update({getattr(r, f"UC_MIPS_REG_F{i}"): 0x3F246800 + i for i in range(20, 32, 2)})
    for register, value in saved.items():
        mu.reg_write(register, value)
    events, writes, faces = [], [], [0]
    targets = {stub: target for target, stub in STUBS.items()}
    def callback(uc, address, size, data):
        target = targets[address]
        args = [uc.reg_read(getattr(r, f"UC_MIPS_REG_A{i}")) for i in range(4)]
        before = snapshot()
        after = dict(before)
        if target == MUL:
            events.append(("matrix", *args[:3], state(before)))
            matrix_product(after, *args[:3])
        elif target == PROJECT:
            assert SP - 48 <= args[1] <= SP - 4 and SP - 48 <= args[3] <= SP - 4, (
                "project cursor addresses", [hex(a) for a in args], events)
            count = args[2] if args[2] < 0x80000000 else args[2] - 0x100000000
            events.append(("project", args[0], read(args[1]), count, read(args[3]),
                           tuple(read(PRODUCT + i * 4) for i in range(12)), state(before)))
            assert args[1] != args[3], "cursor slots alias"
            write(args[1], read(args[1]) + 12 * max(1, count + 1))
            write(args[3], read(args[3]) + 24 * max(1, count + 1))
        else:
            events.append(("face", *args[:3], state(before)))
        effect(after, target, seed, faces[0])
        if target == FACE:
            faces[0] += 1
        for at, value in after.items():
            if value != before[at]:
                uc.mem_write(at & 0x1FFFFFFF, value)
        for i in (*range(2, 16), 24, 25):
            uc.reg_write(getattr(r, f"UC_MIPS_REG_{i}"), 0xACCE0000 + i)
        for i in range(0, 20, 2):
            uc.reg_write(getattr(r, f"UC_MIPS_REG_F{i}"), 0xBF100000 + i)
    def memory_write(uc, access, address, size, value, data):
        if address & 0x1FFFFFFF == STATE & 0x1FFFFFFF:
            assert size == 1, "state store width"
            writes.append(value & 255)
    for stub in STUBS.values():
        mu.hook_add(UC_HOOK_CODE, callback, begin=stub, end=stub)
    # Unicorn reports physical writes. A global hook interfered with the ROM's
    # JAL stack-store delay slot; watch only the state byte needed by this test.
    mu.hook_add(UC_HOOK_MEM_WRITE, memory_write, begin=STATE & 0x1FFFFFFF, end=STATE & 0x1FFFFFFF)
    try:
        mu.emu_start(ENTRY, STOP, timeout=3000000, count=50000)
    except Exception as error:
        raise AssertionError(("execution", hex(mu.reg_read(r.UC_MIPS_REG_PC)), events)) from error
    assert mu.reg_read(r.UC_MIPS_REG_PC) == STOP, "execution limit"
    assert mu.reg_read(r.UC_MIPS_REG_SP) == SP, "stack restoration"
    assert all(mu.reg_read(k) == v for k, v in saved.items()), "callee-saved registers"
    return snapshot(), events, writes


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--cases", type=int, default=512)
    parser.add_argument("--report", type=Path, default=Path("/tmp/offroad-plane-renderer.json"))
    args = parser.parse_args()
    if args.cases < 1:
        parser.error("--cases must be positive")
    args.report.unlink(missing_ok=True)
    directory = ROOT / "build/asm-differ/func_80013AC8"
    metadata = json.loads((directory / "metadata.json").read_text())
    source = ROOT / metadata["source"]
    source_bytes, test_bytes = source.read_bytes(), Path(__file__).read_bytes()
    assert source_bytes == (directory / "source.c").read_bytes(), "stale candidate"
    candidate = (directory / "candidate.full.bin").read_bytes()
    rom = (ROOT / "baseroms/offroad.us.z64").read_bytes()
    offset = ENTRY - 0x80000000 + 0xC00
    retail = rom[offset:offset + END - ENTRY]
    callbacks, paths = 0, dict.fromkeys(("culled", "empty", "faces"), 0)
    for seed in range(args.cases):
        memory = fixture(seed)
        want, events, writes = oracle(memory, seed)
        for label, code in (("ROM", retail), ("C", candidate)):
            got, calls, stores = execute(code, memory, seed)
            assert calls == events, (label, seed, "callbacks", calls, events)
            assert stores == writes, (label, seed, "state writes", stores, writes)
            differences = [hex(at) for at in memory if got[at] != want[at]]
            assert not differences, (label, seed, differences[:8])
        callbacks += len(events)
        paths["culled" if not events else "empty" if len(events) == 2 else "faces"] += 1
    compare = struct.unpack_from(">I", retail, 0x80013B68 - ENTRY)[0]
    assert compare & 63 == 60
    mutations = {"reject_zero_plane": (0x80013B68, compare ^ 2),
                 "missing_state_override": (0x80013B7C, 0),
                 "missing_state_restore": (0x80013C4C, 0),
                 "wrong_face_stride": (0x80013C44, 0x2631001C)}
    rejected = {}
    for name, (at, word) in mutations.items():
        code = bytearray(retail)
        assert struct.unpack_from(">I", code, at - ENTRY)[0] != word
        struct.pack_into(">I", code, at - ENTRY, word)
        for seed in range(256):
            memory = fixture(seed)
            want, events, writes = oracle(memory, seed)
            got, calls, stores = execute(bytes(code), memory, seed)
            if got != want or calls != events or stores != writes:
                rejected[name] = seed
                break
        assert name in rejected, ("accepted negative control", name)
    with tempfile.TemporaryDirectory(prefix="offroad-plane-host-") as tmp:
        subprocess.run(["gcc", "-O2", "-DOFFROAD_HOST_TEST", "-I", str(ROOT / "include"),
                        "-c", str(source), "-o", str(Path(tmp) / "candidate.o")], check=True)
    assert source.read_bytes() == source_bytes, "source changed during validation"
    assert Path(__file__).read_bytes() == test_bytes, "test changed during validation"
    assert (directory / "candidate.full.bin").read_bytes() == candidate, "candidate changed during validation"
    report = {"cases": args.cases, "callbacks": callbacks, "paths": paths, "mismatches": 0,
              "negative_controls_rejected": rejected, "host_compile_passed": True,
              "indexed_bytes_match": metadata["indexed_bytes_match"], "retail_bytes": END - ENTRY,
              "candidate_bytes": len(candidate), "source_sha256": hashlib.sha256(source_bytes).hexdigest(),
              "candidate_sha256": hashlib.sha256(candidate).hexdigest(),
              "test_sha256": hashlib.sha256(test_bytes).hexdigest(), "rom_sha256": hashlib.sha256(rom).hexdigest(),
              "scope": "Finite float32 plane boundaries, signed counts, disjoint buffers, callback changes and ABI. Three mocked callees; not projection/rendering correctness, NaNs, malformed memory or hardware timing."}
    args.report.parent.mkdir(parents=True, exist_ok=True)
    args.report.write_text(json.dumps(report, indent=2) + "\n")
    print(f"plane renderer: {args.cases} ROM/C/oracle cases, {callbacks} callbacks passed")


if __name__ == "__main__":
    main()
