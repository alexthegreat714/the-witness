"""Native, reusable Night Catch set pieces for Kinneret. All units are cm.

The water actors face +X, with the pivot at their waterline. Pickup pivots
are at ground level. Each actor in a group has that group's tag, is movable,
starts hidden in game and has collision disabled. Run directly for CPU checks.
Use night_install.py to put the assets into the existing Unreal level.
"""
from collections import defaultdict
from contextlib import contextmanager
from math import cos, sin, pi, tau, isfinite
from pathlib import Path
import hashlib
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
import galilee_model as g
import harbor_people as h
import skiff
from galilee_model import patch, box, cord, tube, tint, plus, rot
from harbor_people import ell

DEST = '/Game/FirstCatch/Night'
LEVEL = '/Game/FirstCatch/Kinneret'
PIVOTS = {
    'NightNet': (950, 210, g.ground(950, 210)),
    'NightOars': (1020, -113, g.ground(1020, -113)),
    'NightLamp': (1300, 40, g.ground(1300, 40)),
    'NightPatrol': (5200, 1900, -32),
    'NightWreck': (4420, -250, -32),
    'NightSail': (2360, 0, -32),
    'NightCast': (4250,-320,-32),
}
FLAMES = {'NightLamp': (23, 6., 355.), 'NightPatrol': (110, 19., 550.)}
HEMP = (.87, .63, .37)
OAK = (.66, .39, .21)
TAR = (.14, .09, .06)


@contextmanager
def batch():
    previous = g.groups
    try:
        g.groups = defaultdict(lambda: ([], [], [], []))
        yield g.groups
    finally:
        g.groups = previous


def place(buffer, material, transform, light=1.):
    v, uv, colors, faces = g.groups[material]
    start = len(v)
    v.extend(transform(*p) for p in buffer[0])
    uv.extend(buffer[1])
    colors.extend(tint(c, light) for c in buffer[2])
    faces.extend((start+i, start+j, start+k) for i,j,k in buffer[3])


def bundled_net():
    # Flattened flax roll with a cork float line and two tight cinches.
    def wrap(t, a, extra=0):
        swell = .98 + .086*cos(10*t) + .034*sin(6*a+3*t)
        swell -= .17*sum(max(0, 1-abs(t-seam)*15) for seam in (.23,.77))
        return ((t-.5)*86, sin(a)*(swell*22+extra), 16+cos(a)*(swell*15+extra))

    patch('Rope', 42, 32, lambda u,v: wrap(v,u*tau), (.38,.28,.18), (4,3))
    for t in (0., 1.):
        ell('Rope', ((t-.5)*82,0,16), (4,20,14.8), (.48,.35,.22))
    for sense in (-1,1):
        for strand in range(17):
            cord('Rope', [wrap(i/36,tau*strand/17+sense*i*.116,.72)
                          for i in range(37)], .45, tint(HEMP, .76+.09*(strand%3)), 4)
    for t in (.23,.77):
        for j in (-1,0,1):
            cord('Rope', [wrap(t+j*.019,i*pi/15,1.5) for i in range(31)], .95, HEMP, 6)
    edge = [wrap(i/42, .46+.24*sin(i*.22), 2.6) for i in range(43)]
    cord('Rope', edge, .92, HEMP)
    for i in range(1,43,5):
        ell('Wood', edge[i], (3.9,2.2,2.4), (.92,.66,.31), 9)
    # Loose turns of the hand line, resting alongside the roll.
    cord('Rope', [(9+12*cos(i*.28), -31+9*sin(i*.28), 1+.066*i)
                  for i in range(89)] + [(23,-18,8), (21,-14,23)], 1., HEMP, 7)


def spare_oars():
    with batch() as pair:
        skiff.oars()
    for key,sense in [('OarL_Wood',-1), ('OarR_Wood',1)]:
        def lay(x,y,z):
            return (sense*y-66, sense*(14+z), 3.6+x)
        place(pair[key], 'Wood', lay)
        for x in (-103,-98,-93, 55,58.5):
            cord('Rope', [(x, sense*14+3.1*cos(i*pi/8), 3.6+3.1*sin(i*pi/8))
                          for i in range(17)], .64, HEMP)
    for x in (-64,38):
        for dx in (-1,1):
            cord('Rope', [(x+dx,y,z) for y,z in
                          [(-14,.45),(-17,2),(-17,5),(-14,7),(14,7),(17,5),
                           (17,2),(14,.45),(-14,.45)]], .87, HEMP, 6)


