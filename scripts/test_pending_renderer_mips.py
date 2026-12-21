#!/usr/bin/env python3
"""Check pending-item rendering against retail and an independent state oracle."""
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
ENTRY, END = 0x80013C70, 0x80013E7C
PROJECT, FACE = 0x80017370, 0x80013E7C
STUBS = {PROJECT: 0x80600000, FACE: 0x80600100}
STOP, SP = 0x80700000, 0x807FF000
NODES = tuple(0x80300000 + i * 0x100 for i in range(8))
MODELS = tuple(0x80302000 + i * 0x100 for i in range(9))
CAMERAS = (0x80304000, 0x80304100)
VERTICES, FACES = 0x80305000, 0x80306000
CAMERA_POINTER, DEPTH_SLOT, STATE = 0x80100100, 0x8006D0A0, 0x800D5500
BASIS, PRODUCT, OUTPUT = 0x800970F0, 0x80102070, 0x801033F8


def state(memory):
    return memory[STATE][0]


def set_state(memory, value):
    memory[STATE] = bytes([value & 255]) + memory[STATE][1:]


def fixture(seed):
    rng, memory = random.Random(seed), {}
    for base, size in (*((at, 96) for at in NODES), *((at, 48) for at in MODELS),
                       *((at, 60) for at in CAMERAS), (VERTICES, 8 * 48),
                       (FACES, 16 * 24), (BASIS, 48), (PRODUCT, 48), (OUTPUT, 96),
                       (CAMERA_POINTER, 4), (DEPTH_SLOT, 4), (STATE, 4)):
        for at in range(base - 16, base + size + 16, 4):
            puti(memory, at, rng.getrandbits(32))
    for base, size in (*((at, 60) for at in CAMERAS), (BASIS, 48), (PRODUCT, 48)):
        for at in range(base, base + size, 4):
            putf(memory, at, f32(rng.uniform(-8, 8)))
    length = 1 + seed % 6
    for i, at in enumerate(NODES):
        puti(memory, at, NODES[i + 1] if i + 1 < length else 0)
        puti(memory, at + 4, 0)  # A poisoned-offset link load terminates early.
        for axis in range(3):
            putf(memory, at + 48 + axis * 4, f32(rng.uniform(-128, 128)))
        puti(memory, at + 84, MODELS[i])
        puti(memory, at + 92, rng.getrandbits(32))
    for i, model in enumerate(MODELS):
        puti(memory, model + 32, VERTICES + (i % 8) * 48)
        puti(memory, model + 44, FACES + i * 24)
    puti(memory, CAMERA_POINTER, CAMERAS[0])
    puti(memory, DEPTH_SLOT, (seed // 6) % 2)
    # Cancellation distinguishes the retail left-to-right float32 additions.
    if seed % 8 == 0:
        for item in NODES:
            for axis in range(3):
                putf(memory, item + 48 + axis * 4, 1.0)
        for i, value in enumerate((2.0 ** 24, -(2.0 ** 24), 0.75, -0.5)):
            putf(memory, CAMERAS[0] + 44 + i * 4, value)
    return memory


def callback_effect(memory, target, item, model, seed, number):
    if target == PROJECT:
        puti(memory, OUTPUT, 0xC0110000 + number)
        if seed & 8:
            puti(memory, model + 44, FACES + (8 + number % 8) * 24)
            puti(memory, item + 84, MODELS[8])
            puti(memory, item + 92, 0xAABBCC00 + number)
    elif seed & 8:
        # The consumer must follow links after the callback, not a cached link.
        if number == 0:
            puti(memory, item, NODES[7] if seed & 2 else 0)
        puti(memory, CAMERA_POINTER, CAMERAS[1])
        puti(memory, DEPTH_SLOT, 1 - geti(memory, DEPTH_SLOT))
        putf(memory, BASIS, f32(number + 3.25))
        set_state(memory, 0xE0 + number)


def oracle(memory, seed):
    result, events, item, number = dict(memory), [], NODES[0], 0
    original_state = state(result)
    while item:
        camera = geti(result, CAMERA_POINTER)
        position = [getf(result, item + 48 + i * 4) for i in range(3)]
        translations = []
        for row in range(3):
            coefficients = [getf(result, camera + 12 + row * 16 + i * 4) for i in range(4)]
            terms = [f32(position[i] * coefficients[i]) for i in range(3)]
            translations.append(f32(f32(f32(terms[0] + terms[1]) + terms[2]) + coefficients[3]))
        for row, value in enumerate(translations):
            putf(result, PRODUCT + row * 16 + 12, value)
        assert -(2 ** 31) <= translations[2] < 2 ** 31, "fixture depth overflow"
        puti(result, item + 40 + 4 * geti(result, DEPTH_SLOT), int(translations[2]))
        model = geti(result, item + 84)
        for row in range(3):
            for col in range(3):
                result[PRODUCT + row * 16 + col * 4] = result[BASIS + row * 16 + col * 4]
        events.append(("project", PRODUCT, geti(result, model + 32), 3, OUTPUT,
                       tuple(geti(result, PRODUCT + i * 4) for i in range(12)), state(result)))
        callback_effect(result, PROJECT, item, model, seed, number)
        set_state(result, geti(result, item + 92))
        events.append(("face", item, geti(result, model + 44), OUTPUT, state(result), geti(result, item)))
        callback_effect(result, FACE, item, model, seed, number)
        following = geti(result, item)
        puti(result, item, 0)
        item, number = following, number + 1
        assert number <= 8, "fixture cycle"
    set_state(result, original_state)
    return result, events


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
    assert all(value == 1 for value in counts.values()), counts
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
    for register, value in ((r.UC_MIPS_REG_SP, SP), (r.UC_MIPS_REG_RA, STOP), (r.UC_MIPS_REG_A0, NODES[0])):
        mu.reg_write(register, value)
    saved = {getattr(r, f"UC_MIPS_REG_{i}"): 0x12560000 + i for i in (*range(16, 24), 30)}
    saved.update({getattr(r, f"UC_MIPS_REG_F{i}"): 0x3F246800 + i for i in range(20, 32, 2)})
    for register, value in saved.items():
        mu.reg_write(register, value)
    events, current = [], [NODES[0], None, 0]
    targets = {stub: target for target, stub in STUBS.items()}
    def callback(uc, address, size, data):
        target = targets[address]
        args = [uc.reg_read(getattr(r, f"UC_MIPS_REG_A{i}")) for i in range(4)]
        before = snapshot()
        after = dict(before)
        item, model, number = current
        if target == PROJECT:
            model = read(item + 84)
            current[1] = model
            events.append(("project", args[0], read(args[1]), args[2], read(args[3]),
                           tuple(read(PRODUCT + i * 4) for i in range(12)), state(before)))
            assert args[1] != args[3], "cursor slots alias"
            write(args[1], read(args[1]) + 48)
            write(args[3], read(args[3]) + 96)
        else:
            events.append(("face", *args[:3], state(before), read(item)))
        callback_effect(after, target, item, model, seed, number)
        for at, value in after.items():
            if value != before[at]:
                uc.mem_write(at & 0x1FFFFFFF, value)
        if target == FACE:
            current[:] = [geti(after, item), None, number + 1]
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
    parser.add_argument("--report", type=Path, default=Path("/tmp/offroad-pending-renderer.json"))
    args = parser.parse_args()
    if args.cases < 1:
        parser.error("--cases must be positive")
    args.report.unlink(missing_ok=True)
    directory = ROOT / "build/asm-differ/func_80013C70"
    metadata = json.loads((directory / "metadata.json").read_text())
    source = function_source("func_80013C70")
    assert ROOT / metadata["source"] == source, "candidate must use the active source"
    source_bytes, test_bytes = source.read_bytes(), Path(__file__).read_bytes()
    assert source_bytes == (directory / "source.c").read_bytes(), "stale candidate"
    candidate = (directory / "candidate.full.bin").read_bytes()
    rom = (ROOT / "baseroms/offroad.us.z64").read_bytes()
    offset = ENTRY - 0x80000000 + 0xC00
    retail = rom[offset:offset + END - ENTRY]
    assert candidate[:len(retail)] == retail, "active pending renderer must match the complete retail body"
    assert candidate[len(retail):] in (b"", bytes(4)), "unexpected compiler tail"
    callbacks, lengths = 0, {}
    for seed in range(args.cases):
        memory = fixture(seed)
        want, events = oracle(memory, seed)
        for label, code in (("ROM", retail), ("C", candidate)):
            got, calls = execute(code, memory, seed)
            assert calls == events, (label, seed, "callbacks", calls, events)
            differences = [hex(at) for at in memory if got[at] != want[at]]
            assert not differences, (label, seed, differences[:8])
        callbacks += len(events)
        length = len(events) // 2
        lengths[length] = lengths.get(length, 0) + 1
    mutations = {"wrong_vertex_count": (0x80013DD0, 0x24060002),
                 "missing_link_clear": (0x80013E44, 0),
                 "missing_state_restore": (0x80013E58, 0),
                 "wrong_next_offset": (0x80013E40, 0x8E420004)}
    rejected = {}
    for name, (at, word) in mutations.items():
        code = bytearray(retail)
        assert struct.unpack_from(">I", code, at - ENTRY)[0] != word
        struct.pack_into(">I", code, at - ENTRY, word)
        for seed in range(32):
            memory = fixture(seed)
            want, events = oracle(memory, seed)
            got, calls = execute(bytes(code), memory, seed)
            if got != want or calls != events:
                rejected[name] = seed
                break
        assert name in rejected, ("accepted negative control", name)
    with tempfile.TemporaryDirectory(prefix="offroad-pending-host-") as tmp:
        subprocess.run(["gcc", "-O2", "-DOFFROAD_HOST_TEST", "-I", str(ROOT / "include"),
                        "-c", str(source), "-o", str(Path(tmp) / "candidate.o")], check=True)
    assert source.read_bytes() == source_bytes, "source changed during validation"
    assert Path(__file__).read_bytes() == test_bytes, "test changed during validation"
    assert (directory / "candidate.full.bin").read_bytes() == candidate, "candidate changed during validation"
    report = {"cases": args.cases, "callbacks": callbacks, "list_lengths": lengths, "mismatches": 0,
              "negative_controls_rejected": rejected, "host_compile_passed": True,
              "indexed_bytes_match": True,
              "retail_bytes": END - ENTRY, "candidate_bytes": len(candidate),
              "compiler_alignment_bytes": len(candidate) - len(retail),
              "source_sha256": hashlib.sha256(source_bytes).hexdigest(),
              "candidate_sha256": hashlib.sha256(candidate).hexdigest(),
              "test_sha256": hashlib.sha256(test_bytes).hexdigest(),
              "rom_sha256": hashlib.sha256(rom).hexdigest(),
              "scope": "Synthetic nonempty acyclic lists, valid depth slots, finite floats and disjoint buffers. Two mocked callees; transform, dispatcher, callback mutations and ABI, not projection/rendering correctness or hardware timing."}
    args.report.parent.mkdir(parents=True, exist_ok=True)
    args.report.write_text(json.dumps(report, indent=2) + "\n")
    print(f"pending renderer: {args.cases} ROM/C/oracle cases, {callbacks} callbacks passed")


if __name__ == "__main__":
    main()
