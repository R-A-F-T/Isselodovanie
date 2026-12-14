"""Maintainer utility. Bake CC BY sources into small GLBs for Unreal Interchange.

python Tools/prepare_houses.py path/to/directory/with/source/glbs
See Resources/Houses/README.md. Only the offline conversion needs Pillow and numpy.
"""
from io import BytesIO
from pathlib import Path
import hashlib
import sys
import numpy as np
from PIL import Image
from vehicle_parts import ROOT, nodes, read, values, write

SOURCES = {
    'Quarter': ('73344cf4255644bb90d939ef7f62021f', 'dc4dc106db304f13bf40a7f11c7655d1a32b6bb21ddc8d5b242ac6c940405dab'),
    'Izba': ('63f35b42bf3f4b2cb8b15262d5d3b991', '4dc1d749aad95b0a9fdc80df554e7a5b2daee69543106ed654947c2a6bae8d25'),
}


def bake(name, source_path):
    uid, checksum = SOURCES[name]
    source = source_path / (uid + '.glb')
    if hashlib.sha256(source.read_bytes()).hexdigest() != checksum:
        raise ValueError(f'Unexpected source revision {source}')
    raw, data = read(source)
    if 'CC-BY-4.0' not in raw['asset']['extras']['license']:
        raise ValueError('Check redistribution rights before updating')
    # Units in metres, Y up. Centre the structural walls instead of the
    # asymmetric overhang and doorstep. The cabin front faces negative X.
    if name == 'Quarter':
        basis = np.diag([5., 15./2.136, 30./4.146])
        pivot = np.array([0., -1.02, 0.])
    else:
        basis = np.diag([6./.97, 5.2/1.30, 8./1.82]) @ np.array([[0, 0, 1], [0, 1, 0], [-1, 0, 0]])
        pivot = np.array([-.034, -.672, .055])

    batches = {}
    for node in nodes(raw):
        matrix = np.asarray(node['matrix']).reshape((4, 4), order='F')
        linear = basis @ matrix[:3, :3]
        for prim in raw['meshes'][node['mesh']]['primitives']:
            def attr(key):
                return np.array(values(raw, data, prim['attributes'][key]))
            xyz = attr('POSITION') @ linear.T + basis @ (matrix[:3, 3] - pivot)
            normals = attr('NORMAL') @ np.linalg.inv(linear)
            normals /= np.maximum(1.e-9, np.linalg.norm(normals, axis=1, keepdims=True))
            material = raw['materials'][prim['material']]['pbrMetallicRoughness']
            albedo = material['baseColorTexture']
            scale = albedo.get('extensions', {}).get('KHR_texture_transform', {}).get('scale', [1., 1.])
            uv = attr('TEXCOORD_0') * scale
            indices = np.asarray(values(raw, data, prim['indices'])).reshape(-1, 3)
            if np.linalg.det(linear) < 0:
                indices = indices[:, ::-1]
            batches.setdefault(raw['textures'][albedo['index']]['source'], []).append((xyz, normals, uv, indices))

    primitives = []
    doc = dict(asset=dict(version='2.0', generator='ALongLife', extras=raw['asset']['extras']),
               scene=0, scenes=[dict(nodes=[0])], nodes=[dict(name=name, mesh=0)],
               meshes=[dict(name=name, primitives=primitives)], images=[], textures=[],
               materials=[], bufferViews=[], accessors=[])
    buf = bytearray()

    def view(payload):
        buf.extend(bytes(-len(buf) % 4))
        doc['bufferViews'].append(dict(buffer=0, byteLength=len(payload), byteOffset=len(buf)))
        buf.extend(payload)
        return len(doc['bufferViews']) - 1

    def attribute(array, kind):
        if kind == 'SCALAR':
            assert array.min() >= 0 and array.max() < 65535
            array = array.reshape(-1).astype('<u2')
        else:
            assert np.isfinite(array).all()
            array = array.astype('<f4')
        item = dict(bufferView=view(array.tobytes()), count=len(array), type=kind,
                    componentType=5123 if kind == 'SCALAR' else 5126)
        if kind == 'VEC3':
            item.update(min=array.min(0).tolist(), max=array.max(0).tolist())
        doc['accessors'].append(item)
        return len(doc['accessors']) - 1

    for index, (tex, batch) in enumerate(batches.items()):
        offset = 0
        faces = []
        for xyz, _, _, triangles in batch:
            faces.append(triangles + offset)
            offset += len(xyz)
        attributes = {key: attribute(np.vstack([part[k] for part in batch]), 'VEC3' if k < 2 else 'VEC2')
                      for k, key in enumerate(('POSITION', 'NORMAL', 'TEXCOORD_0'))}
        primitives.append(dict(attributes=attributes, indices=attribute(np.vstack(faces), 'SCALAR'), material=index))
        v = raw['bufferViews'][raw['images'][tex]['bufferView']]
        start = v.get('byteOffset', 0)
        bitmap = Image.open(BytesIO(data[start:start+v['byteLength']])).convert('RGB')
        size = 1024 if name == 'Izba' or tex in (0, 2, 3) else 512
        bitmap.thumbnail((size, size), Image.Resampling.LANCZOS)
        jpeg = BytesIO()
        bitmap.save(jpeg, 'JPEG', quality=80, optimize=True)
        suffix = f'{name}_{index}'
        doc['images'].append(dict(name='T_'+suffix, bufferView=view(jpeg.getvalue()), mimeType='image/jpeg'))
        doc['textures'].append(dict(name='T_'+suffix, source=index))
        doc['materials'].append(dict(name='M_'+suffix, doubleSided=True, pbrMetallicRoughness=dict(
            metallicFactor=0, roughnessFactor=.86, baseColorTexture=dict(index=index))))
    doc['buffers'] = [dict(byteLength=len(buf))]
    out = ROOT/'Resources'/'Houses'/(name + '.glb')
    write(out, doc, bytes(buf))
    print(name, out.stat().st_size, 'bytes')


if __name__ == '__main__':
    for house in SOURCES:
        bake(house, Path(sys.argv[1]))