def lamp(origin=(0,0,0), scale=1.):
    # Wheel-thrown clay reservoir, rolled lip, loop handle and pinched wick spout.
    def p(x,y,z):
        return plus(origin, (x*scale,y*scale,z*scale))
    clay = (.91,.46,.21)
    profile = [(.2,.15),(5,.15),(5.7,.65),(5.9,1.4),(8.6,3.8),
               (8.9,5.1),(8.4,6.),(6.,7.1),(5.7,7.9),(5.8,8.4),
               (5.,8.4),(4.8,7.7),(4.8,5.8),(.2,5.7)]

    def bowl(u,v):
        r,z = profile[round(v*(len(profile)-1))]
        return p(r*cos(tau*u),r*sin(tau*u),z)

    patch('Mud', 38,len(profile)-1,bowl,clay,(.42,.18))
    cord('Mud', [p(-7.8-4.7*sin(i*pi/18),0,6.1-3.85*cos(i*pi/18))
                 for i in range(19)],1.19*scale,clay,9)
    ell('Mud',p(8.8,0,5.3),(5.1*scale,3.25*scale,2.35*scale),clay,18)
    ell('Botanical',p(0,0,6.4),(4.85*scale,4.85*scale,.5*scale),TAR)
    cord('Rope',[p(5,0,7),p(9,0,7.6),p(11,0,9.2)],.82*scale,TAR)
    def fire(u,v):
        r = .055 + (1-v)**1.1 * (.8+1.8*sin(pi*v))
        return (*p(11+cos(u*tau)*r+2*v*v, sin(u*tau)*r,8.4+8.6*v),
                u,v,(1.,.63-.54*v,.16-.15*v))
    patch('Ember',16,10,fire)


def patrol():
    # A broader boat than the family skiff, carrying a raised beacon amidships.
    with batch() as boat:
        skiff.hull()
    for key,buf in boat.items():
        place(buf, key.split('_')[-1], lambda x,y,z: (x*1.25,y*1.18,z*1.12), .73)
    for style, foot, turn in [(2,(79,0,5.6),-.67),(5,(-77,-13,5.6),.59)]:
        with batch() as crew:
            h.pose('talk' if style==2 else 'rest',style,.6,.12)
        for buf in crew.values():
            place(buf,'Botanical',lambda x,y,z: plus(foot,rot((x,y,z),turn)))
    for s in (-1,1):
        tube('Wood',(0,s*24,31),(0,s*9,82),3.1,2.4,OAK)
        for i in range(3):
            cord('Rope',[(4.1*cos(t*pi/9),s*10+4.1*sin(t*pi/9),76+1.73*i)
                         for t in range(19)],1.,HEMP)
    box('Wood',(0,0,82),(34,34,3),OAK)
    lamp((-15,0,83.5),1.37)
    # Steering sweep resting on the port quarter.
    tube('Wood',(-160,-19,82),(-282,-121,-6),3.,2.3,OAK)
    ell('Wood',(-268,-109,3),(12,3,26),OAK,12,.7)


