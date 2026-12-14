"""Tiberias in local centimetres. The porticoes, yard and street are original designs.

The two open axes are the through roads. The palace colonnade and central
courtyard are traversable. Only structural meshes block the character.
Run this module from Tools with desktop Python. No renderer required.
"""
import json
from pathlib import Path
from math import sin, cos, tau, pi, hypot
import struct
import galilee_model as g
import banks_lane as lane

OUT=Path(__file__).resolve().parents[1]/'ArtSource/Roads/Tiberias'
OLD='/Game/Galilee/Surfaces/M_'
NEAR='/Game/FirstCatch/Finish/Near/Surfaces/M_'
MATERIALS={
    'Walls':NEAR+'Masonry','Cuts':NEAR+'Masonry','Drums':NEAR+'Limewash',
    'Render':NEAR+'Limewash','Patio':OLD+'Ashlar','Plaster':NEAR+'Limewash',
    'Wood':NEAR+'Timber','Posts':NEAR+'Timber','Braid':OLD+'Reed',
    'Pot_Mud':OLD+'Mud','Cloth':NEAR+'Canvas','Pigment':NEAR+'Talus',
    'Bark':OLD+'Bark','Foliage':NEAR+'Orchard','Brick':OLD+'Mud',
}
SOLID={'Walls','Posts','Patio','Drums','Render'}
ACTORS=[(265,-1190),(-980,260),(1020,262),(265,-1720),(-310,-2160),
        (-790,-360),(-1760,290),(-275,1470),(1520,310)]
TREES=[(-355,490),(422,720),(1650,890),(-420,-840),(-1660,-564),
       (-2240,343),(1790,-413),(-330,2500),(-2670,-2870),(1620,-2895)]
r,pick,tint=g.r,g.pick,g.tint
quad,box,patch,stone,cord,tube=g.quad,g.box,g.patch,g.stone,g.cord,g.tube
CHALK=(.96,.91,.79)
TAN=(.76,.66,.52)
DARK=(.16,.128,.102)
UMBER=(.57,.307,.14)
CINNABAR=(.53,.062,.025)
GOLD=(.85,.47,.083)
TEAL=(.044,.207,.225)
LAPIS=(.041,.129,.25)
WINE=(.36,.038,.039)
IVORY=(.94,.83,.57)
MOSS=(.07,.116,.038)
CLAY=(.85,.42,.22)

def block(m,x1,x2,y1,y2,z1,z2,c=CHALK,tile=189):
    assert x2>x1 and y2>y1 and z2>z1
    box(m,((x1+x2)*.5,(y1+y2)*.5,(z1+z2)*.5),(x2-x1,y2-y1,z2-z1),c,tile=tile)

def rod(a,b,radius,shade=UMBER,m='Wood',n=9):
    tube(m,a,b,radius,radius*.92,shade,n)
    for q in [a,b]:
        stone('Wood',q,(radius*.97,)*3,tint(shade,.92),5,.6)

def panel(m,x,y,z,w,h,c,tex=105):
    quad(m,(x-w*.5,y,z),(x+w*.5,y,z),(x+w*.5,y,z+h),(x-w*.5,y,z+h),c,(w/tex,h/tex))

def wrap(x,y,z,key,width=8):
    for i in range(4):
        lane.ring(x,y,z+2.2*i,width+1,1.2,tint(IVORY,r(.44,.85)),key,11)

def blocks(x1,x2,y1,y2,z,n,dy=41,face=-1,ash=CHALK):
    # Thin worn faces have a standing raised margin and irregular, inset joints.
    depth=y2-y1
    block('Walls',x1,x2,y1,y2,z,z+n*dy,tint(ash,.60),260)
    for row in range(n):
        x=x1
        while x<x2-.01:
            w=min(x2-x, r(38,63) if row%2 and x==x1 else r(75,128))
            if x2-x-w<39:w=x2-x
            h=dy-r(1.4,2.6)
            shade=tint(ash,r(.68,1.05))
            y=(y1 if face==-1 else y2)+face*r(1.5,3.5)
            box('Cuts',(x+w*.5,y,z+dy*(row+.5)),(w-1.4,9,h),shade,tile=204)
            box('Cuts',(x+w*.5,y+face*4.6,z+dy*(row+.5)),(w-10,5,h-8),tint(shade,r(.83,.99)),tile=r(90,202))
            x+=w

