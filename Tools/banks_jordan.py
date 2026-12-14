"""The Jordan ford, west of the village. Run directly to bake CPU mesh buffers.

The crowd and travel gates belong to gameplay. Coordinates here are Unreal cm.
The flat apron supports several arrangements of pilgrims without foot clipping.
Only plant() is called in the editor, reusing the existing TreeGen meshes.
"""
from math import cos, sin, hypot, pi, tau, exp
from pathlib import Path
from random import Random
import json
import struct

PROJECT = Path(__file__).resolve().parents[1]
OUT = PROJECT / "ArtSource/Banks/Jordan"
LIB = PROJECT / "ArtSource/TreeGen/Export/models.json"
SURFACE = "/Game/Galilee/Surfaces/M_"
NEAR = "/Game/FirstCatch/Finish/Near/Surfaces/M_"
# Local x points along the opening of each shelter. Local +y is its back.
CAMPS = [(-15035, 905, -.28, 1.09), (-15575, -1070, pi+.33, .93),
         (-14825, -1405, pi-.43, .81), (-15900, 1880, .78, .81)]


def smooth(t):
    t = min(max(t, 0.), 1.)
    return t*t*(3-2*t)


def edge(y):
    """Near waterline. Bend around two promontories beyond the bathing place."""
    return (-16450 + 24*sin(y*.013) + 19*sin(y*.022) +
            smooth((abs(y)-550)/1320)*(435*sin(y*.00148)+142*sin(y*.0034)))


def far_edge(y):
    return edge(y) - 1760 + 180*sin(y*.002) + 97*cos(y*.0032)


def trail(x):
    d = -x-6470
    return 430*smooth(d/1590) + 1180*smooth((d-1160)/1690) - 1840*smooth((d-3400)/2720)


def foot_slope(x,y):
    """Road climbs through a low saddle rather than disappearing into a cliff."""
    d = -x-6470
    dy = y-trail(x)
    rough = smooth((abs(dy)-117)/225)
    broad = smooth((abs(dy)-145)/1080)
    ridge = .66+.21*sin(.0015*y+.00061*x)+.12*cos(.00112*x-.00091*y)
    ledge = 26*sin(.0045*x+.001*y)+17*cos(.007*y-.002*x)+7*sin(.013*y+.007*x)
    bank = (104*rough+broad*(474*ridge+ledge)+13*sin(.009*y)*rough)*smooth(d/2210)
    road = 51+353*smooth(d/3010)+9*sin(d*.005)*smooth(d/710)+.012*min(d,3600)
    return road+bank+(23*sin(y*.003)+36*cos(y*.0013+x*.004))*rough*smooth(d/370)


def scrub(x,y):
    cover = .48+.22*sin(x*.0081+y*.0043)+.21*cos(x*.0022-y*.0093)
    return smooth((cover+.13*sin(.017*y+.012*x)+.11*cos(.0019*x+.002*y)-.34)/.52)


def pigment(g,x,y):
    road = (1-smooth((abs(y-trail(x))-96)/87))*smooth((x+12200)/1400)
    mottled = (.84 + .063*sin(.014*x-.019*y)+.06*cos(.031*x+.01*y)
               +.057*cos(.002*x+.005*y)+.08*sin(.0019*y))
    green = scrub(x,y)
    bank = (.49-.255*green,.347-.112*green,.205-.112*green)
    return g.tint(tuple(a+road*(b-a) for a,b in zip(bank,(.88,.733,.55))),mottled)


