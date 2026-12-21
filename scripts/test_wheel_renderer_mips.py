#!/usr/bin/env python3
"""Compare the complete wheel dispatcher with retail and a call/state oracle."""
import argparse
import hashlib
import json
import random
import struct
import subprocess
import tempfile
from pathlib import Path

from unicorn import Uc, UC_ARCH_MIPS, UC_MODE_MIPS32, UC_MODE_BIG_ENDIAN, UC_HOOK_CODE
from unicorn import mips_const as r
from test_transform_pipeline_mips import f32, putf, puti, getf, geti
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "scripts"))
from c_modules import function_source, resolve_includes  # functions merged into modules

ROOT = Path(__file__).resolve().parent.parent
ENTRY, END = 0x80013908, 0x80013AC8
MUL, PROJECT, BATCH, FACE, PENDING = 0x8001317C, 0x80017370, 0x80014820, 0x80013E7C, 0x80013C70
STUBS = {target: 0x80600000 + i * 0x100 for i, target in enumerate((MUL, PROJECT, BATCH, FACE, PENDING))}
STOP, SP = 0x80700000, 0x807FF000
WHEEL, MODEL, OTHER_MODEL, TRANSFORM = 0x80300000, 0x80301000, 0x80302000, 0x80303000
VERTICES, FACES, OTHER_FACES, OWNER = 0x80304000, 0x80308000, 0x80309000, 0x8030A000
LISTS = (0, 0x8030B000, 0x8030C000)
REQUEUED = 0x8030D000
LEFT, PRODUCT, OUTPUT = 0x80103BB8, 0x80102070, 0x801033F8
LOD_INDEX, HEADER_VALUE = 0x8007F7F4, 0x8007F7C4


def signed(memory, address):
    return struct.unpack(">i", memory[address])[0]


