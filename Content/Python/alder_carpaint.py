"""Body-local grime, rain runnels and wash foam for static and generated cars."""
import math
import random
import struct
import zlib
from pathlib import Path

ROOT = '/Game/Alder/Surfaces'
VERSION = '7'


def mask(filename):
    """Packed linear RGB. Dirt threshold, colour variation and rivulets."""
    w, h = 512, 256
    rng = random.Random(7474)
    layers = []
    for n in (8, 16, 32, 64, 128):
        layers.append((n, [rng.random() for _ in range(n*n)]))

    def noise(layer, x, y):
        n, samples = layers[layer]
        x, y = x*n, y*n
        i, j = int(x), int(y)
        u, v = x-i, y-j
        u, v = u*u*(3-2*u), v*v*(3-2*v)
        a, b = j % n*n, (j+1) % n*n
        l, r = i % n, (i+1) % n
        return ((1-u)*samples[a+l]+u*samples[a+r])*(1-v)+((1-u)*samples[b+l]+u*samples[b+r])*v

    flow = [0]*(w*h)
    for _ in range(460):
        start, x = rng.randrange(h), rng.random()*w
        angle, length = rng.random()*6, rng.randrange(3, 83)
        for k in range(length):
            u = x+math.sin(k*.078+angle)*.85
            d = int(u)
            alpha = (1-k/length)**2
            for i, weight in ((d, 1-u+d), (d+1, u-d)):
                j = ((start+k) % h)*w+i % w
                flow[j] = max(flow[j], weight*alpha)
    data = bytearray()

    def byte(a):
        return min(255, max(0, round(a*255)))

    for row in range(h):
        data.append(0)
        for col in range(w):
            x, y = col/w, row/h
            fan = max(math.exp(-((x-q)*6.8)**2) for q in (.21, .81))
            t = y+noise(0, x, y)*.12
            spread = noise(1, x+t*.065, t*.6)*.18+noise(2, x+t*.12, t)*.17
            flecks = noise(4, x, y)*.16+rng.random()**5*.23
            depth = y*1.14+.43-fan*.25-spread-flecks
            colour = .29+noise(3, x+y*.17, y)*.43+rng.random()*.23
            data.extend((byte(depth), byte(colour), byte(flow[row*w+col])))

    def chunk(key, value):
        return struct.pack('>I', len(value))+key+value+struct.pack('>I', zlib.crc32(key+value))
    filename.write_bytes(b'\x89PNG\r\n\x1a\n'+chunk(b'IHDR', struct.pack('>IIBBBBB', w, h, 8, 2, 0, 0, 0))
                         +chunk(b'IDAT', zlib.compress(data))+chunk(b'IEND', b''))


# P is the engine world position relative to the chassis in centimetres.
# Project from the sides or the ends. Cab trim is protected by the envelope.
MASK_SHADER = """
float x=dot(P.xyz,Ahead.xyz)*0.01;
float y=dot(P.xyz,RightAxis.xyz)*0.01;
float z=dot(P.xyz,cross(Ahead.xyz,RightAxis.xyz))*0.01;
float cap=smoothstep(Size.x-.26, Size.x-.07, abs(x));
float side=smoothstep(Size.y-.145, Size.y-.055, abs(y));
float edge=max(cap,side)*smoothstep(.07,.22,z);
float2 uv=float2(lerp(.5-x/max(.5,2.05*Size.x),.5+y/max(.5,2.05*Size.y),cap),saturate((z-.14)/max(.4,Size.z))*.995);
float3 m=Texture2DSample(Atlas,AtlasSampler,uv).rgb;
float drip=Texture2DSample(Atlas,AtlasSampler,float2(uv.x,uv.y+Flow)).b;
float dirt=saturate((Grime*.84-m.r)*9.0)*saturate(Grime*14.0);
float pearl=saturate((m.g-.48)*2.8+drip*1.8);
float foam=FoamLevel*saturate(pearl+.32);
float water=drip*Wetness*.66;
float3 earth=lerp(float3(.061,.039,.022),float3(.28,.18,.097),m.g)*(1.0-Wetness*.48);
float3 layer=lerp(lerp(earth,float3(.53,.61,.62),saturate(1.0-dirt+water)),float3(.82,.88,.92),foam);
float strength=saturate(dirt+water+foam)*edge;
// Mask off the plate, lights, glass and interior. Worn enamel exposes
// steel along wheel arches and sills, then accepts dirt on top.
float shell=side*(1.-smoothstep(.85,1.02,z/max(.1,Size.z))) * smoothstep(.27,.38,z);
float hood=smoothstep(.57,.74,abs(x)/max(.4,Size.x)) * smoothstep(.80,.98,z/max(.1,Size.z));
float surface=saturate(max(shell,hood));
float3 chips=Texture2DSample(Atlas,AtlasSampler,uv*float2(2.4,1.3)).rgb;
float rim=1.-smoothstep(.35,.8,z);
float flakes=smoothstep(.34,.62,1.-m.r*1.12+chips.g*.18+rim*.09);
float rusted=saturate(Corrosion*flakes*shell);
float finish=saturate(max(surface*Coat,rusted));
float3 oxide=lerp(float3(.142,.046,.017),float3(.39,.17,.045),chips.g);
float3 enamel=lerp(Lacquer.rgb*(.82+.24*m.g),oxide,rusted);
float opacity=strength+finish*(1.-strength);
layer=lerp(enamel,layer,strength/max(.0001,opacity));
strength=opacity;
"""


