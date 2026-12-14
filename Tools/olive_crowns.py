"""Leafy, drooping extensions for the three olive trees closest to the landing."""
from math import atan2,cos,sin,sqrt,pi,tau,hypot
from random import Random
from galilee_model import ground,plus,tint

TREES=((799,-518,532),(775,735,485),(-820,-422,584),(-1160,620,482),(1330,-1290,540))

def _boughs():
    """Replay just the olive generator without disturbing the landscape or its RNG."""
    import harbor_land
    from types import FunctionType
    rng=Random(625)
    # Architecture used exactly this many uniform calls before planting the trees.
    # The expensive desktop reference below checks that the two streams agree.
    for _ in range(26120):rng.random()
    records=[]
    def record(name,start,end,*args,**kwargs):
        if kwargs.get('n')==3:records.append((start,end))
    fn=harbor_land.olive
    local=dict(fn.__globals__,r=rng.uniform,choose=rng.choice,tube=record,leaf=lambda *a,**k:None)
    replay=FunctionType(fn.__code__,local)
    for tree in TREES:replay(*tree)
    assert len(records)==784*len(TREES)
    return records

def _mix(a,b,t):
    return tuple(u+t*(v-u) for u,v in zip(a,b))

def generate():
    """Return world-space mesh buffers for M_Orchard. Lengths are centimetres."""
    records=_boughs()
    R=Random(41408)
    r=R.uniform
    verts,uv,colors,faces=[],[],[],[]
    # Shade on mature interior shoots, lighter grey-green new growth at the tips.
    mature=((.074,.107,.043),(.091,.133,.049),(.085,.138,.082),(.122,.158,.060))
    new=((.192,.233,.112),(.218,.253,.14),(.166,.225,.135),(.185,.221,.088))
    def vertex(p,phase,flex,color):
        verts.append(p)
        uv.append((phase,flex))
        colors.append(color)
    def shoot(p,q,anchor,azimuth,span,drop,bend,base,tip,size):
        root=_mix(p,q,anchor)
        # Each shoot curves down under its weight. Wind offsets grow continuously
        # from the fixed wooden twig, including the roots of the leaves.
        angle=azimuth
        phase=.014*root[0]+.011*root[1]+.58*sin(root[2]*.07)
        soft=r(.87,1.52)
        rise=r(.17,.35)*span
        n=5
        path=[]
        first=len(verts)
        for j in range(n+1):
            t=j/n
            angle=azimuth+t*bend
            d=span*(1.22*t-.22*t*t)
            center=plus(root,(d*cos(angle),d*sin(angle),rise*sin(pi*t)-drop*t*t))
            path.append(center)
            f=soft*t**1.5
            col=_mix((.069,.060,.029),(.154,.166,.055),t)
            radius=.34-.24*t
            # Three-sided taper in the plane transverse to this part of the arc.
            pitch=atan2(pi*rise*cos(pi*t)-2*drop*t,span*(1.22-.44*t))
            for i in range(3):
                a=i*tau/3
                w=radius*cos(a)
                h=radius*sin(a)
                side=(-sin(angle)*w-h*cos(angle)*sin(pitch),
                      cos(angle)*w-h*sin(angle)*sin(pitch),h*cos(pitch))
                vertex(plus(center,side),phase+.012*i,f,col)
                if j:
                    lo=first+(j-1)*3
                    k=lo+i
                    l=lo+(i+1)%3
                    faces.extend(((k,k+3,l),(k+3,l+3,l)))
        # Opposite, decussate pairs. The final leaves are smaller and tend to
        # follow the stem. Midrib and tilted edges give each blade four facets.
        orientation=r(-pi,pi)
        count=R.randint(9,12)
        for j in range(count):
            t=(j+r(.67,1.01))/count
            t=min(t,.997)
            idx=int(n*t)
            s=n*t-idx
            start=_mix(path[idx],path[idx+1],s)
            f=soft*((1.-s)*(idx/n)**1.5+s*((idx+1)/n)**1.5)
            orientation+=r(1.31,1.78)
            tint_ring=_mix(base,tip,.11+.73*t**1.7)
            length=size*(.87+.23*sin(pi*t)-.23*t**4)
            for sign in (-1,1):
                angle=azimuth+t*bend+sign*(.97+r(-.18,.16)+.39*sin(orientation))
                elev=r(-.37,.19)+.37*sign*cos(orientation)-.28*t
                reach=length*r(.80,1.13)
                w=reach*r(.113,.17)
                tilt=.56*sign*cos(orientation)+r(-.46,.52)
                col=tint(tint_ring,r(.82,1.14))
                if tilt>.58:col=_mix(col,(.239,.27,.19),.39)
                first=len(verts)
                for k,(u,l,c) in enumerate(((0,0,.57),(.43,-1,.92),(.48,0,1.1),(.44,1,.78),(1,0,1.04))):
                    along=reach*u*cos(elev)
                    transverse=w*l*cos(tilt)
                    z=reach*u*sin(elev)+w*(.82*sin(pi*u)-.38*abs(l)+l*sin(tilt))
                    point=plus(start,(along*cos(angle)+transverse*sin(angle),
                                      along*sin(angle)-transverse*cos(angle),z))
                    vertex(point,phase+l*.07,f+u*.49,tint(col,c))
                faces.extend((first+a,first+b,first+c) for a,b,c in
                             ((0,2,1),(0,3,2),(1,2,4),(2,3,4)))
    for index,pockets in ((0,94),(1,85),(4,54)):
        x,y,h=TREES[index]
        twigs=records[index*784:(index+1)*784]
        # Favour exposed lateral and lower tips facing the lane. A second
        # correlated weight makes distinct patches instead of uniform spacing.
        scored=[]
        for p,q in twigs:
            dx,dy=q[0]-x,q[1]-y
            radius=hypot(dx,dy)
            toward=dy*(1 if y<0 else -1)
            weight=max(.2,min(1.16,(radius-67)/155))
            weight*=max(.15,1.+.0037*toward)
            weight*=1.28-min(.85,max(0.,q[2]/h-.51))
            weight*=1.+.36*cos(.039*q[0]+.023*q[1])+.23*sin(.043*q[2]-.012*q[1])
            if radius>92 and q[2]>214 and (q[0]>674 or abs(q[1])<380 or q[2]>359):
                scored.append((R.random()**(1./weight),p,q))
        chosen=[]
        for _,p,q in sorted(scored,reverse=True):
            if any(sum((u-v)**2 for u,v in zip(q,other))<28**2 for other in chosen):continue
            chosen.append(q)
            if len(chosen)>pockets:break
            outward=atan2(q[1]-y,q[0]-x)
            base,tip=R.choice(mature),R.choice(new)
            angle=outward+r(-.85,.85)
            reach=r(23,43)
            sag=r(16,41)
            size=r(8.1,12.2)
            for k,off in enumerate((0.,r(.51,1.26),r(-1.34,-.58))):
                if k==2 and R.random()<.32:break
                a=r(.88,.99) if k==0 else r(.56,.87)
                origin=_mix(p,q,a)
                length=reach*r(.72,1.16)
                drop=min(sag*r(.69,1.34),origin[2]-199.)
                shoot(p,q,a,angle+off,length,drop,r(-.29,.29),base,tip,size*r(.86,1.07))
        assert len(chosen)>=pockets
    assert len(verts)==len(uv)==len(colors) and len(faces)<=80000
    return verts,uv,colors,faces

