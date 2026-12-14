"""Bake the waterfront quarter of Magdala, in local centimetres at the crossroads.

The two 390 cm through routes remain clear. The north court opens on the scale
and the southern ceramic yard has three entries. Color is linear vertex tint.
The scenery is a dramatic reconstruction rather than an archaeological survey.
"""
from pathlib import Path
from math import cos,sin,sqrt,pi,tau,atan2,hypot
import struct,json
from collections import defaultdict
import galilee_model as g
from galilee_model import tube,cord,quad,box,stone,patch,tint,plus,rot,pick,r

OUT=Path(__file__).resolve().parents[1]/'ArtSource/Roads/Magdala'
NEAR='/Game/FirstCatch/Finish/Near/Surfaces/M_'
OLD='/Game/Galilee/Surfaces/M_'
MATERIALS={
    'Walls':NEAR+'Masonry','Bond':NEAR+'Masonry','Piers':NEAR+'Timber',
    'Wood':NEAR+'Timber','Render':NEAR+'Limewash','Thatch':OLD+'Reed',
    'Pigment':NEAR+'Talus','Cloth':NEAR+'Canvas','Flax':OLD+'Rope',
    'Clay':OLD+'Mud','Keels':NEAR+'Hull','Groundcover':NEAR+'Orchard',
    'Brine':'River'
}
COLLISION={'Walls','Piers','Keels'}
OAK=(.77,.63,.42)
CEDAR=(.37,.21,.085)
DARK=(.038,.020,.013)
BASALT=(.46,.435,.41)
FLAX=(.95,.81,.58)
BONE=(.96,.903,.815)
AZURE=(.068,.23,.385)
MADDER=(.708,.123,.045)
HONEY=(.935,.479,.125)
GREEN=(.142,.294,.236)

# Confirm against initial layout when changing the level or population.
WORKERS=[(-1160,-243),(1115,245),(-242,1770),(-246,-1160),(254,-1670),
         (680,-252),(-2070,301),(235,2475),(1850,-311)]
TREEBASES=[(457,444),(1790,795),(1740,-940),(-408,-2040),(-2926,515),
           (-315,2890),(-1846,-512),(530,-2520),(-1920,1250),(1060,2490),(-2760,-2810)]

def peg(a,b,w,col=OAK,n=7):
    tube('Wood',a,b,w,w*.89,col,n)
def loop(x,y,z,rad,w=1.5,col=FLAX,n=12):
    cord('Flax',[(x+rad*cos(tau*i/n),y+rad*sin(tau*i/n),z) for i in range(n+1)],w,col,4)
def footing(x,y,z,w,d,h,col=BASALT):
    box('Walls',(x,y,z+h/2),(w,d,h),col,tile=265)

def pot(x,y,z,h,col=(.91,.54,.30),handles=True,lid=False):
    # Dense belly, narrow mouth. A wider clay collar takes the weight of a lid.
    rings=[(.0,.129),(.065,.16),(.44,.274),(.63,.29),(.75,.247),(.84,.117),
           (.925,.106),(.956,.143),(1.,.14),(1.,.093),(.83,.083),(.79,.003)]
    def shape(a,v):
        q=min(int(v*11+.00001),11)
        h0,rr=rings[q]
        return (x+h*rr*cos(a*tau),y+h*rr*sin(a*tau),z+h*h0,a*2,v*2,
                tint(col,.13 if q>=10 else .56 if q>=9 else .67+.33*h0))
    patch('Clay',12,11,shape)
    if handles:
        for j in [-1,1]:
            cord('Clay',[(x+j*h*(.108+.125*sin(t*pi)+.149*t),y,z+h*(.919-.262*t))
                          for t in (0,.15,.33,.54,.78,1)],.023*h,col,5)
    if lid:
        stone('Clay',(x,y,z+h),(h*.132,h*.132,h*.047),tint(col,.73),8,.56)
        cord('Flax',[(x-.163*h,y,z+.956*h),(x,y,z+1.054*h),(x+.163*h,y,z+.95*h)],.93)
        loop(x,y,z+.931*h,.115*h,1.04)
