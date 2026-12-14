"""Centimetre-scale native mesh recipes for First Light. X points toward the lake."""
from math import sin,cos,pi,tau,sqrt,exp,atan2,hypot
from random import Random
from collections import defaultdict
R=Random(233)
r=R.uniform
pick=R.choice
groups=defaultdict(lambda:([],[],[],[]))
white=(1.,1.,1.)
def tint(c,s):return tuple(max(0,min(1,a*s)) for a in c)
def plus(p,d):return tuple(a+b for a,b in zip(p,d))
def cross(a,b):return (a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0])
def unit(p):
    s=sqrt(sum(a*a for a in p)) or 1
    return tuple(a/s for a in p)
def rot(p,a):
    x,y,z=p
    return x*cos(a)-y*sin(a),x*sin(a)+y*cos(a),z
def patch(m,n,k,fn,c=white,tex=(1,1),reverse=False):
    vs,uv,cs,ts=groups[m]
    b=len(vs);du,dv=tex
    for j in range(k+1):
        v=j/k
        for i in range(n+1):
            u=i/n
            p=fn(u,v)
            vs.append(p[:3]);uv.append((u*du,v*dv) if len(p)<5 else p[3:5]);cs.append(p[5] if len(p)>5 else c)
            if i<n and j<k:
                a=b+j*(n+1)+i;d=a+n+1
                ts.extend([(a,a+1,d),(d,a+1,d+1)] if reverse else [(a,d,a+1),(d,d+1,a+1)])
def quad(m,a,b,c,d,color=white,tex=(1,1),flip=False):
    vs,uv,cs,ts=groups[m];idx=len(vs)
    vs.extend((a,b,c,d));cs.extend([color]*4)
    w,h=tex;uv.extend(((0.,0.),(w,0.),(w,h),(0.,h)))
    ts.extend([(idx,idx+1,idx+2),(idx,idx+2,idx+3)] if flip else [(idx,idx+2,idx+1),(idx,idx+3,idx+2)])
def box(m,p,size,c=white,angle=0,tile=160):
    w,d,h=size
    pts=[plus(p,rot((x*w/2,y*d/2,z*h/2),angle)) for z in [-1,1] for x,y in [(-1,-1),(1,-1),(1,1),(-1,1)]]
    for j in range(4):
        l=(j+1)%4
        quad(m,pts[j],pts[l],pts[l+4],pts[j+4],c,((w if j%2==0 else d)/tile,h/tile))
    quad(m,*pts[4:],c,(w/tile,d/tile));quad(m,*pts[:4],c,(w/tile,d/tile),True)
def tube(m,a,b,rad,tip=None,c=white,n=7,tile=115):
    if tip is None:tip=rad
    delta=tuple(y-x for x,y in zip(a,b));axis=unit(delta)
    u=unit(cross(axis,(0,0,1) if abs(axis[2])<.95 else (0,1,0)));v=cross(axis,u)
    length=sqrt(sum(x*x for x in delta))
    def f(t,h):
        rr=rad+(tip-rad)*h
        return tuple(a[i]+delta[i]*h+rr*(cos(t*tau)*u[i]+sin(t*tau)*v[i]) for i in range(3))
    patch(m,n,1,f,c,(max(.01,tau*rad/tile),length/tile))
def cord(m,pts,w,c=(.77,.55,.32),n=5):
    for a,b in zip(pts,pts[1:]):tube(m,a,b,w,c=c,n=n,tile=24)
def stone(m,p,d,c,detail=6,expo=.78):
    # Weathered, irregular angular stones, with a common unbroken horizon at each seam.
    a=r(0,6);sx,sy,sz=d;skew=r(-.24,.24)
    def shape(t):return abs(t)**expo*(1 if t>0 else -1)
    def f(u,v):
        az=u*tau;el=(v-.5)*3.085
        q=shape(cos(el))*(1+.095*sin(az*3+a+el*2)+.065*cos(5*az+3*el-a))
        z=shape(sin(el))
        return (p[0]+sx*(shape(cos(az))*q+skew*z),p[1]+sy*shape(sin(az))*q,p[2]+sz*z,u*(sx+sy)*.035,v*sz*.028,tint(c,.77+.22*v))
    patch(m,detail,4 if detail>6 else 3,f,c)
