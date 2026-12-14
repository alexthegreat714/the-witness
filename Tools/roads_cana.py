"""Cana's family courts, vineyard and village press. Bake locally, no editor needed.

Local x points east down to the Magdala road, y toward Tiberias. The shared
district importer places these meshes at the Cana origin. All lengths in cm.
"""
import json
import struct
from collections import defaultdict
from pathlib import Path
from math import sin,cos,pi,tau,hypot
import galilee_model as g
from banks_lane import basket, ring

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT/'ArtSource/Roads/Cana'
MAT = '/Game/FirstCatch/Finish/Near/Surfaces/M_'
OLD = '/Game/Galilee/Surfaces/M_'
MATERIAL = {
    'Stone': MAT+'Masonry','Plaster': MAT+'Limewash',
    'Block': MAT+'Masonry','Wood': MAT+'Timber','Roof': OLD+'Mud',
    'Braid': OLD+'Reed','Cloth': MAT+'Canvas','Pigment': MAT+'Talus',
    'Garden': MAT+'Orchard','Bark': OLD+'Bark','Pot_Mud': OLD+'Mud',
    'Chalk': MAT+'Limewash','Kitchen': OLD+'Mud','Lugs': MAT+'Timber',
}
r,pick,tint=g.r,g.pick,g.tint
box,patch,tube,cord,stone,quad=g.box,g.patch,g.tube,g.cord,g.stone,g.quad
LIME=(.96,.82,.596)
GOLD=(.87,.443,.086)
IVORY=(.99,.951,.811)
TIMBER=(.64,.426,.242)
SAND=(.79,.68,.49)
RUST=(.67,.081,.036)
DYE=(.136,.288,.351)
GRAPE=(.132,.046,.102)
INK=(.061,.032,.015)
HERB=(.115,.168,.027)

# NPC stands, yaw degrees. Also checked against the baked collision data.
TALK=[(1420,236,-90),(1060,-235,90),(-1110,242,-90)]
CROWD=[(920,-665,25),(1360,-780,132),(620,672,20),(-830,-460,-90),
       (-1830,525,35),(-242,1645,0)]
TREES=[(2870,-451,595),(2720,653,492),(398,-1800,483),(2214,1452,490),
       (-574,-1910,524),(-2860,-477,562),(-2950,610,480),(-2895,1560,475),
       (-471,2850,593),(3086,3050,600)]

def beam(a,b,w=5,c=TIMBER):
    tube('Wood',a,b,w,w*.91,c,8)
    for x,y,z in (a,b):
        stone('Wood',(x,y,z),(w,w,w),tint(c,.67),5,.68)