def height(x, y):
    """Continuous river bed, floodplain, stepped alluvium and sunburnt ridges."""
    d, f = x-edge(y), far_edge(y)-x
    w = max(d, f)
    small = (sin(x*.014+y*.009)*3 + cos(y*.027-x*.013)*1.8 +
             sin(x*.003+y*.006)*6 + 7*cos(y*.004-x*.005))
    if d >= f:
        # Leave the walk from the gate and John's listeners on one exact plane.
        apron = 20 + .06*(x+16200)
        blend = smooth((abs(y)-580)/310)
        apron += blend*(d*.09 + small - apron)
        near = w*.1 + small*.28*smooth(abs(w)/90)
        cross = (1-blend)*smooth((-16250-x)/145) + blend*smooth((245-w)/190)
        base = apron + (near-apron)*cross
    else:
        base = w*.18 + (.18+.82*smooth(w/490))*small
    # Gravel bars interrupt the current. These stay below the water.
    if w < 0:
        base = max(-175, w*.23) + small*smooth(-w/140)
    # Broad shelves exposed by the river. Erosion is in centimetres, never
    # multiplied by total elevation. Set the rear terrace by world position
    # to prevent small bends in the water from projecting up the whole valley.
    if f>d and w>420:
        slope = -x-18200 + 250*sin(.0011*y) + 180*sin(.002*y+.7)
        spine = sin(.00124*y+.00091*x)+.46*cos(.00182*x-.00165*y)
        rake = 17*sin(.0033*x+.00085*y)+10*cos(.0052*y-.0033*x)+6*sin(.012*y)
        bench = (142+145*smooth((slope-790)/990)+155*smooth((slope-2180)/1710)+
                 195*smooth((slope-4100)/1520)+265*smooth((slope-5910)/2150))
        seat = bench + (61+84*smooth(slope/4800))*spine + rake
        base += (seat-base)*smooth((w-420)/1360)
    if d>f and x>-13630:
        base += (foot_slope(x,y)-base)*smooth((x+13630)/2780)
    rim = smooth((abs(y)-4080)/2590)
    return base + rim*(525+113*sin(.0012*x+.00104*y)+79*cos(.0022*y-.0021*x))


def grove():
    """Composition from the approach. Leave a sightline through the center."""
    rng = Random(19345)
    r = rng.uniform
    for key, x, y, h in [
        ("Netshade",-15755,698,473), ("Courtyard",-14623,-580,512),
        ("Quay",-15318,-730,838), ("Oasis",-15405,-832,635),
        ("Oasis",-14928,1274,754), ("QuayGrove",-16011,1535,721),
        ("CourtyardGrove",-14164,845,437), ("NetshadeGrove",-15183,-1800,547),
        ("CourtyardGrove",-16220,-1650,379), ("QuayGrove",-14723,-1880,686),
        ("NetshadeGrove",-13700,-1370,425), ("CourtyardGrove",-13330,385,487),
        ("QuayGrove",-13700,1580,734), ("Oasis",-13640,1760,542),
    ]:
        yield key,x,y,height(x,y)-12,h,r(0,360),True
    # Fan palms on the backwater, broken up by a low band of olive canopies.
    for i in range(28):
        y = -4030 + i*306 + r(-130,130)
        x = far_edge(y) - r(162,737)
        palm = i in (2,5,7,9,16,17,19,20,25)
        key = "QuayGrove" if palm else rng.choice(("CourtyardGrove","NetshadeGrove"))
        yield key,x,y,height(x,y)-27,r(543,915) if palm else r(256,484),r(0,360),False
    for side in (-1,1):
        for i in range(11):
            y = side*(2310+i*185+r(-90,90))
            x = edge(y)+r(90,1300)
            key = rng.choice(("QuayGrove","CourtyardGrove","NetshadeGrove"))
            yield key,x,y,height(x,y)-16,r(435,812),r(0,360),False
        for i in range(12):
            y = side*(675+i*102+r(-53,53))
            x = edge(y)+r(-18,93)
            yield "Bulrush",x,y,height(x,y)-4,r(67,133),r(0,360),False
        for x0,y0 in [(-16020,950),(-15655,590),(-14460,529),(-14035,1360)]:
            for i in range(4):
                x,y = x0+r(-125,125), side*(y0+r(0,100))
                if any(hypot(x-a,y-b)<324*s for a,b,_,s in CAMPS):
                    continue
                key = ("Oleander","Rosemary","Thyme","Rosemary")[i]
                h = (122,66,28,71)[i]*r(.76,1.27)
                yield key,x,y,height(x,y)-3,h,r(0,360),False


    for k in range(45):
        x = r(-9790,-6670)
        y = trail(x)+rng.choice((-1,1))*r(241,1040)
        key = rng.choice(("Rosemary","Oleander","Rosemary","Thyme"))
        h = {"Oleander":125,"Rosemary":72,"Thyme":39}[key]*r(.65,1.15)
        yield key,x,y,height(x,y)-12,h,r(0,360),False
    for x,y,h in [(-7430,915,421),(-8400,-412,510),(-8170,1330,415),
                  (-9190,156,335),(-7230,-1300,421),(-10210,2320,472)]:
        yield "CourtyardGrove",x,y,height(x,y)-17,h,r(0,360),False


