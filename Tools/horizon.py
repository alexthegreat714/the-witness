"""Galilee's opposite shore. Run directly to validate the meshes without Unreal."""
from collections import defaultdict
from math import cos, sin, pi, sqrt, isfinite
from random import Random

import galilee_model as geo


def saturate(x):
    return min(1., max(0., x))


def ramp(x):
    x = saturate(x)
    return x*x*(3-2*x)


def blend(a, b, weight):
    return tuple(x+(y-x)*weight for x,y in zip(a,b))


# Gentle uplands cut by steep-sided wadis. Distances are compressed for atmosphere
# and parallax, independently of the vertical appearance of each ridge.
BANDS = [
    ('Foothills', 34500, 1800, 38),
    ('Scarps',    63300, 1632, 32),
    ('Highlands', 101500, 1416, 27),
]


def relief(band, angle, v):
    a = angle
    b = band
    base = BANDS[b][1]
    c = a+1.91*b
    # Preserve the coastline through irregular fingers of land.
    radius = base*(.808+.681*v+.097*cos(c*5+.3)+.042*sin(c*11)
                   + .024*cos(c*24)+.009*sin(c*40))
    # Branch and bend tributaries as they descend the slope.
    p = c+.053*sin(9*c+v*2)+.035*sin(3*c+8*v)+.011*sin(c*20+16*v)
    q = p+.009*sin(35*p+12*v)+.004*cos(68*c-6*v)
    rift = abs(sin(13*p+.6*cos(22*p)+1.4*v))
    spur = abs(cos(36*q+4*v+sin(p*12-6*v)))
    cut = abs(sin(69*q+v*10+sin(29*p)))
    grain = sin(c*122+v*7)*.43+.31*sin(q*220-v*13)+.26*sin(c*327+v*16)
    # Different broad silhouettes put a saddle behind the main pair of sails.
    spine = .54+.22*cos(7*c+v*1.4)+.16*sin(3*c+.4)+.08*cos(14*p)
    height = (.019+.040*spine, .061+.055*spine, .098+.066*spine)[band]
    flank = .057*sin(8*c+v)+.029*sin(19*c+2*v)
    slope = v+flank
    crest = (ramp((slope-.01)/.62)*.63 + .37*ramp((slope-.275)/.264))
    crest *= 1-ramp((slope-.616)/.315)
    erosion = (.55+.36*sqrt(rift)+.19*spur+.092*cut+.046*grain)
    z = base*(height*erosion*crest - .005)
    # Lower alluvial shelf meets the water. Raise a few limestone ledges.
    if b == 0:
        z += (112+53*sin(15*c)+29*cos(43*c))*ramp(v/.105)*(1-ramp((v-.16)/.25))
    if b == 1:
        z += 222*ramp((slope-.396+.018*spur)/.048)*crest
    # Use the rock scan at an oblique angle. This hides rings around the lake.
    x, y = radius*cos(a), radius*sin(a)
    uv = ((.42*x+.91*y)/2150, (.88*x-.43*y+.64*z)/2150)
    scrub = saturate((.65-rift)*1.6+(.46-spur)*.52+.27*grain+.19*sin(q*90+17*v))
    dark = ((.036,.052,.030),(.052,.074,.069),(.091,.119,.141))[b]
    light = ((.343,.212,.094),(.304,.19,.108),(.207,.168,.142))[b]
    dry = blend(light,(.435,.342,.218),.37*ramp((cut+.25*grain-.76)*5))
    tint = blend(dry,dark,ramp(scrub*1.4))
    # Exposed rock strata on the sun-facing broken escarpment.
    if b == 1:
        ledge = ramp((slope-.40)*46)*ramp((.49-slope)*41)
        tint = blend(tint,(.432,.337,.25),ledge*.64*spur)
    return (x,y,z), uv, geo.tint(tint,.77+.18*grain+.13*spur), scrub


def ridge(band):
    name, _, width, depth = BANDS[band]

    def sample(u,v):
        # Twice the angular detail in front of the player as behind them.
        t = 2*u-1
        angle = pi*(.51*t+.49*t**3)
        pos, uv, shade, _ = relief(band,angle,v)
        return (*pos,*uv,shade)
    geo.patch(name,width,depth,sample,reverse=True)


