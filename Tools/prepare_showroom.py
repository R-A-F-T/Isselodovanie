"""Rebuild the optional dealership and traffic GLBs (offline, outside Unreal).

The ready_*.glb files and matching showroom_assets.json ship together.
For the source file names, checksums and licensing see Resources/Vehicles/SHOWROOM.md.
Only maintainers running this script need Python 3.10+ and NumPy.
"""
from collections import defaultdict
from hashlib import sha256
import argparse
import json
from pathlib import Path
import struct
import zlib

import numpy as np
from vehicle_parts import ROOT, nodes, read, values, write

# Archive shard, Sketchfab UID, source SHA-256, forward axis in XZ,
# body half length, half width, roof height and source half width without mirrors.
SAMARA = ('129', '618faa96c84b41ccab437ae32e78e327',
          '16b1751b0d38de465cff4d9a8f1132f6fc1c1657c4629724596f983b6e34d07d')
CARS = {
    'niva': ('091', 'f685db8377ef4979839d7a99d63aeb8f',
             'a0d7ea5be482335d300bf78deda5e610d7609908957d8622122c2e0575df2222',
             (1, 0), 1.87, .86, 1.62, 1.157),
    'uaz': ('127', '4f45aa2e9180437b9687b3d567069ca9',
            '16a099231951e97e0961c3ca99014e614b00a45058296c32a6c2d75552707bb8',
            (0, 1), 2.22, .97, 2.05, .449),
    'priora': ('103', '4c67aa9408564f989460878c374dcb0f',
               '30dbb7ba23ee95f69d8c10f9a0b3eb9c1c2d4f0df8aa738051e68be1255ff6c3',
               (-3.393, -1.272), 2.18, .84, 1.43, 1.214),
    'bmw': ('062', '22e242704012484ca4c7210535218255',
            'e796dc169b8fbfeeb81f8b30f9a12cadd829c3525ed1b06240d4ea36e01f48c8',
            (0, 1), 2.36, .88, 1.41, 1.283),
    'mark2': ('110', '383483429d0e43378b7e049804b08fc4',
              '3a07ba2144901fd0a4c7fd3bab9c93c10963e85c543ccaeef57ed7361a529f63',
              (-1, 0), 2.38, .88, 1.40, 5.04),
    'vaz2109': (*SAMARA, (0, 1), 2.01, .825, 1.40, .85),
    'vaz2114': (*SAMARA, (0, 1), 2.06, .83, 1.41, .85),
}

# Hinges (X forwards, Y up, Z right) in metres. Convert once when writing UE pivots.
# Front and rear doors, bonnet, boot. The two sides share a mirrored hinge.
HINGES = {
    'niva': ((.82, 1.04, .81), None, (.99, 1.073), (-1.36, 1.51)),
    'uaz': ((1.73, 1.34, .87), None, (2., 1.33), (-2.03, 1.82)),
    'priora': ((.84, .89, .78), (-.28, .9, .8), (.94, .9), (-1.44, .94)),
    'bmw': ((.67, .87, .84), (-.39, .87, .84), (.89, .88), (-1.61, .93)),
    'mark2': ((.89, .92, .8), (-.21, .94, .79), (1.1, .97), (-1.77, 1.01)),
    'vaz2109': ((.78, .87, .76), (-.26, .9, .76), (.83, .91), (-1.16, 1.37)),
    'vaz2114': ((.80, .89, .76), (-.27, .91, .76), (.85, .92), (-1.19, 1.38)),
}

# One UV-addressed colour/roughness/metal atlas per vehicle. Values are sRGB,
# with the last two bytes given as linear surface roughness and metallic.
RUBBER, STEEL, CHROME = (0x222326, 219, 0), (0x969D9E, 101, 156), (0xD5D4C8, 54, 209)
RED, AMBER, LENS = (0xA72120, 72, 22), (0xE28727, 74, 16), (0xF5E9CD, 60, 68)
TRIM, CLOTH, SEAL = (0x3B3D40, 166, 3), (0x55535A, 230, 0), (0x181B20, 180, 0)
PAINT = dict(niva=0xDED9CC, priora=0x69757C, bmw=0x2F485E, mark2=0xE2DFCE,
             vaz2109=0x832C2B, vaz2114=0x386567)
MATERIALS = {
    'niva': ['paint', SEAL, 'glass', SEAL, TRIM, TRIM, CHROME, RUBBER, LENS, AMBER, RED,
             LENS, LENS, TRIM, STEEL, RUBBER, TRIM],
    'priora': ['paint', 'plate', TRIM, 'glass', CHROME, TRIM, RUBBER, STEEL, SEAL, AMBER, LENS, RED],
    'bmw': [TRIM, 'paint', SEAL, 'glass', STEEL, (0x88755E, 191, 0), RED, LENS],
    'mark2': [SEAL, CHROME, STEEL, 'glass', TRIM, STEEL, AMBER, TRIM, LENS, RED, RED, RED,
              RUBBER, STEEL, 'paint'],
    'uaz': ['original', 'glass'],
    'samara': [RED, CHROME, AMBER, AMBER, LENS, RED, RED, *([STEEL]*4), RED, 'paint',
               LENS, SEAL, TRIM, TRIM, TRIM, RUBBER, RUBBER, RUBBER, RUBBER, LENS, 'glass', SEAL],
}


