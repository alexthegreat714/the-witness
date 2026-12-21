"""Render the fitted lane stone, damp work sites and weathered render.

The material graph only samples scans already used by this level. The
registration UV of a cut stone matches lane_rebuild.scan_height.
"""
from village_detail import FRONT
from strand_detail import floor_height


def decals():
    # Keep the road projections shallow and out of the travelled track.
    # Each puddle sits beneath a permanent drinking jar or market counter.
    for x,y,w,h,yaw in [(-2926,-155,65,31,17),(-2467,223,48,41,-23),
                        (-1636,204,44,30,54),(-453, -265,57,34,2),
                        (-2861,-204,39,16,-27),(-612,293,32,14,-4),
                        (392,-199,51,21,-32)]:
        yield 'Damp', (x,y,floor_height(x,y)), (6,w,h), yaw,-90
    # Individual bands under rough eaves and rain drip by the shutters.
    for i,(x,y,w,base,h) in enumerate(FRONT):
        s=1 if y<0 else -1
        for off,z,width,height in [(.06,h-65,54,63),(-.395,h-95,34,85),
                                    (.29,98,44,38)]:
            xx=x+off*w+7*(i%3-1)
            yield 'Runoff',(xx,y+5*s,base+z),(14,width,height),-90*s,0


def graph(name,mat,node,link,prop,sample,vertex):
    import unreal as u
    uv=node('TextureCoordinate',-1800,-50)
    pos=node('WorldPosition',-1800,-540)
    def fx(title,expr,x,y,n=3,**values):
        pins=[]
        for key in values:
            pin=u.CustomInput()
            pin.set_editor_property('input_name',key)
            pins.append(pin)
        out=node('Custom',x,y,description=title,code=expr,inputs=pins,
                 output_type=getattr(u.CustomMaterialOutputType,'CMOT_FLOAT'+str(n)))
        for key,value in values.items():link(value,out,key)
        return out
    def scan(name,channel,x,y,coord):
        prefix='/Game/Harbor/Maps/' if name=='Stucco' else '/Game/Galilee/Maps/'
        src=u.load_asset(prefix+name+channel)
        assert src,name
        kind={'Color':'COLOR','Rough':'LINEAR_COLOR','Normal':'NORMAL'}[channel]
        o=node('TextureSample',x,y,texture=src,
               sampler_type=getattr(u.MaterialSamplerType,'SAMPLERTYPE_'+kind))
        link(coord,o,'UVs')
        return o
    mat.set_editor_property('two_sided',False)
    if name=='CutStone':
        base=scan('Rock','Color',-1240,-180,uv)
        normal=scan('Rock','Normal',-1240,120,uv)
        rough=scan('Rock','Rough',-1240,420,uv)
        lime=fx('Rain and lime from the wall',"""
            return float2(P.x*.0038+P.y*.0026, -P.z*.0047+P.x*.0004);
        """,-1480,-770,2,P=pos)
        stain=scan('Lime','Color',-1130,-770,lime)
        cover=fx('Damp at ground and lime at eaves',"""
            float grade=P.z-.018*max(-P.x-3100.,0.);
            float dirt=1.-smoothstep(4.,53.,grade+51.*(L.g-.16));
            float lye=saturate((L.g-.07)*4.);
            return float3(dirt,lye,saturate((grade-200.)*.01));
        """,-750,-680,P=pos,L=stain)
        prop(fx('Dark rock with scuffed high points',"""
            float3 body=clamp(B.rgb*float3(10.,13.,16.),.034,.49);
            float3 c=lerp(body,float3(.208,.185,.144),.12+.30*M.y+.11*M.z);
            return c*V.rgb*(1.-.38*M.x);
        """,-420,-210,B=base,V=vertex,M=cover),'BASE_COLOR')
        prop(fx('Cut surface pores',"""
            return normalize(float3(N.xy*.75,N.z));
        """,-510,280,N=normal),'NORMAL')
        prop(fx('Dolomite deposits and wet joints',"""
            return saturate(.49+.35*R.r+.08*M.y-.18*M.x);
        """,-460,50,1,R=rough,M=cover),'ROUGHNESS')
        prop(fx('Crevices',"""
            return 1.-.12*M.x-.24*saturate(.82-V.g);
        """,-420,630,1,M=cover,V=vertex),'AMBIENT_OCCLUSION')
        return
    assert name in ('Damp','Runoff')
    mat.set_editor_property('material_domain',u.MaterialDomain.MD_DEFERRED_DECAL)
    mat.set_editor_property('blend_mode',u.BlendMode.BLEND_TRANSLUCENT)
    coord=fx('Project the same scale of grain at every mark',"""
        return float2(P.x+P.y*.37,P.z+P.y*.63)*.0085;
    """,-1480,-590,2,P=pos)
    fleck=scan('Stucco','Color',-1020,-580,coord)
    if name=='Damp':
        alpha=fx('Ragged damp edge',"""
            float2 d=(UV-.5)*2.;
            float edge=1.-dot(d,d);
            return .56*smoothstep(0.,.36,edge)*saturate(edge*1.4+.9*(B.g-.31));
        """,-480,190,1,UV=uv,B=fleck)
        tint=fx('Dark wetted silt',"""
            return float3(.065,.032,.012)*(.64+B.g*1.5);
        """,-450,-120,B=fleck)
    else:
        alpha=fx('Water follows the joints below each eave',"""
            float2 d=abs(UV-.5)*2.;
            float fade=(1.-smoothstep(.44,1.,d.x))*(1.-smoothstep(.4,1.,d.y));
            float streak=.5+.26*sin(P.x*.36)+.15*sin(P.x*.91)+.08*sin(P.x*2.05);
            return .48*fade*saturate(1.32*streak+.43-1.85*B.g);
        """,-480,190,1,UV=uv,B=fleck,P=pos)
        tint=fx('Mineral stain',"""
            return float3(.122,.087,.059)*(.43+B.r*1.44);
        """,-450,-120,B=fleck)
    prop(tint,'BASE_COLOR')
    prop(alpha,'OPACITY')
    prop(node('Constant',-400,560,r=.31 if name=='Damp' else .91),'ROUGHNESS')
