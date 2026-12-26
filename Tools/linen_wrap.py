"""Linen wraps fitted to the four covered residents in their local head frames.

The lower ends tuck into the mantles at the collar, where the resident shader
blends head motion into the torso. No post-bake enlargement or new materials.
"""
from math import cos, exp, pi, sin, sqrt, tau

import galilee_model as model
from galilee_model import patch, tint
from harbor_people import robe


# Flax dye and woven selvedge.
WRAPS = {
    0: ((.326,.224,.139), (.181,.101,.063)),
    2: ((.382,.321,.227), (.105,.150,.139)),
    4: ((.427,.351,.253), (.216,.144,.092)),
    6: ((.231,.163,.099), (.130,.092,.071)),
}


def _crease(x):
    return exp(-x*x)


def _rows(x, table):
    for (x0,y0),(x1,y1) in zip(table,table[1:]):
        if x<=x1:
            t=max(0.,(x-x0)/(x1-x0))
            return y0+(y1-y0)*t*t*(3-2*t)
    return table[-1][1]


# Fall below the ears in centimetres, half angle of the opening by height,
# spread at the shoulders, and the height of a twisted band (None without one).
DRAPES = {
    0: (30., ((-14.,1.75),(2.,1.62),(11.,1.52),(16.,1.40),(19.4,1.16),(21.3,.80),(22.3,.02),(29.,0.)), .75, 20.9),
    2: (38., ((-2.,.68),(4.,.88),(10.,1.10),(16.,1.24),(20.5,1.10),(23.6,.74),(25.4,.02),(29.,0.)), 1., None),
    4: (36., ((-20.,1.45),(0.,1.50),(11.,1.46),(16.,1.38),(19.2,1.14),(21.,.78),(22.,.02),(29.,0.)), 1., 20.6),
    6: (11.5, ((-2.,2.4),(9.,2.1),(14.,1.72),(17.,1.42),(19.,1.14),(20.7,.76),(21.7,.02),(29.,0.)), -1.1, None),
}


def _headcloth(i, head, a, flax, edge):
    """A long linen veil laid over the hair. It rests on the crown, falls close
    past the temples and breaks into folds over the shoulders and nape.

    Each course runs from one free edge around the back to the other edge.
    """
    n,rows=112,54
    length,opening,spread,band=DRAPES[i]
    def surface(u,v):
        s=2*u-1
        angle=max(0.,(v-.50)/.50)*(pi*.5-.026)
        r=cos(angle)
        z=17.4+11.5*sin(angle)-max(0.,.50-v)*2.*length*.5
        z0=z
        # Half angle of the opening: set back on the hair, close at the cheek,
        # drawn together again below the chin.
        cut=_rows(z,opening)
        theta=pi+(pi-cut)*s
        c,q=cos(theta),sin(theta)
        front,back=max(0.,c),max(0.,-c)
        low=min(1.,max(0.,(17.4-z)/19.))
        hem=1-abs(s)
        # Smooth over the crown. Folds begin where the cloth leaves the head.
        loose=min(1.,max(0.,(22.5-z)/15.))**1.25
        w=theta+.16*sin(2*theta+.7)+.05*sin(5*theta)+.10*low*sin(a+theta)
        ridge=.5+.5*sin(7*w+.07*z+i)
        fold=1.9*ridge**.62-1.15+.38*sin(15*w+1.1)
        relief=loose*(1.15*fold)*(.35+.65*min(1.,hem*7.))
        # Slack between the crown and the nape, pulled up at the temples.
        relief+=.30*sin(.62*z+2.6*abs(q)+.8)*(1.-loose)*min(1.,max(0.,(26.5-z)/6.))
        # Follow the narrow jaw at the opening and spread over the shoulders.
        side=8.75-1.35*front*min(1.,max(0.,(18.-z)/8.))*(1.-low)+3.3*spread*low**1.4
        depth=11.25+.45*back+1.9*spread*low**1.5*back
        if band:
            # The band gathers the crown into short tucks above it.
            relief+=.42*(.5+.5*sin(19*theta+2.*sin(3*theta)))**.7*_crease((z-band-2.4)/2.2)
        relief+=.5*sin(1.6*c*3+2.2*q+i)*sin(angle*2.)**2
        x=1.41+r*(depth+relief)*c
        y=r*(side+.85*relief+.25*sin(a)*low)*q
        z+=r*(.35*sin(2*theta+.4)+.25*relief)-1.6*low*back-.8*low*s
        # Room for the hair above the ears.
        full=.85*_crease((z-17.5)/4.2)*min(1.,2.2-abs(c)*1.2)
        x+=full*c
        y+=full*q
        # A soft turned edge, not a brim.
        roll=_crease((hem-.02)/.02)*min(1.,cut*3.)
        x+=.18*roll*c
        y+=.18*roll*q
        k=round(hem*n/2)
        # The ears push nothing out. The cloth hangs over them.
        if z>19.3:x,y,z=over(i,x,y,z,.75*min(1.,(z-19.3)/1.2))
        yarn=edge if k in (2,3,5) and cut>.03 else flax
        # The dye stays put while the folds move.
        still=theta+.16*sin(2*theta+.7)+.05*sin(5*theta)
        worn=loose*(1.9*(.5+.5*sin(7*still+.07*z0+i))**.62-1.15)*(.35+.65*min(1.,hem*7.))
        tone=.95+.17*worn-.10*_crease((hem-.05)/.02)
        return (*head((x,y,z)),u*2.25,.51+v*1.18,tint(yarn,max(.5,tone)))
    patch(robe,n,rows,surface)
    verts,uv,col,faces=model.groups[robe]
    pole=len(verts)
    verts.append(head((1.41,0.,28.9)))
    uv.append((1.125,1.72))
    col.append(tint(flax,.91))
    for j in range(pole-n-1,pole-1):
        faces.append((j,pole,j+1))
    for side in (0,1):
        def underside(u,v):
            x,y,z,s,t,c=surface(side,u*35/rows)
            zero=head((0.,0.,0.))
            inside=head((-.39*v,(side*2-1)*.23*v,.20*v))
            return (x+inside[0]-zero[0],y+inside[1]-zero[1],z+inside[2]-zero[2],
                    s+.015*v,t,tint(c,.62))
        patch(robe,35,2,underside,reverse=side==0)