def ground(x,y):
    edge=1900+sin(y*.005)*68+43*sin(y*.012)
    return 2.9*sin(x*.009+y*.002)+2*cos(y*.017-x*.004)+1.3*sin(.039*x+.013*y)+.66*sin(.053*y)+max(0,-x-3100)*.018-max(0,x-edge+360)*.108
def landscape():
    def floor(u,v):
        x=-6540+u*9300;y=-5200+10400*v;z=ground(x,y)
        s=.86+.092*sin(x*.008+y*.007)+.05*cos(y*.014-x*.02)
        s*=1-min(.72,max(0,(x-1420)*.0012))
        return (x,y,z,x/271,y/271,tint((.97,.84,.65),s))
    patch('Ground',160,174,floor)
    def beach(u,v):
        y=9000*(v-.5);x=1330+u*1280+78*sin(.008*y)+50*cos(.018*y)
        return (x,y,ground(x,y)+3*sin(u*4)+2*cos(.052*y+.034*x)-6*exp(-u*20),x/165,y/165,tint((.73,.69,.62),.81+.12*cos(y*.007+x*.013)))
    patch('Strand_Shore',49,205,beach)
    def water(u,v):
        x=1520+u**3*182000;y=(v-.5)*((u**3)*610000+21700)
        h=sin(.057*x+.014*y+sin(.027*y))*1.24+.63*sin(.038*x-.015*y)
        f=min(1,max(0,(x-1790)/2850))
        col=(.024-.020*f,.085-.061*f,.094-.036*f)
        return (x,y,-31+h,x/530,y/740,col)
    patch('Water',196,180,water)
    for i in range(3):
        def hills(u,v):
            a=(u-.5)*tau
            distance=(49000+33000*i)*(1+.095*sin(5*a+2*i)+.07*cos(9*a+2*v))
            radius=distance*(.58+.61*v)
            h=0
            for j,k in enumerate([5,10,19,36,67,144,290,512]):
                h+=(.015*.54**j)*(sin(a*k+v*(3+j*1.5)+i*3+.9*sin(a*6+v*2))+.47*cos(a*k*1.55-i+v*8))
            z=distance*((.046+.036*i+h)*sin(pi*v)**1.5-.009)
            weight=.51+.19*sin(22*a+v*8)+.15*cos(a*46+v*24)+.12*sin(105*a+v*9)+.07*cos(a*214+v*37)
            col=tint((.80,.64,.44),max(.2,weight))
            return (radius*cos(a),radius*sin(a),z,u*88,v*8,col)
        patch('Horizon'+str(i)+'_Hills',930 if i<2 else 710,37,hills,reverse=True)
    for j in range(2250):
        x=r(1230,2190) if j<1730 else r(-1130,1260)
        y=r(-1780,1930)
        k=r(.9,6.8) if j<2020 else r(8,40)
        if abs(y)<240 or x<1250:k*=.41
        stone('Pebbles_Shore' if j%3 else 'Pebbles_Rock',(x,y,ground(x,y)+1),(k*1.45,k,k*.83),tint(white,r(.36,.98)),5)
    for j in range(68):
        x=r(1510,2200);y=pick([-1,1])*r(280,3020);k=r(16,73)
        if abs(y-620)<150 or abs(y+670)<160:continue
        stone('Bank_Rock',(x,y,ground(x,y)-5),(1.36*k,k,k*.8),(.93,.97,1.),9)

