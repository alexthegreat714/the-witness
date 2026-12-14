"""Generate the western village approach to the Jordan road in Kinneret coordinates."""
import json
import struct
from collections import defaultdict
from pathlib import Path
from math import sin, cos, tau, pi, isfinite
import galilee_model as g
from strand_detail import floor_height as floor

OUT = Path(__file__).resolve().parents[1] / 'ArtSource/Banks/Lane'
SURF = '/Game/FirstCatch/Finish/Near/Surfaces/M_'
OLD = '/Game/Galilee/Surfaces/M_'
MATERIAL = {
    'Clay': OLD+'Mud', 'Pot_Mud': OLD+'Mud', 'Braid': OLD+'Reed',
    'Block': SURF+'Masonry', 'Wood': SURF+'Timber', 'Cloth': SURF+'Canvas',
    'Pigment': SURF+'Talus', 'Garden': SURF+'Orchard', 'Bark': OLD+'Bark'
}
r, pick, tint = g.r, g.pick, g.tint
box, patch, tube, cord, stone = g.box, g.patch, g.tube, g.cord, g.stone
FLAX = (.99,.88,.61)
OCHRE = (.96,.49,.14)
INDIGO = (.13,.28,.36)
IRON = (.54,.075,.038)
WALNUT = (.56,.37,.21)
NUT = (.19,.114,.06)
BRASS = (.54,.3,.10)

def beam(a,b,w=4,c=WALNUT):
    tube('Wood',a,b,w,w*.88,c,8)
    for pt in [a,b]:
        stone('Wood',pt,(w*.96,)*3,c,6,.72)

def ring(x,y,z,rad,w,c=FLAX,m='Braid',count=18):
    cord(m,[(x+rad*cos(i*tau/count),y+rad*sin(i*tau/count),z) for i in range(count+1)],w,c,4)

def upright(x,y,z,w=5):
    beam((x,y,floor(x,y)-7),(x,y,z+12),w)
    for i in range(4):
        ring(x,y,z-8+2*i,w,1.25,tint(FLAX,r(.4,.86)),count=9)

def stall(x,y,width,col,edge=201,depth=175):
    z=floor(x,y)+234
    for d in [0,depth]:
        for a in [-1,1]:
            xx=x+a*(width/2-10)
            upright(xx,edge+d,z+38*d/depth,5.2)
            beam((xx,edge+d,z-40+38*d/depth),(xx-a*37,edge+d,z-5+38*d/depth),3.3)
        beam((x-width/2,edge+d,z+38*d/depth),(x+width/2,edge+d,z+38*d/depth),5.4)
    def roof(u,v):
        return (x+(u-.5)*width,edge+v*depth,z+4+38*v-31*sin(pi*v)+2.4*sin(52*u+.9*v)+sin(127*u+v))
    patch('Cloth',72,12,roof,col,(width/130,1.5))
    for i in [.06,.082,.89,.916]:
        patch('Cloth',2,12,lambda u,v:g.plus(roof(i+.011*u,v),(0,0,1)),FLAX)
    for j in range(48):
        u=j/48
        p=roof(u,0)
        cord('Braid',[p,g.plus(p,(r(-2,2),-6,r(-19,-10)))],1.1,FLAX,4)
    drape(x,edge+depth-2,z+38,width*.94,122,col,1)

def drape(x,y,z,w,h,col,side=-1):
    def cloth(u,v):
        fold=3.4*sin(u*w*.44+sin(v*3))+2*sin(u*w*.22+v)
        return x+(u-.5)*(w-5*v),y+fold+v*v*4,z-v*h-6*sin(u*pi)+fold*v*.5
    n=int(w/2)
    patch('Cloth',n,10,cloth,col,(w/92,h/92),side<0)
    for k,band,c in [(.765,.02,FLAX),(.83,.062,OCHRE),(.92,.018,FLAX)]:
        patch('Cloth',n,2,lambda u,v:g.plus(cloth(u,k+v*band),(0,-.85*side,0)),c,reverse=side<0)
    for j in range(int(w/5)):
        p=cloth(j*5/w,1)
        cord('Braid',[p,g.plus(p,(r(-2,2),0,-r(5,11)))],.52,FLAX,4)

