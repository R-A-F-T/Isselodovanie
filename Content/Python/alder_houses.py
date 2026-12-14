"""One-time import of the two compact CC BY house meshes shipped with the project."""
from pathlib import Path
import unreal


def import_building(name):
    folder = '/Game/Alder/Houses/' + name
    asset_name = 'SM_' + name
    path = folder + '/' + asset_name
    library = unreal.EditorAssetLibrary
    if library.does_asset_exist(path):
        return
    project = Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()))
    source = project / 'Resources' / 'Houses' / (name + '.glb')
    if not source.is_file():
        raise FileNotFoundError(source)
    model = unreal.InterchangeGenericAssetsPipeline()
    model.set_editor_property('asset_name', asset_name)
    model.mesh_pipeline.set_editor_property('combine_static_meshes_behavior',
                                            unreal.InterchangeCombineStaticMeshesBehavior.ALL)
    options = unreal.InterchangePipelineStackOverride()
    options.add_pipeline(model)
    options.add_pipeline(unreal.InterchangeGLTFPipeline())
    task = unreal.AssetImportTask()
    task.filename = str(source)
    task.destination_path = folder
    task.destination_name = asset_name
    task.automated = True
    task.save = True
    task.options = options
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    if not isinstance(library.load_asset(path), unreal.StaticMesh):
        raise RuntimeError(f'{path} missing after importing {source}: {task.imported_object_paths}')
    library.save_directory(folder, only_if_is_dirty=False, recursive=True)


def prepare():
    for name in ('Quarter', 'Izba'):
        try:
            import_building(name)
        except Exception as error:
            unreal.log_warning(f'Using procedural {name} houses ({error})')
