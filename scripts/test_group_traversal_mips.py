#!/usr/bin/env python3
"""Compare 8001364C tree callback order with the semantic group walker."""
import ctypes
import random
import struct
import subprocess
import tempfile
from pathlib import Path

from unicorn import Uc, UC_ARCH_MIPS, UC_MODE_MIPS32, UC_MODE_BIG_ENDIAN, UC_HOOK_CODE
from unicorn import mips_const as r

ROOT = Path(__file__).resolve().parent.parent
ENTRY, CALLBACK_FACE, CALLBACK_WHEEL = 0x8001364C, 0x80013E7C, 0x80013908
STOP, STACK = 0x80700000, 0x807FF000
GROUP, VERTICES, NORMALS, ENTITY = 0x80300000, 0x80302000, 0x80303000, 0x80304000


class Node(ctypes.Structure):
    _fields_ = [("marker", ctypes.c_int16), ("normal_word_index", ctypes.c_uint16),
                ("vertex_word_index", ctypes.c_uint16), ("child_high", ctypes.c_uint16),
                ("child_low", ctypes.c_uint16)]


class Visit(ctypes.Structure):
    _fields_ = [("node_index", ctypes.c_int16), ("wheel_slot", ctypes.c_int16)]


def pack_node(marker, normal, vertex, high, low):
    # Only offsets 0x00, 0x0c, 0x12 and 0x18 matter to this routine.
    data = bytearray(28)
    struct.pack_into(">h", data, 0, marker)
    struct.pack_into(">H", data, 12, normal)
    struct.pack_into(">H", data, 18, vertex)
    struct.pack_into(">HH", data, 24, high, low)
    return data


