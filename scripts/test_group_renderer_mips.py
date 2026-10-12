#!/usr/bin/env python3
"""Validate the complete grouped renderer's queue, state and callback contract."""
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
from test_group_traversal_mips import pack_node

ROOT = Path(__file__).resolve().parent.parent
ENTRY, END = 0x8001364C, 0x80013908
FACE, WHEEL = 0x80013E7C, 0x80013908
CALLBACK_STUBS = {FACE: 0x80600000, WHEEL: 0x80600100}
STOP, SP = 0x80700000, 0x807FF000
GROUP, VERTICES, NORMALS = 0x80300000, 0x80302000, 0x80303000
OWNERS = (0x80304000, 0x80305000)
INCOMING = 0x80306000
STACK, QUEUE, VIEW, FLAGS = 0x800959E0, 0x80096420, 0x80101F20, 0x80103AC8
CURRENT_OWNER = 0x800903F8
QUEUE_BYTES = 64 * 4


def fixture(seed):
    rng = random.Random(seed)
    memory = {}
    for base, size in ((GROUP, 32 * 28), (VERTICES, 32 * 12), (NORMALS, 32 * 4),
                       *((owner, 256) for owner in (*OWNERS, INCOMING)),
                       (STACK, 128 * 4), (QUEUE, QUEUE_BYTES), (VIEW, 12), (FLAGS, 16)):
        for address in range(base - 16, base + size + 16, 4):
            puti(memory, address, rng.getrandbits(32))
    count = 1 if seed % 8 == 0 else rng.randrange(7, 32)
    for index in range(count):
        marker = rng.choice((-6, -5, -4, -3, -2, -1, 0, 7))
        high, low = (child if child < count else 0 for child in (2 * index + 1, 2 * index + 2))
        if seed % 8 == 2:
            high, low = (index + 1 if index + 1 < count else 0), 0
        if seed % 8 == 3:
            high, low = 0, (index + 1 if index + 1 < count else 0)
        raw = pack_node(marker, index, index * 3, high, low)
        for offset in range(0, 28, 4):
            memory[GROUP + index * 28 + offset] = bytes(raw[offset:offset + 4])
        for axis in range(3):
            putf(memory, VERTICES + index * 12 + axis * 4, f32(rng.uniform(-128, 128)))
        memory[NORMALS + index * 4] = bytes([rng.randrange(256) for _ in range(4)])
        if seed % 8 in (1, 2, 3):
            memory[NORMALS + index * 4] = bytes(4)
    for axis in range(3):
        putf(memory, VIEW + axis * 4, f32(rng.uniform(-128, 128)))
    if seed % 8 == 0:
        # A finite cancellation boundary that rejected the old helper's grouping.
        for axis, value in enumerate((-128.0, 128.0, 2.0 ** -18)):
            putf(memory, VIEW + axis * 4, value)
            putf(memory, VERTICES + axis * 4, 0.0)
        memory[NORMALS] = bytes((0, 128, 128, 128))
    for index in range(4):
        puti(memory, FLAGS + index * 4, 1 if seed & (1 << index) else 0)
    for address, value in ((0x8007F7C8, VERTICES), (0x8007F7D4, NORMALS),
                           (CURRENT_OWNER, OWNERS[0]), (0x8007F814, 0x80307000),
                           (0x8007F818, 0x80307100)):
        puti(memory, address, value)
    for index, owner in enumerate((*OWNERS, INCOMING)):
        putf(memory, owner + 0x6C, (index + 1) * 1.25)
        putf(memory, owner + 0x78, -(index + 1) * 2.5)
    return memory


def after_callback(memory, number):
    # A wheel renderer can change shared renderer state. Traversal must already
    # be complete, and later markers must reload the current owner.
    puti(memory, CURRENT_OWNER, OWNERS[number % 2])
    putf(memory, VIEW, f32(9000.0 + number))


