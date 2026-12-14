"""Inspect and split user-supplied GLBs without changing their vertex/material data."""
import copy
from hashlib import sha256
import json
import math
import struct
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
IDENTITY = [1.,0,0,0,0,1.,0,0,0,0,1.,0,0,0,0,1.]

def multiply(a,b):
    return [sum(a[k*4+r]*b[c*4+k] for k in range(4)) for c in range(4) for r in range(4)]

def point(m,p):
    return [sum(m[k*4+r]*p[k] for k in range(3))+m[12+r] for r in range(3)]

def matrix(n):
    if 'matrix' in n:return n['matrix']
    x,y,z,w=n.get('rotation',[0,0,0,1]); sx,sy,sz=n.get('scale',[1,1,1])
    t=n.get('translation',[0,0,0])
    return [(1-2*(y*y+z*z))*sx,2*(x*y+z*w)*sx,2*(x*z-y*w)*sx,0,
            2*(x*y-z*w)*sy,(1-2*(x*x+z*z))*sy,2*(y*z+x*w)*sy,0,
            2*(x*z+y*w)*sz,2*(y*z-x*w)*sz,(1-2*(x*x+y*y))*sz,0,*t,1]

def read(path):
    data=path.read_bytes();length,kind=struct.unpack_from('<II',data,12)
    assert kind==0x4e4f534a
    doc=json.loads(data[20:20+length]);size,kind=struct.unpack_from('<II',data,20+length)
    assert kind==0x004e4942
    return doc,data[28+length:28+length+size]

def nodes(doc):
    result=[]
    def visit(i,parent,chain):
        n=doc['nodes'][i];world=multiply(parent,matrix(n));chain=chain+[n.get('name',str(i))]
        if 'mesh' in n:
            lo=[float('inf')]*3;hi=[-float('inf')]*3
            for primitive in doc['meshes'][n['mesh']]['primitives']:
                a=doc['accessors'][primitive['attributes']['POSITION']]
                for bits in range(8):
                    p=point(world,[a['max' if bits&(1<<k) else 'min'][k] for k in range(3)])
                    lo=[min(lo[k],p[k]) for k in range(3)];hi=[max(hi[k],p[k]) for k in range(3)]
            result.append(dict(node=i,mesh=n['mesh'],name='/'.join(chain),matrix=world,lo=lo,hi=hi))
        for child in n.get('children',[]):visit(child,world,chain)
    for i in doc['scenes'][doc.get('scene',0)]['nodes']:visit(i,IDENTITY,[])
    return result

def write(path,doc,binary):
    raw=json.dumps(doc,separators=(',',':')).encode();raw+=b' '*(-len(raw)%4);binary+=b'\0'*(-len(binary)%4)
    path.write_bytes(struct.pack('<III',0x46546c67,2,28+len(raw)+len(binary))+struct.pack('<II',len(raw),0x4e4f534a)+raw+struct.pack('<II',len(binary),0x004e4942)+binary)

def values(doc,binary,index):
    a=doc['accessors'][index];v=doc['bufferViews'][a['bufferView']]
    fmt={5120:'b',5121:'B',5122:'h',5123:'H',5125:'I',5126:'f'}[a['componentType']]
    width={'SCALAR':1,'VEC2':2,'VEC3':3,'VEC4':4}[a['type']]
    size=struct.calcsize(fmt)*width;offset=v.get('byteOffset',0)+a.get('byteOffset',0)
    return [struct.unpack_from('<'+fmt*width,binary,offset+i*v.get('byteStride',size)) for i in range(a['count'])]