def jar(x,y,z,h,color=(.93,.58,.37)):
    # Ring foot, swollen belly, shoulders, neck, folded lip and visible mouth.
    profile=[(0,.14),(.03,.16),(.09,.15),(.54,.32),(.67,.315),(.77,.26),(.845,.135),(.93,.126),(.964,.167),(1,.162),(1,.112),(.94,.10),(.62,.15),(.61,.001)]
    for i,((a,w),(b,q)) in enumerate(zip(profile,profile[1:])):
        def row(u,v):
            radius=h*(w+v*(q-w))
            return (x+radius*cos(u*tau),y+radius*sin(u*tau),z+h*(a+v*(b-a)),u,h*(a+v*(b-a))/50,tint(color,.19 if i>9 else .65 if i==9 else .95))
        patch('Pot_Mud',18,1,row)
    for sign in [-1,1]:
        cord('Pot_Mud',[(x+sign*h*(.185+.13*sin(a*pi)+.08*a),y,z+h*(.93-.29*a)) for a in [j/9 for j in range(10)]],h*.027,color,7)
def basket(x,y,z,w,h):
    for i in range(24):
        t=i*tau/24
        tube('Weave_Reed',(x+w*.65*cos(t),y+w*.65*sin(t),z),(x+w*cos(t),y+w*sin(t),z+h),.84,c=(.75,.56,.29),n=4)
    for i in range(17):
        d=i/16;rad=w*(.65+.35*d)
        pts=[]
        for j in range(49):
            a=tau*j/48;rr=rad+.88*cos(12*a+i*pi)
            pts.append((x+rr*cos(a),y+rr*sin(a),z+d*h))
        cord('Weave_Reed',pts,h*.033 if i<16 else 1.7,tint((1,.69,.33),r(.76,1)),4)
    for i in range(7):
        stone('Bread_Lime',(x+r(-.52,.52)*w,y+r(-.52,.52)*w,z+h-6+i),(w*.39,w*.32,3.4),(.99,.71,.4),8)
def awning(x,y,sign,w,d,z,shade):
    low=z-47
    def pos(u,v):
        return (x+(u-.5)*w,y+sign*d*v,z-47*v-25*sin(v*pi)-18*sin(u*pi)*(.4+.6*v)+1.5*sin(u*75+v*2))
    for xx in [x-w/2,x+w/2]:
        tube('Poles_Wood',(xx,y+sign*d,-9),(xx+2,y+sign*d,low+18),6,4.3)
        tube('Poles_Wood',(xx,y,z-3),(xx,y+sign*d,low),5)
    tube('Poles_Wood',pos(0,1),pos(1,1),5)
    patch('Canopy_Sail',64,14,pos,shade,(3,1.6),sign<0)
    for t in range(45):
        u=t/45; a=pos(u,1);cord('Fringe_Sail',[a,plus(a,(r(-2,2),sign*4,r(-23,-8)))],1,shade,4)
    for u in [.04,.06,.9,.93]:
        patch('Trim_Sail',1,18,lambda i,v:plus(pos(u+.012*i,v),(0,0,-1.5)),(.19,.28,.39))
