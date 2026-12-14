"""The Booth. Centimeter pivots for Kinneret, front view looking toward +X.

Everything except the rotating beam sits on Z=0. Put it at Z=58 over
MarketScale. Its suspended pans are at (0,+/-32,-32) in beam space.
MarketStall's top is Z=75 and the sorting mat is Z=83, with baskets at
Y=+/-58. Bind the individual actor groups by tag, never by material name.
"""
import hashlib
import sys
from pathlib import Path
from math import cos, sin, pi, tau, isfinite
from random import Random

sys.path.insert(0,str(Path(__file__).resolve().parent))
import galilee_model as g
from galilee_model import box, tube, cord, tint, patch, plus, rot
from harbor_people import ell
from night_props import batch, place, LEVEL, HEMP, OAK, TAR

DEST = '/Game/FirstCatch/Market'
GOLD = (.84,.49,.16)
BRONZE = (.36,.18,.055)
BLACK = (.029,.021,.016)
FINE = 'Botanical'
SPECIAL = {'LakeSilver': (.195,.065,.58), 'Bronze': (.361,.77,.48)}


def wheel(material, position, profile, color, n=28):
    """Turn a radial profile around the z axis, leaving a minimal pole."""
    def section(u,v):
        radius,z = profile[round(v*(len(profile)-1))]
        return plus(position,(radius*cos(tau*u),radius*sin(tau*u),z))
    patch(material,n,len(profile)-1,section,color)


def fish(cat=False):
    # A fish at rest on its side. Head points to -Y, tail to +Y.
    scale = 1.15 if cat else 1.
    back = (.046,.072,.059) if cat else (.07,.19,.22)
    belly = (.52,.43,.29) if cat else (.91,.85,.68)
    flank = (.17,.18,.11) if cat else (.49,.61,.64)
    fin = (.24,.16,.08) if cat else (.38,.26,.17)
    widths = ([1.6,3.6,5,5.5,5.4,5,4.2,3.7,3.2,2.8,2.1,1.6,1.3] if cat else
              [.42,2.9,4.5,6.1,6.9,7.2,6.8,6.3,5.7,4.5,3.2,2.2,1.8])

    def section(y):
        row = max(0.,min(12.,(y/scale+23)*12/38))
        i = min(11,int(row))
        return widths[i]+(widths[i+1]-widths[i])*(row-i)

    def surface(x,y):
        w = section(y)
        return 3.65+min(3.65,w*.72)*max(0.,1.-(x/w)**2)**.5

    def shell(u,v):
        i = round(v*12)
        a = tau*u
        lateral = cos(a)
        end = back if lateral>0 else belly
        color = tuple((1-abs(lateral))*f+abs(lateral)*e for f,e in zip(flank,end))
        shine = .89+.12*sin(13*a+i*.56)+.07*sin(11*a-i*.74)
        if not cat and 2<i<10:
            shine *= .83 if i%2==0 else 1.
        return (widths[i]*lateral,(-23+38*v)*scale,3.65+min(3.65,widths[i]*.72)*sin(a),
                u,v,tint(color,shine))
    patch(FINE,40,12,shell)
    for i in (0,12):
        ell(FINE,(0,(-23+38*i/12)*scale,3.65),(widths[i],.42,widths[i]*.72),flank,10)
    # Ray-supported forked tail and short fins.
    def fan(base,edge,rays):
        def skin(u,v):
            a,b = base(u),edge(u)
            return tuple((1-v)*x+v*y for x,y in zip(a,b))
        patch(FINE,24,4,skin,fin)
        for i in range(rays+1):
            tube(FINE,base(i/rays),edge(i/rays),.135,.038,tint(fin,1.52),5)
    fan(lambda u: ((2*u-1)*1.42,14.3*scale,3.65),
        lambda u: ((2*u-1)*6.8,(19+4*abs(2*u-1)**1.4)*scale,3.54+.42*cos(9*u)),12)
    fan(lambda u: (section(-14+21*u)-.35,-14+21*u,3.65),
        lambda u: (section(-14+21*u)+.83+(1.23 if cat else 2.9)*sin(pi*u),
                   -13+23*u,3.6+.3*sin(6*u)),16)
    fan(lambda u: (-3+2*u,-14*scale,surface(-3+2*u,-14*scale)-.16),
        lambda u: (-5+3*u,-6*scale-2*cos(u*pi),6.9),8)
    # Operculum, iris and reflected pinprick.
    gill = []
    for i in range(15):
        y = (-16+2.8*sin(i*pi/14))*scale
        x = (.91*i/7-.91)*section(y)
        gill.append((x,y,surface(x,y)))
    cord(FINE,gill,.16,tint(back,.67))
    eye = (1.48,-17.7*scale,surface(1.48,-17.7*scale))
    ell(FINE,eye,(1.1,1.2,.75),GOLD)
    ell(FINE,plus(eye,(0,-.13,.39)),(.76,.74,.54),BLACK)
    ell(FINE,plus(eye,(.22,-.3,.85)),(.21,.18,.13),(.95,.98,1.),7)
    if cat:
        for side in (-1,1):
            for j in range(3):
                cord(FINE,[(side*(1.45+.83*i+j),-24.7+(i*i*.115+j*.35),
                            4.15-.25*i+.42*j) for i in range(12)],.19,back,6)
    else:
        for i in range(15):
            y = -11.3+1.52*i
            for j in range(-3,4):
                x = section(y)*.2*(j+.44*(i%2))
                edge = [(x+k*section(y)*.041,y-.092*k*k) for k in range(-2,3)]
                cord(FINE,[(xx,yy,surface(xx,yy)+.015) for xx,yy in edge],
                     .065,tint(flank,1.12+.13*cos(i+j)),4)


