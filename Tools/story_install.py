"""Bring the storyboard's Ink script and Mission 1's water, sky and net into /Game/Story. Run with run_shore.py, after lake_region_build.py."""
from pathlib import Path
import unreal as u

root = Path(__file__).resolve().parents[1]
whole = (root/'Tools/lake_region_build.py').read_text()
space = dict(u=u, HOME='/Game/Story', lib=u.EditorAssetLibrary, e=u.MaterialEditingLibrary, tools=u.AssetToolsHelpers.get_asset_tools())
exec(whole[whole.index('class Graph:'):whole.index('\ndef ground():')], space)      # the same material builder
Graph, lib, e = space['Graph'], space['lib'], space['e']
T, B = u.MaterialShadingModel, u.BlendMode
scalar = lambda g, name, value: g.node('ScalarParameter', parameter_name=name, default_value=value)


def script():
    t = u.AssetImportTask()
    t.filename, t.destination_path, t.destination_name = str(root/'ArtSource/Story/story.ink'), '/Game/Story', 'story'
    t.automated, t.save, t.replace_existing = True, True, True
    u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([t])
    a = u.load_asset('/Game/Story/story')
    assert len(a.get_compiled_json()) > 1000
    print('CHECK story', len(a.get_compiled_json()))


def swell():
    """The lake's own water, raised in waves. NightCatch.cpp holds the same four waves, so the boat rides them."""
    g = Graph('M_LakeSwell')
    g.mat.set_editor_property('shading_model', T.MSM_SINGLE_LAYER_WATER); g.mat.set_editor_property('blend_mode', B.BLEND_MASKED)
    g.mat.set_editor_property('tangent_space_normal', False)
    g.world = g.node('WorldPosition', world_position_shader_offset=u.WorldPositionIncludedOffsets.WPT_EXCLUDE_ALL_SHADER_OFFSETS)
    boat = g.node('VectorParameter', parameter_name='Boat', default_value=u.LinearColor(0, 0, 1, 0))
    boat = boat, 'RGBA'
    size, clock = scalar(g, 'Swell', .05), scalar(g, 'Clock', 0)
    whole = 'float2 p=(W.xy-float2(90000,70000))/100; float3 o=0; float4 S[4]={float4(10,17,.42,0),float4(-25,9.5,.24,1.7),float4(35,5.3,.13,4.1),float4(0,31,.21,2.6)}; ' \
            'float edge=1-smoothstep(9500,11600,length(W.xy-P.xy)); for(int i=0;i<4;i++){float k=6.2831853/S[i].y,a=radians(S[i].x); float2 d=float2(cos(a),sin(a)); float f=k*dot(d,p)-.9*sqrt(9.81*k)*T+S[i].w; ' \
            'o.z+=100*H*S[i].z*sin(f); o.xy+=d*H*S[i].z*k*cos(f);} o*=edge; '
    pins = dict(W=g.world, P=boat, H=size, T=clock)
    g.out(g.code(whole+'return float3(0,0,o.z);', pins), 'WORLD_POSITION_OFFSET')
    waves = []
    for metres, turn, sx, sy in ((9, .0, .012, .006), (3.7, .35, -.016, .021), (41, .6, .003, .002)):
        pan = g.node('Panner', speed_x=sx, speed_y=sy); g.link(g.flat(metres, turn), pan, 'Coordinate')
        waves.append(g.tex('/Game/Galilee/Maps/LakeNormal', pan, 'NORMAL'))
    g.out(g.code(whole+'float rough=1+saturate(H*1.6)*1.6; return normalize(float3((A.xy+B.xy)*.17*rough+C.xy*.18*rough-o.xy,1));', dict(pins, **dict(zip('ABC', waves)))), 'NORMAL')
    # Foam where a storm wave steepens
    foam = g.code(whole+'float n=(A.x+B.y)*.5+C.x*.4; return saturate((o.z/(100*max(H,.01))-.30+n*1.1)*3)*saturate(H*2.2-.35)*edge;', dict(pins, **dict(zip('ABC', waves))), 1)
    g.out(g.code('return lerp(float3(.004,.012,.014),float3(.75,.78,.78),F*.9);', {'F': foam}), 'BASE_COLOR')
    g.out(g.code('return lerp(.14,.7,F);', {'F': foam}, 1), 'ROUGHNESS'); g.out(g.node('Constant', r=.5), 'SPECULAR'); g.out(g.code('return F*.75;', {'F': foam}, 1), 'OPACITY')
    # Dry inside the hull
    # Up to three of them, each with its size beside the family's boat. A size of 0 is no boat.
    more = [(g.node('VectorParameter', parameter_name=n, default_value=u.LinearColor(0, 0, 1, 0)), 'RGBA') for n in ('Boat1', 'Boat2')]
    sizes = g.node('VectorParameter', parameter_name='Sizes', default_value=u.LinearColor(1, 0, 0, 0))
    # The hull's outline at the water: half its beam, half its length, and the shape between.
    line = g.node('VectorParameter', parameter_name='Line', default_value=u.LinearColor(1.02, 3.75, 2.6, .72)), 'RGBA'
    g.out(g.code('float4 B[3]={P,P1,P2}; float k[3]={Z.x,Z.y,Z.z}; float dry=0; for(int i=0;i<3;i++) if(k[i]>0){float2 v=(W.xy-B[i].xy)/(100*k[i]); float2 q=float2(v.x*B[i].z+v.y*B[i].w,-v.x*B[i].w+v.y*B[i].z); '
                 'float w=L.x*pow(saturate(1-pow(abs(q.x)/L.y,L.z)),L.w); if(abs(q.y)<=w) dry=1;} return 1-dry;', dict(W=g.world, P=boat, P1=more[0], P2=more[1], Z=sizes, L=line), 1), 'OPACITY_MASK')
    vec = lambda r, gg, b: g.node('Constant3Vector', constant=u.LinearColor(r, gg, b, 1))
    body = g.node('SingleLayerWaterMaterialOutput')
    g.link(vec(.00023, .00060, .00064), body, 'ScatteringCoefficients'); g.link(vec(.0105, .0052, .0054), body, 'AbsorptionCoefficients')
    g.save()