def house(x,y,w,d,h,near):
    sign=1 if y<0 else -1
    face=y+sign*d/2
    tone=tint((1,.96,.88),r(.63,.98))
    base=ground(x,y)-20
    box('Walls_Ashlar',(x,y,base+h*.5),(w,d,h),tint(white,r(.5,.78)),tile=285)
    if R.random()>.18:
        box('Plaster_Lime',(x,y,base+h*.72),(w+4,d+4,h*.54),tone,tile=235)
    box('Roof_Mud',(x,y,base+h+11),(w+24,d+23,24),tile=162)
    for k in range(11):
        xx=x+.93*w*(k/10-.5)
        tube('Poles_Wood',(xx,y,base+h-5),(xx,face+sign*r(25,48),base+h+r(-6,-2)),8,7)
        stone('Poles_Wood',(xx,face+sign*30,base+h-6),(7,9,6),(.7,.64,.56),6)
    door=x-w*.17
    box('Doors_Wood',(door,face+sign*5,base+108),(130,5,220),(.13,.1,.09))
    for i in range(7):
        box('Doors_Wood',(door-48+i*16,face+sign*10,base+105),(15.2,7,210),tint((1,.86,.75),r(.48,.94)),tile=98)
    for i in [-1,1]:
        box('Doors_Wood',(door+61*i,face+sign*13,base+108),(12,19,220),(.6,.5,.48))
        box('Doors_Wood',(door,face+sign*15,base+102+62*i),(108,6,10))
    box('Doors_Wood',(door,face+sign*17,base+223),(160,29,17))
    box('Window_Wood',(x+.29*w,face+sign*4,base+181),(75,6,79),(.055,.045,.042))
    for dz in [141,225]:box('Window_Wood',(x+.29*w,face+sign*9,base+dz),(100,25,9))
    for t in range(-3,4):tube('Poles_Wood',(x+.29*w+t*10,face+sign*11,base+145),(x+.29*w+t*10,face+sign*11,base+225),1.5)
    if near:
        for row in range(5):
            xx=x-w*.5
            while xx<x+w*.5-12:
                width=min(r(30,66),x+w*.5-xx)
                if abs(xx+width/2-door)>74:
                    stone('Masonry_Ashlar',(xx+width*.5,face+sign*2,base+row*31+14),(width*.54,11,r(15,20)),tint((.64,.68,.69),r(.39,.9)),8,.45)
                xx+=width
        for k in range(6):
            for side in [-1,1]:
                stone('Masonry_Ashlar',(x+side*(w/2-18),face-sign*13,base+34+k*47),(26,28,26),(.43,.42,.45),8,.43)
        for j in range(3):
            xx=x+w*.21+40*j
            jar(xx,face+sign*r(50,72),ground(xx,face)-2,r(42,79),pick([(.97,.56,.28),(.82,.63,.47),(.63,.27,.16)]))
        if sign>0:awning(x-57,face,sign,w*.72,208,base+h-22,(.92,.78,.56))
def village():
    for y in [-765,765,-1800,1800]:
        for x in [-5010,-4210,-2840,-1920,-506,343]:
            if (x,y)==(-1920,765):continue
            house(x,y,r(585,734),r(540,665),r(292,359),abs(y)<1000)
    for x,w in [(-2250,152),(-1740,360)]:box('Court_Ashlar',(x,440,62),(w,58,151))
    box('Court_Ashlar',(-1910,1060,92),(880,54,225))
    stone('Oven_Mud',(-1700,900,20),(101,92,122),(.92,.66,.51),18)
    for i in range(14):box('Court_Ashlar',(-1596,498+i*38,9.5*i),(108,38,19*(i+1)))
    jar(-2210,687,-1,90)
    basket(-215,327,0,28,34)
    basket(512,-311,1,35,47)
    # Perimeter compounds receding into the shoreline distance.
    for side in [-1,1]:
        for j in range(9):
            x=r(-1700,705);y=side*(2750+j*710)
            house(x,y,617,560,r(290,424),False)

