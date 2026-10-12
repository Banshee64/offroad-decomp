#!/usr/bin/env python3
"""Shared-atlas sampling diagnostic; retains source UVs and palette selection."""
import argparse
import hashlib
import json
from pathlib import Path

from export_vehicle_lod0_obj import export_vehicle
from report_vehicle_lod0_materials import report_vehicle
from validate_vehicle_asset_layout import read_assets
from extract_preload_textures import decode_ci4, png_rgba


def export(rom, asset_id, output):
    report = report_vehicle(rom, asset_id)
    asset = read_assets(rom)[asset_id]
    payload = rom[asset['rom_start']:asset['rom_end']]
    pair = report['resource_pair']
    start = int(pair['texture_base'], 16) - asset['dram_dest']
    end = int(pair['descriptor'], 16) - asset['dram_dest']
    if not 0 <= start < end <= len(payload) or (end - start) % 128:
        raise ValueError('image bank is not a bounded whole-row span')
    source = payload[start:end]
    height = len(source) // 128
    output.mkdir(parents=True, exist_ok=True)
    images = {}
    for use in report['combined_material_uses']:
        if use['material_index'] + use['uv_bounds_texels']['bottom'] >= height:
            raise ValueError('material extends past bank')
        selector = use['palette_selector']
        if selector in images:
            continue
        offset = int(pair['palette_base'], 16) - asset['dram_dest'] + use['palette_byte_offset']
        palette = payload[offset:offset + 32]
        path = output / f'vehicle_{asset_id:02X}_atlas_palette_{selector:02X}.png'
        path.write_bytes(png_rgba(256, height, decode_ci4(source, palette)))
        images[selector] = path
    result = export_vehicle(rom, asset_id, output / f'vehicle_{asset_id:02X}_lod0_atlas.obj',
                            atlas=dict(height=height, images=images))
    result['atlas'] = dict(width=256, height=height, rom_start=asset['rom_start'] + start,
                           byte_count=len(source), sha256=hashlib.sha256(source).hexdigest(),
                           palette_images=len(images))
    (output / 'manifest.json').write_text(json.dumps(result, indent=2) + '\n')
    return result


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('rom', type=Path)
    parser.add_argument('--asset', type=lambda x: int(x, 0), default=0x1D)
    parser.add_argument('--output', type=Path, default=Path('assets/vehicle_atlas_diagnostic'))
    args = parser.parse_args()
    print(json.dumps(export(args.rom.read_bytes(), args.asset, args.output)['atlas'], indent=2))