def unit(v):
    return v / np.maximum(1.e-12, np.linalg.norm(v, axis=-1, keepdims=True))


def read_meshes(model, source, binary):
    """Apply node transforms first, including each mesh's inverse-transpose normal matrix."""
    _, _, _, nose, length, width, height, half = CARS[model]
    ax, az = unit(np.array(nose))
    basis = np.array([[ax, 0, az], [0, 1, 0], [-az, 0, ax]])
    batches = []
    for node in nodes(source):
        m = np.asarray(node['matrix']).reshape((4, 4), order='F')
        linear = basis @ m[:3, :3]
        for prim in source['meshes'][node['mesh']]['primitives']:
            def attr(key):
                return np.array(values(source, binary, prim['attributes'][key]))
            pos = attr('POSITION') @ linear.T + basis @ m[:3, 3]
            normals = attr('NORMAL') @ np.linalg.inv(linear)
            uv = attr('TEXCOORD_0') if 'TEXCOORD_0' in prim['attributes'] else np.zeros((len(pos), 2))
            tri = np.asarray(values(source, binary, prim['indices'])).reshape(-1, 3)
            if np.linalg.det(linear) < 0:
                tri = tri[:, ::-1]
            batches.append((node['mesh'], prim['material'], pos, normals, uv, tri))

    # The original van has a ground-shadow plane outside its bounding box.
    all_pos = np.vstack([p for i, _, p, *_ in batches if model != 'uaz' or i != 0])
    lo, hi = all_pos.min(0), all_pos.max(0)
    centre = (hi + lo) / 2
    centre[1] = lo[1]
    scale = np.array([2*length/(hi[0]-lo[0]), height/(hi[1]-lo[1]), width/half])
    for i, material, pos, normals, uv, tri in batches:
        vertices = (pos-centre)*scale
        if model == 'bmw':
            # Narrow the upper greenhouse. A continuous taper keeps the moving
            # glass, pillars, fixed screens and the roof edges together.
            y = vertices[:, 1]
            taper = 1.-.145*np.clip((y-.90)/.51, 0., 1.)
            normals[:, 1] += normals[:, 2]*vertices[:, 2]*.145/.51/taper*(y>.90)*scale[1]/scale[2]
            normals[:, 2] /= taper
            vertices[:, 2] *= taper
        if model == 'niva':
            # Move the cabin back into registration with the existing camera and wipers.
            # The wheel arches retain their measured centres.
            x, y = vertices[:, 0], vertices[:, 1]
            x += .265*np.clip((y-.7)/.35, 0, 1)*np.clip(1.-np.maximum(abs(x)-.75, 0), 0, 1)
        if model.startswith('vaz'):
            # Preserve the Samara's arch shape while giving the 2114 a lower, rounded nose.
            x, y = vertices[:, 0], vertices[:, 1]
            if model == 'vaz2114':
                nose_weight = np.clip((x-.9), 0, 1)
                y -= .072*nose_weight*np.clip((y-.55)*4, 0, 1)
                x -= .093*nose_weight*(abs(vertices[:, 2])/.84)**3
        yield i, material, np.column_stack((vertices, unit(normals/scale), uv))[tri]


def clip(triangles, planes):
    """Split triangles along a convex seam and interpolate normals/UVs at new vertices.

    Each plane is (nx, ny, nz, offset), and 'inside' means dot(normal, vertex) >= offset.
    Preserve both sides to avoid cracks in long triangles spanning several doors.
    """
    outside = []
    for a, b, c, offset in planes:
        if not len(triangles):
            break
        dist = triangles[:, :, :3] @ [a, b, c] - offset
        dist[abs(dist) < 1.e-8] = 0.
        keep = (dist >= 0).all(1)
        reject = (dist <= 0).all(1) & ~keep
        outside.extend(triangles[reject])
        split = ~keep & ~reject
        inside = []
        for face, d in zip(triangles[split], dist[split]):
            polygons = [[], []]
            for j in range(3):
                if d[j-1]*d[j] < 0:
                    t = d[j-1]/(d[j-1]-d[j])
                    point = face[j-1]*(1.-t)+face[j]*t
                    for polygon in polygons:
                        polygon.append(point)
                if d[j] >= 0:
                    polygons[0].append(face[j])
                if d[j] <= 0:
                    polygons[1].append(face[j])
            for polygon, target in zip(polygons, [inside, outside]):
                for k in range(2, len(polygon)):
                    target.append([polygon[0], polygon[k-1], polygon[k]])
        triangles = triangles[keep]
        if inside:
            triangles = np.concatenate((triangles, inside))
    return triangles, np.asarray(outside).reshape(-1, 3, 8)


def box_planes(xmin, xmax, ymin, ymax, zmin, zmax):
    return [(1, 0, 0, xmin), (-1, 0, 0, -xmax), (0, 1, 0, ymin), (0, -1, 0, -ymax),
            (0, 0, 1, zmin), (0, 0, -1, -zmax)]


def quad(a, b, c, d):
    p = np.array([a, b, c, d], dtype=float)
    n = unit(np.cross(p[1]-p[0], p[2]-p[0]))
    return np.column_stack((p, np.tile(n, (4, 1)), np.zeros((4, 2))))[[[0, 1, 2], [0, 2, 3]]]