def plant(scene,b):
    """Place prebuilt StaticMesh components with their original wind channels."""
    import unreal as u
    models = json.loads(LIB.read_text())
    cache = {}
    for i,(key,x,y,z,h,yaw,solid) in enumerate(grove()):
        model = models[key]
        for part in model["parts"]:
            name = "Jordan_Grove_%03d_"%i + ("Leaf" if part["leaf"] else "Bark")
            path = "/Game/FirstCatch/TreeGen/Meshes/SM_" + part["file"]
            if path not in cache:
                cache[path] = u.load_asset(path)
                assert cache[path], path
            a = scene.get(name) or b.spawn(u.StaticMeshActor,name)
            a.modify()
            a.set_actor_location_and_rotation(u.Vector(x,y,z),u.Rotator(roll=0,pitch=0,yaw=yaw),False,True)
            s = h / model["height"]
            a.set_actor_scale3d(u.Vector(s,s,s))
            c = a.static_mesh_component
            c.modify()
            c.set_static_mesh(cache[path])
            c.set_editor_property("bounds_scale",1.09)
            block = solid and not part["leaf"]
            c.set_collision_profile_name("BlockAll" if block else "NoCollision")
            c.set_collision_enabled(u.CollisionEnabled.QUERY_AND_PHYSICS if block else u.CollisionEnabled.NO_COLLISION)
            if not block:
                c.set_editor_property("affect_distance_field_lighting",False)
            a.set_actor_enable_collision(block)
    u.log("Jordan palms, olive trees, bulrushes and understory installed")


def axis(*pairs):
    return [x for (a,d),(b,_) in zip(pairs,pairs[1:]) for x in range(a,b,d)] + [pairs[-1][0]]


# Graded sampling preserves small ledges without wasting vertices on the skyline.
XS = axis((-27500,100),(-19500,32),(-16940,20),(-13300,90),(-7900,0))
YS = axis((-7200,80),(-2880,24),(2880,80),(7200,0))


def foothill(g):
    """The track beyond the gate runs into a fold in the foot of the hills.

    Share the *actual sample rows* on the rim. The east end intersects the
    existing village floor at the sixth-to-last metre of the approach.
    """
    def apron(x,y):
        return x,y,height(x,y),x/237,y/237,pigment(g,x,y)
    def road(u,v):
        return apron(XS[-1]+1430*u,YS[round(v*(len(YS)-1))])
    g.patch("PilgrimRoad",60,len(YS)-1,road)
    # Fold the other three outer edges down into the distance. Joining the
    # corners along their diagonals closes the skyline when viewed obliquely.
    ext = XS+[XS[-1]+1430*i/60 for i in range(1,61)]
    def border(x,y):
        return apron(x,y)[2] if x>XS[-1] else height(x,y)
    def skirt(x,y,dx,dy,t):
        z = border(x,y)*(1.-smooth(t))-400*t
        return x+t*dx,y+t*dy,z,(x+t*dx)/237,(y+t*dy)/237,(.65,.54,.41)
    for sign in (-1,1):
        def flank(u,v):
            x = ext[round(u*(len(ext)-1))]
            return skirt(x,sign*YS[-1],-1920*(ext[-1]-x)/(ext[-1]-XS[0]),sign*1920,v)
        g.patch("PilgrimRoad",len(ext)-1,12,flank,reverse=sign<0)
    def western(u,v):
        y = YS[round(v*(len(YS)-1))]
        return skirt(XS[0],y,-1920,1920*y/YS[-1],u)
    g.patch("PilgrimRoad",12,len(YS)-1,western,reverse=True)


