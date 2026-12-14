"""Capernaum households. Run with CPython for geometric checks or call apply()
with Kinneret open in Unreal. Mesh positions are in centimetres. The front survey
comes from the original galilee_model seed 233, before any foliage was added.
"""
from pathlib import Path
from math import pi,tau,sin,cos,atan2,hypot,isfinite
from random import Random
from collections import defaultdict
import json,hashlib,sys
tools=Path(__file__).resolve().parent
sys.path.insert(0,str(tools))
import galilee_model as g
from strand_detail import floor_height
from dressing import cane

OUT=tools.parent/'ArtSource'/'Households'
DEST='/Game/FirstCatch/Households'
NEAR='/Game/FirstCatch/Finish/Near/Surfaces/M_'
OLD='/Game/Galilee/Surfaces/M_'
MATS={'Wood':NEAR+'Timber','Stone':NEAR+'Masonry','Reed':OLD+'Reed','Cloth':NEAR+'Canvas',
      'Slip':OLD+'Mud','Harvest':OLD+'Botanical','Copper':'/Game/FirstCatch/Market/Surfaces/M_Bronze'}
# House X, outside face, width, base, height
FRONT=[
 (-4210,-472.92,591.07,-3.35,297.42),
 (-2840,-440.24,646.15,-24.29,340.68),
 (-1920,-462.12,727.83,-18.93,353.35),
 (-506,-434.95,629.07,-18.37,295.04),
 (343,-449.98,676.19,-18.14,349.01),
 (-4210,448.62,692.46,3.39,318.39),
 (-2840,440.59,716.24,-16.14,357.77),
 (-506,466.93,586.27,-21.24,331.33),
 (343,473.09,585.8,-22.77,318.42)]
INDIGO=(.105,.24,.31)
RUSSET=(.58,.119,.056)
LINEN=(.98,.825,.57)
GOLD=(.96,.532,.141)
WOOD=(.598,.411,.241)
COOL=(.385,.382,.398)
box,tube,r,tint=g.box,g.tube,g.r,g.tint
def post(a,b,w,col=WOOD):
    tube('Wood',a,b,w,w*.88,col,8)
    for p in [a,b]:g.stone('Wood',p,(w,w,w*.74),col,6)
def hem(x,y,z,w,h,sg,col,border):
    # A weighted woven runner hangs over the parapet, with two bands of dyed wool.
    def point(u,v):
        return (x+(u-.5)*w+2.2*sin(v*3+u),y+sg*(1.75*sin(26*u+.5*v)+.81*cos(41*u+v)+4*v*v),
                z-h*v-3*sin(u*pi)+1.15*sin(18*u+.3*v))
    def dyed(u,v):
        q=point(u,v)
        c=border if min(u,1-u)<.045 or .82<v<.89 or .928<v<.959 or .079<v<.111 else col
        return *q,u*w/94,v*h/94,tint(c,.92+.07*cos(u*26+.5*v))
    g.patch('Cloth',28,34,dyed)
    for i in range(23):
        p=point(i/22,1)
        tube('Reed',p,g.plus(p,(r(-.8,.8),sg*r(0,1),-r(3.7,7.5))),.67,.35,LINEN,4)
def shutter(x,y,z,s,side):
    # Hand-split boards pinned to a pair of crosspieces.
    a=s*side*.14
    c=(x+side*42,y+s*21,z)
    def at(dx,d,z):return g.plus(c,g.rot((dx*side,d*s,z),a))
    for j in range(5):
        box('Wood',at(4.2+j*8.23,0,0),(7.94,3.82,r(74,77)),tint(WOOD,r(.7,1.31)),a,88)
    for dz in (-26,26):
        box('Wood',at(20.55,3.5,dz),(41.1,3.7,6.9),WOOD,a,70)
        for dx in (5,36):
            g.stone('Copper',at(dx,5.6,dz),(.87,.53,.87),(.23,.15,.088),7)
    tube('Wood',at(6,3.55,-25),at(35,3.55,25),2.36,c=WOOD)
    tube('Copper',at(0,-1,-39),at(0,-1,39),1.25,c=(.133,.118,.091))
