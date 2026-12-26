"""Articulated activity loops. Pose at 12 points and pack two harmonics into mesh UVs."""
from pathlib import Path
from math import *
import galilee_model as g
from galilee_model import rot,plus,unit,cross,tint,patch,tube,cord
from random import Random
body='Residents_Skin'
robe='Residents_Cloth'
headfile=Path(__file__).resolve().parents[1]/'ArtSource/Market/human.obj'
def read_head():
    verts=[];faces=[];inside=False
    for line in headfile.read_text().splitlines():
        if line.startswith('v '):
            x,z,y=map(float,line.split()[1:4]);verts.append(((y-.41)*10.8,x*10.6,(z-5.74)*10.45))
        if line.startswith('g '):inside=line=='g body'
        if inside and line.startswith('f '):
            f=[int(s.split('/')[0])-1 for s in line.split()[1:]]
            if min(verts[j][2] for j in f)>-1:
                for k in range(1,len(f)-1):faces.append((f[0],f[k+1],f[k]))
    keys=sorted(set(i for f in faces for i in f));ids={j:i for i,j in enumerate(keys)}
    return [verts[i] for i in keys],[tuple(ids[i] for i in f) for f in faces]
HEAD=read_head()
def scale(p,s):return tuple(a*s for a in p)
def sub(p,q):return tuple(a-b for a,b in zip(p,q))
def mix(p,q,s):return plus(p,scale(sub(q,p),s))
def ell(m,p,d,c,n=12,a=0):
    def at(u,v):
        t=u*tau;el=(v-.5)*3.138
        return plus(p,rot((d[0]*cos(t)*cos(el),d[1]*sin(t)*cos(el),d[2]*sin(el)),a))
    patch(m,n,8,at,c,(1,.6))
def link(m,p,q,shape,c,n=12,fold=0):
    axis=unit(sub(q,p));lateral=unit(cross(axis,(0,1,0)));up=cross(axis,lateral)
    def f(u,v):
        idx=int(round((len(shape)-1)*v));radius=shape[idx]*(1+fold*sin(u*44+v*2))
        return plus(mix(p,q,v),plus(scale(lateral,radius*cos(tau*u)),scale(up,radius*sin(tau*u))))
    patch(m,n,len(shape)-1,f,c,(.63,.85))
def resident_arm(style, sign, shoulder, a):
    """Keep the arm bones constant as the hand travels from a hip to a working reach."""
    speaker=style in (0,4)
    active=sign==(-1 if speaker else 1)
    # The low end of this arc is also the travelling pose in ResidentMotion.
    # Lift the elbow clear of the garment before rotating the forearm in.
    reach=.5+.5*cos(a+.35)
    if active:
        forward=-3.35+reach*(12.0 if speaker else 10.3)+1.55*sin(a-.46)
        outer=3.9+(5.2 if speaker else 2.6)*reach+1.1*sin(a+.6)
        angle=.38+reach*(1.55 if speaker else 1.26)+.083*sin(a)
        inward=(-.11 if speaker else -.04)+reach*(.27 if speaker else .52)
    else:
        # The other hand has its own beat. On the return the elbow folds
        # before the palm settles, so the two arms never mirror one another.
        # Each row is (elbow trail, base flexion, tuck, phase delay, flare).
        trail,base,fold,delay,flare={
            0:(-4.8,.38,.54,.53, .9), 1:(-2.5,.37,.64,.60, .3),
            2:(-4.6,.36,.92,.95,1.1), 4:(-5.1,.48,.37,.80, .6),
            5:(-3.6,.33,.46,.56,-.2),
        }[style]
        bend=.5+.5*cos(a+.35-delay)
        forward=trail+3.6*bend+1.55*sin(a+.05)
        outer=4.3+flare+.9*sin(a-.28)+2.8*bend
        angle=base+fold*bend+.055*sin(a+.3)
        inward=-.19+(.65 if style==2 else .43)*bend
    outer+=2.1 if style==2 else .6
    elbow=plus(shoulder,(forward,sign*outer,-sqrt(29.4**2-forward**2-outer**2)))
    wrist=plus(elbow,scale((sin(angle)*cos(inward),-sign*sin(angle)*sin(inward),-cos(angle)),25.25))
    return elbow,wrist

