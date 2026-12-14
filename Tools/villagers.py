"""Bake the cast to UE-ready mesh buffers. Run with desktop Python and NumPy."""
from pathlib import Path
from functools import lru_cache
from math import *
from random import Random
import sys,gzip,pickle
import numpy as np
import harbor_people as h,galilee_model as g
from galilee_model import patch,rot,plus,tint,unit,cross,cord,tube
from harbor_people import body,robe,mix,sub,scale,ell,link
base=Path(__file__).resolve().parents[1];src=base/'ArtSource/Faces'
# Locations and direction refer to the standing feet, in centimetres.
ROSTER=[(447,-281,.74,1.015,'talk'),(626,-166,3.31,1.014,'rest'),(50,205,-1.12,.968,'rest'),(1336,-195,-1.79,1.045,'haul'),(1678,105,2.16,1.009,'talk'),(1618,277,-1.98,.975,'rest'),(1808,-257,-2.16,.975,'net')]
SKIN=[(.30,.124,.066),(.32,.143,.084),(.41,.177,.104),(.19,.079,.044),(.34,.168,.091),(.33,.143,.068),(.24,.12,.059)]
HAIR=[(.042,.026,.018),(.026,.014,.010),(.027,.012,.008),(.018,.013,.011),(.136,.114,.091),(.036,.021,.014),(.041,.028,.02)]
SKINS=['Weathered','Young','Woman','Dark','Elder','Weathered','Young']
def obj(path,base=False):
    v=[];f=[];uv=[];active=not base
    for l in path.read_text().splitlines():
        if l.startswith('v '):v.append(list(map(float,l.split()[1:4])))
        if l.startswith('vt '):
            a,b=map(float,l.split()[1:3]);uv.append((a,1-b))
        if base and l.startswith('g '):active=l=='g body'
        if active and l.startswith('f '):
            poly=[tuple(int(t)-1 for t in key.split('/')[:2]) for key in l.split()[1:]]
            f.extend((poly[0],poly[i+1],poly[i]) for i in range(1,len(poly)-1))
    return np.array(v),np.array(uv),np.array(f)
V,UV,F=obj(h.headfile,True)
def region(coords,uvs,faces,keep):
    faces=faces[keep[faces[:,:,0]].all(axis=1)]
    keys,idx=np.unique(faces.reshape(-1,2),axis=0,return_inverse=True)
    return keys[:,0],uvs[keys[:,1]],idx.reshape(-1,3)
headmask=(V[:,1]>5.35)&(abs(V[:,0])<1.02)
HEAD=region(V,UV,F,headmask)
@lru_cache(None)
def target(name):
    changes=np.loadtxt(src/(name+'.gz'))
    delta=np.zeros_like(V)
    delta[changes[:,0].astype(int)]=changes[:,1:]
    return delta
@lru_cache(None)
def attachment(name):
    file='Eyes' if name=='high-poly' else name
    base,uvs,faces=obj(src/(file+'.obj'))
    if name=='high-poly':
        # The transparent corneas use a small island in the bottom right.
        # The opaque material shades the underlying sclera and iris directly.
        cornea = (uvs[faces[:,:,1]] > .87).all(axis=(1,2))
        assert cornea.sum() == 980
        faces = faces[~cornea]
    raw=(src/(name+'.mhclo')).read_text().split('verts 0')[1].splitlines()
    rows=np.array([list(map(float,l.split())) for l in raw if len(l.split())==9])
    assert len(rows)==len(base)
    return rows,region(base,uvs,faces,np.ones(len(base),bool))
def fitted(name,xy):
    rows,parts=attachment(name)
    xyz=(xy[rows[:,:3].astype(int)]*rows[:,3:6,None]).sum(axis=1)
    spans=np.array([abs(xy[5399,0]-xy[11998,0])/1.6482,abs(xy[791,1]-xy[881,1])/2.7213,abs(xy[962,2]-xy[5320,2])/2.2795])
    return xyz+rows[:,6:]*spans,parts
def emit(name,pts,uvs,colors,faces):
    v,t,c,f=g.groups[name];off=len(v)
    v.extend(pts.tolist());t.extend(uvs.tolist());c.extend(colors.tolist());f.extend((faces+off).tolist())