def box(centre, dimensions):
    p = np.array([[1 if k & (1 << j) else -1 for j in range(3)] for k in range(8)])
    p = p * np.array(dimensions)*.5 + centre
    return np.vstack([quad(p[a], p[b], p[c], p[d]) for a, b, c, d in
                      [(0, 4, 6, 2), (1, 3, 7, 5), (0, 1, 5, 4),
                       (2, 6, 7, 3), (0, 2, 3, 1), (4, 5, 7, 6)]])


def islands(faces):
    """Vertex-connected triangles across UV seams and discontinuous normals."""
    _, inverse = np.unique(faces[:, :, :3].reshape(-1, 3).round(4), axis=0, return_inverse=True)
    links = {}
    def root(index):
        while index in links:
            index = links[index]
        return index
    for a, b, c in inverse.reshape(-1, 3):
        anchor = root(a)
        for point in (root(b), root(c)):
            if point != anchor:
                links[point] = anchor
    groups = defaultdict(list)
    for index, first in enumerate(inverse.reshape(-1, 3)[:, 0]):
        groups[root(first)].append(index)
    return groups.values()


def assemble(model, source, binary):
    front, rear, hood, trunk = HINGES[model]
    pivots = {'body': (0., 0., 0.), 'hood': (*hood, 0.), 'trunk': (*trunk, 0.)}
    for code, hinge in [('f', front), ('r', rear)]:
        if hinge:
            for side, sign in [('l', -1), ('r', 1)]:
                for kind in ['door_', 'window_']:
                    pivots[kind+code+side] = (*hinge[:2], sign*hinge[2])
    parts = defaultdict(list)

    def put(key, mat, faces):
        if len(faces):
            parts[key].append((mat, faces))

    def pair(prefix, mat, faces):
        left = faces[:, :, 2].mean(1) < 0
        put(prefix+'l', mat, faces[left])
        put(prefix+'r', mat, faces[~left])

    if model == 'bmw':
        pivots['sunroof'] = (.195, 1.402, 0.)
    samara = model.startswith('vaz')
    paint = (PAINT.get(model, 0), 85, 67)
    for i, m, faces in read_meshes(model, source, binary):
        mat = MATERIALS['samara' if samara else model][m]
        if mat == 'paint':
            mat = paint
        x, y, z = faces[:, :, :3].mean(1).T
        wheel = np.zeros(len(x), bool)
        if model == 'uaz':
            # Select the welded tread/rim islands without selecting wheel wells.
            if i == 0:
                faces = faces[y > .01]
            else:
                wheel = np.zeros(len(x), bool)
                discard = np.zeros(len(x), bool)
                for indices in islands(faces):
                    if len(indices) == 670:
                        wheel[indices] = True
                    elif len(indices) == 64 and 1.33 < x[indices].mean() < 1.64:
                        discard[indices] = True
                    elif len(indices) in (16, 28) and x[indices].mean() > 1.84 and y[indices].mean() > 1.34:
                        discard[indices] = True  # static wipers
                faces, wheel = faces[~discard], wheel[~discard]
        elif model == 'bmw':
            if i in (15, 20, 21, 30, 31):
                continue
            if i < 12:
                pair(('door_f' if i < 4 else 'door_r' if i < 8 else 'window_f' if i < 10 else 'window_r'), mat, faces)
                continue
            if i in (17, 18, 19, 27, 28, 29):
                put('hood' if i < 20 else 'trunk', mat, faces)
                continue
            wheel[:] = 36 <= i <= 43
        elif model == 'priora':
            if i in (5, 6, 9, 30, 31, 32, 33, 37, 38, 39, 40):
                continue
            if i in (24, 25, 26, 34, 35, 36):
                pair('door_f' if i >= 34 else 'window_r' if i == 26 else 'door_r', mat, faces)
                continue
            if i == 15:
                mat = LENS
            wheel[:] = i in (7, 8, 16, 17)
        elif model == 'mark2':
            if i == 7:
                continue  # replace the static dashboard and steering assembly
            if i == 8:
                for group in islands(faces):
                    if len(group) < 280:
                        put('body', mat, faces[group])
                continue
            if i == 16:  # discard the static wipers sharing the tyre material
                faces = faces[y < .73]
            wheel = np.full(len(faces), i in (16, 18, 19))
        elif model == 'niva':
            wheel[:] = i in (15, 16, 19, 20)
            if i in (15, 19):
                mat = STEEL
            if i == 18:  # static wipers
                continue
        elif samara:
            wheel[:] = i in (0, 1, 2, 3, 7, 8, 9, 10, 11, 12, 14)

        if wheel.any():
            moving = faces[wheel]
            positive = moving[:, :, 0].mean(1) > 0
            pair('wheel_f', mat, moving[positive])
            pair('wheel_r', mat, moving[~positive])
            faces = faces[~wheel]
        if not len(faces):
            continue

        def cut(key, planes):
            nonlocal faces
            selected, faces = clip(faces, planes)
            put(key, mat, selected)

        if model == 'bmw':
            # Cut an aperture in the original roof, including its underside.
            # The extracted steel lid also closes the NPC traffic variant.
            if i == 12:
                cut('sunroof', box_planes(-.398, .195, 1.32, 1.5, -.384, .384))
            elif i == 13:
                _, faces = clip(faces, box_planes(-.398, .195, 1.245, 1.5, -.384, .384))
            put('body', mat, faces)
            continue
        if model == 'uaz':
            cut('hood', box_planes(2.04, 2.3, .865, 1.33, -.37, .37))
            cut('trunk', box_planes(-2.2, -2.02, .76, 1.83, -.74, .74))
        elif model == 'niva':
            cut('hood', box_planes(.988, 1.74, .98, 1.21, -.702, .702))
            cut('trunk', box_planes(-1.85, -1.33, .71, 1.525, -.632, .632))
        elif model == 'mark2':
            if i in (1, 3, 20):
                cut('hood', box_planes(1.10, 2.33, .768, 1.05, -.68, .68))
            cut('trunk', box_planes(-2.34, -1.765, .72, 1.07, -.625, .625))
        elif model == 'priora':
            if i == 0:
                cut('hood', box_planes(.936, 2.09, .788, .947, -.691, .691))
            cut('trunk', box_planes(-2.14, -1.49, .665, .975, -.466, .466))
        elif samara:
            cut('hood', box_planes(hood[0], 1.97, .757 if model == 'vaz2109' else .697, .98, -.701, .701))
            cut('trunk', box_planes(-1.99, trunk[0], .605, 1.387, -.668, .668)
                + [(-1, .0, 0, 1.15), (-1, 1.45, 0, 3.06)])
        if model != 'priora' and len(faces):
            # Glass and metal move independently. Fixed windscreen triangles
            # span both sides and must never descend with the side windows.
            glass = mat == 'glass'
            if glass:
                lateral = np.zeros(len(faces), bool)
                front_window = np.zeros(len(faces), bool)
                for group in islands(faces):
                    position = faces[group, :, :3].reshape(-1, 3)
                    mid, _, side_z = position.mean(0)
                    if abs(side_z) < .57 or np.ptp(position[:, 2]) > .32:
                        continue
                    if model == 'uaz' and (abs(side_z) > .94 or mid < .85):
                        continue
                    if model == 'niva' and not -.24 < mid < .72:
                        continue
                    if (samara and mid < -1.06) or (model == 'mark2' and mid > .84):
                        continue
                    lateral[group] = True
                    front_window[group] = mid > (rear[0] if rear else -3)
                pair('window_f', mat, faces[front_window])
                pair('window_r', mat, faces[lateral & ~front_window])
                faces = faces[~lateral]
            else:
                for sign, side in [(-1, 'l'), (1, 'r')]:
                    def side_box(a, b, c, d, e):
                        return box_planes(a, b, c, d, *sorted((sign*e, sign*1.25)))
                    if model == 'uaz':
                        cut('door_f'+side, side_box(.86, 1.71, .813, 1.843, .816))
                    elif model == 'niva':
                        cut('door_f'+side, side_box(-.177, .825, .459, 1.499, .705))
                    else:
                        edge = .592 if model == 'mark2' else .61
                        roof = 1.348
                        cut('door_f'+side, side_box(rear[0]+.009, front[0], .339, roof, edge))
                        cut('door_r'+side, side_box(-1.065, rear[0]-.009, .339, roof, edge))
        put('body', mat, faces)

    if model == 'priora':
        # The source has both front windows fully lowered.
        for side, s in [('l', -1), ('r', 1)]:
            put('window_f'+side, 'glass', quad((-.231, .923, s*.754), (.638, .918, s*.732),
                                                (.168, 1.317, s*.613), (-.245, 1.319, s*.623)))
    if model == 'bmw':
        # Recessed felt lining and the thickness of the aperture.
        for side in (-1, 1):
            put('body', SEAL, box((-.1015, 1.344, side*.386), (.594,.108,.012)))
            put('body', SEAL, box((-.1015+side*.298, 1.344, 0), (.012,.108,.769)))
    add_trim(model, put, paint)
    for name in ['wheel_fl', 'wheel_fr', 'wheel_rl', 'wheel_rr']:
        p = np.vstack([faces for _, faces in parts[name]])[:, :, :3].reshape(-1, 3)
        low, high = p.min(0), p.max(0)
        centre = (high+low)*.5
        radius = (high[1]-low[1])*.5
        # Correct elliptic wheels after fitting the coachwork, with all four
        # contact patches exactly on the same road plane.
        for _, faces in parts[name]:
            faces[:, :, 0] = centre[0]+(faces[:, :, 0]-centre[0])*(2*radius/(high[0]-low[0]))
            faces[:, :, 1] -= low[1]
        centre[1] = radius
        pivots[name] = centre
    if set(parts) != set(pivots):
        raise ValueError(f'{model}: invalid rig {set(parts) ^ set(pivots)}')
    return parts, pivots


