"""Install fishing boat, immersed bed and editable lake material on a new FirstCatch map."""
from pathlib import Path
import sys, unreal as u
tools=Path(__file__).resolve().parent
sys.path.insert(0,str(tools))
import galilee_build as b, galilee_model as g, lake_surface, lake_bed, skiff
from galilee_build import level,lib

root='/Game/FirstCatch/Water'
target='/Game/FirstCatch/Kinneret'
def install(label,data,mat,movable=False):
    sm=b.mesh(label,data,root+'/Meshes/SM_'+label)
    material=u.load_asset(mat)
    assert sm and material,label
    sm.set_material(0,material)
    assert lib.save_loaded_asset(sm,False)
    x,y,z=(2360,0,-32) if movable else (0,0,0)
    dx,dy,dz=skiff.PIVOTS.get(label,(0,0,0))
    a=b.spawn(u.StaticMeshActor,label,x+dx,y+dy,z+dz)
    c=a.static_mesh_component
    if movable:c.set_editor_property('mobility',u.ComponentMobility.MOVABLE)
    c.set_static_mesh(sm)
    c.set_material(0,material)
    if label!='Bed_Shore':c.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
    if label=='Kinneret':
        c.set_editor_property('cast_shadow',False)
        c.set_editor_property('bounds_scale',1.15)
    u.log('GALILEE placed '+label+' '+str(len(data[3])))

if lib.does_asset_exist(target):raise RuntimeError('Map exists. Use water_tune.py for material changes.')
assert level.load_level('/Game/FirstCatch/Landing')
old=[a for a in b.actors.get_all_level_actors() if a.get_actor_label()=='Lake_Kinneret']
assert len(old)==1
assert b.actors.destroy_actors(old)
lake_surface.create(root)
lake_surface.underwater()
for label,part in skiff.build().items():
    install(label,part,'/Game/Galilee/Surfaces/M_'+label.split('_')[-1],True)
for label,part in lake_bed.build().items():
    install(label,part,root+'/Surfaces/M_'+label.split('_')[-1])
# Preserve the long horizon. Concentrate the surface vertices around the navigable area.
def patch(u_,v):
    x=1480+u_*13200+181000*max(0.,(u_-.775)/.225)**4
    a=2*v-1
    y=a*(6880+abs(a)**12*7000+565000*max(0.,(u_-.775)/.225)**4)
    return x,y,-32,x/128,y/128
g.patch('Kinneret',600,608,patch)
install('Kinneret',g.groups.pop('Kinneret'),root+'/Surfaces/M_Lake')
world=u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world()
assert u.EditorLoadingAndSavingUtils.save_map(world,target)
u.log('GALILEE OK '+target)
