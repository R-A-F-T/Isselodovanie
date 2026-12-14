"""Create persistent Unreal assets from the artwork shipped with the source project."""
from pathlib import Path
import unreal

MATERIALS = ('Meadow','Asphalt','Stone','Soil','Bark','Timber','Steel','Leaf','Water','Ice','Canvas','Glass','Foam')
ASSET_DIR = '/Game/Alder'
COVER = ASSET_DIR+'/MenuKey'
AUDIO = {'S_V8Engine':'V8Engine.mp3','S_TennisHit':'TennisHit.mp3'}

def prepare():
    lib = unreal.EditorAssetLibrary
    lib.make_directory(ASSET_DIR)
    if not lib.does_asset_exist(COVER):
        project = Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()))
        task = unreal.AssetImportTask()
        task.set_editor_property('filename',str(project/'Resources'/'MenuKey.png'))
        task.set_editor_property('destination_path',ASSET_DIR)
        task.set_editor_property('destination_name','MenuKey')
        task.set_editor_property('automated',True)
        task.set_editor_property('save',True)
        unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
        tex = lib.load_asset(COVER)
        if not tex:
            raise RuntimeError('Не удалось импортировать Resources/MenuKey.png')
        tex.set_editor_property('lod_group',unreal.TextureGroup.TEXTUREGROUP_UI)
        tex.set_editor_property('never_stream',True)
        lib.save_loaded_asset(tex,False)
    lib.make_directory(ASSET_DIR+'/Audio')
    project = Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()))
    for asset_name,filename in AUDIO.items():
        asset_path=ASSET_DIR+'/Audio/'+asset_name
        if lib.does_asset_exist(asset_path):
            continue
        task=unreal.AssetImportTask()
        task.set_editor_property('filename',str(project/'Resources'/'Audio'/filename))
        task.set_editor_property('destination_path',ASSET_DIR+'/Audio')
        task.set_editor_property('destination_name',asset_name)
        task.set_editor_property('automated',True)
        task.set_editor_property('save',True)
        unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
        if not lib.does_asset_exist(asset_path):
            raise RuntimeError('Не удалось импортировать звук '+filename)
    import alder_materials
    alder_materials.build()
    try:
        import alder_daylight
        alder_daylight.prepare()
    except Exception as exc:
        unreal.log_warning("Using captured skylight (" + str(exc) + ")")
    import alder_vehicle
    alder_vehicle.prepare()
    import alder_fleet
    alder_fleet.prepare()
    import alder_houses
    alder_houses.prepare()
    missing=[name for name in MATERIALS if not lib.does_asset_exist(ASSET_DIR+'/Surfaces/M_Alder_'+name)]
    if missing:
        raise RuntimeError('Отсутствуют материалы: '+', '.join(missing))
    landmarks = ['/Game/Alder/Landmarks/SM_'+name for name in ('Trestle','Headworks')]
    if not all(lib.does_asset_exist(path) for path in landmarks):
        try:
            built = unreal.AlderLandmarkBaker.bake_landmarks()
        except RuntimeError as error:
            unreal.log_warning(str(error))
            built = False
        if not built or not all(lib.does_asset_exist(path) for path in landmarks):
            unreal.log_warning('Один из статических мешей не запёкся. Игра построит его из тех же вершин при запуске.')

def prepare_for_launch():
    prepare()
    project = Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()))
    marker = project/'Saved'/'AlderAssets.ready'
    marker.parent.mkdir(parents=True,exist_ok=True)
    marker.write_text('OK',encoding='utf-8')
