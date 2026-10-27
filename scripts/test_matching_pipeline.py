"""Regression tests for cached headers and failed byte comparisons."""
import contextlib
import csv
import io
import subprocess
import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch

from build_c_replacements import replacement_key
import build_c_replacements
import probe_kmc_targets
import promote_semantic_batch
from report_semantic_progress import source_kind
from kmc_text_blob import trailing_zero_padding


class MatchingPipelineTests(unittest.TestCase):
    def test_ai_buffer_continuation_is_owned_by_one_complete_function(self):
        root = Path(__file__).resolve().parent.parent
        with (root / "configs/offroad.c_replacements.tsv").open() as stream:
            rows = {row["name"]: row for row in csv.DictReader(stream, delimiter="\t")}
        ignored = {line.split("#", 1)[0].strip() for line in
                   (root / "configs/offroad.us.function_label_ignores.txt").read_text().splitlines()}
        row = rows["func_8005D7E0"]
        self.assertEqual(row["next_label"], "func_8005D880")
        self.assertEqual(int(row["byte_count"], 0), 0xA0)
        self.assertNotIn("func_8005D830", rows)
        self.assertIn("func_8005D830", ignored)
        self.assertFalse((root / "src/c_targets/func_8005D830.c").exists())

    def test_ai_frequency_continuation_is_owned_by_one_complete_function(self):
        root = Path(__file__).resolve().parent.parent
        with (root / "configs/offroad.c_replacements.tsv").open() as stream:
            rows = {row["name"]: row for row in csv.DictReader(stream, delimiter="\t")}
        ignored = {line.split("#", 1)[0].strip() for line in
                   (root / "configs/offroad.us.function_label_ignores.txt").read_text().splitlines()}
        row = rows["func_8005D6B0"]
        self.assertEqual(row["next_label"], "func_8005D7E0")
        self.assertEqual(int(row["byte_count"], 0), 0x130)
        self.assertNotIn("func_8005D73C", rows)
        self.assertIn("func_8005D73C", ignored)
        self.assertFalse((root / "src/c_targets/func_8005D73C.c").exists())

    def test_vi_swap_context_continuations_are_owned_by_one_complete_function(self):
        root = Path(__file__).resolve().parent.parent
        with (root / "configs/offroad.c_replacements.tsv").open() as stream:
            rows = {row["name"]: row for row in csv.DictReader(stream, delimiter="\t")}
        ignored = {line.split("#", 1)[0].strip() for line in
                   (root / "configs/offroad.us.function_label_ignores.txt").read_text().splitlines()}
        row = rows["func_8005E110"]
        self.assertEqual(row["next_label"], "func_8005E400")
        self.assertEqual(int(row["byte_count"], 0), 0x2F0)
        for continuation in ("func_8005E194", "func_8005E228", "func_8005E25C"):
            self.assertNotIn(continuation, rows)
            self.assertIn(continuation, ignored)
            self.assertFalse((root / "src/c_targets" / (continuation + ".c")).exists())

    def test_vi_manager_loop_is_a_complete_function_not_a_continuation(self):
        root = Path(__file__).resolve().parent.parent
        with (root / "configs/offroad.c_replacements.tsv").open() as stream:
            rows = {row["name"]: row for row in csv.DictReader(stream, delimiter="\t")}
        ignored = {line.split("#", 1)[0].strip() for line in
                   (root / "configs/offroad.us.function_label_ignores.txt").read_text().splitlines()}
        self.assertEqual(rows["func_8005DB70"]["next_label"], "func_8005DD08")
        self.assertEqual(int(rows["func_8005DB70"]["byte_count"], 0), 0x198)
        self.assertEqual(rows["func_8005DD08"]["next_label"], "func_8005DEA0")
        self.assertEqual(int(rows["func_8005DD08"]["byte_count"], 0), 0x198)
        self.assertNotIn("func_8005DD5C", rows)
        self.assertIn("func_8005DD5C", ignored)
        self.assertFalse((root / "src/c_targets/func_8005DD5C.c").exists())

    def test_sp_dma_and_thread_destruction_own_their_return_tails(self):
        root = Path(__file__).resolve().parent.parent
        with (root / "configs/offroad.c_replacements.tsv").open() as stream:
            rows = {row["name"]: row for row in csv.DictReader(stream, delimiter="\t")}
        ignored = {line.split("#", 1)[0].strip() for line in
                   (root / "configs/offroad.us.function_label_ignores.txt").read_text().splitlines()}
        for name, end, size, tails in (
            ("func_80066170", "func_80066270", 0x100, ("func_80066240",)),
            ("func_80069080", "func_80069150", 0xD0,
             ("func_800690C8", "func_80069118")),
        ):
            with self.subTest(name=name):
                self.assertEqual(rows[name]["next_label"], end)
                self.assertEqual(int(rows[name]["byte_count"], 0), size)
                for tail in tails:
                    self.assertNotIn(tail, rows)
                    self.assertIn(tail, ignored)
                    self.assertFalse((root / "src/c_targets" / (tail + ".c")).exists())

    def test_synth_driver_continuations_are_owned_by_complete_functions(self):
        root = Path(__file__).resolve().parent.parent
        with (root / "configs/offroad.c_replacements.tsv").open() as stream:
            rows = {row["name"]: row for row in csv.DictReader(stream, delimiter="\t")}
        ignored = {line.split("#", 1)[0].strip() for line in
                   (root / "configs/offroad.us.function_label_ignores.txt").read_text().splitlines()}
        for name, continuation, end, size in (
            ("func_8005C410", "func_8005C570", "func_8005C6DC", 0x2CC),
            ("func_8005C6DC", "func_8005C858", "func_8005C88C", 0x1B0),
        ):
            with self.subTest(name=name):
                self.assertEqual(rows[name]["next_label"], end)
                self.assertEqual(int(rows[name]["byte_count"], 0), size)
                self.assertNotIn(continuation, rows)
                self.assertIn(continuation, ignored)
                self.assertFalse((root / "src/c_targets" / (continuation + ".c")).exists())

    def test_source_classification_does_not_confuse_word_fields_with_directives(self):
        self.assertEqual(source_kind('void f(void) { record.word28 = 0; __asm__("nop"); }'),
                         "semantic")
        self.assertEqual(source_kind('void f(void) { record.word = 0; __asm__("nop"); }'),
                         "semantic")
        self.assertEqual(source_kind('/* OFFROAD_GAS_EXACT */ void f(void) {}'), "mnemonic")
        for source in ('__asm__(".word 0x12345678\\n");',
                       '__asm__(".set noreorder\\n\\t.word 0x12345678\\n");',
                       '__asm__(".set noreorder\\n.word 0x12345678\\n");'):
            self.assertEqual(source_kind(source), "raw")

    def test_explicit_trailing_zero_padding_is_small_and_opt_in(self):
        with tempfile.TemporaryDirectory() as tmp:
            source = Path(tmp) / "target.c"
            source.write_text("/* OFFROAD_TRAILING_ZERO_PADDING */\nvoid f(void) {}\n")
            self.assertEqual(trailing_zero_padding(source, 0xB8, 0xC4), b"\0" * 12)
            self.assertEqual(trailing_zero_padding(source, 0xB8, 0xC8), b"\0" * 16)
            self.assertEqual(trailing_zero_padding(source, 0xB8, 0xCC), b"")
            source.write_text("void f(void) {}\n")
            self.assertEqual(trailing_zero_padding(source, 0xB8, 0xBC), b"")

    def test_preload_initializer_has_one_complete_replacement_span(self):
        root = Path(__file__).resolve().parent.parent
        with (root / "configs/offroad.c_replacements.tsv").open() as stream:
            rows = {row["name"]: row for row in csv.DictReader(stream, delimiter="\t")}
        row = rows["func_800175C0"]
        self.assertEqual(row["next_label"], "func_8001775C")
        self.assertEqual(int(row["byte_count"], 0), 0x19C)
        self.assertNotIn("func_800176DC", rows)
        ignored = {line.split("#", 1)[0].strip() for line in
                   (root / "configs/offroad.us.function_label_ignores.txt").read_text().splitlines()}
        self.assertIn("func_800176DC", ignored)

    def test_failed_rebuild_cannot_reuse_stale_object_or_stamp(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            for directory in ("scripts", "src/c_targets", "split/build"):
                (root / directory).mkdir(parents=True)
            name = "func_80000400"
            (root / f"src/c_targets/{name}.c").write_text("void f(void) {}")
            (root / "scripts/kmc_text_blob.py").write_text("helper")
            manifest = root / "manifest.tsv"
            manifest.write_text(f"name\tbyte_count\n{name}\t4\n")
            artifacts = [root / f"split/{name}.wrapper.s"] + [
                root / f"split/build/{name}.{suffix}" for suffix in
                ("text.bin", "text.full.bin", "text.kmc.o", "replacement.sha256")]
            artifacts.append(root / f"split/build/{name.lower()}.text.kmc.o")
            for artifact in artifacts:
                artifact.write_text("stale")

            def compiler_failure(args, **kwargs):
                self.assertTrue(all(not path.exists() for path in artifacts))
                raise subprocess.CalledProcessError(1, args)

            with patch.object(build_c_replacements, "__file__", str(root / "scripts/build.py")), \
                 patch.object(build_c_replacements.sys, "argv", ["build", str(manifest), str(root / "split")]), \
                 patch.object(build_c_replacements.subprocess, "run", side_effect=compiler_failure), \
                 self.assertRaises(subprocess.CalledProcessError):
                build_c_replacements.main()
            self.assertTrue(all(not path.exists() for path in artifacts))

    def test_batch_skips_existing_semantics_with_inline_constraints(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            (root / "scripts").mkdir()
            (root / "src/c_targets").mkdir(parents=True)
            name = "func_80000400"
            path = root / f"src/c_targets/{name}.c"
            source = 'int f(void) { __asm__("" : : : "memory"); return 1; }\n'
            path.write_text(source)
            with patch.object(promote_semantic_batch, "__file__", str(root / "scripts/promote.py")), \
                 patch.object(promote_semantic_batch, "CANDIDATES", {name: "replacement"}), \
                 patch.object(promote_semantic_batch.subprocess, "run") as compile_mock, \
                 patch.object(promote_semantic_batch.sys, "argv", ["promote", "--result", "unused.tsv"]), \
                 contextlib.redirect_stdout(io.StringIO()):
                self.assertEqual(0, promote_semantic_batch.main())
                compile_mock.assert_not_called()
            self.assertEqual(source, path.read_text())

    def test_header_change_invalidates_header_user(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            (root / "scripts").mkdir()
            (root / "include").mkdir()
            helper = root / "scripts/helper.py"
            helper.write_text("helper")
            source = root / "target.c"
            source.write_text('  # include "abi.h"\n')
            header = root / "include/abi.h"
            header.write_text("struct S { int a; };")
            before = replacement_key(source, helper, "target", "4")
            header.write_text("struct S { int a, b; };")
            self.assertNotEqual(before, replacement_key(source, helper, "target", "4"))
            source.write_text("int target(void) { return 0; }")
            before = replacement_key(source, helper, "target", "4")
            header.write_text("struct S { int a, b, c; };")
            self.assertEqual(before, replacement_key(source, helper, "target", "4"))

    def test_sdk_macro_change_invalidates_sdk_user(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            (root / "scripts").mkdir()
            sdk = root / "sdk/os20i/extracted-20260903-1/usr/include/PR"
            sdk.mkdir(parents=True)
            helper = root / "scripts/helper.py"
            helper.write_text("helper")
            source = root / "target.c"
            source.write_text('#include <PR/gbi.h>\n')
            for name in ("mbi.h", "gbi.h"):
                (sdk / name).write_text("original")
            for name in ("mbi.h", "gbi.h"):
                before = replacement_key(source, helper, "target", "4")
                (sdk / name).write_text("changed")
                self.assertNotEqual(before, replacement_key(source, helper, "target", "4"))
            source.write_text('#include "offroad_types.h"\n')
            before = replacement_key(source, helper, "target", "4")
            (sdk / "gbi.h").write_text("changed again")
            self.assertEqual(before, replacement_key(source, helper, "target", "4"))

    def test_probe_exit_status_tracks_byte_comparison(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            for directory in ("scripts", "src/c_targets", "baseroms", "notes"):
                (root / directory).mkdir(parents=True)
            name = "func_80000400"
            (root / f"src/c_targets/{name}.c").write_text("void f(void) {}")
            (root / "baseroms/offroad.us.z64").write_bytes(b"ABCD")
            rows = {name: {"rom_size": "0x4", "rom_start": "0x0"}}
            for payload, expected_status in ((b"ABCD", 0), (b"ABCE", 1), (b"ABC", 1)):
                def compile_stub(args, **kwargs):
                    Path(args[-1]).write_bytes(payload)
                    return subprocess.CompletedProcess(args, 0, "")

                with self.subTest(payload=payload), \
                     patch.object(probe_kmc_targets, "__file__", str(root / "scripts/probe.py")), \
                     patch.object(probe_kmc_targets, "load_functions", return_value=rows), \
                     patch.object(probe_kmc_targets.subprocess, "run", side_effect=compile_stub), \
                     patch.object(probe_kmc_targets.sys, "argv", ["probe", name]), \
                     contextlib.redirect_stdout(io.StringIO()):
                    self.assertEqual(expected_status, probe_kmc_targets.main())


if __name__ == "__main__":
    unittest.main()
