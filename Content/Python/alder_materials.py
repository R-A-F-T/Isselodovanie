"""Imports the locally authored tactile surface maps; run inside the UE editor."""
from pathlib import Path
import unreal as u

ROOT = '/Game/Alder/Surfaces'
SURFACES = ('Asphalt','Meadow','Stone', 'Soil', 'Bark', 'Timber', 'Steel', 'Leaf',
            'Water', 'Ice', 'Canvas', 'Glass', 'Foam')
# These surfaces also appear on the two baked meshes. Their shader permutations
# must be saved before cook because the meshes and their overrides are placed at runtime.
LANDMARK_SURFACES = {'Stone', 'Timber', 'Steel', 'Water', 'Foam', 'Glass', 'Canvas'}

def build_vapour():
    """Small unlit vertex-colour shader shared by smoke, steam and glass."""
    lib = u.EditorAssetLibrary
    name = 'M_Alder_Vapour'
    path = ROOT + '/' + name
    graph = u.MaterialEditingLibrary
    if lib.does_asset_exist(path):
        material = lib.load_asset(path)
        if lib.get_metadata_tag(material, 'AlderVapourVersion') == '1':
            return
        graph.delete_all_material_expressions(material)
    else:
        lib.make_directory(ROOT)
        material = u.AssetToolsHelpers.get_asset_tools().create_asset(
            name, ROOT, u.Material, u.MaterialFactoryNew())
    material.set_editor_property('blend_mode', u.BlendMode.BLEND_TRANSLUCENT)
    material.set_editor_property('shading_model', u.MaterialShadingModel.MSM_UNLIT)

    def node(kind, x, y):
        return graph.create_material_expression(material, kind, x, y)

    def link(a, output, b, slot):
        if not graph.connect_material_expressions(a, output, b, slot):
            raise RuntimeError('Cannot connect vapour shader at ' + slot)

    colour = node(u.MaterialExpressionVertexColor, -1050, 0)
    tint = node(u.MaterialExpressionVectorParameter, -1050, -180)
    tint.set_editor_property('parameter_name', 'Color')
    tint.set_editor_property('default_value', u.LinearColor(1, 1, 1, 1))
    mix = node(u.MaterialExpressionMultiply, -520, -100)
    link(colour, '', mix, 'A')
    link(tint, '', mix, 'B')
    density = node(u.MaterialExpressionScalarParameter, -1050, 245)
    density.set_editor_property('parameter_name', 'Opacity')
    density.set_editor_property('default_value', .18)
    opacity = node(u.MaterialExpressionMultiply, -680, 240)
    link(colour, 'A', opacity, 'A')
    link(density, '', opacity, 'B')
    rim = node(u.MaterialExpressionFresnel, -1040, 475)
    rim.set_editor_property('exponent', 1.0)
    soft = node(u.MaterialExpressionOneMinus, -690, 475)
    link(rim, '', soft, '')
    final = node(u.MaterialExpressionMultiply, -355, 310)
    link(opacity, '', final, 'A')
    link(soft, '', final, 'B')
    for expr, prop in ((mix, u.MaterialProperty.MP_EMISSIVE_COLOR),
                       (final, u.MaterialProperty.MP_OPACITY)):
        if not graph.connect_material_property(expr, '', prop):
            raise RuntimeError('Cannot link vapour shader output')
    graph.recompile_material(material)
    lib.set_metadata_tag(material, 'AlderVapourVersion', '1')
    if not lib.save_loaded_asset(material, False):
        raise RuntimeError('Cannot save vapour material')