def transform(fn,points):
    origin=np.array(fn((0,0,0)))
    matrix=np.array([fn(a) for a in np.eye(3)])-origin
    return points@matrix+origin
@lru_cache(None)
def identity(i):
    weights=[(.34,.37,.2,.09),(.65,.06,.10,.19),(0,0,0,0),(.25,.19,.51,.05),(.09,.81,.06,.04),(.43,.18,.15,.24),(.25,.13,.29,.33)][i]
    new=V.copy()
    for w,key in zip(weights,('caucasian-male-young','caucasian-male-old','african-male-young','asian-male-young')):
        new+=w*target(key)
    if i==2:new+=target('caucasian-female-young')
    new+=target(['nose-curve-convex','nose-point-down','nose-greek-incr','nose-scale-horiz-incr','nose-hump-incr','nose-scale-depth-incr','nose-hump-incr'][i])*.49
    new+=target('mouth-corner-puller')*[.14,.36,.10,.19,.23,.26,.09][i]
    pivot=(new[5399]+new[11998])*.5
    widths=[1.045,.98,.94,1.06,.95,1.04,.96]
    def local(X):
        p=(X-pivot)[:,[2,0,1]]*[10.6,10.6*widths[i],10.54]+[1.83,0,18.54]
        return p
    xyz=local(new)
    eyes,eye_data=fitted('high-poly',new)
    brows,brow_data=fitted('eyebrow001',new)
    return xyz,local(eyes),eye_data,local(brows),brow_data
def headgear(i,head,a):
    basecol=[(.34,.234,.132),(.078,.061,.041),(.236,.252,.213),(.27,.19,.11),(.408,.334,.236),(.085,.115,.108),(.187,.134,.085)][i]
    if i in (1,3,5):
        # Vary parting, hairline, and crown volume. Short ridges beneath the
        # individual locks keep the scalp dark where the locks part.
        crown=(0,11.8,0,10.7,0,12.2,0)[i]
        def cap(u,v):
            t=tau*u
            el=v*pi*.498
            wave=.27*sin(29*t+el*4)+.24*cos(14*t-el*7)
            lower=17.76+3.15*cos(t)+.47*sin(5*t+i)
            pos=head((1.72+(11.77+wave)*cos(el)*cos(t),(8.82+wave)*cos(el)*sin(t),
                      lower+(17.96+crown-lower)*sin(el)))
            return (*pos,u,v,tint(HAIR[i],.76+.32*wave))
        patch(body,94,18,cap)
        rng=Random(9761+i)
        for j in range(370):
            t0=rng.uniform(-pi,pi)
            length=rng.uniform(.31,.72)
            top=rng.uniform(.91,1.55)
            drift=rng.uniform(.45,.78)*(-1 if i==1 else 1)
            width=rng.uniform(.034,.084)
            lower=17.76+3.15*cos(t0)+.53*sin(5*t0+i)
            def lock(u,v):
                t=t0+v*drift+width*(2*u-1)*(1-v**3)+.134*sin(5*v)
                el=top*(1-v)+(length-.45)*v
                rr=1+.043*sin(pi*u)+.071*sin(v*3)+.021*cos(v*9+j)
                return head((1.72+11.87*rr*cos(el)*cos(t),8.95*rr*cos(el)*sin(t),
                    lower+(18.13+crown-lower)*sin(el)+1.35*sin(pi*v)))
            patch(body,2,6,lock,tint(HAIR[i],rng.uniform(.46,1.51)))
        return
    def hood(u,v):
        t=u*tau;el=v*pi*.5
        # Loose asymmetrical linen around the skull.
        fold=sin(t*11+v*2)*.22+.33*cos(t*19-v*4)
        rad=cos(el)
        return head((2+(11.56+fold)*rad*cos(t),(9.99+fold)*rad*sin(t),18.55+(11.67+.45*cos(4*t)*rad)*sin(el)+1.28*sin(t+i)*rad))
    patch(robe,64,19,hood,basecol,(1,.5))
    for k in range((3,0,1,0,4,0,2)[i]):
        def band(u,v):
            t=u*tau
            b=sin(t*2+1.2*i+k*.6);s=sin(v*pi)
            z=18.17+1.37*k+v*2+1.43*sin(t+i+.37*k)+.52*b
            rho=1.03-.007*k*k+.024*s
            return (*head((2+11.65*rho*cos(t),9.94*rho*sin(t),z)),u*1.76,v*.075,tint(basecol,.57+.43*s+.064*b))
        patch(robe,64,6,band)
    length=[22,12,53,17,29,16,21][i]
    def hanging(u,v):
        t=pi+(u-.5)*(3.61 if i==2 else 1.81)
        rr=.94+v*.22+.05*sin(u*37+v*2)
        return head((2+11.8*rr*cos(t)-v*.65,9.98*rr*sin(t)+v*.55*cos(a),21-length*v+.54*sin(17*u)+1.9*v*cos(7*u)))
    patch(robe,38,16,hanging,tint(basecol,.84),(1,1))
