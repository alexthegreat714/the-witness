"""Landing residents' lower legs and sandals. Coordinates in centimetres."""
from math import cos, sin, tau, pi, exp
from galilee_model import patch, tint, plus
from harbor_people import body, mix


def legs(style, sign, ankle, knee, skin, hair):
    # The sole rests at the original .18 cm contact plane. Mirror the entire
    # last, including the great toe, across the resident's sagittal plane.
    sole = (.056,.025,.011)
    leather = tint((.158,.065,.026),(.87,1.12,.8,.96,1.04,.76,.91)[style])
    scale = (1.,.98,.94,1.02,.99,1.,.96)[style]
    def point(x,y,z):
        return plus(ankle,(scale*x,sign*scale*y,z-8))
    def surface(n,m,section):
        def mapped(u,v):
            x,y,z,s,t,color=section(u,v)
            return x,y,z,s,.95*t,color
        patch(body,n,m,mapped,reverse=sign<0)

    # The Achilles narrows above the heel, and the calf fills out towards
    # the back of the shin before tapering towards the knee.
    profile=((5.1,3.,2.75,-.48),(7.4,3.51,3.6,-.3),(9,3.47,3.69,-.32),
             (10.5,3.34,3.17,-.4),(13.,3.37,3.12,-.53),(18,3.88,3.54,-.76),
             (24,4.89,4.3,-1.28),(30,5.68,4.97,-1.67),(35,5.92,5.3,-1.54),
             (40,5.08,4.72,-.82),(45,4.64,4.64,-.3),(49,5.05,4.95,.17),
             (51,5.15,5.13,.14),(54,5.28,5.16,-.11))
    def calf(u,v):
        z,depth,width,offset=profile[round(13*v)]
        a=tau*u
        center=mix(ankle,knee,(z-8)/(knee[2]-8))
        shin=.33*max(0.,cos(a+.13))**10*sin(pi*v)
        xyz=plus(center,(scale*(offset+depth*cos(a)+shin),sign*scale*width*sin(a),0))
        return (*xyz,u,v,tint(skin,.73+.21*min(1.,v*3)+.024*cos(3*a)))
    surface(16,13,calf)

    # Instep cross sections from the back of the heel to the toe roots.
    # z minima rise beneath the medial arch while the lateral edge stays low.
    last=((-5.48,0,.48,2.32,4.68),(-5.,0,2.,1.76,5.91),(-3.4,0,3.29,1.55,7.21),
          (-1.,0,3.79,1.52,8.03),(1.6,.04,3.73,1.53,7.97),(3.9,.16,3.63,1.63,7.13),
          (6.,.16,3.89,1.66,6.19),(8.5,.07,4.33,1.56,5.72),(10.8,-.08,4.72,1.52,5.28),
          (12.73,-.15,4.93,1.51,4.84),(13.8,-.24,4.68,1.58,4.29),
          (14.81,-.49,4.04,1.81,3.78),(15.17,-.63,3.03,2.05,3.13))
    def foot(u,v):
        x,center,width,base,top=last[round(v*12)]
        a=tau*u
        arch=exp(-((x-5)/3.)**2)*max(0.,-cos(a))**2
        y=center+width*cos(a)
        z=base+(top-base)*(.5+.5*sin(a))+arch*.76
        return (*point(x,y,z),u,v,tint(skin,.71+.095*sin(a)))
    surface(20,12,foot)
    for index,(y,width,tip,height) in enumerate((
            (-3.84,1.26,18.89,1.28),(-1.56,1.01,18.68,1.06),(.37,.94,18.03,.97),
            (2.11,.85,17.37,.89),(3.69,.74,16.42,.82))):
        def toe(u,v):
            a=tau*u
            j=round(6*v)
            r=(.77,1.,.96,.91,.98,.69,.08)[j]
            x=12.67+(tip-12.67)*(0,.24,.47,.66,.8,.94,1.)[j]
            z=1.61+height*(1.+r*sin(a))+.11*sin(v*pi)
            xyz=point(x,y*(.93+.07*v)+width*r*cos(a),z)
            nail=.25*max(0.,sin(a))**3 if j in (4,5) else 0.
            return (*xyz,u,v,mix(tint(skin,.77+.1*sin(a)),(.58,.32,.22),nail))
        surface(8,6,toe)

    # Shaped leather sole with a projecting edge and a second bonded layer.
    outline=((-6.68,0),(-6.32,-2.17),(-4.4,-3.76),(-1.51,-4.27),
             (2.2,-4.16),(5,-4.05),(8.5,-4.83),(12,-5.63),(15.3,-5.81),
             (18.12,-5.63),(19.47,-4.36),(19.94,-2.36),(19.34,.19),
             (18.29,2.58),(16.86,4.19),(14.55,5.04),(12.22,5.19),
             (9.51,4.97),(6.45,4.56),(3.35,4.39),(.13,4.38),
             (-2.63,4.14),(-4.71,3.55),(-6.21,2.22))
    def tread(u,v):
        x,y=outline[round(u*24)%24]
        r,z,tone=((.025,.18,.62),(.71,.18,.66),(.963,.18,.79),(1.,.36,.84),
                  (1.,.91,1.),(.992,1.06,.55),(.997,1.22,1.44),(.98,1.6,1.57),
                  (.945,1.77,1.04),(.024,1.77,.92))[round(v*9)]
        x=6.5+r*(x-6.5)
        z+=.02*max(x-15.5,0.)**2
        return (*point(x,y*r,z),u,v,tint(sole,tone))
    surface(24,9,tread)

    # The same instep profile drives both crossing straps. A returned edge
    # on either side lets the leather cast a shadow around the opening.
    for side in (-1,1):
        def strap(u,v):
            a=pi*(1.-v)
            x=9.44+side*3.98*cos(a)+(u-.5)*1.83
            for p,q in zip(last,last[1:]):
                if p[0]<=x<=q[0]:
                    _,center,width,base,top=mix(p,q,(x-p[0])/(q[0]-p[0]))
                    break
            lip=(.06,.26,.29,.31,.29,.26,.06)[round(6*u)]
            lip+=.18 if side==1 else 0.
            y=center+(width+lip-.15)*cos(a)
            z=1.42+(top+lip-1.42)*sin(a)**.68
            return (*point(x,y,z),u,v,tint(leather,.56+.48*sin(pi*u)))
        surface(6,20,strap)
    def sling(u,v):
        a=tau*(.19+.62*v)
        y=4.04*sin(a)
        x=3.91*cos(a)-.26
        z=8.26+1.12*(u-.5)+.61*cos(a)
        if v<.25 or v>.75:
            ramp=max(0.,1.-4*min(v,1-v))
            x+=(5.31+(u-.5)*1.07)*ramp
            y*=1.+.124*ramp
            z+=(1.43-z)*ramp
        return (*point(x,y,z),u,v,tint(leather,.66+.32*sin(pi*u)))
    surface(4,23,lambda u,v:sling(1-u,v))
