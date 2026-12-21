"""Install with python -B Tools/run_shore.py street_surface_install.py.

No level edits. Save only the market apron and the six existing materials.
"""
from pathlib import Path
import sys,shutil
tools=Path(__file__).resolve().parent
sys.path.insert(0,str(tools))
import unreal as u
import galilee_materials as m, lane_install as lane, verge_install as verge
import finish_surfaces as finish, street_finishes as street


def install():
    jobs=[(verge.DST,verge.ROOT,'VergeSoil','Verge')]
    jobs.extend((finish.FOLDER,lane.root/'ArtSource/Finish',key,None) for key in street.NEAR)
    jobs.append(('/Game/Galilee',lane.root/'ArtSource','Mud','Mud'))
    backup=lane.saved/'BeforeStreet'
    backup.mkdir(exist_ok=True,parents=True)
    for dst,_,name,_ in jobs:
        path=dst+'/Surfaces/M_'+name
        assert m.lib.does_asset_exist(path),path
        file=lane.root/'Unreal/Content'/(path[6:]+'.uasset')
        if not (backup/file.name).exists():
            shutil.copy2(file,backup/file.name)
    previous=m.folder,m.src,lane.maps
    try:
        m.folder,m.src,lane.maps=lane.folder,lane.source,['ApronRough']
        lane.ensure_maps()
        assert m.lib.does_asset_exist(street.APRONDST)
        for dst,source,name,key in jobs:
            m.folder,m.src=dst,source
            m.surface(name,key,finish.shader)
            # galilee_materials already asserts each connect_material_property.
            # Check persistence on disk, even in an editorless commandlet.
            file=lane.root/'Unreal/Content'/(dst[6:]+'/Surfaces/M_'+name+'.uasset')
            assert (b'ApronRough' if name=='VergeSoil' else b'LimeColor') in file.read_bytes(),name
            u.log('CHECK Capernaum street '+name+' channels bound')
    finally:
        m.folder,m.src,lane.maps=previous
    u.log('CHECK market surface graphs installed without level edits')


if __name__=='__main__':
    install()
