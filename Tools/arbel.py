"""Arbel approach between Magdala and Tiberias, in Kinneret's western valley.

Units are cm. X decreases uphill. Add 298500 to local Y to get world Y.
The only new colliders are the continuous climb, the shelter and the crags.
"""
from pathlib import Path
from random import Random
from math import cos, sin, tau, pi, isfinite
import sys
import hashlib
import json

sys.path.insert(0,str(Path(__file__).resolve().parent))
import galilee_model as g
from galilee_model import box, tube, cord, patch, plus, tint, stone
from night_props import LEVEL, batch, HEMP, OAK, TAR
from market_props import basket, amphora
from roads_land import floor, smooth
from harbor_people import ell

DEST = '/Game/FirstCatch/Arbel'
ORIGIN = (0,298500,0)
# Distances west, local y, height. The final plateau contains the camp.
TRAIL = [(50,100,-4), (950,200,145), (2100,600,500), (3150,-600,940),
         (4200,600,1390), (4780,90,1655), (4960,0,1700),
         (5320,0,1700), (6060,0,1700)]
BLOCKING = {'Trail','Face','Cave'}
MATERIAL = {'Trail':'Ground','Face':'Rock','Cave':'Rock','Stones':'Rock',
            'Grasses':'Botanical','Wood':'Wood','Reed':'Reed','Mud':'Mud',
            'Rope':'Rope','Sail':'Sail','Ash':'Botanical'}
TREES = [('NetshadeGrove',1450,-222,428), ('CourtyardGrove',2550,246,471),
         ('CourtyardGrove',3490,-226,411), ('NetshadeGrove',4450,281,370),
         ('Rosemary',2230,-147,84), ('Rosemary',3710,130,86),
         ('Thyme',2910,148,54), ('Oleander',1730,223,183)]


def course(d):
    for a,b in zip(TRAIL,TRAIL[1:]):
        if d <= b[0]:
            t = max(0.,(d-a[0])/(b[0]-a[0]))
            y = a[1]+(b[1]-a[1])*(.55*t+.45*smooth(t))
            h = a[2]+(b[2]-a[2])*t
            break
    else:
        y,h = 0.,1700.
    w = 215+63*sin(.0047*d)+34*cos(.0027*d)+340*smooth((d-4260)/620)
    if 2100<=d<=4200:
        w += 96
    return y,h,w


def route(d,offset):
    y,h,w = course(d)
    y += offset
    rough = (1.8*sin(d*.037+y*.041)+1.45*cos(d*.027-y*.033))*min(1,abs(offset)/130)
    shoulder = 29*smooth((abs(offset)-w*.68)/(w*.32))
    return (-d,y,h+rough-shoulder)