def boat(x,y,z,a,scale,moored=True):
    def pos(xx,yy,zz):
        return plus((x,y,z),rot((xx*scale,yy*scale,zz*scale),a))
    def hull(s,t,sign,extra=0):
        # Swept stem, raised sheer strake and changing beam from keel to rail.
        width=(120-6*t)*(1-abs(s)**2.5)**.71*(.13+.87*sin(t*1.53)**.73)+1.6
        return pos((324+58*t)*s,sign*(width+extra),4+110*t+51*abs(s)**3.1+7*s)
    for side in [-1,1]:
        for i in range(9):
            col=tint((.92,.74,.63),r(.54,1))
            patch('Hull_Wood',32,2,lambda u,v:hull(u*2-1,(i+1.008*v)/9,side,(1-v)*1.25),col,(4.5,.12),side>0)
            patch('Hull_Wood',32,1,lambda u,v:hull(u*2-1,i/9,side,1.25-2*v),tint(col,.48),(4.5,.018),side>0)
        cord('Gunwale_Wood',[hull(j/16-1,1,side) for j in range(33)],5.7*scale,(.89,.77,.62),8)
        cord('Gunwale_Wood',[hull(j/16-1,.76,side) for j in range(33)],3.4*scale,(.44,.38,.32),6)
        if moored:
            for k in range(-8,9):
                cord('Ribs_Wood',[hull(k/9,j/7,side,-3) for j in range(8)],4.8*scale,(.64,.48,.33))
        for s in [-.97,.92]:
            cord('Rigging_Rope',[pos(25,0,547),hull(s,1,side)],1.52*scale)
        cord('Rigging_Rope',[pos(25,0,542),hull(.04,1,side)],1.46*scale)
    for i in [-1,1]:
        tube('Gunwale_Wood',pos(326*i,0,53),pos(395*i,0,192),9*scale,5*scale)
    for i in range(-3,4):
        box('Seats_Wood',pos(92*i,0,89+abs(i)**2*2),(34*scale,(201-abs(i)**2*12)*scale,6*scale),(.82,.7,.65),a)
    tube('Mast_Wood',pos(25,0,32),pos(25,0,570),9*scale,5*scale,n=12)
    tube('Mast_Wood',pos(-200,0,450),pos(232,0,493),5*scale,5*scale,n=8)
    def canvas(u,v):
        billow=sin(pi*u)*sin(pi*v)
        return pos(-200+u*432,7+billow*74+4*sin(42*u)*v,447+43*u-(56 if moored else 321)*v-26*sin(u*pi)*v+sin(17*u)*5*v)
    patch('Sails_Sail',42,16,canvas,(.95,.82,.58),(3,2))
    for j in [0,1]:
        cord('Rigging_Rope',[canvas(j,1),hull(-.55 if j==0 else .55,1,1)],1.4*scale)
    if moored:
        for j in range(10):
            u=(j+.5)/10
            cord('Rigging_Rope',[plus(canvas(u,0),(0,-6,8)),plus(canvas(u,1),(0,-4,-4)),plus(canvas(u,0),(0,9,8))],1.45)
        # Draped knotted mesh across the gunwale, including loose folds at the shore.
        sign=1 if y<0 else -1
        def net(i,j):
            u=i/24;v=j/24
            return pos(175*u-145+14*sin(v*3+u*6),sign*(74+103*v+16*sin(v*4)+7*sin(u*21)),128-125*v**1.6+7*cos(12*u)+13*sin(5*v+2*u))
        for k in range(25):
            cord('Nets_Reed',[net(k,j) for j in range(25)],.55,(.95,.7,.44),3)
            cord('Nets_Reed',[net(j,k) for j in range(25)],.55,(.96,.71,.49),3)
        for j in range(16):
            stone('Floats_Reed',net(j*1.5,9),(4,4,5),(.91,.66,.39),6)
        pole=pos(-541,51*sign,61)
        tube('Mast_Wood',plus(pole,(0,0,-105)),pole,10,9)
        cord('Rigging_Reed',[plus(tuple((1-t)*p+t*q for p,q in zip(pos(-383,0,165),pole)),(0,0,-53*sin(t*pi))) for t in [k/16 for k in range(17)]],2.6)
        for j in range(4):cord('Rigging_Reed',[plus(pole,(10*cos(i*pi/12),10*sin(i*pi/12),-8-4*j)) for i in range(25)],2.1)
