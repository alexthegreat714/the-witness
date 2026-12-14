"""Install the seven-pass art build on Kinneret. Run with run_shore.py."""
from pathlib import Path
import sys,unreal as u
tools=Path(__file__).resolve().parent
sys.path.insert(0,str(tools))
import galilee_build as b,galilee_materials as m
target='/Game/FirstCatch/Kinneret'
def grade():
    scene={a.get_actor_label():a for a in b.actors.get_all_level_actors()}
    sun=scene['Lake sun'].light_component
    for key,v in dict(light_source_angle=1.94,light_source_soft_angle=.4,
        temperature=5550.,intensity=3.22,indirect_lighting_intensity=1.2,
        contact_shadow_length=8.,cloud_shadow_on_surface_strength=.68,
        volumetric_scattering_intensity=.63).items():
        sun.set_editor_property(key,v)
    scene['Open sky'].light_component.set_editor_property('intensity',2.18)
    pp=scene['Morning at the nets']
    s=pp.get_editor_property('settings')
    for key,v in dict(auto_exposure_bias=-.09,auto_exposure_low_percent=38.,
        auto_exposure_high_percent=96.,auto_exposure_speed_up=3.2,auto_exposure_speed_down=1.48,
        local_exposure_highlight_contrast_scale=.64,local_exposure_shadow_contrast_scale=.75,
        film_slope=.835,film_toe=.495,film_shoulder=.29,sharpen=.19,
        bloom_intensity=.115,bloom_threshold=1.68,vignette_intensity=.26,
        color_gain_shadows=u.Vector4(.979,1.,1.048,1.),
        color_gain_highlights=u.Vector4(1.,.993,.977,.9),
        color_saturation_highlights=u.Vector4(1.,1.,1.,.82),
        color_contrast=u.Vector4(1.,1.,1.,1.02)).items():
        s.set_editor_property(key,v)
        s.set_editor_property('override_'+key,True)
    pp.set_editor_property('settings',s)
    u.log("CHECK dawn exposure and soft shadows")
def run():
    import clouds,lake_surface,finish_surfaces,shore_botany,cast_life
    base=m.folder,m.src
    clouds.install()
    m.folder='/Game/FirstCatch/Water'
    m.surface('Lake',None,lake_surface.shader)
    m.folder=finish_surfaces.FOLDER
    m.src=tools.parent/'ArtSource/Finish'
    for name in ['Masonry','Timber','Limewash','Shell','Hull','Canvas']:
        m.surface(name,None,finish_surfaces.shader)
    m.folder,m.src=base
    grade()
    cast_life.install()
    shore_botany.apply()
    m.folder,m.src=base
    import village_detail
    village_detail.apply()
    labels=[a.get_actor_label() for a in b.actors.get_all_level_actors()]
    for label in ['Lake sun','Cumulus over the eastern hills','Kinneret','Morning at the nets','Errand_Catch']:
        assert labels.count(label)==1,label
    assert b.level.save_current_level()
    u.log('CHECK seven installed '+str(len(labels))+' actors')
run()
