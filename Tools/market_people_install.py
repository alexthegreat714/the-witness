"""Install the local market cast with the editor closed. Run market_people.py first."""
from pathlib import Path
import hashlib
import pickle
import shutil
import subprocess
import sys

TOOLS=Path(__file__).resolve().parent
sys.path.insert(0,str(TOOLS))
BAKE=TOOLS/'baked/market_people.bin'
DEST='/Game/FirstCatch/Market/Meshes'
LEVEL='/Game/FirstCatch/Kinneret'


def install(u):
    import galilee_build as b
    with BAKE.open('rb') as f:
        groups=pickle.load(f)
    assert len(groups)==35
    assert b.level.load_level(LEVEL)
    existing={a.get_actor_label():a for a in b.actors.get_all_level_actors()
              if a.get_actor_label().startswith('MarketNPC')}
    saved=set()
    for tag,sections in groups.items():
        for name,(data,anim) in sections.items():
            label=tag+'_'+name
            material=u.load_asset('/Game/FirstCatch/Finish/People/Surfaces/M_'+name)
            assert material,label
            digest=hashlib.sha256(pickle.dumps((data,anim),protocol=4)).hexdigest()[:12]
            path=DEST+'/SM_'+label+'_'+digest
            sm=b.mesh(label,data,path,anim)
            sm.set_material(0,material)
            assert b.lib.save_loaded_asset(sm,False)
            a=existing.get(label) or b.spawn(u.StaticMeshActor,label)
            assert isinstance(a,u.StaticMeshActor)
            a.modify()
            c=a.static_mesh_component
            c.modify()
            c.set_mobility(u.ComponentMobility.MOVABLE)
            a.set_actor_location_and_rotation(u.Vector(0,0,-500),u.Rotator(roll=0,pitch=0,yaw=0),False,True)
            a.set_editor_property('tags',[u.Name(tag)])
            a.set_actor_hidden_in_game(True)
            a.set_actor_enable_collision(False)
            c.set_static_mesh(sm)
            c.set_material(0,material)
            c.set_collision_profile_name('NoCollision')
            c.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
            assert not a.get_actor_enable_collision()
            assert u.Name(tag) in a.get_editor_property('tags')
            assert c.get_editor_property('mobility')==u.ComponentMobility.MOVABLE
            assert c.get_material(0)==material and c.get_editor_property('static_mesh')==sm
            saved.add(label)
    assert not existing.keys()-saved, 'Unexpected old sections, map not saved'
    assert b.level.save_current_level()
    u.log('CHECK Market cast installed, 35 pivots, '+str(len(saved))+' meshes')


def main():
    from night_install import require_closed, LEVEL as level
    require_closed()
    assert BAKE.is_file(), 'Run Tools/market_people.py first'
    data=level.read_bytes()
    assert data
    digest=hashlib.sha256(data).hexdigest()[:16]
    path=TOOLS.parent/'Unreal/Saved/MarketBackups'/('BeforePeople_'+digest+'.umap')
    path.parent.mkdir(parents=True,exist_ok=True)
    if not path.exists():
        shutil.copy2(level,path)
    assert data==path.read_bytes()==level.read_bytes()
    require_closed()
    subprocess.run([sys.executable,str(TOOLS/'run_shore.py'),Path(__file__).name],
                   cwd=TOOLS.parent,check=True)
    assert 'CHECK Market cast installed' in Path(__file__).with_suffix('.log').read_text(errors='replace')


if __name__=='__main__':
    try:
        import unreal
    except ImportError:
        main()
    else:
        install(unreal)