def landing():
    boat(1840,-516,-28,-.55,.94)
    boat(2120,576,-54,.77,1.04)
    boat(2360,1525,-51,.27,.9)
    for xx,yy,s,a in [(6150,500,.76,1.26),(9900,-3240,1.15,1.7),(14300,5530,.97,.7),(18650,-1640,1.11,.8),(5600,6333,.73,1.41)]:
        boat(xx,yy,-63,a,s,False)
    for x,y in [(1300,-241),(1246,-279),(1434,275),(1375,303)]:basket(x,y,ground(x,y),r(25,32),r(28,46))
    for i in range(2):
        for j in range(7):
            radius=23+4*j
            cord('Coil_Reed',[(1080+i*71+radius*cos(a),-194-i*33+radius*sin(a),ground(1080,-194)+7+i*6+sin(a*3)) for a in [k*pi/21 for k in range(43)]],2.3)
    # Simple drying rack with hanging net and rope-bound crossbeam.
    for y in [340,657]:tube('Rack_Wood',(1190,y,-14),(1190,y,208),6.5,4)
    tube('Rack_Wood',(1190,315,182),(1190,685,182),5)
    def line(u,v):return (1190+12*sin(u*7+v*5),355+u*280,182-v*(140+13*sin(u*11))-12*sin(pi*u))
    for i in range(31):cord('Drying_Reed',[line(i/30,j/12) for j in range(13)],.54,n=3)
    for i in range(17):cord('Drying_Reed',[line(j/30,i/16) for j in range(31)],.54,n=3)

def olive(x,y,h):
    z=ground(x,y)
    s=h/520
    root=(x,y,z-16)
    neck=(x+19*s,y-12*s,z+138*s)
    tube('Trunk_Bark',root,neck,41*s,27*s,n=13)
    for j in range(9):
        t=j*tau/9
        tube('Trunk_Bark',plus(root,(34*s*cos(t),34*s*sin(t),4)),plus(neck,(20*s*cos(t+.8),20*s*sin(t+.8),0)),17*s,10*s,n=5)
        tube('Trunk_Bark',plus(root,(108*s*cos(t),108*s*sin(t),6)),plus(root,(14*s*cos(t),14*s*sin(t),62*s)),4*s,21*s)
    for i in range(7):
        a=i*2.39; d=r(80,185)*s
        elbow=plus(neck,(d*cos(a),d*sin(a),s*r(58,151)))
        tube('Trunk_Bark',neck,elbow,s*22,s*11)
        for k in [-1,1]:
            b=a+k*r(.46,1.18)
            fork=plus(elbow,(105*s*cos(b),105*s*sin(b),r(58,129)*s))
            tube('Branch_Bark',elbow,fork,s*13,s*5)
            for j in range(5):
                t=b+r(-2,2)
                sprig=plus(fork,(s*111*cos(t),s*111*sin(t),r(-76,108)*s))
                tube('Branch_Bark',fork,sprig,s*5,s*1.1,n=4)
                for l in range(7):
                    t=r(0,tau);p=plus(sprig,(54*s*cos(t),54*s*sin(t),r(-41,55)*s))
                    tube('Branch_Bark',sprig,p,s*1.7,s*.45,n=3)
                    color=pick([(.135,.145,.037),(.24,.269,.088),(.088,.135,.036),(.19,.235,.109),(.281,.33,.138)])
                    for step in range(12):
                        a1=t+step*2.38
                        start=tuple(u+(v-u)*step/12 for u,v in zip(sprig,p))
                        length=r(11,26)*s
                        delta=(length*cos(a1),length*sin(a1),r(-17,20)*s)
                        blade('Leaves_Botanical',start,delta,length*.145,tint(color,r(.43,1.12)),a1)
                        blade('Leaves_Botanical',start,rot(delta,1.25),length*.126,tint(color,.81),a1+1.25)
def blade(m,start,d,w,c,angle):
    mid=plus(start,(d[0]*.48,d[1]*.48,d[2]*.54))
    edge=(w*sin(angle),-w*cos(angle),w*.38)
    quad(m,start,plus(mid,edge),plus(start,d),plus(mid,tuple(-a for a in edge)),c)