def house(x,y,w,d,h,side,upper=False,style=0):
    """Side is +1 for a south wall open to increasing Y, otherwise -1."""
    front=y+side*d/2
    tone=tint(pick([LIME,IVORY,(.91,.676,.475)]),r(.63,.96))
    foundation=r(58,105)
    box('Stone',(x,y,foundation*.5-4),(w,d,foundation+16),tint(SAND,r(.58,.9)),tile=215)
    box('Plaster',(x,y,(h+foundation)*.5),(w+4,d+4,h-foundation),tone,tile=220)
    box('Roof',(x,y,h+8),(w+22,d+22,21),tint(SAND,.8),tile=190)
    for sign in (-1,1):
        box('Stone',(x+sign*(w*.5-11),y,h+36),(23,d,39),tint(LIME,.88),tile=183)
        box('Stone',(x,y+sign*(d*.5-11),h+36),(w-48,23,39),tone,tile=182)
    for i in range(int(w/59)):
        xx=x+(i+.5)*w/int(w/59)-w*.5
        beam((xx,front-side*12,h-9),(xx,front+side*r(22,38),h-8),r(6,9))
    # Bulging foundation in alternating lengths, ashlar at the corners.
    for row in range(3):
        count=int(w/r(57,71))
        for i in range(count):
            sw=w/count
            xx=x-w/2+(i+.5)*sw
            stone('Block',(xx,front+side*4,(row+.39)*foundation/3),
                  (sw*.527,10,foundation*.195),tint(LIME,r(.39,.89)),6,.38)
    for ex in (-1,1):
        for i in range(int(h/40)):
            k=r(17,33)
            box('Block',(x+ex*(w/2-k*.5+5),front-side*13,19+40*i),
                (k+9,42,38),tint(LIME,r(.66,.91)),tile=148)
    # East-facing secondary openings visible as the player rounds each corner.
    for level in ((148,h-94) if h>422 else (154,)):
        for offset in (-.22,.22):
            xx=x+w/2+4;yy=y+d*offset
            box('Wood',(xx,yy,level),(5,49,78),INK)
            for i in (-1,1):box('Block',(xx+3,yy,level+43*i),(19,66,10),SAND)
            for k in range(3):tube('Wood',(xx+5,yy-14+k*14,level-39),(xx+5,yy-14+k*14,level+39),1.8,c=TIMBER,n=5)
    # Front door with two recessed leaves and a lintel.
    xx=x-w*.174
    box('Wood',(xx,front+11*side,100),(135,11,202),INK)
    for i in range(9):
        box('Wood',(xx-52+i*13,front+side*18,98),(12,5,193),tint(TIMBER,r(.5,1.15)),tile=90)
    for sign in (-1,1):
        box('Block',(xx+73*sign,front+side*13,102),(22,26,211),tint(LIME,.8))
        box('Wood',(xx,front+side*23,104+sign*60),(112,7,10),tint(TIMBER,.88))
    box('Wood',(xx,front+side*16,216),(184,33,21),tint(TIMBER,.8))
    box('Block',(xx,front+side*31,5),(158,58,14),SAND)
    for k in range(2 if w>720 else 1):
        xx=x+w*.27+k*112
        box('Wood',(xx,front+6*side,166),(70,12,83),INK)
        for a in (-1,1):
            box('Block',(xx,front+side*9,166+a*45),(84,24,10),SAND)
        for i in range(-2,3):
            tube('Wood',(xx+13*i,front+side*14,125),(xx+13*i,front+side*14,207),1.8,c=TIMBER,n=5)
    if style:
        cut=RUST if style==1 else DYE
        for hh in (h-57,h-68):
            box('Plaster',(x,front+side*4,hh),(w-44,3,6 if hh==h-57 else 3),cut,tile=150)
    if upper:
        # Offset roof chamber and a timber ladder.
        ax=x-.115*w;ay=y-side*d*.17
        box('Plaster',(ax,ay,h+140),(w*.69,d*.62,251),tint(tone,r(.74,.97)),tile=206)
        box('Roof',(ax,ay,h+275),(w*.69+26,d*.62+23,25),SAND)
        for k in (-1,1):
            box('Wood',(ax+k*w*.155,ay+side*(d*.31+3),h+149),(76,8,106),INK)
            box('Block',(ax+k*w*.155,ay+side*(d*.31+4),h+208),(96,19,14),LIME)
            box('Block',(ax+k*w*.155,ay+side*(d*.31+4),h+90),(96,28,14),LIME)
        xx=x+w*.384
        if abs(front+side*140)>212:
            for a in (-1,1):
                beam((xx+29*a,front+side*135,-3),(xx+29*a,front+side*5,h+112),4)
            for j in range(int((h+114)/30)):
                zz=20+j*30;yy=front+side*(135-130*zz/(h+112))
                tube('Wood',(xx-32,yy,zz),(xx+32,yy,zz),2.9,c=tint(SAND,.8))
        for j in range(8):
            ox=ax+w*(j-3.5)*.077
            beam((ox,ay+side*d*.285,h+257),(ox,ay+side*(d*.31+24),h+257),6)
    else:
        # Roof drying screens and sun-dried fodder.
        for k in range(4):
            box('Braid',(x-w*.28+k*49,y,h+26),(43,147,17),tint(SAND,r(.56,1.06)),r(-.12,.12))

def settle():
    # The meeting street remains open on both axes. Vary plot, frontage and
    # roof line so each bend has a different silhouette.
    for row in [
        (1320,-1660,1550,592,328,1,True,1),
        (2070,-788,504,806,307,1,False,2),
        (2932,-1444,827,704,282,1,False,0),
        (1572,-2715,1205,668,298,1,False,0),
        (2620,-2901,749,758,339,1,True,2),
        (1208,1474,1280,615,279,-1,False,0),
        (2780,1815,735,589,324,-1,True,0),
        (1021,2680,1096,652,318,-1,True,1),
        (2161,2798,906,690,291,-1,False,0),
        (-1046,-1181,1108,595,301,1,True,2),
        (-2044,-701,600,599,264,1,False,1),
        (-2873,-1621,856,721,316,1,False,0),
        (-1438,-2517,1124,695,282,1,False,0),
        (-2831,-2744,915,622,334,1,True,0),
        (-1329,3025,910,634,282,-1,False,1),
    ]:house(*row)

