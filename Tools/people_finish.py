"""Unreal Python for Kinneret alone. Run people_maps.py once before this bake."""
from pathlib import Path
import pickle
import unreal as u
import galilee_build as b
import galilee_materials as m

source=Path(__file__).resolve().parents[1]/'ArtSource/PeopleFinish'
folder='/Game/FirstCatch/Finish/People'
skin={'Young':(.55,.384,.294),'Weathered':(.494,.322,.25),
      'Woman':(.589,.392,.302),'Dark':(.77,.624,.526),'Elder':(.512,.36,.28)}
def shader(name,mat,node,link,prop,sample,vertex,performance=None):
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
    def constant(value,k,y):
        prop(node('Constant',-380,y,r=value),k)
    def uv(i):return node('TextureCoordinate',-1380,412+131*i,coordinate_index=i)
    def tex(c,norm=False,tiling=None):
        asset=u.load_asset(c) if c.startswith('/') else m.texture(c)
        assert asset,c
        st=u.MaterialSamplerType.SAMPLERTYPE_NORMAL if norm else u.MaterialSamplerType.SAMPLERTYPE_COLOR
        t=node('TextureSample',-965,-670 if norm else -265,texture=asset,sampler_type=st)
        if tiling:
            link(node('TextureCoordinate',-1320,-695,u_tiling=tiling,v_tiling=tiling),t,'UVs')
        return t
    # Preserve the timing and basis packing in cast_shaders, including head orientation.
    code="""
        float id=floor((Coord.x+.2)/4.);
        float a=Seconds*(1.18+frac(id*.37)*.55)+.18*sin(Seconds*.95+id*3.)+.23*sin(.49*Seconds+id*7.8);
        float3 P=float3(U0.xy,U1.x)*sin(a)+float3(U1.y,U2.xy)*cos(a);
        P+=float3(U3.xy,U4.x)*sin(2*a)+float3(U4.y,U5.xy)*cos(2*a);
    """
    if name in skin:
        code+="""
        float eyephase=Seconds*(1.33+frac(.72*id)*.58)+id*1.59+.48*sin(.69*Seconds+id);
        float blink=smoothstep(.982,.99965,cos(eyephase));
        float3 morph=(Tint.rgb-.50196)*float3(2.54,1.72,3.64);
        float az=(id<1.5?.595:id<2.5?3.60:id<3.5?-1.10:id<4.5?-1.82:id<5.5?1.955:id<6.5?-1.495:-2.16);
        P+=blink*float3(morph.x*cos(az)-morph.y*sin(az),morph.x*sin(az)+morph.y*cos(az),morph.z);
        """
    if performance:
        performance(name,node,link,prop,vertex,custom,uv)
    else:
        prop(custom('Gesture and eyelids',code+'return P;',-524,810,
            Seconds=node('Time',-1245,230),Coord=uv(0),Tint=vertex,
            **{'U'+str(k):uv(k+2) for k in range(6)}),'WORLD_POSITION_OFFSET')
    if name in skin:
        base=tex('/Game/FirstCatch/Maps/'+name+'Color')
        swatch=node('Constant3Vector',-1153,-464,constant=u.LinearColor(*skin[name],1))
        # The source maps are already in sRGB. Keep tint and absorption in linear space.
        # MPFB's UV atlas uses U from brow to chin and V across the face.
        # Keep the finger and arm islands unmasked. Blush, roughness and
        # incidental shadow stay attached to the head through every pose.
        grain=tex('DermisNormal',True,2.)
        pigment=custom('Complexion, lid crease and undercut',"""
        float3 c=saturate(Base.rgb*Dye.rgb);
        float2 st=frac(Coord);
        float2 p=float2(abs(st.y-.51683),st.x);
        float2 lid=(p-float2(.034,.836))*float2(41.,64.);
        float2 cheek=(p-float2(.048,.869))*float2(34.,46.);
        float2 lip=(p-float2(0.,.914))*float2(42.,105.);
        float2 nose=(p-float2(.009,.888))*float2(81.,167.);
        float blush=exp2(-dot(cheek,cheek));
        float shade=exp2(-dot(lid,lid))*.32+.23*exp2(-dot(nose,nose));
        float mouth=exp2(-dot(lip,lip));
        float fleck=clamp(Grain.y*.52+Grain.x*.38,-.078,.076);
        float warm=blush*.38+mouth*.85;
        float3 pigment=lerp(float3(1.,.96,.93),float3(.95,.60,.54),warm);
        float weight=saturate(dot(c,float3(1.,2.4,.6)));
        return c*pigment*(1.-shade)*(.59+.215*weight+fleck);
        """,-637,-473,Base=base,Dye=swatch,Coord=uv(0),Grain=grain)
        if performance:
            pigment=custom('Oral cavity and orbital shading',"""
            // MPFB's oral UV island is split from the cheeks at the lip seam.
            float2 uvLocal=frac(Coordinates);
            float interior=step(.857,uvLocal.y)*step(.75,uvLocal.x)*step(uvLocal.x,.93);
            float occlusion=interior*Portrait;
            float3 skin=C.rgb*(1.-.15*Eye.x*Portrait);
            // Distance to the landmarks in face atlas coordinates, kept off the oral island.
            float z=uvLocal.x, lateral=uvLocal.y-.51683, side=abs(lateral);
            float zone=Portrait*(1.-smoothstep(.092,.115,side))*smoothstep(.74,.791,z)*(1.-smoothstep(.936,.969,z));
            float maturity=Role==2?.84:(Role==3?.96:(Role==5?.14:.64));
            float t=side-.034;
            float arc=z-.846+.009*saturate(t*t*1880.);
            float below=(1.-smoothstep(.014,.025,abs(t)))*exp2(-abs(arc)*222.);
            float bridge=side-.016-.52*(z-.886)+6.*(z-.899)*(z-.899);
            float cheekFold=exp2(-abs(bridge)*525.)*smoothstep(.884,.893,z)*(1.-smoothstep(.912,.925,z));
            float browBand=z-.802+side*side*.86+.0005*sin(lateral*154.);
            float furrow=(exp2(-abs(browBand)*820.)+.65*exp2(-abs(browBand+.007)*915.))*(1.-smoothstep(.013,.051,side));
            float folds=(below*.19+cheekFold*.17+furrow*.10)*maturity;
            float2 seed=frac(uvLocal*float2(223.,287.));
            float2 cell=floor(uvLocal*float2(223.,287.))+Role;
            float3 h=frac(cell.xyx*float3(.1031,.1030,.0973));
            h+=dot(h,h.yzx+33.33);
            float fleck=frac((h.x+h.y)*h.z);
            float spot=smoothstep(.854,.99,fleck)*(1.-smoothstep(.06,.37,length(seed-.5)));
            float dusk=smoothstep(.884,.92,z)*(1.-exp2(-abs(side)*35.));
            float3 chin=(Role==5 || Role==4) ? float3(.84,.90,.95):float3(1.,1.,1.);
            float3 detail=(1.-folds)*(1.-spot*float3(.16,.23,.26))*lerp(1.,chin,dusk);
            float grey=dot(skin,float3(.24,.66,.10));
            skin=lerp(skin,grey,.16*Portrait)*lerp(1.,detail,zone)*lerp(1.,float3(.48,.627,.76),saturate(Clerk));
            float3 inner=lerp(float3(.025,.005,.005),float3(.16,.119,.09),saturate(Mask.y));
            // Enamel shares the oral material. Its small diffuse return keeps
            // the incisors readable even with indirect light occluded.
            float teeth=step(.99,Mask.x)*saturate(Mask.y);
            inner=lerp(inner,float3(.52,.434,.331),teeth);
            return lerp(skin,inner,occlusion);
            """,-402,-450,C=pigment,Coordinates=uv(0),Mask=uv(1),Eye=uv(2),
                Portrait=node('ScalarParameter',-1110,2550,parameter_name='Market',use_custom_primitive_data=True,primitive_data_index=7,default_value=0.),
                Clerk=node('ScalarParameter',-1110,2750,parameter_name='Sunlight',use_custom_primitive_data=True,primitive_data_index=9,default_value=0.),
                Role=node('ScalarParameter',-1110,2950,parameter_name='CastIndex',use_custom_primitive_data=True,primitive_data_index=10,default_value=0.))
        prop(pigment,'BASE_COLOR')
        mat.set_editor_property('shading_model',u.MaterialShadingModel.MSM_SUBSURFACE)
        prop(custom('Warm transmitted light','return C.rgb*float3(.36,.168,.085);',
                    -257,-575,C=pigment),'SUBSURFACE_COLOR')
        # High opacity keeps transmission on thin contours.
        constant(.974,'OPACITY',-385)
        prop(custom('Skin relief','return normalize(float3(Grain.xy*.81,Grain.z));',
                    -263,-645,Grain=grain),'NORMAL')
        prop(custom('Diffuse and oily regions',"""
            float2 region=(frac(Coord)-float2(.858,.517))*float2(26.,48.);
            return clamp(.68-.20*Base.r-.10*exp2(-dot(region,region))+.48*Grain.y,.39,.74);
            """,-338,-192,True,Base=base,Grain=grain,Coord=uv(0)),'ROUGHNESS')
        constant(.205,'SPECULAR',-72)
    elif name=='Iris':
        # Shade the upper sclera under the lid. Two UV islands on the brown-eye atlas.
        base=tex('/Game/FirstCatch/Maps/IrisColor')
        prop(custom('Upper lid occlusion',"""
            float2 uv=frac(Coord);
            float2 d=uv-(uv.x>uv.y?float2(.706,.297):float2(.292,.711));
            float radius=length(d);
            float lamina=.42+.58*smoothstep(-.117,.055,d.y);
            float edge=smoothstep(.093,.106,radius);
            float theta=atan2(d.y,d.x+.000001);
            float ray=.84+.11*sin(theta*57.+4.*sin(theta*9.))+.08*sin(theta*83.+radius*31.);
            float3 iris=Base.rgb*float3(.52,.56,.51)+ray*float3(.086,.046,.017);
            iris=lerp(float3(.006,.004,.003),iris,smoothstep(.033,.041,radius));
            float3 white=max(Base.rgb,float3(.236,.216,.203))*float3(.44,.41,.40);
            float3 globe=lerp(iris,white,edge)*(1.-.59*exp2(-pow(abs(radius-.094)*93.,2.)));
            return globe*lamina;
        """,-438,-274,Base=base,Coord=uv(0)),'BASE_COLOR')
        prop(custom('Reflected horizon in cornea',"""
            float2 uv=frac(Coord);
            float2 d=uv-(uv.x>uv.y?float2(.706,.297):float2(.292,.711));
            d.x*=uv.x>uv.y?-1.:1.;
            float2 glint=(d-float2(-.037,-.027))*float2(85.,103.);
            float2 sky=(d-float2(0.,-.043))*float2(10.,26.);
            float flare=exp2(-dot(glint,glint));
            return float3(.94,.96,1.)*(.046*flare+.00072*exp2(-dot(sky,sky))+.00024*smoothstep(.09,.12,length(d)));
        """,-464,36,Coord=uv(0)),'EMISSIVE_COLOR')
        constant(.255,'ROUGHNESS',-64)
        constant(.22,'SPECULAR',62)
    elif name=='Brow':
        base=tex('/Game/FirstCatch/Maps/BrowColor')
        mat.set_editor_property('blend_mode',u.BlendMode.BLEND_MASKED)
        prop(base,'OPACITY_MASK','A')
        prop(custom('Brow pigment','return Tint.rgb*(.45+.47*Base.rgb);',
                    -450,-202,Base=base,Tint=vertex),'BASE_COLOR')
        constant(.74,'ROUGHNESS',-44)
        constant(.18,'SPECULAR',71)
    elif name=='Cloth':
        fabric=tex('LoomColor')
        nap=tex('LoomNormal',True,2.75)
        prop(custom('Thread relief','return normalize(float3(N.xy+.39*D.xy,N.z));',
             -260,-621,N=tex('LoomNormal',True),D=nap),'NORMAL')
        prop(custom('Woven linen and worn hems',"""
            float3 dyed=Tint.rgb;
            float id=floor((Coord.x+.2)*.25);
            float weather=smoothstep(.54,1.5,Coord.y)*.058;
            float3 cloth=dyed*(.22+.93*Weave.rgb);
            float tension=cos(12.*Coord.y+1.8*sin(Coord.x*8.+id));
            float slub=clamp(.4*Nap.x+.3*Nap.y,-.09,.09);
            float warp=sin(32.*Coord.x+2.*sin(Coord.y*4.+id));
            float basting=sin(62.*Coord.y+3.*warp);
            cloth*=.96+weather+.043*tension+slub+.055*warp+.022*basting;
            cloth*=lerp(float3(.81,.74,.66),float3(1.,1.,1.),smoothstep(.22,.58,Coord.y));
            float ash=dot(cloth,float3(.2126,.7152,.0722));
            return max(0.,lerp(cloth,ash.xxx,.061));
        """,-447,-380,Weave=fabric,Tint=vertex,Coord=uv(0),Nap=nap),'BASE_COLOR')
        prop(custom('Yarn roughness','return saturate(.919-.184*W.g);',
                    -472,-179,True,W=fabric),'ROUGHNESS')
        constant(.186,'SPECULAR',-44)
    else:
        # This slot holds geometric hair cards, leather sandals, net and calves.
        # The geometric locks are above the sash. Keep detail in their own UVs.
        wp=node('WorldPosition',-1103,-244)
        prop(custom('Greys and shaded roots',"""
            float hair=smoothstep(119.,139.,Position.z);
            float2 st=frac(Coord);
            float phase=19.*Coord.x+1.42*sin(7.*Coord.y);
            float fiber=phase*4.3+sin(st.y*17.+phase*.51);
            float comb=.52+.26*sin(phase)+.15*cos(2.7*phase+st.y)+.16*sin(fiber);
            float3 c=Tint.rgb;
            float3 root=c*(.31+.49*comb+.14*st.y)*float3(.93,.89,.82);
            return lerp(c*float3(.78,.74,.74),root,hair);
        """,-440,-268,Position=wp,Tint=vertex,Coord=uv(0)),'BASE_COLOR')
        constant(.694,'ROUGHNESS',-34)
        constant(.142,'SPECULAR',90)

