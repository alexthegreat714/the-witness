"""Single Layer Water with gravity waves, a moving wake and two oar impacts."""
import unreal as u
import lake_waves
import galilee_materials as m

def shader(name,mat,node,link,prop,sample,vertex):
    def custom(label,code,x,y,**args):
        inputs=[]
        for key in args:
            i=u.CustomInput()
            i.set_editor_property('input_name',key)
            inputs.append(i)
        f=node('Custom',x,y,code=code,inputs=inputs,output_type=u.CustomMaterialOutputType.CMOT_FLOAT3,description=label)
        for key,value in args.items():link(value,f,key)
        return f
    uv=node('TextureCoordinate',-1750,110,coordinate_index=0)
    if name=='Immersion':
        mat.set_editor_property('material_domain',u.MaterialDomain.MD_POST_PROCESS)
        mat.set_editor_property('blendable_location',u.BlendableLocation.BL_SCENE_COLOR_AFTER_TONEMAPPING)
        src=node('SceneTexture',-1190,-300,scene_texture_id=u.SceneTextureId.PPI_POST_PROCESS_INPUT0)
        depth=node('SceneTexture',-1180,180,scene_texture_id=u.SceneTextureId.PPI_SCENE_DEPTH)
        prop(custom('Light loss below the surface',"""
        float3 C=Scene.rgb;
        if(Eye.z>-44.)return C;
        float range=max(0.,DepthData.r-36.);
        float3 tau=exp(-range*float3(.0035,.0018,.0021));
        float3 haze=float3(.088,.222,.187);
        float3 light=float3(.27,.41,.31)*pow(saturate(Ray.z*-.99),2.);
        return C*tau+(haze+light)*(1.-tau);
        """,-680,-120,Scene=src,DepthData=depth,Eye=node('CameraPositionWS',-1520,480),
               Ray=node('CameraVectorWS',-1500,720)),'EMISSIVE_COLOR')
        return
    if name!='Lake':
        w=node('WorldPosition',-1650,450)
        t=node('Time',-1650,320)
        args=dict(Tint=vertex,Pos=w,Seconds=node('ScalarParameter',-1810,154,
                  parameter_name='LakeTime',default_value=0.),
                  SunWater=node('VectorParameter',-1840,676,parameter_name='SunWater',
                                default_value=u.LinearColor(.25,-.20,.7,1.)))
        if name!='Botanical':
            tex=u.load_asset('/Game/Galilee/Maps/'+name+'Color')
            args['Stone']=node('TextureSample',-1580,-250,texture=tex,sampler_type=u.MaterialSamplerType.SAMPLERTYPE_COLOR)
            norm=u.load_asset('/Game/Galilee/Maps/'+name+'Normal')
            prop(node('TextureSample',-810,410,texture=norm,sampler_type=u.MaterialSamplerType.SAMPLERTYPE_NORMAL),'NORMAL')
        else:
            prop(custom('Weed sway',"""
            float s=sin(Seconds*1.66+Pos.x*.016+Pos.y*.026);
            return float3(9*s,6*sin(Seconds+Pos.x*.044),1.2*s)*Coord.y*Coord.y;
            """,-670,640,Pos=w,Seconds=t,Coord=uv),'WORLD_POSITION_OFFSET')
        lit=custom('Refracted sunlight',"""
            // Reverse-project the sun through the water column to sample the
            // wave field. Depth in cm. Shallow ripples lose contrast offshore.
            float depth=max(0.,-32.-Pos.z);
            float2 p=Pos.xy+SunWater.xy*depth;
            float T=Seconds, angle=0., height=0.;
            float2 slope=0.;
            """+lake_waves.shader()+"""
            float2 q=(p+slope*min(140.,depth)*.71)*.051;
            float2 v=q+.63*sin(q.yx*1.37+T*.84)+.36*cos(q.xy*1.62-T*.7);
            float lineA=abs(.5*sin(v.x+v.y+T*.72)+.52*cos(v.x*.72-v.y*1.2-T*.5));
            float lineB=abs(.6*sin(v.y*1.73-T*.74)+.43*cos(v.x*1.6+T*.8));
            float contrast=smoothstep(1.,28.,depth)*(1.-smoothstep(80.,295.,depth));
            float focus=exp(-14.*min(lineA,lineB))*contrast*SunWater.z;
            float3 pigment=Tint.rgb"""+("*Stone.rgb" if name!='Botanical' else "")+""";
            return pigment*(.74+1.54*focus)*lerp(float3(.78,.82,.69),float3(.18,.53,.45),smoothstep(70.,500.,-Pos.z));
            """,-750,-140,**args)
        prop(lit,'BASE_COLOR')
        prop(custom('Blue green fill','return C * float3(.020,.054,.044) * Day.z;',-320,-410,C=lit,Day=args['SunWater']),'EMISSIVE_COLOR')
        prop(node('Constant',-370,155,r=.69),'ROUGHNESS')
        return
    mat.set_editor_property('shading_model',u.MaterialShadingModel.MSM_SINGLE_LAYER_WATER)
    mat.set_editor_property('tangent_space_normal',False)
    def vec(key,n,x=0,y=0,z=0):
        return node('VectorParameter',-1740,325+n*156,parameter_name=key,default_value=u.LinearColor(x,y,z,1))
    timer=node('ScalarParameter',-1750,-130,parameter_name='LakeTime',default_value=0.)
    args=dict(PatchUV=uv,T=timer,Hull=vec('Hull',0,2360,0,0),Flow=vec('Flow',1))
    for i in range(10):args['P'+str(i)]=vec('Trail'+str(i),2+i,2360,0,0)
    for i in range(4):args['Hit'+str(i)]=vec('Splash'+str(i),12+i,0,0,-100)
    # Find the nearest point on the boat's actual track. Leave old foam behind on turns.
    pre="""
    float2 p=128.*PatchUV.xy;
    float shore=1836.+68.*sin(p.y*.005)+43.*sin(p.y*.012);
    float depth=smoothstep(-90.,880.,p.x-shore);
    float height=0., angle=0.;
    float2 slope=float2(0.,0.);
    """+lake_waves.shader()+"""
    // Keep this wave packet in phase with FLake's four hull samples.
    float gust=Flow.z;
    float crossA=.013*p.x-.007*p.y-3.81*T;
    float crossB=.004*p.x+.023*p.y-4.79*T+.62;
    height+=gust*(9.*sin(crossA)+3.7*sin(crossB));
    slope+=gust*(float2(.117,-.063)*cos(crossA)+float2(.0148,.0851)*cos(crossB));
    float shoal=.22+.78*depth;
    slope*=shoal;
    height*=shoal;
    float2 fwd=float2(cos(Hull.z),sin(Hull.z));
    float2 right=float2(-fwd.y,fwd.x);
    float2 rel=p-Hull.xy;
    float along=dot(rel,fwd), beam=dot(rel,right);
    float dist2=1.e10, age=0., amount=0.;
    float2 delta=0.;
    float churn=0.;
    float3 trail[10]={P0,P1,P2,P3,P4,P5,P6,P7,P8,P9};
    [unroll] for(int i=0;i<9;i++){
        float2 seg=trail[i+1].xy-trail[i].xy;
        float s=saturate(dot(p-trail[i].xy,seg)/max(.001,dot(seg,seg)));
        float2 gap=p-(trail[i].xy+s*seg);
        float r2=dot(gap,gap);
        if(r2<dist2){
            age=(i==0?s*Flow.y:Flow.y+(i-1+s)*.48);
            delta=gap; dist2=r2;
            amount=lerp(trail[i].z,trail[i+1].z,s);
        }
    }
    float dist=sqrt(max(.001,dist2));
    float2 radial=delta/dist;
    float k=dist-79.-age*112.;
    float fade=amount*(1.-smoothstep(.35,3.84,age))*smoothstep(-151.,-32.,-along+age*140.);
    float ridge=exp(-abs(k)*.013)*fade;
    float white=fade*exp(-abs(k)*.046);
    float core=fade*exp(-dist/(60.+age*43.))*smoothstep(65.,215.,-along+age*42.);
    float a=k*.062;
    height+=5.6*ridge*cos(a);
    slope-=radial*.32*ridge*sin(a);
    float bow=abs(beam)-max(0.,.53*(213.-along));
    float envelope=Flow.x*smoothstep(-180.,90.,along)*(1.-smoothstep(185.,246.,along))*exp(-.032*abs(bow));
    height+=6.*envelope;
    slope-=.19*sign(bow)*envelope*(right*sign(beam)+fwd*.53);
    float3 strikes[4]={Hit0,Hit1,Hit2,Hit3};
    [unroll] for(int j=0;j<4;j++){
        float life=T-strikes[j].z;
        float2 d=p-strikes[j].xy;
        float r=max(.01,length(d));
        float v=r-126.*life;
        float amp=saturate(1.-life*.47)*exp(-abs(v)*.024);
        height+=3.0*amp*cos(.135*v);
        slope-=.36*amp*sin(.135*v)*d/r;
        churn+=amp+1.3*saturate(1.-life*1.3)*exp(-.022*r);
    }
    """
    prop(custom('Displaced surface and hull clearance',pre+"""
    float inside=length(float2(along/189.,beam/55.));
    height-=25.*(1.-smoothstep(.75,1.08,inside));
    return float3(0.,0.,height);
    """,-900,1100,**args),'WORLD_POSITION_OFFSET')
    packed=custom('Wave gradients and bubbles',pre+"""
    float2 q=p*.032;
    float2 warp=q+.6*sin(q.yx+T*.85)+.36*sin(.56*q.xy-T*.8);
    float micro=sin(3.1*warp.x+1.1*warp.y+T*6.2)+.5*cos(6.3*warp.y-3.*warp.x+T*7.3);
    float grain=sin(warp.y*2.6-warp.x*1.7-T*4.)+.49*cos(q.x*6.7+q.y*4.2+T*7.);
    float crests=gust*depth*smoothstep(5.,17.,height+grain*2.)*smoothstep(.06,.24,length(slope));
    float rough=.031+.044*gust+.079*(core+envelope+white+churn);
    float ripple=1.-smoothstep(930.,8600.,length(Eye.xy-p));
    slope+=ripple*(rough*float2(micro,grain)+float2(.038,-.013)*cos(q.x*1.21-.39*q.y+.6*grain+T*3.93));
    float lace=exp(-.061*abs(p.x-shore+height*6.+grain*8.))*(.26+.18*sin(T*2.7+warp.y));
    float noise=saturate(.55+.26*grain+.19*micro+.16*cos(warp.x*7.+warp.y*9.-T*3.));
    float bubbles=frac(52.982*frac(dot(floor(p*.47),float2(.0671,.00584))));
    float foam=saturate(lace+.79*white+.74*envelope+.34*core+.55*churn+.76*crests);
    float patches=smoothstep(.31,.92,noise*.81+.25*bubbles);
    return float3(slope,saturate(foam*(.15+.94*patches)));
    """,-984,150,Eye=node('CameraPositionWS',-1730,2600),**args)
    prop(custom('World normal','return normalize(float3(-V.xy,1));',-436,272,V=packed),'NORMAL')
    prop(custom('Aerated crests','return lerp(float3(.002,.013,.014),float3(.52,.69,.64),V.z);',-510,-440,V=packed),'BASE_COLOR')
    for index,(name,offset,gain) in enumerate([('ROUGHNESS',.085,.53),('OPACITY',.013,.87)]):
        l=custom(name.title(),f'return float3({offset}+V.z*{gain},0.,0.);',-670,-222+index*708,V=packed)
        mask=node('ComponentMask',-225,-250+index*740,r=True,g=False,b=False,a=False)
        link(l,mask,'')
        prop(mask,name)
    # F0 at a fresh water boundary is close to 2%.
    prop(node('Constant',-200,70,r=.255),'SPECULAR')
    output=node('SingleLayerWaterMaterialOutput',-298,875)
    for j,(pin,col) in enumerate([('ScatteringCoefficients',(.00023,.00060,.00064)),
                                  ('AbsorptionCoefficients',(.0105,.0052,.0054)),
                                  ('ColorScaleBehindWater',(.88,1.,.93))]):
        link(node('Constant3Vector',-683,804+j*182,constant=u.LinearColor(*col,1)),output,pin)
    link(node('Constant',-671,1380,r=.43),output,'PhaseG')

def create(folder):
    m.folder=folder
    for label in ['Lake','Botanical','Shore','Rock','Immersion']:
        m.surface(label,None,shader)

def underwater():
    import galilee_build as b
    volumes=[a for a in b.actors.get_all_level_actors() if a.get_actor_label()=='Submerged haze']
    if volumes:return
    vol=b.spawn(u.PostProcessVolume,'Submerged haze')
    vol.set_editor_property('unbound',True)
    fog=u.load_asset('/Game/FirstCatch/Water/Surfaces/M_Immersion')
    assert fog
    vol.add_or_update_blendable(fog,1.)
