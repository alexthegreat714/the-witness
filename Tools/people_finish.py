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
    if performance:
        performance(name,node,link,prop,vertex,custom,uv)
    else:
        import resident_joint as joint
        joint.resident(name,skin,node,link,prop,vertex,custom,uv,u)
    if name in skin:
        base=tex('/Game/FirstCatch/Maps/'+name+'Color')
        swatch=node('Constant3Vector',-1153,-464,constant=u.LinearColor(*skin[name],1))
        # The full body atlas gives the face only ~300 texels across. Keep
        # the original complexion and layer two mip-filtered scales of relief.
        grain=tex('DermisNormal',True,2.)
        fine=tex('DermisNormal',True,5.93)
        def control(name,index,y):
            return node('ScalarParameter',-1730,y,parameter_name=name,
                        use_custom_primitive_data=True,primitive_data_index=index,default_value=0.)
        role=control('CastIndex',10,2950) if performance else node('Constant',-1600,2950,r=0.)
        pigment=custom('Malar flush and mottled melanin',"""
        float2 st=frac(Coord);
        float2 p=float2(abs(st.y-.51683),st.x);
        float2 lid=(p-float2(.034,.836))*float2(43.,78.);
        float2 cheek=(p-float2(.046,.868))*float2(33.,46.);
        float2 lip=(p-float2(0.,.909))*float2(48.,113.);
        float2 nose=(p-float2(.009,.879))*float2(91.,141.);
        float blush=exp2(-dot(cheek,cheek));
        float socket=exp2(-dot(lid,lid));
        float mouth=exp2(-dot(lip,lip));
        float gold=exp2(-dot(nose,nose));
        float area=smoothstep(.737,.78,p.y)*(1.-smoothstep(.944,.97,p.y))*(1.-smoothstep(.078,.11,p.x));
        float3 c=saturate(Base.rgb*Dye.rgb);
        float weight=saturate(dot(c,float3(1.,2.4,.6)));
        float shade=.265*socket+.16*gold;
        float3 pigment=lerp(float3(1.,.97,.94),float3(.97,.64,.55),mouth*.8+blush*.39+.21*gold);
        // Random, stationary offsets on each face. Filter distant pores
        // and vary both the size and darkness of individual sun marks.
        float2 a=st*float2(297.,316.)+Role*float2(2.27,72.48);
        float2 cell=floor(a);
        float3 h=frac(cell.xyx*float3(.1031,.103,.0973));
        h+=dot(h,h.yzx+33.33);
        h=frac((h.xxy+h.yxx)*h.zyx);
        float2 r=frac(a)-(.22+.56*h.xy);
        float rad2=dot(r,r);
        float aa=1.-smoothstep(.35,1.05,max(fwidth(a.x),fwidth(a.y)));
        float mark=smoothstep(.801,.96,h.z)*exp2(-rad2*(42.-25.*h.x))*aa;
        float sun=.34+.72*blush+.32*gold;
        float spotContrast=Role==4?.92:(Role==5?.71:1.);
        float2 mottling=clamp(Grain.xy*6.,-.8,.8);
        float micro=clamp(Fine.x*.78+Fine.y*.26,-.095,.095);
        float3 detail=1.+micro+float3(.044,.066,.058)*mottling.x
                     +float3(.025,-.015,-.024)*mottling.y;
        detail*=1.-mark*sun*spotContrast*float3(.29,.41,.46);
        float3 warmth=float3(1.,.916,.9)+float3(.032,.046,.042)*mottling.y;
        detail*=lerp(float3(1.,1.,1.),warmth,saturate(.64*blush+.56*gold+.25*socket));
        // Preserve uneven colour at conversation distance. Small red and olive
        // shifts stay in UV space as the head turns. Use broad forms for the
        // shadow at the temples and the transition from jaw to throat.
        float2 field=st*float2(109.,87.)+mottling*.17+Role*1.31;
        float mottles=.48*sin(field.x*3.1+sin(field.y*4.)) * cos(2.2*field.y)
                     +.31*sin(field.y*6.6+field.x*4.1)+.21*mottling.x;
        float edge=smoothstep(.052,.094,p.x)*(1.-smoothstep(.851,.92,p.y));
        float chin=smoothstep(.926,.958,p.y);
        float3 warm=(1.+mottles*float3(.079,.033,-.022))*(1.-.109*edge-.12*chin);
        float3 surface=c*pigment*(1.-shade)*(.59+.215*weight)*lerp(1.+micro*.33,detail*warm,area);
        float value=dot(surface,float3(.23,.67,.10));
        return lerp(surface,value.xxx,.14*area+.043)*float3(.965,.993,1.018);
        """,-637,-473,Base=base,Dye=swatch,Coord=uv(0),Grain=grain,Fine=fine,Role=role)
        if performance:
            smile=control('Corner',2,3170)
            tension=control('BrowLift',3,3360)
            squint=control('LidTone',12,3550)
            jaw=control('Jaw',0,4090)
            rounding=control('Roundness',1,4240)
            # Signed slopes for the skin normal and attenuation at the
            # crease bottom come from one set of expression-space curves.
            folds=custom('Expression folds and eyelid relief',"""
            float2 a=frac(Coord);
            float z=a.x, v=a.y-.51683, s=abs(v);
            float t=s-.034;
            float cover=smoothstep(.759,.782,z)*(1.-smoothstep(.919,.928,z))*(1.-smoothstep(.071,.09,s));
            float mature=Role==2?.93:(Role==3?1.:(Role==4?.87:(Role==5?.24:.53)));
            float side=sign(v);
            float width=max(fwidth(z),fwidth(v));
            float fade=1.-smoothstep(.00065,.0026,width);
            float pull=saturate(Smile*1.3+.16*side*LipSide+Squint*.8);
            float furrow=saturate(abs(Tension+.63*side*BrowSide)*1.75);
            float eye=saturate(Squint*4.+.46*pull);
            float waves=.00069*sin(148.*v+Role)+.00032*sin(397.*v+2.*Role);
            float brow=z-.797+1.07*v*v+waves;
            float lower=z-.8495+15.*t*t+.0004*sin(298.*v+1.36);
            float flank=s-.0164-.62*(z-.882)+11.*(z-.901)*(z-.901)+waves*.44;
            float corner=z-.838-.32*(s-.047)+waves*.6;
            float frown=s-.0065-.205*(.817-z)+waves*.5;
            float4 d=float4(brow,brow+.0086,lower,corner)*float4(890.,1125.,737.,850.);
            float4 g=exp2(-d*d);
            float4 amount=float4((.16+.74*furrow)*(1.-smoothstep(.015,.055,s)),
                 (.092+.57*furrow)*(1.-smoothstep(.008,.047,s)),
                 (.37+.48*eye)*(1.-smoothstep(.008,.019,abs(t))),
                 (.18+.54*eye)*exp2(-abs(s-.053)*166.));
            float4 use=g*amount;
            float4 e=float4(flank,frown,corner-.005-0.25*(s-.048),lower-.0041)*float4(604.,998.,988.,810.);
            float4 second=exp2(-e*e)*float4((.248+.77*pull)*smoothstep(.881,.889,z)*(1.-smoothstep(.907,.921,z)),
                 (.078+.85*saturate(-Tension*2.)) *exp2(-abs(z-.813)*143.),
                 (.112+.62*eye)*exp2(-abs(s-.054)*182.),
                 (.165+.24*eye)*(1.-smoothstep(.005,.016,abs(t))));
            // Use the measured commissure position on this atlas. The
            // dimple forms on the stretched side and releases on a pucker.
            float draw=saturate(.13+1.65*(Smile+side*LipSide)-.58*Roundness+.28*Jaw);
            float2 pit=(float2(z,s)-float2(.9096,.0254))*float2(278.,265.);
            pit.x+=.47*pit.y;
            float dimple=exp2(-dot(pit,pit))*draw;
            float groove=dot(use+second,float4(1.,1.,1.,1.))+.72*dimple;
            float2 slope=float2(dot(d*use,float4(1.,1.,1.,1.))-.50*e.x*second.x+e.z*second.z+e.w*second.w,
                                side*(e.x*second.x+e.y*second.y+30.*t*d.z*use.z-.32*d.w*use.w));
            slope+=.95*dimple*float2(pit.x,side*(pit.y+.47*pit.x));
            return float3(.225*groove,-.235*slope)*fade*cover*mature;
            """,-786,121,Coord=uv(0),Role=role,Smile=smile,Tension=tension,Squint=squint,
                LipSide=control('LipSide',13,3750),BrowSide=control('BrowSide',11,3900),
                Jaw=jaw,Roundness=rounding)
            pigment=custom('Oral cavity and orbital shading',"""
            // MPFB's oral UV island is split from the cheeks at the lip seam.
            float2 uvLocal=frac(Coordinates);
            float interior=step(.857,uvLocal.y)*step(.75,uvLocal.x)*step(uvLocal.x,.93);
            float occlusion=interior;
            float3 skin=C.rgb*(1.-.15*Eye.x*Portrait);
            // Distance to the landmarks in face atlas coordinates, kept off the oral island.
            float z=uvLocal.x, lateral=uvLocal.y-.51683, side=abs(lateral);
            float zone=(1.-smoothstep(.092,.115,side))*smoothstep(.74,.791,z)*(1.-smoothstep(.936,.969,z));
            float t=side-.034;
            float width=1.-smoothstep(.009,.015,abs(t));
            float lash=exp2(-abs(z-.8355-13.*t*t)*815.)*width;
            float socket=exp2(-abs(z-.829-12.*t*t)*605.)*width;
            float lidRim=exp2(-abs(z-.842+10.*t*t)*627.)*width;
            skin*=1.-.47*lash-.14*socket-lidRim*float3(.055,.155,.14);
            // The lips grow cooler in the corners. Leave the lower lip
            // and the centre of the cupid's bow clear of beard shadow.
            float mouth=1.-smoothstep(.016,.024,side);
            float vermilion=exp2(-abs(z-.908)*430.)*mouth;
            float2 corner=(float2(z,side)-float2(.9091,.0237))*float2(255.,222.);
            float stretch=saturate(.53+Smile+sign(lateral)*LipSide-.73*Roundness);
            float seal=1.-smoothstep(.006,.265,Jaw);
            float2 hollow=(float2(z,side)-float2(.846,.032))*float2(88.,47.);
            float cheek=exp2(-abs(z-.867)*61.-abs(side-.048)*51.);
            // Relax the corner in a rounded vowel. At a stop, compression
            // darkens a thin line between the lips, not a permanent dot.
            float contact=exp2(-abs(z-.909)*1050.)*seal*mouth;
            float shadow=exp2(-dot(corner,corner))*(.074+.109*stretch)+vermilion*.131+.157*contact;
            float3 circles=exp2(-dot(hollow,hollow))*float3(.072,.12,.098);
            float2 philtrum=float2((z-.899)*135.,(side-.004)*282.);
            float2 ala=float2((z-.886)*231.,(side-.010)*239.);
            skin*=1.-zone*(.063*exp2(-dot(philtrum,philtrum))+.176*exp2(-dot(ala,ala)));
            skin*=1.-zone*(shadow+circles+cheek*float3(.013,.056,.047)*(.75+.38*Smile));
            float dusk=smoothstep(.878,.922,z)*(1.-exp2(-abs(side)*42.));
            float3 chin=(Role==5 || Role==4) ? float3(.8,.87,.93):float3(1.,1.,1.);
            float3 detail=(1.-Folds.x)*lerp(1.,chin,dusk);
            float grey=dot(skin,float3(.24,.66,.10));
            skin=lerp(skin,grey,.102*Portrait)*lerp(1.,detail,zone)*lerp(1.,float3(.48,.627,.76),saturate(Clerk));
            float3 inner=lerp(float3(.025,.005,.005),float3(.16,.119,.09),saturate(Mask.y));
            // Enamel shares the oral material. Its small diffuse return keeps
            // the incisors readable even with indirect light occluded.
            float teeth=step(.99,Mask.x)*saturate(Mask.y);
            // As the jaw closes the lip shades the incisors. Keep the
            // exposed edge warmer than the skin highlight.
            float exposure=lerp(.41,.94,smoothstep(.018,.49,Jaw-.14*Roundness));
            inner=lerp(inner,float3(.401,.335,.267)*exposure,teeth);
            inner=lerp(float3(.032,.006,.005),inner,Portrait);
            return lerp(skin,inner,occlusion);
            """,-402,-450,C=pigment,Coordinates=uv(0),Mask=uv(1),Eye=uv(2),
                Smile=smile,Folds=folds,Jaw=jaw,Roundness=rounding,LipSide=control('LipSide',13,4390),
                Portrait=node('ScalarParameter',-1110,2550,parameter_name='Market',use_custom_primitive_data=True,primitive_data_index=7,default_value=0.),
                Clerk=node('ScalarParameter',-1110,2750,parameter_name='Sunlight',use_custom_primitive_data=True,primitive_data_index=9,default_value=0.),
                Role=role)
        else:
            folds=node('Constant3Vector',-1110,2520,constant=u.LinearColor(0.,0.,0.,1.))
        prop(pigment,'BASE_COLOR')
        mat.set_editor_property('shading_model',u.MaterialShadingModel.MSM_SUBSURFACE)
        prop(custom('Warm transmitted light','return C.rgb*float3(.398,.173,.077);',
                    -257,-575,C=pigment),'SUBSURFACE_COLOR')
        constant(.949,'OPACITY',-385)
        prop(custom('Anatomical skin relief',"""
            float2 a=frac(Coord);
            float z=a.x, s=abs(a.y-.51683);
            float2 nasal=(float2(z,s)-float2(.863,.007))*float2(39.,59.);
            float2 cheek=(float2(z,s)-float2(.866,.038))*float2(39.,44.);
            float2 lips=(float2(z,s)-float2(.91,0.))*float2(78.,61.);
            float2 lid=(float2(z,s)-float2(.837,.033))*float2(123.,59.);
            float mouth=exp2(-dot(lips,lips));
            float pores=.65+.37*exp2(-dot(nasal,nasal))+.28*exp2(-dot(cheek,cheek))
                            -.33*mouth-.32*exp2(-dot(lid,lid));
            float2 n=Grain.xy*.295+Fine.xy*1.61*pores+Folds.yz;
            float groove=(a.y-.51683)*2770.+sin(z*421.)*.43;
            n.y+=.042*mouth*sin(groove)*(1.-smoothstep(1.,3.,fwidth(groove)));
            return normalize(float3(n,1.));
            """,-263,-645,Grain=grain,Fine=fine,Folds=folds,Coord=uv(0)),'NORMAL')
        finish=custom('Dry skin and lip moisture',"""
            float2 a=frac(Coord);
            float z=a.x, s=abs(a.y-.51683);
            float2 nasal=(float2(z,s)-float2(.865,.0))*float2(32.,57.);
            float2 lip=(float2(z,s)-float2(.914,.0))*float2(193.,68.);
            float2 brow=(float2(z,s)-float2(.799,.0))*float2(39.,21.);
            float2 lid=(float2(z,s)-float2(.842,.034))*float2(148.,65.);
            float2 cheek=(float2(z,s)-float2(.86,.049))*float2(58.,45.);
            // Use masks with separate widths for dry skin and the narrow
            // wet line. In particular keep the nasal highlight off the lids
            // and avoid adding several layers of gloss along the nose bridge.
            float nose=exp2(-dot(nasal,nasal));
            float forehead=exp2(-dot(brow,brow));
            float cheekbone=exp2(-dot(cheek,cheek));
            float film=max(.067*nose,.032*forehead);
            float moist=max(exp2(-dot(lip,lip)),.37*exp2(-dot(lid,lid)));
            float area=smoothstep(.754,.776,z)*(1.-smoothstep(.942,.963,z))*(1.-smoothstep(.071,.108,s));
            float relief=clamp(.36*length(Fine.xy)+.24*abs(Grain.x)-.024,-.021,.043);
            float pores=clamp(.22*Grain.y+.13*Fine.x,-.022,.022);
            float broad=saturate(.65*cheekbone+.75*forehead+.47*nose);
            float dry=.622+relief+pores+Folds.x*.111;
            float rough=clamp(dry-area*max(film,.157*moist),.458,.71);
            float spec=lerp(.229,.209-.037*broad+.065*moist-.14*relief,area);
            return float3(rough,spec,0.);
            """,-556,-192,Fine=fine,Grain=grain,Coord=uv(0),Folds=folds)
        for channel,output,y in [('r','ROUGHNESS',-192),('g','SPECULAR',-72)]:
            mask=node('ComponentMask',-254,y,r=channel=='r',g=channel=='g',b=False,a=False)
            link(finish,mask,'')
            prop(mask,output)
    elif name=='Iris':
        # Shade the upper sclera under the lid. Two UV islands on the brown-eye atlas.
        base=tex('/Game/FirstCatch/Maps/IrisColor')
        prop(custom('Upper lid occlusion',"""
            float2 uv=frac(Coord);
            float2 d=uv-(uv.x>uv.y?float2(.706,.297):float2(.292,.711));
            float radius=length(d);
            // Upper lid casts a broad soft shadow. Leave the pupil dark,
            // including the sunlit side of the market.
            float lamina=.39+.48*smoothstep(-.074,.055,d.y);
            float dark=step(3.5,Role)*step(Role,4.5);
            float strength=lerp(.76,.41,dark);
            float edge=smoothstep(.096,.112,radius);
            float theta=atan2(d.y,d.x+.000001);
            float ray=.84+.11*sin(theta*57.+4.*sin(theta*9.))+.08*sin(theta*83.+radius*31.);
            float stroma=sin(34.*theta+19.*radius+sin(5.*theta))*.086;
            float amber=exp2(-abs(radius-.056)*74.);
            float3 iris=Base.rgb*float3(.392,.338,.286)+(ray+stroma)*float3(.061,.031,.015);
            iris=strength*(iris*(.8+.29*amber)+float3(.013,.007,.0)*amber);
            iris=lerp(float3(.003,.0021,.0016),iris,smoothstep(.041,.051,radius));
            // Separate limbal shading from baked shadows in the old atlas.
            // A soft tear line keeps the shadowed eye readable at stall distance.
            float3 white=lerp(float3(.207,.177,.154),Base.rgb*.289,.31);
            white*=lerp(1.,.84,dark)*(1.-.21*smoothstep(.145,.228,radius));
            float3 globe=lerp(iris,white,edge)*(1.-.43*exp2(-pow(abs(radius-.094)*93.,2.)));
            return globe*lamina;
        """,-438,-274,Base=base,Coord=uv(0),
            Role=node('ScalarParameter',-1110,2950,parameter_name='CastIndex',use_custom_primitive_data=True,primitive_data_index=10,default_value=0.)),'BASE_COLOR')
        prop(custom('Reflected horizon in cornea',"""
            float2 uv=frac(Coord);
            float2 d=uv-(uv.x>uv.y?float2(.706,.297):float2(.292,.711));
            // Both atlas islands use the same horizontal direction.
            float2 glint=(d-float2(-.025,-.033))*float2(88.,112.);
            float2 sky=(d-float2(0.,-.043))*float2(10.,26.);
            float flare=exp2(-dot(glint,glint));
            return float3(.94,.96,1.)*(.062*flare+.0028*exp2(-dot(sky,sky))+.00048*smoothstep(.09,.12,length(d)));
        """,-464,36,Coord=uv(0)),'EMISSIVE_COLOR')
        constant(.27,'ROUGHNESS',-64)
        constant(.182,'SPECULAR',62)
    elif name=='Brow':
        base=tex('/Game/FirstCatch/Maps/BrowColor')
        mat.set_editor_property('blend_mode',u.BlendMode.BLEND_MASKED)
        mat.set_editor_property('opacity_mask_clip_value',.444)
        prop(base,'OPACITY_MASK','A')
        prop(custom('Brow pigment',"""
            float2 brow=frac(Coord);
            float trace=brow.x+.41*brow.y+.13*sin(brow.y*7.5);
            float comb=.13*sin(trace*282.)+.17*cos(trace*159.-5.*brow.x);
            float shaft=saturate(.42+.14*Base.r+comb);
            float3 color=Tint.rgb*(.79+.76*shaft);
            return color+float3(.022,.012,.009)*(1.-.6*shaft);
        """,-450,-202,Coord=uv(0),Base=base,Tint=vertex),'BASE_COLOR')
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
            float gather=sin(8.4*Coord.x+sin(7.*Coord.y+id)+3.*Coord.y);
            float kink=sin(13.*Coord.y+gather*1.7+.32*warp);
            cloth*=.964+weather+.032*tension+slub+.041*warp+.015*basting+.049*gather+.032*kink;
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
        prop(custom('Greys and shaded roots',"""
            float hair=step(1.99,Coord.y);
            float2 st=frac(Coord);
            float phase=19.*Coord.x+1.42*sin(7.*Coord.y);
            float fiber=phase*4.3+sin(st.y*17.+phase*.51);
            float comb=.52+.26*sin(phase)+.15*cos(2.7*phase+st.y)+.16*sin(fiber);
            float3 c=Tint.rgb;
            float taper=.54+.53*smoothstep(.0,.73,st.y);
            float edge=saturate(4.*st.x*(1.-st.x));
            float3 root=c*taper*(.68+.32*comb+.12*edge)*float3(1.08,.969,.885);
            return lerp(c*float3(.78,.74,.74),root,hair);
        """,-440,-268,Tint=vertex,Coord=uv(0)),'BASE_COLOR')
        prop(custom('Hair sheen','return lerp(.69,.55,step(1.99,Coord.y));',
             -355,-34,True,Coord=uv(0)),'ROUGHNESS')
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