def flora():
    for pos in [(801,-540,564),(725,817,495),(-790,-439,595),(-1210,614,470),(-3290,-478,418),(-2150,920,392),(1410,-1470,575),(1260,2080,485)]:
        olive(*pos)
    for j in range(1520):
        x=r(-1550,1550);y=pick([-1,1])*r(275,1130)
        if 200<x<1300 and abs(y)>450:y*=1.45
        if j%5==0:y=pick([-1,1])*r(192,352)
        if j%7==0:x,y=r(1730,1910),pick([-1,1])*r(1040,1810)
        z=ground(x,y)-3
        clump=pick([(.21,.238,.058),(.121,.162,.048),(.36,.31,.102),(.332,.287,.057),(.37,.29,.104)])
        h=r(11,55)*(1.7 if x>1600 else 1)
        for l in range(14):
            a=r(0,tau);d=r(.1,.74)*h
            root=(x+r(-11,11),y+r(-11,11),z)
            blade('Grass_Botanical',root,(cos(a)*d,sin(a)*d,r(.45,1.2)*h),r(.65,2.4),tint(clump,r(.32,1.08)),a)
        if j%4==0:
            top=(x+6,y+2,z+h*1.12)
            tube('Flowers_Botanical',(x,y,z),top,.48,c=clump,n=3)
            flower=pick([(.96,.62,.027),(.84,.83,.71),(.98,.38,.015),(.31,.16,.52)])
            for k in range(6):
                a=k*pi/3
                blade('Flowers_Botanical',top,(4*cos(a),4*sin(a),2),1.73,flower,a)
def lakeside():
    # Individual boughs taper up each cypress. Leave an open line from the street to the landing.
    for side in [-1,1]:
        for x0,y0 in [(788,986),(526,1206),(1009,2330),(630,3620),(1053,3710),(427,4130),(-450,3060),(-2400,642)]:
            x=x0+r(-98,95);y=side*(y0+r(-106,110));h=r(660,1110)
            tube('Grove_Bark',(x,y,-5),(x,y,h),21,1)
            for k in range(174):
                v=k/174;a=k*2.3999
                z=h*(.18+.77*v)
                w=(.105*h)*(1-.85*v**2)*r(.53,1)
                col=tint((.044,.092,.024),r(.4,1.27))
                p=(x+w*.53*cos(a),y+w*.53*sin(a),z)
                stone('Grove_Botanical',p,(w*.5,w*.47,h*.073),col,5)
                for b in range(4):
                    d=a+r(-.5,.5)
                    blade('Grove_Botanical',p,(w*.61*cos(d),w*.61*sin(d),h*r(.036,.114)),w*.19,col,d)
        for row in range(3):
            y=855
            while y<4400:
                w=r(36,79)
                x=1140+58*sin(y*.0027)+r(-6,6)
                stone('Quay_Ashlar',(x,side*(y+w/2),6+row*29),(32,w*.54,r(16,20)),tint((.77,.69,.57),r(.4,1)),8,.44)
                y+=w
    for i in range(920):
        x=r(1460,1990);y=r(-1050,1720)
        w=r(2,12)
        if x<1590 and abs(y)<240:continue
        stone('Jetty_Rock',(x,y,ground(x,y)+2),(w,w*.73,w*.65),tint((.94,.82,.7),r(.43,1)),6)
def build():
    landscape()
    village()
    landing()
    flora()
    lakeside()
if __name__=='__main__':
    build()
    print(len(groups),sum(len(d[3]) for d in groups.values()),'triangles')
    for k,d in groups.items():
        assert len(d[0])==len(d[1])==len(d[2]) and all(0<=i<len(d[0]) for tri in d[3] for i in tri)
        print(k,len(d[0]),len(d[3]))