def basket(p,w,d,h,handle=False):
    # Reed stakes with alternating over-under wales, open top and rolled rim.
    def point(a,t,bias=0):
        r = .68+.32*t
        return plus(p,((d*r+bias)*cos(a),(w*r+bias)*sin(a),1+t*(h-2)))
    ell('Reed',plus(p,(0,0,1.4)),(d*.71,w*.71,1.4),HEMP,18)
    for i in range(24):
        a = i*tau/24
        tube('Reed',point(a,0),point(a,1),.73,.77,tint(HEMP,.68),5)
    for j in range(16):
        cord('Reed',[point(i*pi/24,j/15,.68*cos(i*pi/2+j*pi)) for i in range(49)],
             .91 if j==15 else .69,tint(HEMP,.76+.07*(j%4)),5)
    if handle:
        for j in range(3):
            cord('Reed',[plus(p,(1.14*cos(i+j*tau/3),w*cos(i*pi/24),
                                  h+(44-h)*sin(i*pi/24)+.68*sin(i+j*tau/3)))
                         for i in range(25)],1.,HEMP,6)


def carry():
    basket((0,0,0),26,19,21,True)
    ell('Reed',(0,0,13),(16,22,4),TAR)
    with batch() as catch:
        fish()
    for i,(x,y,turn) in enumerate([(-9,1,.04),(7,-1,pi+.12),(-2,1,-.23)]):
        def stack(a,b,c):
            return plus((x,y,13+2.4*i),rot((.78*a,.82*b,.84*c),turn))
        place(catch[FINE],'LakeSilver',stack,.85+.07*i)


def table(z):
    rng = Random(301)
    for k in range(6):
        box('Wood',(-32.5+k*13,0,z-2.65),(180-rng.random(),12.8,5.3),
            tint(OAK,rng.uniform(.73,1.14)),pi/2)
    for side in (-1,1):
        box('Wood',(0,side*78,z-10),(77,6,10),TAR)
        for q in (-1,1):
            box('Wood',(29*q,78*side,(z-5.3)/2),(7,8,z-5.3),OAK)
            ell(FINE,(29*q,78*side,z),(.76,.73,.18),TAR,8)
            tube('Wood',(29*q,side*78,28),(29*q,side*44,z-6),3.1,c=tint(OAK,.9))
        box('Wood',(side*29,0,18),(155,5,7),OAK,pi/2)


def sorting():
    table(81)
    for j in range(58):
        x = (j-28.5)*1.16
        tube('Reed',(x,-37+.42*cos(11*j),82.39),(x,37+.72*sin(3*j),82.39),
             .61,c=tint(HEMP,.81+.05*(j%5)),n=6)
    for s in (-1,1):
        basket((0,s*58,81),19,23,20)
        for y in (29,31,34):
            cord('Rope',[(1.16*(j-28.5),s*y,82.47+.52*cos(pi*j))
                         for j in range(58)],.27,TAR)


