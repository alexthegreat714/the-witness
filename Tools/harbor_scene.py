"""Create the Harbor map in a copy of the project that contains Lakeside."""
import sys,unreal as u
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
assert u.EditorAssetLibrary.does_asset_exist('/Game/Galilee/Lakeside')
if u.EditorAssetLibrary.does_asset_exist('/Game/Harbor/MarketDay'):
    raise RuntimeError('MarketDay already exists')
import harbor_materials
harbor_materials.run()
import harbor_level
harbor_level.main()
