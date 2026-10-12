"""Synthetic asset-table/texture tests; no ROM fixture is distributed."""
import copy
import json
from pathlib import Path
import struct
import tempfile
import unittest
import zlib

import analyze_asset_loading as loading
from extract_preload_textures import decode_ci4, extract, png_rgba


def fixture():
    rom = bytearray(0xA0000)
    for index in range(loading.ASSET_COUNT):
        start = 0x90000 + index * 0xD0
        dest = 0x801BE990 if index != 0x0F else 0x8024F7C0
        struct.pack_into(">4I", rom, loading.ASSET_TABLE_ROM + index * 16,
                         start, start + 0xD0, dest, 0)
        struct.pack_into(">4I", rom, start + 0xC0, 1, dest, 0x80000001, dest + 64)
    for table in loading.SELECTOR_TABLES:
        for slot in range(table["count"]):
            value = slot
            if table["name"] == "preload_assets" and slot == 12:
                value = 0xFFFFFFFF
            struct.pack_into(">I", rom, table["ram"] - loading.RAM_TO_ROM + slot * 4, value)
    for slot in range(13):
        struct.pack_into(">I", rom, loading.COMPANION_TABLE["ram"] - loading.RAM_TO_ROM + slot * 4,
                         0x801BE990 + 0xC0)
    return rom


class AssetLoadingTests(unittest.TestCase):
    def setUp(self):
        self.rom = fixture()
        self.entries, self.overlaps, self.gaps = loading.read_entries(self.rom)
        self.selectors = loading.read_selectors(self.rom, self.entries)
        self.companions = loading.read_companion_table(self.rom)

    def descriptors(self):
        return loading.read_preload_descriptors(self.rom, self.entries,
                                                self.selectors, self.companions)

    def test_residency_not_first_overlapping_ram_asset(self):
        rows = self.descriptors()
        self.assertEqual(list(range(12)) + [14], [row["owner_asset"] for row in rows])
        self.assertTrue(all(row["primary_span"] == 64 and row["secondary_span"] == 128
                            for row in rows))
        self.assertEqual([], self.gaps)
        self.assertEqual([], self.overlaps)

    def test_only_optional_tables_accept_skip(self):
        for table in loading.SELECTOR_TABLES:
            rom = self.rom.copy()
            struct.pack_into(">I", rom, table["ram"] - loading.RAM_TO_ROM, 0xFFFFFFFF)
            row = next(row for row in loading.read_selectors(rom, self.entries)
                       if row["table"] == table["name"])
            self.assertEqual(bool(table.get("allow_skip")), row["asset_valid"])

    def test_untraced_skip_rejected(self):
        row = next(row for row in self.selectors if row["table"] == "preload_assets")
        row.update(asset_id=0xFFFFFFFF, skip_sentinel=True)
        with self.assertRaisesRegex(ValueError, "untraced"):
            self.descriptors()

    def test_descriptor_and_pointer_corruption_rejected(self):
        for shift in (-4, 4, 0x100000):
            companions = copy.deepcopy(self.companions)
            companions[0]["pointer"] += shift
            with self.subTest(shift=shift), self.assertRaises(ValueError):
                loading.read_preload_descriptors(self.rom, self.entries, self.selectors, companions)
        trailer = 0x900C0
        for word, bad in ((1, 0), (3, 0x801BE990), (3, 0xFFFFFFFF)):
            rom = self.rom.copy()
            struct.pack_into(">I", rom, trailer + word * 4, bad)
            with self.subTest(word=word, bad=bad), self.assertRaises(ValueError):
                loading.read_preload_descriptors(rom, self.entries, self.selectors, self.companions)

    def test_truncation_and_bad_ranges(self):
        for size in (0, loading.ASSET_TABLE_ROM + 15, 0x90001):
            with self.subTest(size=size), self.assertRaises(ValueError):
                loading.read_entries(self.rom[:size])
        for end in (0x90000, 0x8FFFF, len(self.rom) + 1):
            rom = self.rom.copy()
            struct.pack_into(">I", rom, loading.ASSET_TABLE_ROM + 4, end)
            with self.subTest(end=end), self.assertRaises(ValueError):
                loading.read_entries(rom)

    def test_ambiguous_resident_owner_rejected(self):
        self.entries[15]["dram_dest"] = self.entries[14]["dram_dest"]
        with self.assertRaisesRegex(ValueError, "2 resident owners"):
            self.descriptors()

    def test_dma_chunks(self):
        rom = self.rom.copy()
        struct.pack_into(">4I", rom, loading.ASSET_TABLE_ROM, 0x1000, 0xD001, 0x80010000, 0)
        entries, _, _ = loading.read_entries(rom)
        self.assertEqual(3, entries[0]["chunk_count"])
        self.assertEqual(1, entries[0]["last_chunk_size"])

    def test_previews_and_manifest(self):
        with tempfile.TemporaryDirectory() as tmp:
            output = Path(tmp)
            report = extract(self.rom, output)
            self.assertEqual(26, len(list(output.glob("*.png"))))
            self.assertEqual(0, len(list(output.glob("*panel*.png"))))
            self.assertEqual(14, report["descriptors"][12]["owner_asset"])
            self.assertEqual(0, report["descriptors"][12]["full_panel_count"])
            self.assertEqual(1, report["descriptors"][12]["tail_rows"])
            self.assertEqual(
                report["descriptors"][12]["palette_banks_identical"],
                report["descriptors"][12]["palette_bank_sha256"][0] ==
                report["descriptors"][12]["palette_bank_sha256"][1])
            self.assertTrue(report["descriptors"][12]["same_index_plane_for_palette_banks"])
            self.assertEqual(report, json.loads((output / "manifest.json").read_text()))


class TextureEncodingTests(unittest.TestCase):
    def test_nibble_order_rgba_and_alpha(self):
        palette = struct.pack(">16H", 0xF801, 0x07C1, 0x003F, 0xFFFF, *([0] * 12))
        self.assertEqual(bytes([255, 0, 0, 255, 0, 255, 0, 255,
                               0, 0, 255, 255, 255, 255, 255, 255,
                               0, 0, 0, 0, 255, 0, 0, 255]),
                         decode_ci4(bytes([0x01, 0x23, 0x40]), palette))
        with self.assertRaises(ValueError):
            decode_ci4(b"\x12", palette[:-1])

    def test_png_chunks_crc_and_scanlines(self):
        pixels = bytes(range(16))
        png = png_rgba(2, 2, pixels)
        self.assertEqual(b"\x89PNG\r\n\x1a\n", png[:8])
        offset, chunks = 8, {}
        while offset < len(png):
            size = int.from_bytes(png[offset:offset + 4], "big")
            kind = png[offset + 4:offset + 8]
            data = png[offset + 8:offset + 8 + size]
            crc = int.from_bytes(png[offset + 8 + size:offset + 12 + size], "big")
            self.assertEqual(zlib.crc32(kind + data), crc)
            chunks[kind] = data
            offset += size + 12
        self.assertEqual(struct.pack(">IIBBBBB", 2, 2, 8, 6, 0, 0, 0), chunks[b"IHDR"])
        self.assertEqual(b"\0" + pixels[:8] + b"\0" + pixels[8:], zlib.decompress(chunks[b"IDAT"]))
        self.assertEqual(len(png), offset)
        for width, height, data in ((0, 2, b""), (2, -1, b""), (2, 2, b"short")):
            with self.assertRaises(ValueError):
                png_rgba(width, height, data)


if __name__ == "__main__":
    unittest.main()