def earth(g):
    xs,ys = XS,YS
    def floor(u,v):
        x = xs[round(u*(len(xs)-1))]
        y = ys[round(v*(len(ys)-1))]
        z = height(x,y)
        worn = (1-smooth((abs(y)-145)/370))*smooth((x+16450)/265)
        wet = 1-smooth(z/38)
        tint = (.76 + .081*sin(.017*x-.006*y)+.037*cos(.024*x+.043*y)
                +.094*cos(.005*x+.004*y) + .2*worn)*(1-.67*wet)
        w = max(smooth((x+13500)/2540),smooth((far_edge(y)-x-80)/600),
                smooth((abs(y)-2250)/2100))
        soil = g.tint((.97,.84-.04*worn,.65-.09*worn),tint)
        if w:
            soil = tuple(a+w*(b-a) for a,b in zip(soil,pigment(g,x,y)))
        return (x,y,z,x/237,y/237,soil)
    g.patch("Terraces",len(xs)-1,len(ys)-1,floor)

    def channel(u,v):
        y = 11200*(v-.5)
        a, b = far_edge(y)-175, edge(y)+175
        x = a+(b-a)*u
        phase = sin(x*.009 + y*.014) + .62*cos(y*.019-x*.009)
        z = .42*sin(.036*x+.093*y+phase) + .29*cos(.061*y-.032*x+phase)
        shore = 1-smooth(min(x-a-167,b-x-167)/367)
        rgb = tuple(k+shore*(l-k) for k,l in zip((.018,.081,.075),(.115,.155,.09)))
        return x,y,z,x/320+phase*.034,y/530,g.tint(rgb,.98+.12*phase+.046*sin(y*.153+x*.023))
    g.patch("Current",126,480,channel)
    foothill(g)


def rocky_banks(g,rng):
    r = rng.uniform
    for near in (False,True):
        for i in range(56):
            y = r(-4720,4720)
            if near and abs(y)<770: continue
            x = edge(y)+r(-117,320) if near else far_edge(y)-r(-115,480)
            size = r(21,127)
            tone = rng.choice([(.43,.47,.49),(.64,.59,.52),(.38,.36,.32)])
            for j in range(8):
                a = r(0,tau)
                xx,yy = x+cos(a)*size*.83, y+sin(a)*size*1.24
                w = size*r(.32,1.05)*(1 if j<3 else .46)
                g.stone("Outcrops",(xx,yy,height(xx,yy)-.22*w),
                        (w,w*r(.82,1.6),w*r(.58,1.03)),g.tint(tone,r(.56,1.4)),9,.69)
    # Pebble lobes, sorted by the receding current. Fine gravel near the people.
    for i in range(275):
        y = r(-2030,2030)
        x = edge(y)+r(-44,329) if i<171 else r(-16120,-13900)
        for j in range(rng.randint(5,19)):
            xx, yy = x+r(-54,54), y+r(-96,96)
            z = height(xx,yy)
            w = r(1.6,10.8) * (.33 if abs(yy)<590 and xx>-16250 else 1)
            col = rng.choice([(.82,.81,.72),(.46,.39,.34),(.64,.68,.72)])
            g.stone("Gravel",(xx,yy,z-.095*w),(w,w*r(.79,1.84),w*.61),
                    g.tint(col,r(.46,.96)*(.54 if z<12 else 1)),5,.92)
    # Striated sediment ledges rather than a visible border.
    for i in range(124):
        y = r(-4350,4350)
        x = far_edge(y)-r(820,2530) if i<82 else r(-13000,-11300)
        w = r(95,260)
        for k in range(4):
            g.stone("Outcrops",(x,y,height(x,y)-w*(.39-.038*k)),
                    (w*(1.27-k*.11),w*(1.37-k*.11),w*(.45+.06*k)),
                    g.tint((.86,.69,.51),r(.60,.96)),10,.77)



