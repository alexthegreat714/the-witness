"""Reconstruct each animation with a personal tempo and add independent eyelid movement."""
m.src=tools.parent/'ArtSource/Faces'
m.folder=folder
def shader(name,mat,node,link,prop,sample,vertex):
    def custom(label,code,x,y,**args):
        names=[]
        for key in args:
            ci=u.CustomInput();ci.set_editor_property('input_name',key);names.append(ci)
        f=node('Custom',x,y,code=code,inputs=names,output_type=u.CustomMaterialOutputType.CMOT_FLOAT3,description=label)
        for key,value in args.items():link(value,f,key)
        return f
    def uv(i):return node('TextureCoordinate',-1340,310+133*i,coordinate_index=i)
    t=node('Time',-1280,124)
    motion="""
    float id=floor((Coord.x+.2)/4.);
    float a=Seconds*(1.18+frac(id*.37)*.55)+.18*sin(Seconds*.95+id*3.)+.23*sin(.49*Seconds+id*7.8);
    float3 P=float3(U0.xy,U1.x)*sin(a)+float3(U1.y,U2.xy)*cos(a);
    P+=float3(U3.xy,U4.x)*sin(2*a)+float3(U4.y,U5.xy)*cos(2*a);
    """
    face=name in ['Young','Weathered','Elder','Woman','Dark']
    if face:
        motion+="""
        float eyephase=Seconds*(1.33+frac(.72*id)*.58)+id*1.59+.48*sin(.69*Seconds+id);
        float blink=smoothstep(.982, .99965, cos(eyephase));
        float3 morph=(Tint.rgb-.50196)*float3(2.54,1.72,3.64);
        float az=(id<1.5?.595:id<2.5?3.60:id<3.5?-1.10:id<4.5?-1.82:id<5.5?1.955:id<6.5?-1.495:-2.16);
        P+=blink*float3(morph.x*cos(az)-morph.y*sin(az),morph.x*sin(az)+morph.y*cos(az),morph.z);
        """
    prop(custom('Independent action timing',motion+'return P;',-410,650,Seconds=t,Tint=vertex,Coord=uv(0),**{'U'+str(i):uv(i+2) for i in range(6)}),'WORLD_POSITION_OFFSET')
    if face or name in ('Iris','Brow'):
        tex=sample('Color',-901,-276)
        if face:
            col={'Elder':(.67,.52,.383),'Woman':(.73,.535,.39),'Dark':(.95,.835,.733),'Weathered':(.67,.485,.344),'Young':(.73,.525,.396)}[name]
            mod=node('Constant3Vector',-842,-560,constant=u.LinearColor(*col,1))
        else:mod=vertex
        if name=='Brow':
            mat.set_editor_property('blend_mode',u.BlendMode.BLEND_MASKED)
            prop(tex,'OPACITY_MASK','A')
        pigment='return Base.rgb*ScaleCol.rgb;'
        if face:
            pigment="""
            float3 C=Base.rgb*ScaleCol.rgb;
            float2 p=frac(Coord.xy)*2050.;
            float grain=frac(52.982*frac(dot(floor(p),float2(.0671,.00584))))-.5;
            return max(C*(.95+.11*grain),0.);
            """
        prop(custom('Pigment',pigment,-375,-243,Base=tex,ScaleCol=mod,Coord=uv(0)),'BASE_COLOR')
        prop(node('Constant',-311,-12,r=.19 if name=='Iris' else .52),'ROUGHNESS')
        prop(node('Constant',-311,145,r=.36),'SPECULAR')
    elif name=='Cloth':
        fabric=u.load_asset('/Game/Harbor/Maps/FibreColor')
        tex=node('TextureSample',-865,-132,texture=fabric,sampler_type=u.MaterialSamplerType.SAMPLERTYPE_COLOR)
        prop(custom('Woven cloth','return Tint.rgb*(.41+.76*Tex.rgb);',-310,-300,Tint=vertex,Tex=tex),'BASE_COLOR')
        n=node('TextureSample',-860,148,texture=u.load_asset('/Game/Harbor/Maps/FibreNormal'),sampler_type=u.MaterialSamplerType.SAMPLERTYPE_NORMAL)
        prop(n,'NORMAL')
        prop(node('Constant',-250,310,r=.85),'ROUGHNESS')
    else:
        prop(vertex,'BASE_COLOR')
        prop(node('Constant',-250,310,r=.79),'ROUGHNESS')
for k in ['Young','Weathered','Elder','Woman','Dark','Iris','Brow','Cloth','Skin']:
    m.surface(k,k,shader)
