"""Split the licensed GLB into a body and a pivot-local animated steering wheel.

Preserves all vertex buffers, UVs, textures, and material definitions verbatim.
Only the scene graph and mesh references are changed; the source is retained.
"""
import copy
import json
import struct
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1] / 'Resources/Vehicles'

def write_glb(path, document, binary):
    raw = json.dumps(document, separators=(',', ':')).encode('utf-8')
    raw += b' ' * (-len(raw) % 4)
    binary += b'\x00' * (-len(binary) % 4)
    path.write_bytes(struct.pack('<III', 0x46546C67, 2, 28 + len(raw) + len(binary))
                     + struct.pack('<II', len(raw), 0x4E4F534A) + raw
                     + struct.pack('<II', len(binary), 0x004E4942) + binary)

def prepare():
    data = (ROOT / 'lada_2107.glb').read_bytes()
    length, kind = struct.unpack_from('<II', data, 12)
    assert kind == 0x4E4F534A
    doc = json.loads(data[20:20+length])
    bin_length, kind = struct.unpack_from('<II', data, 20+length)
    assert kind == 0x004E4942
    binary = data[28+length:28+length+bin_length]
    pivot_index = next(i for i, n in enumerate(doc['nodes']) if n.get('name', '').startswith('Steering wheel'))
    pivot = doc['nodes'][pivot_index]
    wheel_node = doc['nodes'][pivot['children'][0]]
    wheel_mesh = wheel_node['mesh']
    body = copy.deepcopy(doc)
    for node in body['nodes']:
        if node.get('mesh') == wheel_mesh:
            node.pop('mesh')
        elif 'mesh' in node and node['mesh'] > wheel_mesh:
            node['mesh'] -= 1
    body['meshes'].pop(wheel_mesh)
    body['asset']['extras']['modifications'] = 'Steering wheel split for animation; original geometry preserved.'
    wheel = copy.deepcopy(doc)
    wheel['meshes'] = [wheel['meshes'][wheel_mesh]]
    wheel['nodes'] = [{'mesh': 0, 'name': 'SteeringWheel'}]
    wheel['scenes'] = [{'nodes': [0]}]
    wheel['scene'] = 0
    write_glb(ROOT / 'lada_body.glb', body, binary)
    write_glb(ROOT / 'lada_steering.glb', wheel, binary)
    print('Steering pivot (source metres):', pivot['matrix'][12:15])
    print('Body meshes:', len(body['meshes']), 'steering meshes:', len(wheel['meshes']))

if __name__ == '__main__':
    prepare()