def shelters(g):
    """Travelers' belongings form small family groups around shade shelters."""
    for n,(x,y,angle,s) in enumerate(CAMPS):
        def floor(dx,dy,up=0):
            xx,yy,_ = g.plus((x,y,0),g.rot((dx*s,dy*s,0),angle))
            return xx,yy,height(xx,yy)+s*up
        def roof(u,v):
            xx,yy,zz = floor(360*u-180,227*v-105)
            drape = 18*sin(pi*u) + 6*sin(v*pi) + (2+4*v)*sin(9*pi*u+v)
            return xx,yy,zz + (207-76*v-drape)*s
        shade = ((.95,.76,.49),(.65,.42,.29),(.73,.71,.55),(.72,.65,.48))[n]
        stripe = ((.51,.27,.15),(.88,.74,.47),(.4,.45,.42),(.46,.26,.21))[n]
        for a,b,c in [(0,.07,shade),(.07,.081,stripe),(.081,.1,shade),(.1,.145,stripe),
                      (.145,.855,shade),(.855,.9,stripe),(.9,.919,shade),(.919,.93,stripe),(.93,1,shade)]:
            g.patch("Cloth",max(1,int((b-a)*44)),11,lambda u,v:roof(a+(b-a)*u,v),c,((b-a)*3.1,2.7))
        for back in (0,1):
            for side in (-1,1):
                top = roof((1+side)/2,back)
                start = floor(side*175,227*back-105,-9)
                tip = g.plus(top,(0,0,13))
                g.tube("Poles",start,tip,5.2*s,3.3*s,(.85,.69,.51),8)
                base = floor(side*265,378*back-192,-5)
                stake = g.plus(base,(side*2,0,27))
                g.tube("Poles",base,stake,2.7,2.2,n=6)
                rope = [tuple(a+(b-a)*t/10 for a,b in zip(top,stake)) for t in range(11)]
                g.cord("Cords",[g.plus(q,(0,0,-8*sin(i*pi/10))) for i,q in enumerate(rope)],.94)
                g.cord("Cords",[g.plus(top,(4*cos(i),4*sin(i),i*.36)) for i in range(21)],.99)
            g.cord("Cords",[roof(i/36,back) for i in range(37)],1.4)
        # Handwoven sleeping mats with curled edges, draped onto local ground.
        for j in (-1,1):
            def mat(u,v):
                return floor(j*64+83*(u-.5),173*v-69,1.8+.47*cos(11*v)+3*abs(2*u-1)**7)
            g.patch("Mat",9,19,mat,(.76,.62,.41),(1,2))
            g.tube("Mat",floor(j*64-39,89,12),floor(j*64+39,89,12),11,10,(.74,.54,.39),12)
            for dx in (-25,25):
                g.cord("Cords",[floor(j*64+dx,89+11*cos(i*.31),12+11*sin(i*.31)) for i in range(22)],1.1)
        for dx,dy,h in [(-144,-131,52),(-101,-143,43),(-126,-172,28)]:
            g.jar(*floor(dx,dy,-1),s*h)
        g.basket(*floor(105,-135,-1),26*s,32*s)
        # Empty firepit, abandoned by the pilgrims to hear the preacher.
        for i in range(14):
            t=i*tau/14
            g.stone("Gravel",floor(32*cos(t)+40,32*sin(t)-201),(9*s,9*s,6*s),(.64,.55,.44),7)
        for i in range(6):
            g.tube("Poles",floor(18+i*5,-219,3),floor(34+i*5,-182,3),3.2,2.5,(.22,.17,.13),5)


