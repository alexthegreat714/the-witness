"""Harvest props in the Kinneret level. Run directly to validate geometry on CPU."""
from math import cos,sin,pi,tau,floor,isfinite,exp,sqrt
from collections import defaultdict
from random import Random
import galilee_model as g

FOLDER='/Game/FirstCatch/Finish/Dressing'
TAN=(.50,.297,.126)
RUST=(.335,.108,.053)
LINEN=(.52,.414,.277)
INDIGO=(.031,.066,.108)

def surface(x,y):
    """Barycentric height on the existing path and shingle grids."""
    def lerp(a,b,t):return a+(b-a)*t
    def tri(a,b,c,d,u,v):
        return a+u*(b-a)+v*(c-a) if u+v<=1 else d+(1-u)*(c-d)+(1-v)*(b-d)
    xs,ys=9300/160,10400/174
    u,v=(x+6540)/xs,(y+5200)/ys
    x0,y0=floor(u)*xs-6540,floor(v)*ys-5200
    path=tri(*(g.ground(x0+i*xs,y0+j*ys) for j in range(2) for i in range(2)),u%1,v%1)
    if x<1200:return path
    ys=9000/205
    v=(y+4500)/ys
    y0=floor(v)*ys-4500
    def start(t):return 1330+78*sin(.008*t)+50*cos(.018*t)
    u=(x-lerp(start(y0),start(y0+ys),v%1))/(1280/49)
    if u<0:return path
    def sample(i,j):
        yy=y0+j*ys
        t=(floor(u)+i)/49
        xx=start(yy)+1280*t
        return g.ground(xx,yy)+3*sin(t*4)+2*cos(.052*yy+.034*xx)-6*exp(-t*20)
    return max(path,tri(*(sample(i,j) for j in range(2) for i in range(2)),u%1,v%1))

def cane(points,radius,col,kind='Cane',n=6):
    """Continuous swept strand, with transported normal."""
    pts=list(points)
    side=(0.,0.,1.)
    frame=[]
    for i,p in enumerate(pts):
        t=g.unit([b-a for a,b in zip(pts[max(0,i-1)],pts[min(i+1,len(pts)-1)])])
        up=g.unit(g.cross(t,side))
        if not any(up): up=g.unit(g.cross(t,(1.,0.,0.)))
        side=g.cross(up,t)
        frame.append((p,side,up))
    def circle(u,v):
        p,a,b=frame[round(v*(len(frame)-1))]
        return tuple(p[i]+radius*(a[i]*cos(tau*u)+b[i]*sin(tau*u)) for i in range(3))
    g.patch(kind,n,len(frame)-1,circle,col,(radius*.27,len(frame)/16))

def ring(x,y,z,r,w,col):
    cane(((x+r*cos(t),y+r*sin(t),z) for t in [j*tau/48 for j in range(49)]),w,col)

def throw(x,y,z,h,az,col):
    # Hand-turned belly with throwing lines and slightly asymmetric bifid handles.
    profile=[(.131,0),(.145,.048),(.137,.071),(.175,.142),(.228,.258),
             (.264,.38),(.273,.476),(.265,.582),(.245,.657),(.217,.709),
             (.162,.765),(.104,.805),(.091,.827),(.09,.944),(.11,.954),
             (.122,.982),(.118,.999),(.09,1.),(.082,.971),(.07,.83),(.08,.70),(.001,.69)]
    def lathe(u,v):
        i=round(v*(len(profile)-1));r,k=profile[i]
        r*=h*(1+.009*sin(3*tau*u-7*k)+.005*sin(5*tau*u+8*k))
        c=[1,.88,.67,.72,.80,.85,.96,.925,.85,.94,.91,1,.86,.88,.77,1,.93,.87,.35,.13,.06,.01][i]
        return x+r*cos(tau*u),y+r*sin(tau*u),z+k*h,u,k,g.tint(col,c*(1+.086*sin(4*tau*u+5*v)))
    g.patch('Clay',44,len(profile)-1,lathe)
    for side in [-1,1]:
        def handle(v):
            reach=h*side*(.082+.114*v+.078*sin(pi*v)**.81)
            return x+reach*cos(az),y+reach*sin(az),z+h*(.928-.242*v+.023*sin(pi*2*v))
        cane([handle(j/17) for j in range(18)],h*.026,g.tint(col,.87),'Clay',9)
    for k,r in [(.666,.241),(.686,.231),(.700,.222)]:
        cane([(x+h*r*cos(j*tau/50),y+h*r*sin(j*tau/50),z+h*k) for j in range(51)],
             .0049*h,g.tint(col,.49),'Clay',5)

