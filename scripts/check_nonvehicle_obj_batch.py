#!/usr/bin/env python3
"""Independent source-byte/OBJ audit and a representative diagnostic preview."""
import json
import os
import struct
from pathlib import Path


def main():
    root = Path('assets/nonvehicle_obj_test')
    manifest = json.loads((root / 'manifest.json').read_text())
    rom = Path('baseroms/offroad.us.z64').read_bytes()
    seen, previews = set(), []
    triangles_total = 0
    for asset in manifest['assets']:
        candidates = asset['candidates']
        distinct = {c['file']: c for c in candidates}
        if distinct:
            ordered = sorted(distinct.values(), key=lambda c: c['triangle_count'])
            # A median-size and largest candidate per bank, not a guessed scene.
            previews.extend((asset['asset'], c) for c in (ordered[len(ordered)//2], ordered[-1]))
        for c in candidates:
            if c['file'] in seen:
                continue
            seen.add(c['file'])
            lines = (root / c['file']).read_text().splitlines()
            vertices = [tuple(map(float, s.split()[1:])) for s in lines if s.startswith('v ')]
            faces = [tuple(int(x)-1 for x in s.split()[1:]) for s in lines if s.startswith('f ')]
            vo = asset['rom_start'] + c['vertex_pointer'] - asset['dram_dest']
            original = rom[vo:vo+c['vertex_count']*12]
            reconstructed = b''.join(struct.pack('>3f', x, y, -z) for x, y, z in vertices)
            assert reconstructed == original, c['file']
            fo = asset['rom_start'] + c['face_pointer'] - asset['dram_dest']
            expected = []
            for index in range(c['face_count']):
                a, b = struct.unpack_from('>II', rom, fo + index*24 + 16)
                corners = ((a & 65535)//3, (a >> 16)//3, (b & 65535)//3, (b >> 16)//3)
                if corners[0] == corners[3]:
                    expected.append((corners[1], corners[0], corners[2]))
                else:
                    expected.extend(((corners[1], corners[0], corners[3]),
                                     (corners[1], corners[3], corners[2])))
            assert faces == expected, c['file']
            assert all(0 <= i < len(vertices) for f in faces for i in f)
            triangles_total += len(faces)
    report = {'checked_unique_objs': len(seen), 'triangles': triangles_total,
              'positions_float32_roundtrip_exact': True,
              'triangle_order_and_indices_exact': True,
              'not_verified': ['semantic object identities', 'world placement', 'textures', 'level completeness']}
    (root / 'verification.json').write_text(json.dumps(report, indent=2) + '\n')
    os.environ.setdefault('MPLCONFIGDIR', '/tmp/offroad-matplotlib')
    import matplotlib
    matplotlib.use('Agg')
    import matplotlib.pyplot as plt
    from mpl_toolkits.mplot3d.art3d import Poly3DCollection
    for page in range((len(previews) + 11)//12):
        fig = plt.figure(figsize=(16, 12), facecolor='white')
        for slot, (asset, c) in enumerate(previews[page*12:(page+1)*12], 1):
            lines = (root / c['file']).read_text().splitlines()
            verts = [tuple(map(float, s.split()[1:])) for s in lines if s.startswith('v ')]
            faces = [tuple(int(x)-1 for x in s.split()[1:]) for s in lines if s.startswith('f ')]
            ax = fig.add_subplot(3, 4, slot, projection='3d')
            # Plot source Y as up; this changes only the diagnostic camera.
            transformed = [(v[0], v[2], v[1]) for v in verts]
            ax.add_collection3d(Poly3DCollection([[transformed[i] for i in f] for f in faces],
                facecolors='#9cbcc8', edgecolors='#34434b', linewidths=.15))
            lo = [min(v[i] for v in transformed) for i in range(3)]
            hi = [max(v[i] for v in transformed) for i in range(3)]
            extent = max(hi[i]-lo[i] for i in range(3)) * .55
            for i, setter in enumerate((ax.set_xlim, ax.set_ylim, ax.set_zlim)):
                mid = (hi[i]+lo[i])/2
                setter(mid-extent, mid+extent)
            ax.set_box_aspect((1, 1, 1))
            ax.view_init(elev=25, azim=-55)
            ax.set_axis_off()
            ax.set_title(f'Bank {asset} / record {c["record_offset"]:06X}\n{len(faces)} triangles', fontsize=10)
        fig.suptitle('Untextured mesh candidates: independent parts, not assembled levels', fontsize=15)
        fig.tight_layout()
        fig.savefig(root / f'preview_{page+1:02d}.png', dpi=110)
        plt.close(fig)
    print(json.dumps(report, indent=2))


if __name__ == '__main__':
    main()