def wreck():
    # Splintered planks and a broken spar, partly submerged.
    for i,(x,y,run,angle) in enumerate([(-20,-18,196,.043), (6,0,219,.018),
                                        (5,17,168,-.046), (40,34,142,-.095)]):
        c = tint(OAK,.64+.075*i)
        box('Wood',(x,y,1),(run,16,7),c,angle)
        for j in range(4):
            a = plus((x,y,1),rot((run/2-1,j*3.8-6,0),angle))
            b = plus(a,(6+4*sin(j*4+i),.7*j,1.1*j))
            tube('Wood',a,b,2.3,.19,c,5)
    tube('Wood', (-108,38,-6),(83,-49,-1),6.,4.,TAR)
    # A slack, fully clothed figure. The hips lie low, one knee bends and
    # the head rolls towards a shoulder. Feet trail in the water.
    with batch() as man:
        h.pose('rest',3,2.,.3)
    def drifting(x,y,z):
        bend = max(0., 1.-abs(z-48)/44)*max(0.,min(1.,(y+8)/14))
        turn = .42*max(0.,min(1.,(z-135)/18))
        px,py,_ = rot((x,y,z),turn)
        return (84-z-4*bend,py+.038*z-5,18+px+10*bend-.34*max(0,56-z))
    for buf in man.values():
        place(buf,'Botanical',drifting,.74)
    for i in range(4):
        cord('Rope',[(85,-37,0),(69,-23,9),(50+i*5,-12,20),(40+i*7,10,28),
                     (50,32,8+i),(64,64,-2)], .74,tint(HEMP,.7))
    for i in range(7):
        ell('Wood',(89+i*4,33+sin(4*i)*21,1),(3.,2.,1.8),OAK,7)


def storm_sail():
    # Small reefed square of flax, with a wind-filled belly and darker sewn bands.
    mast = 82
    tube('Wood',(mast,0,4),(mast,0,284),4.3,2.6,OAK,12)
    def cloth(u,v):
        w = 2*u-1
        billow = (1-w*w)*(19+23*sin(pi*v))
        crease = sin(40*u+v*4)*1.5 + 1.25*sin(23*u+v*2)
        return (mast+7+w*41+billow+crease*(1-v),w*(98+10*v),
                127+136*v+7*w-12*(1-w*w)*(1-v))
    patch('Sail',48,21,cloth,(.94,.83,.61),(1.7,1.1))
    for offset in (.05,.086,.93):
        patch('Sail',48,1,lambda u,v: plus(cloth(u,offset+.019*v),(.44,0,0)),
              (.29,.24,.17))
    tube('Wood', (mast-39,-120,255),(mast+53,120,271),3.35,2.6,OAK,11)
    for i in range(7):
        cord('Rope',[cloth(i/6,j/16) for j in range(17)], .67, HEMP)
    for side in (-1,1):
        cord('Rope',[(mast,0,281),(28,side*75,40)],1.,HEMP)
        cord('Rope',[cloth((1+side)/2,0),(-112,side*61,40)],.87,HEMP)
    cord('Rope',[cloth(j/32,0) for j in range(33)],1.,HEMP)


def spreading_net():
    # Shallow dish with radial cords, weighted perimeter and cork floats.
    def at(i,j):
        a=(i+j*.5)*tau/32
        r=12+j*12
        return (r*cos(a),r*sin(a),27*(1-(r/120)**1.35))
    for i in range(32):
        for sign in (-1,1):
            cord('Rope',[at(i if sign>0 else i-j,j) for j in range(10)],.48,tint(HEMP,.98),4)
        ell('Wood',at(i,9),(3.5,3.5,3.1),(.9,.63,.34),7)
    cord('Rope',[at(i,9) for i in range(33)],1.,HEMP)
    cord('Rope',[at(i,0) for i in range(33)],.7,HEMP)


def build():
    result = {}
    with batch() as cloth:
        spreading_net()
    result['NightCast']=cloth
    for tag,recipe in [('NightNet',bundled_net), ('NightOars',spare_oars),
                       ('NightLamp',lamp), ('NightPatrol',patrol),
                       ('NightWreck',wreck), ('NightSail',storm_sail)]:
        with batch() as parts:
            recipe()
        result[tag] = dict(parts)
    return result



def validate(sets):
    assert sets.keys() == PIVOTS.keys()
    for tag,parts in sets.items():
        assert parts and ('Ember' in parts) == (tag in FLAMES)
        for surface,(verts,uvs,colors,faces) in parts.items():
            assert len(verts) == len(uvs) == len(colors) and faces, (tag,surface)
            assert all(isfinite(x) for seq in (verts,uvs,colors) for p in seq for x in p)
            assert all(len(tri)==3 and len(set(tri))==3 and
                       min(tri)>=0 and max(tri)<len(verts) for tri in faces)
            assert all(0<=x<=1 for c in colors for x in c)
        verts = [v for data in parts.values() for v in data[0]]
        print(tag, sum(len(data[3]) for data in parts.values()), 'triangles',
              [(round(min(axis),1),round(max(axis),1)) for axis in zip(*verts)])