def mountain(r):
    distances = sorted(set(list(range(50,6060,25))+[a[0] for a in TRAIL]))
    def tread(u,v):
        d = distances[round(u*(len(distances)-1))]
        width = course(d)[2]
        a = 2*v-1
        x,y,z = route(d,width*a)
        wear = .93-.58*smooth((abs(a)-.26)/.68)+.037*sin(d*.054+y*.14)
        return x,y,z,x/225,y/225,tint((1.,.84,.62),wear)
    patch('Trail',len(distances)-1,32,tread,reverse=True)

    # Layered exposed cliff faces. Each ledge juts out independently, while
    # its upper seam is precisely shared with the edge of the walkable path.
    for side in (-1,1):
        def wall(u,v):
            d = distances[round(u*(len(distances)-1))]
            cy,cz,width = course(d)
            x,y,z = route(d,side*width)
            ledge = (.61+.22*cos(.009*x)+.17*sin(.021*x+10*v))
            variation = 26*sin(.013*d+2*v)+14*cos(.062*d+9*v)
            y += side*(v*(190+620*ledge)+smooth(v*11)*variation+36*sin(v*58))
            z -= v*(cz+85)
            umber = .56+.19*cos(58*v+.35*sin(.01*d))+.14*ledge+.09*sin(d*.04)
            return x,y,z,d/290,z/270,tint((.92,.84,.7),umber)
        patch('Face',len(distances)-1,44,wall,reverse=side<0)
        for j in range(68):
            d = r(1360,5990)
            y,h,w = course(d)
            z = r(.13,.8)*h
            stone('Stones',(-d,y+side*(w+(h-z)*.43+90),z),
                  (r(67,218),r(80,199),min(r(120,380),h-z-9)),
                  tint((.88,.79,.64),r(.64,.93)),9,.44)

    # Backstop and a recessed cave, with ribs sweeping into a single brow.
    for i in range(10):
        x = -5780-r(130,655)
        y = -1845+i*411
        top = r(1900,2730)
        stone('Cave',(x,y,top*.46),(r(365,550),r(422,788),top*.6),
              tint((.88,.77,.65),r(.64,.93)),15,.32)
    for s in (-1,1):
        for j in range(4):
            stone('Cave',(-5100-j*258,s*(545+55*sin(j)),1160),
                  (r(216,360),r(176,236),r(960,1260)),
                  tint((.78,.69,.58),r(.59,1)),14,.35)
    for k in range(3):
        stone('Cave',(-5620-k*86,0,2268+185*k),
              (r(616,795),r(714,887),184),(.63,.56,.47),17,.36)
    for s in (-1,1):
        for k in range(5):
            d = 5780+154*k
            stone('Face',(-d,s*(790+299*k),385),
                  (r(450,850),r(610,930),r(817,1530)),(.66,.58,.51),10,.49)


def verge(r):
    # Broken outcrops, loose scree, and drifts of bent wild grain rooted
    # directly on the trail mesh, with the worn central strip kept clear.
    for j in range(80):
        d = r(640,4780)
        s = (-1,1)[j%2]
        a = r(.7,.94)
        for i in range(4):
            u = d+r(-80,80)
            side = s*a*course(u)[2]
            p = route(u,side)
            h = r(4,32)
            stone('Stones',plus(p,(0,0,-h*.4)),(h*1.41,h,h*.84),
                  tint((.85,.74,.61),r(.69,1.)),6,.56)
        for k in range(8):
            u = d+r(-96,96)
            y = s*course(u)[2]*r(.56,.95)
            c = tint((.47,.43,.14),r(.53,1.28))
            for i in range(8):
                x,v,z = route(u+r(-12,12),y+r(-9,9))
                a0 = r(0,tau)
                h = r(14,51)
                b = r(4,16)
                def blade(t,f):
                    w = (t-.5)*(1.91-1.76*f)
                    return (x+b*f*f*cos(a0)+w*sin(a0)+4*f*f,
                            v+b*f*f*sin(a0)-w*cos(a0),z-4+h*f,
                            t,f,tint(c,.39+.78*f))
                patch('Grasses',1,3,blade)
                if i==1 and j%3==0:
                    p = blade(.5,1)[:3]
                    tube('Grasses',p,plus(p,(2,0,6)),.85,.19,(.71,.55,.22),5)
    for j in range(300):
        d = r(490,4870)
        p = route(d,r(-.58,.58)*course(d)[2])
        h = r(1.3,5.9)
        stone('Stones',p,(1.33*h,h,.53*h),(.68,.6,.51),5,.75)