def shaft(x,y,z,h=465,done=1.0):
    # Moulded torus base, subtly curved shaft and a flared beaded capital.
    box('Drums',(x,y,z+10),(90,90,20),TAN)
    def shape(a,b,ra,rb,c,n=22):
        tube('Drums',(x,y,z+a),(x,y,z+b),ra,rb,c,n,204)
    for a,b,ra,rb in ((19,24,41,42),(24,30,42,36),(30,36,36,32),(36,40,34,37),(40,44,37,34)):
        shape(a,b,ra,rb,tint(CHALK,.89))
    segments=7
    for i in range(round(segments*done)):
        a,b=i/segments,(i+1)/segments
        u,v=44+(h-106)*a,44+(h-106)*b
        rad=lambda t:34-8*t+2.5*sin(pi*t)
        shape(u,v,rad(a),rad(b),tint(CHALK,r(.80,1.00)),24)
        shape(v-1.6,v,rad(b)+.21,rad(b)+.3,tint(TAN,.80),24)
    if done<1:
        box('Cuts',(x,y,z+v-1),(36,36,3),TAN)
        return
    for a,b,ra,rb,col in ((-62,-58,26,27,CHALK),(-58,-53,28,32,IVORY),
                          (-53,-49,32,28,CHALK),(-49,-35,28,29,CHALK),
                          (-35,-24,29,36,CHALK),(-24,-18,36,40,TAN)):
        shape(h+a,h+b,ra,rb,col)
    for i in range(16):
        a=tau*i/16
        stone('Cuts',(x+31*cos(a),y+31*sin(a),z+h-30),(4.5,4.5,9),IVORY,5)
    box('Drums',(x,y,z+h-13),(81,81,10),TAN)
    box('Drums',(x,y,z+h-4),(89,89,8),CHALK)

def cornice(x,y,z,length,side=False):
    def piece(a,b,c,w,d,h,col,m='Cuts'):
        p=(x+b,y+a,z+c) if side else (x+a,y+b,z+c)
        box(m,p,(d,w,h) if side else (w,d,h),col,tile=204)
    for i,(v,h,w,shade) in enumerate(((14,28,83,CHALK),(32,8,92,TAN),(51,30,88,CINNABAR),
                                        (69,8,101,IVORY),(86,11,117,CHALK),(96,9,131,TAN))):
        piece(0,0,v,length+max(0,w-83),w,h,shade,'Plaster' if i==2 else 'Cuts')
    count=int(length/28)
    for j in range(count):
        pt=length*((j+.5)/count-.5)
        piece(pt,0,77,15,109,13,IVORY)
        if j%2==0:
            piece(pt,-45,51,14,6,23,TAN)
            piece(pt,-49,51,5,4,18,GOLD,'Pigment')
    for k in range(int(length/51)):
        pt=length*((k+.5)/int(length/51)-.5)
        piece(pt,0,108,15,136,15,CLAY,'Brick')

def standard(x,y,z,width,length,col):
    # Dyed shop cloth suspended from an ash rod. Folded stripes follow the cloth body.
    rod((x-width*.58,y,z),(x+width*.58,y,z),3.7)
    def point(u,v):
        f=3*sin(36*u+v*4)+2*sin(17*u+v*6)
        return (x+width*(u-.5)+6*sin(1.5*v),y+f-7*v**3,z-v*length-4*sin(pi*u)+f*v)
    patch('Cloth',36,11,point,col,(1.15,2.4))
    for a,w,shade in [(.066,.032,IVORY),(.741,.020,IVORY),(.802,.076,GOLD),(.91,.019,IVORY)]:
        patch('Cloth',36,1,lambda u,v:g.plus(point(u,a+w*v),(0,-1.1,0)),shade)
    for i in range(19):
        p=point((i+.5)/19,1)
        cord('Braid',[p,g.plus(p,(1,-2,-r(8,17)))],1.1,IVORY,4)