def pose(kind,style,t,phase,detail=None):
    R=Random(1241+style)
    skin=[(.39,.18,.095),(.34,.149,.079),(.48,.233,.123),(.29,.124,.057)][style%4]
    hair=(.034,.018,.012) if style!=4 else (.119,.089,.059)
    cloth=[(.46,.279,.15),(.19,.27,.34),(.44,.18,.082),(.56,.431,.269),(.16,.108,.074),(.096,.151,.188),(.18,.23,.115)][style%7]
    stripe=tint(cloth,.33)
    if detail:
        skin=detail.SKIN[style]
        hair=detail.HAIR[style]
    a=t+phase
    pulse=sin(a)+.18*sin(2*a-.52)
    work=kind in ('net','haul')
    emph=kind=='talk'
    lean=(10 if work else 1)+(3.2 if work else .9)*pulse
    side=1.42*sin(a-.6)
    if detail:
        lean+=(-.7,1.3,1.,-2.,1.8,-1.,-.6)[style]
        side+=(-1.4,1.,-.6,1.6,1.,-.5,1.2)[style]+.54*sin(2*a+style)
    def spine(z):return (lean*max(0,(z-86)/61),side*max(0,(z-50)/95),z+.44*cos(a+.4)*max(0,(z-90)/60))
    # Pair of planted sandals and tapered calves.
    for sign in [-1,1]:
        ankle=(sign*7,sign*12,8);knee=(sign*5+4,sign*10,51)
        if detail:
            from sandals import legs
            legs(style,sign,ankle,knee,skin,hair)
            continue
        link(body,ankle,knee,[3.25,3.5,5.7,5.2,5.55],skin)
        ell(body,plus(ankle,(6,0,-4.2)),(13.6,5,3.9),skin,14)
        ell(body,plus(ankle,(6,0,-6.2)),(14.2,5.5,1.62),hair)
        for offset in (1,10):
            cord(body,[plus(ankle,(offset,5.1*cos(j*pi/8),-6+6*sin(j*pi/8))) for j in range(9)],1.,(.104,.053,.029))
    def fabric(u,v):
        z,depth,width=[(39,19,27),(40,19,27),(44,19,26),(47,18,26),(64,16,22),(85,13,20),(94,11,17),(97,12,17),(101,14,20),(108,14,19),(126,15,20),(135,13,24),(140,11,21),(142,8,15),(144,7,7)][round(14*v)]
        h=u*tau
        folds=(1.17+.73*(1-v))*sin(h*13+v*2+.18*sin(a))+1.03*cos(21*h-3*v)+.62*sin(h*6+8*v)
        p=plus(spine(z),((depth+folds)*cos(h)+sin(h*2+a)*(1-v)**3,(width+folds)*sin(h),2.1*sin(4*h+v)*(1-v)+1.45*cos(h*2+v)))
        detail=stripe if round(14*v) in (1,6,7,14) else cloth
        return (*p,u*2,v*2,tint(detail,.77+.072*folds))
    if detail:detail.garments(style,a,spine,cloth,stripe)
    else:patch(robe,64,14,fabric)
    for dz in [93,95,97]:
        cord(body,[plus(spine(dz),((11.7 if detail else 13.4)*cos(j*pi/21),(15.6 if detail else 19.5)*sin(j*pi/21),1.3*sin(j*pi/21))) for j in range(43)],1.1,(.138,.073,.029))
    # Elbows solve a fixed length triangle between the shoulder and moving wrist.
    tips=[]
    for sign in [-1,1]:
        shoulder=plus(spine(133),(0,sign*20,0))
        parcel=style==1 and sign>0 and getattr(detail,'parcel',False)
        if detail and not parcel:
            shoulder=plus(spine(133),(0,sign*(16.8 if style==2 else 18.3),-1.75))
        if detail and work:
            import net_grip
            elbow,wrist=net_grip.solve(style,sign,shoulder,a)
            tips.append(detail.arm(style,sign,shoulder,elbow,wrist,cloth,stripe,skin,True,False,a))
            continue
        if detail and not parcel and kind in ('rest','talk'):
            elbow,wrist=resident_arm(style,sign,shoulder,a)
            tips.append(detail.arm(style,sign,shoulder,elbow,wrist,cloth,stripe,skin,work,emph,a,loose=True))
            continue
        if detail and kind=='rest' and sign>0:
            # The listener's hand runs from the belt to the shoulder fold.
            note=.5+.5*cos(a+.35)
            wrist=(24+3.4*sin(a),9-5*note+1.7*cos(2*a),105+18*note)
        elif detail and kind=='talk' and sign>0:
            wrist=(19+6*sin(a-.6),25+3*sin(a),96+8*cos(a)-3*sin(2*a))
        elif work:
            h=a+sign*.57
            wrist=(42+6*sin(h),sign*(16+6*cos(h)),108+7*sin(h-.7)+3*cos(2*h))
        elif detail and emph:
            wrist=(34+7*sin(a),-24+8*cos(a),120+12*sin(a-.74)+3.7*cos(2*a))
        elif emph and sign<0:wrist=(32+6*sin(a),-24+8*cos(a),116+9*sin(a-.74)+4*cos(2*a))
        elif kind=='rest' and sign>0:wrist=(12,19,96)
        else:wrist=(5+1.53*cos(a+sign),sign*25.7,78+1.2*sin(a))
        d=sub(wrist,shoulder);length=sqrt(sum(k*k for k in d));axis=unit(d)
        bend=unit(cross(axis,cross((-1,sign*.48,-1.52),axis)))
        elbow=plus(mix(shoulder,wrist,.54),scale(bend,sqrt(max(0,29.8**2-(length*.54)**2))))
        if not detail:
            link(body,shoulder,elbow,[5.4,6.6,5.1,4.3],skin)
            ell(body,elbow,(4.5,4.6,4.4),skin)
            link(body,elbow,wrist,[4.3,5.1,4.7,3.,2.8],skin)
        end=mix(shoulder,elbow,.84)
        if detail:
            tips.append(detail.arm(style,sign,shoulder,elbow,wrist,cloth,stripe,skin,work,emph,a))
            continue
        link(robe,shoulder,end,[8.2,9.3,8.9,9.5,9.8],cloth,22,.11)
        ell(robe,shoulder,(9,8.55,8),cloth,16)
        link(robe,mix(shoulder,elbow,.8),end,[10,10],stripe,22,.08)
        palm=unit((.59,-sign*.62,-.69) if work else sub(wrist,elbow))
        tip=plus(wrist,scale(palm,8));tips.append(tip)
        link(body,wrist,tip,[2.7,3.84,3.35],skin)
        width=unit(cross(palm,(0,1,0)))
        for k in range(4):
            start=plus(tip,scale(width,(k-1.5)*1.56));joint=plus(start,scale(palm,3.63))
            cord(body,[start,joint,plus(joint,plus(scale(palm,1.7),(0,-sign*2,-.59)))],.88,skin)
        cord(body,[mix(wrist,tip,.46),plus(tip,(2.4,sign*1.2,2.25))],1.45,skin)
    if work and detail:
        net_grip.weave(body,tips,a)
    elif work:
        for j in range(9):
            def thread(u,v):
                p=mix(tips[0],tips[1],u)
                return plus(p,(3*sin(u*5+v*3)+6*v,(u-.5)*16*v,-55*v-8*sin(pi*u)))
            cord(body,[thread(j/8,k/9) for k in range(10)],.3,(.23,.135,.065),3)
            cord(body,[thread(k/9,j/8) for k in range(10)],.3,(.23,.135,.065),3)
    neck=spine(141)
    if not detail:tube(body,spine(132),plus(neck,(1,0,13)),6,c=skin,n=14)
    yaw=(.13 if emph else .087)*sin(a-.74)+.059*cos(2*a)
    pitch=(.45 if work else .048)+.075*sin(a-.12)+.041*cos(2*a)
    if detail:
        # Sight lines between the two pairs follow their actual separation.
        yaw+=(-.145,.29,.02,-.03,-.205,.485,-.02)[style]+.045*sin(a+.6*style)
        pitch+=.058*sin(2*a+.8)-.027 if kind=='rest' else .008
        if work:pitch+=.162-.071*cos(a)
    def head(p):
        x,y,z=p
        return plus(neck,rot((x*cos(pitch)+z*sin(pitch),y,z*cos(pitch)-x*sin(pitch)),yaw))
    if detail:
        detail.portrait(style,head,a,work,emph,hair)
        return
    verts,uv,cs,tri=g.groups[body];base=len(verts)
    for x,y,z in HEAD[0]:
        verts.append(head((x,y,z)));uv.append((y/15,z/26))
        cs.append(tint(skin,.64 if 13<z<16.7 and 1.3<abs(y)<5.1 else .83 if z<6.5 else 1))
    tri.extend(tuple(i+base for i in f) for f in HEAD[1])
    for s in [-1,1]:
        ell(body,head((9.1,s*3.25,14.44)),(1.25,1.29,.71),(.105,.067,.039),10,yaw)
        cord(body,[head((10.9-abs(k)*.14,s*(3.35+k),16.12-.18*k*k)) for k in range(-2,3)],.49,hair)
    # Wound linen, loose curls and beard.
    for j in range(88):
        ang=R.uniform(.79,tau-.79);z=R.uniform(8,14.6)
        ell(body,head((2.1+9.6*cos(ang),7.99*sin(ang),z)),(1.95,1.64,R.uniform(1.7,4.2)),tint(hair,R.uniform(.54,1.49)),6)
    if style!=2:
        for j in range(72):
            h=R.uniform(-1.49,1.49)
            z=R.uniform(4.2,7.3)+abs(h)*3
            ell(body,head((3.5+7.48*cos(h),5.87*sin(h),z)),(1.63,1.42,R.uniform(1.6,3.7)),tint(hair,R.uniform(.59,1.5)),6)
    cap=[(.46,.38,.247),(.172,.123,.085),(.21,.151,.081),(.49,.343,.16),(.27,.214,.157),(.17,.091,.05),(.59,.473,.298)][style%7]
    def wrap(u,v):
        angle=tau*u;h=v*pi/2
        rad=cos(h)*(1+.042*sin(36*angle+v*3)+.036*sin(36*v+angle*2))
        return head((2.2+12.8*rad*cos(angle),10.7*rad*sin(angle),17.52+13.15*sin(h)+.87*sin(angle*2+v*5)))
    patch(robe,46,19,wrap,cap)
    for z in (18.25,19.83,21.5):
        cord(robe,[head((2.2+11.91*cos(i*pi/22),10.32*sin(i*pi/22),z+1.24*sin(i*pi/11+z*.4))) for i in range(45)],1.36,cap,7)
    patch(robe,22,14,lambda u,v:head((-10.3+1.15*cos(16*u+3*v)-4*v,-9.4+19*u+3*v,19-22*v+sin(10*u))),cap)
