"""UE commandlet entry point. Use local bake data produced by villagers.py only."""
from pathlib import Path
import sys,unreal as u,gc,pickle
tools=Path(__file__).resolve().parent
sys.path.insert(0,str(tools))
import galilee_build as b,galilee_materials as m,harbor_level as h
from galilee_build import lib,level
folder='/Game/FirstCatch'
dst=folder+'/Landing'
if lib.does_asset_exist(dst):raise RuntimeError('Preserving '+dst)
def build():
    for i in range(7):
        with (tools/'baked'/('resident%d.bin'%i)).open('rb') as file:items=pickle.load(file)
        for name,(data,anim) in items.items():
            path=folder+'/Meshes/SM_Person%d_'%i+name
            if not lib.does_asset_exist(path):
                sm=b.mesh(name,data,path,anim)
                assert lib.save_loaded_asset(sm,False)
        u.log('GALILEE saved person '+str(i))
        del items
        gc.collect()
def materials():
    path=tools/'cast_shaders.py'
    exec(compile(path.read_text(),str(path),'exec'),globals())
def scene():
    assert level.load_level('/Game/Villagers/Landing')
    existing=[a for a in b.actors.get_all_level_actors() if a.get_actor_label().startswith('Residents_')]
    assert len(existing)==42,len(existing)
    assert b.actors.destroy_actors(existing)
    paths=lib.list_assets(folder+'/Meshes')
    for path in paths:
        key=path.split('/')[-1].split('.')[0][3:]
        name=key.split('_')[-1]
        mat=u.load_asset(folder+'/Surfaces/M_'+name)
        mesh=u.load_asset(path)
        mesh.set_material(0,mat)
        assert lib.save_loaded_asset(mesh,False)
        h.place('Residents_'+key,mesh,mat,False)
    import horizon,landing_props
    horizon.build(folder)
    landing_props.build(folder)
    world=u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world()
    assert u.EditorLoadingAndSavingUtils.save_map(world,dst)
    u.log('GALILEE OK '+dst+' '+str(len(paths)))
build()
materials()
scene()