def door(x,y,z,width,height,detail=True):
    # Negative-Y frontage, planked double shutter with handles and cross battens.
    panel('Wood',x,y,z,width,height,DARK)
    count=12 if detail else 7
    for i in range(count):
        xx=x+width*((i+.5)/count-.5)
        box('Wood',(xx,y-4,z+height*.5),(width/count-1,6,height),tint(UMBER,r(.46,.94)),tile=145)
    for s in [-1,1]:
        box('Cuts',(x+s*(width*.5+10),y-4,z+height*.5),(20,28,height),TAN)
        for dz in [.1,.73,.94]:
            box('Wood',(x+s*width*.249,y-10,z+height*dz),(width*.485,7,10),UMBER)
            if detail:
                for t in [-1,1]:
                    stone('Pigment',(x+s*width*.249+width*.19*t,y-14,z+height*dz),(2.1,1.9,2.1),DARK,5)
        if detail:
            xh=x+s*15;zh=z+height*.46
            box('Pigment',(xh,y-9,zh+7),(10,4,16),DARK)
            cord('Pigment',[(xh+7*cos(i*tau/17),y-17,zh+7*sin(i*tau/17)) for i in range(18)],1.45,GOLD,6)
    box('Cuts',(x,y-8,z+height+12),(width+64,40,25),CHALK)

def court():
    # Shallow risers and a colonnaded walk. Center of the court stays open to the sky.
    for i in range(5):
        block('Patio',-3010,-575,429+42*i,471+42*i,-8,15*(i+1),tint(CHALK,.83+i*.03))
    block('Patio',-3010,-575,639,2210,-8,75,TAN)
    for x in [-2910,-650]:
        for y in (749,1100,1451,1802):shaft(x,y,75)
        cornice(x,1275,540,1134,True)
    for i in range(1,7):
        x=-2910+2260*i/7
        shaft(x,749,75)
    cornice(-1780,749,540,2350)
    for i in (0,2,4,6):
        x=-2910+2260*(i+.5)/7
        standard(x,694,581,96,226,WINE if i in (0,6) else TEAL)
    for i in range(33):
        x=-1780+70*(i-16)
        box('Wood',(x,870,615),(14,428,21),DARK,tile=90)
    block('Brick',-3000,-558,659,1093,630,645,CLAY)
    for x in (-2910,-650):
        box('Brick',(x,1622,641),(180,1078,16),CLAY)
        for j in range(15):box('Wood',(x,1090+j*73,620),(204,14,25),UMBER)
    # A raised painted audience hall, court mosaic, clerestory light slots.
    block('Render',-3020,-548,2075,3310,-12,736,CHALK,305)
    blocks(-3027,-541,2022,2074,70,4,46,ash=TAN)
    block('Plaster',-3024,-545,2056,2076,253,548,CHALK)
    for z,h,c in [(256,55,CINNABAR),(316,7,GOLD),(518,26,WINE)]:
        box('Plaster',(-1785,2051,z+h*.5),(2478,13,h),c)
    for x in [-2834,-2480,-2115,-1455,-1090,-725]:
        box('Cuts',(x,2014,385),(71,95,643),CHALK)
        box('Cuts',(x,2014,705),(109,116,46),TAN)
    door(-1785,1998,75,338,385)
    for i in range(9):
        x=-2845+265*i
        panel('Wood',x,2068,585,119,79,DARK)
        for j in range(4):box('Wood',(x+(j-1.5)*24,2060,624),(5,9,81),UMBER)
        box('Cuts',(x,2054,583),(136,29,11),TAN)
    cornice(-1785,2045,730,2500)
    block('Brick',-3070,-500,2020,3350,735,761,TAN)
    block('Render',-2710,-1012,2410,3250,748,986,CHALK)
    for z,h,c in [(790,9,CINNABAR),(933,21,TEAL),(974,36,TAN)]:
        box('Plaster',(-1861,2828,z),(1745,891,h),c)
    for i in range(7):
        x=-2540+226*i
        panel('Wood',x,2407,830,82,66,DARK)
        box('Cuts',(x,2404,903),(111,25,12),TAN)
    for i in range(-5,6):
        for j in range(-3,4):
            x,y=-1780+85*i,1450+85*j
            box('Plaster',(x,y,76),(83,83,1.8),CHALK)
            box('Plaster',(x,y,77.3),(54,54,1.2),TEAL if (i+j)%2==0 else CINNABAR,pi/4)
            box('Plaster',(x,y,78),(28,28,.55),IVORY,pi/4)
    # Bench height at the sheltered side walls.
    for x in [-2750,-814]:
        for y in (1200,1630):
            box('Walls',(x,y,112),(62,259,15),CHALK)
            for s in [-1,1]:box('Walls',(x,y+s*98,89),(48,36,33),TAN)