def camp(r):
    # The hearth is just outside the canopy. Leave the shelter mouth open.
    z = 1700
    p = (-5150,182,z)
    ell('Ash',p,(53,48,2.7),(.091,.072,.054),18)
    for j in range(15):
        a = tau*j/15
        stone('Stones',plus(p,(54*cos(a),45*sin(a),4)),(12,13,r(7,15)),
              tint((.65,.56,.48),r(.36,.94)),7,.62)
    for j in range(9):
        a = r(0,pi)
        tube('Wood',plus(p,(-32*cos(a),-26*sin(a),4)),plus(p,(27*cos(a),26*sin(a),7)),
             r(2.2,4.),c=(.074,.05,.034))
    for i in range(46):
        ell('Ash',plus(p,(r(-34,34),r(-23,23),r(2.,6.))), (3.3,2.,1.8),
            tint((.46,.39,.33),r(.11,.7)),6)
    basket((-5314,-154,z),23,26,29,True)
    basket((-5370,-193,z),21,19,31)
    amphora((-5408,-155,z),62,(.88,.49,.24))
    amphora((-5416,-111,z),39,(.66,.29,.13))
    amphora((-5092,252,z),30,(.47,.24,.15))
    # Low sun shade knotted to two poles, with handwoven stripes.
    for x in (-5450,-5000):
        tube('Wood',(x,-119,z-4),(x,-119,z+213),4.1,2.86,OAK,10)
        cord('Rope',[(x,-119,z+202),(x+75,-295,z+263)],1.2,HEMP)
        for k in range(4):
            cord('Rope',[(x+3.41*cos(i*pi/9),-119+3.41*sin(i*pi/9),z+201-2*k)
                         for i in range(19)],1.03,HEMP)
    def canopy(u,v):
        return (-5450+450*u,-119-227*v,
                z+203+55*v-24*sin(pi*u)-18*sin(pi*v)+2.71*sin(26*u+v*2))
    patch('Sail',36,19,canopy,(.76,.54,.28),(2,1.4))
    for t in (.04,.087,.91,.95):
        patch('Sail',36,2,lambda u,v:plus(canopy(u,t+.018*v),(0,0,-.68)),
              (.29,.15,.089))
    box('Reed',(-5125,-221,z+1),(196,109,3),HEMP)
    tube('Sail',(-5211,-270,z+15),(-5211,-173,z+15),13,12,(.39,.23,.14),18)
    for i in range(3):
        box('Wood',(-5378+4*i,195,z+10+13*i),(90,29,12),tint(OAK,.71+.12*i),.17)


def build():
    rng = Random(2827)
    original = g.R.getstate()
    try:
        g.R.seed(2813)
        with batch() as layers:
            mountain(rng.uniform)
            verge(rng.uniform)
            camp(rng.uniform)
        return dict(layers)
    finally:
        g.R.setstate(original)


def verify(layers):
    assert layers.keys()==MATERIAL.keys(),layers.keys()
    for k,(v,uv,c,f) in layers.items():
        assert len(v)==len(uv)==len(c) and f
        assert all(isfinite(x) for seq in (v,uv,c) for p in seq for x in p)
        assert all(len(set(t))==3 and min(t)>=0 and max(t)<len(v) for t in f)
    for a,b in zip(TRAIL,TRAIL[1:]):
        assert 0 <= (b[2]-a[2])/(b[0]-a[0]) < .5
    print('Arbel',len(layers),'layers',sum(len(x[3]) for x in layers.values()),'triangles')



def check_path(layers):
    """CPU contact probes along the whole route, including the cave entrance."""
    import numpy as np
    tris = {k:np.asarray(layers[k][0])[layers[k][3]] for k in BLOCKING}
    for d in range(220,5340,25):
        mid,h,_ = course(d)
        for delta in (-44.,0.,44.):
            x,y = -d,mid+delta
            for key,tri in tris.items():
                subset = tri[(tri[:,:,0].min(axis=1)<=x)&(tri[:,:,0].max(axis=1)>=x)]
                a,b,c = subset.transpose(1,0,2)
                u,v = b-a,c-a
                det = u[:,0]*v[:,1]-u[:,1]*v[:,0]
                det[abs(det)<1.e-9] = np.nan
                s = ((x-a[:,0])*v[:,1]-(y-a[:,1])*v[:,0])/det
                t = (u[:,0]*(y-a[:,1])-u[:,1]*(x-a[:,0]))/det
                hit = (s>=-1e-7)&(t>=-1e-7)&(s+t<=1.0000001)
                heights = (a[:,2]+s*u[:,2]+t*v[:,2])[hit]
                if key=='Trail':
                    assert len(heights) and abs(heights-h).max()<7,(x,y,h,heights)
                else:
                    assert not any(h-4<z<h+208 for z in heights),(key,x,y,h,heights)
    print('Verified 3 lanes up to the shelter and 208 cm of headroom')