@lru_cache(None)
def roots(i):
    pts=identity(i)[0];ids=HEAD[0];p=pts[ids]
    # Seed growth directly on the cheek, jaw and upper lip.
    cheek=(p[:,0]>3.1)&(p[:,2]>2.38)&(p[:,2]<(5.9+abs(p[:,1])*.62))&(p[:,0]>(9.35-abs(p[:,1])*.86))
    stache=(p[:,0]>10.8)&(abs(p[:,1])<3.15)&(p[:,2]>8.61)&(p[:,2]<9.75)
    rng=np.random.default_rng(222+i)
    def choose(mask,count):
        selection=np.unique(ids[mask])
        return rng.choice(selection,count,replace=True) if len(selection) else []
    return choose(cheek,[1340,0,0,1250,2200,1350,1280][i]),choose(stache,264 if i not in (1,2) else 0)
def portrait(i,head,a,work,emph,hair):
    xyz,eyes,eye_data,brows,brow_data=identity(i)
    ids,t,f=HEAD
    smile=(.11+.17*sin(a)) if not work else .035+.074*cos(a)
    talk=(.082+.058*sin(a+.3)+.038*cos(a*2)) if emph else .014+.012*sin(2*a)
    D=target('mouth-open')*talk+target('mouth-parling')*(talk*2)+target('mouth-corner-puller')*smile
    D+=target('eyebrows-left-up')*(.19+.25*sin(a))+target('eyebrows-right-up')*(.11+.21*sin(a-.55))
    p=xyz+D[:,[2,0,1]]*10.5
    blink=(target('eye-left-closure')+target('eye-right-closure'))[ids]
    encoded=np.clip(.502+blink[:,[2,0,1]]*[4,6,2.85],0,1)
    emit('Face_'+SKINS[i],transform(head,p[ids]),t,encoded,f)
    for key,vv,data in [('Iris',eyes,eye_data),('Brow',brows,brow_data)]:
        idx,uv,tr=data
        if key=='Brow':
            weights=attachment('eyebrow001')[0]
            offset=(D[weights[:,:3].astype(int)]*weights[:,3:6,None]).sum(axis=1)
            vv=vv+offset[:,[2,0,1]]*10.5
        else:
            # Rotate the sclera about its center, both eyes following one target.
            vv=vv.copy()
            for side in (-1,1):
                mask=vv[:,1]*side>0
                center=vv[mask].mean(axis=0)
                turn=.083*sin(2*a+.34)-.019*side+(-.02,.071,.0,.0,-.016,.16,0)[i]
                vv[mask]=(vv[mask]-center)@np.array([rot(row,turn) for row in np.eye(3)])+center
        value=(.44,.389,.32) if key=='Iris' else tint(hair,1.35)
        emit('Face_'+key,transform(head,vv[idx]),uv,np.tile(value,(len(idx),1)),tr)
    headgear(i,head,a)
    R=Random(785+i)
    # Tapered hair ribbons sweep down the jaw. Vary curvature and greying along each lock.
    for group,indices in enumerate(roots(i)):
        for idx in indices:
            x,y,z=p[idx]
            x+=R.uniform(-.11,.12);y+=R.uniform(-.16,.16);z+=R.uniform(-.12,.15)
            length=R.uniform(.58,1.28)*([3.35,.71,0,2.19,4.97,1.77,2.05][i] if group==0 else 1.46)
            side=1 if y>=0 else -1
            w=R.uniform(.087,.235)
            shade=tint(hair,R.uniform(.35,1.95))
            if i in (0,4) and R.random()<(.19 if i==0 else .44):shade=tint((.37,.33,.29),R.uniform(.32,1))
            def fiber(u,v):
                edge=(u-.5)*2*w*(1.05-v**2)
                return head((x-.19+sin(v*pi*.84)*.73+.18*v-edge*side*.53+.16*sin(v*11+y),y+edge+side*v*(.86 if group else -.26)+w*sin(v*8+x),z+.17-length*v))
            patch(body,1,3,fiber,shade)
    for j in range(405):
        t=R.uniform(1.05,tau-1.05);d=R.uniform(7.96,9.86);length=R.uniform(4,9)*(1.25-.4*cos(t))*(.74 if i==3 else 1.)
        def curl(u,v):
            theta=t+.13*sin(v*5+j)+.065*cos(v*10+t)+.133*(u-.5)*(1.08-v**4)
            rr=d+.38*sin(pi*u)+.53*sin(v*7+2*t)
            return head((1.86+rr*1.13*cos(theta),rr*sin(theta),20.12-length*v+.29*sin(9*u)))
        patch(body,2,5,curl,tint(hair,R.uniform(.59,1.48)))