def facade(i,x,y,w,base,h):
    s=1 if y<0 else -1
    top=base+h
    sill=x+w*.29
    if i not in (0,2,6):
        shutter(sill,y,base+184,s,-1)
        if i%3:shutter(sill,y,base+184,s,1)
        if i in (3,8):
            hem(sill,y+s*27,base+142,56,55,s,INDIGO if i==8 else RUSSET,LINEN)
            box('Cloth',(sill,y+s*15,base+142),(55,24,2),LINEN)
    # Two small tie pegs under the lintel, cord and threshold hardware.
    door=x-.17*w
    for side in (-1,1):
        for dz in (40,164):
            for off in (23,45):
                g.stone('Copper',(door+off*side,y+s*18.4,base+dz),(1.08,.92,1.08),(.24,.128,.05),7)
    # Parapets have gaps for roof access and differently weathered coping.
    if i in (1,3,5,7,8):
        for row in range(2 if i in (5,7) else 1):
            a=x-w*.5+12
            while a<x+w*.5-26:
                size=min(r(35,61),x+w*.5-11-a)
                if not (i==7 and abs(a+size*.5-(x-w*.36))<58):
                    g.stone('Stone',(a+size*.5,y-s*16,top+35+row*21),
                            (size*.54,19,r(11,14)),tint(COOL,r(.68,1.42)),10,.35)
                a+=size
    if i in (1,3,6,7,8):
        # Drying rack sits back on the roof. Timber shoes tie each upright down.
        mid=x+w*(.105 if i in (6,7) else -.15)
        yy=y-s*88;zz=top+146
        for a in (mid-109,mid+109):
            post((a,yy,top+18),(a,yy,zz+12),4.3)
            post((a,yy-s*54,top+19),(a,yy,top+68),2.8)
        post((mid-121,yy,zz),(mid+121,yy,zz),3.24)
        for j in range(2 if i in (1,7) else 1):
            hem(mid-44+j*89,yy+4*s,zz+1,r(57,81),r(69,108),s,
                (LINEN,RUSSET,INDIGO,GOLD)[(i+j)%4],INDIGO if (i+j)%2 else RUSSET)
    # Short tied reed blinds, mounted off the original barwork.
    if i in (2,4,7):
        head=base+218
        length=(17 if i==4 else 10)
        for k in range(length):
            tube('Reed',(sill-43,y+s*25,head-k*1.9),(sill+43,y+s*25,head-k*1.9-.8),
                 1.12,1.03,tint(LINEN,r(.5,1)),5)
        tube('Reed',(sill-44,y+s*25,head-length*1.9),(sill+44,y+s*25,head-length*1.9-.8),
             3.22,c=GOLD,n=10)
        for off in (-32,0,32):
            g.cord('Reed',[(sill+off,y+s*12,base+230),(sill+off,y+s*27,head),
                     (sill+off,y+s*28,head-length*1.9-4)],.74,WOOD,4)

def roof_access():
    # West of the doorway, out of the playable lane and the character queues.
    x=-716;y=466.93
    def p(off,t):return x+off,y-112+89*t,372*t-3
    for dx in (-23,23):
        post(p(dx,0),p(dx,1),4.2)
    for i in range(12):
        t=.078+i*.077
        post(p(-27,t),p(27,t),2.61,tint(WOOD,r(.8,1.38)))
        for dx in (-23,23):
            xx,yy,zz=p(dx,t)
            cane([(xx+5*cos(a),yy+4.6*sin(a),zz-5+k*.61) for k,a in enumerate(j*pi/4 for j in range(17))],
                 .84,LINEN,'Reed',4)

def pot(models,name,x,y,z,k,col,turn=0,material='Slip'):
    pts,tris=models[name]
    vs,uv,cs,ts=g.groups[material]
    start=len(vs)
    for a,b,h in pts:
        vs.append(g.plus((x,y,z),g.rot((a*k,b*k,h*k),turn)))
        uv.append((atan2(b,a)/tau,h/29))
        # Mineral bands under the rim and soot around oil holes.
        shadow=.76+.24*min(1,h/6)
        if (name=='jug' and (13.8<h<15.3 or 17<h<18)) or (name=='bowl' and 8.55<h<9.2):
            shadow*=.43
        if name=='lamp' and hypot(a,b)<3:shadow*=.28
        cs.append(tint(col,shadow*(.97+.03*cos(2*h))))
    ts.extend(tuple(start+i for i in tri) for tri in tris)
    def pt(a,h):return g.plus((x,y,z),g.rot((a*k,0,h*k),turn))
    if name=='jug':
        cane([pt(2.8,21),pt(6,21.6),pt(9,21.1),pt(10.2,19),pt(10.1,16.1),pt(7.26,14)],k,col,'Slip',8)
    if name=='lamp':
        g.stone('Slip',pt(5.2,2.3),(3.69*k,2.5*k,1.7*k),col,12)
        g.stone('Harvest',pt(7,3.82),(1.1*k,1.2*k,.38*k),(.026,.018,.012),9)
        tube('Harvest',pt(7,3.95),pt(7.7,4.8),.42*k,c=(.11,.073,.039))