def install(u,layers):
    import galilee_build as b
    assert b.level.load_level(LEVEL)
    scene = {a.get_actor_label():a for a in b.actors.get_all_level_actors()}
    assert 'West_Valley_Fields' in scene
    # Bring the existing orchard up to date without rebuilding three towns.
    import roads_land as land
    for i,(kind,x,y,z,*_) in enumerate(land.plantings()):
        if not (-1400<x<-900 and 7600<y<8140 and kind.endswith('Grove')):continue
        for suffix in ['Leaf','Bark']:
            tree=scene.get('WestGrove_%04d_'%i+suffix)
            if tree:
                tree.modify()
                tree.set_actor_location(u.Vector(*plus(land.ORIGIN,(x,y,z))),False,True)
                u.log('CHECK Arbel orchard '+tree.get_actor_label())
    def staged(name,sm,p,solid=False,yaw=0,scale=1.,mat=None):
        key = 'Arbel_'+name
        a = scene.get(key) or b.spawn(u.StaticMeshActor,key,*plus(ORIGIN,p))
        a.modify()
        a.set_actor_location_and_rotation(u.Vector(*plus(ORIGIN,p)),
            u.Rotator(roll=0,pitch=0,yaw=yaw),False,True)
        a.set_actor_scale3d(u.Vector(scale,scale,scale))
        a.set_editor_property('tags',[u.Name('Arbel')])
        c = a.static_mesh_component
        c.modify()
        c.set_static_mesh(sm)
        if mat:
            c.set_material(0,mat)
        c.set_collision_profile_name('BlockAll' if solid else 'NoCollision')
        c.set_collision_enabled(u.CollisionEnabled.QUERY_AND_PHYSICS if solid else u.CollisionEnabled.NO_COLLISION)
        a.set_actor_enable_collision(solid)
        assert a.get_actor_enable_collision()==solid and c.get_material(0),key
    for name,data in layers.items():
        label = 'Arbel_'+name
        mat = u.load_asset('/Game/Galilee/Surfaces/M_'+MATERIAL[name])
        assert mat,label
        digest = hashlib.sha256(repr(data).encode('ascii')).hexdigest()[:10]
        sm = b.mesh(label,data,DEST+'/Meshes/SM_'+label+'_'+digest)
        sm.set_material(0,mat)
        assert b.lib.save_loaded_asset(sm,False)
        staged(name,sm,(0,0,0),name in BLOCKING,mat=mat)
        u.log('GALILEE '+label+' '+str(len(data[3])))
    models = json.loads((Path(__file__).resolve().parents[1]/'ArtSource/TreeGen/Export/models.json').read_text())
    for i,(key,d,offset,height) in enumerate(TREES):
        info = models[key]
        p = plus(route(d,offset),(0,0,-7))
        for k,part in enumerate(info['parts']):
            sm = u.load_asset('/Game/FirstCatch/TreeGen/Meshes/SM_'+part['file'])
            assert sm,key
            staged('Grove_%02d_%02d'%(i,k),sm,p,yaw=(i*133)%360,scale=height/info['height'])
    assert b.level.save_current_level()
    u.log('CHECK Arbel installed in '+LEVEL)


if __name__ == '__main__':
    data = build()
    verify(data)
    try:
        import unreal
    except ImportError:
        check_path(data)
        assert data==build()
        print('Arbel geometry verified')
    else:
        install(unreal,data)
