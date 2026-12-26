"""Bake the cast to UE-ready mesh buffers. Run with desktop Python and NumPy."""
from pathlib import Path
from functools import lru_cache
from math import *
from random import Random
import sys,gzip,pickle
import numpy as np
import harbor_people as h,galilee_model as g
from linen_wrap import headgear
from mantle import outerwear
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
    import resident_groom
    resident_groom.append(i,head)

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

def arm(i,sign,shoulder,elbow,wrist,cloth,stripe,skin,work,emph,a,grip_override=None,loose=False):
    # Fit loose sleeves over the pivot and blend the hand's direction through the wrist.
    end=mix(shoulder,elbow,[.95,.90,.98,.80,.97,.92,.80][i])
    axis=unit(sub(end,shoulder));left=unit(cross(axis,(0,1,0)));up=cross(axis,left)
    def sleeve(u,v):
        az=u*tau
        k=round(v*38)
        cap=min(1.,k/8.)*pi/2
        s=min(1.,max(0.,(k-8)/28.))
        raised=emph or (not work and (sign>0 or i==2))
        reach=(.76,.73,.72,.74,.78,.74,.74)[i] if raised else 1.
        stop=mix(shoulder,elbow,reach) if raised else end
        # Cut as a straight tube, sewn on below the shoulder point. The crown
        # is low and leans into the body so the shoulder line runs on.
        lift=(1.2 if raised else .5)*cos(az)+.3*sin(2*az+.72*i)
        along=-(6.3 if i==2 else 6.9)*cos(cap)-lift*s*s
        pos=plus(mix(shoulder,stop,s),scale(axis,along))
        pos=plus(pos,(0,-sign*5.9*cos(cap)**1.2,0))
        # Folds hang from the shoulder and open toward the hem.
        b=az+.16*sin(2*az+i)+.10*sign*s
        fall=crease(5*b+i+sign)*(.20+1.05*s)
        fall+=.42*crease(11*b-1.42*s+i)*(.2+.6*s)
        # One or two bias creases where the elbow pushes the cloth up.
        tuck=sin(9.5*s+2.2*sin(az+.21*i)+i)*(.5+.5*cos(az))*exp(-((s-.6)/.3)**2)
        folds=fall+(.62 if raised else .46)*tuck
        volume=(6.0 if i==2 else 6.35)+.95*s
        rr=.042+sin(cap)*max(5.45,volume+folds)
        if k>=35:rr+=(.10,.02,-.45,-1.1)[k-35]
        if k>36:
            pos=plus(pos,scale(axis,-.25 if k==37 else -1.3))
        pos=plus(pos,plus(scale(left,rr*cos(az)),scale(up,rr*sin(az))))
        dye=(.312,.122,.058) if i==2 else cloth
        c=mix(dye,stripe,.75) if k in (33,36) else dye
        shade=max(.45,.90+.15*folds)
        if k>36:shade*=.57 if k==37 else .34
        return (*pos,u*1.4,v,tint(c,shade))
    patch(robe,54,38,sleeve)
    p,uv,tr=handmesh(sign)
    from rig_lab.hands import pose_fingers
    relaxed=0.
    # The lead hand opens to present goods. The support hand keeps its
    # thumb near its fingers as it folds toward the belt, then relaxes.
    support=loose and sign!=(-1 if emph else 1)
    tuck=(.5+.5*cos(a+.35-(.95 if i==2 else .6))) if support else 0.
    if loose and grip_override is None:
        active=sign==(-1 if emph else 1)
        lift=(.5+.5*cos(a+.35)) if active else 0.
        relaxed=1.-lift-.23*tuck
        # Stagger the relaxed cascade from index to small finger.
        grip_override=tuple((value+.026*sin(a+.48*j))*(1.-.61*lift+.15*tuck)
                            for j,value in enumerate((.33,.385,.425,.46,.51)))
    if work:
        import net_grip
        grip_override=net_grip.grip(sign,a)
    p=pose_fingers(p,sign,work,emph,a,*handspace(sign)[:2],grip_override=grip_override,relaxed=relaxed)
    fwd=np.asarray(unit(sub(wrist,elbow)))
    # Let the fingertips trail the loose sleeve instead of curling into the
    # hip pleats. Ease back to the grip orientation for a lifted forearm.
    away=-.08+.16*max(0.,-fwd[2]) if loose else -.08
    fingers=np.asarray(net_grip.palm(fwd,sign,a) if work else unit(plus(fwd,(.14,sign*away,.24*sin(a) if emph else 0))))
    # Thumb points towards the sky on the raised arm and forward on the relaxed one.
    def frame(f,at_wrist=False):
        thumb=unit(cross(f,(0,1,0)))
        palm=cross(f,thumb)
        if loose:
            # The thumb leads as a relaxed arm drops. Only supinate during
            # the open phase of a speaking gesture, not while standing idle.
            active=sign==(-1 if emph else 1)
            lift=(.5+.5*cos(a+.35)) if active else 0.
            turn=sign*(-.09+.066*sin(a-.7)+lift*(.78 if emph else -.17)-.32*tuck)
        else:
            turn=sign*((.43+.112*cos(a+sign*.44)) if work else (.72+.32*sin(a-.48)) if emph and sign<0 else -.08)
        if at_wrist:
            # The knuckles run diagonally across the MPFB wrist frame.
            # Roll the palm inward toward the thigh, mirrored on each side.
            turn+=sign*.69*relaxed
        thumb=plus(scale(thumb,cos(turn)),scale(palm,sin(turn)))
        return np.array([f,thumb,cross(f,thumb)])
    q=p.copy()
    q[:,0]*=np.where(q[:,0]<0,np.linalg.norm(np.subtract(wrist,elbow))/23.62,1.)
    if work:
        # Centre the knuckle arch on the radius. The two hands are mirrored.
        q[:,1]-=np.maximum(q[:,0],0)*.139
        q[:,2]-=np.maximum(q[:,0],0)*.193*sign
    else:
        q[:,1]-=np.maximum(q[:,0],0)*.35
    blend=np.clip((p[:,0]+3)/7,0,1)[:,None]
    forearm=q@frame(fwd)
    if relaxed:
        # Distribute pronation along the radius. Keep the elbow seam fixed.
        roll=np.clip((p[:,0]+22.)/19.,0.,1.)[:,None]
        forearm+=roll*(q@frame(fwd,True)-forearm)
    xyz=wrist+forearm*(1-blend)+(q@frame(fingers,True))*blend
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
    if work:
        contact=xyz[list(net_grip.PADS)].mean(0)
        direction=unit(frame(fingers,True)[0]+.26*frame(fingers,True)[1])
        return tuple(contact),tuple(contact+np.asarray(direction)*2.65)
    return plus(wrist,scale(fingers,10.2))
