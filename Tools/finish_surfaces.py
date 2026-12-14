"""Kinneret surface and lighting pass. No shared materials are modified."""
from pathlib import Path
import unreal as u
import galilee_materials as m,galilee_build as b
import strand_detail
FOLDER='/Game/FirstCatch/Finish/Near'
MATERIALS={
    'Walk':['Ground','Strand_Shore'],
    'Hull':['Hull_Wood','Gunwale_Wood','Seats_Wood','Ribs_Wood'],
    'Timber':['Mast_Wood','Doors_Wood','Window_Wood','Poles_Wood','Rack_Wood','Errand_Counter'],
    'Shell':['Bank_Rock','Jetty_Rock','Pebbles_Rock','Pebbles_Shore'],
    'Masonry':['Coping_Sunstone','Steps_Sunstone','Walls_Ashlar','Masonry_Ashlar','Quay_Ashlar'],
    'Limewash':['Plaster_Lime'],
    'Orchard':['Sprays_Orchard','Meadow_Orchard'],
    'Canvas':['Sails_Sail','Canopy_Sail','Fringe_Sail','Trim_Sail'],
    'Talus':[], 'Litter':[],
}
def shader(name,mat,node,link,prop,sample,vertex):
    pos=node('WorldPosition',-2500,-70)
    time=node('Time',-2400,760)
    def fx(label,expr,x,y,n=3,**pins):
        inputs=[]
        for key in pins:
            a=u.CustomInput()
            a.set_editor_property('input_name',key)
            inputs.append(a)
        obj=node('Custom',x,y,code=expr,inputs=inputs,description=label,
                 output_type=getattr(u.CustomMaterialOutputType,'CMOT_FLOAT'+str(n)))
        for key,value in pins.items():link(value,obj,key)
        return obj
    def tex(key,kind,x,y,uv=None):
        folder=('/Game/Harbor' if key in ('Footpath','Shingle','Stucco','Sunstone','Fibre') else
                FOLDER if key=='Trail' else '/Game/Galilee')
        asset=u.load_asset(folder+'/Maps/'+key+kind)
        assert asset,key+kind
        typ={'Color':'COLOR','Normal':'NORMAL','Rough':'LINEAR_COLOR'}[kind]
        obj=node('TextureSample',x,y,texture=asset,sampler_type=getattr(u.MaterialSamplerType,'SAMPLERTYPE_'+typ))
        if uv:link(uv,obj,'UVs')
        return obj
    def val(v,key,y):prop(node('Constant',-230,y,r=v),key)
    if name in ('Walk','VergeSoil'):
        uv=fx('Unique footprint coordinates','return saturate((P.xy+float2(780.,768.))/float2(3072.,1536.));',-2170,105,2,P=pos)
        mask=tex('Trail','Rough',-1680,50,uv)
        wear=tex('Trail','Normal',-1680,430,uv)
        base=fx('Packed earth coordinates','return P.xy/233.;',-2260,-520,2,P=pos)
        grit=fx('Gravel coordinates','return P.xy/161.+float2(.008,.33);',-2270,-830,2,P=pos)
        fine=fx('Grit detail coordinates','return P.xy/64.3;',-2210,880,2,P=pos)
        dirt=tex('Footpath','Color',-1720,-650,base)
        gravel=tex('Shingle','Color',-1720,-970,grit)
        small=tex('Shore','Color',-1760,-1280,fine)
        params=fx('Height, moisture and ambient occlusion',"""
            float m=Mask.b+.53*(.23-Stones.r)+.21*(Earth.r-.28);
            float bank=smoothstep(1300.,1820.,P.x);
            float w=smoothstep(.24,.94,m)*(1.-Mask.r*.81);
            float wet=1.-smoothstep(-29.,-7.,P.z+2.8*sin(.18*P.y)+10.*(Mask.g-.5));
            return float3(saturate(w+.25*bank),wet,saturate(.81+.36*Mask.g-.12*w));
        """,-1060,-510,P=pos,Mask=mask,Stones=gravel,Earth=dirt)
        dirt_color=fx('Foot-worn margins and damp shingle',"""
            float3 tile=lerp(Earth.rgb*float3(.73,.92,1.22),Stones.rgb*float3(1.03,1.58,2.42),W.x);
            float3 dust=lerp(float3(.65,.68,.59),float3(1.05,1.04,.98),Mask.r);
            float d=saturate(.2+.62*Mask.g+.32*Fine.r);
            return tile*dust*lerp(.58,1.49,d)*(.80+1.34*Fine.g)*(1.-.47*W.y);
        """,-540,-710,Earth=dirt,Stones=gravel,Fine=small,Mask=mask,W=params)
        if name=='VergeSoil':
            uv2=fx('Ground cover footprint','return saturate((P.xy+float2(1666.,3074.))/float2(4096.,6144.));',-2350,-1640,2,P=pos)
            cover=sample('Rough',-1690,-1620)
            link(uv2,cover,'UVs')
            dirt_color=fx('Sage litter, roots and straw',"""
                float m=saturate(Layer.r*1.15+.45*Layer.g+.23*Layer.b+.48*(Fine.g-.22)*Layer.r);
                float3 mulch=lerp(float3(.055,.061,.019),float3(.127,.086,.032),saturate(Layer.b));
                return lerp(Soil.rgb,mulch*(.46+1.85*Fine.g+.26*Mask.g),m*.87);
            """,-211,-1250,Layer=cover,Fine=small,Mask=mask,Soil=dirt_color)
        prop(dirt_color,'BASE_COLOR')
        prop(fx('Grit and heel imprints',"""
            float2 slope=lerp(A.xy*.92,B.xy*.86,W.x)+N.xy*1.5+C.xy*.33;
            return normalize(float3(slope*(1.-.25*W.y),1.));
        """,-477,389,A=tex('Footpath','Normal',-1190,462,base),B=tex('Shingle','Normal',-1200,749,grit),C=tex('Shore','Normal',-1200,1049,fine),W=params,N=wear),'NORMAL')
        prop(fx('Smooth wet gravel','return lerp(.82+.10*W.x-.12*Mask.r,.24+.18*W.x,W.y);',-438,-211,1,W=params,Mask=mask),'ROUGHNESS')
        prop(fx('Interstices','return W.z;',-355,682,1,W=params),'AMBIENT_OCCLUSION')
        val(.32,'SPECULAR',28)
    elif name=='Orchard':
        mat.set_editor_property('shading_model',u.MaterialShadingModel.MSM_TWO_SIDED_FOLIAGE)
        uv=node('TextureCoordinate',-1110,255)
        prop(fx('Patchy leaf color',"""
            float v=.8+.13*sin(.016*P.x+.007*P.y)+.08*cos(.013*P.y-.018*P.z);
            return V.rgb*v*float3(.79,.84,.87);
        """,-525,-305,V=vertex,P=pos),'BASE_COLOR')
        prop(fx('Light through leaves','return V.rgb*float3(.42,.53,.28);',-420,30,V=vertex),'SUBSURFACE_COLOR')
        prop(fx('Gust front and tip flutter',"""
            float f=P.x*.008+P.y*.0048-T*1.13;
            float a=1.57*T+Flex.x;
            float gust=.64+.5*sin(f)+.16*cos(f*2.45);
            float drift=(sin(a)+.39*cos(a*1.7)+.23*sin(Flex.x+3.3*a))*.61;
            return Flex.y*float3(.23*drift+.27*gust,1.4*gust+.45*drift,.22*sin(2.*a));
        """,-415,495,Flex=uv,T=time,P=pos),'WORLD_POSITION_OFFSET')
        val(.72,'ROUGHNESS',139)
        val(.2,'SPECULAR',235)
    elif name in ['Talus','Litter']:
        prop(vertex,'BASE_COLOR')
        val(.82,'ROUGHNESS',91)
        val(.17,'SPECULAR',191)
    else:
        base={'Hull':'Wood','Timber':'Wood','Limewash':'Stucco','Masonry':'Sunstone','Shell':'Shore','Canvas':'Sail'}[name]
        coord=node('TextureCoordinate',-2140,-430)
        uv=fx('Fine material grain','return UV*3.17+float2(.41,.123);',-1860,-940,2,UV=coord)
        texcol=tex(base,'Color',-1710,-601)
        detail=tex('Fibre' if name=='Canvas' else 'Shore','Color',-1460,-928,uv)
        params=fx('Grime and wear levels',"""
            float n=sin(.041*P.x+.048*P.y)+.53*cos(.073*P.z+.099*P.y);
            float soil=1.-smoothstep(-8.,78.,P.z+n*5.+42.*(Grain.r-.18));
            float wet=1.-smoothstep(-33.,-13.,P.z+1.5*n+18.*(Grain.r-.18));
            // A slower mottled veil of dust breaks repeats between neighboring blocks.
            float lime=.5+.5*sin(dot(P,float3(.0113,.017,.019))+.9*n+Grain.b*7.);
            float patina=.77+.16*sin(P.x*.0107+P.y*.0087+.012*P.z)+.08*n+.19*lime;
            return float3(soil,wet,patina);
        """,-1010,-650,P=pos,Grain=detail)
        style={
          'Hull':'return c*lerp(float3(.99,.92,.87),float3(.27,.39,.31),W.y)*(.88+.37*W.z);',
          'Timber':'return c*(.88+.24*W.z)*lerp(float3(1.,1.,1.),float3(.63,.72,.68),W.x);',
          'Limewash':'return c*float3(.99,1.06,1.18)*(.72+.28*W.z)*(1.-.54*W.x);',
          'Masonry':'return c*float3(.79,.83,.88)*(.47+.49*W.z)*(1.-.43*W.x);',
          'Shell':'return c*float3(.59,.72,.79)*(.59+.43*W.z)*(1.-.56*W.y);',
          'Canvas':'return c*float3(.92,.83,.76)*(.71+.26*W.z);'}[name]
        prop(fx('Weathered '+name,'float3 c=Base.rgb*V.rgb*(.84+.85*Grain.r); '+style,-415,-296,Base=texcol,Grain=detail,V=vertex,W=params),'BASE_COLOR')
        prop(fx('Fine relief',"""
            return normalize(float3(.78*B.xy+.24*D.xy,max(.64,B.z)));
        """,-358,382,B=tex(base,'Normal',-1180,563),D=tex('Fibre' if name=='Canvas' else 'Shore','Normal',-1160,835,uv)),'NORMAL')
        prop(fx('Wet and dry roughness','return lerp(clamp(.32+.52*R.r,.46,.9),.23,W.y);',-481,-12,1,W=params,R=tex(base,'Rough',-1130,-17)),'ROUGHNESS')
        val(.24,'SPECULAR',192)
        if name=='Canvas':
            prop(fx('Wind in the suspended sail',"""
                float weight=smoothstep(3300.,4100.,P.x)*smoothstep(80.,340.,P.z);
                float hem=(1.-smoothstep(1780.,2210.,P.x))*smoothstep(118.,170.,P.z)*(1.-smoothstep(209.,270.,P.z));
                float ripple=sin(P.y*.039+P.x*.013+T*2.3+.75*sin(T*.85+P.x*.023));
                return weight*float3(3.,5.,1.)*sin(T*1.13+P.y*.009+P.z*.017)+hem*float3(.4,.9,1.5)*ripple;
            """,-531,725,T=time,P=pos),'WORLD_POSITION_OFFSET')

