"""Final, repeatable color and prop revision after comparing the first take."""
from pathlib import Path
import sys, unreal as u
sys.path.insert(0,str(Path(__file__).parent.resolve()))
import galilee_build as b,cast_life,village_detail
assert b.level.load_level('/Game/FirstCatch/Kinneret')
cast_life.install()
village_detail.apply()
assert b.level.save_current_level()
u.log('CHECK Seventh pass ready')