def oracle(memory):
    result, queue, events = dict(memory), [], []

    def visit(index, depth):
        address = GROUP + index * 28
        raw = b"".join(memory[address + i] for i in range(0, 28, 4))
        normal_index, vertex_index = struct.unpack_from(">H", raw, 12)[0], struct.unpack_from(">H", raw, 18)[0]
        high, low = struct.unpack_from(">HH", raw, 24)
        normal = struct.unpack("4b", memory[NORMALS + normal_index * 4])
        terms = []
        for axis in range(3):
            delta = f32(getf(memory, VIEW + axis * 4) - getf(memory, VERTICES + (vertex_index + axis) * 4))
            terms.append(f32(delta * f32(normal[3 - axis] / 128.0)))
        visible = f32(terms[0] + f32(terms[1] + terms[2])) >= 0.0
        first, second = (high, low) if visible else (low, high)
        puti(result, STACK + depth * 8, index if visible else -16)
        puti(result, STACK + depth * 8 + 4, second)
        if first:
            visit(first, depth + 1)
        if visible:
            puti(result, QUEUE + len(queue) * 4, address)
            queue.append(address)
        if second:
            visit(second, depth)

    visit(0, 0)
    owner = INCOMING
    for address in queue:
        marker = struct.unpack(">h", result[address][:2])[0]
        if not -4 <= marker <= -1:
            events.append(("face", owner, address, 0x800FE110))
        else:
            slot = ~marker
            owner = geti(result, CURRENT_OWNER)
            if geti(result, FLAGS + slot * 4):
                continue
            puti(result, FLAGS + slot * 4, 1)
            events.append(("wheel", struct.unpack(">I", result[owner + (0x6C if slot < 2 else 0x78)])[0],
                           geti(result, 0x8007F814 if slot < 2 else 0x8007F818),
                           owner + 0x80 + slot * 20, 0x80105F70 if slot < 2 else 0x801021C8, owner))
        after_callback(result, len(events))
    return result, events