def frame(ax,ay,theta=0):
    return lambda x,y,z:plus((ax,ay,0.),rot((x,y,z),theta))
def masonry(x,y,w,d,rows,theta=0):
    # Course shared across the outside wall. Joints alternate by course.
    p=frame(x,y,theta)
    for k in range(rows):
        u=-w/2
        while u<w/2-1:
            span=min(w/2-u,r(41,91) if u!=-w/2 or not k%2 else 29.)
            if w/2-u-span<28:span=w/2-u
            pos=p(u+span*.5,0,11+27*k)
            box('Bond',pos,(span-1.5,d+r(0,6),r(25.1,28.2)),tint(BASALT,r(.44,1.36)),
                theta+r(-.018,.018),tile=176)
            u+=span

def house(cx,cy,w,d,h,theta,terrace=True):
    # Door-bearing wall faces local -Y. Set the long flank toward a market lane.
    p=frame(cx,cy,theta)
    col=tint(pick([BONE,(1.,.923,.782),(.856,.866,.818),(.96,.779,.61)]),r(.73,1))
    def block(m,x,y,z,w0,d0,h0,c,tex=164):
        box(m,p(x,y,z),(w0,d0,h0),c,theta,tile=tex)
    footing(cx,cy,-13,w if theta in [0,pi] else d,d if theta in [0,pi] else w,h+13,
            tint(BASALT,r(.65,.9)))
    lip=r(58,110)
    block('Render',0,0,(lip+h)*.5,w+3,d+3,h-lip,col,247)
    # Shadows along the roofline, broken limewash and a projecting line of rafters.
    block('Clay',0,0,h+2,w+16,d+16,17,tint(col,.93))
    block('Render',0,0,h+11,w+21,d+21,7,tint(col,.74))
    for a in [-1,1]:
        for j in range(int(w/49)):
            x=-w/2+32+j*(w-64)/(int(w/49)-1)
            block('Wood',x,a*(d/2+8),h-9,11,37+r(-4,4),13,tint(OAK,r(.4,1.)))
        block('Render',0,a*(d/2-12),h+34,w,23,42,col)
        block('Render',a*(w/2-12),0,h+33,23,d-46,40,col)
        block('Bond',a*(w/2-12),0,h+55,29,d-45,6,col)
        block('Bond',0,a*(d/2-12),h+56,w+3,29,6,col)
    portal=-w*.211
    front=-d/2
    for l,rr in [(-w/2,portal-59),(portal+59,w/2)]:
        px,py,_=p((l+rr)/2,front,0)
        masonry(px,py,rr-l,13,3,theta)
    for side in [-1,1]:
        px,py,_=p(side*w/2,0,0)
        masonry(px,py,d-14,13,2,theta+pi/2)
        for j in range(int((h-89)/31)):
            block('Bond',side*(w/2-16),front+13,95+j*31,r(40,58),38,29,tint(col,r(.59,.99)))
    block('Wood',portal,front-5,94,108,8,190,DARK)
    for z in (21,154):
        block('Wood',portal,front-16,z,96,5,8,CEDAR)
    for s in (-1,1):
        block('Wood',portal+s*55,front-7,90,13,22,195,tint(OAK,.71))
    block('Wood',portal,front-8,196,139,23,20,OAK)
    for n in range(7):
        block('Wood',portal+(n-3)*13.4,front-11,90,12.9,4,180,tint(OAK,r(.52,1.14)))
    block('Pigment',portal+32,front-17,92,5,6,13,DARK)
    block('Bond',portal,front-16,4,123,56,9,col)
    # Recessed openings have sunlit returns and a black reveal behind the grille.
    for floor in range(1+int(h>465)):
        for x in ((w*.237,) if floor==0 else (portal,w*.24)):
            z=151 if floor==0 else h-116
            block('Wood',x,front-4,z,92,7,81,DARK)
            for m in (-1,1):
                block('Wood',x+m*47,front-8,z,9,15,92,FLAX)
                block('Bond',x,front-12,z+m*44,121,30,10,col)
            for j in range(6):
                block('Wood',x+(j-2.5)*13,front-10,z,4,7,82,OAK)
            block('Wood',x,front-15,z+4,88,4,5,OAK)
    if terrace:
        # Rooftop shelters sit back from the street. Low reed roofs keep them airy.
        q=pick([MADDER,AZURE,FLAX,HONEY])
        for x in (-w*.303,w*.303):
            for y in (-d*.26,d*.27):
                peg(p(x,y,h+10),p(x,y,h+234),5.2)
            peg(p(x,-d*.31,h+224),p(x,d*.31,h+224),6.3)
        for m in range(17):
            t=m/16
            y=d*(t*.59-.29)
            block('Thatch',0,y,h+231,w*.72,(d*.59/16)*.93,9,tint(FLAX,r(.45,.87)))
        def cloth(u,v):
            return p((u-.5)*w*.67,-d*.292-3*sin(24*u+3*v),h+234-75*v-8*sin(pi*u))
        patch('Cloth',23,5,cloth,q,(2,1))
        patch('Cloth',23,1,lambda u,v:plus(cloth(u,.83+v*.067),rot((0,-1,0),theta)),FLAX)
        pot(*p(-w*.25,-d*.35,h+15),57,handles=False)
        pot(*p(-w*.1,-d*.35,h+15),81,handles=False)
    elif g.R.random()<.67:
        for side in [-1,1]:
            x=side*21+w*.34
            peg(p(x,front-110,-6),p(x,front-15,h+102),4.7,CEDAR)
        for i in range(int(h/28)+1):
            z=27+28*i
            y=front-110+96*z/(h+107)
            peg(p(w*.34-26,y,z),p(w*.34+26,y,z),2.5,OAK)