def lathe(mat,x,y,z,profile,col,angle=24):
    # Revolve each course separately to keep the lip sharply cut.
    for i,((a,ra),(b,rb)) in enumerate(zip(profile,profile[1:])):
        k=tint(col,.55 if i>=len(profile)-3 else r(.84,1.))
        def section(u,v):
            s=ra+(rb-ra)*v
            return x+s*cos(tau*u),y+s*sin(tau*u),z+a+(b-a)*v,u*2,(a+(b-a)*v)/82,k
        patch(mat,angle,1,section)

def stonejar(x,y,h):
    # Thick turned limestone vessels, broad upper handles and a shadowed interior.
    tone=tint(IVORY,r(.69,.92))
    shape=[(0,25),(5,26),(10,24),(36,32),(63,34),(72,32),(82,22),(85,20),(88,23),(93,22),(93,17),(87,16),(56,25),(48,.65)]
    lathe('Chalk',x,y,0,[(a*h/93,b*h/93) for a,b in shape],tone,30)
    for j in (8,11,54,57,79):
        s=next(ra+(rb-ra)*(j-a)/(b-a) for (a,ra),(b,rb) in zip(shape,shape[1:]) if a<=j<=b)
        ring(x,y,h*j/93,h*s/93,.68,tint(tone,.74),'Chalk',24)
    for k in (-1,1):
        cord('Chalk',[(x+k*h*(.23+.131*t+.085*sin(pi*t)),y,h*(.885-.295*t)) for t in [j/8 for j in range(9)]],4.5,tone,8)

def grapevine(x,y,h,arm,j,trellis=False):
    # Thick, bent trunk, knuckles at each fork, leafy shoots and fruit.
    s=1 if j%2==0 else -1
    p=(x+3*s,y+2,h*.47)
    q=(x-7*s,y-4,h*.79)
    a=(x,y,h)
    tube('Bark',(x,y,-6),p,6.5,4.3,TIMBER,7)
    tube('Bark',p,q,4.5,3.5,TIMBER,7)
    tube('Bark',q,a,3.5,3,TIMBER,7)
    for side in (-1,1):
        pts=[(x+arm*side*t,y+9*sin(t*5),h+10*sin(t*pi)) for t in [i*.2 for i in range(6)]]
        cord('Bark',pts,2.3,TIMBER,5)
        for branch in range(9):
            t=(branch+.42)/9
            base=(x+arm*t*side,y+9*sin(5*t),h+9*sin(t*pi))
            tside=(-1)**branch
            end=g.plus(base,(r(-17,24),tside*r(24,63),r(-25,36)))
            tube('Bark',base,end,.8,.23,tint(HERB,.78),4)
            leafcol=pick([HERB,(.08,.135,.023),(.21,.29,.059),(.276,.22,.04),(.112,.196,.061)])
            for i in range(9):
                ang=branch*1.85+i*2.3
                root=tuple(c+(d-c)*i/8 for c,d in zip(base,end))
                dx,dy,dz=cos(ang),sin(ang),r(-.85,.95)
                length=r(13,25)
                start=g.plus(root,(3*dx,3*dy,1.4))
                col=tint(leafcol,r(.52,1.24))
                # Three light-catching lobes.
                for da,sz in ((-.61,.74),(0.,1.),(.61,.74)):
                    if i%2 and da!=0.:continue
                    rt=ang+da
                    g.blade('Garden',start,(cos(rt)*length*sz,sin(rt)*length*sz,dz*length*sz),length*.33,col,rt)
            if branch==2 and (trellis or j%5==0):
                for k in range(13):
                    radius=5.3-4.6*k/13;ang=k*2.41
                    stone('Pigment',g.plus(base,(radius*cos(ang),radius*sin(ang),-7-k*1.45)),
                          (2.74,2.77,3.42),tint(GRAPE,r(.55,1.3)),5,.93)

