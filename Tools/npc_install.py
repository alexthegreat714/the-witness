"""Install the market performance, garments and hair on the existing Kinneret map."""
from pathlib import Path
import sys
import pickle
import unreal as u
sys.path.insert(0,str(Path(__file__).resolve().parent))
import galilee_build as b,cast_life,loom,groom

assert b.level.load_level('/Game/FirstCatch/Kinneret')
cast_life.install()
for label,(data,anim) in pickle.loads((Path(__file__).parent/'baked/portraits.bin').read_bytes()).items():
    dest=cast_life.destination
    mesh=b.mesh(label,data,dest+'/Meshes/SM_'+label+'_Portrait',anim)
    mat=u.load_asset(dest+'/Surfaces/M_'+label.split('_')[-1])
    assert mat
    mesh.set_material(0,mat)
    assert b.lib.save_loaded_asset(mesh,False)
    u.log('CHECK portrait '+mesh.get_name())
loom.install()
groom.install()
counts={'SM_Loom_':0,'SM_Groom_':0}
for actor in b.actors.get_all_level_actors():
    if not isinstance(actor,u.StaticMeshActor):continue
    mesh=actor.static_mesh_component.static_mesh
    if not mesh:continue
    for prefix in counts:
        if mesh.get_name().startswith(prefix):counts[prefix]+=1
assert tuple(counts.values())==(22,10),counts
assert b.level.save_current_level()
u.log('CHECK Market portrait install '+str(counts))
