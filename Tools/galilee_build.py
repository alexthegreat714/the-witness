import unreal as u,sys,os,json,time,gc
from pathlib import Path
tools=Path(__file__).resolve().parent
sys.path.insert(0,str(tools))
import galilee_model as g
level=u.get_editor_subsystem(u.LevelEditorSubsystem)
actors=u.get_editor_subsystem(u.EditorActorSubsystem)
lib=u.EditorAssetLibrary
dst='/Game/Galilee/Lakeside'
def spawn(t,name,x=0,y=0,z=0,yaw=0,pitch=0):
    a=actors.spawn_actor_from_class(t,u.Vector(x,y,z),u.Rotator(roll=0,pitch=pitch,yaw=yaw))
    a.set_actor_label(name)
    return a
def mesh(label,data,override_path=None,animation=None):
    changed=label.startswith(('Water','Horizon','Hull_','Leaves_','Quay_','Grove_','Jetty_'))
    path=override_path or '/Game/Galilee/'+('LakesideMeshes/SM_Lake_' if changed else 'Meshes/SM_')+label
    if lib.does_asset_exist(path):return u.load_asset(path)
    vertices,uvs,colors,faces=data
    verts=u.GeometryScriptSimpleMeshBuffers()
    verts.vertices=[u.Vector(*p) for p in vertices]
    verts.uv0=[u.Vector2D(*p) for p in uvs]
    if animation:
        verts.uv1=verts.uv0
        for i,arr in enumerate(animation):
            setattr(verts,'uv'+str(i+(1 if len(animation)==7 else 2)),[u.Vector2D(*p) for p in arr])
    verts.vertex_colors=[u.LinearColor(*c,1) for c in colors]
    verts.triangles=[u.IntVector(*t) for t in faces]
    dyn=u.DynamicMesh()
    dyn.append_buffers_to_mesh(verts)
    opt=u.GeometryScriptCreateNewStaticMeshAssetOptions()
    opt.enable_recompute_normals=True;opt.enable_recompute_tangents=True
    opt.enable_collision=True
    opt.collision_mode=u.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE
    result=u.GeometryScript_NewAssetUtils.create_new_static_mesh_asset_from_mesh(dyn,path,opt)
    sm=result[0] if isinstance(result,tuple) else result
    assert sm,label
    return sm
def install(label,data,matname):
    mat=u.load_asset('/Game/Galilee/Surfaces/M_'+matname)
    assert mat,matname
    sm=mesh(label,data)
    sm.set_material(0,mat)
    assert lib.save_loaded_asset(sm,False)
    a=spawn(u.StaticMeshActor,label)
    c=a.static_mesh_component;c.set_static_mesh(sm);c.set_material(0,mat)
    if matname in ['Botanical','Rope','Sail','Water','Hills'] or label.startswith(('Pebbles','Leaves','Flowers','Horizon','Jetty_')):
        c.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
    u.log('GALILEE mesh '+label+' '+str(len(data[3])))
def run():
    global dst
    if lib.does_asset_exist(dst):
        raise RuntimeError('Preserving Lakeside. Use a new map and mesh folder for another generation.')
    g.build()
    assert level.new_level(dst)
    spawn(u.PlayerStart,'Footpath to the boats',-250,0,110)
    sun=spawn(u.DirectionalLight,'Morning sun',0,0,900,59,-32)
    c=sun.light_component
    c.set_editor_property('mobility',u.ComponentMobility.MOVABLE)
    c.set_editor_property('atmosphere_sun_light',True)
    c.set_editor_property('intensity',8.2)
    c.set_light_color(u.LinearColor(1,.884,.74,1))
    spawn(u.SkyAtmosphere,'Air above the lake')
    sky=spawn(u.SkyLight,'Open sky',0,0,850)
    sky.light_component.set_editor_property('mobility',u.ComponentMobility.MOVABLE)
    sky.light_component.set_editor_property('real_time_capture',True)
    sky.light_component.set_editor_property('intensity',1.48)
    fog=spawn(u.ExponentialHeightFog,'Haze at the waterline')
    haze=fog.get_component_by_class(u.ExponentialHeightFogComponent)
    haze.set_editor_property('fog_density',.019)
    haze.set_editor_property('fog_height_falloff',.19)
    haze.set_editor_property('start_distance',1100.)
    for label,data in g.groups.items():
        install(label,data,label.split('_')[-1])
        gc.collect()
    assert level.save_current_level()
    u.log('GALILEE OK '+str(len(g.groups))+' '+dst)
if __name__=='__main__':run()