def bench(x,y,w,d,h):
    z=floor(x,y)+h
    for a in [-1,1]:
        xx=x+a*(w/2-9)
        for b in [-1,1]:
            yy=y+b*(d/2-8)
            beam((xx+a*2,yy+b*2,floor(xx,yy)-5),(xx,yy,z-4),4.3)
        box('Wood',(xx,y,z-9),(10,d+3,10),WALNUT)
        box('Wood',(x,y+a*(d/2-8),z-17),(w-7,5,11),WALNUT)
    for j in range(5):
        box('Wood',(x,y+d*(j-2)/5,z-2.8),(w+r(-3,4),d*.194,5.6),tint(FLAX,r(.48,.92)),tile=101)
    return z

def basket(x,y,z,w,h,fruit=None):
    # Coiled reed fibre, flattened uprights and shadow inside the lip.
    for j in range(13):
        t=j/12
        rad=w*(.72+.28*t)
        if j in (0,6,12): ring(x,y,z+h*t,rad,1.35 if j==12 else 1,FLAX)
        if j==12: break
        tube('Braid',(x,y,z+h*t),(x,y,z+h*(j+1)/12),rad,rad+w*.28/12,
             tint(FLAX,r(.4,.98)),24,tile=29)
    for j in range(18):
        a=tau*j/18
        tube('Braid',(x+.72*w*cos(a),y+.72*w*sin(a),z),(x+w*cos(a),y+w*sin(a),z+h),.68,c=WALNUT,n=4)
    stone('Pigment',(x,y,z+h-3),(w*.95,w*.95,3),NUT,12,.8)
    if fruit:
        for j in range(25):
            a=j*2.4
            q=w*.82*(j/25)**.5
            p=x+q*cos(a),y+q*sin(a),z+h+7-9*(q/w)**2
            s=w*r(.137,.199)
            stone('Pigment',p,(s,s,s*1.13),tint(fruit,r(.45,1.05)),7,.98)
            tube('Bark',g.plus(p,(0,0,s*.82)),g.plus(p,(.62,.35,s+1.5)),.31,c=WALNUT,n=3)

def ledger(x,y,z):
    box('Wood',(x,y,z+1.2),(37,25,2.4),WALNUT)
    box('Pigment',(x,y,z+2.46),(33,21,.4),(.105,.052,.024))
    for i in range(5):
        for j in range(3+i%3):
            box('Pigment',(x-11+5*j,y-7+3.5*i,z+2.72),(.36,2,.12),BRASS,.34)
    beam((x+6,y-11,z+3.3),(x+18,y+8,z+3.3),.74,FLAX)

def home():
    z=bench(-459,-284,116,65,63)
    for j in range(6):
        stone('Pigment',(-483+r(-18,18),-280+r(-8,9),z+3+j*3.4),(15,11,4.3),tint((.61,.32,.086),r(.6,1)),10)
    g.jar(-427,-291,z,32)
    basket(-576,-294,floor(-576,-294)-1,29,34,(.4,.19,.028))
    x,y=-693,-304
    z=floor(x,y)-3
    stone('Pigment',(x,y,z+1),(53,51,4),(.079,.056,.034),17)
    for j in range(13):
        a=tau*j/13
        stone('Block',(x+42*cos(a),y+42*sin(a),z+9),(13,12,r(8,15)),tint(WALNUT,r(.3,.93)),8,.67)
    for j in range(11):
        a=tau*j/11
        p=x+23*cos(a),y+23*sin(a),z+6
        beam(p,(x+17*cos(a+2),y+17*sin(a+2),z+r(7,15)),r(2,4),NUT)
        stone('Pigment',p,(4,4,2),tint((.99,.138,.016),r(.3,1)),6)
    for a in [0,2.09,4.18]:
        beam((x+40*cos(a),y+40*sin(a),z+5),(x,y,z+115),2.55)
    cord('Braid',[(x,y,z+110),(x,y,z+67)],1,NUT)
    stone('Clay',(x,y,z+43),(23,23,18),(.5,.26,.13),14,.89)
    ring(x,y,z+59,15,3,NUT,'Clay')
    cord('Braid',[(x+21*cos(pi*j/12),y,z+45+22*sin(pi*j/12)) for j in range(13)],1.5,NUT)
    # Net hanging outside the house catches the morning light.
    beam((-784,-233,z+170),(-625,-233,z+170),2)
    def mesh(i,j):
        return (-784+i*9,-233+5*sin(i*.75+j*.51),z+168-j*9-23*sin(i*pi/17))
    for j in range(15):
        cord('Braid',[mesh(i,j) for i in range(18)],.41,WALNUT,3)
    for i in range(18):
        cord('Braid',[mesh(i,j) for j in range(15)],.42,WALNUT,3)
        if i%2: stone('Wood',mesh(i,0),(3,4,6),FLAX)
    upright(-631,-233,z+170,3)