def apply():
    old=(m.folder,m.src)
    try:
        m.folder,m.src=folder,source
        materials={}
        for key in (*skin,'Iris','Brow','Cloth','Skin'):
            m.surface(key,None,shader)
            materials[key]=u.load_asset(folder+'/Surfaces/M_'+key)
            assert materials[key]
        actors=[a for a in b.actors.get_all_level_actors() if a.get_actor_label().startswith('Residents_Person')]
        assert len(actors)==42,len(actors)
        cloth_count=0
        for actor in actors:
            label=actor.get_actor_label()
            name=label.split('_')[-1]
            actor.modify()
            c=actor.static_mesh_component
            c.modify()
            if name=='Cloth':
                # Reuse matching actor, root and SM_Person prefix for native posture code.
                i=int(label.split('_')[1][6:])
                path=folder+'/Meshes/SM_Person%d_Retouched_Cloth'%i
                with (source/f'robe{i}.bin').open('rb') as f:
                    data,anim=pickle.load(f)
                sm=b.mesh('Retouched_Cloth',data,path,anim)
                sm.set_material(0,materials[name])
                assert b.lib.save_loaded_asset(sm,False)
                c.set_static_mesh(sm)
                c.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
                cloth_count+=1
            c.set_material(0,materials[name])
            assert c.get_material(0)==materials[name]
        assert cloth_count==7
        u.log('GALILEE OK PeopleFinish 42 parts, 7 draped garments and 9 materials')
    finally:m.folder,m.src=old
