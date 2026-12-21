"""Rebuild the four water interface materials. No level changes."""
from pathlib import Path
import shutil,sys
tools=Path(__file__).resolve().parent
sys.path.insert(0,str(tools))
import unreal as u
import galilee_materials as materials
import lake_surface
base=tools.parent/'Unreal'
materials.folder='/Game/FirstCatch/Water'
for name in ('Shore','Rock','Botanical','Lake'):
    rel=Path('FirstCatch/Water/Surfaces')/('M_'+name+'.uasset')
    f=base/'Content'/rel
    old=base/'Saved/Reconstruction/Originals'/rel
    old.parent.mkdir(exist_ok=True,parents=True)
    if not old.exists():shutil.copy2(f,old)
    assert f.exists()
    materials.surface(name,None,lake_surface.shader)
    data=f.read_bytes()
    assert b'LakeTime' in data and (b'SunWater' in data if name!='Lake' else b'Wave gradients' in data)
    u.log('CHECK saved '+name)
