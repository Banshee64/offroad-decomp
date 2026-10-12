#!/usr/bin/env python3
"""Regression coverage for the retained-rodata false-match failure mode."""
import struct
import unittest
from pathlib import Path
from unittest.mock import patch

from verify_fx_constructor_data import check_compiled_pool


class ConstructorPoolTests(unittest.TestCase):
    def check_pool(self, offsets, expected, reloc_offsets=range(0, 24, 4)):
        relocations = "Relocation section '.rel.rodata' at offset 0x0 contains 6 entries:\n"
        relocations += "\n".join(
            f"{i:08x} 00000102 R_MIPS_32 00000000 .text" for i in reloc_offsets)
        pool = struct.pack(">6I3d", *offsets, 16384.0, 173123.404906676, 4294967296.0)

        def objcopy(args, **kwargs):
            Path(args[-1]).write_bytes(pool)

        with patch("verify_fx_constructor_data.read_function_symbol", return_value=(0, 0x498)), \
             patch("verify_fx_constructor_data.subprocess.run", side_effect=objcopy), \
             patch("verify_fx_constructor_data.subprocess.check_output", return_value=relocations):
            check_compiled_pool(Path("/unused"), expected)

    def test_exact_pool(self):
        offsets = (0x8C, 0x98, 0xB0, 0xBC, 0xA4, 0xC8)
        expected = struct.pack(">6I3d", *(0x80062E74 + x for x in offsets),
                               16384.0, 173123.404906676, 4294967296.0)
        self.check_pool(offsets, expected)

    def test_wrong_case_ids_rejected(self):
        correct = (0x8C, 0x98, 0xB0, 0xBC, 0xA4, 0xC8)
        expected = struct.pack(">6I3d", *(0x80062E74 + x for x in correct),
                               16384.0, 173123.404906676, 4294967296.0)
        with self.assertRaisesRegex(SystemExit, "differs"):
            self.check_pool(tuple(sorted(correct)), expected)

    def test_missing_relocations_rejected(self):
        with self.assertRaisesRegex(SystemExit, "missing or duplicate"):
            self.check_pool((0,) * 6, bytes(48), range(0, 20, 4))


if __name__ == "__main__":
    unittest.main()
