"""Local-only face review using Creator's transient editor preview. No rig requests or saved level."""
import sys
import traceback
import math
from pathlib import Path
import unreal as u

sys.path.insert(0,str(Path(__file__).resolve().parent))
import market_metahumans as mh

flags={x.lower() for x in u.SystemLibrary.get_command_line().split()}
if '-witnessbuildmarketcast' not in flags or '-renderoffscreen' not in flags:
    raise RuntimeError('Use the approved offscreen job')
api=u.get_editor_subsystem(u.MetaHumanCharacterEditorSubsystem)
ed=u.get_editor_subsystem(u.EditorActorSubsystem)
world=u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world()
if not world:
    raise RuntimeError('Editor world required')
target=mh.GAME/'Unreal/Saved/MarketGaze/Studio'
target.mkdir(parents=True,exist_ok=True)
u.log('CHECK editor world '+world.get_name())


def spawn(cls, location, yaw=0, pitch=0):
    return ed.spawn_actor_from_class(cls,location,u.Rotator(roll=0,pitch=pitch,yaw=yaw),transient=True)


def light(yaw,pitch,lux,col,shadows,spec):
    lamp=spawn(u.DirectionalLight,u.Vector(0,0,400),yaw,pitch)
    c=lamp.get_component_by_class(u.DirectionalLightComponent)
    c.set_mobility(u.ComponentMobility.MOVABLE)
    c.set_intensity(lux)
    c.set_specular_scale(spec)
    c.set_light_color(u.LinearColor(*col,1.))
    c.set_cast_shadows(shadows)
    return lamp


def portrait(role):
    name,digest=mh.identity(role,'Groom')
    character=u.load_asset(mh.PACKAGE+'/'+name)
    if not isinstance(character,u.MetaHumanCharacter) or u.EditorAssetLibrary.get_metadata_tag(character,'WitnessCast')!=digest:
        raise RuntimeError('Invalid character '+name)
    if not api.try_add_object_to_edit(character):
        raise RuntimeError('Could not open '+name)
    try:
        u.log('CHECK preview assembly '+name)
        index=mh.CAST.index(role)
        mh.finish_character(u,api,character,role)
        actor=api.spawn_meta_human_actor(character,True)
        for component in actor.get_components_by_class(u.GroomComponent):
            groom=component.get_editor_property('groom_asset')
            u.log('CHECK groom '+component.get_name()+' '+str(groom)+' visible='+str(component.is_visible()))
            if groom:
                component.set_editor_property('use_cards',False)
                component.set_visibility(True)
        for lod in actor.get_components_by_class(u.LODSyncComponent):
            lod.set_editor_property('forced_lod',0)
        u.AutomationLibrary.finish_loading_before_screenshot()
        for _ in range(10):
            yield
        eyes=[]
        for mesh in actor.get_components_by_class(u.SkeletalMeshComponent):
            u.log('CHECK '+mesh.get_name()+' '+str(mesh.get_num_materials()))
            if mesh.does_socket_exist('FACIAL_L_Eye'):
                eyes=[mesh.get_socket_location('FACIAL_'+s+'_Eye') for s in ('L','R')]
                break
        if len(eyes)!=2 or (eyes[0]-eyes[1]).length()<3:
            raise RuntimeError('Cannot locate eyes '+str(eyes))
        center=(eyes[0]+eyes[1])*.5
        u.log('CHECK eyes '+str(eyes))
        u.get_editor_subsystem(u.UnrealEditorSubsystem).set_level_viewport_camera_info(
            center+u.Vector(26,80,1.5),u.Rotator(roll=0,pitch=-.6,yaw=-108.))
        theta=[12,-20,18,-12,9][index]
        radius=[87,93,94,94,91][index]
        pos=center+u.Vector(radius*math.sin(math.radians(theta)),radius*math.cos(math.radians(theta)),1.)
        yaw=-90.-theta
        pitch=[-1.5,-1.1,-.45,-1.35,-.7][index]
        pp=u.PostProcessSettings()
        for key,value in [('auto_exposure_method',u.AutoExposureMethod.AEM_MANUAL),('auto_exposure_apply_physical_camera_exposure',False),('auto_exposure_bias',0.),('motion_blur_amount',0.)]:
            pp.set_editor_property('override_'+key,True)
            pp.set_editor_property(key,value)
        cam=spawn(u.CameraActor,pos,yaw,pitch)
        optics=cam.get_component_by_class(u.CameraComponent)
        optics.set_field_of_view(23.)
        optics.set_aspect_ratio(1.)
        optics.set_editor_property('constrain_aspect_ratio',False)
        optics.set_editor_property('post_process_settings',pp)
        optics.set_editor_property('post_process_blend_weight',1.)
        for _ in range(5):
            yield
        output=target/(role.name+'-study.png')
        older=output.stat().st_mtime_ns if output.exists() else None
        try:
            task=u.AutomationLibrary.take_high_res_screenshot(1280,1280,str(output),cam)
            for _ in range(180):
                yield
                if task.is_task_done() and output.is_file():
                    stamp=output.stat()
                    if stamp.st_mtime_ns!=older and stamp.st_size:
                        break
            else:
                raise RuntimeError('Missing new viewport capture for '+role.name)
        finally:
            ed.destroy_actor(cam)
        u.log('CHECK viewport '+role.name)
        u.log('CHECK captured Creator preview '+role.name)
    finally:
        if api.is_object_added_for_editing(character):
            api.remove_object_to_edit(character)


light(-50,-31,5.2,(1.,.94,.87),True,.21)
light(-151,-8,1.7,(.77,.88,1.),False,.06)
light(-72,12,.85,(1.,.93,.87),False,.01)
light(60,-17,4.7,(1.,.86,.71),True,.33)
def session():
    for person in mh.CAST if '-witnessallmarketcast' in flags else mh.CAST[:1]:
        yield from portrait(person)
        for _ in range(4):
            yield
    u.log('CHECK Creator portraits complete')


queue=session()
busy=False
def tick(_dt):
    global busy
    if busy:
        return
    busy=True
    try:
        next(queue)
    except Exception as exc:
        if not isinstance(exc,StopIteration):
            u.log_error(traceback.format_exc())
        u.unregister_slate_post_tick_callback(callback)
        u.EditorPythonScripting.set_keep_python_script_alive(False)
    finally:
        busy=False


callback=u.register_slate_post_tick_callback(tick)
u.EditorPythonScripting.set_keep_python_script_alive(True)