def stack(x,y,n,bearing=0):
    # Sawn blocks with relief bosses, spacer rails and measuring cords.
    for k in range(n):
        h=k*52
        for sign in (-1,1):
            p=g.plus((x,y,h+4),g.rot((56*sign,0,0),bearing))
            box('Wood',p,(11,98,8),UMBER,bearing)
        angle=bearing+r(-.03,.03)
        col=tint(TAN,r(.66,1.09))
        box('Walls',(x,y,h+30),(159,79,44),col,angle)
        for sign in (-1,1):
            p=g.plus((x,y,h+30),g.rot((0,sign*40,0),angle))
            box('Cuts',p,(140,7,35),tint(col,.87),angle)
    for u in [-45,45]:
        line=[g.plus((x,y,n*52),g.rot((u,y1,z1),bearing)) for y1,z1 in ((-45,-65),(-45,2),(45,2),(45,-63))]
        cord('Braid',line,1.25,DARK)

def pole(x,y,h):
    rod((x,y,-12),(x,y,h),7.5,UMBER,'Posts')

def gantry():
    # Timber frames, plank ends and handmade lashings around three unfinished bays.
    for y in [-2410,-2120,-1830,-1540,-1250,-960]:
        for x in [442,760]:
            pole(x,y,605)
            for z in [135,276,423,557]:
                wrap(x,y,z-5,'Braid')
        for z in [135,276,423,557]:
            rod((414,y,z),(803,y,z),5.2,TAN)
    for i in range(5):
        a=-2410+i*290
        for x in [442,760]:
            for z in [135,276,423,557]:
                rod((x,a-11,z-6),(x,a+300,z-6),6.0)
            for j in (0,1):
                offset=9 if j==0 else -9
                rod((x+offset,a,12+276*j),(x+offset,a+290,278+276*j),5.5,TAN)
                if i in (1,3):
                    rod((x-offset,a,278+276*j),(x-offset,a+290,12+276*j),4.3)
        for j in [0,1]:
            for lane_id in range(6 if i!=4 else 4):
                zz=(278 if j==0 else 424)+8
                box('Wood',(462+lane_id*38,a+145,zz),(36,r(293,318),7),tint(TAN,r(.48,.89)))
        if i<3:
            for x in [443,759]:
                cord('Braid',[(x,a+290*k/14,593-22*sin(pi*k/14)) for k in range(15)],1.65,IVORY)
    # A ladder resting on the work platform.
    for y in (-818,-863):
        rod((338,y,2),(685,y,324),4,UMBER,'Posts')
    for i in range(13):
        x=363+i*25
        rod((x,-872,22+i*23),(x,-810,22+i*23),3.3,TAN)
    # Cantilever timber derrick and stone sling.
    pole(614,-1780,904)
    rod((516,-1762,613),(1144,-1778,822),13,WINE)
    rod((622,-1783,316),(962,-1770,744),11,TAN)
    rod((623,-1782,847),(1120,-1774,819),7,TAN)
    for y in [-1789,-1767]:
        rod((614,y,899),(939,y,796),7,UMBER)
    for z in [622,822,856]:wrap(614,-1780,z,'Braid',12)
    for z in [786,495]:
        tube('Wood',(1092,-1802,z),(1092,-1752,z),24,c=UMBER,n=22)
        for sign in [-1,1]:
            tube('Pigment',(1092,-1777+sign*24,z),(1092,-1777+sign*27,z),12,c=DARK,n=15)
    for dx in [-22,22]:
        cord('Braid',[(1092+dx,-1778,790),(1092+dx,-1778,493)],2.9,IVORY)
    cord('Braid',[(1092,-1778,809),(817,-1788,686),(602,-1788,618),(590,-1788,175)],2.9,IVORY)
    for sign in [-1,1]:
        for dir in [-1,1]:
            cord('Braid',[(1092,-1777,488),(1092+49*sign,-1777+35*dir,349),
                         (1092+49*sign,-1777+35*dir,298),(1092+49*sign,-1777,296)],2.2,IVORY)
    box('Cuts',(1092,-1777,323),(158,67,51),CHALK)