def canopy(x,y,w,d,h):
    # Indigo striped cloth beneath a vine arbor. Drapes have real thickness at
    # the tasselled hem, and a line of clay lamps hangs above the tables.
    for a in (-1,1):
        for b in (-1,1):
            xx=x+a*w/2;yy=y+b*d/2
            beam((xx,yy,-4),(xx,yy,h+25),8)
            for i in range(4):ring(xx,yy,h-7+i*3,8,1.3,LIME,'Braid',10)
            for dx,dy in [(-a*46,0),(0,-b*46)]:beam((xx,yy,h-50),(xx+dx,yy+dy,h),4)
        beam((x-w/2-20,y+a*d/2,h),(x+w/2+20,y+a*d/2,h),8)
        beam((x+a*w/2,y-d/2-24,h),(x+a*w/2,y+d/2+24,h),6)
    def sail(u,v):
        xx=x+(u-.5)*w
        yy=y+(v-.5)*d
        return xx,yy,h+8-26*sin(v*pi)-17*sin(u*pi)+2.4*sin(u*97+3*v)+sin(u*146)
    patch('Cloth',95,12,sail,IVORY,(w/99,d/109))
    for l in (.034,.056,.081,.902,.93,.959):
        for dz in [-1.4,1.4]:
            patch('Cloth',3,12,lambda u,v:g.plus(sail(l+.013*u,v),(0,0,dz)),RUST)
    for i in range(13):
        xx=x+(i/12-.5)*w
        beam((xx,y-d/2-33,h+14),(xx,y+d/2+25,h+14),4.2)
    for i in range(8):
        t=i/7;xx=x+(t-.5)*w;yy=y+d/2
        grapevine(xx,yy,h+23,63,i,True) if i in (0,7) else None
    for j in range(2):
        length=w*.44
        xx=x+(2*j-1)*w*.267
        def header(u,v):
            bend=sin(u*pi)
            return xx+(u-.5)*length,y+d/2+8+4*sin(u*36+v*.3),h-36*bend-v*(54+8*bend)
        patch('Cloth',48,7,header,DYE if j==0 else RUST,(3.4,.59))
        for z in (.14,.65,.78):
            patch('Cloth',48,2,lambda u,v:g.plus(header(u,z+v*.035),(0,1,0)),LIME)
        for k in range(50):
            a=header(k/50,1)
            tube('Braid',a,g.plus(a,(1.5,3,r(-18,-9))),.9,c=tint(LIME,r(.53,1)),n=4)
    for j in range(3):
        yy=y+(j-1)*d*.32
        def rope(t):
            return x+(t-.5)*w,yy,h-23-48*sin(pi*t)
        cord('Braid',[rope(i/17) for i in range(18)],1.4,LIME,4)
        for k in range(5):
            xx,yp,top=rope((k+.5)/5)
            tube('Braid',(xx,yp,top),(xx,yp,top-21),.62,c=LIME,n=4)
            lathe('Kitchen',xx,yp,top-32,[(0,3),(9,10),(12,10),(12,7),(6,.9)],GOLD,12)

def table(x,y):
    width=283;depth=94
    for a in (-1,1):
        for b in (-1,1):beam((x+a*118,y+b*32,-2),(x+a*118,y+b*32,53),5)
    for i in range(6):
        box('Lugs',(x,y+(i-2.5)*depth/6,58),(width,depth/6-.7,7),tint(TIMBER,r(.62,1.)))
    for j in range(2):
        xx=x+68*(2*j-1)
        box('Cloth',(xx,y,62),(94,98,1),IVORY if j else RUST)
        for s in (-1,1):
            def fall(u,v):
                return xx+(u-.5)*94,y+s*(48+v*3+2*sin(u*33+v*.58)*v),63-39*v+3*sin(4*u)*v
            patch('Cloth',38,6,fall,IVORY if j else RUST)
            patch('Cloth',38,1,lambda u,v:g.plus(fall(u,.79+.06*v),(0,s*1.2,0)),DYE if j else GOLD)
        for k in (-1,1):
            lathe('Kitchen',xx+12*k,y+27*k,62,[(0,6),(2,8),(9,14),(10,13),(3,6),(2,.5)],tint(LIME,r(.42,1.)),17)
        for n in range(4):stone('Pigment',(xx-28+4*n,y+6,65+n*2.5),(15,10,3),tint(GOLD,r(.58,.92)),8)
        g.jar(xx+36,y-4,62,35)

