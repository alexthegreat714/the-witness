"""Western Galilee. A single walkable valley, all coordinates in Unreal centimetres."""
from pathlib import Path
from random import Random
from math import sin,cos,sqrt,pi,hypot
import struct,json
ROOT=Path(__file__).resolve().parents[1]
OUT=ROOT/'ArtSource/Roads/Country'
CENTERS={'Magdala':(0,0,0),'Tiberias':(0,19000,0),'Cana':(-19500,0,680)}
ORIGIN=(0,290000,0)
def smooth(t):
    t=max(0,min(1,t))
    return t*t*(3-2*t)
def line(t,length,amp):
    return amp*sin(2*pi*t/length)*smooth((t-3700)/1700)*smooth((length-3700-t)/1700)
def shore(y):
    return 2450+line(y,19000,430)+smooth((max(-y,y-19000)-3400)/5400)*(2200+1670*sin(.00041*y))
def tracks(x,y):
    return min(abs(x-line(y,19000,425)),abs(y-line(-x,19500,-475)),
               abs(y-19000-line(-x,19500,810)),abs(x+19500-line(y,19000,-680)))
def floor(x,y):
    hill=smooth((-x-4620)/10400)
    upland=680*hill
    shore_d=shore(y)-x
    if shore_d<510:return max(-416,(shore_d-510)*36/510+min(0,shore_d)*.13)
    town=min(max(abs(x),abs(y)),max(abs(x),abs(y-19000)),max(abs(x+19500),abs(y)))
    edge=smooth((town-3620)/1900)
    if edge==0:return upland
    ridge=1-.96*(1-smooth((tracks(x,y)-170)/2250))
    grain=(18*sin(.0019*x+.0022*y)+13*sin(.0041*x-.0031*y)+5*cos(.011*x-.002*y))
    fold=(.55+.16*sin(x*.00094+y*.00058)+.15*cos(y*.00133-x*.0004)+.14*cos(.00159*x+.00113*y))
    wild=smooth((max(-x-23500,abs(y-9500)-13900))/9600)
    rolling=(380+240*hill)*fold*fold
    bluff=1230+1060*fold+310*cos(.00054*y)+152*sin(.0021*y+.0028*x)+90*sin(.006*x-.0045*y)+38*cos(.009*x+.0063*y)
    return upland+edge*smooth((shore_d-510)/850)*(grain*ridge+rolling*ridge+wild*bluff)