def quarter():
    # Each block has its own setback and roof height, alleys lead between courts.
    for x,y,w,d,h,t,roof in [
        (-1140,-1020,843,657,314,pi,True),(-2470,-986,844,943,367,pi,False),
        (-2450,-2090,760,706,269,pi/2,False),(-1280,-2350,802,950,471,pi/2,True),
        (-1175,-3140,731,517,290,pi/2,False),(-3195,-1900,598,455,380,pi/2,False),
        (-810,780,707,610,318,0,False),(-1987,752,887,540,330,0,True),
        (-1878,2021,822,745,518,pi/2,False),(-1221,2860,856,909,288,pi/2,False),
        (-2728,2663,921,747,346,-pi/2,True),(-3130,1680,728,562,308,0,False),
        (821,-1234,685,721,302,-pi/2,False),(1464,-1809,737,537,488,-pi/2,True),
        (787,-1914,460,545,259,-pi/2,False),(1429,-2781,705,746,314,0,False),
        (946,1175,785,661,372,0,True),(1452,1951,705,754,304,-pi/2,False),
        (630,2052,558,523,280,-pi/2,False),(971,3005,724,741,362,-pi/2,True)]:
        house(x,y,w,d,h,t,roof)
    # Lookout and unloading gantry behind the eastern courtyard.
    footing(1553,1156,-15,330,479,706,tint(BASALT,.7))
    box('Render',(1553,1156,536),(338,486,290),(.71,.627,.54))
    for z in (138,361,690):
        box('Bond',(1553,1156,z),(357,504,23),BASALT)
    for x in (1402,1704):
        for y in (931,1380):
            peg((x,y,695),(x,y,887),10)
    for i in range(15):
        peg((1361,903+i*35,873),(1745,903+i*35,873),9.2,CEDAR)
    box('Thatch',(1554,1147,883),(379,537,14),OAK)
    for x in (1474,1629):
        box('Wood',(x,908,539),(56,12,91),DARK)
        box('Bond',(x,892,491),(79,41,12),BONE)
        for u in (-22,-9,5,18):
            peg((x+u,899,492),(x+u,899,585),2.45)
    for x in (1412,1694):
        quad('Cloth',(x,929,822),(x+44,929,822),(x+44,928,708),(x,928,708),MADDER)
    # Low yard walls stop at the entries, leaving the central work areas open.
    for x,y,w,d,z in [(-576,-914,38,402,85),(-1810,-1630,1204,34,77),(-693,1180,678,38,83),
                      (-1150,1706,35,530,103),(-755,2298,736,41,91),(844,-607,443,39,61),
                      (1597,-1003,39,512,77),(1396,735,754,46,76),(493,1300,32,545,67)]:
        footing(x,y,-5,w,d,z)
        if w>d:masonry(x,y,w,d+2,round(z/27))
        else:masonry(x,y,d,w+2,round(z/27),pi/2)
        box('Bond',(x,y,z+4),(w+7,d+7,8),tint(BONE,.79))

