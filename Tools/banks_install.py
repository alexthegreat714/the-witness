"""Import the two locally generated districts into the existing playable map."""
import gc, json, shutil, struct, sys
from pathlib import Path
import unreal as u
tools=Path(__file__).resolve().parent
sys.path.insert(0,str(tools))
import galilee_build as b, galilee_materials as m, banks_jordan
root=tools.parent/'ArtSource/Banks'
dst='/Game/FirstCatch/Banks'

def read(path):
    raw=path.read_bytes()
    n,t=struct.unpack_from('<II',raw)
    end=8+n*32
    assert n and t and len(raw)==end+12*t,path
    pts,uv,rgb=[],[],[]
    for x,y,z,s,v,r,g,c in struct.iter_unpack('<8f',raw[8:end]):
        pts.append((x,y,z))
        uv.append((s,v))
        rgb.append((r,g,c))
    return pts,uv,rgb,list(struct.iter_unpack('<III',raw[end:]))

def river(name,mat,node,link,prop,sample,vertex):
    prop(vertex,'BASE_COLOR')
    prop(node('Constant',-200,80,r=.202),'ROUGHNESS')
    prop(node('Constant',-200,230,r=.38),'SPECULAR')
    blend=node('Add',-490,510)
    for i,k in enumerate('AB'):
        y=350+i*310
        tc=node('TextureCoordinate',-1490,y,u_tiling=1+i*1.41,v_tiling=1+i*.9)
        flow=node('Panner',-1200,y,speed_x=.009-i*.023,speed_y=.058+i*.046)
        n=node('TextureSample',-900,y,texture=u.load_asset('/Game/Galilee/Maps/LakeNormal'),
               sampler_type=u.MaterialSamplerType.SAMPLERTYPE_NORMAL)
        link(tc,flow,'Coordinate')
        link(flow,n,'UVs')
        link(n,blend,k)
    a=node('Normalize',-200,510)
    link(blend,a,'')
    prop(a,'NORMAL')

def install():
    dest=tools.parent/'Unreal/Content/FirstCatch/Kinneret.umap'
    backup=tools.parent/'Unreal/Saved/Kinneret-before-banks.umap'
    sets=[(root/p,json.loads((root/p/'manifest.json').read_text(encoding='utf-8'))) for p in ('Lane','Jordan')]
    if not backup.exists():shutil.copy2(dest,backup)
    assert b.level.load_level('/Game/FirstCatch/Kinneret')
    scene={a.get_actor_label():a for a in b.actors.get_all_level_actors()}
    assert 'Errand_Catch' in scene and 'TreeGen_000_Leaf' in scene
    prev=m.folder
    m.folder=dst
    m.surface('River',None,river)
    m.folder=prev
    expected={}
    for directory,items in sets:
        for item in items:
            name=item['name']
            key='Banks_'+name
            assert key not in expected
            expected[key]=item['collision']
            material=item['material']
            mat=u.load_asset(dst+'/Surfaces/M_River' if material=='River' else material)
            assert mat,material
            path=dst+'/Meshes/SM_'+name
            data=read(directory/item['file'])
            sm=b.mesh(name,data,path)
            sm.set_material(0,mat)
            assert b.lib.save_loaded_asset(sm,False)
            a=scene.get(key) or b.spawn(u.StaticMeshActor,key)
            a.modify()
            c=a.static_mesh_component
            c.modify()
            c.set_static_mesh(sm)
            c.set_material(0,mat)
            solid=bool(item['collision'])
            c.set_collision_profile_name('BlockAll' if solid else 'NoCollision')
            c.set_collision_enabled(u.CollisionEnabled.QUERY_AND_PHYSICS if solid else u.CollisionEnabled.NO_COLLISION)
            a.set_actor_enable_collision(solid)
            if not solid:c.set_editor_property('affect_distance_field_lighting',False)
            u.log(f'GALILEE {key} {len(data[3])} triangles solid={solid}')
            del data
            gc.collect()
    for old in ('Banks_Jordan_Floodplain','Banks_Jordan_Foothill','Banks_Jordan_Basalt'):
        if old in scene and old not in expected:
            a=scene[old]
            a.modify()
            a.set_actor_hidden_in_game(True)
            a.set_actor_enable_collision(False)
            c=a.static_mesh_component
            c.modify()
            c.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
            c.set_visibility(False)
            c.set_editor_property('cast_shadow',False)
    banks_jordan.plant(scene,b)
    for sun in (a for a in scene.values() if isinstance(a,u.DirectionalLight)):
        sun.modify()
        sun.get_component_by_class(u.DirectionalLightComponent).set_mobility(u.ComponentMobility.MOVABLE)
        u.log('GALILEE sun '+sun.get_actor_label()+' '+str(sun.get_actor_rotation()))
    scene={a.get_actor_label():a for a in b.actors.get_all_level_actors()}
    for k,solid in expected.items():
        assert scene[k].get_actor_enable_collision()==solid,k
        assert scene[k].static_mesh_component.get_material(0),k
    assert b.level.save_current_level()
    u.log('GALILEE OK saved Kinneret with '+str(len(expected))+' district layers')

if __name__=='__main__':install()