def add_trim(model, put, paint):
    """Furnish hollow cabins and add the Samara II's exterior trim and spoilers."""
    if model not in ('niva', 'vaz2109', 'vaz2114'):
        return
    niva = model == 'niva'
    second = model == 'vaz2114'
    front = HINGES[model][0]
    floor, seat, track = (.35, .69, .40) if niva else (.24, .52, .325)
    cloth = (0x57524E if niva else 0x444A55, 238, 0)
    insert = (0x7B746A if niva else 0x5D6671, 216, 0)

    def panel(key, mat, centre, dims):
        put(key, mat, box(centre, dims))

    panel('body', SEAL, (-.17, floor, 0), (2.43, .068, 1.41))
    panel('body', TRIM, (-.17, floor+.082, 0), (2., .124, .165))
    panel('body', TRIM, (-1.257, seat+.335, 0), (.284, .056, 1.31))
    for sign, side in [(-1, 'l'), (1, 'r')]:
        z = track*sign
        for row in (0., -.84):
            # Bolsters, tilted backrest with inset stripe and separate headrests.
            x = .16+row
            panel('body', cloth, (x, seat-.084, z), (.48, .146, .489))
            panel('body', insert, (x, seat-.011, z), (.425, .022, .323))
            for rim in (-.194, .194):
                panel('body', cloth, (x, seat+.01, z+rim), (.409, .076, .077))
            for mat, dx, width, tall in [(cloth, 0, .477, .485), (insert, .063, .335, .395)]:
                padded = box((x-.208+dx, seat+.205, z), (.126 if not dx else .018, tall, width))
                padded[:, :, 0] -= .16*(padded[:, :, 1]-seat)
                put('body', mat, padded)
            for rail in (-.078, .078):
                panel('body', STEEL, (x-.275, seat+.475, z+rail), (.015, .118, .015))
            panel('body', cloth, (x-.285, seat+.565, z), (.121, .141, .267))
            panel('body', RED, (x-.092, seat+.045, z-sign*.247), (.06, .037, .033))
        for door, begin, end in [('f', -.125 if niva else -.22, front[0]-.04),
                                 ('r', -1.02, -.312)]:
            if door == 'r' and niva:
                continue
            key = 'door_'+door+side
            mid = (begin+end)/2
            edge = (.745 if niva else .712)*sign
            panel(key, cloth, (mid, seat+.126, edge), (end-begin, .386, .032))
            panel(key, TRIM, (mid, seat+.158, edge-sign*.047), (.429, .046, .069))
            panel(key, STEEL, (mid+.154, seat+.242, edge-sign*.036), (.101, .021, .04))
            panel(key, SEAL, (mid, seat+.341, edge), (end-begin, .034, .066))
            if not niva:
                # The exterior molding follows the opening door.
                panel(key, TRIM, (mid, .521 if second else .491, sign*.82),
                      (end-begin+.046, .054 if second else .029, .028))
        if niva:
            continue
        key = 'door_f'+side
        panel(key, SEAL, (.602, .982, sign*.775), (.124, .056, .123))
        panel(key, paint if second else TRIM, (.634, 1.019, sign*.894), (.087, .108, .185))
        panel(key, CHROME, (.589, 1.02, sign*.891), (.008, .083, .149))
        panel('body', TRIM, (-.267, 1.12, sign*.69), (.048, .408, .031))
        panel('body', TRIM, (-1.107, 1.146, sign*.677), (.039, .366, .036))
        if second:
            panel('body', paint, (0., .285, .809*sign), (1.914, .097, .063))
            panel('trunk', paint, (-1.853, .953, sign*.481), (.131, .094, .066))
            # The later Samara's long, swept lamp and its tapered amber corner.
            for j in range(6):
                z = sign*(.347+j*.067)
                x = 1.974-.076*(z/.83)**3*sign
                panel('body', LENS if j < 5 else AMBER, (x, .645+.004*j, z), (.032, .089-.004*j, .069))
                panel('body', paint, (x-.004, .721+.003*j, z), (.056, .054, .069))
    if niva:
        return
    if second:
        # Rounded body-colour bumper, fog lamps, narrower grille and hatch spoiler.
        for j in range(12):
            z = (j-5.5)*.133
            x = 2.034-.141*(z/.83)**4
            panel('body', paint, (x, .399, z), (.069, .206, .135))
            panel('body', TRIM, (x+.036, .459, z), (.011, .035, .135))
            if j in (1, 10):
                panel('body', LENS, (x+.038, .373, z), (.016, .058, .111))
        panel('body', SEAL, (2.05, .361, 0.), (.069, .085, .761))
        panel('body', paint, (1.961, .553, 0), (.114, .087, 1.412))
        panel('body', SEAL, (1.973, .643, 0.), (.068, .088, .572))
        for y in (.615, .648, .681):
            panel('body', STEEL, (2.009, y, 0.), (.01, .008, .563))
        panel('trunk', paint, (-1.863, .992, 0), (.182, .049, 1.404))
        panel('trunk', RED, (-1.958, .992, 0), (.018, .022, .37))
    else:
        for y in (.607, .643, .679, .715):
            panel('body', TRIM, (1.926, y, 0), (.018, .018, .648))
        panel('body', STEEL, (1.939, .657, 0), (.012, .089, .071))