def execute(code, memory):
    mu = Uc(UC_ARCH_MIPS, UC_MODE_MIPS32 | UC_MODE_BIG_ENDIAN)
    mu.mem_map(0, 0x800000)
    # Redirect only the already-mocked external JALs in emulator memory. Larger
    # drafts may occupy the retail wheel entry; matching artifacts stay intact.
    loaded = bytearray(code)
    redirected = dict.fromkeys(CALLBACK_STUBS, 0)
    for offset in range(0, len(code), 4):
        word = struct.unpack_from(">I", code, offset)[0]
        target = (ENTRY & 0xF0000000) | ((word & 0x03FFFFFF) << 2)
        if word >> 26 == 3 and target in CALLBACK_STUBS:
            struct.pack_into(">I", loaded, offset, (3 << 26) | ((CALLBACK_STUBS[target] >> 2) & 0x03FFFFFF))
            redirected[target] += 1
    assert all(count == 1 for count in redirected.values()), "expected one face and one wheel JAL"
    mu.mem_write(ENTRY & 0x1FFFFFFF, bytes(loaded))
    for address, value in memory.items():
        mu.mem_write(address & 0x1FFFFFFF, value)
    mu.reg_write(r.UC_MIPS_REG_CP0_STATUS, 1 << 29)
    mu.reg_write(r.UC_MIPS_REG_SP, SP)
    mu.reg_write(r.UC_MIPS_REG_RA, STOP)
    mu.reg_write(r.UC_MIPS_REG_A0, INCOMING)
    mu.reg_write(r.UC_MIPS_REG_A1, GROUP)
    saved = {getattr(r, f"UC_MIPS_REG_{i}"): 0x12560000 + i for i in (*range(16, 24), 30)}
    saved.update({getattr(r, f"UC_MIPS_REG_F{i}"): 0x3F246800 + i for i in range(20, 32, 2)})
    for register, value in saved.items():
        mu.reg_write(register, value)
    events, queues = [], []

    def callback(uc, address, size, data):
        if address == CALLBACK_STUBS[FACE]:
            events.append(("face", *(uc.reg_read(getattr(r, f"UC_MIPS_REG_A{i}")) for i in range(3))))
        else:
            owner = struct.unpack(">I", uc.mem_read((uc.reg_read(r.UC_MIPS_REG_SP) + 16) & 0x1FFFFFFF, 4))[0]
            events.append(("wheel", uc.reg_read(r.UC_MIPS_REG_F12),
                           *(uc.reg_read(getattr(r, f"UC_MIPS_REG_A{i}")) for i in range(1, 4)), owner))
        queues.append(bytes(uc.mem_read(QUEUE & 0x1FFFFFFF, QUEUE_BYTES)))
        changes = {}
        after_callback(changes, len(events))
        for at, value in changes.items():
            uc.mem_write(at & 0x1FFFFFFF, value)
        for i in (*range(2, 16), 24, 25):
            uc.reg_write(getattr(r, f"UC_MIPS_REG_{i}"), 0xACCE0000 + i)
        for i in range(0, 20, 2):
            uc.reg_write(getattr(r, f"UC_MIPS_REG_F{i}"), 0xBF100000 + i)
        uc.reg_write(r.UC_MIPS_REG_PC, uc.reg_read(r.UC_MIPS_REG_RA))

    for address in CALLBACK_STUBS.values():
        mu.hook_add(UC_HOOK_CODE, callback, begin=address, end=address)
    mu.emu_start(ENTRY, STOP, timeout=3000000, count=50000)
    assert mu.reg_read(r.UC_MIPS_REG_PC) == STOP, "execution limit"
    assert mu.reg_read(r.UC_MIPS_REG_SP) == SP, "stack restoration"
    assert all(mu.reg_read(k) == v for k, v in saved.items()), "callee-saved registers"
    result = {address: bytes(mu.mem_read(address & 0x1FFFFFFF, 4)) for address in memory}
    return result, events, queues


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--cases", type=int, default=512)
    parser.add_argument("--report", type=Path, default=Path("/tmp/offroad-group-renderer.json"))
    args = parser.parse_args()
    if args.cases < 1:
        parser.error("--cases must be positive")
    args.report.unlink(missing_ok=True)
    source = ROOT / "src/nonmatching/geometry/func_8001364C.c"
    directory = ROOT / "build/asm-differ/func_8001364C"
    source_bytes = source.read_bytes()
    test_bytes = Path(__file__).read_bytes()
    assert source_bytes == (directory / "source.c").read_bytes(), "stale candidate"
    candidate = (directory / "candidate.full.bin").read_bytes()
    rom = (ROOT / "baseroms/offroad.us.z64").read_bytes()
    offset = ENTRY - 0x80000000 + 0xC00
    retail = rom[offset:offset + END - ENTRY]
    callback_count = 0
    for seed in range(args.cases):
        memory = fixture(seed)
        want, events = oracle(memory)
        queue = b"".join(want[QUEUE + i] for i in range(0, QUEUE_BYTES, 4))
        for label, code in (("ROM", retail), ("C", candidate)):
            got, calls, snapshots = execute(code, memory)
            assert calls == events, (label, seed, "callbacks", calls, events)
            differences = [hex(address) for address in memory if got[address] != want[address]]
            assert not differences, (label, seed, differences[:8])
            assert all(snapshot == queue for snapshot in snapshots), (label, seed, "partial queue during callback")
        callback_count += len(events)
    mutants = {
        "wrong_plane_association": {0x80013768: 0x46023180, 0x8001376C: 0x46043180},
        "missing_wheel_dedupe_store": {0x8001387C: 0},
        "stale_owner": {0x80013868: 0, 0x8001386C: 0},
    }
    rejected = {}
    for label, patches in mutants.items():
        code = bytearray(retail)
        for address, word in patches.items():
            code[address - ENTRY:address - ENTRY + 4] = struct.pack(">I", word)
        for seed in range(32):
            memory = fixture(seed)
            want, events = oracle(memory)
            got, calls, _ = execute(bytes(code), memory)
            if got != want or calls != events:
                rejected[label] = seed
                break
        assert label in rejected, ("accepted negative control", label)
    with tempfile.TemporaryDirectory(prefix="offroad-group-renderer-") as tmp:
        subprocess.run(["gcc", "-O2", "-DOFFROAD_HOST_TEST", "-I", str(ROOT / "include"),
                        "-c", str(source), "-o", str(Path(tmp) / "candidate.o")], check=True)
    assert source.read_bytes() == source_bytes, "source changed during validation"
    assert Path(__file__).read_bytes() == test_bytes, "test changed during validation"
    assert (directory / "candidate.full.bin").read_bytes() == candidate, "candidate changed during validation"
    report = {"cases": args.cases, "callbacks": callback_count, "mismatches": 0,
              "negative_controls_rejected": rejected,
              "retail_bytes": END - ENTRY, "candidate_bytes": len(candidate), "host_compile_passed": True,
              "callback_test_stubs": {hex(target): hex(stub) for target, stub in CALLBACK_STUBS.items()},
              "source_sha256": hashlib.sha256(source_bytes).hexdigest(),
              "test_sha256": hashlib.sha256(test_bytes).hexdigest(),
              "candidate_sha256": hashlib.sha256(candidate).hexdigest(),
              "rom_sha256": hashlib.sha256(rom).hexdigest(),
              "scope": "Finite acyclic synthetic trees, disjoint buffers, complete traversal and mocked renderer callbacks; queue, scratch stack, flags, owner reloads, arguments, caller clobbers and ABI. Not complete rendering, hardware timing or malformed-input validation."}
    args.report.parent.mkdir(parents=True, exist_ok=True)
    args.report.write_text(json.dumps(report, indent=2) + "\n")
    print(f"group renderer: {args.cases} ROM/C/oracle cases, {callback_count} callbacks passed")


if __name__ == "__main__":
    main()