@lru_cache(None)
def handspace(sign):
    # Real forearm and finger topology in a wrist-centred coordinate system.
    def convert(p):return np.array([p[2],p[0]*sign,p[1]])*10.44
    wrist=convert([4.312,2.452,1.757]);elbow=convert([3.129,3.493,.132])
    axis=unit(wrist-elbow)
    thumb=convert([3.984,2.11,2.682])-wrist
    normal=unit(cross(axis,thumb));side=unit(cross(normal,axis))
    pts=(V[:,[2,0,1]]*10.44-wrist)@np.array([axis,side,normal]).T
    mask=(V[:,0]*sign>1.78)&(V[:,1]<5.04)&(V[:,1]>.68)
    ids,uv,faces=region(V,UV,F,mask)
    return pts,ids,uv,faces

@lru_cache(None)
def handmesh(sign):
    pts,ids,uv,faces=handspace(sign)
    return pts[ids],uv,faces

def align(source,target):
    """Shortest-arc rotation on row vectors, preserving twist through the elbow."""
    x,y,z=cross(source,target)
    K=np.array([[0,z,-y],[-z,0,x],[y,-x,0]])
    return np.eye(3)+K+(K@K)/(1.+np.dot(source,target))

def arm(i,sign,shoulder,elbow,wrist,cloth,stripe,skin,work,emph,a,grip_override=None):
    # Fit loose sleeves over the pivot and blend the hand's direction through the wrist.
    end=mix(shoulder,elbow,[.89,.81,.96,.72,.91,.79,.72][i])
    axis=unit(sub(end,shoulder));left=unit(cross(axis,(0,1,0)));up=cross(axis,left)
    def sleeve(u,v):
        az=u*tau
        k=round(v*24)
        # Ease into the crown rather than capping the top of each sleeve with a ball.
        s=max(0.,(v-.21)/.79)
        cap=min(1.,v/.21)*pi/2
        rr=sin(cap)*(.75*sin(8*az+s*1.8)+.76*sin(s*16+sin(4*az))+.6*sin(13*az+s))
        rr+=max(.04,sin(cap))*(8.04+1.54*s+.53*exp(-((s-.89)/.09)**2))
        pos=plus(mix(shoulder,end,s),scale(axis,-7.1*cos(cap)))
        pos=plus(pos,plus(scale(left,rr*cos(az)),scale(up,rr*sin(az))))
        c=stripe if k in (20,22,23) else cloth
        return (*pos,u*1.4,v,tint(c,.79+.14*cos(az*7+v)+.05*sin(s*14)))
    patch(robe,42,24,sleeve)
    p,uv,tr=handmesh(sign)
    from rig_lab.hands import pose_fingers
    p=pose_fingers(p,sign,work,emph,a,*handspace(sign)[:2],grip_override=grip_override)
    fwd=np.asarray(unit(sub(wrist,elbow)))
    fingers=np.asarray(unit((.67,-sign*.53,-.51+.09*cos(a)) if work else plus(fwd,(.14,-sign*.08,.24*sin(a) if emph else 0))))
    # Thumb points towards the sky on the raised arm and forward on the relaxed one.
    def frame(f):
        thumb=unit(cross(f,(0,1,0)))
        palm=cross(f,thumb)
        turn=sign*((-.54+.17*cos(a)) if work else (.72+.32*sin(a-.48)) if emph and sign<0 else -.08)
        thumb=plus(scale(thumb,cos(turn)),scale(palm,sin(turn)))
        return np.array([f,thumb,cross(f,thumb)])
    q=p.copy()
    q[:,0]*=np.where(q[:,0]<0,np.linalg.norm(np.subtract(wrist,elbow))/23.62,1.)
    q[:,1]-=np.maximum(q[:,0],0)*.35
    blend=np.clip((p[:,0]+3)/7,0,1)[:,None]
    xyz=wrist+(q@frame(fwd))*(1-blend)+(q@frame(fingers))*blend
    # Keep one continuous UV island and mesh from fingertips to inside the sleeve.
    # Transfer the reference upper arm to the humerus and skin the elbow crease.
    humerus=np.asarray(unit(sub(elbow,shoulder)))
    ref_upper=unit((.685,-.462,.57*sign))
    joint=p+np.array([23.62,0,0])
    distance=joint@unit(sub((-1,0,0),ref_upper))
    weight=np.clip((distance+4.)/8.,0,1)[:,None]
    weight=weight**2*(3-2*weight)
    upper=joint@align(ref_upper,(1.,0.,0.))@frame(fwd)@align(fwd,humerus)
    xyz=xyz*(1-weight)+(elbow+upper)*weight
    emit('Hands_'+SKINS[i],xyz,uv,np.tile((.502,.502,.502),(len(p),1)),tr)
    return plus(wrist,scale(fingers,10.2))
