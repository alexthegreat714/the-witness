"""Install the planted embankments and canopies in FirstCatch/Kinneret."""
from pathlib import Path
import gc,sys,struct,shutil
import unreal as u
tools=Path(__file__).resolve().parent
sys.path.insert(0,str(tools))
import galilee_build as b,galilee_materials as m,finish_surfaces
ROOT=tools.parent/'ArtSource'/'Verge'
DST='/Game/FirstCatch/Verge'
NAMES=('WallHerbs','Grasses','Banks','Fallow','Crown','Colonies')
OLD=('Meadow_Orchard','Stems_Orchard','Heart_Orchard','Lane_Rushes')

def read(name):
    data=(ROOT/(name+'.bin')).read_bytes()
    n,t=struct.unpack_from('<ii',data,0)
    assert 0<n<650000 and 0<t<650000 and len(data)==8+n*32+t*12
    end=8+n*32
    pts,uv,c=[],[],[]
    for x,y,z,a,h,r,g,blue in struct.iter_unpack('<8f',data[8:end]):
        pts.append((x,y,z))
        uv.append((a,h))
        c.append((r,g,blue))
    return pts,uv,c,list(struct.iter_unpack('<iii',data[end:]))

def apply():
    scene={a.get_actor_label():a for a in b.actors.get_all_level_actors()}
    assert all(k in scene for k in (*OLD,'Sprays_Orchard','Kinneret','Errand_Catch'))
    leaves=u.load_asset('/Game/FirstCatch/Finish/Near/Surfaces/M_Orchard')
    assert leaves
    prev=m.folder,m.src
    try:
        m.folder,m.src=DST,ROOT
        m.surface('VergeSoil','Verge',finish_surfaces.shader)
    finally:
        m.folder,m.src=prev
    soil=u.load_asset(DST+'/Surfaces/M_VergeSoil')
    assert soil
    for label in ('Ground','Strand_Shore'):
        comp=scene[label].static_mesh_component
        comp.modify()
        comp.set_material(0,soil)
    for name in NAMES:
        path=DST+'/Meshes/SM_'+name
        if b.lib.does_asset_exist(path):
            sm=u.load_asset(path)
        else:
            data=read(name)
            sm=b.mesh(name,data,path)
            u.log('GALILEE verge '+name+' '+str(len(data[3]))+' triangles')
            del data
            sm.set_material(0,leaves)
            assert b.lib.save_loaded_asset(sm,False)
            gc.collect()
        label='Verge_'+name
        a=scene.get(label) or b.spawn(u.StaticMeshActor,label)
        a.modify()
        c=a.static_mesh_component
        c.modify()
        c.set_static_mesh(sm)
        c.set_material(0,leaves)
        c.set_collision_profile_name('NoCollision')
        c.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
        a.set_actor_enable_collision(False)
        c.set_editor_property('bounds_scale',1.08)
        c.set_editor_property('affect_distance_field_lighting',False)
        if name=='Fallow':c.set_editor_property('cast_shadow',False)
    # Retain the original components for reversible editing and their older maps.
    for label in OLD:
        a=scene[label]
        a.modify()
        a.set_actor_hidden_in_game(True)
        c=a.static_mesh_component
        c.modify()
        c.set_visibility(False)
        c.set_editor_property('cast_shadow',False)
    verify()

def verify():
    scene={a.get_actor_label():a for a in b.actors.get_all_level_actors()}
    assert len([k for k in scene if k.startswith('Verge_')])==len(NAMES)
    for label in OLD:
        assert not scene[label].static_mesh_component.get_editor_property('visible'),label
    for name in NAMES:
        c=scene['Verge_'+name].static_mesh_component
        replaced=name=='Crown' and 'TreeGen_000_Leaf' in scene
        assert c.get_editor_property('visible')!=replaced and c.get_material(0).get_name()=='M_Orchard'
        u.log('GALILEE '+name+' profile '+str(c.get_collision_profile_name())+' '+str(c.get_collision_enabled()))
        assert not scene['Verge_'+name].get_actor_enable_collision()
        assert c.get_collision_enabled()==u.CollisionEnabled.NO_COLLISION
        assert c.get_editor_property('static_mesh').get_name()=='SM_'+name
    for k in ['Ground','Strand_Shore']:
        assert scene[k].static_mesh_component.get_material(0).get_name()=='M_VergeSoil'
    assert len([k for k in scene if k.startswith('Residents_Person')])==42
    u.log('GALILEE OK six planted meshes, worn soil, four original plant layers disabled')

if __name__=='__main__':
    dest=tools.parent/'Unreal/Content/FirstCatch/Kinneret.umap'
    backup=tools.parent/'Unreal/Saved/Kinneret-before-verge.umap'
    if not backup.exists():shutil.copy2(dest,backup)
    assert b.level.load_level('/Game/FirstCatch/Kinneret')
    apply()
    assert b.level.save_current_level()
    u.log('GALILEE OK saved Kinneret planting')