def build_television():
    """Unlit video surface. The actual texture lives on each local listener."""
    lib = u.EditorAssetLibrary
    name = 'M_Alder_Television'
    path = ROOT + '/' + name
    graph = u.MaterialEditingLibrary
    if lib.does_asset_exist(path):
        material = lib.load_asset(path)
        if lib.get_metadata_tag(material, 'AlderTVVersion') == '1':
            return
        graph.delete_all_material_expressions(material)
    else:
        lib.make_directory(ROOT)
        material = u.AssetToolsHelpers.get_asset_tools().create_asset(
            name, ROOT, u.Material, u.MaterialFactoryNew())
    material.set_editor_property('shading_model', u.MaterialShadingModel.MSM_UNLIT)
    sample = graph.create_material_expression(
        material, u.MaterialExpressionTextureSampleParameter2D, -440, 0)
    sample.set_editor_property('texture', u.load_asset('/Engine/EngineResources/DefaultTexture.DefaultTexture'))
    sample.set_editor_property('parameter_name', 'Programme')
    sample.set_editor_property('sampler_type', u.MaterialSamplerType.SAMPLERTYPE_COLOR)
    if not graph.connect_material_property(sample, 'RGB', u.MaterialProperty.MP_EMISSIVE_COLOR):
        if not graph.connect_material_property(sample, '', u.MaterialProperty.MP_EMISSIVE_COLOR):
            raise RuntimeError('Cannot connect local video texture')
    graph.recompile_material(material)
    lib.set_metadata_tag(material, 'AlderTVVersion', '1')
    if not lib.save_loaded_asset(material, False):
        raise RuntimeError('Cannot save TV material')