def engine_bay(model):
    """Only fitted on player variants with hollow engine compartments."""
    batches = []
    if model in ('uaz', 'bmw'):
        return batches
    hx, hy = HINGES[model][2]
    reach = min(.91, CARS[model][4]-hx-.23)
    x = hx+reach*.49
    y = hy-(.233 if model.startswith('vaz') else .173)

    def add(mat, position, size):
        batches.append((mat, box(position, size)))

    def hose(a, b, diameter, mat):
        direction = unit(np.subtract(b, a))
        side = unit(np.cross(direction, (0., 0., 1.)))
        if np.linalg.norm(side) < .3:
            side = np.array([1., 0., 0.])
        top = np.cross(direction, side)
        angles = np.linspace(0., 2.*np.pi, 9)
        profile = [(side*np.cos(phi)+top*np.sin(phi))*diameter*.5 for phi in angles]
        batches.append((mat, np.vstack([quad(a+u, a+v, b+v, b+u) for u, v in zip(profile, profile[1:])])))

    # Pressed steel firewall and dark lower pan, valve cover, runners,
    # ribbed intake duct, radiator, battery and washer reservoir.
    add(SEAL, (hx+.016, y-.21, 0.), (.036, .445, 1.38))
    add(SEAL, (x, y-.322, 0.), (reach+.15, .043, 1.33))
    add(TRIM, (x, y-.179, 0.), (reach*.72, .312, .436))
    add(STEEL, (x, y-.023, .034), (reach*.63, .078, .22))
    for j in range(-2, 3):
        add(TRIM, (x, y+.018, .034+j*.03), (reach*.55, .013, .008))
    add(SEAL, (x-.07, y+.039, .077), (.061, .031, .064))
    for j in range(4):
        t = x+(j-1.5)*.084
        hose((t, y-.044, -.052), (t-.03, y-.084, -.214), .044, STEEL)
        hose((t-.03, y-.084, -.214), (t-.03, y-.234, -.244), .044, STEEL)
    hose((x-.095, y-.046, .124), (x, y-.081, .348), .076, RUBBER)
    add(TRIM, (x, y-.135, .405), (.283, .144, .207))
    for j in range(-4, 5):
        add(SEAL, (x+.025*j, y-.056, .405), (.009, .018, .184))
    add(SEAL, (x+.161, y-.132, -.388), (.217, .183, .175))
    for sign in (-1, 1):
        add(RED if sign > 0 else STEEL, (x+.161, y-.034, -.388+.067*sign), (.053, .025, .038))
    add(LENS, (hx+.153, y-.163, -.426), (.131, .199, .182))
    add((0x416691, 150, 0), (hx+.153, y-.056, -.451), (.058, .026, .054))
    add(TRIM, (hx+reach+.023, y-.217, 0), (.042, .245, .846))
    return batches


