"""Linen wraps fitted to the four covered residents in their local head frames.

The lower ends tuck into the mantles at the collar, where the resident shader
blends head motion into the torso. No post-bake enlargement or new materials.
"""
from math import cos, exp, pi, sin, sqrt, tau

import galilee_model as model
from galilee_model import patch, tint
from harbor_people import robe


# Flax dye, woven selvedge, handedness, half-angle of the nape panel,
# height of the folded band and length of the free end, in centimetres.
WRAPS = {
    0: ((.326,.224,.139), (.181,.101,.063),  1, 1.00, 5.35, 13.9),
    2: ((.382,.321,.227), (.105,.150,.139), -1, 1.98, 5.12, 22.4),
    4: ((.427,.351,.253), (.216,.144,.092), -1, 1.27, 6.02, 18.0),
    6: ((.231,.163,.099), (.130,.092,.071),  1,  .86, 3.94, 12.2),
}


def _crease(x):
    return exp(-x*x)


def _headcloth(head, a, flax, edge):
    """A single folded rectangle over the crown, breaking beside the cheeks.

    Each course runs from one free edge around the back to the opposite edge.
    The two ends meet above the forehead and the bottom falls into the scarf.
    """
    n,rows=112,54
    def surface(u,v):
        s=2*u-1
        # Parameterize the top as an ellipse, continuing vertically at the ear.
        angle=max(0.,(v-.57)/.43)*(pi*.5-.026)
        r=cos(angle)
        z=18.3+10.55*sin(angle)-max(0.,.57-v)*34.
        # The opening is rounded across the brow, tapering at the temple.
        mouth=min(1.,max(0.,(22.14-z)/6.52))
        jaw=min(1.,max(0.,(14.-z)/14.))
        cut=1.29*sqrt(mouth*(2.-mouth))-.24*jaw
        theta=pi+(pi-cut)*s
        lift=sin(theta*1.5+.83*v)*sin(theta*.5)**2
        roll=min(1.,max(0.,(v-.59)*3.3))
        free=1.-roll*roll*(3.-2.*roll)
        fold=theta+.084*sin(3*theta+v*2.8)+.23*v
        pinch=sin(10*fold)+.63*sin(16*fold+.82)+.35*sin(23*fold-2*v)
        hem=1-abs(s)
        binding=.32*_crease((hem-.027)/.027)-.18*_crease((hem-.068)/.023)
        relief=free*(.57*pinch+.37*lift)+binding*min(1.,cut*4.)
        fall=jaw*jaw*(3.-2.*jaw)
        # Give the back of the linen weight, with one corner over the collar.
        x=1.41+r*(11.57+relief+fall*2.41)*cos(theta)
        y=r*(9.62+.72*relief+fall*2.74)*sin(theta)
        y+=r*(.53*roll+.81*fall+.21*fall*sin(a))
        x+=fall*(1.33*s+.34*sin(4*theta+a))
        z+=r*(.73*sin(theta+.41)+.49*relief+.88*sin(2*theta+v)*roll)
        z-=fall*(4.18+1.58*s+2.47*max(0.,cos(theta)))
        # Two narrow colored warp strands and a shadowed return on both hems.
        yarn=edge if round(hem*n/2) in (1,3) and cut>0 else flax
        tone=.91+.19*relief-.15*_crease((hem-.064)/.027)*free-.18*fall
        return (*head((x,y,z)),u*2.25,.51+v*1.18,tint(yarn,tone))
    patch(robe,n,rows,surface)
    verts,uv,col,faces=model.groups[robe]
    pole=len(verts)
    verts.append(head((1.41,0.,28.85)))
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


