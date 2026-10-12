#!/usr/bin/env python3
"""Local CI4 atlas previews from traced preload trailers, not a model exporter."""
import argparse
import hashlib
import json
from pathlib import Path
import struct
import zlib

from analyze_asset_loading import (read_entries, read_selectors, read_companion_table,
                                   read_preload_descriptors)


def decode_ci4(payload: bytes, palette: bytes) -> bytes:
    if len(palette) != 32:
        raise ValueError("a CI4 palette must contain 16 big-endian RGBA16 entries")
    colors = []
    for (word,) in struct.iter_unpack(">H", palette):
        components = [(word >> shift) & 31 for shift in (11, 6, 1)]
        colors.append(bytes([(c << 3) | (c >> 2) for c in components] +
                            [255 if word & 1 else 0]))
    return b"".join(colors[value >> 4] + colors[value & 15] for value in payload)


def png_rgba(width: int, height: int, pixels: bytes) -> bytes:
    if width <= 0 or height <= 0 or len(pixels) != width * height * 4:
        raise ValueError("invalid RGBA image dimensions")

    def chunk(kind, data):
        return struct.pack(">I", len(data)) + kind + data + struct.pack(">I", zlib.crc32(kind + data))

    stride = width * 4
    scanlines = b"".join(b"\0" + pixels[y * stride:(y + 1) * stride] for y in range(height))
    return (b"\x89PNG\r\n\x1a\n" +
            chunk(b"IHDR", struct.pack(">IIBBBBB", width, height, 8, 6, 0, 0, 0)) +
            chunk(b"IDAT", zlib.compress(scanlines)) + chunk(b"IEND", b""))


def crop_rows(pixels: bytes, width: int, top: int, height: int) -> bytes:
    stride = width * 4
    start = top * stride
    end = (top + height) * stride
    if top < 0 or height <= 0 or end > len(pixels):
        raise ValueError("texture crop exceeds decoded image")
    return pixels[start:end]


def extract(rom: bytes, output: Path) -> dict:
    entries, _, _ = read_entries(rom)
    rows = read_preload_descriptors(rom, entries, read_selectors(rom, entries),
                                    read_companion_table(rom))
    # The command builder uses a 128-byte source row, equivalent to 256 CI4 texels.
    # Height here is the bounded payload extent, not a recovered model dimension.
    for row in rows:
        if row["primary_span"] != 64 or row["secondary_span"] % 128:
            raise ValueError(f"unexpected preload texture layout in slot {row['selector_index']}")
    output.mkdir(parents=True, exist_ok=True)
    for row in rows:
        payload = rom[row["secondary_rom"]:row["descriptor_rom"]]
        palette = rom[row["primary_rom"]:row["secondary_rom"]]
        row["image_sha256"] = hashlib.sha256(payload).hexdigest()
        row["palette_bank_sha256"] = [
            hashlib.sha256(palette[offset:offset + 32]).hexdigest()
            for offset in (0, 32)
        ]
        row["palette_banks_identical"] = row["palette_bank_sha256"][0] == row["palette_bank_sha256"][1]
        row["same_index_plane_for_palette_banks"] = True
        row["palette_bank_usage"] = {
            "bank_0": "even skybox draw records",
            "bank_1": "odd skybox draw records",
            "ground_attribution": "bank 1 is visually consistent with lower skybox panels; record-to-screen mapping remains under trace",
        }
        row["preview_width"] = 256
        row["preview_height"] = len(payload) // 128
        row["panel_stride_bytes"] = 0x4D00
        row["panel_height_rows"] = 154
        row["full_panel_count"] = row["preview_height"] // 154
        row["tail_rows"] = row["preview_height"] % 154
        row["panel_row_ranges"] = [
            {"panel": panel, "first_row": panel * 154, "row_count": 154,
             "first_byte": panel * 0x4D00, "byte_count": 0x4D00}
            for panel in range(row["full_panel_count"])
        ]
        row["previews"] = []
        row["panel_previews"] = []
        for bank in range(2):
            pixels = decode_ci4(payload, palette[bank * 32:(bank + 1) * 32])
            name = f"slot_{row['selector_index']:02d}_asset_{row['owner_asset']:02X}_palette_{bank}.png"
            (output / name).write_bytes(png_rgba(256, row["preview_height"], pixels))
            row["previews"].append(name)
            for panel in range(row["full_panel_count"]):
                panel_name = (f"slot_{row['selector_index']:02d}_asset_{row['owner_asset']:02X}_"
                              f"palette_{bank}_panel_{panel}.png")
                panel_pixels = crop_rows(pixels, 256, panel * 154, 154)
                (output / panel_name).write_bytes(png_rgba(256, 154, panel_pixels))
                row["panel_previews"].append(panel_name)
    report = {
        "rom_sha256": hashlib.sha256(rom).hexdigest(),
        "scope": "local raw CI4 atlas and stride-aligned panel previews; panorama ordering and final crop boundaries not reconstructed",
        "evidence": ["800175C0: palette pair and secondary image global",
                     "80017CA8: image global to draw record +0x38",
                     "80015160: record +4/+0x38 to 80016FC8",
                     "80016FC8: 128-byte source row, CI4 render tile"],
        "descriptors": rows,
    }
    (output / "manifest.json").write_text(json.dumps(report, indent=2) + "\n")
    return report


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom", type=Path)
    parser.add_argument("--output", type=Path, default=Path("assets/preload_textures"))
    args = parser.parse_args()
    report = extract(args.rom.read_bytes(), args.output)
    panel_count = sum(row["full_panel_count"] for row in report["descriptors"])
    print(f"Wrote {len(report['descriptors']) * 2} palette-bank previews and "
          f"{panel_count * 2} full-panel previews to {args.output}")
    print("Preview atlas extents are not claims about complete model or panorama dimensions.")


if __name__ == "__main__":
    main()