def retail(rom, group, vertices, normals, view):
    mu = Uc(UC_ARCH_MIPS, UC_MODE_MIPS32 | UC_MODE_BIG_ENDIAN)
    mu.mem_map(0, 0x800000)
    start = ENTRY - 0x80000000 + 0xC00
    end = CALLBACK_WHEEL - 0x80000000 + 0xC00
    mu.mem_write(ENTRY & 0x1FFFFFFF, rom[start:end])
    mu.mem_write(GROUP & 0x1FFFFFFF, group)
    mu.mem_write(VERTICES & 0x1FFFFFFF, vertices)
    mu.mem_write(NORMALS & 0x1FFFFFFF, normals)
    mu.mem_write(0x80101F20 & 0x1FFFFFFF, struct.pack(">3f", *view))
    for address, value in ((0x8007F7C8, VERTICES), (0x8007F7D4, NORMALS),
                           (0x80096420, 0x80306000), (0x800903F8, ENTITY),
                           (0x80103AC8, 0), (0x80103ACC, 0),
                           (0x80103AD0, 0), (0x80103AD4, 0)):
        mu.mem_write(address & 0x1FFFFFFF, struct.pack(">I", value))
    mu.reg_write(r.UC_MIPS_REG_CP0_STATUS, 1 << 29)
    mu.reg_write(r.UC_MIPS_REG_A0, ENTITY)
    mu.reg_write(r.UC_MIPS_REG_A1, GROUP)
    mu.reg_write(r.UC_MIPS_REG_SP, STACK)
    mu.reg_write(r.UC_MIPS_REG_RA, STOP)
    events = []
    wheelFlags = [0, 0, 0, 0]

    def callbacks(uc, address, size, data):
        if address == CALLBACK_FACE:
            events.append(((uc.reg_read(r.UC_MIPS_REG_A1) - GROUP) // 28, -1))
        elif address == CALLBACK_WHEEL:
            # The marker has already selected its slot and set its dedupe bit.
            flags = [struct.unpack(">I", uc.mem_read((0x80103AC8 + i * 4) & 0x1FFFFFFF, 4))[0]
                     for i in range(4)]
            changed = [index for index, (before, after) in enumerate(zip(wheelFlags, flags))
                       if not before and after]
            assert len(changed) == 1
            wheelFlags[:] = flags
            events.append((None, changed[0]))
        if address in (CALLBACK_FACE, CALLBACK_WHEEL):
            uc.reg_write(r.UC_MIPS_REG_PC, uc.reg_read(r.UC_MIPS_REG_RA))

    # Separate ranges are required because 80013908 precedes 80013E7C.
    for address in (CALLBACK_FACE, CALLBACK_WHEEL):
        mu.hook_add(UC_HOOK_CODE, callbacks, begin=address, end=address)
    mu.emu_start(ENTRY, STOP, timeout=1000000, count=10000)
    assert mu.reg_read(r.UC_MIPS_REG_PC) == STOP
    return events


def semantic(library, raw_nodes, vertices, normals, view):
    nodes = (Node * len(raw_nodes))()
    for i, (marker, normal, vertex, high, low) in enumerate(raw_nodes):
        nodes[i] = Node(marker, normal, vertex, high, low)
    source = (ctypes.c_float * (len(vertices) // 4))(*struct.unpack(
        ">" + "f" * (len(vertices) // 4), vertices))
    packed = (ctypes.c_byte * len(normals)).from_buffer_copy(normals)
    sight = (ctypes.c_float * 3)(*view)
    visits = (Visit * 128)()
    count = library.offroad_collect_group_visits(nodes, source, packed, sight, visits, 128)
    assert count <= len(visits)
    return [(visit.node_index if visit.wheel_slot < 0 else None, visit.wheel_slot)
            for visit in visits[:count]]


def fixture(seed):
    rng = random.Random(seed)
    count = rng.randrange(3, 32)
    nodes = []
    # The complete binary tree makes every node reachable. Marker values
    # intentionally repeat, exercising retail's four wheel-dedupe flags.
    for index in range(count):
        marker = -rng.randrange(1, 5) if rng.randrange(5) == 0 else 0
        nodes.append((marker, index % 3, (index % 8) * 3, 0, 0))
    for index in range(count):
        children = [child if child < count else 0 for child in (index * 2 + 1, index * 2 + 2)]
        marker, normal, vertex, _, _ = nodes[index]
        nodes[index] = (marker, normal, vertex, children[0], children[1])
    vertices = [tuple(rng.choice((-4.0, -1.0, 1.0, 4.0)) for _ in range(3)) for _ in range(8)]
    # Bytes 3, 2 and 1 are the X, Y and Z normal coefficients respectively.
    normals = bytes((0, 0, 0, 127, 0, 0, 127, 0, 0, 127, 0, 0))
    view = tuple(rng.choice((-2.5, -0.5, 0.5, 2.5)) for _ in range(3))
    return nodes, struct.pack(">24f", *(part for point in vertices for part in point)), normals, view


def main():
    rom = (ROOT / "baseroms/offroad.us.z64").read_bytes()
    with tempfile.TemporaryDirectory(prefix="offroad-group-walk-") as directory:
        library = Path(directory) / "group.so"
        subprocess.run(["gcc", "-shared", "-fPIC", "-O2", "-ffp-contract=off", "-I", str(ROOT / "include"),
                        str(ROOT / "src/nonmatching/geometry/group_traversal.c"),
                        "-o", str(library)], check=True)
        native = ctypes.CDLL(str(library))
        native.offroad_collect_group_visits.argtypes = [ctypes.POINTER(Node), ctypes.POINTER(ctypes.c_float),
            ctypes.POINTER(ctypes.c_byte), ctypes.POINTER(ctypes.c_float), ctypes.POINTER(Visit), ctypes.c_int]
        native.offroad_collect_group_visits.restype = ctypes.c_int
        # Retail computes X + (Y + Z), not (X + Y) + Z. Cancellation changes
        # visibility here even though every input and intermediate is finite.
        nodes = [(0, 0, 0, 0, 0)]
        vertices = struct.pack(">3f", 0.0, 0.0, 0.0)
        normals = bytes((0, 128, 128, 128))
        view = (-128.0, 128.0, 2.0 ** -18)
        expected = retail(rom, bytes(pack_node(*nodes[0])), vertices, normals, view)
        actual = semantic(native, nodes, vertices, normals, view)
        assert expected == [(0, -1)], ("retail cancellation fixture", expected)
        assert actual == expected, ("plane association", actual, expected)
        for seed in range(512):
            nodes, vertices, normals, view = fixture(seed)
            raw = b"".join(pack_node(*node) for node in nodes)
            expected = retail(rom, raw, vertices, normals, view)
            actual = semantic(native, nodes, vertices, normals, view)
            assert actual == expected, (seed, nodes, view, actual, expected)
    print("group traversal: 513 retail-MIPS/C ordering and wheel-dedupe cases passed")


if __name__ == "__main__":
    main()
