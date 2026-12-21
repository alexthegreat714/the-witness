"""Update skinning data and resident material slots without loading a map."""
import sys
from pathlib import Path
import unreal as u
sys.path.insert(0,str(Path(__file__).resolve().parent))
import street_binding as street, people_finish as look, galilee_materials as m, footfall_materials as walk
import garment_install
import resident_groom_install
resident_groom_install.install(hands=True,indices=street.STYLES)
m.src=look.source
m.folder=look.folder
for key in (*look.skin,'Cloth'):
    m.surface(key,None,look.shader)
    assert m.lib.does_asset_exist(m.folder+'/Surfaces/M_'+key)
walk.install()
u.log("CHECK MPFB arm weights, Control Rig pose inputs, tunic panels installed")
