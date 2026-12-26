"""Outer layers cut in each resident's moving local torso frame, in cm."""
from math import sin, cos, pi, tau, exp, sqrt, copysign
from galilee_model import patch, plus, tint, cord
from harbor_people import robe, mix

WOOL = ((.173,.094,.048),(.354,.258,.15),(.148,.196,.167),(.15,.20,.196),
        (.352,.176,.091),(.362,.295,.176),(.196,.121,.063))
FLAX = (.512,.363,.19)


def profile(values, v):
    idx = v*(len(values)-1)
    left = min(int(idx),len(values)-2)
    t = idx-left
    a,b = values[left:left+2]
    # Cubic, slope limited to avoid a ridge at the shoulder turn.
    m = .5*(b-values[max(0,left-1)])
    n = .5*(values[min(len(values)-1,left+2)]-a)
    return a + t*(m+t*(3*(b-a)-2*m-n+t*(2*(a-b)+m+n)))


def wrap(a, spine):
    """A linen scarf gathered into a cowl, leaving both upper arms free."""
    dye = WOOL[2]
    cols,rows=128,44
    def drape(u,v):
        seam = (u-.5)*tau
        t = pi+seam*(1.07+.057*v)+.09-.76*v**1.48
        x,y = cos(t),sin(t)
        front = max(x,0.)
        back = max(-x,0.)
        # The two hems run on the bias. The upper corner folds over the left panel.
        overlap = max(0.,(u-.84)/.16)**2
        thread = t+.05*sin(3*t+3*v)+.036*cos(6*t-1.8*v)
        folds = sin(13*thread+.62*cos(4*t-1.9*v))+.44*cos(21*thread+v)+.25*sin(29*t-3*v)
        pull = sin(28*v+3.6*cos(2*t-.5)-2*sin(4*t))+.42*sin(44*v+2*cos(5*t+v))
        turn = exp(-((v-.119-.031*sin(3*t))/.056)**2)
        roll = .46*turn + .37*exp(-((v-.952)/.023)**2)
        sag=sin(19*v+4*y+.9*cos(3*t)+.32*sin(4*t+v))
        relief = (.15+.29*v)*folds + .25*pull + roll + .56*sag*(1-y*y)
        rx=profile([7.15,8.85,10.0,11.3,12.9,13.9,14.65,15.24,15.7],v)
        ry=profile([7.4,8.85,10.2,11.75,13.15,14.3,15.08,16.4,17.2],v)
        z=profile([145.8,146.3,146.4,145.65,144.8,144.,143.,141.96,140.65],v)
        z-=front**2*(3.1+7.7*v+12.75*v*v)+back**2*(3.28*v+13.*v**3)
        z-=v**3*(.7+1.72*max(0.,-y)**2+1.1*sin(t+.38))
        z+=v*(1.28*y+.68*sin(3*t+.3)) + (1-v)*.59*cos(2*t)
        z+=.39*folds*v+.46*pull*(1-v)+.5*turn+v*v*(.23*sin(2*a+3*t)-3.7*overlap)
        side = abs(y)**4
        swell = .47+relief+1.55*overlap+.44*side*sin(pi*v)
        roundness = 1.-.18*sin(.5*pi*v)
        dx=(rx+swell)*copysign(abs(x)**roundness,x)
        dy=(ry+swell)*copysign(abs(y)**roundness,y)
        # The back sags between shoulders. Ease against the lifted right arm.
        dx-=back*(.26*v+.14*v*v*sin(a+6*u))
        dx-=1.65*back*v**2
        z-=1.43*side*v
        dx+=.52*v*y*y-.62*v*front*y
        k=round(v*rows)
        stripe=min(round(u*cols),round((1-u)*cols))
        shade=.88+.22*relief-.15*exp(-((v-.17)/.046)**2)-.09*back
        yarn=dye
        if k in (1,38,41) or stripe in (1,4):
            yarn=(.388,.291,.155)
        if k in (0,37,39,42,44) or stripe==0:
            yarn=tint(dye,.51)
        if k==40:
            yarn=mix(dye,FLAX,.19+.16*cos(47*t))
        return (*plus(spine(z),(dx,dy,0)),u*3.29,.42+v*.95,tint(yarn,shade))

    patch(robe,cols,rows,drape,reverse=True)
    for edge in (0,1):
        def hem(u,v):
            x,y,z,s,t,c=drape(u,edge)
            return (x*(1-v*.036),y*(1-v*.035),z+v*(.69 if edge else -.52),s,t+.026*v,tint(c,.62))
        patch(robe,cols,2,hem,reverse=edge==0)
    # Short paired warp ends at the free edge, following gravity.
    for j in range(1,77):
        u=(j+.22*sin(7*j))/77
        p=drape(u,1)[:3]
        length=1.46+.47*sin(9*j)+.28*cos(3*j)
        drift=.45*cos(j*1.5)+.15*sin(a+7*u)
        q=plus(p,(.10*drift,-.21*sin(7*u),-.49))
        cord(robe,[p,q,plus(q,(drift,.25*cos(11*j),-length))],.12,
             tint(dye if j%4 else FLAX,.81+.12*sin(j)),4)