def customs():
    stall(-1475,280,340,INDIGO)
    z=bench(-1460,256,209,71,85)
    ledger(-1412,251,z)
    x,y=-1502,253
    stone('Wood',(x,y,z+4),(16,11,4),WALNUT,8,.48)
    tube('Pigment',(x,y,z+7),(x,y,z+86),2.6,1.8,BRASS,9)
    stone('Pigment',(x,y,z+83),(4,4,4),BRASS,9)
    tube('Pigment',(x-43,y,z+74),(x+43,y,z+82),1.5,c=BRASS,n=8)
    for s in [-1,1]:
        xx=x+40*s
        zz=z+31+s*4
        for j in range(3):
            a=tau*j/3
            cord('Braid',[(xx,y,zz+47),(xx+16*cos(a),y+16*sin(a),zz)],.55,FLAX,4)
        stone('Pigment',(xx,y,zz-4),(16.7,16.7,6.3),BRASS,13,.89)
        ring(xx,y,zz,16.1,1,BRASS,'Pigment')
    for j in range(12):
        stone('Pigment',(-1376+r(-8,8),243+r(-9,10),z+.54+j*.44),(2.3,2.3,.45),BRASS,9,.54)
    for i in range(3):
        x=-1604+i*18
        y=245+i*48
        g.jar(x,y,floor(x,y)-1,58+i*9)

def shelter():
    z=bench(-2097,-345,204,80,25)
    stone('Cloth',(-2095,-345,z+10),(99,41,11),FLAX,14,.34)
    stone('Cloth',(-2166,-343,z+22),(23,29,10),(.84,.78,.61),12,.49)
    def quilt(u,v):
        return -2104+100*u,-396+105*v,z+22-31*abs(2*v-1)**6+3.5*sin(28*u+v)
    patch('Cloth',54,22,quilt,INDIGO)
    for j in [.07,.1,.84,.89]:
        patch('Cloth',2,22,lambda u,v:g.plus(quilt(j+.018*u,v),(0,0,.9)),FLAX)
    beam((-2324,-253,z+185),(-1932,-253,z+185),4)
    for x in [-2324,-1932]: upright(x,-253,z+185,4)
    drape(-2261,-251,z+185,124,172,IRON)
    drape(-1983,-251,z+185,95,137,INDIGO)
    g.jar(-2292,-219,floor(-2292,-219),39)
    basket(-2114,-224,floor(-2114,-224)-1,21,18)
    for i in range(3):
        stone('Cloth',(-2114,-224,z-5+6*i),(20,14,5),FLAX,8,.48)

def market():
    # Three merchants, with distinct silhouettes, colours and wares.
    for x,width,c in [(-2664,268,OCHRE),(-2970,301,IRON),(-3320,312,INDIGO)]:
        stall(x,280,width,c,195,185)
        z=bench(x,238,width-75,71,74)
        if x==-2970:
            for i,col in enumerate([(.41,.058,.024),(.52,.265,.026),(.14,.181,.035),(.33,.11,.05)]):
                basket(x+(i-1.5)*53,235,z,24,21,col)
            for j in range(18):
                xx=x-98+11*j
                length=r(15,42)
                cord('Braid',[(xx,196,z+160),(xx,196,z+160-length)],.65,WALNUT)
                for k in range(4):
                    stone('Pigment',(xx+r(-3,3),193+r(-3,3),z+160-length-4*k),
                          (4,4,5),tint((.58,.38,.19),r(.51,1)),6)
        elif x==-2664:
            for j in range(5):
                xx=x+(j-2)*36
                g.jar(xx,239+r(-8,8),z,r(28,53),pick([IRON,FLAX,OCHRE]))
            g.jar(x+110,259,floor(x,259)-2,81)
        else:
            for j in range(4):
                xx=x-76+j*49
                for k in range(3):
                    tone=[FLAX,IRON,INDIGO,OCHRE][(j+k)%4]
                    stone('Cloth',(xx,234,z+6+11*k),(23,30,7.4),tone,10,.33)
                    box('Braid',(xx,234,z+6+11*k),(2.6,62,15),WALNUT)
            drape(x-85,191,z+158,76,79,FLAX,1)
    # Opposite the stalls, low stone lintel, overflowing storage, and bait baskets.
    for j in range(4):
        x=-2814-j*65
        basket(x,-281+r(-7,7),floor(x,-281)-1,27,r(25,38),(.28,.135,.043))
    wall(-3820,-3290,-367,3)
    for j in range(6):
        x=-3675+j*59
        y=-295+r(-24,10)
        g.jar(x,y,floor(x,y)-2,r(47,86),pick([WALNUT,IRON,OCHRE]))