def headgear(i, head, a):
    """Append the wrap to Residents_Cloth in the same order for all pose samples."""
    if i not in WRAPS:
        return
    flax, edge, hand, spread, height, length = WRAPS[i]
    if i == 2:
        return _headcloth(head,a,flax,edge)
    rx = 11.92
    ry = 9.42 if i == 0 else 9.04
    rz = 11.20 + (.34 if i == 4 else 0.)
    center = 1.44
    phase = .91*i

    def hem(t):
        # An exposed forehead and a low edge which turns down behind the ear.
        return (17.2 + 3.78*max(0.,cos(t))**1.6 + .52*hand*sin(t)
                + .33*cos(2*t+phase) + .16*sin(5*t-.81))

    def gather(t):
        # Narrow tucks between broader gathered folds, strongest at the back.
        curve = 7*t + .83*sin(3*t+phase) + phase
        return (.36*sin(curve) + .18*cos(13*t+phase) - .24*_crease(cos(curve*.5)/.28)
                + .075*sin(21*t-1.67))

    def crown(u,v):
        t = (u-.5)*tau
        bottom = hem(t) + .42
        # Leave a small final ring for the closing fan. No degenerate pole.
        phi = v*(pi*.5-.019)
        c, s = cos(phi), sin(phi)
        crease = gather(t + hand*.64*s)
        f = (.74-.24*cos(t))*crease
        z = 18.2 + rz*s + (bottom-18.2)*c*c + f*s*c
        r = c*sqrt(1.-((bottom-18.2)/rz)**2)
        tuck_front = .39*max(0.,cos(t))**3
        x = center + (rx+f-tuck_front)*cos(t)*r - (.52+.29*cos(phase))*s*s
        # The net mender's low band exposes the root of his left temple curl.
        tuck = .76*_crease((z-20.96)/1.4)*_crease((t+1.33)/.56) if i==6 else 0.
        y = (ry+f+tuck)*sin(t)*r + hand*.53*s*s
        return (*head((x,y,z)),u*2.,.62+.65*v,tint(flax,.90+.32*f+.07*s))

    n,rows = 80,18
    patch(robe,n,rows,crown)
    verts,uv,col,faces = model.groups[robe]
    pole = len(verts)
    verts.append(head((center-.52-.29*cos(phase),hand*.53,18.2+rz)))
    uv.append((1.,1.28))
    col.append(tint(flax,.97))
    for j in range(pole-1-n,pole-1):
        faces.append((j,pole,j+1))

    def binding(u,v):
        t = (u-.5)*tau
        side = hand*sin(t)
        z = hem(t) + (height-.48*cos(t)+.39*cos(3*t+phase))*v
        # A crossing fold with its own ridge and shaded underturn. Keep it
        # continuous around the temple, winding up from one side to the other.
        line = .38 + .22*side + .061*sin(3*t+phase)
        other = .76 - .095*side + .046*cos(4*t+phase)
        relief = .43*_crease((v-line-.097)/.108) - .20*_crease((v-line)/.054)
        valley = _crease((v-line)/.065)
        if i in (0,4):
            relief += .31*_crease((v-other-.089)/.12) - .13*_crease((v-other)/.064)
            valley += .86*_crease((v-other)/.069)
        relief += .37*_crease((v-.095)/.085) + .26*gather(t+.28*v)
        turn = _crease(v/.042)+_crease((v-1.)/.068)
        r = sqrt(1.-(max(0.,z-18.2)/rz)**2)
        lift = .65 + relief - .91*turn-.41*max(0.,cos(t))**3
        # The temple curls are wider than the underlying cranium.
        extra = .40*_crease((z-19.)/3.)
        x = center + (rx*r+lift)*cos(t)
        y = (ry*r+lift+extra)*sin(t)
        dye = edge if round(v*24)==3 else flax
        shade = .96 + .20*relief - .30*valley - .25*turn
        return (*head((x,y,z)),u*2.,.55+.18*v,tint(dye,shade))

    patch(robe,96,24,binding)

    # The back panel starts inside the binding. Unpin it gradually below
    # the band, gather it at the nape and tuck it into the collar.
    cols,rows = 48,22
    def veil(u,v):
        d = 2*u-1
        bias = .43*hand
        t = pi + spread*d*(1.-.19*v+.057*sin(5.*v+phase)) + bias*v
        theta = 31*u + .93*sin(8*u+2.3*v) + .71*sin(6*v+phase)
        fold = .74*sin(theta) + .30*sin(1.93*theta-.5*v) + .29*cos(12*u-3*v)
        swell = min(1.,v*5.)
        tuck = v**4
        offset = swell*(.76 + .78*fold + .24*sin(6.*u+4.*v)) - .55*(1.-swell)
        x = center + (rx+offset-3.4*tuck)*cos(t) - .53*v
        y = (ry+offset+.49-.94*tuck)*sin(t) + .36*v*v*sin(a+phase)
        z = 20.96 - length*v + .46*sin(3.*t+phase) + .54*v*fold
        z += 1.49*v*d*hand + .87*v*d*d
        rim = round(cols*min(u,1.-u))
        shade = .97+.19*fold-.18*_crease((rim-2)/1.05)-.25*tuck
        color = edge if rim in (1,4) else flax
        return (*head((x,y,z)),1.32*u,.6+v*.74,tint(color,shade))

    patch(robe,cols,rows,veil,reverse=True)
    for side in (0,1):
        def foldback(u,v):
            x,y,z,s,t,c = veil(side,u)
            # Return the narrow front edge toward the hair. Work in the same
            # head transform so the fold turns together with the rest of the veil.
            origin = head((0.,0.,0.))
            inner = head((-.48*v,(2*side-1)*.42*v,-.1*v))
            return (x+inner[0]-origin[0],y+inner[1]-origin[1],z+inner[2]-origin[2],
                    s+.032*v,t,tint(c,.74))
        patch(robe,rows,2,foldback,reverse=side==0)


def _verify():
    """Exercise the actual body rig in memory without touching resident bakes."""
    from types import SimpleNamespace
    import numpy as np
    import harbor_people as body
    import villagers as cast

    rig = SimpleNamespace(SKIN=cast.SKIN,HAIR=cast.HAIR,
                          arm=lambda *args,**kwargs: args[4], garments=lambda *args: None,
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