def grasses(g,rng):
    from verge_bake import blade
    r = rng.uniform
    # Near the ford, the short grass gives way to meadow and seed heads.
    # On the far side, the reed line follows the water for the full bend.
    for near in (True,False):
        for y0 in range(-4330,4330,23 if near else 35):
            for offset in range(-90,556 if not near else 1565,24 if near else 32):
                y = y0+r(-12,12)
                if near and abs(y)<581: continue
                x = (edge(y)+offset if near else far_edge(y)-offset)+r(-11,11)
                if near and any(hypot(x-a,y-b)<280*s for a,b,_,s in CAMPS):
                    continue
                z = height(x,y)
                if z < -24 or z > 154: continue
                reeds = z<24
                green = .58+.17*sin(x*.023+y*.006)+.24*cos(y*.013-x*.017)+.15*cos(y*.027)
                strength = smooth(green+.23*reeds-.05)
                if rng.random() > strength: continue
                # Layered fans share root position and phase, not a uniform spacing.
                c = (.058,.128,.029) if reeds else (.133,.177,.042) if green>.60 else (.31,.243,.075)
                h = (r(55,146) if reeds else r(21,55))*(.54+.5*strength)
                far = not near or abs(y)>2050
                for k in range(9 if reeds else 6):
                    xx,yy = x+r(-9,9),y+r(-9,9)
                    hh = h*r(.58,1.25)
                    blade(g.groups["Rushes" if reeds else "Meadow"],r,xx,yy,
                          height(xx,yy)-2,hh,g.tint(c,r(.46,1.22)),k*2.39+r(-.43,.43),
                          hh*r(.06,.31 if reeds else .7),r(.91,1.65)*(1.57 if far else 1),
                          reeds and k==0 and rng.random()<.51,far)
    # Low grass creeps out of the camp margins, leaving the open lane unobstructed.
    for i in range(118):
        x0 = r(-15500,-13630)
        y0 = rng.choice((-1,1))*r(252,917)
        for k in range(16):
            x,y = x0+r(-88,88),y0+r(-65,65)
            if any(hypot(x-a,y-b)<300*s for a,b,_,s in CAMPS): continue
            for j in range(6):
                xx,yy = x+r(-6,6),y+r(-6,6)
                h = r(10,37)*smooth((abs(yy)-152)/209)
                if h<4: continue
                blade(g.groups["Meadow"],r,xx,yy,height(xx,yy)-1,h,
                      g.tint((.22,.21,.062),r(.53,1.22)),j*2.39+r(-.24,.24),
                      h*r(.24,.66),r(.48,.85),False,False)


def scrubland(g):
    from verge_bake import blade
    rng = Random(18318)
    r = rng.uniform
    for k in range(435):
        near = k<142
        x = r(-10830,-6650) if near else r(-24700,-19360)
        y = trail(x)+rng.choice((-1,1))*r(155,1920) if near else r(-5430,5430)
        if k<72:
            y=trail(x)+rng.choice((-1,1))*r(155,520)
        if not near and scrub(x,y)<.32:continue
        for i in range(9):
            xx,yy = x+r(-175,175),y+r(-134,134)
            if near and (abs(yy-trail(xx))<138 or xx>-6545):continue
            z = height(xx,yy)
            size = r(24,98)*(1 if not near else .5)
            col = g.tint(rng.choice(((.071,.105,.038),(.087,.105,.047),(.14,.154,.047))),r(.51,1.02))
            if not near:
                g.stone("Scrub",(xx,yy,z-.14*size),(size,size*.81,size*r(.51,1.21)),col,6,.91)
            else:
                a = rng.choice(((.12,.173,.052),(.27,.21,.076),(.17,.154,.065)))
                for j in range(13):
                    dx,dy = xx+r(-15,15),yy+r(-15,15)
                    h = size*r(.57,1.13)
                    blade(g.groups["Verge"],r,dx,dy,height(dx,dy)-2,h,a,
                          j*2.4+r(-.35,.35),h*r(.08,.63),r(.75,1.4))
                if i%2 == 0:
                    g.stone("Outcrops",(xx,yy,z-size*.09),(size*.51,size*.42,size*.3),(.76,.65,.52),8,.74)