def awning(x,y,w,d,heading,col,trim):
    # Heading is the angle of the front edge, facing local -Y.
    p=frame(x,y,heading)
    for u in (-w*.5,w*.5):
        for v in (0,d):
            z=222+v*.154
            peg(p(u,v,-5),p(u,v,z+14),6.5,CEDAR,9)
            peg(p(u,v,z-50),p(u*.79,v,z),3.6,FLAX)
            for zz in (z-6,z-3,z,z+3):loop(*p(u,v,zz),6.55,1.31,n=9)
        peg(p(u,-8,222),p(u,d+6,222+d*.154),4)
    for v in (0,d):
        peg(p(-w/2-16,v,222+v*.154),p(w/2+16,v,222+v*.154),6.5)
    def point(u,v):
        a=(u-.5)*w
        return p(a,v*d,227+.154*d*v-25*sin(pi*v)+2*sin(.188*a+1.3*v)+1.4*sin(.072*a-2*v))
    patch('Cloth',48,9,point,col,(w/95,d/95))
    for u in (.06,.10,.863,.903):
        patch('Cloth',2,9,lambda a,b:plus(point(u+.019*a,b),(0,0,-1.15)),trim)
    def flap(u,v):
        return plus(point(u,0),rot((0,-v*4+sin(u*79)*v*3,-v*(37+6*sin(u*29))),heading))
    patch('Cloth',56,4,flap,col,(w/86,.48))
    for v in (.16,.28,.76):
        patch('Cloth',56,1,lambda a,b:plus(flap(a,v+b*.083),rot((0,-.91,0),heading)),trim)
    for n in range(48):
        a=flap(n/48,1)
        cord('Thatch',[a,plus(a,(r(-2,2),r(-2,2),r(-17,-9)))],.88,tint(FLAX,r(.54,1)),3)
def table(x,y,w,d,z):
    for s in (-1,1):
        for t in (-1,1):
            xx=x+s*(w*.5-8)
            yy=y+t*(d*.5-9)
            peg((xx,yy,-1),(xx,yy,z-4),4.24)
        box('Wood',(xx,y,z-7),(8,d,9),CEDAR)
        box('Wood',(x,yy,z*.34),(w-15,5,10),OAK)
    for j in range(4):
        box('Wood',(x,y+(j-1.5)*d*.25,z-2.5),(w+r(-3,3),d*.245,5),tint(FLAX,r(.49,.99)))
def mound(x,y,z,w):
    # Course white salt. Intersecting clumps prevent the silhouette reading as an urn.
    stone('Pigment',(x,y,z),(w,w*.72,w*.36),BONE,14,.85)
    for i in range(49):
        t=i*2.39
        q=r(.03,1.18)
        a=x+q*w*cos(t)
        b=y+q*w*.83*sin(t)
        h=z+max(0,w*(1-q)*.57)
        size=r(1.2,4.4)
        stone('Pigment',(a,b,h),(size,.86*size,size*.75),tint(BONE,r(.55,.92)),5)
