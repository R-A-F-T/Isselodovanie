"""Small light probe for the low-contrast look. No scene capture or external art."""
import math
from pathlib import Path

FOLDER = '/Game/Alder/Surfaces'
NAME = 'T_Alder_Overcast1'


def dome():
    """Radiance RGBE latitude/longitude probe, constant over each parallel."""
    data = bytearray(b'#?RADIANCE\nFORMAT=32-bit_rle_rgbe\n\n-Y 128 +X 256\n')
    for row in range(128):
        up = math.cos((row + .5) * math.pi / 128)
        horizon = (.83, .81, .80)
        pole = (.86, .94, 1.0) if up > 0 else (.56, .55, .59)
        rgb = [a + abs(up) * (b - a) for a, b in zip(horizon, pole)]
        exponent = math.frexp(max(rgb))[1]
        channels = [int(math.ldexp(v, 8 - exponent)) for v in rgb] + [128 + exponent]
        data.extend((2, 2, 1, 0))
        for value in channels:
            for count in (96, 96, 64):
                data.extend((128 + count, value))
    return bytes(data)


def prepare():
    import unreal as ue
    lib = ue.EditorAssetLibrary
    asset = FOLDER + '/' + NAME
    if lib.does_asset_exist(asset):
        return
    lib.make_directory(FOLDER)
    folder = Path(ue.Paths.convert_relative_path_to_full(ue.Paths.project_saved_dir())) / 'Alder'
    folder.mkdir(parents=True, exist_ok=True)
    file = folder / (NAME + '.hdr')
    file.write_bytes(dome())
    task = ue.AssetImportTask()
    for key, value in (('automated', True), ('save', True), ('filename', str(file)),
                       ('destination_path', FOLDER), ('destination_name', NAME)):
        task.set_editor_property(key, value)
    ue.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    if not lib.does_asset_exist(asset) or not isinstance(lib.load_asset(asset), ue.TextureCube):
        ue.log_warning('Sky probe import unavailable. Using captured skylight.')