def lerp_rows(z,table):
    """Smooth interpolation through (height, ...) rows."""
    k=1
    while k<len(table)-1 and z>table[k][0]:k+=1
    lo,hi=table[k-1],table[k]
    t=min(1.,max(0.,(z-lo[0])/(hi[0]-lo[0])));t=t*t*(3.-2.*t)*.5+t*.5
    return [p+(q-p)*t for p,q in zip(lo[1:],hi[1:])]
RINGS=44
BELT=(94.,99.6)
HEMS=(42,49,12,39,21,32,47)
# Height, depth in front, depth behind, half width. A loose linen tube held by
# a sash: narrow at the waist, bloused over it, sloping from neck to shoulder.
CUT=((88,12.4,12.9,16.9),(94,11.0,11.4,14.9),(99.6,11.1,11.4,14.9),
     (102.2,13.1,12.7,16.7),(106,13.4,12.8,16.4),(114,12.9,12.6,15.6),(122,12.8,13.0,15.4),
     (128,12.4,13.7,15.9),(132,11.8,14.4,16.6),(135,11.0,14.7,16.9),(137.5,10.4,14.4,16.0),
     (140,9.8,14.0,14.6),(142.3,9.0,10.3,11.6),(144.4,8.2,8.5,8.9))
def crease(x):
    """Rounded ridges with narrow valleys, the way hanging linen folds."""
    s=.5+.5*sin(x)
    return 1.9*s**.62-1.15