def scroll(x,y,z,w,rad):
    # Rolled papyrus, projecting timber spindle and exposed rings at the ends.
    tube('Cloth',(x,y-w/2,z),(x,y+w/2,z),rad,c=FLAX,n=16)
    beam((x,y-w/2-4,z),(x,y+w/2+4,z),rad*.37,WALNUT)
    for s in [-1,1]:
        yy=y+s*(w/2)
        stone('Pigment',(x,yy,z),(rad,.4,rad),(.54,.36,.16),12,.88)
        for k in [1,2,3]:
            a=rad*k*.25
            cord('Braid',[(x+a*cos(j*pi/8),yy+.38*s,z+a*sin(j*pi/8)) for j in range(17)],.19,WALNUT,3)

def scribe():
    z=bench(-3982,-305,190,78,78)
    box('Pigment',(-3971,-304,z+.42),(67,45,.8),(.82,.63,.35))
    for j in [-1,1]:
        scroll(-3971+34*j,-304,z+4,45,4)
    for i in range(8):
        for col in [0,1]:
            for j in range(5):
                xx=-3999+col*28+j*4.8
                box('Pigment',(xx,-319+i*4,z+.94),(r(2,4),r(.36,.94),.24),NUT,r(-.05,.05))
    g.jar(-3912,-312,z,18,INDIGO)
    for j in range(6):
        beam((-3912,-312,z+12),(-3910+r(-9,9),-301+r(-8,5),z+r(26,41)),.65,FLAX)
    for k in range(3):
        for j in range(3-k):
            scroll(-4057+j*11+k*5,-303,z+5+8.8*k,48+r(-4,4),5)
    z=bench(-3811,-289,95,61,48)
    ledger(-3811,-289,z)
    drape(-4014,-433,z+175,166,125,INDIGO)
    beam((-4104,-433,z+175),(-3924,-433,z+175),3.5)
    for x in [-4104,-3924]:
        upright(x,-433,z+175,3)
    g.jar(-4147,-271,floor(-4147,-271),49)

def sack(x,y,z,h,c):
    stone('Cloth',(x,y,z+h*.47),(h*.39,h*.36,h*.5),c,14,.67)
    tube('Cloth',(x,y,z+h*.8),(x,y,z+h*.99),h*.22,h*.087,c,13)
    tube('Cloth',(x,y,z+h*.98),(x,y,z+h*1.12),h*.087,h*.18,c,13)
    for j in range(3):
        ring(x,y,z+h*.94+j*1.1,h*.113,.81,WALNUT,count=9)
    stone('Pigment',(x,y,z+h*1.105),(h*.16,h*.16,1),NUT,10)

def caravan():
    z=bench(-4751,305,175,124,24)
    for j in range(2):
        for i in range(3):
            sack(-4808+i*56,277+58*j,z,r(63,76),pick([FLAX,(.65,.49,.31)]))
    x,y=-4970,225
    z=floor(x,y)
    upright(x,y,z+211,6)
    for i,s in enumerate([-1,1]):
        zz=z+180-i*35
        box('Wood',(x+16*s,y-5,zz),(109,6,27),tint(FLAX,.65))
        for j in [-1,1]:
            beam((x+s*45,y-9,zz+9*j),(x+60*s,y-9,zz),1.7,FLAX)
        box('Wood',(x+36*s,y-9,zz),(41,2.3,3.2),FLAX)
        if i:
            # East to the lake. West to the hills.
            for k in range(2):
                cord('Pigment',[(x-27+j*3,y-9,zz+2.1*sin(j*1.2)+k*6-4) for j in range(13)],1.1,INDIGO,4)
        else:
            cord('Pigment',[(x-2,y-9,zz-6),(x+9,y-9,zz+6),(x+17,y-9,zz-6),
                            (x+28,y-9,zz+6),(x+36,y-9,zz-6)],1.3,NUT,4)
    for i in range(4):
        xx=-5178+i*53
        g.jar(xx,299,floor(xx,299)-2,63+r(-4,9),tint(FLAX,r(.41,.9)))
    # Spare hurdle and travelling mats stacked against the retreating wall.
    for i in range(6):
        xx=-5090+i*40
        yy=-381
        zz=floor(xx,yy)
        beam((xx,yy,zz),(xx-30,yy-91,zz+170),3.4)
        for j in range(2):
            if i==0: beam((xx-9-16*j,yy-24-47*j,zz+43+91*j),(xx+202-9-16*j,yy-24-47*j,zz+43+91*j),3.2)
    for j in range(3):
        xx=-5130+j*39
        yy=-302
        zz=floor(xx,yy)
        tube('Braid',(xx,yy,zz-1),(xx-8,yy-70,zz+119),15,13,FLAX,14,tile=50)
        for k in [.24,.73,1.]:
            ring(xx-8*k,yy-70*k,zz+119*k,14,2,WALNUT,count=12)
        stone('Braid',(xx-8,yy-70,zz+119),(13,12,4),OCHRE,9)

