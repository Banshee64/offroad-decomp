#!/usr/bin/env python3
"""Verify old no-culling patch anchors against the baseline ROM."""

from __future__ import annotations

import argparse
from pathlib import Path


ROM_BASE_RAM = 0x80000400
ROM_LOAD_OFFSET = 0x1000


PATCH_SITES = {
    0x80011DAC: ("model_distance_alpha_fade", "1440003c"),
    0x80011ED0: ("model_far_reject", "4501041e"),
    0x80011F48: ("model_left_reject", "45010400"),
    0x80011F68: ("model_right_reject", "450103f8"),
    0x80011F94: ("model_top_reject", "450103ed"),
    0x80011FB4: ("model_bottom_reject", "450103e5"),
    0x80011FC4: ("model_distance_lod_selector", "10400043"),
    0x80013B80: ("submesh_plane_reject", "45010031"),
    0x80014F90: ("screen_bounds_reject", "8ce3000c8c88000c"),
    0x80015084: ("backface_reject", "0080502100a04821"),
    0x80016B98: ("projection_far_clip_camera_a", "3c0146ff3421fe00"),
    0x80016CD8: ("projection_far_clip_camera_b", "3c0146ff3421fe00"),
    0x80016DC8: ("projection_far_clip_default", "3c0146ff3421fe00"),
    0x8007F88C: ("active_list_remove_upper_bound", "00275b24"),
    0x8007F890: ("active_list_remove_lower_bound", "ffffc000"),
    0x8007F894: ("active_list_activate_upper_bound", "00244824"),
    0x8007F898: ("active_list_activate_lower_bound", "fffff000"),
}


def ram_to_rom(addr: int) -> int:
    return (addr - ROM_BASE_RAM) + ROM_LOAD_OFFSET


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("rom", type=Path)
    args = parser.parse_args()

    data = args.rom.read_bytes()
    failed = 0
    print("ram_addr\trom_offset\tname\texpected\tactual\tstatus")
    for addr, (name, expected_hex) in PATCH_SITES.items():
        expected = bytes.fromhex(expected_hex)
        off = ram_to_rom(addr)
        actual = data[off : off + len(expected)]
        ok = actual == expected
        failed += 0 if ok else 1
        status = "OK" if ok else "MISMATCH"
        print(f"0x{addr:08X}\t0x{off:06X}\t{name}\t{expected.hex()}\t{actual.hex()}\t{status}")
    return 1 if failed else 0


if __name__ == "__main__":
    raise SystemExit(main())