def garments(i,a,spine,cloth,stripe):
    hem=HEMS[i]
    broad=1+(.024,-.041,-.055,.05,-.02,.027,.01)[i]
    levels=[hem,hem+.6,hem+1.4,hem+2.4,hem+3.4,hem+4.5]
    levels+=[hem+4.5+(88-hem-4.5)*k/13 for k in range(1,14)]
    levels+=[91,94,96.8,99.6,100.8,102.2,104,106.4,109,112,115,118,121,124,127,129.5,132,134,136,138,140,141.6,143,144.4]
    assert len(levels)==RINGS-1
    levels.insert(19,89.6)
    pleats=(9,10,11,9,10,11,9)[i]
    def fabric(u,v):
        # The retouching pass turns the last ring inward and expects 120 sectors.
        k=round((RINGS-1)*v)
        z=levels[k]
        az=u*tau
        c,sn=cos(az),sin(az)
        free=min(1.,max(0.,(94-z)/(94-hem)))
        if z<88:
            flare=((88-z)/(88-hem))**.86
            knee=min(1.,(88-z)/34)
            front=12.4+(6.3 if i==2 else 5.1)*knee+1.3*flare
            back,width=12.9+5.1*flare,16.9+(4.6 if i!=2 else 3.9)*flare
        else:
            front,back,width=lerp_rows(z,CUT)
        width*=broad
        depth=front if c>0 else back
        # Pleats start at the sash and drift, merge and widen toward the hem.
        # They wander on the way down instead of falling like fluting.
        b=az+.085*sin(2*az+i)+.05*sin(3*az+1.7*i+.8*free)+.03*free*sin(a)
        b+=.036*sin(.125*z+3*az+i)+.040*cos(4*az+.069*z)
        skirt=crease(pleats*b+1.63*i+.5*sin(2*az+free))
        skirt=skirt*(.55+.45*sin(3*az+2.1*i))+.42*crease((pleats*2+1)*b-1.2*free+i)*(1.-.45*free)+.30*sin((pleats*3+2)*b+i)
        fold=(.42+2.25*free**.6)*skirt
        if z<80:
            # A forward knee lifts the cloth through the long skirts as it bends.
            fold+=1.12*exp(-((z-51)/16)**2)*max(0.,cos(az-.64))**6
        if z>=94:
            rise=z-99.6
            # Gathers crowd over the sash and die out below the ribs.
            gather=crease(15*b+.9*i+.7*sin(4*az))*(1.05+.5*sin(5*az+i))*exp(-max(0.,rise)/12.)
            # Long soft falls from each shoulder, swagged across the chest.
            hang=crease(7*b+.11*z*(1. if i%2 else -1.)+2.2*i)*1.45*exp(-((z-116)/18)**2)
            swag=sin(.52*z-3.1*abs(sn)**1.4+i)*max(0.,c)**1.2*.95*exp(-((z-127)/11)**2)
            span=sin(.45*z+2.4*abs(sn)+i)*max(0.,-c)**1.2*.7*exp(-((z-124)/12)**2)
            # Broken cross folds where the cloth is slack over the ribs.
            pinch=.55*sin(.43*z+3*sin(3*az)+i)+.34*cos(.8*z+6*cos(2*az-i))
            pinch=pinch*exp(-((z-109)/14)**2)+.32*sin(23*b+.84*cos(.2*z))
            fold=gather+hang+swag+span+pinch
            if z<BELT[1]:fold*=.35
            # Keep the seam under each arm flat and the neck edge clean.
            fold*=1.-.72*abs(sn)**8*min(1.,max(0.,(z-108)/12.))
            fold*=min(1.,max(0.,(145.5-z)/7.))
            # The blouse sags unevenly over the sash.
        sag=1.15*exp(-((z-102.2)/2.4)**2)*(.6+.4*sin(3*az+i))
        drop=free*(1.05*sin(3*az+i)+.8*cos(5*az+.34*i)+.48*sin(2*az+a))-sag
        # Shallow front neckline. The back stays high over the nape.
        scoop=min(1.,max(0.,(z-137.)/7.4))
        drop-=scoop*scoop*(3.3*max(0.,c)**3)+scoop*.55*sn*sn
        ex=c*(depth+fold)
        ey=sn*(width+fold)
        p=plus(spine(z),(ex+.65*sin(2*az+a)*free**3,ey,drop))
        dye=(.312,.122,.058) if i==2 else cloth
        color=dye
        if k in (1,4,RINGS-1):color=mix(dye,stripe,.76)
        if k==3:color=mix(dye,(.54,.382,.22),.38)
        if i in (1,3,4,6) and k>=5:
            seam=abs(round(120*u)%60-30)
            if seam in (19,20,21):color=mix(dye,stripe,.72 if seam==20 else .32)
        return (*p,u*2,z/44,tint(color,max(.45,.93+.15*fold)))
    patch(robe,120,RINGS-1,fabric)
    outerwear(i,a,spine)

def bake(cloth_only=False,wardrobe=False,only=None,parcel=False):
    dest=base/'Tools/baked'
    dest.mkdir(exist_ok=True)
    detail=sys.modules[__name__]
    if cloth_only or wardrobe:
        from types import SimpleNamespace
        def layers(i,head,a,*_):
            headgear(i,head,a)
            if wardrobe:
                import resident_groom
                resident_groom.append(i,head)
        detail=SimpleNamespace(SKIN=SKIN,HAIR=HAIR,arm=arm,garments=garments,
                               portrait=layers,parcel=parcel)
    for i,(x,y,facing,size,role) in enumerate(ROSTER):
        if only is not None and i not in only:continue
        samples=[]
        for k in range(10):
            g.groups=g.defaultdict(lambda:([],[],[],[]))
            h.pose(role,i,k*tau/10,i*1.71,detail)
            samples.append(g.groups)
        angle=np.arange(10)*tau/10
        basis=np.stack([np.ones(10),2*np.sin(angle),2*np.cos(angle),2*np.sin(2*angle),2*np.cos(2*angle)])/10
        rotation=np.array([rot(p,facing) for p in np.eye(3)])
        dst={}
        if cloth_only or wardrobe:
            with (dest/f'resident{i}.bin').open('rb') as stream:dst=pickle.load(stream)
        # The wrist, shoulder and sleeve must always come from the same motion bank.
        for name in ([robe,body,'Hands_'+SKINS[i]] if wardrobe else [robe] if cloth_only else samples[0]):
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
        path=dest/('parcel.bin' if parcel else 'resident%d.bin'%i)
        with path.open('wb') as f:pickle.dump(dst,f,protocol=4)
        print(i,role,sum(len(data[0][0]) for data in dst.values()),'vertices',flush=True)
if __name__=='__main__':
    bake('--cloth-only' in sys.argv,'--wardrobe' in sys.argv)
    if '--cloth-only' not in sys.argv:
        bake(wardrobe=True,only=[1],parcel=True)

