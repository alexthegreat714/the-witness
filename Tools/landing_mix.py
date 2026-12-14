"""Run through run_shore.py, updates Kinneret only."""
from pathlib import Path
import sys
import unreal as u
sys.path.insert(0,str(Path(__file__).resolve().parent))
import galilee_build as b,landing_audio as source
folder='/Game/FirstCatch/Finish/Audio'
def apply():
    existing={a.get_actor_label():a for a in b.actors.get_all_level_actors()}
    for key,(x,y,z,radius,falloff,volume) in source.sources.items():
        dest=folder+'/Cove'+key
        if not b.lib.does_asset_exist(dest):
            task=u.AssetImportTask()
            task.filename=str(source.root/('Cove'+key+'.wav'))
            task.destination_path=folder
            task.automated=True
            task.save=False
            task.factory=u.SoundFactory()
            u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
            assert task.get_objects(),key
        wave=u.load_asset(dest)
        assert wave
        wave.set_editor_property('looping',True)
        assert b.lib.save_loaded_asset(wave,False)
        label='Sounds_'+key
        a=existing.get(label) or b.spawn(u.AmbientSound,label,x,y,z)
        c=a.get_component_by_class(u.AudioComponent)
        a.modify()
        c.modify()
        c.set_editor_property('sound',wave)
        c.set_editor_property('auto_activate',True)
        c.set_editor_property('allow_spatialization',True)
        c.set_editor_property('volume_multiplier',volume)
        settings=c.get_editor_property('attenuation_overrides')
        settings.set_editor_property('attenuate',True)
        settings.set_editor_property('spatialize',True)
        settings.set_editor_property('attenuation_shape_extents',u.Vector(radius,0.,0.))
        settings.set_editor_property('falloff_distance',falloff)
        c.set_editor_property('attenuation_overrides',settings)
        c.set_editor_property('override_attenuation',True)
        assert c.get_editor_property('sound')==wave and c.get_editor_property('override_attenuation')
        u.log('GALILEE spatial '+key)
if __name__=='__main__':
    assert b.level.load_level('/Game/FirstCatch/Kinneret')
    apply()
    assert b.level.save_current_level()
    u.log('GALILEE OK soundscape')