def market():
    models=json.loads((OUT/'lathe.json').read_text())
    measures=json.loads((OUT/'market.json').read_text())
    clay=(.98,.547,.267)
    dark=(.55,.226,.117)
    # The tax clerk's oil lamp, a stoppered ink pot, and a pair of reed pens.
    z=floor_height(-1460,256)+85
    for i,size in enumerate([1.12,.94,.74,.56]):
        pot(measures,'weight',-1533+10*i,273,z,size,(.21,.13,.06),i*.4,'Copper')
    pot(measures,'measure',-1399,275,z,1.,dark)
    pot(models,'lamp',-1540,237,z,1.17,clay,-.15)
    pot(models,'jug',-1380,273,z,.58,dark,.66)
    for j in range(2):
        tube('Reed',(-1381+j,273,z+13),(-1378+4*j,274+j,z+22-j),.39,.26,LINEN,5)
    # Dried figs in a slip bowl next to the bread. No overlap with quest pickups.
    z=floor_height(-459,-284)+63
    pot(measures,'measure',-451,-307,z,1.07,clay)
    # Turned rim, three wick holes. The extra dark wicks sit inside the holes.
    pot(measures,'lamp',-506,-306,z,.86,dark,.6)
    for i in range(3):
        a=i*tau/3+.6
        x,y=-506+5.42*cos(a),-306+5.42*sin(a)
        tube('Harvest',(x,y,z+3.8),(x+.4*cos(a),y+.4*sin(a),z+5.7),.32,c=(.086,.049,.026))
    pot(models,'bowl',-505,-259.5,z,.76,dark)
    for i in range(24):
        a=i*2.39996;rr=7.7*(i/24)**.5
        p=(-505+rr*cos(a),-259.5+rr*sin(a),z+7.6+2.8*(1-rr*rr/64)+r(-.43,.44))
        g.stone('Harvest',p,(1.77,1.63,1.94),g.pick([(.219,.113,.037),(.106,.058,.032),(.281,.138,.038)]),8)
        tube('Harvest',g.plus(p,(0,0,1.45)),g.plus(p,(.54,.36,2.7)),.51,.22,WOOD,5)
    # Water jug and a dish of olives beside the bread platter in the opening view.
    pot(models,'jug',91,141,85.05,1.22,clay,.35)
    pot(models,'bowl',14,136,85.05,.89,clay)
    for i in range(58):
        a=2.39996*i;rr=9.75*(i/58)**.5
        p=(14+rr*cos(a),136+rr*sin(a),95.5-rr*rr*.026+r(-.18,.28))
        g.stone('Harvest',p,(1.36,1.04,1.0),g.pick([(.093,.082,.029),(.137,.153,.053),(.052,.022,.031)]),7)
    # Braided ties and field-coloured fabric over the two street awnings.
    for x,y,w,h in [(-506,-434.95,629.07,276.67),(343,-449.98,676.19,330.87)]:
        for left in (-1,1):
            xx=x-57+left*w*.36
            for j in range(4):
                cane([(xx+1.8+5*cos(i*pi/8),y+208+5*sin(i*pi/8),h-69+j*1.8) for i in range(17)],
                     1.24,GOLD,'Reed',5)
def build():
    before,state=g.groups,g.R.getstate()
    try:
        g.groups=defaultdict(lambda:([],[],[],[]))
        g.R.seed(2804)
        for i,row in enumerate(FRONT):facade(i,*row)
        roof_access()
        market()
        return dict(g.groups)
    finally:
        g.groups=before;g.R.setstate(state)
def verify(groups):
    assert set(groups)==set(MATS)
    for name,(pts,uvs,col,ts) in groups.items():
        assert len(pts)==len(uvs)==len(col)
        assert all(abs(y)>110 and z>-8 and z<560 for x,y,z in pts)
        assert all(isfinite(v) for row in pts+uvs+col for v in row)
        assert all(0<=v<=1 for row in col for v in row)
        assert all(0<=i<len(pts) for f in ts for i in f)
        for i,j,k in ts:
            a,b,d=pts[i],pts[j],pts[k]
            assert sum(c*c for c in g.cross([q-p for p,q in zip(a,b)],[q-p for p,q in zip(a,d)]))>1e-14,(name,i,j,k)
    return sum(len(group[3]) for group in groups.values())

def apply():
    import unreal as u,galilee_build as b
    scene={a.get_actor_label():a for a in b.actors.get_all_level_actors()}
    assert 'Errand_Catch' in scene and 'Kinneret' in scene
    groups=build()
    total=verify(groups)
    for name,data in groups.items():
        label='Household_'+name
        digest=hashlib.sha256(repr(data).encode('ascii')).hexdigest()[:10]
        path=DEST+'/Meshes/SM_'+label+'_'+digest
        mat=u.load_asset(MATS[name])
        assert mat,label
        new=not b.lib.does_asset_exist(path)
        sm=b.mesh(label,data,path)
        if new:
            sm.set_material(0,mat)
            assert b.lib.save_loaded_asset(sm,False)
        actor=scene.get(label) or b.spawn(u.StaticMeshActor,label)
        actor.modify()
        c=actor.static_mesh_component
        c.modify()
        c.set_static_mesh(sm)
        c.set_material(0,mat)
        c.set_collision_profile_name('NoCollision')
        c.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
        actor.set_actor_enable_collision(False)
        assert c.get_material(0)
    u.log('GALILEE households '+str(len(groups))+' layers '+str(total)+' triangles')
    return len(groups)

if __name__=='__main__':
    groups=build()
    print(verify(groups),'triangles')
    for k,v in groups.items():print(k,len(v[0]),len(v[3]),min(abs(p[1]) for p in v[0]))