def wall(start,end,y,rows):
    for j in range(rows):
        x=start
        while x<end-10:
            w=min(end-x,r(38,76))
            if end-x-w<18: w=end-x
            xx=x+.5*w
            z=floor(xx,y)+j*26+7
            stone('Block',(xx,y+r(-4,4),z),(w*.55,r(23,32),r(14,18)),
                  tint((.84,.79,.67),r(.38,.91)),8,.42)
            x+=w

def olive(x,y,height):
    # Bent, bifurcating trunks. Leaf sprays grow out from branchlets.
    z=floor(x,y)-10
    base=x,y,z
    joint=x+17,y-11,z+height*.44
    tube('Bark',base,joint,height*.061,height*.041,WALNUT,14)
    for k in range(7):
        a=tau*k/7
        tube('Bark',(x,y,z+48),(x+45*cos(a),y+41*sin(a),z+3),10,3,WALNUT,8)
        limb=x+height*.19*cos(a),y+height*.19*sin(a),z+height*r(.58,.75)
        tube('Bark',joint,limb,11,6,WALNUT,9)
        for j in range(4):
            b=a+r(-1.4,1.4)
            tip=limb[0]+61*cos(b),limb[1]+61*sin(b),limb[2]+r(26,74)
            tube('Bark',limb,tip,5,1.2,WALNUT,6)
            for i in range(5):
                sh=b+r(-2.25,2.25)
                reach=r(27,59)
                end=tip[0]+reach*cos(sh),tip[1]+reach*sin(sh),tip[2]+r(-26,49)
                tube('Bark',tip,end,1.45,.38,WALNUT,4)
                col=pick([(.11,.142,.051),(.179,.221,.071),(.22,.255,.11),(.12,.191,.073)])
                for t in range(17):
                    u=t/17; d=sh+(-1)**t*r(.55,1.64)
                    cx,cy,cz=[p*(1-u)+q*u for p,q in zip(tip,end)]
                    length=r(10,21)
                    rise=r(-5,11)
                    def leaf(u,v):
                        w=(u-.5)*5.8*(.15+sin(v*pi))
                        return (cx+length*v*cos(d)-w*sin(d),cy+length*v*sin(d)+w*cos(d),
                                cz+v*rise+sin(v*pi)*2.1,cx*.026,1.7*v+.2,
                                tint(col,.48+v*.58+u*.21))
                    patch('Garden',1,2,leaf)