def png(data):
    """Encode a small RGB material lookup table with no external image dependencies."""
    height, width, _ = data.shape
    def chunk(key, value):
        return struct.pack('>I', len(value))+key+value+struct.pack('>I', zlib.crc32(key+value))
    raw = b''.join(b'\0'+line.tobytes() for line in data)
    return (b'\x89PNG\r\n\x1a\n'+chunk(b'IHDR', struct.pack('>IIBBBBB', width, height, 8, 2, 0, 0, 0))
            + chunk(b'IDAT', zlib.compress(raw, 9))+chunk(b'IEND', b''))


def tangent_frame(vertices, indices):
    """Orthonormal basis for the van's tangent-space paint detail."""
    corners = vertices[indices.reshape(-1, 3)]
    edge1, edge2 = corners[:, 1]-corners[:, 0], corners[:, 2]-corners[:, 0]
    det = edge1[:, 6]*edge2[:, 7]-edge2[:, 6]*edge1[:, 7]
    inv = np.divide(1., det, out=np.zeros_like(det), where=abs(det) > 1.e-12)[:, None]
    tu = (edge1[:, :3]*edge2[:, 7:8]-edge2[:, :3]*edge1[:, 7:8])*inv
    tv = (edge2[:, :3]*edge1[:, 6:7]-edge1[:, :3]*edge2[:, 6:7])*inv
    tangent = np.zeros((len(vertices), 3))
    bitangent = np.zeros_like(tangent)
    np.add.at(tangent, indices.reshape(-1), unit(tu).repeat(3, 0))
    np.add.at(bitangent, indices.reshape(-1), unit(tv).repeat(3, 0))
    normal = unit(vertices[:, 3:6])
    tangent -= normal*(normal*tangent).sum(1, keepdims=True)
    missing = np.linalg.norm(tangent, axis=1) < 1.e-6
    fallback = np.eye(3)[np.argmin(abs(normal[missing]), 1)]
    tangent[missing] = np.cross(normal[missing], fallback)
    tangent = unit(tangent)
    sign = np.where((np.cross(normal, tangent)*bitangent).sum(1) < 0., -1., 1.)
    return np.column_stack((tangent, sign))


