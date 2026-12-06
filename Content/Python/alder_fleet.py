"""Import prepared separate vehicle parts with one shared material/texture set per model."""
import json
from pathlib import Path
import unreal

def prepare():
    root=Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()))
    data=json.loads((root/'Content/Rules/vehicle_assets.json').read_text())
    lib=unreal.EditorAssetLibrary
    for model,info in data.items():
        dest='/Game/Alder/Vehicles/'+model
        if all(lib.does_asset_exist(dest+'/'+part['mesh']) for part in info['parts']):continue
        pipeline=unreal.InterchangeGenericAssetsPipeline()
        pipeline.mesh_pipeline.set_editor_property('combine_static_meshes_behavior',unreal.InterchangeCombineStaticMeshesBehavior.DO_NOT_COMBINE)
        options=unreal.InterchangePipelineStackOverride();options.add_pipeline(pipeline);options.add_pipeline(unreal.InterchangeGLTFPipeline())
        task=unreal.AssetImportTask();task.filename=str(root/'Resources/Vehicles'/('prepared_'+model+'.glb'))
        task.destination_path=dest;task.automated=True;task.save=True;task.options=options
        unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
        for part in info['parts']:
            mesh=lib.load_asset(dest+'/'+part['mesh'])
            if not isinstance(mesh,unreal.StaticMesh):raise RuntimeError('Missing imported part '+part['mesh'])
            unreal.log('FLEET '+part['mesh']+' '+str(mesh.get_bounding_box()))
        lib.save_directory(dest,only_if_is_dirty=False,recursive=True)