def over(i,x,y,z,gap):
    from resident_groom import clear
    return clear(i,x,y,z,gap)


def _band(i, head, flax, edge):
    """Two twisted strands of cloth hold the veil above the ears."""
    height=DRAPES[i][3]
    rz=sqrt(max(.05,1.-((height-17.4)/11.5)**2))
    def ring(u,v):
        t,w=u*tau,v*tau
        twist=.92+.17*abs(sin(w+7*t))
        z=height+1.25*cos(t)+.35*sin(2*t+i)
        r=sqrt(max(.05,1.-(max(0.,z-17.4)/11.5)**2))/rz
        depth,side=(11.25*rz)*r+.42,(8.75*rz)*r+.46
        x=1.41+(depth+.72*twist*cos(w))*cos(t)
        y=(side+.72*twist*cos(w))*sin(t)
        return (*head((x,y,z+1.02*twist*sin(w))),u*2.4,.5+.2*v,
                tint(edge,1.25*(.62+.5*abs(sin(w+7*t)))))
    patch(robe,120,14,ring,reverse=True)


def headgear(i, head, a):
    """Append the wrap to Residents_Cloth in the same order for all pose samples."""
    if i not in WRAPS:
        return
    flax, edge = WRAPS[i]
    _headcloth(i,head,a,flax,edge)
    if DRAPES[i][3]:
        _band(i,head,flax,edge)


def _verify():
    """Exercise the actual body rig in memory without touching resident bakes."""
    from types import SimpleNamespace
    import numpy as np
    import harbor_people as body
    import villagers as cast

    rig = SimpleNamespace(SKIN=cast.SKIN,HAIR=cast.HAIR,
                          arm=lambda *args,**kwargs: (args[4],args[4]), garments=lambda *args: None,
                          portrait=lambda i,head,a,*args: headgear(i,head,a))
    def harmonics(t):
        return np.column_stack([np.ones_like(t),np.sin(t),np.cos(t),np.sin(t*2),np.cos(t*2)])
    basis = harmonics(np.arange(10)*tau/10).T
    basis[1:] *= 2
    samples = harmonics(np.arange(32)*tau/32) @ basis / 10.
    for i,(_,_,_,scale,role) in enumerate(cast.ROSTER):
        model.groups.clear()
        headgear(i,lambda p:p,0.)
        points,uv,dye,faces = map(np.asarray,model.groups[robe])
        if i not in WRAPS:
            assert not len(points)
            continue
        assert 0 < dye.min() <= dye.max() <= 1. and 0 <= uv[:,0].min() <= uv[:,0].max() < 3.8
        brow = cast.identity(i)[3]
        front = (points[:,0]>6.6) & (abs(points[:,1])<7.)
        assert points[front,2].min() > brow[:,2].max() + 1.
        frames = []
        for k in range(10):
            model.groups.clear()
            body.pose(role,i,k*tau/10,i*1.71,rig)
            p,t,c,f = model.groups[robe]
            assert np.array_equal(t,uv) and np.array_equal(c,dye) and np.array_equal(f,faces)
            frames.append(p)
        decoded = samples @ np.reshape(frames,(10,-1))*scale
        assert np.isfinite(decoded).all()
        for vertices in decoded.reshape(32,-1,3):
            x,y,z = vertices[faces].transpose(1,0,2)
            assert np.linalg.norm(np.cross(y-x,z-x),axis=1).min() > .001
        print(f'Resident {i} passed at 32 phases with {len(faces)} triangles')


if __name__=='__main__':
    _verify()