def unlit(name, blend, code, pins, size=1, color=(1, 1, 1), depth=0):
    """A sheet that makes its own light, the same to the eye by night or day."""
    g = Graph(name)
    g.mat.set_editor_property('shading_model', T.MSM_UNLIT); g.mat.set_editor_property('blend_mode', blend); g.mat.set_editor_property('two_sided', True)
    g.world = None
    have = dict(U=lambda: g.node('TextureCoordinate'), T=lambda: g.node('Time'), Amount=lambda: scalar(g, 'Amount', 1), D=lambda: g.node('CameraVectorWS'), W=lambda: g.node('WorldPosition'))
    amount = g.code(code, {k: have[k]() for k in pins}, 1)
    eye = g.node('EyeAdaptation')
    g.out(g.code(f'return float3({color[0]},{color[1]},{color[2]})*A/max(E,1e-6);' if blend == B.BLEND_ADDITIVE else f'return float3({color[0]},{color[1]},{color[2]})/max(E,1e-6);', dict(A=amount, E=eye)), 'EMISSIVE_COLOR')
    if blend != B.BLEND_ADDITIVE:
        if depth:
            fade = g.node('DepthFade', fade_distance_default=depth); g.link(amount, fade, 'Opacity'); amount = fade
        g.out(amount, 'OPACITY')
    g.save()


NOISE = 'struct F{float h(float2 p){p=frac(p*float2(.1031,.1030));p+=dot(p,p.yx+33.33);return frac((p.x+p.y)*p.x);} float n(float2 p){float2 i=floor(p),f=frac(p);f=f*f*(3-2*f);return lerp(lerp(h(i),h(i+float2(1,0)),f.x),lerp(h(i+float2(0,1)),h(i+1),f.x),f.y);}};F q; '


