"""Assemble the finished gallery of surfaces and characters on the playable Kinneret map."""
from pathlib import Path
import sys,shutil
import unreal as u

tools=Path(__file__).resolve().parent
sys.path.insert(0,str(tools))
import galilee_build as b
from galilee_build import actors,level
import finish_surfaces,ridge_pass,people_finish,dressing

def lighting():
    scene={a.get_actor_label():a for a in actors.get_all_level_actors()}
    sun=scene['Lake sun']
    # Keep a three-quarter backlight on the villager by the left boat. Reduce the
    # frontal reflection on cloth and skin to the right of the same sightline.
    sun.set_actor_rotation(u.Rotator(roll=0,pitch=-22.5,yaw=72.),False)
    c=sun.light_component
    c.set_light_color(u.LinearColor(1.,.983,.952,1.))
    for k,v in dict(light_source_angle=1.28,light_source_soft_angle=.25,
                    use_temperature=True,temperature=5250.,intensity=4.16,
                    contact_shadow_length_in_ws=True,contact_shadow_length=6.,
                    indirect_lighting_intensity=1.13,volumetric_scattering_intensity=.72).items():
        c.set_editor_property(k,v)
    scene['Open sky'].light_component.set_editor_property('intensity',1.94)
    haze=scene['Coastal haze'].get_component_by_class(u.ExponentialHeightFogComponent)
    for k,v in dict(fog_density=.020,fog_height_falloff=.17,start_distance=1100.,
                    enable_volumetric_fog=True,volumetric_fog_distance=7850.,
                    volumetric_fog_scattering_distribution=.55,volumetric_fog_extinction_scale=.38).items():
        haze.set_editor_property(k,v)
    vol=scene.get('Morning at the nets') or b.spawn(u.PostProcessVolume,'Morning at the nets')
    vol.set_editor_property('unbound',True)
    vol.set_editor_property('priority',2.)
    s=vol.get_editor_property('settings')
    settings=dict(auto_exposure_bias=.51,auto_exposure_low_percent=22.,auto_exposure_high_percent=95.,
        auto_exposure_speed_up=3.8,auto_exposure_speed_down=1.65,
        local_exposure_highlight_contrast_scale=.78,local_exposure_shadow_contrast_scale=.79,
        bloom_threshold=1.4,bloom_intensity=.17,sharpen=.27,
        film_slope=.86,film_toe=.50,film_shoulder=.245,
        color_gain_shadows=u.Vector4(.984,1.004,1.04,1.),
        color_saturation_highlights=u.Vector4(1.,1.,1.,.89),
        color_contrast=u.Vector4(1.,1.,1.,1.012),
        vignette_intensity=.32,motion_blur_amount=.11,
        lumen_scene_lighting_quality=1.5,lumen_final_gather_quality=1.65,
        lumen_scene_detail=1.28,lumen_reflection_quality=1.45)
    for k,v in settings.items():
        s.set_editor_property(k,v)
        s.set_editor_property('override_'+k,True)
    vol.set_editor_property('settings',s)
    u.log('GALILEE lighting '+str(len(settings))+' post process overrides')

def main():
    src=tools.parent/'Unreal/Content/FirstCatch/Kinneret.umap'
    backup=tools.parent/'Unreal/Saved/Kinneret-before-finish.umap'
    if not backup.exists():shutil.copy2(src,backup)
    assert level.load_level('/Game/FirstCatch/Kinneret')
    lighting()
    finish_surfaces.apply()
    if b.lib.does_asset_exist('/Game/FirstCatch/Verge/Surfaces/M_VergeSoil'):
        import verge_install
        verge_install.apply()
        if b.lib.does_asset_exist('/Game/FirstCatch/TreeGen/Surfaces/M_CourtyardLeaf'):
            import treegen_install
            treegen_install.apply()
    people_finish.apply()
    dressing.apply()
    ridge_pass.apply()
    labels=[a.get_actor_label() for a in actors.get_all_level_actors()]
    for prefix,n in [('LowerGalilee_',4),('Lane_',3),('Residents_Person',42),('LandingDress_',5),('EastBank_',0)]:
        assert sum(k.startswith(prefix) for k in labels)==n,prefix
    for name in ['Lake sun','Morning at the nets','Cumulus over the eastern hills','Submerged haze','Kinneret','Errand_Catch']:
        assert labels.count(name)==1,name
    assert level.save_current_level()
    u.log('GALILEE OK Kinneret finish '+str(len(labels))+' actors')
main()