def skyline_controls(positions, indices):
    """The R34 rim, spokes and horn share one material with the whole cabin.

    Walk welded edges across normal/UV seams. The column and switch stalks
    are separate islands, even where they extend into the hub. Never select
    those stationary triangles by a bounding-box test alone.
    """
    lookup={}
    for i, index in enumerate(indices):
        key=tuple(round(x,5) for x in positions[index])
        lookup.setdefault(key,[]).append(i//3)
    controls={}
    # Each new switch has a stationary pivot behind the steering wheel.
    # Preserve the source texture and end caps, including the stalk legends.
    for part, seed, size in [('steering',(.17,.71,.378),1866),
                            ('blade_stalk',(.3857,.8827,.1604),70),
                            ('lamp_stalk',(.3592,.8872,.5989),70)]:
        start=min(lookup,key=lambda q:sum((q[k]-seed[k])**2 for k in range(3)))
        todo=[lookup[start][0]]
        before=len(controls)
        while todo:
            face=todo.pop()
            if face in controls:
                continue
            controls[face]=part
            for index in indices[face*3:face*3+3]:
                key=tuple(round(x,5) for x in positions[index])
                todo.extend(lookup.pop(key,[]))
        if len(controls)-before!=size:
            raise ValueError(f'Unexpected R34 {part} topology: {len(controls)-before} faces')
    return controls

def prepare(model,filename):
    source,binary=read(ROOT/'Resources/Vehicles'/filename)
    doc=copy.deepcopy(source);output=bytearray(binary);parts={}
    sky=model=='skyline';scale=2.45 if sky else 1.
    def canonical(p):return [-(p[2]+.063)*scale,p[1]*scale,(p[0]+.0235)*scale] if sky else p
    def direction(p):return [-p[2],p[1],p[0]] if sky else p
    pivots={'body':[0,0,0], 'steering':[.622242,.810673,-.325331],
            'wheel_fl':[1.4275,.2933,-.704], 'wheel_fr':[1.4275,.2933,.704],
            'wheel_rl':[-1.016,.2933,-.704], 'wheel_rr':[-1.016,.2933,.688],
            'door_fl':[.85,.85,-.73], 'door_fr':[.85,.85,.73],
            'door_rl':[-.06,.85,-.73], 'door_rr':[-.06,.85,.73],
            'trunk':[-1.23,.86,0], 'hood':[.94,.87,0]}
    if sky:
        pivots.update({'blade_stalk':[.521,.84,.35],'lamp_stalk':[.521,.84,.35]})
        pivots.update({'steering':[.42,.86,.35],'wheel_fl':canonical([-.336,.145,-.6335]),'wheel_fr':canonical([.289,.145,-.6335]),
            'wheel_rl':canonical([-.343,.145,.4985]),'wheel_rr':canonical([.296,.145,.4985]),
            'door_fl':[.81,.80,-.78],'door_fr':[.81,.80,.78], 'trunk':[-1.35,.86,0], 'hood':[.82,.88,0]})
    for suffix in ['fl','fr','rl','rr']:pivots['window_'+suffix]=pivots['door_'+suffix]
    def classify(n,p):
        x,y,z=p;name=n['name'];side='l' if z<0 else 'r'
        if not sky and 'Steering wheel' in name:return 'steering'
        if (sky and 'Wheel_' in name) or (not sky and 'KAMA_' in name):
            return 'wheel_'+('f' if x>0 else 'r')+side
        # Split side skins and glazing along the model's existing door seams.
        glass=n['mesh']==(7 if sky else 9)
        side_skin=(sky and n['mesh'] in [1,2,3,6,7]) or (not sky and n['mesh'] in [0,2,3,4,5,9,21,22,28,40,41])
        if side_skin and abs(z)>(.66 if sky else .63) and .48<y<1.34:
            front=(-.55 if sky else -.04)<x<(.83 if sky else .86)
            rear=not sky and -.94<x<-.06
            if front or rear:return ('window_' if glass else 'door_')+('f' if front else 'r')+side
        if n['mesh'] in ([3] if sky else [0]) and x< -1.26 and y>.80:return 'trunk'
        if n['mesh'] in ([3] if sky else [0]) and x>.95 and y>.80:return 'hood'
        return 'body'
    def append(data,kind,component=5126):
        while len(output)%4:output.append(0)
        offset=len(output);flat=[v for row in data for v in row]
        output.extend(struct.pack('<'+('f' if component==5126 else 'I')*len(flat),*flat))
        view=len(doc['bufferViews']);doc['bufferViews'].append({'buffer':0,'byteOffset':offset,'byteLength':len(output)-offset})
        a={'bufferView':view,'componentType':component,'count':len(data),'type':kind}
        if kind=='VEC3':a.update(min=[min(v[k] for v in data) for k in range(3)],max=[max(v[k] for v in data) for k in range(3)])
        index=len(doc['accessors']);doc['accessors'].append(a);return index
    for n in nodes(source):
        for primitive in source['meshes'][n['mesh']]['primitives']:
            pos=[canonical(point(n['matrix'],v)) for v in values(source,binary,primitive['attributes']['POSITION'])]
            indices=[v[0] for v in values(source,binary,primitive['indices'])] if 'indices' in primitive else list(range(len(pos)))
            controls=skyline_controls(pos,indices) if sky and n['mesh']==6 else {}
            groups={}
            for i in range(0,len(indices),3):
                tri=indices[i:i+3];centre=[sum(pos[j][k] for j in tri)/3 for k in range(3)]
                groups.setdefault(controls.get(i//3) or classify(n,centre),[]).extend(tri)
            normal=None
            if 'NORMAL' in primitive['attributes']:
                normal=[];m=n['matrix']
                for v in values(source,binary,primitive['attributes']['NORMAL']):
                    q=direction([sum(m[k*4+r]*v[k] for k in range(3)) for r in range(3)])
                    length=math.sqrt(sum(a*a for a in q)) or 1;normal.append([a/length for a in q])
            for part,ids in groups.items():
                pivot=pivots[part];p=copy.deepcopy(primitive);p['attributes'].pop('TANGENT',None)
                if sky and n['mesh']==6:
                    # Compact every split of the cabin. Some importers keep
                    # unreferenced vertices in bounds and collision extents.
                    remap={old:j for j,old in enumerate(dict.fromkeys(ids))}
                    ids=[remap[i] for i in ids]
                    tex=values(source,binary,primitive['attributes']['TEXCOORD_0'])
                    p['attributes']['TEXCOORD_0']=append([tex[i] for i in remap],'VEC2')
                    origin=[.24681,.88395,.37816] if part=='steering' else pivot
                    if part.endswith('_stalk'):
                        origin=[.422,.836,.384]
                    scale_part=.90 if part=='steering' else 1.
                    vertices=[[(pos[i][k]-origin[k])*scale_part for k in range(3)] for i in remap]
                    p['attributes']['NORMAL']=append([normal[i] for i in remap],'VEC3')
                else:
                    vertices=[[v[k]-pivot[k] for k in range(3)] for v in pos]
                    if normal:p['attributes']['NORMAL']=append(normal,'VEC3')
                p['attributes']['POSITION']=append(vertices,'VEC3')
                p['indices']=append([(i,) for i in ids],'SCALAR',5125)
                parts.setdefault(part,[]).append(p)
    doc['meshes']=[{'name':'SM_'+model+'_'+name,'primitives':primitives} for name,primitives in parts.items()]
    doc['nodes']=[{'name':m['name'],'mesh':i} for i,m in enumerate(doc['meshes'])]
    doc['scenes']=[{'nodes':list(range(len(parts)))}];doc['scene']=0
    doc['buffers']=[{'byteLength':len(output)}]
    doc.pop('animations',None);doc.pop('skins',None)
    doc['asset'].setdefault('extras',{})['modifications']='Separated wheels, doors, windows, hood and trunk; normalized scale and pivots for interactive game.'
    write(ROOT/'Resources/Vehicles'/('prepared_'+model+'.glb'),doc,output)
    metadata=[]
    for name in parts:
        p=pivots[name];metadata.append({'id':name,'mesh':'SM_'+model+'_'+name,'pivot':[p[0]*100,p[2]*100,p[1]*100]})
    print(model,[(p['id'],sum(len(values(doc,output,q['indices']))//3 for q in parts[p['id']])) for p in metadata])
    return {'parts':metadata,'seat':[5,35 if sky else -32.5,118 if sky else 116],
            'steeringAxis':[.92012,0,-.39163] if sky else [.939064,0,-.343741], 'wheelRadius':.354 if sky else .287,
            'author':source['asset'].get('extras',{})}

def prepare_all():
    data={name:prepare(name,file) for name,file in [('lada','lada_2107.glb'),('skyline','toon_japan__nissan_skyline_r34.glb')]}
    (ROOT/'Content/Rules/vehicle_assets.json').write_text(json.dumps(data,ensure_ascii=False,indent=2)+'\n')

def ensure_prepared():
    # git pull can change the splitter without changing the source meshes.
    # The tracked catalogue is read-only during a normal Play.command launch.
    vehicles=ROOT/'Resources/Vehicles'
    stamp=ROOT/'Saved/AlderFleet/skyline-parts.sha256'
    catalogue=json.loads((ROOT/'Content/Rules/vehicle_assets.json').read_text(encoding='utf-8'))
    source='toon_japan__nissan_skyline_r34.glb'
    digest=sha256(Path(__file__).read_bytes()+(vehicles/source).read_bytes()).hexdigest()
    if not (vehicles/'prepared_lada.glb').is_file():prepare('lada','lada_2107.glb')
    if not (vehicles/'prepared_skyline.glb').is_file() or not stamp.is_file() or stamp.read_text()!=digest:
        current=prepare('skyline',source)
        if current['parts']!=catalogue['skyline']['parts']:
            raise ValueError('Skyline rig disagrees with vehicle_assets.json')
        stamp.parent.mkdir(exist_ok=True,parents=True)
        stamp.write_text(digest)

if __name__=='__main__':
    if sys.argv[1:]==['--ensure']:
        ensure_prepared();sys.exit(0)
    if len(sys.argv)==1:
        prepare_all();sys.exit(0)
    doc,binary=read(Path(sys.argv[1]))
    print('ASSET',json.dumps(doc.get('asset',{}),ensure_ascii=False))
    for n in nodes(doc):
        print(n['node'],n['mesh'],n['name'], 'bounds', [round(v,3) for v in n['lo']], [round(v,3) for v in n['hi']])
