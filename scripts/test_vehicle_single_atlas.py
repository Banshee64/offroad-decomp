#!/usr/bin/env python3
"""Validate atlas packing, UV remapping and the local eight-vehicle test export."""
import json
import tempfile
import unittest
from pathlib import Path

from PIL import Image
from export_vehicle_single_atlas import pack_tiles
from export_vehicle_lod0_obj import crop_uv, export_vehicle

ROOT = Path(__file__).resolve().parents[1]


class AtlasTests(unittest.TestCase):
    def test_padding_and_no_overlap(self):
        first = Image.new('RGBA', (2, 3))
        first.putdata([(i * 20, i * 30, 200, i * 40) for i in range(6)])
        tiles = [((0, 1), first), ((1, 1), Image.new('RGBA', (1, 1), (8, 9, 10, 0)))]
        atlas, positions = pack_tiles(tiles, padding=4)
        occupied = set()
        for key, tile in tiles:
            x, y = positions[key]
            for dy in range(-4, tile.height + 4):
                for dx in range(-4, tile.width + 4):
                    p = (x + dx, y + dy)
                    self.assertNotIn(p, occupied)
                    occupied.add(p)
                    self.assertEqual(atlas.getpixel(p), tile.getpixel((max(0, min(tile.width - 1, dx)),
                                                                      max(0, min(tile.height - 1, dy)))))

    def test_fractional_uvs(self):
        spec = dict(left=7, top=3, right=14, bottom=9, atlas_x=20, atlas_y=32,
                    atlas_width=64, atlas_height=128)
        for s, t in ((7, 3), (14, 9), (9.25, 4.75)):
            u, v = crop_uv(s, t, spec)
            self.assertAlmostEqual(u * 64 - 20 - .5 + 7, s)
            self.assertAlmostEqual((1 - v) * 128 - 32 - .5 + 3, t)


def obj(path):
    result = {'geometry': [], 'uv': [], 'faces': [], 'libraries': []}
    material = None
    for line in path.read_text().splitlines():
        parts = line.split()
        if not parts:
            continue
        if parts[0] in ('v', 'vn', 'o', 's'):
            result['geometry'].append(line)
        elif parts[0] == 'vt':
            result['uv'].append(tuple(map(float, parts[1:3])))
        elif parts[0] == 'usemtl':
            material = parts[1]
        elif parts[0] == 'f':
            result['faces'].append((material, [tuple(map(int, p.split('/'))) for p in parts[1:]]))
        elif parts[0] == 'mtllib':
            result['libraries'].append(parts[1])
    return result


def validate_exports():
    folder = ROOT / 'assets/vehicle_single_atlas_test'
    manifest = json.loads((folder / 'manifest.json').read_text())
    rom = (ROOT / 'baseroms/offroad.us.z64').read_bytes()
    corners = triangles = 0
    with tempfile.TemporaryDirectory(prefix='atlas-reference-', dir=ROOT / 'assets') as tmp:
        for record in manifest['vehicles']:
            asset = int(record['asset'], 16)
            baseline = Path(tmp) / 'reference.obj'
            export_vehicle(rom, asset, baseline)
            before, after = obj(baseline), obj(folder / Path(record['path']).name)
            assert before['geometry'] == after['geometry']
            assert len(before['faces']) == len(after['faces'])
            assert len(after['libraries']) == 1
            mtl = (folder / after['libraries'][0]).read_text().splitlines()
            assert sum(line.startswith('newmtl ') for line in mtl) == 1
            maps = [line.split(maxsplit=1)[1] for line in mtl if line.startswith('map_Kd ')]
            assert maps == [record['atlas']['file']]
            assert not Path(maps[0]).is_absolute()
            regions = {f"mat_{r['material_index']:04X}_palette_{r['palette_selector']:02X}": r
                       for r in record['atlas']['regions']}
            with Image.open(folder / maps[0]) as atlas:
                images = {}
                for name, region in regions.items():
                    filename = f"vehicle_{asset:02X}_material_{region['material_index']:04X}_palette_{region['palette_selector']:02X}.png"
                    with Image.open(ROOT / 'assets/vehicle_material_tiles' / filename) as im:
                        images[name] = im.convert('RGBA')
                    x, y, w, h = region['atlas_rectangle']
                    assert atlas.crop((x, y, x + w, y + h)).tobytes() == images[name].tobytes()
                for (old_mat, old_face), (new_mat, new_face) in zip(before['faces'], after['faces']):
                    assert old_face == new_face and new_mat == 'vehicle_atlas'
                    x, y, w, h = regions[old_mat]['atlas_rectangle']
                    for _, index, _ in old_face:
                        u, v = before['uv'][index - 1]
                        au, av = after['uv'][index - 1]
                        assert 0 < au < 1 and 0 < av < 1
                        assert abs(au * atlas.width - x - u * w) < 1e-5
                        assert abs((1 - av) * atlas.height - y - (1 - v) * h) < 1e-5
                        corners += 1
                    triangles += 1
    print(f"Validated {len(manifest['vehicles'])} vehicles, {triangles} triangles, {corners} triangle corners: "
          'unchanged geometry/normals/indices, exact decoded pixels, remapped UVs, one relative material/texture reference each.')


if __name__ == '__main__':
    tests = unittest.main(exit=False)
    if not tests.result.wasSuccessful():
        raise SystemExit(1)
    validate_exports()
