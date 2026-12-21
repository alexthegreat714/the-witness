"""Material inputs shared by the regular residents, workers and market closeups."""
PROFILE_DIR='/Game/FirstCatch/Finish/People/Surfaces'
PROFILE_NAME='SSP_GalileeSkin'
PROFILE=PROFILE_DIR+'/'+PROFILE_NAME

def skin_profile():
    import unreal as u
    import galilee_materials as m
    if m.lib.does_asset_exist(PROFILE):
        return u.load_asset(PROFILE)
    profile=m.assets.create_asset(PROFILE_NAME,PROFILE_DIR,u.SubsurfaceProfile,u.SubsurfaceProfileFactory())
    assert profile
    params=profile.get_editor_property('settings')
    # Centimetre geometry. Keep scatter short enough to retain the outline
    # of a nose, eyelids and the lip cleft even on a tight gameplay camera.
    params.set_editor_properties(dict(
        enable_burley=True,enable_mean_free_path=True,
        mean_free_path_color=u.LinearColor(1.,.39,.235,1.),mean_free_path_distance=.21,
        world_unit_scale=1.,surface_albedo=u.LinearColor(.39,.176,.111,1.),
        tint=u.LinearColor(.84,.72,.65,1.),boundary_color_bleed=u.LinearColor(.41,.29,.22,1.),
        roughness0=.83,roughness1=1.27,lobe_mix=.62))
    profile.set_editor_property('settings',params)
    assert m.lib.save_loaded_asset(profile,False)
    return profile

def skin(mat,prop,custom,uv):
    import unreal as u
    mat.set_editor_property('shading_model',u.MaterialShadingModel.MSM_SUBSURFACE_PROFILE)
    mat.set_editor_property('subsurface_profile',skin_profile())
    # Profile opacity sets the strength of the diffusion pass. Exclude enamel
    # and the oral cavity, keep the lid rims and mouth line comparatively crisp.
    prop(custom('Skin diffusion mask',diffusion,-272,-392,True,Coord=uv(0)),'OPACITY')

diffusion="""
    float2 atlas=frac(Coord.xy);
    float z=atlas.x, lateral=abs(atlas.y-.51683);
    float lidY=z-.8355-13.*(lateral-.034)*(lateral-.034);
    float lid=exp2(-abs(lidY)*310.)*(1.-smoothstep(.009,.017,abs(lateral-.034)));
    float lip=exp2(-abs(z-.909)*163.)*(1.-smoothstep(.016,.031,lateral));
    float face=smoothstep(.737,.78,z)*(1.-smoothstep(.944,.97,z))*(1.-smoothstep(.078,.11,lateral));
    float mouth=step(.857,atlas.y)*step(.75,z)*step(z,.93);
    return saturate(lerp(.48,.715,face)-.56*lid-.39*lip)*(1.-mouth);
"""

def linen(mat,prop,custom,vertex,nap):
    import unreal as u
    # Reserve cloth shading for the woven section. Leather, hair and hand
    # meshes have separate material slots and should never receive fuzz.
    mat.set_editor_property('shading_model',u.MaterialShadingModel.MSM_CLOTH)
    prop(custom('Dye on raised fibres',fuzz,-344,76,Dye=vertex),'SUBSURFACE_COLOR')
    key=next(k[3:] for k in dir(u.MaterialProperty) if k.replace('_','')=='MPCUSTOMDATA0')
    prop(custom('Linen nap',nap_amount,-338,255,True,Nap=nap),key)

fuzz='return sqrt(saturate(Dye.rgb))*float3(.53,.5,.45);'
nap_amount='return clamp(.136+.13*Nap.y+.08*abs(Nap.x),.06,.24);'

# -U on the narrow ribbons, to stretch the specular lobe down the length.
# Fade strand detail instead of leaving sub-pixel glints in the distance.
groom_finish="""
    float t=saturate(UV.y);
    float edge=saturate(4.*UV.x*(1.-UV.x));
    float phase=UV.x*38.+.66*sin(t*4.+Context.y)+Context.y;
    float resolved=1.-smoothstep(.8,3.,fwidth(phase));
    float fibre=resolved*(sin(phase)+.31*sin(phase*1.93));
    float sheen=smoothstep(.14,.58,t)*(1.-smoothstep(.74,1.,t));
    return float3(clamp(.626-.096*sheen-.052*edge+.034*fibre,.434,.71),
                  .142+.048*sheen+.016*edge,-.34-.19*sheen);
"""
resident_finish="""
    float hair=step(1.99,Coord.y);
    float2 st=frac(Coord);
    float phase=Coord.x*45.+1.2*sin(9.*Coord.y);
    float sheen=smoothstep(.08,.46,st.y)*(1.-smoothstep(.66,1.,st.y));
    float h=.61-.112*sheen+.045*sin(phase)*(1.-smoothstep(.8,3.,fwidth(phase)));
    return float3(lerp(.69,h,hair),lerp(.142,.142+.046*sheen,hair),hair*(-.32-.18*sheen));
"""

def hair(node,link,prop,finish):
    for n,(channel,key) in enumerate([('r','ROUGHNESS'),('g','SPECULAR'),('b','ANISOTROPY')]):
        mask=node('ComponentMask',-190,-100+n*124,r=channel=='r',g=channel=='g',b=channel=='b',a=False)
        link(finish,mask,'')
        prop(mask,key)