def garments(i,a,spine,cloth,stripe):
    hem=[42,49,12,39,21,32,47][i]
    def fabric(u,v):
        z,depth,width=[(hem,19,25),(hem+1,19,25),(hem+2,19,25),(hem+4,19,25),(hem+5,19,25),(hem+9,19,25),(hem+14,18,24),(hem+17,17,23),(75,16,21),(85,14,20),(94,11,17),(97,12,17),(101,15,20),(105,13,19),(112,14,20),(126,15,21),(135,13,24),(140,11,21),(142,8,15),(144,7,7)][round(19*v)]
        h1=u*tau
        folds=(1.2+.84*(1-v))*sin(h1*13+v*2+.24*sin(a+i))+1.06*cos(21*h1-3*v)+.64*sin(h1*6+8*v)+.35*cos(h1*33-v*6)
        folds*=.73+.26*cos(5*v+i)
        if z>100:
            folds+=.74*sin(.38*z+6*cos(h1)+i)+.6*cos(.27*z-14*sin(h1))
        width*=1+(.024,-.041,-.025,.05,-.02,.027,.01)[i]
        p=plus(spine(z),((depth+folds)*cos(h1)+sin(h1*2+a)*(1-v)**3,(width+folds)*sin(h1),1.87*sin(4*h1+v+i)*(1-v)+1.1*cos(h1*2+v)))
        shade=stripe if round(19*v) in (1,4,10,11,19) else cloth
        if i in (1,3,4,6) and round(120*u)%60 in (9,10,50,51) and 1<v*19<19:
            shade=tint(stripe,1.42)
        return (*p,u*2,z/44,tint(shade,.78+.097*folds+.052*sin(h1*4+3*v+i)))
    patch(robe,120,19,fabric)
    mantle=[(.168,.097,.044),(.36,.255,.138),(.29,.249,.17),(.147,.219,.212),(.266,.12,.054),(.309,.255,.15),(.184,.115,.068)][i]
    if i in [0,1,2,4,5]:
        # Long shoulder mantle runs from behind to the front, leaving both arms free.
        side=1 if i in (0,4,5) else -1
        def shawl(u,v):
            d=u*2-1;w=6.4 if i!=2 else 8.
            s=1-v*2
            z=144.35-abs(s)**1.73*(59 if v<.5 else 76)-2.53*d+.56*cos(6*u+v)+.31*sin(a+v)*d
            width=18.75-.88*cos(10*v)+.64*sin(19*v+u)
            x=(width-2.2*d+.84*cos(u*35+v*5)+.77*sin(u*18-v)+1.1*abs(s)**4)*tanh(s*5.74)
            y=side*(12.19+d*w+.65*cos(7*v)+.83*sin(v*16+u)-4*s*s)
            c=tint(mantle,.93+.15*cos(u*35+v*5))
            if round(u*32) in [1,3,29,31]:c=tint((.694,.447,.215),.73)
            return (*plus(spine(z),(x,y,0)),u*.56,v*3,c)
        patch(robe,32,50,shawl)
        # Returning the edges under the mantle avoids a sheet-thin silhouette.
        for edge in [0,1]:
            def piping(u,v):
                x,y,z=shawl(edge,u)[:3]
                return (x-1.42*v*tanh((.5-u)*5),y+.39*side*(1-2*edge)*v,z-1.07*v)
            patch(robe,50,2,piping,tint(mantle,.63),(.95,.06))
        for k in range(29):
            p=shawl(k/28,1)[:3]
            cord(robe,[p,plus(p,(.46*sin(k+a),.7*cos(k),-3.3-.89*sin(k*17)))],.17,mantle,3)
    # Woven sash, knot and two loose ends.
    def belt(u,v):
        t=u*tau
        z=90+v*9+1.44*cos(t+i)+.87*sin(4*t)
        rr=sin(t*9+v)*.63+sin(v*16+t*.2)*.42
        return (*plus(spine(z),((15.39+rr)*cos(t),(20.7+rr)*sin(t),0)),2*u,v*.31,tint(mantle,.66+.34*sin(pi*v)))
    patch(robe,66,13,belt)
    for k in range(2):
        def tail(u,v):
            return plus(spine(94-v*(25+9*k)),(17+v*3+sin(8*u+3*v),-6+k*4+u*5+sin(6*v+a)*v,0))
        patch(robe,8,17,tail,mantle,(.1,1))
    ell(robe,plus(spine(94),(17,-4,0)),(3,5,4),mantle)