def fixture(seed):
    rng = random.Random(seed)
    memory = {}
    for base, size in ((WHEEL, 20), (MODEL, 88), (OTHER_MODEL, 88), (TRANSFORM, 48),
                       (VERTICES, 3 * 1024), (FACES, 3 * 128), (OTHER_FACES, 128),
                       (OWNER, 256), (LEFT, 48), (PRODUCT, 48), (OUTPUT, 64 * 24)):
        for at in range(base - 16, base + size + 16, 4):
            puti(memory, at, rng.getrandbits(32))
    for base in (TRANSFORM, LEFT, PRODUCT):
        for i in range(12):
            putf(memory, base + i * 4, f32(rng.uniform(-4, 4)))
    putf(memory, WHEEL, f32(rng.uniform(-128, 128)))
    putf(memory, WHEEL + 4, f32(rng.uniform(-128, 128)))
    puti(memory, WHEEL + 8, MODEL)
    puti(memory, WHEEL + 12, LISTS[(seed // 3) % 3])
    puti(memory, LOD_INDEX, seed % 3)
    puti(memory, HEADER_VALUE, 0xBAD01234)
    puti(memory, SP + 8, 0xBAD05678)
    putf(memory, MODEL, (-23.75, -0.5, 0.0, 17.5)[seed % 4])
    for lod in range(3):
        record = MODEL + 28 + lod * 20
        puti(memory, record, (-1, 0, 30, 31, 32, 33, 63)[(seed // 3 + lod) % 7])
        puti(memory, record + 4, VERTICES + lod * 1024)
        puti(memory, record + 12, (-1, 0, 1, 3)[(seed // 7 + lod) % 4])
        puti(memory, record + 16, FACES + lod * 128)
    return memory, f32((seed % 17 - 8) * 0.75)


def matrix_product(memory):
    left = [getf(memory, LEFT + i * 4) for i in range(12)]
    right = [getf(memory, TRANSFORM + i * 4) for i in range(12)]
    for row in range(3):
        for col in range(4):
            value = f32(f32(f32(left[row * 4] * right[col]) +
                            f32(left[row * 4 + 1] * right[4 + col])) +
                        f32(left[row * 4 + 2] * right[8 + col]))
            putf(memory, PRODUCT + (row * 4 + col) * 4, value)


def mutate(memory, target, seed, record):
    if not seed & 1:
        return
    if target == MUL:
        puti(memory, WHEEL + 8, OTHER_MODEL)
        puti(memory, LOD_INDEX, (seed + 1) % 3)
        for row in range(3):
            putf(memory, LEFT + row * 16 + 12, f32(10.25 + row))
    elif target == PROJECT:
        # The dispatch threshold and face fields are reloaded after projection.
        puti(memory, record, 32 if signed(memory, record) < 32 else 31)
        puti(memory, record + 12, (-1, 0, 2, 3)[(seed // 3) % 4])
        puti(memory, record + 16, OTHER_FACES)
    elif target in (BATCH, FACE):
        puti(memory, WHEEL + 12, LISTS[(seed // 5) % 3])
        # Face-loop bounds/pointer are already captured, unlike pending work.
        puti(memory, record + 12, -1)
        puti(memory, record + 16, OTHER_FACES + 64)
    elif target == PENDING:
        puti(memory, WHEEL + 12, REQUEUED)


def oracle(memory, height, seed):
    result = dict(memory)
    record = MODEL + 28 + geti(memory, LOD_INDEX) * 20
    puti(result, HEADER_VALUE, int(getf(memory, MODEL)))
    for row, value in enumerate((getf(memory, WHEEL), getf(memory, WHEEL + 4), height)):
        putf(result, TRANSFORM + row * 16 + 12, value)
    events = [("matrix", LEFT, TRANSFORM, PRODUCT, geti(result, HEADER_VALUE),
               tuple(geti(result, TRANSFORM + i * 4) for i in range(12)))]
    matrix_product(result)
    mutate(result, MUL, seed, record)
    for row in range(3):
        at = PRODUCT + row * 16 + 12
        putf(result, at, f32(getf(result, at) + getf(result, LEFT + row * 16 + 12)))
    events.append(("project", PRODUCT, geti(result, record + 4), signed(result, record), OUTPUT,
                   tuple(geti(result, PRODUCT + i * 4) for i in range(12))))
    puti(result, OUTPUT, 0xC0110000 + seed)
    mutate(result, PROJECT, seed, record)
    last, face = signed(result, record + 12), geti(result, record + 16)
    if signed(result, record) < 32:
        events.append(("batch", OWNER, record - 28, OUTPUT))
        mutate(result, BATCH, seed, record)
    else:
        for index in range(last + 1):
            events.append(("face", OWNER, face + index * 24, OUTPUT))
            mutate(result, FACE, seed, record)
    pending = geti(result, WHEEL + 12)
    puti(result, SP + 8, WHEEL + 12)
    puti(result, WHEEL + 12, 0)
    if pending:
        events.append(("pending", pending, 0))
        mutate(result, PENDING, seed, record)
    return result, events


def execute(code, memory, height, seed):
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
    for at, value in memory.items():
        mu.mem_write(at & 0x1FFFFFFF, value)
    def read(at):
        return struct.unpack(">I", mu.mem_read(at & 0x1FFFFFFF, 4))[0]
    def write(at, value):
        mu.mem_write(at & 0x1FFFFFFF, struct.pack(">I", value & 0xFFFFFFFF))
    def snapshot():
        return {at: bytes(mu.mem_read(at & 0x1FFFFFFF, 4)) for at in memory}
    mu.reg_write(r.UC_MIPS_REG_CP0_STATUS, 1 << 29)
    mu.reg_write(r.UC_MIPS_REG_SP, SP)
    mu.reg_write(r.UC_MIPS_REG_RA, STOP)
    mu.reg_write(r.UC_MIPS_REG_F12, struct.unpack(">I", struct.pack(">f", height))[0])
    mu.reg_write(r.UC_MIPS_REG_A1, 0xDEADBEEF)  # The resource argument is unused.
    mu.reg_write(r.UC_MIPS_REG_A2, WHEEL)
    mu.reg_write(r.UC_MIPS_REG_A3, TRANSFORM)
    write(SP + 16, OWNER)
    saved = {getattr(r, f"UC_MIPS_REG_{i}"): 0x12560000 + i for i in (*range(16, 24), 30)}
    saved.update({getattr(r, f"UC_MIPS_REG_F{i}"): 0x3F246800 + i for i in range(20, 32, 2)})
    for register, value in saved.items():
        mu.reg_write(register, value)
    events = []
    record = MODEL + 28 + geti(memory, LOD_INDEX) * 20
    targets = {stub: target for target, stub in STUBS.items()}
    def callback(uc, address, size, data):
        target = targets[address]
        args = [uc.reg_read(getattr(r, f"UC_MIPS_REG_A{i}")) for i in range(4)]
        before = snapshot()
        after = dict(before)
        if target == MUL:
            events.append(("matrix", *args[:3], read(HEADER_VALUE),
                           tuple(read(TRANSFORM + i * 4) for i in range(12))))
            matrix_product(after)
        elif target == PROJECT:
            count = args[2] if args[2] < 0x80000000 else args[2] - 0x100000000
            events.append(("project", args[0], read(args[1]), count, read(args[3]),
                           tuple(read(PRODUCT + i * 4) for i in range(12))))
            puti(after, OUTPUT, 0xC0110000 + seed)
            write(args[1], read(args[1]) + 12 * max(1, count + 1))
            write(args[3], OUTPUT + 24 * max(1, count + 1))
        elif target in (BATCH, FACE):
            events.append(("batch" if target == BATCH else "face", *args[:3]))
        else:
            events.append(("pending", args[0], read(WHEEL + 12)))
        mutate(after, target, seed, record)
        for at, value in after.items():
            if value != before[at]:
                uc.mem_write(at & 0x1FFFFFFF, value)
        for i in (*range(2, 16), 24, 25):
            uc.reg_write(getattr(r, f"UC_MIPS_REG_{i}"), 0xACCE0000 + i)
        for i in range(0, 20, 2):
            uc.reg_write(getattr(r, f"UC_MIPS_REG_F{i}"), 0xBF100000 + i)
        uc.reg_write(r.UC_MIPS_REG_PC, uc.reg_read(r.UC_MIPS_REG_RA))
    for stub in STUBS.values():
        mu.hook_add(UC_HOOK_CODE, callback, begin=stub, end=stub)
    mu.emu_start(ENTRY, STOP, timeout=3000000, count=50000)
    assert mu.reg_read(r.UC_MIPS_REG_PC) == STOP, "execution limit"
    assert mu.reg_read(r.UC_MIPS_REG_SP) == SP, "stack restoration"
    assert all(mu.reg_read(k) == v for k, v in saved.items()), "callee-saved registers"
    return snapshot(), events


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--cases", type=int, default=512)
    parser.add_argument("--report", type=Path, default=Path("/tmp/offroad-wheel-renderer.json"))
    args = parser.parse_args()
    if args.cases < 1:
        parser.error("--cases must be positive")
    args.report.unlink(missing_ok=True)
    source = function_source("func_80013908")
    directory = ROOT / "build/asm-differ/func_80013908"
    source_bytes, test_bytes = source.read_bytes(), Path(__file__).read_bytes()
    assert source_bytes == (directory / "source.c").read_bytes(), "stale candidate"
    candidate = (directory / "candidate.full.bin").read_bytes()
    rom = (ROOT / "baseroms/offroad.us.z64").read_bytes()
    offset = ENTRY - 0x80000000 + 0xC00
    retail = rom[offset:offset + END - ENTRY]
    assert candidate == retail, "active wheel renderer must match the complete retail body"
    callbacks = 0
    paths = dict.fromkeys(("batch", "direct_faces", "direct_empty"), 0)
    for seed in range(args.cases):
        memory, height = fixture(seed)
        want, events = oracle(memory, height, seed)
        for label, code in (("ROM", retail), ("C", candidate)):
            got, calls = execute(code, memory, height, seed)
            assert calls == events, (label, seed, "callbacks", calls, events)
            differences = [hex(at) for at in memory if got[at] != want[at]]
            assert not differences, (label, seed, differences[:8])
        callbacks += len(events)
        kinds = {event[0] for event in events}
        paths["batch" if "batch" in kinds else "direct_faces" if "face" in kinds else "direct_empty"] += 1
    mutations = {"wrong_group_threshold": (0x80013A38, 0x2842001F),
                 "cached_projection_count": (0x80013A2C, 0x02401021),
                 "missing_pending_clear": (0x80013A90, 0),
                 "wrong_face_stride": (0x80013A7C, 0x2610001C)}
    rejected = {}
    for name, (at, word) in mutations.items():
        code = bytearray(retail)
        struct.pack_into(">I", code, at - ENTRY, word)
        for seed in range(128):
            memory, height = fixture(seed)
            want, events = oracle(memory, height, seed)
            got, calls = execute(bytes(code), memory, height, seed)
            if got != want or calls != events:
                rejected[name] = seed
                break
        assert name in rejected, ("accepted negative control", name)
    with tempfile.TemporaryDirectory(prefix="offroad-wheel-host-") as tmp:
        subprocess.run(["gcc", "-O2", "-DOFFROAD_HOST_TEST", "-I", str(ROOT / "include"),
                        "-c", str(source), "-o", str(Path(tmp) / "candidate.o")], check=True)
    assert source.read_bytes() == source_bytes, "source changed during validation"
    assert Path(__file__).read_bytes() == test_bytes, "test changed during validation"
    assert (directory / "candidate.full.bin").read_bytes() == candidate, "candidate changed during validation"
    report = {"cases": args.cases, "callbacks": callbacks, "dispatch_paths": paths, "mismatches": 0,
              "negative_controls_rejected": rejected, "host_compile_passed": True,
              "indexed_bytes_match": True,
              "retail_bytes": END - ENTRY, "candidate_bytes": len(candidate),
              "source_sha256": hashlib.sha256(source_bytes).hexdigest(),
              "candidate_sha256": hashlib.sha256(candidate).hexdigest(),
              "test_sha256": hashlib.sha256(test_bytes).hexdigest(),
              "rom_sha256": hashlib.sha256(rom).hexdigest(),
              "scope": "Synthetic valid LODs and disjoint buffers; dispatcher memory, arguments, callback mutations and ABI. All five callees mocked; not rendering, projection accuracy, malformed inputs or hardware timing."}
    args.report.parent.mkdir(parents=True, exist_ok=True)
    args.report.write_text(json.dumps(report, indent=2) + "\n")
    print(f"wheel renderer: {args.cases} ROM/C/oracle cases, {callbacks} callbacks passed")


if __name__ == "__main__":
    main()
