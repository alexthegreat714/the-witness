"""Kinneret's eastern sky. Unreal Python material and VolumetricCloud component.
See ArtSource/Sky/README.md for the reference, density units and art direction.
"""
from pathlib import Path
import sys, unreal as u
tools=Path(__file__).resolve().parent
sys.path.insert(0,str(tools))
import galilee_build as b
import galilee_materials as m
folder='/Game/FirstCatch/Sky'
target='/Game/FirstCatch/Kinneret'


def generate(name,mat,node,link,prop,sample,vertex):
    mat.set_editor_property('material_domain',u.MaterialDomain.MD_VOLUME)
    # Required in 5.9 even when the volume is already assigned on the level.
    mat.set_editor_property('used_with_volumetric_cloud',True)
    assert mat.get_editor_property('used_with_volumetric_cloud')
    mat.set_editor_property('blend_mode',u.BlendMode.BLEND_ADDITIVE)
    mat.set_editor_property('two_sided',False)
    field=m.texture('Cumulus')
    field.set_editor_property('srgb',False)
    field.set_editor_property('compression_settings',u.TextureCompressionSettings.TC_MASKS)
    field.set_editor_property('mip_gen_settings',u.TextureMipGenSettings.TMGS_NO_MIPMAPS)
    field.set_editor_property('never_stream',True)
    assert m.lib.save_loaded_asset(field,False)
    args={
        'Atlas':node('TextureObject',-1680,-440,texture=field,sampler_type=u.MaterialSamplerType.SAMPLERTYPE_MASKS),
        'Pcm':node('WorldPosition',-1630,-150),
        'Seconds':node('Time',-1650,80),
        'Wind':node('ScalarParameter',-1710,290,parameter_name='WindMetresPerSecond',default_value=12.),
        'Content':node('ScalarParameter',-1710,490,parameter_name='OpticalDensity',default_value=.038),
        'Turbulence':node('ScalarParameter',-1710,690,parameter_name='EdgeTurbulence',default_value=1.),
        'Front':node('ScalarParameter',-1710,890,parameter_name='RainFront',default_value=0.),
        'Drift':node('ScalarParameter',-1710,1090,parameter_name='WindOffsetKm',default_value=0.),
    }
    pins=[]
    for key in args:
        ci=u.CustomInput()
        ci.set_editor_property('input_name',key)
        pins.append(ci)
    expr=node('Custom',-1010,35,code=(tools/'cumulus.hlsl').read_text(),
              output_type=u.CustomMaterialOutputType.CMOT_FLOAT3,inputs=pins,description='Condensation and wind shear')
    for key,value in args.items():link(value,expr,key)
    prop(expr,'SUBSURFACE_COLOR')
    prop(node('Constant3Vector',-410,-270,constant=u.LinearColor(.998,.998,.999,1.)),'BASE_COLOR')
    advanced=node('VolumetricAdvancedMaterialOutput',-370,505,
                  ray_march_volume_shadow=True,multi_scattering_approximation_octave_count=1,ground_contribution=True)
    for i,(key,value) in enumerate([('PhaseG',.57),('PhaseG2',-.20),('PhaseBlend',.29),
                                      ('MultiScatteringContribution',.46),('MultiScatteringOcclusion',.52),
                                      ('MultiScatteringEccentricity',.40)]):
        link(node('Constant',-763,424+114*i,r=value),advanced,key)

def install():
    m.folder=folder
    m.src=tools.parent/"ArtSource/Sky"
    assert b.level.load_level(target)
    actors=b.actors.get_all_level_actors()
    old=[a for a in actors if isinstance(a,u.VolumetricCloud)]
    assert not old or (len(old)==1 and old[0].get_actor_label()=='Cumulus over the eastern hills')
    source=tools.parent/'Unreal/Content/FirstCatch/Kinneret.umap'
    import shutil
    backup=tools.parent/'Unreal/Saved/Kinneret-before-clouds.umap'
    if not backup.exists():shutil.copy2(source,backup)
    m.surface('Cumulus',None,generate)
    material=u.load_asset(folder+'/Surfaces/M_Cumulus')
    assert material
    cloud=old[0] if old else b.spawn(u.VolumetricCloud,'Cumulus over the eastern hills')
    c=cloud.get_component_by_class(u.VolumetricCloudComponent)
    c.set_material(material)
    c.set_layer_bottom_altitude(.66)
    c.set_layer_height(2.50)
    c.set_tracing_start_max_distance(48.)
    c.set_tracing_max_distance(16.)
    c.set_view_sample_count_scale(2.7)
    c.set_shadow_view_sample_count_scale(1.55)
    c.set_reflection_view_sample_count_scale(.6)
    c.set_shadow_reflection_view_sample_count_scale(.52)
    c.set_shadow_tracing_distance(3.3)
    c.set_editor_property('sky_light_cloud_bottom_occlusion',.94)
    c.set_editor_property('use_per_sample_atmospheric_light_transmittance',True)
    sun=next(a for a in actors if a.get_actor_label()=='Lake sun').light_component
    sun.set_editor_property('cast_cloud_shadows',True)
    sun.set_editor_property('cloud_shadow_extent',12.)
    sun.set_editor_property('cloud_shadow_on_surface_strength',.45)
    sun.set_editor_property('cloud_shadow_on_atmosphere_strength',.72)
    sun.set_editor_property('cloud_scattered_luminance_scale',u.LinearColor(.94,.945,.965,1))
    assert c.get_editor_property('material')==material
    sky=next(a for a in actors if isinstance(a,u.SkyLight))
    sky.light_component.set_editor_property('real_time_capture',True)
    atmosphere=next(a for a in actors if isinstance(a,u.SkyAtmosphere)).get_component_by_class(u.SkyAtmosphereComponent)
    atmosphere.set_editor_property('sky_and_aerial_perspective_luminance_factor',u.LinearColor(.63,.75,.93,1.))
    atmosphere.set_editor_property('mie_scattering_scale',.0027)
    assert b.level.save_current_level()
    u.log('GALILEE OK Cumulus '+str(c.get_editor_property('material')))

if __name__=="__main__":install()