def basket(x,y,z,w,h,rng):
    def point(a,t,b=0):
        r=w*(.728+.272*t)+.92*sin(pi*t)+b
        return x+r*cos(a),y+r*sin(a),z+h*t
    # Over-under warp and weft with alternating stain and a bound rim.
    g.patch('Cane',32,4,lambda u,v:point(u*tau,v,-.51),g.tint(TAN,.20))
    for j in range(28):
        a=j*tau/28
        cane([point(a,i/5) for i in range(6)],.72,g.tint(TAN,rng.uniform(.41,.84)),n=4)
    for i in range(22):
        def strand(a):
            return point(a,i/21+.006*sin(a*3+i*.5),.88*cos(a*14+i*pi))
        gain=.22 if i in (3,17,18) else rng.uniform(.63,1.08)
        cane((strand(j*tau/56) for j in range(57)),h*.024,g.tint(TAN,gain),n=5)
    ring(x,y,z+h,w,1.36,g.tint(TAN,.75))
    for j in range(32):
        a=j*tau/32
        cane(((x+(w+1.37*cos(q))*cos(a),y+(w+1.37*cos(q))*sin(a),z+h+1.37*sin(q))
              for q in [i*tau/8 for i in range(9)]),.37,g.tint(TAN,.97),n=4)
    for a in [.29,.29+pi]:
        def handle(t):
            return point(a+.67*(t-.5),.95+.255*sin(t*pi),1.25*sin(t*pi))
        cane((handle(i/12) for i in range(13)),1.25,g.tint(TAN,.65))
    # Inset liner supporting the catch or fruit.
    g.patch('Cane',32,2,lambda u,v:(x+w*.975*(v+.001)*cos(tau*u),y+w*.975*(v+.001)*sin(tau*u),z+h-4),
            g.tint(TAN,.45),reverse=True)

def fish(x,y,z,d,a,c,m):
    """Silvery lake fish lying on a flank, with bronze gill cover and split caudal fin."""
    def local(u,v,h):return g.plus((x,y,z),g.rot((u*d,v*d,h*d),a))
    def body(u,v):
        k=.016+.984*(sin(v*pi)**.66)*(1.17-.62*v)
        f=cos(tau*u)
        colour=(.106,.184,.167) if f>.35 else (.325,.407,.388) if f>-.55 else (.63,.61,.45)
        shade=1-.27*(sin(v*14*pi)**8)*max(0.,f+.45)
        return (*local(.872*v-.5,.144*k*f+.027*sin(pi*v*2),.091*k*sin(tau*u)),
                v,u,g.tint(colour,shade*c))
    g.patch(m,20,32,body)
    for s in [-1,1]:
        def fin(u,v):
            return local(.319+v*(.138+.065*u),s*(.012+.025*u+.084*v*u),.002+.01*sin(17*u)*v)
        g.patch(m,7,2,fin,(.115,.171,.143))
    for h,w,col in [(.056,.029,(.81,.526,.147)),(.064,.021,(.009,.015,.014)),(.071,.008,(.86,.97,1.))]:
        g.stone(m,local(-.36,.039,h),(w*d,w*d,.012*d),col,9,.94)
    cane([local(-.30+.039*sin(t*pi),.082*(t*2-1),.067+.008*sin(t*pi)) for t in [j/8 for j in range(9)]],
         d*.0045,(.119,.079,.052),m,4)
    g.quad(m,local(-.234,-.015,.079),local(-.122,-.079,.051),local(-.102,-.053,.073),local(-.209,.03,.083),(.20,.239,.194))

def hanging():
    # A banded mantle folded over the unused right end of the drying rack.
    def weave(u,v):
        a=(v-.5)*pi
        dx=7.5*sin(a)+sin(31*u+v)*3.1+(v-.5)*7
        y=538+94*u+1.4*sin(6*v+3*u)
        z=187-(91+4.2*sin(tau*u)+1.44*cos(15*u)+(16 if v>.5 else 0))*abs(2*v-1)**1.62
        return 1190+dx,y,z
    def tex(u,v):
        k=min(round(72*v),72-round(72*v))
        dye=INDIGO if k in [1,4,5,6,8] else LINEN
        return (*weave(u,v),u*2,v*4,g.tint(dye,.69+.06*cos(19*u)+.09*sin(31*u+v)))
    g.patch('Flax',42,72,tex,reverse=True)
    for j in range(31):
        p=weave((j+.5)/31,0.)
        cane([p,g.plus(p,(-.24,.1,-2.45)),g.plus(p,(-.84,sin(j),-7+1.8*sin(j)))],.33,LINEN,'Flax',4)
    # Bread table runner. The centre of the table stays clear for the quest.
    def run(u,v):
        x=12+22*u
        y=139+27.1*sin((v-.5)*pi*1.5) if .18<=v<=.82 else 139+(27.6+.79*sin(26*u+v))*(-1 if v<.18 else 1)
        z=85.4+.23*sin(25*u)-max(0,abs(v-.5)-.32)*127
        stripe=min(round(56*v),56-round(56*v))
        return x,y,z,u,v*2,INDIGO if stripe in [2,5,6,7] else LINEN
    g.patch('Flax',18,56,run)