def wedding():
    canopy(1120,-837,830,654,295)
    for j in (0,1):
        table(886+j*451,-975)
        basket(810+j*465,-1105,0,24,35,pick((GOLD,RUST)))
        for i in range(3):stonejar(611+j*690+91*i,-342+r(-18,16),r(81,106))
    # Low benches, knotted cushions and an open walk into the court.
    for x in (879,1330):
        for off in (-97,97):
            yy=-975+off
            box('Wood',(x,yy,23),(277,43,7),TIMBER)
            for d in (-1,1):box('Wood',(x+d*116,yy,9),(11,37,25),TIMBER)
            for k in range(4):stone('Cloth',(x+68*(k-1.5),yy,32),(31,24,8),tint(pick((DYE,RUST,LIME)),r(.58,1)),8,.51)
    for i in range(4):
        x=1176+33*i
        lathe('Kitchen',x,-680,-1,[(0,16),(6,24),(10,25),(9,22),(3,.7)],tint(LIME,r(.45,.72)),18)
    # Off to the side, stacked trays and water for the foot washing.
    for j in range(3):g.jar(1657,-1135+j*74,-1,r(52,83),tint(TIMBER,r(.58,1.)))

def winepress():
    # Rock-hewn basin, a cut channel and a lower collecting vat; residue at the drain.
    x,y=1250,652
    box('Stone',(x,y,27),(436,381,58),SAND,tile=173)
    box('Chalk',(x,y,59),(420,364,12),tint(SAND,.74))
    for yy in (-185,185):box('Stone',(x,y+yy,77),(446,25,44),LIME)
    box('Stone',(x+208,y,77),(27,364,44),LIME)
    for k in (-1,1):box('Stone',(x-207,y+98*k,77),(25,158,44),LIME)
    # Access steps double as a work station.
    for j in range(4):
        box('Stone',(1532+39*j,y,41-12*j),(44,148,90-24*j),tint(SAND,.81))
    lathe('Stone',880,y,-4,[(0,81),(60,87),(64,84),(64,60),(24,56),(18,.8)],LIME,32)
    lathe('Pigment',880,y,17,[(0,57),(.4,.6)],GRAPE,22)
    box('Block',(985,y,54),(130,36,11),SAND)
    for side in (-1,1):
        box('Block',(985,y+16*side,64),(130,9,16),LIME)
    for i in range(265):
        t=r(0,tau);d=r(0,123)
        stone('Pigment',(x+10+d*cos(t),y+d*sin(t),66+r(0,6)),(3,3,3),tint(GRAPE,r(.54,1.04)),5,.96)
    for a,b in [(1150,349),(1820,362),(1840,441),(1754,387)]:basket(a,b,-1,28,43,GRAPE)
    for i in range(6):
        g.jar(760+i*90,1081+r(-25,25),-2,r(64,92))
    # Bundles hung for drying on a cedar rail.
    for a in (559,985):beam((a,935,-4),(a,935,237),6)
    beam((525,935,217),(1011,935,217),6)
    for i in range(9):
        a=620+i*38
        h=r(43,117)
        cord('Braid',[(a,941,199),(a,935,223),(a,927,217-h)],1,LIME)
        for j in range(16):
            ang=j*2.4
            stone('Pigment',(a+(11-.6*j)*cos(ang),927+(11-.6*j)*sin(ang),217-h-2*j),(4.4,3.8,4.7),GRAPE,5)

def vineyard():
    # Stakes rise up stepped courses; openings between beds remain accessible.
    for j in range(5):
        y=795+j*343
        x=-1565
        box('Stone',(x,y,-5+j*3),(1954,136,63+j*5),tint(SAND,.63),tile=193)
        box('Roof',(x,y,24+j*5.5),(1900,113,16),(.58,.46,.36),tile=112)
        for i in range(33):
            stone('Block',(x+(i-16)*58,y-65,12+j*2.4),(31,15,19+j*2.6),tint(LIME,r(.39,1)),6,.42)
        h=154+7*j
        for i in range(7):
            xx=x+295*(i-3)
            tube('Wood',(xx,y,-8),(xx+4,y,h+28),4.4,3.4,TIMBER,6)
        beam((x-930,y,h),(x+930,y,h),3)
        for i in range(12):grapevine(x+(i-5.5)*154,y+r(-7,7),h+r(-14,12),78,i+j*12)
    for x,y in [(-892,342),(-955,338),(-1578,369),(-1730,407)]:basket(x,y,-2,27,38,GRAPE)
    for x,y in [(-710,373),(-687,441),(-626,510),(-876,-714),(-755,-731),(-2522,-867)]:
        g.jar(x,y,-2,r(58,85))
    # A small plaster watch shelter behind the last ranks of vine stocks.
    x,y=-2931,2504
    lathe('Stone',x,y,-12,[(0,241),(124,203),(300,184),(326,188),(330,165),(297,162),(291,.41)],LIME,24)
    for i in range(7):
        a=i*tau/7
        beam((x+173*cos(a),y+173*sin(a),296),(x+173*cos(a),y+173*sin(a),564),6)
    lathe('Braid',x,y,557,[(0,234),(16,233),(113,31),(118,4)],SAND,23)
    for i in range(23):
        a=i*tau/23
        tube('Braid',(x+235*cos(a),y+235*sin(a),555),(x+30*cos(a),y+30*sin(a),670),3,2,LIME,4)
    for k in range(3):
        x=-529-155*k
        stone('Block',(x,-327,4),(58,41,29),tint(SAND,r(.42,.92)),9)
    # A second, smaller stall on the corner opposite the press.
    for k in range(3):
        x=-1180-84*k
        g.jar(x,-521,-2,r(65,88))
        g.jar(x,-613,-2,r(46,77))

