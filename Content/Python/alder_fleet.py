"""Import one GLB per model. The player and traffic reuse the same material set."""
from hashlib import sha256
import json
from pathlib import Path
import unreal


def _import_model(root, model, info, prefix):
    dest = '/Game/Alder/Vehicles/' + model
    parts = info['parts'] + info.get('traffic', [])
    lib = unreal.EditorAssetLibrary
    complete = all(lib.does_asset_exist(dest + '/' + part['mesh']) for part in parts)
    update = prefix == 'ready_' or model == 'skyline'
    if complete and not update:
        return
    filename = root / 'Resources/Vehicles' / (prefix + model + '.glb')
    if not filename.is_file():
        raise FileNotFoundError(filename)
    if update:
        # Keep prepared meshes up to date after git pull, including changes
        # that preserve all asset names. The cache is local to this checkout.
        stamp = root / 'Saved/AlderFleet' / (model + '.sha256')
        digest = sha256(filename.read_bytes()).hexdigest()
        if complete and stamp.is_file() and stamp.read_text(encoding='ascii') == digest:
            return
    pipeline = unreal.InterchangeGenericAssetsPipeline()
    pipeline.mesh_pipeline.set_editor_property('combine_static_meshes_behavior',
        unreal.InterchangeCombineStaticMeshesBehavior.DO_NOT_COMBINE)
    options = unreal.InterchangePipelineStackOverride()
    options.add_pipeline(pipeline)
    options.add_pipeline(unreal.InterchangeGLTFPipeline())
    task = unreal.AssetImportTask()
    task.filename = str(filename)
    task.destination_path = dest
    task.automated = True
    task.replace_existing = update
    task.save = True
    task.options = options
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    for part in parts:
        mesh = lib.load_asset(dest + '/' + part['mesh'])
        if not isinstance(mesh, unreal.StaticMesh):
            raise RuntimeError('Missing imported part ' + part['mesh'])
    lib.save_directory(dest, only_if_is_dirty=False, recursive=True)
    if update:
        stamp.parent.mkdir(parents=True, exist_ok=True)
        stamp.write_text(digest, encoding='ascii')
    unreal.log(f'FLEET {model} | {len(parts)} meshes')


def prepare():
    root = Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()))
    rules = root / 'Content/Rules'
    # Existing user-supplied assets keep their original, mandatory import path.
    for model, info in json.loads((rules / 'vehicle_assets.json').read_text(encoding='utf-8')).items():
        _import_model(root, model, info, 'prepared_')
    catalogue = rules / 'showroom_assets.json'
    if not catalogue.exists():
        return
    try:
        extra = json.loads(catalogue.read_text(encoding='utf-8'))
    except (OSError, ValueError) as exc:
        unreal.log_warning(f'FLEET | could not read showroom catalogue ({exc})')
        return
    for model, info in extra.items():
        try:
            _import_model(root, model, info, 'ready_')
        except Exception as exc:
            # One failed optional import must not block launch or the remaining cars.
            unreal.log_warning(f'FLEET {model} | using built-in coachwork ({exc})')
