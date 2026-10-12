#!/usr/bin/env python3
"""Check assembled OBJ references/transforms and draw diagnostic plan views."""
import json
import math
from pathlib import Path

import matplotlib
matplotlib.use('Agg')
import matplotlib.pyplot as plt
from matplotlib.collections import LineCollection


def parse(path):
    vertices, uvs, normals, faces, libraries = [], [], [], [], []
    for line in path.read_text().splitlines():
        p = line.split()
        if not p: continue
        if p[0] == 'v': vertices.append(tuple(map(float,p[1:])))
        elif p[0] == 'vt': uvs.append(tuple(map(float,p[1:])))
        elif p[0] == 'vn': normals.append(tuple(map(float,p[1:])))
        elif p[0] == 'f': faces.append(tuple(tuple(int(x)-1 for x in item.split('/')) for item in p[1:]))
        elif p[0] == 'mtllib': libraries.append(p[1])
    return vertices,uvs,normals,faces,libraries


def main():
    root = Path('assets/track_scene_test')
    manifest = json.loads((root/'scene_manifest.json').read_text())
    mesh_root = Path(manifest['mesh_root'])
    figure,axes = plt.subplots(3,3,figsize=(15,15))
    totals = dict(instances=0,vertices=0,triangles=0)
    cache = {}
    for scene,axis in zip(manifest['scenes'],axes.flat):
        export = scene['export']
        path = root/export['file']
        vertices,uvs,normals,faces,libraries = parse(path)
        assert libraries == [path.with_suffix('.mtl').name]
        mtl = path.with_suffix('.mtl').read_text()
        assert 'map_Kd atlas.png\n' in mtl and (path.parent/'atlas.png').is_file()
        assert len(vertices) == export['vertices'] and len(faces) == export['triangles']
        vi=ui=ni=fi=0
        for obj in export['objects']:
            if obj['mesh_file'] not in cache:
                cache[obj['mesh_file']] = parse(mesh_root/obj['mesh_file'])
            local,texture,normal,triangles,_ = cache[obj['mesh_file']]
            s,c = obj['sine'],obj['cosine']
            px,py,pz = obj['position']
            for j,(x,y,z) in enumerate(local):
                expected = (c*x-s*z+px,y+py,s*x+c*z-pz)
                actual = vertices[vi+j]
                assert all(math.isfinite(v) for v in actual)
                assert max(abs(a-b) for a,b in zip(actual,expected)) < .002, (scene['slot'],obj['name'],actual,expected)
            assert uvs[ui:ui+len(texture)] == texture
            for j,tri in enumerate(triangles):
                assert faces[fi+j] == tuple((a+vi,b+ui,c0+ni) for a,b,c0 in tri)
            for j,(x,y,z) in enumerate(normal):
                expected = (c*x-s*z,y,s*x+c*z)
                length = math.hypot(*expected)
                assert max(abs(a-b/length) for a,b in zip(normals[ni+j],expected)) < 1e-8
            vi+=len(local);ui+=len(texture);ni+=len(normal);fi+=len(triangles)
        assert (vi,ui,ni,fi) == (len(vertices),len(uvs),len(normals),len(faces))
        lines = [[(vertices[corner[0]][0],vertices[corner[0]][2]) for corner in tri]+[
                  (vertices[tri[0][0]][0],vertices[tri[0][0]][2])] for tri in faces]
        axis.add_collection(LineCollection(lines,linewidths=.15,colors='#234c51'))
        axis.autoscale(); axis.set_aspect('equal'); axis.set_title(f"Slot {scene['slot']:02d}: {len(export['objects'])} rigid objects")
        axis.set_xlabel('X');axis.set_ylabel('OBJ Z');axis.tick_params(labelsize=6)
        totals['instances']+=len(export['objects']);totals['vertices']+=len(vertices);totals['triangles']+=len(faces)
        print('verified',scene['slot'],len(vertices),len(faces),flush=True)
    figure.suptitle('ROM-placed rigid LOD0 subset: top-down geometry, not complete levels')
    figure.tight_layout()
    figure.savefig(root/'track_overview.png',dpi=130)
    plt.close(figure)
    report = dict(totals=totals,retail=manifest['verification'],
                  checks='Every emitted vertex, UV, normal and triangle compared to local meshes and audited placement transforms; material paths checked.',
                  limitation='Visual validation still required; excludes billboard/special transforms and unresolved LOD0 meshes.')
    (root/'verification.json').write_text(json.dumps(report,indent=2)+'\n')
    print(json.dumps(report,indent=2))


if __name__ == '__main__':
    main()
