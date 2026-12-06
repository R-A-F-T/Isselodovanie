"""Import the user's licensed Sketchfab Lada, preserving its interior and materials."""
from pathlib import Path
import unreal

DEST = '/Game/Alder/Vehicles/Lada2107'
ASSET = DEST + '/SM_Lada2107'

def import_part(filename, name, force=False):
    lib = unreal.EditorAssetLibrary
    asset_path = DEST + '/' + name
    if force or not lib.does_asset_exist(asset_path):
        project = Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()))
        source = project / 'Resources/Vehicles' / filename
        if not source.is_file():
            raise RuntimeError('Missing licensed Lada GLB: ' + str(source))
        pipeline = unreal.InterchangeGenericAssetsPipeline()
        pipeline.set_editor_property('asset_name', name)
        pipeline.mesh_pipeline.set_editor_property('combine_static_meshes_behavior', unreal.InterchangeCombineStaticMeshesBehavior.ALL)
        options = unreal.InterchangePipelineStackOverride()
        options.add_pipeline(pipeline)
        options.add_pipeline(unreal.InterchangeGLTFPipeline())
        task = unreal.AssetImportTask()
        task.filename = str(source)
        task.destination_path = DEST
        task.destination_name = name
        task.replace_existing = force
        task.automated = True
        task.save = True
        task.options = options
        unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
        unreal.log('LADA imported: ' + str(task.imported_object_paths))
    mesh = lib.load_asset(asset_path)
    if not isinstance(mesh, unreal.StaticMesh):
        raise RuntimeError('Lada StaticMesh was not created at ' + asset_path)
    bounds = mesh.get_bounding_box()
    unreal.log('LADA ' + name + ' bounds min=' + str(bounds.min) + ' max=' + str(bounds.max))
    unreal.log('LADA materials=' + str(len(mesh.static_materials)))
    lib.save_directory(DEST, only_if_is_dirty=False, recursive=True)

def prepare():
    import_part('lada_body.glb', 'SM_LadaBody')
    import_part('lada_steering.glb', 'SM_LadaSteering')
