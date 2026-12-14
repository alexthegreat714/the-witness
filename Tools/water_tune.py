"""Update only the independent water materials after the first bake."""
from pathlib import Path
import sys, unreal as u
sys.path.insert(0,str(Path(__file__).resolve().parent))
import lake_surface
assert u.EditorAssetLibrary.does_asset_exist('/Game/FirstCatch/Kinneret')
import galilee_build as b
assert b.level.load_level('/Game/FirstCatch/Kinneret')
lake_surface.create('/Game/FirstCatch/Water')
lake_surface.underwater()
assert b.level.save_current_level()
u.log('GALILEE OK water adjusted')
