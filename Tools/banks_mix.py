"""Install spoken-name test lines and spatial river, lane and bird ambience."""
import sys
from pathlib import Path
import unreal as u
tools=Path(__file__).resolve().parent
sys.path.insert(0,str(tools))
import galilee_build as b,landing_mix as mix
dest='/Game/FirstCatch/Banks/Voice'
paths=sorted((tools.parent/'ArtSource/Banks/Voice').glob('Caller_*.wav'))
assert len(paths)==96
tasks=[]
for path in paths:
    if b.lib.does_asset_exist(dest+'/'+path.stem):continue
    task=u.AssetImportTask()
    task.filename=str(path)
    task.destination_path=dest
    task.automated=True
    task.save=False
    task.factory=u.SoundFactory()
    tasks.append(task)
if tasks:u.AssetToolsHelpers.get_asset_tools().import_asset_tasks(tasks)
for path in paths:
    wave=u.load_asset(dest+'/'+path.stem)
    assert wave and 1<float(wave.get_editor_property('duration'))<7
    wave.set_editor_property('looping',False)
    assert b.lib.save_loaded_asset(wave,False)
assert b.level.load_level('/Game/FirstCatch/Kinneret')
scene={a.get_actor_label():a for a in b.actors.get_all_level_actors()}
for key,pos in {'LaneBirds':('Olive',-2420,632,279,445,2380,.22),'Caravan':('Reeds',-5180,-561,180,448,2040,.24),
                 'Ford':('Foreshore',-16960,-463,12,540,3810,.41),'Waterbirds':('Reeds',-15720,969,90,337,3160,.33),
                 'JordanTree':('Olive',-15140,-951,318,350,3060,.28)}.items():
    name,x,y,z,r,f,v=pos
    label='Banks_Sound_'+key
    a=scene.get(label) or b.spawn(u.AmbientSound,label,x,y,z)
    a.modify()
    c=a.get_component_by_class(u.AudioComponent)
    c.modify()
    wave=u.load_asset(mix.folder+'/Cove'+name)
    assert wave and wave.get_editor_property('looping')
    c.set_editor_property('sound',wave)
    c.set_editor_property('auto_activate',True)
    c.set_editor_property('allow_spatialization',True)
    c.set_editor_property('volume_multiplier',v)
    s=c.get_editor_property('attenuation_overrides')
    s.set_editor_property('attenuate',True)
    s.set_editor_property('spatialize',True)
    s.set_editor_property('attenuation_shape_extents',u.Vector(r,0.,0.))
    s.set_editor_property('falloff_distance',f)
    c.set_editor_property('attenuation_overrides',s)
    c.set_editor_property('override_attenuation',True)
for k in ['Banks_Jordan_Floodplain','Banks_Jordan_Foothill','Banks_Jordan_Basalt']:
    if k in scene:assert not scene[k].get_actor_enable_collision() and not scene[k].static_mesh_component.get_editor_property('visible')
assert scene['Banks_Jordan_Terraces'].get_actor_enable_collision()
assert b.level.save_current_level()
u.log(f'GALILEE OK saved five spatial sources and verified {len(paths)} spoken signatures')