def build():
    import unreal as u
    lib = u.EditorAssetLibrary
    graph = u.MaterialEditingLibrary
    lib.make_directory(ROOT)
    assets = u.AssetToolsHelpers.get_asset_tools()
    atlas_name = 'T_Alder_Mud_'+VERSION
    atlas_path = ROOT+'/'+atlas_name
    if not lib.does_asset_exist(atlas_path):
        target = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_saved_dir()))
        target.mkdir(parents=True, exist_ok=True)
        path = target/(atlas_name+'.png')
        mask(path)
        task = u.AssetImportTask()
        task.filename, task.destination_path, task.destination_name = str(path), ROOT, atlas_name
        task.automated = task.save = True
        assets.import_asset_tasks([task])
        image = lib.load_asset(atlas_path)
        image.set_editor_property('srgb', False)
        image.set_editor_property('compression_settings', u.TextureCompressionSettings.TC_MASKS)
        lib.save_loaded_asset(image, False)
    image = lib.load_asset(atlas_path)
    for overlay in (False, True):
        name = 'M_Alder_Mud' if overlay else 'M_Alder_Enamel'
        path = ROOT+'/'+name
        if lib.does_asset_exist(path):
            material = lib.load_asset(path)
            if lib.get_metadata_tag(material, 'AlderMudVersion') == VERSION:
                continue
            graph.delete_all_material_expressions(material)
        else:
            material = assets.create_asset(name, ROOT, u.Material, u.MaterialFactoryNew())
        if overlay:
            material.set_editor_property('blend_mode', u.BlendMode.BLEND_TRANSLUCENT)
            material.set_editor_property('translucency_lighting_mode', u.TranslucencyLightingMode.TLM_SURFACE)

        def node(kind, x, y):
            return graph.create_material_expression(material, kind, x, y)

        def link(source, destination, slot):
            if not graph.connect_material_expressions(source, '', destination, slot):
                raise RuntimeError('Car shader input '+slot)

        def param(key, i, rgb=False):
            kind = u.MaterialExpressionVectorParameter if rgb else u.MaterialExpressionScalarParameter
            expr = node(kind, -1300, i*165)
            expr.set_editor_property('parameter_name', key)
            return expr

        pos = node(u.MaterialExpressionSubtract, -990, -270)
        link(node(u.MaterialExpressionWorldPosition, -1300, -435), pos, 'A')
        link(param('BodyOrigin', -1, True), pos, 'B')
        atlas = node(u.MaterialExpressionTextureObject, -990, 1240)
        atlas.set_editor_property('texture', image)
        atlas.set_editor_property('sampler_type', u.MaterialSamplerType.SAMPLERTYPE_MASKS)
        sources = {'P': pos, 'Atlas': atlas}
        for i, key in enumerate(('Ahead', 'RightAxis', 'Size', 'Grime', 'Wetness', 'Flow', 'FoamLevel')):
            sources[key] = param(key, i, i < 3)
        sources['Lacquer'] = param('Lacquer', 8, True)
        sources['Corrosion'] = param('Corrosion', 9)
        sources['Coat'] = param('Coat', 10)
        if overlay:
            code = 'return float4(layer,strength);'
        else:
            sources['Paint'] = node(u.MaterialExpressionVertexColor, -1000, 1470)
            code = 'return float4(lerp(Paint.rgb,layer,strength),lerp(.29,.83,dirt*edge)-.12*Wetness);'
        expr = node(u.MaterialExpressionCustom, -645, 320)
        expr.set_editor_property('code', MASK_SHADER+code)
        expr.set_editor_property('output_type', u.CustomMaterialOutputType.CMOT_FLOAT4)
        inputs = []
        for key in sources:
            slot = u.CustomInput()
            slot.set_editor_property('input_name', key)
            inputs.append(slot)
        expr.set_editor_property('inputs', inputs)
        for key, source in sources.items():
            link(source, expr, key)
        for rgb in (True, False):
            swizzle = node(u.MaterialExpressionComponentMask, -312, 370 if rgb else 690)
            for channel in 'rgba':
                swizzle.set_editor_property(channel, (channel != 'a') == rgb)
            link(expr, swizzle, '')
            prop = u.MaterialProperty.MP_BASE_COLOR if rgb else (
                u.MaterialProperty.MP_OPACITY if overlay else u.MaterialProperty.MP_ROUGHNESS)
            if not graph.connect_material_property(swizzle, '', prop):
                raise RuntimeError('Car shader output')
        graph.recompile_material(material)
        lib.set_metadata_tag(material, 'AlderMudVersion', VERSION)
        if not lib.save_loaded_asset(material, False):
            raise RuntimeError('Cannot save '+name)