def yard():
    for i,h in enumerate((1,1,1,.71,.57,.29)):
        shaft(977,-2380+i*347,0,489,h)
    cornice(978,-2034,489,810,True)
    blocks(857,1768,-2744,-2584,0,12,46,1)
    for j in range(5):
        blocks(1243,1434,-2573+j*334,-2242+j*334,0,11-j,46,1)
    gantry()
    for p in [(422,-2876,3,.04),(662,-2932,2,-.17),(379,-715,1,-.11),
              (904,-598,2,.12),(1160,-517,1,.21),(554,-2661,2,pi/2),
              (531,-1103,2,pi/2),(604,-1506,1,.06)]:
        stack(*p)
    # Sectioned fluted decorative mouldings, stacked horizontal column drums.
    for i in range(5):
        y=-1000-84*i
        x=1621+r(-44,44)
        tube('Drums',(x-90,y,39),(x+90,y,39),37,34,CHALK,23)
        for s in [-1,1]:
            cap=x+s*90
            for j in range(22):
                a,b=tau*j/22,tau*(j+1)/22
                rad=37 if s==-1 else 34
                quad('Cuts',(cap,y+3*cos(a),39+3*sin(a)),(cap,y+rad*cos(a),39+rad*sin(a)),
                     (cap,y+rad*cos(b),39+rad*sin(b)),(cap,y+3*cos(b),39+3*sin(b)),TAN,flip=s<0)
            box('Posts',(x+59*s,y,5),(16,80,10),UMBER)
    for j in range(4):
        box('Wood',(672,-778,14+13*j),(329,22,12),tint(TAN,r(.64,.92)),r(-.023,.023))
    # Broken stone fragments cluster near the cut faces, leaving the road bare.
    for x0,y0,n in [(319,-1360,104),(385,-814,55),(685,-2720,97),(1064,-1055,95),(1216,-2380,94)]:
        for j in range(n):
            a,d=r(0,tau),r(5,133)
            xx=x0+cos(a)*d
            if xx<219:continue
            yy=y0+sin(a)*d*1.14
            k=r(1.6,15)*max(.24,1-d/171.)
            stone('Cuts',(xx,yy,k*.21),(k,k*.67,k*.62),tint(TAN,r(.4,1.12)),6,.57)
    # A plumb line and surveyor's triangle laid against the first trestle.
    rod((336,-1357,4),(336,-1357,207),4)
    rod((336,-1245,4),(336,-1245,207),4)
    for i in range(12):
        box('Pigment',(331,-1356,22+14*i),(3,8,1.9),IVORY)
    rod((336,-1400,192),(336,-1200,192),3.5)
    cord('Braid',[(323,-1290,192),(323,-1290,13)],.92,DARK)
    tube('Pigment',(323,-1290,5),(323,-1290,20),.75,5,GOLD,12)
    for i in range(5):
        rod((300,-1440,8+7*i),(479,-1440,7+7*i),3.2)

def stripe(x,y,z,w,d,c):
    for side in [-1,1]:
        xx=x+side*(w/2-8)
        rod((xx,y,-6),(xx,y,z+16),5.5)
        rod((xx,y+d,-7),(xx,y+d,z+55),5.5)
        rod((xx,y,z),(xx,y+d,z+45),4.5)
        if side==-1:rod((xx,y,z),(xx+w,y,z),6.1)
        wrap(xx,y,z-5,'Braid',6)
        wrap(xx,y+d,z+37,'Braid',6)
    def canopy(u,v):
        return x+(u-.5)*w,y+v*d,z+46*v-18*sin(v*pi)-13*sin(u*pi)+2*cos(55*u+1.3*v)
    patch('Cloth',52,11,canopy,c,(w/146,d/146))
    for k in range(9):
        patch('Cloth',3,11,lambda u,v:g.plus(canopy((k+.27+.22*u)/9,v),(0,0,-1.3)),IVORY)
    for i in range(36):
        q=canopy((i+.5)/36,0)
        cord('Braid',[q,g.plus(q,(r(-2,2),0,-r(8,19)))],.68,IVORY,4)

def table(x,y,w,z):
    for sign in [-1,1]:
        for sy in [-1,1]:
            box('Posts',(x+sign*(w/2-9),y+sy*26,z*.48),(9,9,z*.96),UMBER)
        box('Wood',(x,y+sign*27,z-15),(w,8,11),TAN)
    for j in range(-2,3):
        box('Posts',(x,y+j*15,z-2.5),(w+r(-2,2),14.7,5),tint(TAN,r(.47,.79)))
    return z