def scale():
    wheel('Wood',(0,0,0),[(.1,0),(13,0),(13,3),(10,4),(8,6),(.1,6)],OAK)
    for s in (-1,1):
        tube('Wood',(s*6,0,5),(s*3,0,58),2.35,1.22,OAK,11)
        for z in (51,52,53):
            cord('Rope',[(s*3.36+1.6*cos(i*pi/9),1.6*sin(i*pi/9),z)
                         for i in range(19)],.49,HEMP)
        ell(FINE,(s*3,0,58),(1.95,2.33,2.33),GOLD)
    tube(FINE,(-5,0,58),(5,0,58),1.13,c=BRONZE,n=14)


def beam():
    box('Wood',(0,0,0),(73,3.35,3.8),OAK,pi/2)
    tube(FINE,(0,0,0),(0,0,10),1.12,.26,GOLD)
    for side in (-1,1):
        y = side*32
        wheel(FINE,(0,y,-32),[(.05,0),(4,.1),(9,1.48),(12,3.66),(12.42,4.21),
              (12,4.66),(11.7,4.1),(8.7,1.94),(4,.56),(.05,.46)],GOLD,38)
        ell(FINE,(0,y,0),(2.65,2.67,2.6),BRONZE)
        for i in range(3):
            a = i*tau/3
            cord('Rope',[(0,y,0),(0,y,-5),(12*cos(a),y+12*sin(a),-28)],.24,HEMP,6)
        for n in range(3,26,3):
            box(FINE,(-1.7,side*n,0),(.16,.25,2.8 if n%2==0 else 1.7),BRONZE)


def coins():
    for i in range(7):
        p = (.24*sin(i),.29*cos(2*i),i*.57)
        wheel(FINE,p,[(.05,0),(2.72,0),(2.99,.13),(2.98,.44),(2.85,.57),(.05,.57)],
              tint(GOLD,.62+.11*(i%4)),25)
    for i in range(20):
        a = i*pi/10
        ell(FINE,plus(p,(2.58*cos(a),2.58*sin(a),.57)),(.13,.13,.08),GOLD,5)
    for i in (-1,0,1):
        cord(FINE,[plus(p,(j*.45,i*(1.75-.14*j*j),.61)) for j in range(-4,5)],
             .13,GOLD)


def bread():
    # Hand-formed flat loaves, blistered over a hot stone.
    rng = Random(477)
    for j in range(3):
        def crust(u,v):
            a = tau*u
            b = (v-.5)*3.136
            grain = sin(a*11+4*v+j)+.6*cos(7*a+12*v)
            r = cos(b)**.68*(1+.026*grain)
            return (j*1.83-2+11.4*r*cos(a), 14.9*r*sin(a)+.84*sin(j+2),
                    2.57+4.27*j+2.5*sin(b)+.41*r*grain,
                    u,v,tint((.99,.65,.29),.78+.19*grain+.11*j))
        patch('Lime',49,24,crust)
        for _ in range(18):
            u,v = rng.random(),rng.uniform(.58,.92)
            ell('Lime',crust(u,v)[:3],(rng.uniform(.49,1.4),rng.uniform(.34,1.3),.34),
                (.59,.28,.12),6)


def amphora(p,h,clay):
    with batch() as jar:
        g.jar(*p,h,clay)
    place(jar['Pot_Mud'],'Mud',lambda x,y,z: (x,y,z))
    wheel('Wood',plus(p,(0,0,h)),[(h*.093,-1.),(h*.12,h*.031),(.02,h*.03)],TAR)
    for offset in (.553,.587,.626):
        cord('Mud',[plus(p,(h*.321*cos(i*pi/18),h*.321*sin(i*pi/18),h*offset))
                    for i in range(37)],h*.009,tint(clay,.46),6)


def oil():
    amphora((0,0,0),33,(.94,.58,.23))
    # Linen tied across the mouth.
    patch('Sail',29,7,lambda u,v: ((.15+6.53*v)*cos(u*tau),
          (.15+6.53*v)*sin(u*tau),34.4-3.6*v**5+.59*v**3*sin(u*15*tau)),HEMP)
    cord('Rope',[(5.88*cos(i*pi/14),5.88*sin(i*pi/14),32.) for i in range(29)],
         .37,TAR)


