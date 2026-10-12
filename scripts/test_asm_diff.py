#!/usr/bin/env python3
"""Focused report-wrapper tests; no Wine or ROM required."""
import argparse
from pathlib import Path
import subprocess
import tempfile
import unittest
from unittest.mock import patch

import asm_diff


class ComparisonTests(unittest.TestCase):
    def test_explicit_address_inside_scaffold(self):
        functions = {
            "start": {"rom_size": "0x10", "rom_start": "0x100", "ram_start": "0x80001000"},
            "tail": {"rom_size": "0x20", "rom_start": "0x110", "ram_start": "0x80001010"},
        }
        for end in (0x80001008, 0x80001018, 0x80001030):
            self.assertEqual(asm_diff.reference_extent(functions, "start", end_address=end)[0],
                             end - 0x80001000)
        for end in (0x80001000, 0x80001019, 0x80001034):
            with self.assertRaises(ValueError):
                asm_diff.reference_extent(functions, "start", end_address=end)
        with self.assertRaises(ValueError):
            asm_diff.reference_extent(functions, "start", "tail", 0x80001018)
        functions["tail"]["rom_start"] = "0x114"
        with self.assertRaises(ValueError):
            asm_diff.reference_extent(functions, "start", end_address=0x80001018)
        functions["tail"]["rom_start"] = "0x110"
        functions["start"]["rom_size"] = "0xc"
        with self.assertRaises(ValueError):
            asm_diff.reference_extent(functions, "start", end_address=0x80001018)

    def test_explicit_continuation_extent(self):
        functions = {
            "start": {"rom_size": "0x11c", "rom_start": "0x181c0", "ram_start": "0x800175c0"},
            "end": {"rom_start": "0x1835c", "ram_start": "0x8001775c"},
        }
        self.assertEqual(asm_diff.reference_extent(functions, "start")[0], 0x11C)
        self.assertEqual(asm_diff.reference_extent(functions, "start", "end")[0], 0x19C)
        with self.assertRaises(ValueError):
            asm_diff.reference_extent(functions, "start", "start")
        functions["end"]["ram_start"] = "0x80017760"
        with self.assertRaises(ValueError):
            asm_diff.reference_extent(functions, "start", "end")

    def test_exact(self):
        self.assertTrue(asm_diff.comparison(b"abcd", b"abcd", 4)[1]["indexed_bytes_match"])

    def test_alignment(self):
        current, meta = asm_diff.comparison(b"abcd", b"abcd" + bytes(12), 4)
        self.assertEqual(current, b"abcd")
        self.assertEqual(meta["ignored_zero_alignment_bytes"], 12)

    def test_do_not_hide_code_or_long_tails(self):
        for compiled, symbol_size in ((b"abcd" + bytes(4), 8),
                                      (b"abcd" + bytes(16), 4), (b"abcde", 4)):
            self.assertFalse(asm_diff.comparison(b"abcd", compiled, symbol_size)[1]["indexed_bytes_match"])

    def test_short_and_changed(self):
        self.assertEqual(asm_diff.comparison(b"abcd", b"ab", 2)[1]["first_difference"], "0x2")
        self.assertEqual(asm_diff.comparison(b"abcd", b"axcd", 4)[1]["first_difference"], "0x1")

    def test_return_delay_slot_is_not_alignment(self):
        reference = bytes.fromhex("03e00008")
        current, meta = asm_diff.comparison(reference, reference + bytes(4), 4)
        self.assertEqual(len(current), 8)
        self.assertFalse(meta["indexed_bytes_match"])
        self.assertEqual(meta["ignored_zero_alignment_bytes"], 0)

    def test_draft_selection_and_scaffold_rejection(self):
        with tempfile.TemporaryDirectory() as tmp, patch.object(asm_diff, "ROOT", Path(tmp)):
            root = Path(tmp)
            active = root / "src/c_targets/func_80011748.c"
            active.parent.mkdir(parents=True)
            active.write_text("/* OFFROAD_GAS_EXACT */")
            with self.assertRaises(ValueError):
                asm_diff.choose_source(active.stem)
            draft = root / "src/nonmatching/input" / active.name
            draft.parent.mkdir(parents=True)
            draft.write_text("void f(void) {}")
            self.assertEqual(asm_diff.choose_source(active.stem), draft)

    def test_failed_compile_removes_stale_reports(self):
        with tempfile.TemporaryDirectory() as tmp, patch.object(asm_diff, "ROOT", Path(tmp)):
            root = Path(tmp)
            files = {
                "notes/offroad.us.functions.tsv": "name\trom_size\trom_start\tram_start\nfunc_80011748\t0x10\t0x123\t0x80011748\n",
                "src/c_targets/func_80011748.c": "invalid C",
                "tools/venv-asm-differ/bin/asm-differ": "",
                "notes/asm-differ/func_80011748/diff.txt": "STALE MATCH",
                "notes/asm-differ/func_80011748/metadata.json": "{}",
                "build/asm-differ/func_80011748/candidate.full.bin": "stale",
            }
            for name, value in files.items():
                path = root / name
                path.parent.mkdir(parents=True, exist_ok=True)
                path.write_text(value)
            with patch.object(asm_diff.subprocess, "run", return_value=subprocess.CompletedProcess([], 1, "bad C", "")):
                with self.assertRaisesRegex(ValueError, "Compilation/relocation failed"):
                    asm_diff.run(argparse.Namespace(function="func_80011748", source=None, check=False, show=False))
            self.assertFalse((root / "notes/asm-differ/func_80011748/diff.txt").exists())
            self.assertFalse((root / "notes/asm-differ/func_80011748/metadata.json").exists())
            self.assertFalse((root / "build/asm-differ/func_80011748/candidate.full.bin").exists())


if __name__ == "__main__":
    unittest.main()