def apply():
    saved=m.folder,m.src
    try:
        m.folder=FOLDER
        m.src=Path(__file__).resolve().parents[1]/'ArtSource/Finish'
        for k in ['TrailNormal','TrailRough']:m.texture(k)
        existing={a.get_actor_label():a for a in b.actors.get_all_level_actors()}
        mats={}
        for name,labels in MATERIALS.items():
            m.surface(name,None,shader)
            mats[name]=u.load_asset(FOLDER+'/Surfaces/M_'+name)
            assert mats[name],name
            for label in labels:existing[label].static_mesh_component.set_material(0,mats[name])
        for label,data in strand_detail.generate().items():
            mesh=b.mesh(label,data,FOLDER+'/SM_'+label)
            mat=mats['Orchard' if label=='Rushes' else label]
            mesh.set_material(0,mat)
            assert b.lib.save_loaded_asset(mesh,False)
            actor=existing.get('Lane_'+label) or b.spawn(u.StaticMeshActor,'Lane_'+label)
            comp=actor.static_mesh_component
            comp.set_static_mesh(mesh)
            comp.set_material(0,mat)
            comp.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
            comp.set_editor_property('affect_distance_field_lighting',False)
            comp.set_editor_property('bounds_scale',1.1)
        u.log('GALILEE near surfaces installed')
    finally:
        m.folder,m.src=saved