def ledger():
    # Wax diptych. Standing rims protect the marks when closed.
    for side in (-1,1):
        y = 10.1*side
        box('Wood',(0,y,1.03),(28,19.53,2.06),OAK)
        box(FINE,(0,y,2.21),(25.4,16.72,.31),(.081,.043,.022))
        for k in (-1,1):
            box('Wood',(k*13.35,y,2.23),(1.31,19.53,.61),OAK)
            box('Wood',(0,y+8.98*k,2.23),(25.5,1.56,.61),OAK)
        for i in range(6):
            for j in range((i*3+side*2)%6+3):
                x = 10.-3.66*i
                yy = y-6.65+1.28*j
                cord(FINE,[(x,yy,2.404),(x-.56,yy+.15,2.406),
                           (x-1.84,yy+.32+.11*sin(i+j),2.418)],.071,(.55,.32,.12))
            if (i*3+side*2)%6>=2:
                tube(FINE,(x-.17,y-7,2.435),(x-1.68,y-1.24,2.44),.077,c=GOLD,n=5)
    for x in (-9,9):
        cord('Rope',[(x,2.49*cos(i*pi/11),1.42+1.5*sin(i*pi/11))
                     for i in range(23)],.39,TAR,6)
    tube('Wood',(12,16,3.1),(-7,10,3.1),.47,.26,HEMP,11)
    tube(FINE,(-7,10,3.1),(-9,9.33,3.1),.26,.02,BRONZE)


def crate(p):
    for i in range(3):
        for s in (-1,1):
            box('Wood',plus(p,(s*20,0,4.5+9*i)),(56,2.2,7.6),tint(OAK,.91+.068*i),pi/2)
            box('Wood',plus(p,(0,s*27,4.5+9*i)),(39,1.8,7.6),tint(OAK,.85+.051*i))
    for x in (-17,17):
        for y in (-24,24):
            box('Wood',plus(p,(x,y,13.7)),(4,4,27),TAR)
            for z in (4.5,22.5):
                ell(FINE,plus(p,(x*1.236,y,z)),(.29,.71,.69),BLACK,6)
    box('Reed',plus(p,(0,0,19)),(37,50,2),HEMP)
    with batch() as catch:
        fish()
    for j in range(3):
        place(catch[FINE],'LakeSilver',lambda x,y,z: plus(p,(.8*x+10*(j-1),.87*y+2*sin(j),z+19.4)),
              1-.081*j)


def stall():
    table(75)
    def cloth(u,v):
        x,y = 148*(u-.5),222*(v-.5)
        z = (221+u*14-11*sin(v*pi)-6*sin(u*pi)+2.18*sin(v*41+u*1.3)
             +.86*cos(v*90+u*3))
        return x,y,z
    linen = (.92,.76,.52)
    indigo = (.15,.24,.29)
    patch('Sail',20,94,cloth,linen,(1.22,1.81))
    for side in (-1,1):
        y = side*103
        for x in (-55,55):
            z = 224+14*(x+55)/110
            tube('Wood',(x,y,0),(x,y,z),4.7,3.58,OAK,12)
            ell('Wood',(x,y,z),(3.62,3.62,1.3),OAK)
            for k in range(4):
                cord('Rope',[(x+4.1*cos(i*pi/10),y+4.1*sin(i*pi/10),z-8-1.6*k)
                             for i in range(21)],.93,HEMP)
            tube('Wood',(x,y,165),(x*.31,y,z-6),2.67,c=OAK)
        tube('Wood',(-73,y,216),(73,y,230),3.2,c=OAK,n=11)
        for inset in (.049,.071,.113):
            patch('Sail',23,4,lambda u,v: plus(cloth(u,.5+side*(.5-inset)+.013*v),
                  (0,0,.56)),indigo)
    for x in (-55,55):
        z = 216+14*(x+55)/110
        cord('Wood',[(x,11*i,z-11*cos(i*pi/20)) for i in range(-10,11)],2.17,OAK,9)
    for j in range(64):
        p = cloth(0,j/63)
        cord('Rope',[p,plus(p,(-1,0,-3)),plus(p,(-1.5,sin(j),-7-1.4*sin(11*j)))],
             .26,HEMP,5)
    amphora((12,132,0),63,(.86,.45,.26))
    amphora((-24,133,0),39,(.59,.33,.21))
    crate((0,-139,0))


RECIPES = {
    'MarketSort': sorting, 'MarketFish': fish, 'MarketCatfish': lambda: fish(True),
    'MarketCarry': carry, 'MarketScale': scale, 'MarketBeam': beam, 'MarketCoin': coins,
    'MarketBread': bread, 'MarketOil': oil, 'MarketLedger': ledger, 'MarketStall': stall,
}