def surface(band, angle, v):
    """Snap objects to the generated triangles rather than the analytic height function."""
    label, _, m, n = BANDS[band]
    t = angle/pi
    for _ in range(6):
        t -= (.51*t+.49*t**3-angle/pi)/(.51+1.47*t*t)
    col = (t+1)*m/2
    row = v*n
    i, j = int(col), int(row)
    idx = i+j*(m+1)
    s, r = col-i, row-j
    pts = geo.groups[label][0]
    if s+r < 1:
        verts = (pts[idx],pts[idx+1],pts[idx+m+1])
        weights = (1-s-r,s,r)
    else:
        verts = (pts[idx+m+2],pts[idx+1],pts[idx+m+1])
        weights = (s+r-1,1-r,1-s)
    return tuple(sum(weight*value for weight,value in zip(weights,axis)) for axis in zip(*verts))


def details():
    rnd = Random(1425)
    r = rnd.uniform
    group = 'LakesideGroves'
    # Small crowns, including slender cypresses, grow in groups along runoff
    # channels. Embedded bases keep silhouettes connected on steep inclines.
    def crown(x,y,z,width,height,shade):
        n = 6
        verts, uv, cols, faces = geo.groups[group]
        start = len(verts)
        tilt = r(-.23,.23)*width
        for j in range(2):
            for k in range(n):
                a = 2*pi*k/n
                radius = (.72 if j else 1.)*width*r(.82,1.18)
                verts.append((x+cos(a)*radius+tilt*j, y+sin(a)*radius,
                              z+height*((.63 if j else -.33)+r(-.075,.066))))
                uv.append((k/n, j*.75))
                cols.append(geo.tint(shade, r(.77,1.1) if j else .34))
                lo,hi = start+k,start+(k+1)%n
                if j:
                    faces.append((lo+n,start+n*2,hi+n))
                else:
                    faces.extend(((lo,lo+n,hi),(hi,lo+n,hi+n)))
        verts.append((x+tilt,y,z+height))
        cols.append(geo.tint(shade,1.52))
        uv.append((.5,1.))

    for b, count in ((0,660),(1,238)):
        for i in range(count):
            a = r(-1.5,1.5) if i%6 else r(-pi,pi)
            v = r(.079,.34) if not i%3 else r(.155,.66)
            p, _, _, scrub = relief(b,a,v)
            if p[2]<34 or (v>.16 and scrub<r(.08,.71)):
                continue
            leaves = blend((.018,.036,.019),(.085,.102,.047),rnd.random())
            for k in range(rnd.randint(3,7)):
                x,y,z = surface(b,a+r(-.019,.019),v+r(-.033,.033))
                if z<32:
                    continue
                w = r(58,152)*(1+.48*b)
                h = w*r(.91,1.62)
                if rnd.random()<.087:
                    w *= .48
                    h *= 1.87
                crown(x,y,z-25,w,h,geo.tint(leaves,r(.73,1.25)))

    # Clusters of courtyard buildings, sparsely set among the trees. Place on
    # the flat ground nearest the water, well behind the outermost fishing boat.
    for azimuth, count in [(-.74,9),(-.385,13),(.12,6),(.64,16),(1.16,8)]:
        for k in range(count):
            az = azimuth + r(-.052,.052)
            for i in range(9,27):
                x,y,z = surface(0,az,i*.01)
                if z>48:
                    break
            if z<22 or z>144:
                continue
            w,d,h = r(200,365),r(264,442),r(153,243)
            theta = az+r(-.29,.29)
            earth = blend((.22,.115,.061),(.58,.409,.237),rnd.random())
            geo.box(group,(x,y,z+(h-186)*.5),(w,d,h+186),earth,theta)
            geo.box(group,(x,y,z+h),(w+12,d+12,18),geo.tint(earth,1.18),theta)
            door = geo.plus((x,y,z+24),geo.rot((-w/2-4,r(-d*.25,d*.25),0),theta))
            geo.box(group,door,(12,55,146),(.013,.017,.015),theta)
            if k%3 == 1:
                crown(x-w*.62,y+d*.55,z,72,h+156,(.031,.053,.021))