def build():
    before,state=g.groups,g.R.getstate()
    g.groups=defaultdict(lambda:([],[],[],[]))
    g.R.seed(23056);rng=Random(239)
    try:
        hanging()
        # Replace the old quest mesh in the same actor so pickup still removes it.
        for j in range(4):
            fish(1300,-257+10.5*j,g.ground(1300,-241)+51,38-j*.8,pi*(j%2)+.027*sin(j),1-.074*j,'Trade')
        x,y=1666,-178
        z=surface(x,y)-3.85
        basket(x,y,z,29,39,rng)
        for j in range(5):
            fish(x-18+9*j,y,z+38+.66*sin(j),37-2.4*abs(j-2),pi*(j%2+.5)+.12*sin(j),.63+.06*j,'Silver')
        fish(x,y,z+44,43,-.48,.98,'Silver')
        throw(1706,-130,surface(1706,-130)-2.5,59,1.06,RUST)
        # A small produce stand waiting for customers on the sunny side.
        x,y=721,214
        z=surface(x,y)-2.1
        basket(x,y,z,25,31,rng)
        for i in range(39):
            a=2.39996*i; r=21*sqrt(i/39)
            p=(x+r*cos(a),y+r*sin(a),z+28+6*(1-r*r/455)+rng.uniform(-.6,.54))
            c=rng.choice([(.083,.046,.063),(.216,.284,.081),(.152,.154,.045)])
            g.stone('Fruit',p,(3.35,3.19,3.45),g.tint(c,rng.uniform(.76,1.17)),9,.89)
            g.tube('Fruit',g.plus(p,(0,0,2.95)),g.plus(p,(.45,.48,4.18)),.79,.31,(.126,.084,.032),5)
        for x,y,h,a,c in [(695,272,82,1.13,(.41,.235,.128)),(779,255,61,-.55,RUST),(669,225,49,.83,RUST)]:
            throw(x,y,surface(x,y)-2.8,h,a,c)
        return dict(g.groups)
    finally:
        g.groups=before
        g.R.setstate(state)

def apply():
    """Called with Kinneret loaded. Reuse tagged and previously generated actors."""
    import unreal as u
    import galilee_build as b,galilee_materials as mats
    actors={a.get_actor_label():a for a in b.actors.get_all_level_actors()}
    assert 'Errand_Catch' in actors and 'Kinneret' in actors
    assert 'Catch' in map(str,actors['Errand_Catch'].get_editor_property('tags'))
    def scale_material(name,mat,node,link,prop,sample,vertex):
        prop(vertex,'BASE_COLOR')
        prop(node('Constant',-300,270,r=.238),'ROUGHNESS')
        prop(node('Constant',-300,380,r=.66),'SPECULAR')
        prop(node('Constant',-300,490,r=.112),'METALLIC')
    original=mats.folder
    try:
        mats.folder=FOLDER
        mats.surface('Scales',None,scale_material)
    finally:
        mats.folder=original
    parts=build()
    for name,data in parts.items():
        label='Errand_Catch' if name=='Trade' else 'LandingDress_'+name
        actor=actors.get(label)
        if not actor:actor=b.spawn(u.StaticMeshActor,label)
        matname={'Clay':'Mud','Fruit':'Botanical','Flax':'Sail','Cane':'Reed'}.get(name)
        mat=u.load_asset('/Game/Galilee/Surfaces/M_'+matname if matname else FOLDER+'/Surfaces/M_Scales')
        sm=b.mesh(name,data,FOLDER+'/Meshes/SM_'+name)
        assert mat and sm,name
        sm.set_material(0,mat)
        assert b.lib.save_loaded_asset(sm,False)
        c=actor.static_mesh_component
        c.set_static_mesh(sm)
        c.set_material(0,mat)
        c.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
        u.log('GALILEE dressed '+label+' '+str(len(data[3])))
    return len(parts)

if __name__=='__main__':
    parts=build()
    assert set(parts)=={'Cane','Trade','Silver','Fruit','Clay','Flax'}
    assert sum(len(data[3]) for data in parts.values())<95000
    for name,(xyz,uv,c,ts) in parts.items():
        print(name,len(xyz),'vertices,',len(ts),'triangles, clearance',min(abs(y) for x,y,z in xyz))
        assert len(xyz)==len(uv)==len(c)
        assert all(isfinite(a) for row in xyz+uv+c for a in row)
        assert all(0.<=a<=1. for row in c for a in row)
        assert all(abs(y)>95 for x,y,z in xyz)
        for i,j,k in ts:
            a,b,d=xyz[i],xyz[j],xyz[k]
            u,v=[q-p for p,q in zip(a,b)],[q-p for p,q in zip(a,d)]
            assert sum(q*q for q in g.cross(u,v))>1e-14,(name,i,j,k)
    print(sum(len(data[3]) for data in parts.values()),'triangles total')