def build():
    try:
        import alder_carpaint
        alder_carpaint.build()
    except Exception as error:
        u.log_warning('Vehicle enamel unavailable: ' + str(error))

    try:
        build_television()
    except Exception as error:
        u.log_warning('Local TV will use a test card — ' + str(error))

    try:
        build_vapour()
    except Exception as error:  # UE reflection can also throw a base Python Exception.
        # Foliage and road materials remain usable on older editor toolchains.
        u.log_warning('Vapour disabled: ' + str(error))
    lib=u.EditorAssetLibrary
    revision='4'
    def complete(path):
        if not lib.does_asset_exist(path): return False
        return lib.get_metadata_tag(lib.load_asset(path),'AlderSurfaceVersion') == revision
    if all(complete(ROOT+'/M_Alder_'+name) for name in SURFACES): return
    folder = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())) / 'Resources' / 'Surface'
    district = folder.parent.parent/'Intermediate'/'UralMaps4'
    if any(not (district/(name+'_'+role+'.png')).is_file() for name in ('Asphalt','Meadow') for role in ('Normal','Surface')):
        import runpy,sys
        previous=sys.argv
        try:
            sys.argv=['create_surfaces.py','--district']
            runpy.run_path(str(folder.parent.parent/'Tools/create_surfaces.py'))
        finally:sys.argv=previous
    u.EditorAssetLibrary.make_directory(ROOT)
    assets = u.AssetToolsHelpers.get_asset_tools()
    tasks=[]
    for surface in SURFACES:
        for role in ('Surface', 'Normal'):
            name=surface+'_'+role
            if u.EditorAssetLibrary.does_asset_exist(ROOT+'/'+name):
                continue
            source = district if surface in ('Asphalt','Meadow') else folder
            task=u.AssetImportTask()
            for key, value in [('filename', str(source/(name+'.png'))), ('destination_path', ROOT),
                               ('destination_name', name), ('automated', True), ('save', True)]:
                task.set_editor_property(key, value)
            tasks.append(task)
    if tasks: assets.import_asset_tasks(tasks)

    graph=u.MaterialEditingLibrary
    for surface in SURFACES:
        asset='M_Alder_'+surface
        if complete(ROOT+'/'+asset): continue
        data=u.load_asset(ROOT+'/'+surface+'_Surface')
        normal=u.load_asset(ROOT+'/'+surface+'_Normal')
        if not data or not normal: raise RuntimeError('Missing source maps for '+surface)
        for texture, compression in [(data,u.TextureCompressionSettings.TC_MASKS),
                                     (normal,u.TextureCompressionSettings.TC_NORMALMAP)]:
            texture.set_editor_property('srgb',False)
            texture.set_editor_property('compression_settings',compression)
            u.EditorAssetLibrary.save_loaded_asset(texture)
        if lib.does_asset_exist(ROOT+'/'+asset):
            mat=lib.load_asset(ROOT+'/'+asset)
            graph.delete_all_material_expressions(mat)
        else:
            mat=assets.create_asset(asset, ROOT, u.Material, u.MaterialFactoryNew())
        mat.set_editor_property('two_sided',surface in ('Leaf','Glass','Foam','Canvas','Water','Ice'))
        def node(kind, x, y):
            return graph.create_material_expression(mat,kind,x,y)
        def link(a,output,b,input_name):
            if not graph.connect_material_expressions(a,output,b,input_name):
                raise RuntimeError('Material link failed: '+surface+' '+input_name)
        def scalar(name, value, x, y):
            s=node(u.MaterialExpressionScalarParameter,x,y)
            s.set_editor_property('parameter_name',name)
            s.set_editor_property('default_value',value)
            return s
        def rgb(kind, value, x, y):
            v=node(kind,x,y)
            prop='default_value' if kind==u.MaterialExpressionVectorParameter else 'constant'
            v.set_editor_property(prop,u.LinearColor(*value))
            return v
        tex=node(u.MaterialExpressionTextureSample,-1120,230);tex.set_editor_property('texture',data)
        tex.set_editor_property('sampler_type',u.MaterialSamplerType.SAMPLERTYPE_MASKS)
        bump=node(u.MaterialExpressionTextureSample,-1120,520);bump.set_editor_property('texture',normal)
        bump.set_editor_property('sampler_type',u.MaterialSamplerType.SAMPLERTYPE_NORMAL)
        if surface in ('Water','Foam'):
            pan=node(u.MaterialExpressionPanner,-1400,220)
            pan.set_editor_property('speed_x',.027);pan.set_editor_property('speed_y',-.016)
            link(pan,'',tex,'');link(pan,'',bump,'')
        colour=node(u.MaterialExpressionVertexColor,-1130,-360)
        tint=rgb(u.MaterialExpressionVectorParameter,(1,1,1,1),-1130,-170)
        tint.set_editor_property('parameter_name','Color')
        tintMix=node(u.MaterialExpressionMultiply,-850,-270)
        link(colour,'',tintMix,'A');link(tint,'',tintMix,'B')
        grain=node(u.MaterialExpressionMultiply,-620,-250)
        link(tintMix,'',grain,'A');link(tex,'R',grain,'B')
        if surface in ('Meadow','Asphalt','Soil','Stone'):
            # Offset the base tiling at landscape scale. Lift the dry and gravel
            # flecks out of the flat vertex colour with a second low-frequency mask.
            low=node(u.MaterialExpressionTextureSample,-1690,-1070)
            low.set_editor_property('texture',data)
            low.set_editor_property('sampler_type',u.MaterialSamplerType.SAMPLERTYPE_MASKS)
            uv=node(u.MaterialExpressionTextureCoordinate,-1970,-1060)
            scaled_uv=node(u.MaterialExpressionMultiply,-1810,-1210)
            link(uv,'',scaled_uv,'A')
            link(scalar('PatchScale',.067,-2050,-1250),'',scaled_uv,'B')
            link(scaled_uv,'',low,'')
            range_mask=node(u.MaterialExpressionMultiply,-1420,-1040)
            link(low,'B',range_mask,'A')
            link(scalar('PatchGain',1.72,-1670,-880),'',range_mask,'B')
            tone=rgb(u.MaterialExpressionConstant3Vector,
                (1.45,.95,.53,1) if surface=='Meadow' else (1.09,1.02,.92,1),-1270,-760)
            warm=node(u.MaterialExpressionMultiply,-935,-840)
            link(grain,'',warm,'A');link(tone,'',warm,'B')
            final=node(u.MaterialExpressionLinearInterpolate,-460,-845)
            link(grain,'',final,'A');link(warm,'',final,'B');link(range_mask,'',final,'Alpha')
            grain=final
        if surface=='Leaf':
            position=node(u.MaterialExpressionWorldPosition,-2280,1130)
            direction=rgb(u.MaterialExpressionConstant3Vector,(.0007,.0013,.00029,1),-2280,1340)
            dot=node(u.MaterialExpressionDotProduct,-1980,1160)
            link(position,'',dot,'A');link(direction,'',dot,'B')
            now=node(u.MaterialExpressionTime,-2220,1510)
            speed=node(u.MaterialExpressionMultiply,-1890,1520)
            link(now,'',speed,'A');link(scalar('WindSpeed',.22,-2130,1730),'',speed,'B')
            phase=node(u.MaterialExpressionAdd,-1640,1250)
            link(dot,'',phase,'A');link(speed,'',phase,'B')
            wave=node(u.MaterialExpressionSine,-1400,1310);link(phase,'',wave,'')
            amp=node(u.MaterialExpressionMultiply,-1160,1330)
            link(wave,'',amp,'A');link(scalar('Wind',0,-1390,1540),'',amp,'B')
            sway=node(u.MaterialExpressionMultiply,-810,1360)
            link(amp,'',sway,'A')
            link(rgb(u.MaterialExpressionConstant3Vector,(.4,1,.04,1),-1090,1580),'',sway,'B')
            if not graph.connect_material_property(sway,'',u.MaterialProperty.MP_WORLD_POSITION_OFFSET):
                raise RuntimeError('Wind material output unavailable')
        snow=scalar('Snow',0,-850,30)
        normalWS=node(u.MaterialExpressionPixelNormalWS,-1120,-650)
        axis=rgb(u.MaterialExpressionConstant3Vector,(0,0,1,1),-1120,-800)
        up=node(u.MaterialExpressionDotProduct,-835,-660);link(normalWS,'',up,'A');link(axis,'',up,'B')
        clamp=node(u.MaterialExpressionSaturate,-600,-650);link(up,'',clamp,'')
        frost=node(u.MaterialExpressionMultiply,-375,-530);link(snow,'',frost,'A');link(clamp,'',frost,'B')
        frostColor=rgb(u.MaterialExpressionConstant3Vector,(.70,.81,.87,1),-350,-305)
        blend=node(u.MaterialExpressionLinearInterpolate,-80,-280);link(grain,'',blend,'A');link(frostColor,'',blend,'B');link(frost,'',blend,'Alpha')
        gloss=scalar('RoughScale',1,-640,230)
        rough=node(u.MaterialExpressionMultiply,-380,230);link(gloss,'',rough,'A');link(tex,'G',rough,'B')
        metal=scalar('Metallic',.73 if surface=='Steel' else .08 if surface in ('Ice','Water') else 0,-380,440)
        for expr, prop in [(blend, u.MaterialProperty.MP_BASE_COLOR), (rough, u.MaterialProperty.MP_ROUGHNESS),
                           (metal, u.MaterialProperty.MP_METALLIC), (bump, u.MaterialProperty.MP_NORMAL)]:
            if not graph.connect_material_property(expr,'',prop):
                raise RuntimeError('Cannot connect '+surface+' output '+str(prop))
        if surface in LANDMARK_SURFACES:
            if hasattr(graph, 'set_base_material_usage'):
                graph.set_base_material_usage(mat, u.MaterialUsage.MATUSAGE_NANITE)
            else:
                graph.set_material_usage(mat, u.MaterialUsage.MATUSAGE_NANITE)
        graph.recompile_material(mat)
        lib.set_metadata_tag(mat,'AlderSurfaceVersion',revision)
        if not lib.save_loaded_asset(mat,False):
            raise RuntimeError('Could not save material '+asset)