def _reference():
    """Desktop regression test only. Record real branch end points from harbor_land."""
    import harbor_land as h,galilee_model as g
    stash=(h.R.getstate(),g.R.getstate(),h.r,h.leaf,h.tube,g.groups)
    from collections import defaultdict
    g.groups=defaultdict(lambda:([],[],[],[]))
    try:
        h.R.seed(625)
        draws=0
        def uniform(a,b):
            nonlocal draws
            draws+=1
            return h.R.uniform(a,b)
        h.r=uniform
        h.architecture()
        print('architecture draws before olives',draws,flush=True)
        captured=[]
        def branch(name,start,end,*args,**kwargs):
            if kwargs.get('n')==3:captured.append((start,end))
        h.tube=branch
        h.leaf=lambda *args,**kwargs:None
        for tree in TREES:h.olive(*tree)
        return captured
    finally:
        state,gs,h.r,h.leaf,h.tube,g.groups=stash
        h.R.setstate(state)
        g.R.setstate(gs)

if __name__=='__main__':
    import numpy as np
    assert _boughs()==_reference()
    print('All 3920 original branch segments matched')
    v,uv,c,f=map(np.asarray,generate())
    assert np.isfinite(v).all() and np.isfinite(uv).all() and np.isfinite(c).all()
    assert f.min()==0 and f.max()==len(v)-1
    assert c.min()>0 and c.max()<1 and uv[:,1].min()==0
    a,b,d=v[f].transpose(1,0,2)
    area=.5*np.linalg.norm(np.cross(b-a,d-a),axis=1)
    print(len(v),'vertices',len(f),'triangles, min triangle area',area.min())
    assert area.min()>.001
    print('Bounds',v.min(0),v.max(0),'flex',uv[:,1].max())
    for label,mask in [('lane south', (v[:,1]<0)&(v[:,1]>-915)),('lane north',v[:,1]>0),('shore',v[:,1]<-915)]:
        print(label,mask.sum(),v[mask].min(0),v[mask].max(0))
