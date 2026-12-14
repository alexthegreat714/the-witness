"""Dedicated hand-loomed garments. Reuse the local linen pair in PeopleFinish."""
PIGMENT="""
    float3 warp=Yarn.rgb;
    float3 hue=max(Tint.rgb,0.004);
    float slub=sin(93.*Coord.x+.62*sin(2.*Coord.x+6.*Coord.y));
    float grain=.04*slub+.045*sin(31.*Coord.y+cos(7.*Coord.x));
    float dust=1.-smoothstep(9.,34.,Bind.z);
    float dye=clamp(.32+1.43*warp.r+.16*Nap.y+.097*Nap.x+grain,.60,1.49);
    float stain=.9+.075*cos(11.*Coord.y+4.*sin(4.*Coord.x))+.024*sin(47.*Coord.x);
    float3 weather=lerp(hue,float3(.25,.16,.075),dust*.26);
    return saturate(weather*dye*stain);
"""
RELIEF="""
    return normalize(float3(.88*Detail.xy+.44*Nap.xy,1.));
"""
ROUGH="""
    return saturate(.919-.188*Yarn.g);
"""
SHIFT="""
    float z=Bind.z;
    float across=Bind.y;
    float flutter=sin(Seconds*1.23+across*.065+.061*z)+.38*sin(Seconds*2.13-.22*across);
    float hem=1.-smoothstep(37.,88.,z);
    float signSide=clamp(across/15.,-1.,1.);
    float lift=lerp(LeftLift,RightLift,.5*signSide+.5);
    float weight=(1.-smoothstep(12.,76.,z))*.80;
    float sway=signSide*Swing*weight;
    float lower=sin(.063*z+Seconds*1.96)*.39;
    float3 change=float3(sway+hem*lower,.58*hem*flutter+.048*Swing*hem,lift*.40*weight);
    float side=smoothstep(8.,18.,abs(across));
    float ease=smoothstep(100.,113.,z)*(1.-smoothstep(132.,141.,z));
    change.x+=ease*(.088*flutter+.14*sin(1.58*Seconds))*(1.-side*.6);
    change.y+=ease*.074*sin(.101*z+1.58*Seconds)*signSide;
    return change;
"""
def shader(name,mat,node,link,prop,sample,vertex):
    import unreal as u
    def custom(label,code,x,y,scalar=False,**kwargs):
        inputs=[]
        for key in kwargs:
            p=u.CustomInput()
            p.set_editor_property('input_name',key)
            inputs.append(p)
        out=u.CustomMaterialOutputType.CMOT_FLOAT1 if scalar else u.CustomMaterialOutputType.CMOT_FLOAT3
        op=node('Custom',x,y,inputs=inputs,code=code,output_type=out,description=label)
        for key,v in kwargs.items():link(v,op,key)
        return op
    def tex(name,normal,y,scale):
        a=u.load_asset('/Game/FirstCatch/Finish/People/Maps/Loom'+name)
        assert a
        kind=u.MaterialSamplerType.SAMPLERTYPE_NORMAL if normal else u.MaterialSamplerType.SAMPLERTYPE_COLOR
        op=node('TextureSample',-1110,y,texture=a,sampler_type=kind)
        link(node('TextureCoordinate',-1430,y,u_tiling=scale,v_tiling=scale),op,'UVs')
        return op
    weave=tex('Color',False,-975,.64)
    normal=tex('Normal',True,-680,.64)
    nap=tex('Normal',True,-405,1.84)
    pos=node('LocalPosition',-1190,125,included_offsets=u.PositionIncludedOffsets.EXCLUDE_OFFSETS)
    coord=node('TextureCoordinate',-1430,-119)
    prop(custom('Linen and mineral dyes',PIGMENT,-534,-836,Yarn=weave,Tint=vertex,Nap=nap,Coord=coord,Bind=pos),'BASE_COLOR')
    prop(custom('Worn relief',RELIEF,-527,-485,Detail=normal,Nap=nap),'NORMAL')
    prop(custom('Linen roughness',ROUGH,-527,-226,True,Yarn=weave),'ROUGHNESS')
    prop(node('Constant',-426,-36,r=.193),'SPECULAR')
    inputs={}
    for idx,key in enumerate(('Swing','LeftLift','RightLift')):
        inputs[key]=node('ScalarParameter',-1100,520+idx*143,parameter_name=key,
                         use_custom_primitive_data=True,primitive_data_index=14+idx,default_value=0.)
    p=custom('Walking and breeze',SHIFT,-582,382,Seconds=node('Time',-1446,406),Bind=pos,**inputs)
    world=node('Transform',-230,421,transform_source_type=u.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_LOCAL,
               transform_type=u.MaterialVectorCoordTransform.TRANSFORM_WORLD)
    link(p,world,'')
    prop(world,'WORLD_POSITION_OFFSET')