def plantings():
    rng=Random(74535)
    r=rng.uniform
    # Town accents. Trees set between specific walls and the line of travel.
    groups={
    'Magdala':([(457,444,830),(1790,795,860),(1740,-940,760),(-408,-2040,985),(-2926,515,890),(-315,2890,940)],
               [(-1846,-512,562),(530,-2520,534),(-1920,1250,512),(1060,2490,506),(-2760,-2810,521)]),
    'Tiberias':([(-355,490,796),(422,720,943),(-420,-840,800),(-2240,343,926),(1790,-413,840),(1620,-2895,920)],
                [(1650,890,530),(-1660,-564,484),(-330,2500,463),(-2670,-2870,540)]),
    'Cana':([],[ (2870,-451,595),(2720,653,492),(398,-1800,483),(2214,1452,490),(-574,-1910,524),(-2860,-477,562),(-2950,610,480),(-2895,1560,475),(-471,2850,593),(3086,3050,600)])}
    for name,sets in groups.items():
        a,b,z=CENTERS[name]
        for i,trees in enumerate(sets):
            for j,(x,y,h) in enumerate(trees):
                yield ('QuayGrove' if i==0 else ('NetshadeGrove' if j%2==0 else 'CourtyardGrove')),x+a,y+b,z-9,h,r(0,360),True
    # Hand-set field boundaries, cultivated orchards and breaks for sightlines.
    for a,b,n,m in [(-5590,4750,4,3),(-14380,2530,4,5),(-18130,12100,5,3),(-8000,13600,4,4),(-17050,17300,4,2),(-21900,-5420,5,2)]:
        for j in range(n):
            for k in range(m):
                x=a+530*j+r(-85,85);y=b+k*640+r(-100,100)
                if tracks(x,y)<290:continue
                yield rng.choice(['NetshadeGrove','CourtyardGrove']),x,y,floor(x,y)-14,r(330,595),r(0,360),False
    for i in range(34):
        y=r(4320,14550)
        x=shore(y)-r(630,1510)
        if tracks(x,y)>235:
            yield rng.choice(['QuayGrove','NetshadeGrove','CourtyardGrove']),x,y,floor(x,y)-10,r(425,824),r(0,360),False
    for route in range(4):
        for i in range(12):
            d=r(3880,15090)
            x,y=routepoint(route,d,rng.choice([-1,1])*r(345,1130))
            if clear(x,y):
                yield rng.choice(['CourtyardGrove','NetshadeGrove']),x,y,floor(x,y)-17,r(304,572),r(0,360),False
    for i in range(69):
        route=i%4; d=r(3890,15015); side=rng.choice((-1,1))
        for j in range(rng.randrange(2,5)):
            x,y=routepoint(route,d+r(-125,125),side*r(235,500))
            if clear(x,y):
                key=rng.choice(['Rosemary','Rosemary','Oleander','Thyme'])
                yield key,x,y,floor(x,y)-6,r(46,115) if key!='Thyme' else r(17,32),r(0,360),False
    for i in range(50):
        y=r(3680,15320);x=shore(y)-r(32,254)
        yield 'Bulrush',x,y,floor(x,y)-6,r(57,145),r(0,360),False
    for i in range(47):
        d=r(4100,14800);side=rng.choice((-1,1));off=r(740,1740)
        for j in range(rng.randrange(3,6)):
            x,y=routepoint(i%4,d+r(-385,385),side*(off+r(-210,210)))
            if shore(y)-x<395 or tracks(x,y)<420:continue
            key=rng.choice(['NetshadeGrove','CourtyardGrove','Oleander','Rosemary'])
            h=r(350,590) if key.endswith('Grove') else r(88,185)
            # The new trail climbs through the old orchard. Keep both trees
            # together, on the downhill side of the turn away from the path.
            if -1400<x<-900 and 8200<y<8640 and key.endswith('Grove'):
                y-=505
            yield key,x,y,floor(x,y)-22,h,r(0,360),False
    for x,y in farm_sites():
        for j in range(6):
            a=j*1.02+r(-.22,.22)
            X=x+850*cos(a);Y=y+740*sin(a)
            yield 'CourtyardGrove',X,Y,floor(X,Y)-45,r(320,530),r(0,360),False
def farm_sites():
    return [(-24350,2350),(-24600,6650),(-24000,12150),(-24450,17900),
            (-21100,23900),(-12600,23600),(-6200,23700),(-1280,23950),
            (-20700,-4820),(-14750,-4700),(-6870,-4720),(-1280,-4600)]
def routepoint(i,d,side=0):
    if i==0:return line(d,19000,425)+side,d
    if i==1:return -d,line(d,19500,-475)+side
    if i==2:return -d,19000+line(d,19500,810)+side
    return -19500+line(d,19000,-680)+side,d
def clear(x,y):
    return tracks(x,y)>210 and all(hypot(x-a,y-b)>540 for a,b in [(0,9500),(-9750,0),(-19500,9500),(-9750,19000)])
