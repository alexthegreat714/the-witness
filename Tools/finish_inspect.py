"""Read the saved actors back through Unreal. This commandlet never saves the level."""
from pathlib import Path
import sys,unreal as u
sys.path.insert(0,str(Path(__file__).resolve().parent))
import galilee_build as b
assert b.level.load_level('/Game/FirstCatch/Kinneret')
actors={a.get_actor_label():a for a in b.actors.get_all_level_actors()}
if any(label.startswith('Verge_') for label in actors):
    import verge_install
    verge_install.verify()
if 'TreeGen_000_Leaf' in actors:
    import treegen_install
    treegen_install.verify()
for k in ['Olive','Foreshore','Hullwash','Reeds']:
    c=actors['Sounds_'+k].get_component_by_class(u.AudioComponent)
    assert c.get_editor_property('auto_activate')
    assert c.get_editor_property('override_attenuation')
    assert c.get_editor_property('allow_spatialization')
    wave=c.get_editor_property('sound')
    assert wave.get_name()=='Cove'+k and wave.get_editor_property('looping')
    u.log('CHECK loop '+wave.get_name())
h=actors['Coastal haze'].get_component_by_class(u.ExponentialHeightFogComponent)
assert h.get_editor_property('enable_volumetric_fog')
assert abs(actors['Open sky'].light_component.get_editor_property('intensity')-1.94)<.001
assert abs(actors['Lake sun'].light_component.get_editor_property('temperature')-5250)<.001
for k in ['Gorges','Bashan','Orchards','Terraces']:
    assert actors['LowerGalilee_'+k].static_mesh_component.get_material(0).get_name()=='M_'+k
u.log('CHECK 4 spatial loops set to auto-activate, revised light, haze and 4 ridge materials')
