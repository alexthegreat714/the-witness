"""Generate a fresh play map. Leave a previously saved level alone."""
from pathlib import Path
import sys,unreal as u
tools=Path(__file__).resolve().parent
sys.path.insert(0,str(tools))
if u.EditorAssetLibrary.does_asset_exist('/Game/Galilee/Lakeside'):
    raise RuntimeError('Lakeside already exists.')
import galilee_materials as materials
if not u.EditorAssetLibrary.does_asset_exist('/Game/Galilee/Surfaces/M_Ground'):
    materials.run()
else:
    materials.surface('Water','Lake')
import galilee_build
galilee_build.run()