def paint(g):
    # Dense street grid near the settlements, coarser around the outer ridges.
    xs=sorted(set([*range(-42000,-24400,265),*range(-24400,3001,75),*range(3000,6800,200),1940,2450,6800]))
    ys=sorted(set([*range(-20200,-4600,265),*range(-4600,23600,75),*range(23600,39900,265),0,19000]))
    def earth(u,v):
        x=xs[round(u*(len(xs)-1))];y=ys[round(v*(len(ys)-1))]
        h=floor(x,y); t=tracks(x,y)
        long=sin(.005*x+.0063*y)+.68*cos(.014*y-.0032*x)
        rut=(1-smooth((t-126+long*23)/119))*(1-smooth((max(-x-22600,-3550-y,y-22350))/1600))
        dry=.5+.32*sin(.0011*x+.0008*y)+.18*cos(.0033*x-.0011*y)
        plot=smooth((t-145)/250)*(1-smooth((h-750)/1700))
        wild=smooth((h-800)/1050)
        base=(.71+.14*dry,.63+.075*dry,.52-.089*dry)
        veg=(.091+.235*dry,.175+.157*dry,.05+.108*dry)
        tilled= -16700<x<-3500 and 1370<y<17700
        if tilled:
            strip=((x+540*y/1000)//810)%3
            veg=[(.37,.364,.138),(.55,.43,.195),(.45,.33,.195)][int(strip)]
        c=tuple((a*(1-plot)+b*plot)*(1-rut)+e*rut for a,b,e in zip(base,veg,(.93,.725,.465)))
        if wild:
            escarpment=.53+.21*sin(x*.005+y*.0021)+.19*cos(x*.0015-y*.006)+.07*sin((x+y)*.0114)
            c=tuple(a*(1-wild)+b*wild*escarpment for a,b in zip(c,(.575,.476,.36)))
        if shore(y)-x<580:c=(.70,.58,.413)
        a=(.88+.08*long+.033*sin(.037*x-.018*y))*(.42+.58*smooth((h+34)/32))
        return x,y,h,x/256,y/256,g.tint(c,a)
    g.patch('Fields',len(xs)-1,len(ys)-1,earth)
    def lake(u,v):
        y=-20500+v*60500
        x=shore(y)-255+u*8400+22400*u**4
        p=sin(y*.013+x*.006)+.39*cos(x*.014-y*.032)
        k=smooth((x-shore(y))/1260)
        c=tuple(a*(1-k)+b*k for a,b in zip((.125,.212,.162),(.012,.083,.137)))
        # Kinneret uses 128 cm per UV unit, x=1836 at the water's edge.
        # Move the analytic wake out of this separate patch of the lake.
        return x,y,-35,(x-shore(y)+1836)/128,(y+25840)/128,g.tint(c,.78+.06*p)
    g.patch('Galilee',320,558,lake)
    def horizon(u,v):
        # 3 irregular bands frame the view, each dropping behind the nearer slope.
        x=17700+33800*u; y=-39100+97300*v
        e=.32*sin(.00064*x+.00028*y)+.197*cos(y*.00049-x*.00082)+.103*sin(.0017*y+.00093*x)
        rise=smooth((u-.04)/.24)
        z=-246+rise*(1030+4950*u+1780*e+417*sin(u*pi*8+e*2)+360*sin(.00022*y)+153*sin(.002*x-.0026*y)+76*sin(.004*y+.006*x)+42*cos(.013*y-.007*x))
        f=.5+.26*sin(.00091*x+.00085*y)+.16*cos(.003*y-.0019*x)
        return x,y,z,x/1580,y/1580,g.tint((.68,.579,.49),.57+.38*f)
    g.patch('Ridges',162,290,horizon)
    # Broken rock strata beyond the three inland edges, behind the farm terraces.
    for edge in range(3):
        def foothills(u,v):
            q=-43200+v*56500
            x,y=[(-24600-20500*u,-20500+v*61200),(q,-4900-21500*u),(q,23900+21000*u)][edge]
            f=cos(v*38+edge*4+u*14)*.32+.28*sin(v*53-u*9)+.19*cos(v*67+u*19)+.12*sin(v*147+u*29)+.07*cos(v*291-u*44)
            h=600+3800*u+f*1330+510*sin(15*u+2*f)+83*cos(v*353-u*14)
            z=160+smooth(u*3.1)*(1220+h)+380*sin(q*.00053+u*5+edge)-820*(1-smooth(u*3.8))
            color=g.tint((.62,.56,.413),.52+.18*cos(v*88+u*34)+.16*f+.105*cos(v*235+u*47))
            return x,y,z,x/985,y/985,color
        g.patch('Ridges',106,370,foothills,reverse=edge!=2)
def details(g):
    from verge_bake import blade
    rng=Random(1141);r=rng.uniform
    for route in range(4):
        # Tussocks and dry cereal seed heads colonize the road edge.
        for k in range(94):
            pos=r(3660,15210);sign=rng.choice([-1,1]);off=r(165,480)
            for j in range(15):
                x,y=routepoint(route,pos+r(-195,195),sign*max(145,off+r(-80,120)))
                z=floor(x,y)
                c=rng.choice([(.22,.256,.061),(.34,.302,.087),(.18,.206,.048),(.483,.334,.105)])
                for i in range(4):
                    dx=x+r(-17,17);dy=y+r(-17,17);h=r(20,67)
                    blade(g.groups['Verge'],r,dx,dy,z-2,h,c,i*2.4+r(-.32,.32),h*r(.11,.5),r(1,2.1),i==1 and k%3==0,True)
        # Dry stone boundaries with passes and water courses.
        for start,sign in [(4450,-1),(10910,1),(13560,-1)]:
            for j in range(30):
                d=start+j*57
                x,y=routepoint(route,d,sign*(535+6*sin(j*.28)))
                if not clear(x,y):continue
                z=floor(x,y)
                for l in range(2):
                    g.stone('Walls',(x+r(-7,7),y+r(-7,7),z+11+l*29),(r(32,44),r(31,44),r(15,25)),(.85,.755,.62),6,.57)
    for j in range(980):
        x,y=routepoint(j%4,r(3875,14950),rng.choice((-1,1))*r(75,280))
        size=r(2,10)
        g.stone('Walls',(x,y,floor(x,y)-1),(size,size*.83,size*.41),(.71,.617,.514),5,.72)
    # Harvest strips. The irregular field ends converge on a stone wall.
    for a,b in [(-11730,1360),(-14660,1210),(-9510,15280),(-16500,10830),(-7930,5930),(-3420,9050)]:
        for row in range(20):
            for n in range(32):
                x=a+row*74+r(-15,15);y=b+n*49+r(-14,14)+25*sin(.12*row)
                z=floor(x,y)
                for j in range(3):
                    blade(g.groups['Barley'],r,x+r(-19,19),y+r(-12,12),z-5,r(65,112),(.5,.39,.092),r(-.55,.62),r(9,23),r(1.8,3.8),j==1,True)
    # Roadside encounters. Stations lie clear of each road's wheel ruts.
    for i,(x,y) in enumerate([(255,9500),(-9750,255),(-9750,18745),(-19245,9500)]):
        z=floor(x,y)
        for j in range(14):
            a=j*2*pi/14
            g.stone('Walls',(x+104*cos(a),y+104*sin(a),z+15),(36,35,22),(.76,.661,.54),7,.63)
        for j in range(4):
            g.jar(x+147+j*23,y-64+j*47,z-4,60+j*8)
        for a in (-1,1):
            g.tube('Beam',(x,y+137*a,z-13),(x,y+137*a,z+245),9,7,(.53,.4,.31))
        g.tube('Beam',(x,y-160,z+234),(x,y+160,z+234),8,7)
        def shade(u,v):
            return x+234*u-86,y+266*v-133,z+234-u*18-28*sin(pi*v)+4*sin(7*pi*u),u,v,(.67,.48,.27) if round(u*10)%4 else (.27,.164,.081)
        g.patch('Linen',30,18,shade)
        worksite(g,i,x,y,z)
    # Farm courtyards. Extend the footing down into the slope, with a low
    # parapet, beam ends, an offset storeroom and shaded openings.
    for i,(x,y) in enumerate(farm_sites()):
        for dx,dy,w,d,h in [(0,0,650,490,353),(425,-116,315,382,258),(-370,341,288,310,219)]:
            a,b=x+dx,y+dy
            z=floor(a,b)
            top=z+h
            g.box('Farms',(a,b,top-375),(w,d,750),(.766,.631,.44))
            g.box('Walls',(a,b,top),(w+47,d+39,32),(.73,.641,.514))
            for sign in (-1,1):
                g.box('Farms',(a+sign*(w/2-11),b,top+26),(24,d,44),(.76,.673,.49))
                g.box('Farms',(a,b+sign*(d/2-11),top+27),(w,24,45),(.775,.704,.552))
                for k in (-1,1):
                    g.box('Beam',(a+sign*w/2,b+k*d*.24,top-111),(21,69,84),(.165,.117,.082))
                    g.box('Beam',(a+k*w*.24,b+sign*d/2,top-118),(72,17,94),(.165,.117,.082))
                g.box('Beam',(a,b+sign*d/2,top-197),(105,18,242),(.235,.184,.146))
            for j in range(8):g.box('Beam',(a+w*(j/8-.441),b,top-30),(13,d+86,17),(.51,.36,.25))
    # Vegetated field margins and pockets of flowering herbs set back from the road.
    for route in range(4):
        for k in range(112):
            d=r(3830,15160);off=rng.choice([-1,1])*r(230,1520)
            for j in range(18):
                x,y=routepoint(route,d+r(-260,260),off+r(-116,116))
                if tracks(x,y)<157 or shore(y)-x<35:continue
                z=floor(x,y)
                c=rng.choice([(.17,.204,.05),(.34,.302,.087),(.124,.183,.037),(.455,.34,.106)])
                for i in range(5):
                    angle=i*2.399+r(-.22,.22)
                    blade(g.groups['Herbs'],r,x+r(-14,14),y+r(-14,14),z-5,r(23,83),c,angle,r(10,32),r(1.3,3.7),i==2,True)
    # Rough limestone shelves break up the outer fields.
    for i in range(110):
        x,y=rng.choice([(-r(24200,30600),r(-5020,23000)),(r(-23600,1350),r(23600,29800)),(r(-23700,1570),r(-9900,-4680))])
        for j in range(9):
            a=x+r(-640,640);b=y+r(-460,460);z=floor(a,b);s=r(60,265)
            g.stone('Talus',(a,b,z-38),(s,1.25*s,.69*s),(.66,.545,.461),8,.65)
    for d in range(13):
        x=r(7340,15500);y=r(-6300,26400)
        g.stone('Beam',(x,y,-42),(350,116,78),(.42,.24,.14),10,.81)
        g.tube('Beam',(x,y,-33),(x,y,521),8,5)
        def sail(u,v):
            return x+94*sin(v*pi),y+(u-.5)*(493-130*v),72+420*v+18*sin(u*pi),u,v,(.86,.737,.523)
        g.patch('Linen',13,12,sail)
def worksite(g,i,x,y,z):
    wood=(.63,.411,.272)
    stone=(.758,.643,.525)
    def plank(dx,dy,dz,w,d,h,col=wood,mat='Beam'):
        g.box(mat,(x+dx,y+dy,z+dz),(w,d,h),col)
    if i==0:
        # Loaded cart at the far side of the awning. Its second wheel is off.
        for a in range(7):plank(261+a*17,38,64,16,223,7)
        for a in (-1,1):
            plank(312+a*57,38,91,7,220,49)
            plank(312+a*44,179,55,10,225,13)
        plank(312,38,53,172,15,16)
        for wx,wy,wz in [(236,38,53),(198,-61,51)]:
            hub=(x+wx,y+wy,z+wz)
            ring=[(x+wx,y+wy+49*cos(k*pi/12),z+wz+49*sin(k*pi/12)) for k in range(25)]
            g.cord('Beam',ring,6,wood)
            for k in range(0,24,3):g.tube('Beam',hub,ring[k],2.7,3.5,wood)
            g.tube('Beam',(x+wx-11,y+wy,z+wz),(x+wx+9,y+wy,z+wz),9,10,wood)
        for j in range(3):g.jar(x+311,y-12+j*52,z+65,82)
    elif i==1:
        for j in range(18):
            a=pi*j/9
            for k in range(2):
                b=a+pi*k/18
                g.box('Walls',(x+89*cos(b),y+89*sin(b),z+34+20*k),(30,31,20),stone,b)
        g.tube('Beam',(x-115,y,z+143),(x+115,y,z+143),8,8,wood)
        for s in (-1,1):g.tube('Beam',(x+105*s,y,z-8),(x+105*s,y,z+163),9,9,wood)
        g.tube('Beam',(x,y,z+57),(x,y,z+148),1.6,1.6)
        g.tube('Beam',(x,y,z+40),(x,y,z+69),16,21,wood)
        g.tube('Pool',(x,y,z+26),(x,y,z+30),79,79,(.11,.26,.24),20)
        g.patch('Pool',2,2,lambda u,v:(x+148*u-74,y+148*v-74,z+30,u,v,(.043,.132,.15)))
    elif i==2:
        for row in range(4):
            for k in range(5-row%2):
                plank(-110+k*52+row%2*25,-167,row*28+10,50,83,27,stone,'Walls')
        for j in range(4):plank(-180,-238-j*21,13,308,19,21)
    else:
        for a in (-1,1):
            plank(258,56*a,16,32,31,55,stone,'Walls')
        for j in range(3):plank(242+16*j,0,47,15,183,8)
        plank(258,32,53,45,43,3,(.81,.36,.12),'Linen')
        for a in range(6):
            g.stone('Pot_Mud',(x+248+(a%3)*9,y+28+10*(a//3),z+58),(4,4,5),(.474,.172,.165))
def generate():
    import galilee_model as g,numpy as np
    g.groups.clear();g.R.seed(1423)
    OUT.mkdir(parents=True,exist_ok=True)
    paint(g);details(g)
    mats={'Fields':'Ground','Ridges':'Hills','Walls':'Ashlar','Verge':'@Orchard','Barley':'@Orchard','Pot_Mud':'Mud','Beam':'Wood','Linen':'@Canvas','Farms':'Lime','Galilee':'Lake','Pool':'River','Herbs':'@Orchard','Talus':'Rock'}
    manifest=[]
    for k,(xyz,uv,rgb,idx) in g.groups.items():
        name='Valley_'+k
        v=np.column_stack((xyz,uv,rgb)).astype('<f4')
        f=np.asarray(idx,dtype='<i4')
        assert np.isfinite(v).all() and 0<=f.min()<=f.max()<len(v) and len(v)<550000 and len(f)<550000
        assert np.all((v[:,5:]>=0)&(v[:,5:]<=1)),k
        a,b,c=v[f,:3].transpose(1,0,2)
        normal=np.cross(b-a,c-a)
        assert np.all(np.linalg.norm(normal,axis=1)>1e-6),k
        if k=='Fields':assert (normal[:,2]<0).all()
        with open(OUT/(name+'.bin'),'wb') as file:
            file.write(struct.pack('<II',len(v),len(f)));v.tofile(file);f.tofile(file)
        mat=mats[k]
        if mat=='Lake':mat='/Game/FirstCatch/Water/Surfaces/M_Lake'
        elif mat!='River':mat=('/Game/FirstCatch/Finish/Near/Surfaces/M_'+mat[1:] if mat.startswith('@') else '/Game/Galilee/Surfaces/M_'+mat)
        manifest.append(dict(name=name,file=name+'.bin',material=mat,collision=k in ('Fields','Walls','Farms')))
        print(name,len(v),len(f),flush=True)
    (OUT/'manifest.json').write_text(json.dumps(manifest,indent=2))
    print('TreeGen',len(list(plantings())))
if __name__=='__main__':generate()
