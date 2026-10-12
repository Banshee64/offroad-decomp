#!/usr/bin/env python3
"""Animate the six atlas sprites selected by the user, without recoloring."""
import json
from pathlib import Path

from PIL import Image


def main():
    source = Path('assets/nonvehicle_atlas_per_obj_test')
    output = Path('assets/sprite_gifs')
    manifest = json.loads((source / 'manifest.json').read_text())
    group = next(g for g in manifest['groups'] if g['context']['key'] == 'bank_22_world')
    atlas = Image.open(source / 'selection_08/bank_22_world/atlas.png').convert('RGBA')
    regions = [next(r for r in group['regions'] if r['palette_selector'] == p)
               for p in range(34, 40)]
    frames = []
    colors = {}
    for region in regions:
        x, y, w, h = region['atlas_rectangle']
        frame = atlas.crop((x, y, x + w, y + h))
        assert frame.size == (62, 35)
        for red, green, blue, alpha in frame.get_flattened_data():
            assert alpha in (0, 255)
            if alpha and (red, green, blue) not in colors:
                colors[red, green, blue] = len(colors) + 1
        frames.append(frame)
    assert len(colors) <= 255
    palette = [0, 0, 0] + [channel for color in colors for channel in color]
    palette += [0] * (768 - len(palette))
    indexed = []
    for frame in frames:
        image = Image.new('P', frame.size)
        image.putpalette(palette)
        image.putdata([colors[(r, g, b)] if a else 0
                       for r, g, b, a in frame.get_flattened_data()])
        indexed.append(image)
    output.mkdir(parents=True, exist_ok=True)
    files = []
    for scale in (1, 4):
        resized = [im.resize((62 * scale, 35 * scale), Image.Resampling.NEAREST)
                   for im in indexed]
        path = output / f'bank_22_canine_walk_{scale}x.gif'
        resized[0].save(path, save_all=True, append_images=resized[1:],
                        duration=100, loop=0, transparency=0, disposal=2, optimize=False)
        with Image.open(path) as saved:
            assert saved.n_frames == 6 and saved.info['loop'] == 0
            for i, original in enumerate(frames):
                saved.seek(i)
                assert saved.info['duration'] == 100
                expected = original.resize(saved.size, Image.Resampling.NEAREST)
                for actual, wanted in zip(saved.convert('RGBA').get_flattened_data(),
                                          expected.get_flattened_data()):
                    assert actual[3] == wanted[3]
                    assert not wanted[3] or actual[:3] == wanted[:3]
        files.append(str(path))
    (output / 'bank_22_canine_walk.json').write_text(json.dumps(dict(
        source=str(source), rom_sha256=manifest['rom_sha256'], regions=regions,
        frame_order='User-selected left-to-right atlas order, palette selectors 34-39',
        timing='100 ms per frame chosen for preview; not recovered game timing',
        opaque_colors=len(colors), files=files,
        verification='All six decoded GIF frames retain exact opaque RGB and source alpha at both scales'
    ), indent=2) + '\n')
    print('\n'.join(files))


if __name__ == '__main__':
    main()