class Export:
    def __init__(self, model, source, binary, parts):
        self.model = model
        self.buf = bytearray()
        self.doc = dict(asset=dict(version='2.0', generator='Alder fleet cooker', extras=source['asset']['extras']),
                        scene=0, scenes=[dict(nodes=[])], nodes=[], meshes=[], materials=[], accessors=[],
                        bufferViews=[], textures=[], images=[])
        self.doc['asset']['extras']['modifications'] = (
            'Game adaptation: scale and orientation, movable panels, wheel axes, material and cockpit changes, '
            'traffic variant.' + (' Modified into a 2114-inspired hatchback.' if model == 'vaz2114' else ''))
        self.palette = {}
        self.material = {}
        glass = dict(baseColorFactor=[.17, .24, .29, .145], roughnessFactor=.18, metallicFactor=.04)
        self.add_material('glass', glass, alphaMode='BLEND')
        if model in ('priora', 'uaz'):
            def image(n, name):
                img = source['images'][source['textures'][n]['source']]
                v = source['bufferViews'][img['bufferView']]
                start = v.get('byteOffset', 0)
                data = binary[start:start+v['byteLength']]
                return self.texture(name, data, img['mimeType'])
            if model == 'uaz':
                colour, orm, normal = image(0, 'Paint'), image(1, 'ORM'), image(2, 'Normal')
                self.add_material('original', dict(baseColorTexture=colour, metallicRoughnessTexture=orm),
                                  normalTexture=normal, occlusionTexture=orm)
            else:
                self.add_material('plate', dict(baseColorTexture=image(0, 'Plate'), metallicFactor=.1, roughnessFactor=.62))
        # One shared material for the trims, wheels and paint, including the traffic shell.
        slots = {m for batches in parts.values() for m, _ in batches if isinstance(m, tuple)}
        slots.add(TRAFFIC_GLASS)
        size = 8
        assert len(slots) <= size**2
        albedo = np.zeros((size, size, 3), dtype=np.uint8)
        surface = np.zeros_like(albedo)
        for i, key in enumerate(sorted(slots)):
            colour, rough, metal = key
            row, col = divmod(i, size)
            albedo[row, col] = (colour >> 16, (colour >> 8) & 255, colour & 255)
            surface[row, col] = (255, rough, metal)
            self.palette[key] = ((col+.5)/size, (row+.5)/size)
        def lut(name, data):
            return self.texture(name, png(data.repeat(16, 0).repeat(16, 1)))
        self.add_material('atlas', dict(baseColorTexture=lut('Colour', albedo),
                                        metallicRoughnessTexture=lut('Surface', surface)))

    def append(self, kind, value):
        self.doc[kind].append(value)
        return len(self.doc[kind])-1

    def blob(self, data, **extra):
        self.buf.extend(b'\0'*(-len(self.buf) % 4))
        index = self.append('bufferViews', dict(buffer=0, byteOffset=len(self.buf), byteLength=len(data), **extra))
        self.buf.extend(data)
        return index

    def texture(self, tag, data, mime='image/png'):
        name = f'T_{self.model}_{tag}'
        i = self.append('images', dict(name=name, mimeType=mime, bufferView=self.blob(data)))
        return dict(index=self.append('textures', dict(name=name, source=i)))

    def add_material(self, name, pbr, **extra):
        self.material[name] = self.append('materials', dict(name=f'M_{self.model}_{name}',
            doubleSided=True, pbrMetallicRoughness=pbr, **extra))

    def accessor(self, data, kind):
        if kind == 'SCALAR':
            small = data.max() < 65535
            component, dtype, target = (5123 if small else 5125), ('<u2' if small else '<u4'), 34963
        else:
            component, dtype, target = 5126, '<f4', 34962
        a = np.array(data, dtype=dtype)
        assert np.isfinite(a).all()
        view = self.blob(a.tobytes(), target=target)
        return self.append('accessors', dict(bufferView=view, componentType=component, type=kind, count=len(a),
                           min=np.atleast_1d(a.min(0)).tolist(), max=np.atleast_1d(a.max(0)).tolist()))

    def mesh(self, name, pivot, batches, traffic=False):
        mesh_name = f'SM_{self.model}_{name}'
        primitives = []
        groups = defaultdict(list)
        for key, faces in batches:
            triangles = faces.copy()
            if key == 'glass' and traffic:
                key = TRAFFIC_GLASS
            if key in self.palette:
                # Give each colour patch a small UV footprint. A constant UV
                # at all three corners creates degenerate tangents on import.
                projected = triangles[:, :, :3] @ [[.013, -.004], [.003, .016], [.009, .008]]
                triangles[:, :, 6:] = projected+self.palette[key]
                key = 'atlas'
            groups[key].append(triangles)
        for key, blocks in sorted(groups.items()):
            v = np.concatenate(blocks)
            # Strip zero-area triangles created at exact seam intersections.
            area = np.cross(v[:, 1, :3]-v[:, 0, :3], v[:, 2, :3]-v[:, 0, :3])
            valid = np.linalg.norm(area, axis=1) > 1.e-9
            if not valid.any():
                continue
            v = v[valid]
            # Some mirrored source components have correct normals but reversed
            # winding, producing pitch-black wheels under two-sided lighting.
            reverse = np.sum(v[:, :, 3:6].mean(1)*area[valid], axis=1) < 0.
            v[reverse] = v[reverse, ::-1, :]
            v[:, :, 0:3] -= pivot
            v[:, :, 3:6] = unit(v[:, :, 3:6])
            bad = np.linalg.norm(v[:, :, 3:6], axis=2) < .99
            if bad.any():
                v[:, :, 3:6][bad] = np.repeat(unit(area[valid])[:, None, :], 3, axis=1)[bad]
            v = v.round(6)
            quantized_area = np.cross(v[:, 1, :3]-v[:, 0, :3], v[:, 2, :3]-v[:, 0, :3])
            v = v[np.linalg.norm(quantized_area, axis=1) > 1.e-9]
            points, ids = np.unique(v.reshape(-1, 8), axis=0, return_inverse=True)
            attr = dict(POSITION=self.accessor(points[:, 0:3], 'VEC3'), NORMAL=self.accessor(points[:, 3:6], 'VEC3'))
            if key != 'glass':
                attr['TEXCOORD_0'] = self.accessor(points[:, 6:8], 'VEC2')
            if key == 'original':
                attr['TANGENT'] = self.accessor(tangent_frame(points, ids), 'VEC4')
            primitives.append(dict(attributes=attr, indices=self.accessor(ids.reshape(-1), 'SCALAR'),
                                   material=self.material[key]))
        if not primitives:
            raise ValueError(f'empty part {mesh_name}')
        mesh = self.append('meshes', dict(name=mesh_name, primitives=primitives))
        node = self.append('nodes', dict(name=mesh_name, mesh=mesh))
        self.doc['scenes'][0]['nodes'].append(node)
        return dict(id=name, mesh=mesh_name, pivot=np.round(np.array(pivot)[[0, 2, 1]]*100, 4).tolist())

    def save(self, path):
        self.doc['buffers'] = [dict(byteLength=len(self.buf))]
        write(path, self.doc, self.buf)