def main():
    script(); swell()
    unlit('M_Glow', B.BLEND_ADDITIVE, 'float d=length(U-.5)*2; float flick=1+.08*sin(T*11.3)+.05*sin(T*23.1); return (3.2*exp(-d*d*60)+.42*exp(-d*7)*saturate(1-d))*flick;', 'UT', color=(1, .52, .20))
    unlit('M_Stars', B.BLEND_ADDITIVE, 'float3 d=-D; float s=0; for(int k=0;k<2;k++){float3 p=d*(70+k*55); float3 i=floor(p); float3 r=frac(sin(float3(dot(i,float3(127.1,311.7,74.7)),dot(i,float3(269.5,183.3,246.1)),dot(i,float3(113.5,271.9,124.6))))*43758.5453); '
          'float m=length(frac(p)-(.25+.5*r)); s+=smoothstep(.085+.05*r.x,0,m)*step(.90,r.y)*(.3+2.4*pow(r.z,5));} return s*Amount*smoothstep(.10,.34,d.z)*(1+.12*sin(T*3+d.x*900));', ('D', 'T', 'Amount'), color=(.86, .92, 1))
    unlit('M_Rain', B.BLEND_TRANSLUCENT, NOISE+'float2 p=float2(U.x*46,U.y*1.1); float c=floor(p.x); float r=q.h(float2(c,3)); float v=frac(p.y*(.8+.5*r)-T*(1.9+r)*1.0+r*17); float w=abs(frac(p.x)-.5); return Amount*.20*smoothstep(.16,.02,w)*smoothstep(.0,.05,v)*smoothstep(.30,.06,v)*step(.35,r);', ('U', 'T', 'Amount'), color=(.34, .40, .46))
    unlit('M_Steam', B.BLEND_TRANSLUCENT, NOISE+'float d=length(U-.5)*2; float n=q.n(U*4+float2(T*.05,T*.16)+W.xy/900)*.6+q.n(U*9+float2(-T*.07,T*.2))*.4; return .17*saturate(1-d)*smoothstep(.25,.8,n);', ('U', 'T', 'W'), color=(.30, .33, .37), depth=90)
    unlit('M_Flame', B.BLEND_TRANSLUCENT, NOISE+'float x=(U.x-.5)*2, y=1-U.y; float n=q.n(float2(x*2.6,y*2.4-T*2.1)+Amount*7.3)*.6+q.n(float2(x*6.5,y*5.5-T*3.9))*.4; float w=.66*(1-.80*y)*smoothstep(-.12,.16,y); float s=saturate((w-abs(x+(n-.5)*.9*y))/.30); return .80*s*s*saturate(1.45-1.15*y-1.0*(1-n))*smoothstep(0,.05,y);', ('U', 'T', 'Amount'), color=(1.35, .44, .075), depth=25)
    unlit('M_Smoke', B.BLEND_TRANSLUCENT, NOISE+'float y=1-U.y; float n=q.n(float2(U.x*5,y*6-T*.20))*.55+q.n(float2(U.x*12+T*.05,y*14-T*.38))*.45; float w=.05+.26*y; float d=abs(U.x-(.26+.34*y*y+.03*sin(y*7-T*.3)))/w; return Amount*.88*saturate(1.15-d)*smoothstep(.20,.72,n+.28*(1-d))*smoothstep(1.,.50,y)*smoothstep(0.,.05,y);', ('U', 'T', 'Amount'), color=(.085, .080, .076), depth=60)
    unlit('M_Dust', B.BLEND_TRANSLUCENT, NOISE+'float2 p=U*2-1; float d=length(p*float2(1,1.15)); float n=q.n(float2(U.x*4+T*.12,U.y*4-T*.10))*.6+q.n(float2(U.x*9-T*.2,U.y*9))*.4; return Amount*.50*saturate(1-d)*smoothstep(.22,.80,n+.30*(1-d));', ('U', 'T', 'Amount'), color=(.42, .34, .24), depth=80)
    unlit('M_Shoal', B.BLEND_ADDITIVE, NOISE+'float d=length(U-.5)*2; float2 p=U*18+float2(sin(T*.5+U.y*9),cos(T*.4+U.x*8))*.9; float2 i=floor(p); float r=q.h(i); float2 f=frac(p)-.5; float a=r*6.28+T*.6; f=float2(f.x*cos(a)+f.y*sin(a),-f.x*sin(a)+f.y*cos(a)); '
          'return saturate(1-d*d)*step(.55,r)*smoothstep(.44,.05,length(f*float2(1,3.4)))*pow(.5+.5*sin(T*(1.6+3*r)+r*40),2)*3.2;', ('U', 'T'), color=(.62, .82, .90))
    g = Graph('M_CastNet')
    g.mat.set_editor_property('blend_mode', B.BLEND_MASKED); g.mat.set_editor_property('two_sided', True)
    uv = g.node('TextureCoordinate')
    g.out(g.code('float2 q=U-.5; float2 p=q*74+float2(sin(q.y*19+q.x*7),cos(q.x*23+q.y*5))*1.3; p=float2(p.x+p.y,p.x-p.y)*.7071; float2 l=abs(frac(p)-.5); float d=length(U-.5)*2; float rim=step(.978,d)*step(d,1.01); return max(step(.43,max(l.x,l.y)),rim);', {'U': uv}, 1), 'OPACITY_MASK')
    g.out(g.node('Constant3Vector', constant=u.LinearColor(.17, .13, .085, 1)), 'BASE_COLOR'); g.out(g.node('Constant', r=.85), 'ROUGHNESS')
    g.save()
    print('CHECK story materials saved')


main()
