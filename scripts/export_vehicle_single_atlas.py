#!/usr/bin/env python3
"""Export all validated LOD0 vehicles with one palette-resolved PNG/MTL each."""
import argparse
import hashlib
import json
import math
import tempfile
from pathlib import Path

from PIL import Image
from extract_vehicle_material_tiles import extract_vehicle
from export_vehicle_lod0_obj import BODY_ASSETS, export_vehicle


def power_two(value):
    return 1 << (max(1, value) - 1).bit_length()


def pack_tiles(tiles, padding=4):
    """Deterministic shelf packing with edge-extruded gutters; never rescale."""
    if not tiles or padding < 1:
        raise ValueError('tiles and positive padding are required')
    width = power_two(max(max(im.width + 2 * padding for _, im in tiles),
                          math.ceil(math.sqrt(sum((im.width + 2 * padding) *
                                                  (im.height + 2 * padding) for _, im in tiles)))))
    x = y = row_height = 0
    placements = {}
    for key, im in sorted(tiles, key=lambda item: (-item[1].height, -item[1].width, item[0])):
        w, h = im.width + 2 * padding, im.height + 2 * padding
        if x + w > width:
            x, y, row_height = 0, y + row_height, 0
        placements[key] = (x + padding, y + padding)
        x += w
        row_height = max(row_height, h)
    atlas = Image.new('RGBA', (width, power_two(y + row_height)))
    for key, im in tiles:
        x, y = placements[key]
        # Nine patches replicate the nearest edge texel, including all corners.
        for sx0, sx1, dx0, dx1 in ((0, 1, x - padding, x), (0, im.width, x, x + im.width),
                                   (im.width - 1, im.width, x + im.width, x + im.width + padding)):
            for sy0, sy1, dy0, dy1 in ((0, 1, y - padding, y), (0, im.height, y, y + im.height),
                                       (im.height - 1, im.height, y + im.height, y + im.height + padding)):
                patch = im.crop((sx0, sy0, sx1, sy1)).resize((dx1 - dx0, dy1 - dy0), Image.Resampling.NEAREST)
                atlas.paste(patch, (dx0, dy0))
    return atlas, placements


def export(rom, asset_id, output):
    output.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(prefix='offroad-atlas-') as temporary:
        temp = Path(temporary)
        records = extract_vehicle(rom, asset_id, temp)['previews']
        tiles = []
        for rec in records:
            with Image.open(temp / rec['file']) as im:
                tiles.append(((rec['palette_selector'], rec['material_index']), im.convert('RGBA')))
        atlas, positions = pack_tiles(tiles)
        image_path = output / f'vehicle_{asset_id:02X}_atlas.png'
        atlas.save(image_path)
        regions = {}
        for rec in records:
            key = (rec['palette_selector'], rec['material_index'])
            x, y = positions[key]
            regions[key] = dict(rec['uv_bounds_texels'], atlas_x=x, atlas_y=y)
            rec['atlas_rectangle'] = [x, y, rec['width'], rec['height']]
            rec.pop('file')
        result = export_vehicle(rom, asset_id, output / f'vehicle_{asset_id:02X}_lod0.obj',
                                atlas=dict(regions=regions, image=image_path,
                                           width=atlas.width, height=atlas.height))
        # Assert lossless palette-resolved texels survived packing and PNG encoding.
        with Image.open(image_path) as saved:
            for key, im in tiles:
                x, y = positions[key]
                assert saved.crop((x, y, x + im.width, y + im.height)).tobytes() == im.tobytes()
        result['texture_layout'] = 'one packed palette-resolved atlas per complete vehicle'
        result['atlas'] = dict(file=image_path.name, width=atlas.width, height=atlas.height,
                               padding=4, regions=records, palette_count=len({key[0] for key, _ in tiles}),
                               sha256=hashlib.sha256(image_path.read_bytes()).hexdigest())
        return result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('rom', type=Path)
    parser.add_argument('--output', type=Path, default=Path('assets/vehicle_single_atlas_test'))
    args = parser.parse_args()
    rom = args.rom.read_bytes()
    records = [export(rom, asset, args.output) for asset in BODY_ASSETS]
    manifest = dict(rom_sha256=hashlib.sha256(rom).hexdigest(), vehicles=records,
                    caveat='Static pose; retains existing source UV conversion. RGBA preserves alpha, '
                           'but MTL does not reproduce N64 blending, filtering or per-face clamp state. '
                           'Four-pixel gutters reduce bleeding, not an exact RDP sampler emulation.')
    (args.output / 'manifest.json').write_text(json.dumps(manifest, indent=2) + '\n')
    for rec in records:
        print(f"{rec['asset']}: {rec['atlas']['width']}x{rec['atlas']['height']}, "
              f"{rec['atlas']['palette_count']} palettes, {rec['materials']} material -> {rec['path']}")


if __name__ == '__main__':
    main()