TRAFFIC_GLASS = (0x374C54, 75, 43)


def touring_rims(parts, pivots):
    """Deep lip, recessed hub, split spokes and bolts on the player's E34.

    Keep the lighter source alloys on the rigid traffic mesh.
    """
    for name in ('wheel_fl', 'wheel_fr', 'wheel_rl', 'wheel_rr'):
        origin = pivots[name]
        sign = np.sign(origin[2])
        parts[name] = [(mat, f) for mat, f in parts[name] if mat != STEEL]
        def p(angle, radius, depth):
            return np.array([origin[0]+radius*np.cos(angle), origin[1]+radius*np.sin(angle),
                             sign*(.835+depth)])
        def ring(r1, d1, r2, d2, mat, count=24):
            for j in range(count):
                a, b = 2*np.pi*j/count, 2*np.pi*(j+1)/count
                parts[name].append((mat, quad(p(a,r1,d1), p(b,r1,d1), p(b,r2,d2), p(a,r2,d2))))
        ring(.211, -.033, .202, .004, STEEL)
        ring(.202, .004, .184, .005, CHROME)
        ring(.184, .005, .180, -.023, STEEL)
        ring(.181, -.023, .044, -.048, (0x46494B, 127, 95))
        ring(.067, -.012, .038, .005, STEEL, 14)
        ring(.038, .005, .0001, .006, SEAL, 14)
        for k in range(10):
            a = k*np.pi/5
            for direction in [-1, 1]:
                theta = a+direction*.10
                parts[name].append((STEEL, quad(p(a-.095,.055,-.004),p(a+.095,.055,-.004),
                                                p(theta+.043,.188,-.01),p(theta-.043,.188,-.01))))
            if k%2 == 0:
                parts[name].append((SEAL,box(p(a,.050,.001),(.012,.012,.008))))


def build(model, path, output):
    if sha256(path.read_bytes()).hexdigest() != CARS[model][2]:
        raise ValueError(f'Unexpected source digest: {path}')
    source, binary = read(path)
    if not source['asset']['extras']['license'].startswith('CC-BY-4.0'):
        raise ValueError(f'Unexpected license: {path}')
    parts, pivots = assemble(model, source, binary)
    shell = [batch for key, batches in parts.items() if not key.startswith('wheel_') for batch in batches]
    traffic_parts = parts.copy()
    if model == 'bmw':
        touring_rims(parts, pivots)
    parts['body'].extend(engine_bay(model))
    writer = Export(model, source, binary, parts)
    player = [writer.mesh(key, pivots[key], parts[key]) for key in pivots]
    traffic = [writer.mesh('traffic', (0., 0., 0.), shell, True)]
    for key in ['f', 'r']:
        left, right = 'wheel_'+key+'l', 'wheel_'+key+'r'
        axis = (pivots[left]+pivots[right])/2
        axis[2] = 0.
        traffic.append(writer.mesh('axle_'+key, axis, traffic_parts[left]+traffic_parts[right]))
    writer.save(output)
    print(model, len(player), 'parts,', output.stat().st_size, 'bytes')
    return dict(parts=player, traffic=traffic, author=writer.doc['asset']['extras'])


if __name__ == '__main__':
    arg = argparse.ArgumentParser(description=__doc__)
    arg.add_argument('sources', type=Path, help='Directory containing each original <Sketchfab UID>.glb')
    args = arg.parse_args()
    base = ROOT/'Resources/Vehicles'
    data = {model: build(model, args.sources/(spec[1]+'.glb'), base/('ready_'+model+'.glb'))
            for model, spec in CARS.items()}
    (ROOT/'Content/Rules/showroom_assets.json').write_text(json.dumps(data, ensure_ascii=False, indent=2)+'\n', encoding='utf-8')
