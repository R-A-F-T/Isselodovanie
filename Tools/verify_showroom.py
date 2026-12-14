"""Offline regression checks for prepared player and road vehicle assets.

Run with Python 3 from the project tree. No Unreal Editor or network is required.
"""
import json
import math
from pathlib import Path
import shutil
import tempfile
import vehicle_parts
from vehicle_parts import ROOT, read, values

# Eye position in GLB coordinates, ordered as up and right. Forward is +X.
EYES = {'uaz': (1.67, -.42), 'niva': (1.34, -.40), 'mark2': (1.16, .325),
        'bmw': (1.16, -.325), 'priora': (1.16, -.325),
        'vaz2109': (1.16, -.325), 'vaz2114': (1.16, -.325)}


def forward_hit(triangle, up, right):
    """Intersection of the driver's forward ray and a triangle projected on YZ."""
    (x, y, z), (x1, y1, z1), (x2, y2, z2) = triangle
    a, b, c, d = y1-y, y2-y, z1-z, z2-z
    area = a*d-b*c
    if abs(area) < 1.e-10:
        return None
    u, v = ((up-y)*d-(right-z)*b)/area, ((right-z)*a-(up-y)*c)/area
    if u >= 0 and v >= 0 and u+v <= 1:
        return x+u*(x1-x)+v*(x2-x)
    return None


def verify(model, info):
    directory = ROOT/'Resources/Vehicles'
    doc, binary = read(directory/f'ready_{model}.glb')
    author = doc['asset']['extras']
    assert info['author'] == author
    assert author['source'] in (directory/'SHOWROOM.md').read_text(encoding='utf-8')
    assert author['license'].startswith('CC-BY-4.0')
    all_parts = info['parts'] + info['traffic']
    names = {p['mesh'] for p in all_parts}
    assert len(names) == len(all_parts)
    assert names == {n['name'] for n in doc['nodes']} == {m['name'] for m in doc['meshes']}
    pivots = {p['id']: p['pivot'] for p in all_parts}
    assert pivots['body'] == pivots['traffic'] == [0, 0, 0]
    assert all(key in pivots for key in ('hood', 'trunk', 'door_fl', 'door_fr'))
    for door in (k for k in pivots if k.startswith('door_')):
        assert pivots[door] == pivots[door.replace('door_', 'window_')]

    for axle, direction in [('f', 1), ('r', -1)]:
        axis = pivots['axle_'+axle]
        assert direction*axis[0] > 80 and axis[1] == 0
        for side, sign in [('l', -1), ('r', 1)]:
            x, y, radius = pivots['wheel_'+axle+side]
            assert sign*y > 50 and .25 < radius*.01 < .4
            assert abs(axis[0]-x) < 2 and abs(axis[2]-radius) < 1

    faces = {'player': 0, 'traffic': 0}
    meshes = {m['name']: m for m in doc['meshes']}
    hits = []
    roof_rays = {(.1, -.28), (-.2, .28), (.02, -.03)}
    lid_hits = set()
    for part in all_parts:
        key = part['id']
        asset = meshes[part['mesh']]
        role = 'traffic' if part in info['traffic'] else 'player'
        floor = math.inf
        for primitive in asset['primitives']:
            attribute = primitive['attributes']
            points = values(doc, binary, attribute['POSITION'])
            indices = [i for i, in values(doc, binary, primitive['indices'])]
            assert len(indices) % 3 == 0 and max(indices) < len(points)
            faces[role] += len(indices)//3
            floor = min(floor, min(p[1] for p in points)*100 + pivots[key][2])
            mat = doc['materials'][primitive['material']]
            if key.startswith('window_'):
                assert mat['alphaMode'] == 'BLEND'
            if model == 'bmw' and key in ('body', 'sunroof'):
                # Cast rays upwards in vehicle space. A floating lid over a
                # solid roof must never pass the open-roof test.
                dx, dz, dy = (v*.01 for v in pivots[key])
                for n in range(0, len(indices), 3):
                    tri = [(y+dy, x+dx, z+dz) for x, y, z in
                           (points[j] for j in indices[n:n+3])]
                    if max(p[0] for p in tri) < 1.28:
                        continue
                    for ray in roof_rays:
                        height = forward_hit(tri, *ray)
                        if height is not None and height > 1.28:
                            assert key == 'sunroof' and height > 1.39, (ray, key, height)
                            lid_hits.add(ray)
            if key != 'body':
                continue
            for n in range(0, len(indices), 3):
                tri = [points[index] for index in indices[n:n+3]]
                hit = forward_hit(tri, *EYES[model])
                if hit is not None and hit > (1.04 if model == 'uaz' else .17):
                    hits.append((hit, mat.get('alphaMode')))
        if key.startswith(('wheel_', 'axle_')):
            assert abs(floor) < .02, (model, key, floor)
    assert hits and min(hits, key=lambda p: p[0])[1] == 'BLEND', (model, 'opaque screen', hits)
    if model == 'bmw':
        assert lid_hits == roof_rays
    assert max(faces.values()) < 26000
    print(f"{model:8s} {len(info['parts']):2d} moving assembly parts, "
          f"{faces['player']:5d} player / {faces['traffic']:5d} traffic triangles")


def verify_skyline():
    """Rebuild an old R34 import in isolation, then verify the warm launch."""
    filename = 'toon_japan__nissan_skyline_r34.glb'
    source = ROOT/'Resources/Vehicles'/filename
    with tempfile.TemporaryDirectory() as work:
        temp = Path(work)
        models, rules = temp/'Resources/Vehicles', temp/'Content/Rules'
        models.mkdir(parents=True)
        rules.mkdir(parents=True)
        shutil.copy(source, models)
        shutil.copy(ROOT/'Content/Rules/vehicle_assets.json', rules)
        (models/'prepared_lada.glb').touch()
        output = models/'prepared_skyline.glb'
        output.write_bytes(b'old')
        try:
            vehicle_parts.ROOT = temp
            vehicle_parts.ensure_prepared()
            stamp = output.stat().st_mtime_ns
            vehicle_parts.ensure_prepared()
            assert stamp == output.stat().st_mtime_ns
        finally:
            vehicle_parts.ROOT = ROOT
        prepared, binary = read(output)
    original, _ = read(source)

    def faces(doc, mesh):
        return sum(doc['accessors'][p['indices']]['count']//3 for p in mesh['primitives'])

    meshes = {m['name']: m for m in prepared['meshes']}
    # No duplicates or lost faces when separating the rim and switch stalks.
    before = sum(faces(original, original['meshes'][n['mesh']]) for n in vehicle_parts.nodes(original))
    assert before == sum(faces(prepared, m) for m in meshes.values())
    wheel = meshes['SM_skyline_steering']
    assert faces(prepared, wheel) == 1866
    for stalk in ('lamp_stalk', 'blade_stalk'):
        assert faces(prepared, meshes['SM_skyline_'+stalk]) == 70
    vertices = [v for p in wheel['primitives'] for v in values(prepared, binary, p['attributes']['POSITION'])]
    assert .17 < max(v[2] for v in vertices) < .20
    assert -.20 < min(v[2] for v in vertices) < -.17
    print('skyline  steering and column switches separated, face count conserved, warm launch cached')


if __name__ == '__main__':
    data = json.loads((ROOT/'Content/Rules/showroom_assets.json').read_text(encoding='utf-8'))
    assert set(data) == set(EYES)
    for name, metadata in data.items():
        verify(name, metadata)
    verify_skyline()
