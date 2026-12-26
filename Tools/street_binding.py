"""Two-bone skinning of the existing MPFB arms. No vertex ID assumptions at runtime.
UV1 stores (body side, elbow skin weight). CPD 0..9 is free on these two sections.
"""
from math import sin,cos,pi
from harbor_people import resident_arm

STYLES=(0,1,2,4,5)
SCALE=(1.015,1.014,.968,1.045,1.009,.975,.975)
def tags(index,section,uv):
    n=len(uv)
    if section=='Cloth':
        size=55*39
        caps=[i for i,v in enumerate(uv[:n-size+1]) if abs(v[0]-4*(index+1))<1.e-6 and abs(v[1])<1.e-6
              and abs(uv[i+size-1][0]-4*(index+1)-1.4)<1.e-6 and abs(uv[i+size-1][1]-1)<1.e-6]
        assert len(caps)==2 and caps[1]-caps[0]==size,(index,caps)
        labels=[(0.,0.)]*n
        for side,start in zip((-1.,1.),caps):
            labels[start:start+size]=[(side,0.)]*size
        return labels
    assert section.startswith('Hands_') and n==4596
    # This continuous forearm mesh extends up inside the sleeve. Its hidden
    # vertices follow the humerus, wrist and every fingertip follow the radius.
    return [(-1.,1.)]*(n//2)+[(1.,1.)]*(n//2)

def vec(v):return 'float3('+','.join(f'{f:.7f}' for f in v)+')'

def bind(i):
    a=pi-.35
    scale=SCALE[i]
    lean=1.+.9*(sin(a)+.18*sin(2*a-.52))+(-.7,1.3,1.,-2.,1.8,-1.,-.6)[i]
    side=1.42*sin(a-.6)+(-1.4,1.,-.6,1.6,1.,-.5,1.2)[i]+.54*sin(2*a+i)
    baselean=1.+(-.7,1.3,1.,-2.,1.8,-1.,-.6)[i]
    baseside=(-1.4,1.,-.6,1.6,1.,-.5,1.2)[i]
    centre=(lean*-8/61,side*-8/95,-9.75-.44*cos(a+.4)*8/60)
    shift=((lean-baselean)*55/61,(side-baseside)*91/95,.44*cos(a+.4)*51/60)
    basis=(sin(a-i*1.71),cos(a-i*1.71),sin(2*(a-i*1.71)),cos(2*(a-i*1.71)))
    angles=[]
    for sign in (-1,1):
        e,w=resident_arm(i,sign,(0.,0.,0.),a)
        angles.append((vec([j/29.4 for j in e]),vec([(b-c)/25.25 for b,c in zip(w,e)])))
    return f"""
        if (style=={i}) {{
            bodyScale={scale:.6f};
            origin={vec(shift)}*bodyScale;
            hinge=({vec(centre)}+float3(0.,handSign*{16.8 if i==2 else 18.3},0.))*bodyScale;
            reference=float4({','.join(f'{v:.7f}' for v in basis)});
            restArm=handSign<0.?{angles[0][0]}:{angles[1][0]};
            restWrist=handSign<0.?{angles[0][1]}:{angles[1][1]};
        }}
    """

def add(args,node,uv):
    args['WeightMap']=uv(1)
    for n,key in enumerate(('LArmX','LArmY','LRadiusYaw','LRadiusZ','RArmX','RArmY','RRadiusYaw','RRadiusZ','DrapeL','DrapeR')):
        args[key]=node('ScalarParameter',-2230,4100+n*132,parameter_name=key,
                       use_custom_primitive_data=True,primitive_data_index=n,default_value=0.)
    return """
    float rigMask=step(10.,min(DrapeL,DrapeR));
    float limb=rigMask*step(.9,abs(WeightMap.x));
    if (rigMask>.5) {
      float3 dirF=float3(FrontX,FrontY,0.), dirR=float3(-FrontY,FrontX,0.);
      float3 root=Bind.xyz-float3(NeckX,NeckY,NeckZ);
      if (limb>.5) {
        int style=int(floor((Coord.x+.2)*.25))-1;
        float handSign=sign(WeightMap.x);
        float3 hinge=0.,origin=0.,restArm=float3(0.,0.,-1.),restWrist=restArm;
        float4 reference=0.;
        float bodyScale=1.;
    """+''.join(bind(i) for i in STYLES)+"""
        float3 downPose=float3(U0.xy,U1.x)*reference.x+float3(U1.y,U2.xy)*reference.y;
        downPose+=float3(U3.xy,U4.x)*reference.z+float3(U4.y,U5.xy)*reference.w;
        float3 source=root+downPose;
        float3 v=float3(dot(source,dirF),dot(source,dirR),source.z)-hinge-origin;
        // Remove the neutral pose's spinal translation before retargeting.
        float4 angles=handSign<0.?float4(LArmX,LArmY,LRadiusYaw,LRadiusZ):float4(RArmX,RArmY,RRadiusYaw,RRadiusZ);
        float3 upper=float3(angles.xy,-sqrt(saturate(1.-dot(angles.xy,angles.xy))));
        float sn,cs;
        sincos(angles.z,sn,cs);
        float3 lower=float3(float2(cs,sn)*sqrt(saturate(1.-angles.w*angles.w)),angles.w);
        float3 a=cross(restArm,upper);
        float3 upperPt=v+cross(a,v)+cross(a,cross(a,v))/max(.05,1.+dot(restArm,upper));
        float3 w=v-restArm*(29.4*bodyScale);
        float3 b=cross(restWrist,lower);
        float3 lowerPt=upper*(29.4*bodyScale)+w+cross(b,w)+cross(b,cross(b,w))/max(.05,1.+dot(restWrist,lower));
        float bend=WeightMap.y*smoothstep(-5.,3.,dot(w,normalize(restArm+restWrist)));
        float3 finalLocal=hinge+lerp(upperPt,lowerPt,bend);
        P=dirF*finalLocal.x+dirR*finalLocal.y+float3(0.,0.,finalLocal.z)-root+float3(CarryX,CarryY,CarryZ);
      } else {
        float along=saturate(.5+dot(root,dirR)*.028);
        float hem=pow(saturate((-root.z-52.)/62.),1.65);
        P+=dirF*((lerp(DrapeL,DrapeR,along)-16.)*hem);
      }
    }
    """

def connect(code):
    # Keep a lifted arm independent of the head and avoid twisting a forearm
    # through the ribs when the resident looks over a shoulder.
    return code.replace('float3 baseOffset=lerp(P,skull,follow);','float3 baseOffset=lerp(P,skull,follow*(1.-limb));').replace(
        'sincos(RibRoll,sp,cp);','stance=lerp(stance,.97,limb); ribs=lerp(ribs,1.,limb); sincos(RibRoll,sp,cp);')

