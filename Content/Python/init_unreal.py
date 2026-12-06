# The first editor launch imports the project's paintings and PBR maps. Cooked games load .uassets.
import unreal
launch = unreal.SystemLibrary.get_command_line().lower()
if '-run=' not in launch and '-game' not in launch.split():
    import alder_assets
    alder_assets.prepare()