MATERIALS = {
    "Scrub":NEAR+"Talus", "Verge":NEAR+"Orchard",
    "PilgrimRoad":SURFACE+"Ground",
    "Terraces":SURFACE+"Ground", "Outcrops":SURFACE+"Ashlar", "Gravel":SURFACE+"Rock",
    "Current":"River", "Rushes":NEAR+"Orchard", "Meadow":NEAR+"Orchard",
    "Poles":SURFACE+"Wood", "Cords":SURFACE+"Rope", "Cloth":NEAR+"Canvas",
    "Mat":SURFACE+"Reed", "Pot_Mud":SURFACE+"Mud", "Bread_Lime":SURFACE+"Lime",
    "Weave_Reed":SURFACE+"Reed",
}


def write(name,data):
    import numpy as np
    path = OUT / ("Jordan_"+name+".bin")
    xyz,uv,col,tri = data
    vertices = np.column_stack((xyz,uv,col)).astype("<f4")
    faces = np.asarray(tri,dtype="<i4")
    assert len(vertices)<600000 and len(faces)<600000, (name,len(vertices),len(faces))
    assert np.isfinite(vertices).all() and faces.min()>=0 and faces.max()<len(vertices)
    assert vertices[:,5:].min()>=0 and vertices[:,5:].max()<=1
    a,b,c = vertices[faces,:3].transpose(1,0,2)
    normal = np.cross(b-a,c-a)
    if name in ("Terraces","Current"):
        assert (normal[:,2]<0).all()
    assert (np.linalg.norm(normal,axis=1)>1.e-6).all(), name
    with path.open("wb") as f:
        f.write(struct.pack("<II",len(vertices),len(faces)))
        vertices.tofile(f)
        faces.tofile(f)
    assert path.stat().st_size == 8+len(vertices)*32+len(faces)*12
    print(path.stem,len(vertices),"vertices",len(faces),"triangles",flush=True)
    return dict(name=path.stem,file=path.name,material=MATERIALS[name],
                collision=name in ("Terraces","Outcrops","Poles","Pot_Mud"))


def bake():
    import galilee_model as g
    content = PROJECT/"Unreal/Content"
    for path in MATERIALS.values():
        if path!="River":
            assert (content/(path[6:]+".uasset")).exists(), path
    models = json.loads(LIB.read_text())
    for key,x,y,z,h,yaw,solid in grove():
        for part in models[key]["parts"]:
            assert (content/("FirstCatch/TreeGen/Meshes/SM_"+part["file"]+".uasset")).exists()
        if x>-11000:
            assert abs(y-trail(x))>183
        elif x>=far_edge(y):
            assert abs(y)>295
    for x in range(-16250,-13899,25):
        for y in range(-550,551,25):
            assert abs(height(x,y)-(20+.06*(x+16200)))<1e-5,(x,y)
    OUT.mkdir(exist_ok=True,parents=True)
    rng = Random(163158)
    g.R.seed(641)
    g.groups.clear()
    earth(g)
    rocky_banks(g,rng)
    # The scrub and roadside boulders were baked separately from the camp.
    # Keep the same stone silhouettes on a complete rebuild.
    state = g.R.getstate()
    scrubland(g)
    g.R.setstate(state)
    shelters(g)
    grasses(g,rng)
    manifest = [write(name,data) for name,data in g.groups.items()]
    (OUT/"manifest.json").write_text(json.dumps(manifest,indent=2)+"\n")
    print("Verified",len(manifest),"buffers and",len(list(grove())),"plant locations.")


if __name__ == "__main__":
    bake()

