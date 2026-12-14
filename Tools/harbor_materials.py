"""Material graphs for Harbor, built in editor Python."""
import unreal as u
import galilee_materials as m
from pathlib import Path
m.folder='/Game/Harbor'
m.src=Path(__file__).resolve().parents[1]/'ArtSource/Market'
def shader(name,mat,node,link,prop,sample,vertex):
    def custom(label,code,x,y,**args):
        names=[]
        for key in args:
            ci=u.CustomInput()
            ci.set_editor_property('input_name',key)
            names.append(ci)
        f=node('Custom',x,y,code=code,inputs=names,output_type=u.CustomMaterialOutputType.CMOT_FLOAT3,description=label)
        for key,value in args.items():link(value,f,key)
        return f
    def uv(i):return node('TextureCoordinate',-1320,490+133*i,coordinate_index=i)
    t=node('Time',-1190,280)
    if name in ['Skin','Cloth']:
        movement=custom('Pose interpolation',"""
        float a=Seconds*1.725;
        float3 P=float3(U0.xy,U1.x)*sin(a)+float3(U1.y,U2.xy)*cos(a);
        return P+float3(U3.xy,U4.x)*sin(2*a)+float3(U4.y,U5.xy)*cos(2*a);
        """,-410,615,Seconds=t,**{'U'+str(i):uv(i+2) for i in range(6)})
        prop(movement,'WORLD_POSITION_OFFSET')
        if name=='Cloth':
            prop(custom('Dyed linen','return Tint.rgb*(0.62+0.58*Tex.rgb);',-310,-300,Tint=vertex,Tex=sample('Color',-880,-200)),'BASE_COLOR')
            prop(sample('Normal',-440,40),'NORMAL')
        else:prop(vertex,'BASE_COLOR')
        prop(node('Constant',-250,310,r=.76),'ROUGHNESS')
    elif name=='Orchard':
        prop(vertex,'BASE_COLOR')
        prop(custom('Transmitted skylight','return Tint.rgb*0.082;',-425,-270,Tint=vertex),'EMISSIVE_COLOR')
        prop(node('Constant',-240,50,r=.76),'ROUGHNESS')
        prop(custom('Leaf and stem flex',"""
            float a=Seconds*1.47+Flex.x;
            float b=sin(a)+.42*sin(2.65*a+Flex.x)+.3*cos(a*.63);
            return Flex.y*float3(.35*b, b, .21*sin(2*a));
        """,-350,360,Seconds=t,Flex=uv(0)),'WORLD_POSITION_OFFSET')
    elif name=='Kinneret':
        # Mixed directional wave trains. Per-vertex displacement and matching surface slopes.
        prop(custom('Crossing wave trains',"""
        float2 p=PatchUV.xy;
        float w=sin(6.28318*(1.22*p.x+.26*p.y)-Seconds*2.64);
        float b=sin(6.28318*(1.83*p.x-1.12*p.y)-Seconds*3.8);
        float a=sin(6.28318*(.59*p.x-.18*p.y)-Seconds*1.86);
        return float3(0,0,(1.9*w+.81*b+2.25*a)*saturate((p.x-11)*.32));
        """,-350,750,PatchUV=uv(0),Seconds=t),'WORLD_POSITION_OFFSET')
        prop(custom('Capillary ripples',"""
        float2 p=PatchUV*6.28318;
        float2 n=float2(.103,.020)*cos(dot(p,float2(1.22,.26))-Seconds*2.64);
        n+=float2(.067,-.041)*cos(dot(p,float2(1.83,-1.12))-Seconds*3.8);
        n+=float2(.052,-.015)*cos(dot(p,float2(.59,-.18))-Seconds*1.86);
        float eddy=sin(p.y*.41+p.x*.12+Seconds*.6);
        n+=float2(.095,.021)*sin(p.x*4.21+p.y*.92+eddy*3-Seconds*5.8);
        n+=float2(.051,-.036)*cos(p.x*7.15-p.y*5.6+eddy*5-Seconds*7.9);
        n+=float2(.051,.023)*sin(p.x*11.35+p.y*4.77-Seconds*8.5+eddy*13);
        n+=float2(.038,-.041)*sin(p.x*19.5-p.y*14.33-Seconds*10.8+eddy*17);
        return normalize(float3(-n,1));
        """,-430,270,PatchUV=uv(0),Seconds=t),'NORMAL')
        prop(custom('Gravel bed and offshore water',"""
        float2 p=PatchUV;
        float shallows=1.-smoothstep(12.75,16.7,p.x+.22*sin(p.y*3.5)+.14*sin(p.y*7.));
        float ripple=sin(12*p.x+sin(p.y*9+Seconds)-Seconds*3.)+cos(p.y*15.-Seconds*2.1);
        float3 deep=float3(.004,.021,.047);
        float3 bottom=(.58+0.07*ripple)*Bed.rgb*float3(.46,.73,.69)+float3(.013,.059,.063);
        return lerp(deep,bottom,shallows);
        """,-320,-190,PatchUV=uv(0),Seconds=t,Bed=sample('Color',-890,-205)),'BASE_COLOR')
        prop(node('Constant',-200,60,r=.147),'ROUGHNESS')
        prop(node('Constant',-200,170,r=.31),'SPECULAR')
def run():
    for dest,source in [('Skin',None),('Cloth','Fibre'),('Orchard',None),('Kinneret','Shingle')]:
        m.surface(dest,source,shader)
    for name in ['Sunstone','Stucco','Footpath','Wattle','Shingle']:m.surface(name,name)
if __name__=='__main__':run()