def payroll():
    x,y=-1130,292
    z=table(x,y,194,86)
    lane.ledger(x+61,y+3,z)
    lane.ledger(x+9,y-15,z)
    for i in range(4):
        xx=x+8+9*i
        tube('Pigment',(xx,y+4,z+5),(xx,y+25,z+5),4.4,c=IVORY,n=12)
        for v in (7,22):
            tube('Braid',(xx,y+v,z+5),(xx,y+v+1.6,z+5),4.65,c=CINNABAR,n=10)
    for i in range(15):
        k=i%5
        xx=x-62+8*k
        yy=y-15+9*(i//5)
        for j in range(1+(i*7)%5):
            stone('Pigment',(xx,yy,z+.7+.9*j),(2.8,2.8,.54),tint(GOLD,r(.4,1.)),8,.54)
    g.jar(x-75,y+16,z,24,CLAY)
    g.jar(-1271,267,-2,82)
    g.jar(-1308,297,-2,77)
    lane.basket(-1334,255,-2,26,32)
    for i in range(3):
        x=-1640+i*42
        box('Wood',(x,274,34),(40,59,70),UMBER)
        for j in (-1,1):
            box('Wood',(x+j*15,274,35),(5,63,74),TAN)
        g.jar(x,274,68,43,tint(CLAY,.81))
    # Unfurled board and a wax seal. A second tally records workers absent from the clerk's list.
    x=-795
    rod((x,380,-3),(x,380,195),5)
    box('Wood',(x,370,132),(114,10,119),TAN)
    panel('Cloth',x,364,86,88,93,IVORY)
    for i in range(8):
        for j in range((i+4)%7+3):
            box('Pigment',(x-34+7*j,362,99+9*i),(1.24,.88,4.5),DARK)
    stone('Pigment',(x+31,361,101),(6,3,6),WINE,10)
    for i in [-1,1]:rod((x,378,41),(x+35*i,329,0),3.1)

def provisions():
    stripe(1172,209,620,352,254,TEAL)
    z=table(1248,314,282,78)
    for xx,f in [(1160,(.48,.06,.022)),(1236,(.17,.24,.026)),(1312,(.76,.43,.047))]:
        lane.basket(xx,314,z,32,25,f)
    for xx,yy,hh in [(1174,439,87),(1230,455,79),(1275,414,74),(1320,476,62),
                     (1372,425,77),(945,447,62),(992,486,81)]:
        g.jar(xx,yy,-1,hh,tint(CLAY,r(.53,1.13)))
    for x in (792,875):
        box('Posts',(x,387,37),(74,74,74),TAN)
        for sy in (-1,1):box('Wood',(x+sy*27,387,37),(9,80,79),UMBER)
        lane.basket(x,387,75,29,27)
    for i in range(3):
        stone('Cloth',(826,244,19+i*32),(72,29,19),tint(IVORY,.67+i*.1),10,.53)
    rod((951,515,228),(1354,515,230),4.6)
    for x in (968,1087,1281):
        standard(x,516,227,87,163,pick((CINNABAR,TEAL,WINE)))

def homes():
    # Smaller shopfronts and domestic rooflines face the work court.
    for idx,(x,y,w,d,h) in enumerate([
        (-2983,-2073,916,966,689),(-1850,-2077,881,919,536),(-780,-2750,719,1027,477),
        (-2982,-990,949,763,356),(-1833,-1441,946,300,389),(-884,-1470,741,781,482),
        (859,1630,720,814,334),(1536,1913,570,788,521),(853,2713,679,866,425),
        (1567,2917,581,938,377),(-3380,1693,351,1497,455)
    ]):
        shade=tint(pick((CHALK,IVORY,TAN)),r(.68,1))
        bx=x-w*.5;by=y-d*.5
        box('Render',(x,y,h*.5-5),(w,d,h+10),shade,tile=263)
        box('Brick',(x,y,h+12),(w+33,d+34,24),tint(CLAY,.8))
        box('Cuts',(x,y,h-15),(w+20,d+14,17),TAN)
        box('Plaster',(x,y,56),(w+7,d+7,112),tint(CINNABAR,.72) if idx%3==0 else tint(TAN,.57))
        for sy in (-1,1):
            box('Plaster',(x,y+sy*(d*.5-12),h+50),(w,24,55),shade)
            box('Plaster',(x+sy*(w*.5-12),y,h+50),(24,d,55),shade)
        if idx!=4:
            door(x-80,by-9,0,119,209,False)
        # Street side door, lintel and high ventilation slots with wooden grids.
        s=1 if x<0 else -1
        xx=x+s*w*.5
        box('Wood',(xx+6*s,y,102),(11,128,206),DARK)
        for n in range(7):box('Wood',(xx+13*s,y+17*(n-3),101),(6,16,201),tint(UMBER,r(.53,.89)))
        for n in (69,159):box('Wood',(xx+19*s,y,n),(6,122,9),TAN)
        box('Cuts',(xx+14*s,y,218),(34,164,25),CHALK)
        for dy in (-1,1):
            yy=y+d*.29*dy
            box('Wood',(xx+s*5,yy,h-113),(9,89,85),DARK)
            for n in range(7):box('Wood',(xx+s*11,yy+(n-3)*11,h-113),(8,4,83),UMBER)
            for n in (-1,1):box('Cuts',(xx+s*8,yy,h-113+n*44),(21,108,9),TAN)
        for i in range(11):
            yy=y+(i-5)*d*.086
            rod((xx-s*12,yy,h-31),(xx+s*r(24,43),yy,h-31),6,TAN)
        if idx in (0,1,2,3,4,5):
            face=y+d*.5
            block('Plaster',bx+8,bx+w-8,face+5,face+13,133,160,CINNABAR)
            for j in range(3):
                xx=x+w*(j-1)*.25
                box('Wood',(xx,face+8,241),(97,11,94),DARK)
                box('Cuts',(xx,face+21,191),(115,29,14),TAN)
                for n in range(6):box('Wood',(xx+14*(n-2.5),face+15,241),(6,8,90),UMBER)
            if idx==3:standard(x,face+48,h-33,124,181,CINNABAR)
        if idx in (0,1,6,9):
            for j in range(4):g.jar(x-121+j*59,y,h+22,r(50,91),tint(CLAY,r(.53,1)))
    for j in range(3):stack(-1185-219*j,-462,1 if j else 2,.07*j)
    # Open-sided roadside shops.
    stripe(-1168,-791,410,412,271,CINNABAR)
    stripe(-2570,-480,530,384,240,TAN)
    for xx,yy in [(-784,-762),(-1472,-791),(-2944,-388),(-1971,-440)]:
        for j in range(4):
            g.jar(xx+j*53,yy+r(-25,25),-1,r(41,84),tint(CLAY,r(.55,.95)))

def greenery():
    # Pockets of ground cover and wildflowers run along the base of walls and trunks.
    sites=[(*p,11) for p in TREES]
    sites.extend([(x,411,6) for x in range(-2910,-602,123)])
    sites.extend([(-463,y,8) for y in range(-2920,-1390,151)])
    sites.extend([(474,y,8) for y in range(1300,3100,157)])
    sites.extend([(x,-573,9) for x in range(-3350,-2510,102)])
    for x,y,n in sites:
        for j in range(n):
            x0=x+r(-63,63);y0=y+r(-51,51)
            if min(abs(x0),abs(y0))<247:continue
            hue=pick((MOSS,(.125,.184,.05),(.28,.23,.09),(.239,.246,.061)))
            hh=r(9,42)
            for k in range(12):
                a=k*2.41+r(-.5,.5);d=r(.26,.82)*hh
                g.blade('Foliage',(x0+r(-8,8),y0+r(-8,8),-1.1),
                    (d*cos(a),d*sin(a),hh*r(.37,1.14)),r(.62,2.64),tint(hue,r(.4,1.2)),a)
            if j%3==0:
                top=x0+5,y0+4,hh*1.33
                tube('Foliage',(x0,y0,0),top,.36,c=MOSS,n=4)
                for n in range(6):
                    a=n*tau/6
                    g.blade('Foliage',top,(cos(a)*3,sin(a)*3,2),1.47,pick([IVORY,GOLD]),a)

def finish_court():
    # Mosaic border and the open peristyle's shallow catchment basin.
    # Narrow parapets protect the water without closing the side walks.
    x,y=-1780,1450
    for a in (-1,1):
        box('Walls',(x,y+172*a,99),(560,27,42),TAN)
        box('Walls',(x+266*a,y,99),(28,323,42),TAN)
        for j in range(-7,8):
            box('Cuts',(x+37*j,y+172*a,122),(36,32,7),tint(CHALK,r(.75,1)))
        for j in range(-4,5):
            box('Cuts',(x+266*a,y+35*j,122),(32,34,7),tint(CHALK,r(.75,1)))
    def pool(u,v):
        xx=x+(u-.5)*512
        yy=y+(v-.5)*320
        ripple=sin(17*u+32*v)*.5+cos(18*v-3*u)*.4
        return xx,yy,105+.74*ripple,u*2,v,tint((.036,.14,.136),.84+.14*ripple)
    patch('Pigment',53,35,pool)
    # The frieze picks up a simplified pomegranate motif above the doorway.
    for j in range(-5,6):
        xx=-1785+43*j
        panel('Plaster',xx,2009,495,42.6,65,TEAL)
        stone('Pigment',(xx,2004,523),(10,4,12),GOLD,9,.95)
        cord('Pigment',[(xx,2002,533),(xx,2001,540),(xx-8,2001,544)],1.25,IVORY,4)
        for a in (-1,1):
            quad('Pigment',(xx,2001,535),(xx+7*a,2001,529),
                 (xx+15*a,2001,539),(xx+8*a,2001,540),IVORY)
    for side in (-1,1):
        x=-1785+side*492
        standard(x,1980,483,175,296,WINE)
        # Planting jars on the top landing.
        x=-1785+side*353
        g.jar(x,1005,74,78,CLAY)
        for j in range(20):
            a=j*2.4
            start=(x+r(-5,5),1005+r(-5,5),145)
            h=r(33,94)
            d=r(20,54)
            end=(x+cos(a)*d,1005+sin(a)*d,145+h)
            tube('Foliage',start,end,.58,c=MOSS,n=4)
            for k in range(9):
                aa=a+k*2.41
                s=tuple(f+(b-f)*k/9 for f,b in zip(start,end))
                g.blade('Foliage',s,(17*cos(aa),17*sin(aa),r(0,11)),4.3,tint(MOSS,r(.7,1.7)),aa)
            for k in range(6):
                aa=k*pi/3
                g.blade('Foliage',end,(5*cos(aa),5*sin(aa),3),2.6,CINNABAR,aa)

def build():
    g.R.seed(238741)
    g.groups.clear()
    court()
    finish_court()
    yard()
    payroll()
    provisions()
    homes()
    greenery()

def export():
    import numpy as np
    OUT.mkdir(exist_ok=True,parents=True)
    manifest=[]
    total=0
    for kind,(xyz,uv,col,tris) in sorted(g.groups.items()):
        if not xyz:continue
        name='Tiberias_'+kind
        base=MATERIALS[kind]
        assert (OUT.parents[2]/'Unreal/Content'/(base[6:]+'.uasset')).is_file(),base
        path=OUT/(name+'.bin')
        vertices=np.column_stack((xyz,uv,col)).astype('<f4')
        faces=np.asarray(tris,dtype='<u4')
        n,t=len(vertices),len(faces)
        assert np.isfinite(vertices).all() and n<250000 and faces.min()>=0 and faces.max()<n
        assert vertices[:,5:].min()>=0 and vertices[:,5:].max()<=1
        a,b,c=vertices[faces,:3].transpose(1,0,2)
        sizes=np.linalg.norm(np.cross(b-a,c-a),axis=1)
        assert sizes.min()>1e-6,(name,sizes.min())
        # No triangle can cross the road on either axis. Check full bounds,
        # rather than only testing its vertices or sampling points.
        lo=np.minimum(np.minimum(a,b),c)
        hi=np.maximum(np.maximum(a,b),c)
        ok=((lo[:,:2]>=195)|(hi[:,:2]<=-195)).all(axis=1)
        assert ok.all(),(kind,lo[~ok][:3],hi[~ok][:3])
        if kind in SOLID:
            for x,y in ACTORS+TREES:
                q=np.array([x,y])
                distance=np.linalg.norm(np.maximum(0,np.maximum(lo[:,:2]-q,q-hi[:,:2])),axis=1)
                mask=(hi[:,2]>2)&(lo[:,2]<193)
                if mask.any():assert distance[mask].min()>=32,(kind,x,y,distance[mask].min())
        with path.open('wb') as f:
            f.write(struct.pack('<II',n,t))
            vertices.tofile(f);faces.tofile(f)
        assert path.stat().st_size==8+n*32+t*12
        total+=t
        print(name,n,t,flush=True)
        manifest.append(dict(name=name,file=path.name,material=base,collision=kind in SOLID))
    (OUT/'manifest.json').write_text(json.dumps(manifest,indent=2)+'\n')
    print(len(manifest),'Tiberias meshes |',total,'triangles | two clear through roads')
if __name__=='__main__':
    build()
    export()