def sash(i,a,spine):
    # Two flattened overlapping windings pin the bloused tunic at the waist.
    dye = WOOL[i] if i!=2 else (.119,.072,.041)
    hand = -1 if i in (0,2,5) else 1
    tie = hand*(.68+.24*sin(i))
    width = (8.,6.6,6.1,9.,7.2,8.5,6.3)[i]
    def belt(u,v):
        t=u*tau
        z=94.9+width*(v-.5)+1.02*cos(t+i)+.59*sin(2*t-.4*i)
        ridge=.52+.24*sin(t+i)+.066*cos(3*t)
        shade=exp(-((v-ridge)/.078)**2)
        fold=.48*sin(13*v+.98*sin(2*t+i))+.16*cos(22*v+1.4*sin(t+i))
        radius=1.38+.21*sin(t*7+.98*v)+.25*sin(pi*v)+.52*fold-.23*shade
        color=mix(dye,FLAX,.30) if round(v*18) in (2,16) else dye
        return (*plus(spine(z),((11.3+radius)*cos(t),(15.2+radius)*sin(t),0)),
                2.4*u,.69+v*.21,tint(color,.89+.18*fold-.27*shade))
    patch(robe,92,18,belt)

    for k in range(2):
        def end(u,v):
            z=95.-v*((15.+1.29*i) if k else (24.-.8*i))+(u-.5)*v*1.9
            t=tie+hand*(.145*(k-.5)+(.114+.032*v)*(2*u-1)+(.145 if k else -.09)*v)
            t+=.037*v*sin(a+i+2*k)
            dx=13.5+.92*k+2.9*v+.51*sin(9*u+v*4)+.21*sin(9*v+u)
            c=mix(dye,FLAX,.39) if round(v*24) in (20,22) else dye
            return (*plus(spine(z),(dx*cos(t),(dx+3.6)*sin(t),0)),
                    u*.19,.4+v*.71,tint(c,.79+.105*sin(u*9+v*4)))
        patch(robe,14,24,end,reverse=True)

    def knot(u,v):
        t=tie+.227*(2*u-1)
        h=v*tau
        r=2.25+.48*cos(9*u+h)+.32*sin(18*u)
        d=13.6+cos(h)*r
        return (*plus(spine(94.7+.5*cos(i+tie)+r*sin(h)+2*(u-.5)),(d*cos(t),(d+3.6)*sin(t),0)),
                .23*u,.54+v*.29,tint(dye,.9+.17*cos(h+u*9)))
    patch(robe,24,20,knot)


def stole(i,a,spine):
    # A diagonal fold from one shoulder to the opposite side of the belt.
    # The longer end on the back hangs slightly away from the waist.
    side=1 if i in (0,4) else -1
    dye=WOOL[i]
    def fall(u,v):
        d=2*u-1
        run=2*v-1
        h=abs(run)
        front=run<0.
        bias=(.58,.22,0.,0.,.34,.48)[i]
        y=12.56+(5.3+.64*cos(i))*d-(12.8+7.7*bias)*h**1.36
        y+=1.13*sin(4*v+i)+d*.62*sin(7*v)
        if not front:y+=5.7*h*h
        curve=23*u + 1.48*sin(5*v+.7*i) + .63*cos(11*u+3*v)
        folds=.44*sin(curve)-.16*cos(2*curve)+.13*cos(49*u+5*v)+.12*sin(9*u+v)
        z0=profile([142.26,141.35,139.86,136.2,131.,125.,119.,112.,105.,99.,94.7],h)
        depth=profile([0.,6.5,10.4,12.91,14.69,15.8,16.1,15.93,15.48,15.36,16.87],h)
        depth*=.93*sqrt(max(.41,1.-(y/23.7)**2))
        # The tunic is fuller over the shoulder blades than in front.
        if not front:depth+=2.5*exp(-((z0-133.)/11.)**2)
        depth+=min(1.,6*h)*(.74+folds+(.33*cos(15*v+u) if i==4 else 0.))
        z=profile([142.26,141.35,139.86,136.2,131.,125.,119.,112.,105.,99.,94.7],h)
        z-=1.98*d*(1-h)+.56*sin(5*u+2*v+i)+.55*folds
        if not front:
            z-=h**4*(16.+4*sin(i)+2.5*d)
            depth+=h**3*(1.78+.4*sin(a+u))
        else:depth-=2.2*h**13
        yarn=FLAX if round(u*42) in (2,39) or round(v*74) in (69,71) else dye
        return (*plus(spine(z),((1 if front else -1)*depth,side*y,0)),
                .45*u,.4+v*3.2,tint(yarn,.89+.23*folds-.11*cos(12*v+i)))
    patch(robe,42,74,fall,reverse=side<0)
    for edge in (0.,1.):
        def lip(u,v):
            x,y,z,s,t,c=fall(edge,u)
            return (x-v*.58*cos(pi*u),y+.29*side*(1-2*edge)*v,z-.47*v,s+.03*v,t,tint(c,.66))
        patch(robe,74,2,lip,reverse=(edge==0)==(side>0))


def outerwear(i,a,spine):
    if i==2:wrap(a,spine)
    elif i in (0,4,5):stole(i,a,spine)
    sash(i,a,spine)