def geometry():
    previous = geo.groups
    geo.groups = defaultdict(lambda:([],[],[],[]))
    try:
        for b in range(len(BANDS)):
            ridge(b)
        details()
        return geo.groups
    finally:
        geo.groups = previous


def build(folder):
    """Replace only the previous terrain in the active copy, never save the map."""
    import unreal as u
    import galilee_materials as materials
    import galilee_build as base
    import harbor_level as harbor
    path = folder.rstrip('/')+'/Backdrop'
    existing = [a for a in base.actors.get_all_level_actors()
                if a.get_actor_label().startswith('Horizon') and a.get_actor_label().endswith('_Hills')]
    assert len(existing)==3, [a.get_actor_label() for a in existing]
    segments = geometry()

    install(folder,path,base,materials,segments,harbor,existing)

def shore_shader(name,mat,node,link,prop,sample,vertex):
        import unreal as u
        scan = node('TextureSample',-890,-85,
                    texture=u.load_asset('/Game/Galilee/Maps/HillsColor'),
                    sampler_type=u.MaterialSamplerType.SAMPLERTYPE_COLOR)
        custom = []
        for key in ['Pigment','GroundScan']:
            arg = u.CustomInput()
            arg.set_editor_property('input_name',key)
            custom.append(arg)
        mottling = node('Custom',-394,-265,code="""
            float dusty = dot(GroundScan.rgb, float3(.38,.48,.14));
            float3 tint = Pigment.rgb * float3(.59,.73,.81);
            float luma=dot(tint,float3(.24,.68,.08));
            return lerp(tint,float3(luma*.71,luma*.88,luma),.22)*(.16+min(.82,dusty*3.2));
            """, inputs=custom,output_type=u.CustomMaterialOutputType.CMOT_FLOAT3,
            description='Dry grass and limestone')
        link(vertex,mottling,'Pigment')
        link(scan,mottling,'GroundScan')
        prop(mottling,'BASE_COLOR')
        rock = node('TextureSample',-690,318,
            texture=u.load_asset('/Game/Galilee/Maps/HillsNormal'),
            sampler_type=u.MaterialSamplerType.SAMPLERTYPE_NORMAL)
        prop(rock,'NORMAL')
        prop(node('Constant',-260,60,r=.91),'ROUGHNESS')
        prop(node('Constant',-260,158,r=.09),'SPECULAR')

def install(folder,path,base,materials,segments,harbor,existing):
    import unreal as u
    name='OppositeShore'
    target=path+'/Surfaces/M_'+name
    if not base.lib.does_asset_exist(target):
        before = materials.folder
        try:
            materials.folder=path
            materials.surface(name,None,shore_shader)
        finally:
            materials.folder=before
    mat = u.load_asset(target)
    assert mat
    for label, data in segments.items():
        asset = path+'/SM_'+label
        if base.lib.does_asset_exist(asset):
            sm = u.load_asset(asset)
        else:
            sm = base.mesh(label,data,asset)
            sm.set_material(0,mat)
            assert base.lib.save_loaded_asset(sm,False)
        harbor.place('EastBank_'+label,sm,mat,False)
    assert base.actors.destroy_actors(existing)
    u.log('GALILEE shoreline restored with '+str(len(segments))+' landscape meshes')


if __name__ == '__main__':
    groups = geometry()
    for name,(xyz,uv,col,faces) in groups.items():
        print(name,len(xyz),'vertices',len(faces),'triangles')
        assert len(xyz)==len(uv)==len(col)
        assert all(isfinite(s) for row in xyz+uv+col for s in row)
        assert all(len(set(f))==3 and 0<=min(f) and max(f)<len(xyz) for f in faces)
    for b in range(3):
        ratios = []
        for i in range(-60,61):
            column = [relief(b,i/60,t/60)[0] for t in range(61)]
            assert column[0][2] < -32 and column[-1][2] < -32
            ratios.append(max(z/sqrt(x*x+y*y) for x,y,z in column))
        print('Skyline %d min %.3f mean %.3f max %.3f' % (b,min(ratios),sum(ratios)/len(ratios),max(ratios)))