def wild_edge():
    for x,y,h in [(-6110,-425,472),(-5734,425,521),(-4748,482,397),
                  (-3628,560,480),(-3335,-498,384),(-1679,720,430)]:
        olive(x,y,h)
    # Interlocking patches of rushes and dry, arched heads, avoiding the walking line.
    for x,y in [(-6200,281),(-6232,-272),(-5860,301),(-5333,-358),(-5277,312),
                (-4541,307),(-4520,-253),(-3600,291),(-3285,-249),(-2483,-324),
                (-2434,315),(-1821,284),(-1687,-331),(-1346,-309),(-894,287)]:
        for j in range(27):
            cx=x+r(-90,90)
            cy=y+r(-61,61)
            height=r(21,66)
            col=pick([(.22,.185,.056),(.16,.169,.036),(.27,.194,.063),(.108,.132,.028)])
            for k in range(17):
                xx,yy=cx+r(-15,15),cy+r(-15,15)
                z=floor(xx,yy)-2
                a=r(0,tau)
                h=height*r(.41,1.2)
                bend=min(h*r(.2,.99),abs(yy)-164)
                def leaf(u,v):
                    w=(u-.5)*2.5*(1-v*.95)
                    return (xx+v*v*bend*cos(a)+w*sin(a),yy+v*v*bend*sin(a)-w*cos(a),
                            z+h*v-bend*.48*v**3,xx*.034+yy*.07,v*v*2.4,tint(col,.21+v*.93))
                patch('Garden',1,3,leaf)
                if k%10==0:
                    tip=leaf(.5,1)[:3]
                    stone('Pigment',tip,(1.08,1.1,3.8),tint((.49,.33,.105),r(.5,1)),5)
    for j in range(1180):
        x=r(-6458,-408)
        y=pick((-1,1))*r(175,367)
        s=r(.6,4.6)
        tone=pick([(.21,.142,.082),(.33,.27,.17),(.14,.131,.11)])
        stone('Pigment',(x,y,floor(x,y)-.21),(s*1.36,s,s*r(.33,.81)),tone,5,.78)

def gate():
    for s in [-1,1]:
        wall(-6452,-5620,309*s,3 if s<0 else 4)
        for j in range(9):
            z=floor(-5509,249*s)+j*29+8
            stone('Block',(-5509,249*s,z),(56 if j in (0,8) else 48,47,17),
                  tint((.91,.81,.68),r(.58,1)),9,.37)
        for row in range(5):
            for col in range(10):
                y=s*(326+51*col)
                stone('Block',(-5506,y,floor(-5506,y)+row*26+7),(43,28,16),
                      tint((.9,.8,.67),r(.35,.94)),8,.42)
        for x in [-5902,-5660,-5510]:
            upright(x,241*s,floor(-5510,0)+270,8)
        beam((-5913,241*s,floor(-5510,0)+270),(-5443,241*s,floor(-5510,0)+270),8)
    z=floor(-5510,0)+276
    for j in range(17):
        x=-5903+25*j
        beam((x,-261,z),(x,261,z),r(4,6))
    for j in range(44):
        y=-224+j*10.3
        beam((-5910,y,z+8),(-5495,y,z+8),r(1.7,3.6),tint(FLAX,r(.6,1)))
    for s in [-1,1]:
        drape(-5708,229*s,z-12,285,62,IRON if s<0 else INDIGO,s)
    for x in [-6180,-6080,-5780]:
        for j in range(2):
            y=216+j*47
            sack(x,y,floor(x,y)-1,54,FLAX)

def export(name,group):
    vs,uv,cs,ts=group
    assert 0<len(vs)<600000 and 0<len(ts)<600000
    assert len(vs)==len(uv)==len(cs)
    assert (OUT.parents[2]/'Unreal/Content'/ (MATERIAL[name][6:]+'.uasset')).is_file()
    fname='Lane_'+name
    vertex=struct.Struct('<8f')
    tri=struct.Struct('<iii')
    data=bytearray(struct.pack('<ii',len(vs),len(ts)))
    for p,u,c in zip(vs,uv,cs):
        assert all(map(isfinite,(*p,*u,*c))) and -6500<p[0]<0
        assert abs(p[1])>=160 or p[2]-floor(*p[:2])>220, (name,p)
        data.extend(vertex.pack(*p,*u,*c))
    for t in ts:
        assert min(t)>=0 and max(t)<len(vs)
        data.extend(tri.pack(*t))
    (OUT/(fname+'.bin')).write_bytes(data)
    print('%-14s %7d points %7d triangles'%(fname,len(vs),len(ts)))
    return dict(name=fname,file=fname+'.bin',material=MATERIAL[name],collision=False)

def main():
    prior=g.groups,g.R.getstate()
    try:
        g.groups=defaultdict(lambda:([],[],[],[]))
        g.R.seed(241)
        home()
        customs()
        shelter()
        market()
        scribe()
        caravan()
        gate()
        wild_edge()
        OUT.mkdir(exist_ok=True,parents=True)
        records=[export(name,group) for name,group in sorted(g.groups.items())]
        (OUT/'manifest.json').write_text(json.dumps(records,indent=2)+'\n',encoding='utf-8')
    finally:
        g.groups=prior[0]
        g.R.setstate(prior[1])

if __name__=='__main__':
    main()