def build():
    result = {}
    for name,recipe in RECIPES.items():
        with batch() as groups:
            recipe()
        if name in ('MarketFish','MarketCatfish'):
            groups['LakeSilver'] = groups.pop(FINE)
        elif name in ('MarketCoin','MarketScale','MarketBeam'):
            groups['Bronze'] = groups.pop(FINE)
        result[name] = dict(groups)
    return result


def check(sets):
    assert sets.keys() == RECIPES.keys()
    for tag,parts in sets.items():
        for key,(vertices,uv,colors,faces) in parts.items():
            assert len(vertices)==len(uv)==len(colors) and faces, (tag,key)
            assert all(isfinite(x) for arr in (vertices,uv,colors) for p in arr for x in p)
            assert all(len(set(t))==3 and min(t)>=0 and max(t)<len(vertices) for t in faces)
            assert all(0<=x<=1 for c in colors for x in c)
        v = [p for arr in parts.values() for p in arr[0]]
        bounds = [(round(min(x),2),round(max(x),2)) for x in zip(*v)]
        print(tag,sum(len(x[3]) for x in parts.values()),'triangles',bounds)
        assert abs(bounds[2][0] - (-32 if tag=='MarketBeam' else 0)) < .5, tag


def install(u,sets):
    import galilee_build as b
    import galilee_materials as materials
    assert b.level.load_level(LEVEL)
    def finish(name,mat,node,link,prop,sample,vertex):
        prop(vertex,'BASE_COLOR')
        for i,key in enumerate(('ROUGHNESS','METALLIC','SPECULAR')):
            prop(node('Constant',-270,110*i,r=SPECIAL[name][i]),key)

    original = materials.folder
    try:
        materials.folder = DEST
        for name in SPECIAL:
            if not b.lib.does_asset_exist(DEST+'/Surfaces/M_'+name):
                materials.surface(name,None,finish)
    finally:
        materials.folder = original
    scene = {a.get_actor_label(): a for a in b.actors.get_all_level_actors()}
    installed = {}
    for tag,parts in sets.items():
        for material,data in parts.items():
            label = tag+'_'+material
            folder = DEST if material in SPECIAL else '/Game/Galilee'
            mat = u.load_asset(folder+'/Surfaces/M_'+material)
            assert mat, label
            digest = hashlib.sha256(repr(data).encode('ascii')).hexdigest()[:10]
            path = DEST+'/Meshes/SM_'+label+'_'+digest
            sm = b.mesh(label,data,path)
            sm.set_material(0,mat)
            assert b.lib.save_loaded_asset(sm,False), label
            actor = scene.get(label) or b.spawn(u.StaticMeshActor,label)
            assert isinstance(actor,u.StaticMeshActor)
            actor.modify()
            c = actor.static_mesh_component
            c.modify()
            c.set_mobility(u.ComponentMobility.MOVABLE)
            # Store the inactive pieces below the map for editor views.
            actor.set_actor_location_and_rotation(u.Vector(0,0,-8200),
                    u.Rotator(roll=0,pitch=0,yaw=0),False,True)
            actor.set_editor_property('tags',[u.Name(tag)])
            actor.set_actor_hidden_in_game(True)
            actor.set_actor_enable_collision(False)
            c.set_static_mesh(sm)
            c.set_material(0,mat)
            c.set_collision_profile_name('NoCollision')
            c.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
            installed[label] = (tag,actor,c)
        u.log('GALILEE '+tag+' prepared '+str(len(parts))+' meshes')
    for label,(tag,actor,c) in installed.items():
        assert not actor.get_actor_enable_collision(), label
        assert u.Name(tag) in actor.get_editor_property('tags'), label
        assert c.get_editor_property('mobility') == u.ComponentMobility.MOVABLE, label
        assert c.get_material(0) and c.get_editor_property('static_mesh'), label
    assert b.level.save_current_level()
    u.log('CHECK The Booth installed in '+LEVEL)


if __name__ == '__main__':
    previous = g.groups
    meshes = build()
    check(meshes)
    assert previous is g.groups
    try:
        import unreal
    except ImportError:
        assert build() == meshes
        print('The Booth geometry verified')
    else:
        install(unreal,meshes)