def scales():
    awning(-1154,-287,480,349,pi,AZURE,FLAX)
    table(-1146,-349,358,98,78)
    mound(-1244,-352,80,45)
    mound(-1280,-359,80,32)
    pot(-989,-372,78,39)
    bronze=(.59,.337,.095)
    x,y=-1092,-338
    box('Wood',(x,y,84),(33,34,12),CEDAR)
    tube('Pigment',(x,y,87),(x,y,169),3.25,2.13,bronze)
    tube('Pigment',(x-61,y,149),(x+61,y,159),1.9,1.9,bronze)
    for s in (-1,1):
        p=(x+56*s,y,154+s*4.6)
        for k in range(3):
            a=tau*k/3
            cord('Flax',[p,plus(p,(20*cos(a),20*sin(a),-43))],.56,FLAX,4)
        tube('Pigment',plus(p,(0,0,-50)),plus(p,(0,0,-43)),5,21,bronze,18)
        stone('Pigment',plus(p,(0,0,-44)),(18,18,2),tint(bronze,.82),10)
        if s<0:mound(*plus(p,(0,0,-43)),14)
        else:
            for j in range(3):
                stone('Pigment',plus(p,(7*cos(j*2),8*sin(j*2),-39)),(5,6,5),BASALT,6)
    for j in range(13):
        a=-1333+47*(j%4)
        b=-448-51*(j//4)
        pot(a,b,0,r(52,73),pick([MADDER,OAK,FLAX]),j%2==0,j%3==1)

def fish(x,y,z,a,drop=False,size=35):
    # The same swept mesh can hang vertically or rest on a counter on its side.
    def pt(u,v,q):
        p=((-q,v,-u) if drop else (u,v,q))
        return plus((x,y,z),rot(tuple(b*size for b in p),a))
    def contour(t,u):
        w=.006+.096*sin(pi*u)**.58
        return (*pt(u,w*.65*cos(t*tau),w*sin(t*tau)),u,t,
                tint((.554,.656,.69),.25+.70*(.5-.5*sin(t*tau))))
    patch('Pigment',7,6,contour)
    for s in (-1,1):
        quad('Pigment',pt(.86,0,0),pt(1.17,0,.113*s),pt(1.103,0,0),pt(.999,0,-.014*s),BASALT)
        eye=pt(.123,s*.043,.022)
        stone('Pigment',eye,(.78,.68,.66),DARK,4)
    quad('Pigment',pt(.3,0,.08),pt(.51,0,.166),pt(.73,0,.10),pt(.73,0,.055),BASALT)
def drying():
    for x in (557,999,1458):
        yy=-369
        for a in (-183,183):
            peg((x+a,yy,-6),(x+a,yy,202),5.3)
            peg((x+a,yy-138,0),(x+a,yy,190),4.5)
        peg((x-207,yy,186),(x+207,yy,186),5.8)
        for z in (94,177):
            def pt(t):return (x-183+366*t,yy,z-14*sin(t*pi))
            cord('Flax',[pt(j/16) for j in range(17)],1.46,FLAX)
            for i in range(11):
                a,b,c=pt((i+.5)/11)
                cord('Flax',[(a,b,c),(a,b,c-9)],.68)
                fish(a,b,c-9,r(1.07,2.06),True,r(28,46))
    for a in (-332,-291,-250):
        pot(1327,a,-1,r(39,61),handles=False)
def vat(x,y,w,h):
    footing(x,y,-5,w,w*.73,21)
    for a in (-1,1):
        footing(x+a*(.5*w-10),y,14,20,w*.73,h-14)
        footing(x,y+a*(.365*w-9),14,w-40,18,h-14)
        box('Render',(x+a*(.5*w-10),y,h+2),(24,w*.73+4,7),BONE)
        box('Render',(x,y+a*(.365*w-9),h+2),(w-42,21,7),BONE)
    patch('Brine',4,4,lambda u,v:(x+(u-.5)*(w-30),y+(v-.5)*(.73*w-30),h-9),(.091,.147,.099))
    for j in range(8):
        fish(x-w*.34+(j%4)*w*.17,y+(j//4-.5)*.23*w,h-7,r(-.7,.61),False,r(25,38))
def works():
    awning(1100,331,574,319,0,MADDER,HONEY)
    vat(976,414,202,71)
    vat(986,603,217,62)
    table(1236,406,220,89,71)
    for i in range(8):fish(1148+23*i,387,73,r(1.05,1.61),False,r(26,45))
    mound(1255,436,74,22)
    for x in (1163,1224,1282,1348):
        pot(x,584,r(-2,1),r(49,82),handles=False)
    # A well-used chopping block and two discarded boards.
    tube('Wood',(686,322,-3),(686,322,73),30,27,CEDAR,12)
    stone('Wood',(686,322,73),(27,26,1.35),OAK,10)
    fish(675,311,74,.64)
    box('Wood',(709,415,3),(46,154,6),OAK,.47)
    box('Wood',(730,436,9),(32,145,5),FLAX,.31)

def pottery():
    awning(-349,1750,583,309,pi/2,HONEY,AZURE)
    # Thick adobe kiln, fuel opening, short neck and circular vent.
    x,y=-947,1940
    for z,h,r0,r1 in [(-6,65,97,104),(59,46,104,94),(105,55,94,54),(160,42,54,31),(202,42,31,30)]:
        tube('Clay',(x,y,z),(x,y,z+h),r0,r1,(.915,.63,.44),22)
    stone('Pigment',(x,y,245),(26,26,3),DARK,12)
    box('Pigment',(x+101,y,30),(8,53,58),DARK)
    for k in range(12):
        a=k*pi/11
        stone('Bond',(x+99,y+32*cos(a),56+36*sin(a)),(14,9,10),OAK,6,.59)
    for i in range(5):
        for j in range(3):
            pot(-421-i*63,1530+j*69,0,r(76,105),pick([FLAX,MADDER,OAK]),True,i+j<4)
    for i in range(4):
        for j in range(3):
            pot(-441-i*52,1865+j*65,0,r(50,77),pick([FLAX,MADDER,HONEY]),j>0)
    for i in range(7):
        peg((-938+i*18,2119,8),(-967+i*18,2248,8),8.2,CEDAR,7)
    tube('Wood',(-392,1769,-1),(-392,1769,70),12,8,OAK,10)
    tube('Wood',(-392,1769,70),(-392,1769,78),34,34,OAK,17)
    stone('Wood',(-392,1769,78),(35,35,2),CEDAR,12)
    pot(-392,1769,79,54,handles=False)

def dock():
    for s in (-1,1):
        y=s*631
        # Give the loading pier a continuous collision skin beneath separate planks.
        box('Piers',(2642,y,-8),(1512,290,22),CEDAR)
        for i in range(54):
            x=1900+i*28
            box('Wood',(x,y,4+r(-.75,.75)),(27.6,294+r(-3,5),6),tint(OAK,r(.49,1.09)),r(-.006,.006))
        for i in range(8):
            x=1940+i*202
            for k in (-1,1):
                yy=y+k*139
                h=r(36,65)
                peg((x,yy,-253),(x,yy,h),13.2,CEDAR,10)
                stone('Wood',(x,yy,h),(12,12,1.1),OAK,10)
                loop(x,yy,h-9,12,2.65,OAK)
                loop(x,yy,h-4,12,2.65,OAK)
                if i:peg((x-199,yy,-132),(x,yy,-17),7,CEDAR)
        for j in range(3):
            for i in range(3):pot(2050+i*63,y+s*(j*61-35),7,r(53,77),pick([HONEY,FLAX,MADDER]),True,True)
        for j in range(6):loop(2880,y-71,10+3*j,37-1.4*j,2.3,FLAX,26)
        cord('Flax',[(2880,y-41,11),(3022,y+12,11),(3090,y+s*137,26),(3120,y+s*255,36)],2.4)
        # A heavy knotted seine hangs on a sloping rack inside the quay.
        x=1830
        for i in (1050,1440):
            peg((x,i*s,-4),(x,i*s,208),5)
        peg((x,1032*s,185),(x,1455*s,185),6)
        def knot(i,j):
            return (x-12*sin(i*.41+j*.19),s*(1050+i*15),183-10*j-31*sin(pi*i/26))
        for i in range(27):
            cord('Thatch',[knot(i,j) for j in range(14)],.64,FLAX,3)
            if i%2:stone('Wood',knot(i,1),(4,6,7),OAK,6)
        for j in range(14):cord('Thatch',[knot(i,j) for i in range(27)],.58,OAK,3)
        for i in range(4):
            x=1962+i*50
            for k in range(36):
                yy=(796+k*67)*s
                stone('Bond',(x,yy,-24),(28,36,26),tint(BASALT,r(.61,1.03)),7,.51)
    for args in [(3010,-997,-72,.19,.95,True),(3080,994,-75,-.19,.96,True),
                 (2918,-2060,-70,.46,.88,False),(4395,1623,-74,.96,1.25,False),
                 (6422,-2472,-77,-1.17,1.,False)]:
        g.boat(*args)

def garden():
    for x,y in TREEBASES:
        for j in range(22):
            a=j*2.4
            d=r(25,119)
            xx,yy=x+d*cos(a),y+d*sin(a)
            if abs(xx)<247 or abs(yy)<247:continue
            col=pick([(.31,.33,.096),(.20,.325,.074),(.32,.28,.091),(.079,.152,.047)])
            for i in range(8):
                t=i*2.4+r(.01,.41)
                h=r(17,49)
                def tip(u,v):
                    bend=h*.79*v*v
                    w=(u-.5)*2.89*(1-v*.97)
                    return (xx+bend*cos(t)+w*sin(t),yy+bend*sin(t)-w*cos(t),h*v-h*.31*v**3-2,
                            xx/34,v,tint(col,.21+.76*v))
                patch('Groundcover',1,3,tip)
        for j in range(12):
            a=r(0,tau)
            stone('Bond',(x+35*cos(a),y+35*sin(a),2),(8,7,6),tint(BASALT,r(.4,.95)),6)
    for j in range(390):
        v=pick([-1,1])*r(218,425)
        u=r(-2658,1705)
        x,y= (u,v) if j%2 else (v,u)
        if abs(x)<208 or abs(y)<208:continue
        h=r(.78,4.8)
        stone('Pigment',(x,y,.07),(1.23*h,h,.68*h),tint(BASALT,r(.3,.89)),5)

aliases={'Hull_Wood':'Keels','Ribs_Wood':'Wood','Mast_Wood':'Wood','Sails_Sail':'Cloth',
         'Gunwale_Wood':'Wood','Seats_Wood':'Wood','Rigging_Rope':'Flax','Rigging_Reed':'Flax',
         'Nets_Reed':'Thatch','Floats_Reed':'Thatch'}
def write(key,mesh):
    import numpy as np
    xyz,uv,cs,tris=mesh
    v=np.column_stack((xyz,uv,cs)).astype('<f4')
    t=np.array(tris,dtype='<u4')
    assert len(v)<250000 and np.isfinite(v).all() and t.max()<len(v)
    assert v[:,5:].min()>=0 and v[:,5:].max()<=1
    a,b,c=v[t,:3].transpose(1,0,2)
    valid=np.linalg.norm(np.cross(b-a,c-a),axis=1)>1.e-5
    assert valid.all(),(key,valid.size-valid.sum())
    name='Magdala_'+key
    mat=aliases.get(key,key)
    material=MATERIALS[mat]
    assert material=='River' or (OUT.parents[2]/'Unreal/Content'/(material[6:]+'.uasset')).is_file()
    if mat in COLLISION:
        for x,y in WORKERS+TREEBASES:
            # Check a 70 cm person-width corridor, and a 190 cm height.
            near=((v[t,0].min(axis=1)<x+35)&(v[t,0].max(axis=1)>x-35)&
                  (v[t,1].min(axis=1)<y+35)&(v[t,1].max(axis=1)>y-35)&
                  (v[t,2].min(axis=1)<190)&(v[t,2].max(axis=1)>0))
            if near.any():raise ValueError((name,x,y,v[t[near][0],:3]))
    # Even visual props should not protrude into either of the two throughways.
    clear=((np.abs(v[:,0])>=195)&(np.abs(v[:,1])>=195))|(v[:,2]>233)
    assert clear.all(),(key,v[~clear,:3][:5])
    with open(OUT/(name+'.bin'),'wb') as f:
        f.write(struct.pack('<II',len(v),len(t)))
        v.tofile(f)
        t.tofile(f)
    print(name,len(v),len(t),flush=True)
    return dict(name=name,file=name+'.bin',material=material,collision=mat in COLLISION)

def build():
    prior,old=g.groups,g.R.getstate()
    try:
        g.groups=defaultdict(lambda:([],[],[],[]))
        g.R.seed(24135)
        quarter()
        scales()
        works()
        drying()
        pottery()
        dock()
        garden()
        # Pack submeshes sharing one material and collision policy.
        for key,target in aliases.items():
            if key not in g.groups:continue
            a,b,c,d=g.groups.pop(key)
            vs,uv,col,t=g.groups[target]
            k=len(vs)
            vs.extend(a)
            uv.extend(b)
            col.extend(c)
            t.extend((x+k,y+k,z+k) for x,y,z in d)
        print('triangles',sum(len(data[3]) for data in g.groups.values()),flush=True)
        OUT.mkdir(parents=True,exist_ok=True)
        manifest=[write(key,data) for key,data in sorted(g.groups.items())]
        (OUT/'manifest.json').write_text(json.dumps(manifest,indent=2)+'\n')
    finally:
        g.groups=prior
        g.R.setstate(old)
def check():
    """Round-trip exported buffers without invoking the engine or re-baking assets."""
    import numpy as np
    entries=json.loads((OUT/'manifest.json').read_text())
    total=0
    for item in entries:
        raw=(OUT/item['file']).read_bytes()
        n,t=struct.unpack_from('<II',raw)
        total+=t
        assert 8+32*n+t*12==len(raw)
        points=np.frombuffer(raw,dtype='<f4',count=8*n,offset=8).reshape(-1,8)
        tri=np.frombuffer(raw,dtype='<u4',offset=8+n*32).reshape(-1,3)
        assert tri.max()<n and np.isfinite(points).all()
        pts=points[tri,:3]
        lo,hi=pts.min(axis=1),pts.max(axis=1)
        assert ((lo[:,0]>=195)|(hi[:,0]<=-195)).all()
        assert ((lo[:,1]>=195)|(hi[:,1]<=-195)).all()
        if item['name']=='Magdala_Groundcover':continue
        for x,y in WORKERS+TREEBASES:
            near=((lo[:,0]<x+21)&(hi[:,0]>x-21)&
                  (lo[:,1]<y+21)&(hi[:,1]>y-21)&
                  (lo[:,2]<190)&(hi[:,2]>15))
            assert not near.any(),(item['name'],x,y,pts[near][0])
    print('Verified',len(entries),'layers,',total,'triangles, 390 cm crossroads, all workers and tree trunks')
if __name__=='__main__':
    import sys
    if '--check' not in sys.argv:build()
    check()
