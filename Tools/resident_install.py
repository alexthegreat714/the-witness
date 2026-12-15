"""Refresh only the three resident material sets used by the Kinneret runtime."""
import sys
from pathlib import Path
import unreal as u
sys.path.insert(0,str(Path(__file__).resolve().parent))
import galilee_materials as m, people_finish as look, face_install as face, footfall_materials as walk
m.src=look.source
for folder,shader in [(look.folder,look.shader),(face.dest,face.shader)]:
    m.folder=folder
    for key in (*look.skin,'Iris','Brow','Cloth','Skin'):
        m.surface(key,None,shader)
        assert m.lib.does_asset_exist(m.folder+'/Surfaces/M_'+key)
walk.install()
u.log('CHECK Installed 20 resident, portrait and footfall materials')