def install(u, sets):
    import galilee_build as b
    import galilee_materials as materials

    assert b.level.load_level(LEVEL)
    scene = {a.get_actor_label(): a for a in b.actors.get_all_level_actors()}

    def glow(name,mat,node,link,prop,sample,vertex):
        f = node('Multiply',-400,-330)
        link(vertex,f,'A')
        link(node('Constant',-690,37,r=24.),f,'B')
        prop(f,'EMISSIVE_COLOR')

    if not b.lib.does_asset_exist(DEST+'/Surfaces/M_Ember'):
        old = materials.folder
        try:
            materials.folder = DEST
            materials.surface('Ember',None,glow)
        finally:
            materials.folder = old

    installed = {}

    def actor_for(tag,label,cls,offset=0):
        a = scene.get(label)
        if a is None:
            a = b.spawn(cls,label)
        assert isinstance(a,cls), label
        a.modify()
        component = (a.static_mesh_component if cls is u.StaticMeshActor else
                     a.get_component_by_class(u.PointLightComponent))
        component.modify()
        component.set_mobility(u.ComponentMobility.MOVABLE)
        p = plus(PIVOTS[tag], (0,0,offset))
        a.set_actor_location_and_rotation(u.Vector(*p),u.Rotator(roll=0,pitch=0,yaw=0),False,True)
        tags = [u.Name(tag)]
        if offset:
            tags.append(u.Name(tag+'Flame'))
        a.set_editor_property('tags',tags)
        a.set_actor_hidden_in_game(True)
        a.set_actor_enable_collision(False)
        installed[label] = (tag,a,component)
        return component

    for tag,parts in sets.items():
        for material,data in parts.items():
            label = tag+'_'+material
            folder = DEST if material=='Ember' else '/Game/Galilee'
            mat = u.load_asset(folder+'/Surfaces/M_'+material)
            assert mat, label
            digest = hashlib.sha256(repr(data).encode('ascii')).hexdigest()[:10]
            path = DEST+'/Meshes/SM_'+label+'_'+digest
            sm = b.mesh(label,data,path)
            sm.set_material(0,mat)
            assert b.lib.save_loaded_asset(sm,False), label
            c = actor_for(tag,label,u.StaticMeshActor)
            c.set_static_mesh(sm)
            c.set_material(0,mat)
            c.set_collision_profile_name('NoCollision')
            c.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
            if material=='Ember':
                c.set_editor_property('cast_shadow',False)
        if tag in FLAMES:
            height,power,radius = FLAMES[tag]
            light = actor_for(tag,tag+'_Light',u.PointLight,height)
            light.set_editor_property('intensity',power)
            light.set_editor_property('cast_shadows',False)
            light.set_editor_property('attenuation_radius',radius)
            light.set_editor_property('source_radius',6.)
            light.set_light_color(u.LinearColor(1.,.41,.105,1.))
        u.log('GALILEE '+tag+' installed '+str(len(parts))+' meshes')
    for label,(tag,actor,c) in installed.items():
        assert not actor.get_actor_enable_collision(), label
        assert u.Name(tag) in actor.get_editor_property('tags'), label
        assert c.get_editor_property('mobility') == u.ComponentMobility.MOVABLE, label
        if isinstance(actor,u.StaticMeshActor):
            assert c.get_material(0) and c.get_editor_property('static_mesh'), label
    assert b.level.save_current_level()
    u.log('CHECK Night Catch installed in '+LEVEL)


if __name__ == '__main__':
    previous = g.groups
    meshes = build()
    validate(meshes)
    assert previous is g.groups
    try:
        import unreal
    except ImportError:
        assert build() == meshes, 'Night geometry must be deterministic'
        print('Night Catch geometry verified')
    else:
        install(unreal,meshes)
