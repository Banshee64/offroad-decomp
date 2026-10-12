#!/usr/bin/env python3
"""Create diagnostic CI4 previews for resolved vehicle LOD0 material rectangles.

Each preview uses the face's recovered palette selector, image selector, and
UV extrema. It is a bounded source-atlas crop, not a final game-material
export: tile orientation and render-state behavior remain to be validated.
"""
from __future__ import annotations

import argparse
import hashlib
import json
from pathlib import Path

from extract_preload_textures import decode_ci4, png_rgba
from report_vehicle_lod0_materials import report_vehicle
from validate_vehicle_asset_layout import read_assets


SOURCE_WIDTH = 256
SOURCE_ROW_BYTES = 128


def crop_rgba(pixels: bytes, source_height: int, left: int, top: int,
              right: int, bottom: int) -> tuple[int, int, bytes]:
    if not (0 <= left <= right < SOURCE_WIDTH and 0 <= top <= bottom < source_height):
        raise ValueError("material UV rectangle is outside its source image")
    width, height = right - left + 1, bottom - top + 1
    rows = []
    source_stride = SOURCE_WIDTH * 4
    for row in range(top, bottom + 1):
        start = row * source_stride + left * 4
        rows.append(pixels[start:start + width * 4])
    return width, height, b"".join(rows)


def extract_vehicle(rom: bytes, asset_id: int, output: Path) -> dict:
    assets = read_assets(rom)
    asset = assets[asset_id]
    payload = rom[asset["rom_start"]:asset["rom_end"]]
    report = report_vehicle(rom, asset_id)
    pair = report["resource_pair"]
    palette_base = int(pair["palette_base"], 16)
    texture_base = int(pair["texture_base"], 16)
    records = []
    for use in report["combined_material_uses"]:
        bounds = use["uv_bounds_texels"]
        palette_address = palette_base + use["palette_byte_offset"]
        image_address = texture_base + use["image_byte_offset"]
        palette_offset = palette_address - asset["dram_dest"]
        image_offset = image_address - asset["dram_dest"]
        source_height = bounds["bottom"] + 1
        required = source_height * SOURCE_ROW_BYTES
        if (palette_offset < 0 or palette_offset + 32 > len(payload) or image_offset < 0 or
                image_offset + required > len(payload)):
            raise ValueError(f"asset {asset_id:02X} material crop escapes its asset")
        palette = payload[palette_offset:palette_offset + 32]
        source = payload[image_offset:image_offset + required]
        source_pixels = decode_ci4(source, palette)
        width, height, pixels = crop_rgba(source_pixels, source_height, **bounds)
        filename = (f"vehicle_{asset_id:02X}_material_{use['material_index']:04X}_"
                    f"palette_{use['palette_selector']:02X}.png")
        output.joinpath(filename).write_bytes(png_rgba(width, height, pixels))
        records.append({
            "file": filename,
            "face_count": use["face_count"],
            "material_index": use["material_index"],
            "palette_selector": use["palette_selector"],
            "palette_address": f"0x{palette_address:08X}",
            "image_address": f"0x{image_address:08X}",
            "uv_bounds_texels": bounds,
            "width": width,
            "height": height,
            "source_rows": source_height,
            "ci4_source_sha256": hashlib.sha256(source).hexdigest(),
            "palette_sha256": hashlib.sha256(palette).hexdigest(),
        })
    return {"asset": f"0x{asset_id:02X}", "previews": records}


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom", type=Path)
    parser.add_argument("--output", type=Path, default=Path("assets/vehicle_material_tiles"))
    parser.add_argument("--assets", nargs="+", type=lambda value: int(value, 0),
                        default=(0x03, 0x0C, 0x11, 0x13, 0x19, 0x1B, 0x1D, 0x26))
    args = parser.parse_args()
    args.output.mkdir(parents=True, exist_ok=True)
    rom = args.rom.read_bytes()
    vehicles = [extract_vehicle(rom, asset_id, args.output) for asset_id in args.assets]
    manifest = {
        "scope": "CI4 diagnostic crops from resolved vehicle-local palette/image bases; "
                 "not a final material or orientation claim",
        "source_width_texels": SOURCE_WIDTH,
        "source_row_bytes": SOURCE_ROW_BYTES,
        "vehicles": vehicles,
    }
    args.output.joinpath("manifest.json").write_text(json.dumps(manifest, indent=2) + "\n")
    print(f"wrote {sum(len(vehicle['previews']) for vehicle in vehicles)} material previews to {args.output}")


if __name__ == "__main__":
    main()