def residents():
    # Positions leave a clear playable path from the street to the shore.
    roster=[(474,-263,.72,1.00,'talk'),(594,-149,-2.36,.98,'rest'),(1060,287,.65,.96,'net'),(1336,-185,-1.75,1.045,'haul'),(1660,111,1.81,1.02,'talk'),(1618,265,-1.87,.971,'rest'),(1808,-257,-2.16,.975,'net')]
    buffers={body:[[] for _ in range(6)],robe:[[] for _ in range(6)]}
    frames=12
    for j,(x,y,angle,size,role) in enumerate(roster):
        original=g.groups
        samples=[]
        for k in range(frames):
            g.groups=g.defaultdict(lambda:([],[],[],[]))
            pose(role,j,k*tau/frames,j*1.7)
            samples.append(g.groups)
        g.groups=original
        def install(name):
            v,tex,color,f=g.groups[name]
            base=len(v)
            v0,t,c,tr=samples[0][name]
            assert all(len(frame[name][0])==len(v0) for frame in samples)
            tex.extend(t);color.extend(c)
            f.extend(tuple(i+base for i in face) for face in tr)
            center=(x,y,g.ground(x,y)+.35)
            poses=[s[name][0] for s in samples]
            # Sampled in object space. Runtime only evaluates four basis coefficients.
            coeffs=[[1/frames]*frames]+[[2*fn(n*k*tau/frames)/frames for k in range(frames)] for n in (1,2) for fn in (sin,cos)]
            for ps in zip(*poses):
                axes=list(zip(*ps))
                ds=[rot(tuple(size*sum(p*w for p,w in zip(axis,weights)) for axis in axes),angle) for weights in coeffs]
                v.append(plus(center,ds[0]))
                pack=ds[1]+ds[2]+ds[3]+ds[4]
                for channel in range(6):buffers[name][channel].append(pack[2*channel:2*channel+2])
        install(body);install(robe)
    return buffers
if __name__=='__main__':
    print('head',len(HEAD[0]),len(HEAD[1]))
    anim=residents()
    for label,data in g.groups.items():print(label,len(data[0]),len(data[3]),max(abs(v) for c in anim[label] for p in c for v in p))