def wild():
    # Roadside grass occurs at the edges of working areas and around the trunks.
    for x,y,h in TREES+[(2224,629,320),(1933,-312,535),(528,-440,265),
                         (-2370,410,210),(-1547,-407,200),(-1355,2603,421),
                         (2498,-632,220),(458,1268,260),(1906,1173,403)]:
        for k in range(19):
            a=r(0,tau); d=r(28,h*.36)
            xx=x+d*cos(a);yy=y+d*sin(a)
            if min(abs(xx),abs(yy))<253:continue
            s=r(12,44)
            col=pick((HERB,(.28,.22,.07),(.17,.154,.036)))
            for i in range(16):
                an=2.4*i;ln=r(.04,.69)*s
                g.blade('Garden',(xx+r(-8,8),yy+r(-8,8),-2),(ln*cos(an),ln*sin(an),r(.53,1)*s),r(.66,2.04),tint(col,r(.48,1.)),an)
            if k%3==0:
                stone('Block',(xx,yy,.1),(s*.41,s*.32,s*.23),tint(SAND,.72),6)

def export(name,data):
    import numpy as np
    path=OUT/('Cana_'+name+'.bin')
    xyz,uv,col,tri=data
    v=np.column_stack((xyz,uv,col)).astype('<f4')
    t=np.asarray(tri,dtype='<u4')
    assert len(v)<250000 and np.isfinite(v).all()
    assert t.max()<len(v) and v[:,5:].min()>=0 and v[:,5:].max()<=1
    assert np.abs(v[:,:2]).min()>195,(name,v[np.unravel_index(np.abs(v[:,:2]).argmin(),v[:,:2].shape)[0]])
    assert np.abs(v[:,:2]).max()<3600
    a,b,c=v[t,:3].transpose(1,0,2)
    assert (np.linalg.norm(np.cross(b-a,c-a),axis=1)>1.e-6).all(),name
    solid=name in ('Stone','Plaster','Lugs','Chalk')
    if solid:
        # Conservative obstacle check against every triangle bounding box.
        lo,hi=v[t,:3].min(axis=1),v[t,:3].max(axis=1)
        for x,y,_ in TALK+CROWD+TREES:
            blocked=(lo[:,0]<x+35)&(hi[:,0]>x-35)&(lo[:,1]<y+35)&(hi[:,1]>y-35)&(lo[:,2]<190)&(hi[:,2]>4)
            assert not blocked.any(),(name,x,y,lo[blocked][0],hi[blocked][0])
    assert (ROOT/'Unreal/Content'/(MATERIAL[name][6:]+'.uasset')).is_file()
    with path.open('wb') as out:
        out.write(struct.pack('<II',len(v),len(t)))
        v.tofile(out); t.tofile(out)
    assert path.stat().st_size==8+32*len(v)+12*len(t)
    print(path.stem,len(v),len(t),flush=True)
    return dict(name=path.stem,file=path.name,material=MATERIAL[name],collision=solid)

def bake():
    OUT.mkdir(exist_ok=True,parents=True)
    g.R.seed(710293)
    g.groups.clear()
    settle()
    wedding()
    winepress()
    vineyard()
    wild()
    print(sum(len(a[3]) for a in g.groups.values()),'triangles',flush=True)
    manifest=[export(name,data) for name,data in sorted(g.groups.items())]
    (OUT/'manifest.json').write_text(json.dumps(manifest,indent=2)+'\n',encoding='utf8')
    print('Validated cross, 9 NPCs, 10 trees and',len(manifest),'layers.')

if __name__=='__main__':bake()
