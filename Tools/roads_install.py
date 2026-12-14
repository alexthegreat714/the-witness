"""Assemble the Western Galilee expansion inside FirstCatch/Kinneret. NullRHI editor."""
from pathlib import Path
import sys,json,gc,shutil,hashlib
import unreal as u
tools=Path(__file__).resolve().parent
sys.path.insert(0,str(tools))
import galilee_build as b, banks_install as prior,roads_land as land
from banks_jordan import LIB
root=land.OUT.parent
dst='/Game/FirstCatch/West'
ox,oy,oz=land.ORIGIN
def position(a,x,y,z,yaw=0):
    a.modify()
    a.set_actor_location_and_rotation(u.Vector(ox+x,oy+y,oz+z),u.Rotator(roll=0,pitch=0,yaw=yaw),False,True)
def props(a,sm,mat,solid):
    c=a.static_mesh_component
    c.modify()
    c.set_static_mesh(sm)
    if mat:c.set_material(0,mat)
    c.set_collision_profile_name('BlockAll' if solid else 'NoCollision')
    c.set_collision_enabled(u.CollisionEnabled.QUERY_AND_PHYSICS if solid else u.CollisionEnabled.NO_COLLISION)
    a.set_actor_enable_collision(solid)
    if not solid:c.set_editor_property('affect_distance_field_lighting',False)
def grove(scene):
    models=json.loads(LIB.read_text())
    expected=set()
    for i,(key,x,y,z,h,angle,solid) in enumerate(land.plantings()):
        info=models[key]
        for part in info['parts']:
            name='WestGrove_%04d_'%i+('Leaf' if part['leaf'] else 'Bark')
            assert name not in expected,name
            expected.add(name)
            sm=u.load_asset('/Game/FirstCatch/TreeGen/Meshes/SM_'+part['file'])
            assert sm,key
            a=scene.get(name) or b.spawn(u.StaticMeshActor,name,ox+x,oy+y,oz+z)
            position(a,x,y,z,angle)
            a.set_actor_scale3d(u.Vector(*([h/info['height']]*3)))
            props(a,sm,None,solid and not part['leaf'])
            c=a.static_mesh_component
            c.set_editor_property('bounds_scale',1.11)
    for name,a in scene.items():
        if name.startswith('WestGrove_') and name not in expected:b.actors.destroy_actor(a)
    u.log('GALILEE grove parts '+str(len(expected)))
def ambience(scene):
    for label,sound,x,y,z,vol,range_ in (
        ('Dock','Hullwash',2310,255,40,.42,4000),('Flats','Foreshore',2120,-2460,10,.39,4800),
        ('Road','Reeds',-133,9050,124,.42,5970),('Palace','Olive',-2380,19600,240,.45,4940),
        ('Quay','Foreshore',2360,18520,0,.47,4260),('Vines','Reeds',-18600,1340,923,.52,7490),
        ('Bower','Olive',-21830,-457,1125,.43,6930),('Spring','Foreshore',-9760,480,435,.13,2150),
        ('Press','Olive',-6080,17700,417,.36,6490),('Slope','Reeds',-20340,9860,992,.4,6240)):
        key='WestSounds_'+label
        a=scene.get(key) or b.spawn(u.AmbientSound,key,x+ox,y+oy,z)
        position(a,x,y,z)
        c=a.get_component_by_class(u.AudioComponent); c.modify()
        wave=u.load_asset('/Game/FirstCatch/Finish/Audio/Cove'+sound)
        assert wave
        c.set_editor_property('sound',wave)
        c.set_editor_property('auto_activate',True);c.set_editor_property('allow_spatialization',True)
        c.set_editor_property('volume_multiplier',vol)
        cfg=c.get_editor_property('attenuation_overrides')
        cfg.set_editor_property('attenuate',True);cfg.set_editor_property('spatialize',True)
        cfg.set_editor_property('attenuation_shape_extents',u.Vector(460,0,0))
        cfg.set_editor_property('falloff_distance',range_)
        c.set_editor_property('attenuation_overrides',cfg);c.set_editor_property('override_attenuation',True)
def install(places):
    backup=land.ROOT/'Unreal/Saved/Kinneret-before-west.umap'
    if not backup.exists():shutil.copy2(land.ROOT/'Unreal/Content/FirstCatch/Kinneret.umap',backup)
    assert b.level.load_level('/Game/FirstCatch/Kinneret')
    scene={a.get_actor_label():a for a in b.actors.get_all_level_actors()}
    assert 'Banks_Jordan_Terraces' in scene and 'Errand_Catch' in scene
    for place in places:
        loc=land.CENTERS.get(place,(0,0,0))
        base=root/place
        manifest=json.loads((base/'manifest.json').read_text(encoding='utf8'))
        labels={}
        for entry in manifest:
            name=entry['name']
            key='West_'+name
            assert key not in labels
            file=base/entry['file']
            signature=hashlib.sha256(file.read_bytes()).hexdigest()[:9]
            path=dst+'/Meshes/SM_'+name+'_'+signature
            mat=u.load_asset('/Game/FirstCatch/Banks/Surfaces/M_River' if entry['material']=='River' else entry['material'])
            assert mat,entry
            if b.lib.does_asset_exist(path):
                sm=u.load_asset(path)
            else:
                arrays=prior.read(file)
                sm=b.mesh(name,arrays,path)
                sm.set_material(0,mat)
                assert b.lib.save_loaded_asset(sm,False)
                u.log('GALILEE WEST '+name+' '+str(len(arrays[3])))
                del arrays
                gc.collect()
            a=scene.get(key) or b.spawn(u.StaticMeshActor,key,ox+loc[0],oy+loc[1],loc[2])
            position(a,*loc)
            props(a,sm,mat,entry['collision'])
            labels[key]=entry['collision']
        if place=='Country':grove(scene);ambience(scene)
        scene={a.get_actor_label():a for a in b.actors.get_all_level_actors()}
        for label,solid in labels.items():
            assert scene[label].get_actor_enable_collision()==solid
            assert scene[label].static_mesh_component.get_material(0)
        assert b.level.save_current_level()
        u.log('GALILEE OK installed '+place+' '+str(len(labels))+' mesh layers.')
if __name__=='__main__':install(['Country','Magdala','Tiberias','Cana'])