def bake():
    dest=base/'Tools/baked'
    dest.mkdir(exist_ok=True)
    for i,(x,y,facing,size,role) in enumerate(ROSTER):
        samples=[]
        for k in range(10):
            g.groups=g.defaultdict(lambda:([],[],[],[]))
            h.pose(role,i,k*tau/10,i*1.71,sys.modules[__name__])
            samples.append(g.groups)
        angle=np.arange(10)*tau/10
        basis=np.stack([np.ones(10),2*np.sin(angle),2*np.cos(angle),2*np.sin(2*angle),2*np.cos(2*angle)])/10
        rotation=np.array([rot(p,facing) for p in np.eye(3)])
        dst={}
        for name in samples[0]:
            _,uv,c,faces=samples[0][name]
            frames=np.array([s[name][0] for s in samples])
            coeff=(basis@frames.reshape(10,-1)).reshape(5,-1,3)@rotation*size
            assert np.isfinite(coeff).all()
            v=coeff[0]+[x,y,g.ground(x,y)+.08]
            an=coeff[1:].transpose(1,0,2).reshape(-1,6,2).transpose(1,0,2)
            # Store a cast member index in the integer portion of UV0 for timing.
            tc=np.array(uv,float)
            tc[:,0]+=4*(i+1)
            dst[name]=((v.tolist(),tc.tolist(),np.array(c).tolist(),np.array(faces).tolist()),an.tolist())
        with (dest/('resident%d.bin'%i)).open('wb') as f:pickle.dump(dst,f,protocol=4)
        print(i,role,sum(len(data[0][0]) for data in dst.values()),'vertices',flush=True)
if __name__=='__main__':bake()

