"""Final light and landscape adjustments for the opening errand."""
from pathlib import Path
import sys,shutil,unreal as u
tools=Path(__file__).resolve().parent
sys.path.insert(0,str(tools))
import galilee_build as b,horizon
folder='/Game/FirstCatch'
target=folder+'/Landing'
backup=tools.parent/'Unreal/Saved/OriginalFirstCatch.umap'
if not backup.exists():
    shutil.copy2(tools.parent/'Unreal/Content/FirstCatch/Landing.umap',backup)
assert b.level.load_level(target)
actors=b.actors.get_all_level_actors()
east=[a for a in actors if a.get_actor_label().startswith('EastBank_')]
assert len(east)==4
for a in actors:
    label=a.get_actor_label()
    if label=='Lake sun':
        a.light_component.set_editor_property('intensity',4.46)
        a.light_component.set_light_color(u.LinearColor(1,.868,.703,1))
        a.set_actor_rotation(u.Rotator(roll=0,pitch=-25,yaw=58),False)
    if label=='Coastal haze':
        c=a.get_component_by_class(u.ExponentialHeightFogComponent)
        c.set_editor_property('fog_density',.013)
        c.set_editor_property('fog_height_falloff',.142)
    if label=='Errand_Bread_Lime':
        a.set_editor_property('tags',[u.Name('Bread')])
    if label=='EastBank_Scarps':a.set_actor_scale3d(u.Vector(1,1,.79))
    if label=='EastBank_Highlands':a.set_actor_scale3d(u.Vector(1,1,.88))
    if label.startswith('Residents_'):
        a.static_mesh_component.set_editor_property('mobility',u.ComponentMobility.MOVABLE)
# Rebuild the native surface alone. Original terrain geometry stays unchanged.
import galilee_materials as mats
mats.folder=folder+'/Backdrop'
mats.surface('OppositeShore',None,horizon.shore_shader)
assert b.level.save_current_level()
u.log('GALILEE OK lighting and backdrop')
