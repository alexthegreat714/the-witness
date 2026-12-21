"""Bake the Capernaum lane in cm. Run with desktop Python after street_bake.py.

Use the TreeGen planting sites on the east side and small authored pockets
in the western market. All shapes are actual leaf, stem or petal geometry.
An entire plant shares a wind phase. UV.y is the deflection above its roots.
"""
from collections import Counter
from hashlib import sha256
import json
from math import cos, sin, tau, pi, sqrt, hypot
from random import Random
import sys

import numpy as np
from PIL import Image

from strand_detail import floor_height
from verge_field import PEOPLE, ROOT as VERGE, WALLS, X0, Y0

ART = VERGE.parent
DEST = ART/'MarketFlora'
SITES = ART/'TreeGen/Marsh/sites.json'
APRON = ART/'MarketRoad/ApronRough.png'
LAYERS = ('Stalls', 'Courtyard', 'Landing', 'Meadow')
SEED = 628147
# The edge of the fishing counter, visitor positions, and street encounters
# need room even before the corresponding actors are streamed into the scene.
CLEAR = PEOPLE + [
    (-2950,-124), (-2790,-197), (-2922,-217), (-2708,-165), (-3178,-160),
    (-2900,-228), (-1453,175), (-476,-228), (-1540,-124), (-2730,180),
    (-1980,167), (-751,148), (-3775,167), (-3410,149), (-1630,163),
    (1090,246), (850,157), (1065,-110),
]
# Center, local radii, orientation, density, dominant plant. The stall side
# is trodden bare. Herbs survive in the gaps, and beyond the bed curtain.
POCKETS = [
    (-3910, 363, 97, 44,  .52, 19, 'sage'),
    (-3690, 234, 57, 28, -.32, 11, 'brome'),
    (-3558, 337, 93, 75,  .68, 35, 'brome'),
    (-3516, 223, 32, 19,  .90,  7, 'plantain'),
    (-3220,-336, 57, 39, -.23, 16, 'plantain'),
    (-3104,-399,105, 71, -.76, 34, 'sage'),
    (-3040, 431,161, 56,  .17, 43, 'brome'),
    (-2818,-352, 94, 30,  .01, 21, 'brome'),
    (-2626,-293, 63, 30, -.42, 12, 'poppy'),
    (-2610, 440,122, 47, -.29, 21, 'sage'),
    (-2490, 221, 50, 27,  .65,  8, 'plantain'),
    (-2390, 357,112, 66, -.34, 33, 'yarrow'),
    (-2250, 313, 50, 30,  .56, 12, 'brome'),
    (-2222,-433,107, 48,  .41, 26, 'sage'),
    (-1850,-235, 39, 24, -.71,  7, 'plantain'),
    (-1848, 370,116, 66, -.60, 36, 'sage'),
    (-1710,-376,115, 51,  .46, 32, 'brome'),
    (-1498, 469,129, 75, -.25, 35, 'yarrow'),
    (-1465,-269, 48, 27, -.53,  9, 'brome'),
    (-1316,-417,114, 48,  .12, 32, 'plantain'),
]


def mix(a, b, t):
    return tuple(x+(y-x)*t for x,y in zip(a,b))


def clamp(x):
    return min(1., max(0., x))


def safe(x, y):
    if abs(y)<178 or (-3540<x<-2485 and 160<y<403):
        return False
    if -3240<x<-2660 and -332<y<0:
        return False
    if -1658<x<-1293 and 150<y<395:
        return False
    if any(hypot(x-a, y-b)<73 for a,b in CLEAR):
        return False
    return all(abs(x-door)>85 or abs(y-wall)>202 for _,_,wall,door in WALLS)


def populations():
    # Work in the same contact/shelter atlas as the road bake. Reject ground
    # geometry and allow only short plants next to pottery, posts and stone.
    atlas = np.asarray(Image.open(APRON))
    assert atlas.shape == (1024,4096,3)
    def footprint(x,y):
        i,j = int((y+1024)/2),int((x+6656)/2)
        if 4<=i<1020 and 4<=j<4092:
            block = atlas[i-3:i+4,j-3:j+4]
            return block[:,:,0].max()>165, block[3,3,1]/255., block[:,:,2].max()/255.
        return False,0.,0.

    rng = Random(SEED)
    r = rng.uniform
    for cx,cy,rx,ry,az,n,habit in POCKETS:
        occupied = []
        for _ in range(n*3):
            if len(occupied)>=n:
                break
            angle,rad = r(0,tau),rng.random()**.62
            i,j = rx*cos(angle)*rad,ry*sin(angle)*rad
            x,y = cx+cos(az)*i-sin(az)*j, cy+sin(az)*i+cos(az)*j
            if not safe(x,y) or any(hypot(x-a,y-b)<10 for a,b in occupied):
                continue
            blocked,shade,contact = footprint(x,y)
            if blocked or contact>.65:
                continue
            occupied.append((x,y))
            kind = habit if rng.random()<.56 else rng.choice(('plantain','sage','brome','brome'))
            if kind in ('poppy','yarrow') and rng.random()<.58:
                kind = 'brome'
            size = r(26,51)*(1-.51*rad**2)*(1-.48*contact)
            warmth = clamp(.32+.29*cos(cx*.012)+r(-.12,.12)-.27*shade)
            yield 'Stalls',kind,x,y,size,warmth

    with np.load(VERGE/'field.npz') as field:
        warm,shade,cover = (field[key] for key in ('warm','shelter','cover'))
    sites = json.loads(SITES.read_text())
    for name in ('Brome','Poppy','Yarrow'):
        for x,y,_,size,_ in sites[name]:
            if not safe(x,y):
                continue
            blocked,roof,contact = footprint(x,y)
            if blocked or contact>.65:
                continue
            i,j = round((y-Y0)/4),round((x-X0)/4)
            shelter = max(shade[i,j]/255.,roof)
            vitality = cover[i,j]/255.
            warmth = clamp(warm[i,j]/255.+r(-.1,.1)-shelter*.15)
            # Decouple the seed ripening from the road boundary. Larger
            # heads only in the middle of occasional thickets.
            grove = clamp(.47+.29*sin(.019*x+.024*y)+.23*cos(.033*x-.017*y)
                           +.28*sin(.049*y+.007*x+cos(.032*x)))
            far = abs(y)>810
            layer = 'Meadow' if far else ('Landing' if x>610 else 'Courtyard')
            chance = (.19+.74*grove)*(.60+.40*vitality)*(.63 if far else 1.)
            if rng.random()>chance:
                continue
            kind = name.lower()
            if kind=='brome' and not far and rng.random()<.22+.38*shelter:
                kind = 'sage' if rng.random()<shelter*.64+.16 else 'plantain'
            size *= (.58+.51*grove)*r(.74,1.23)*(1-.40*contact)
            yield layer,kind,x,y,size,warmth


class Plot:
    """Vertex pigment is linear. The engine shades both sides of each blade."""
    def __init__(self, name):
        self.name = name
        self.far = name=='Meadow'
        self.vertices, self.faces = [], []
        self.count = Counter()
        self.rng = Random(SEED+LAYERS.index(name))
        self.r = self.rng.uniform

    def point(self, p, pigment, gain=1.):
        x,y,z = p
        height = max(0.,z-self.ground)
        if height==0.:
            # The upper lip of a rolled blade must also enter sloped ground.
            z = min(z, floor_height(x,y)-.15)
        flex = self.flex*height*height
        # A dark root transitions into ambient light in the first few cm.
        gain *= .43+.57*clamp(height/9.)
        self.vertices.append((x,y,z,self.phase,flex,*(v*gain for v in pigment)))
        return len(self.vertices)-1

    def leaf(self, root, length, rise, curl, width, angle, color, blade=False):
        # Turning blades and broad folded leaves share a tapered tip.
        x,y,z = root
        dx,dy = cos(angle),sin(angle)
        roll = self.r(-.87,.87)
        twist = self.r(-.77,.77)
        bow = self.r(-.18,.18)*length
        spine = not blade and not self.far
        stations = (0.,.57) if self.far else ((0.,.39,.74) if blade else (0.,.27,.54,.82))
        for t in stations:
            dist = length*(t*t*.76+t*.24 if blade else t)
            bend = bow*sin(t*pi)
            u = x+dx*dist-dy*bend
            v = y+dy*dist+dx*bend
            h = z+rise*t+curl*sin(t*pi)
            w = width*(1.-.74*t*t if blade else .13+.87*sin(pi*t)**.68)
            tilt = roll+t*twist
            light = .64+.49*t
            li = self.point((u+dy*w*cos(tilt),v-dx*w*cos(tilt),h+w*sin(tilt)),color,.95*light)
            if spine:
                self.point((u,v,h+w*.28),color,1.19*light)
            ri = self.point((u-dy*w*cos(tilt),v+dx*w*cos(tilt),h-w*sin(tilt)),color,.81*light)
            if t:
                n = ri-li+1
                for a in range(li,ri):
                    self.faces.extend(((a-n,a,a-n+1),(a-n+1,a,a+1)))
        tip = self.point((x+dx*length,y+dy*length,z+rise),color,1.13)
        self.faces.extend((i,tip,i+1) for i in range(li,ri))

    def stem(self, start, end, w, color):
        # Closed sides keep a stem visible at oblique viewing angles.
        base = len(self.vertices)
        for p,radius in ((start,w),(end,w*.79)):
            for i in range(3):
                a = i*tau/3
                self.point((p[0]+cos(a)*radius,p[1]+sin(a)*radius,p[2]),color)
        for k in range(3):
            a,b = base+k,base+(k+1)%3
            self.faces.extend(((a,b,a+3),(a+3,b,b+3)))

    def tuft(self, root, h, angle, warm):
        r = self.r
        x,y,z = root
        color = mix((.095,.138,.045),(.27,.207,.089),warm)
        for i in range(self.rng.randint(4,6) if self.far else self.rng.randint(7,12)):
            a = angle+2.4*i+r(-.23,.21)
            size = h*r(.37,.82)
            # Low, buff outer blades turn down while young centers stand up.
            t = r(.24,.91)
            self.leaf(root,t*size,size*(1.-.81*t),size*t*.25,r(.39,.78),a,
                      mix(color,(.30,.221,.105),t*t*.7),True)
        if self.rng.random()>.35+.44*warm:
            return
        a = angle+r(-.52,.52)
        tip = (x+h*.23*cos(a),y+h*.23*sin(a),z+h)
        stalk = mix(color,(.32,.262,.115),.46)
        self.stem(root,tip,.22,stalk)
        for i in range(3 if self.far else self.rng.randint(4,8)):
            t = 1.-i*.036
            p = mix(root,tip,t)
            self.leaf(p,r(2.1,4.8),r(-1.9,2.8),r(.29,1.62),r(.28,.44),
                      a+i*2.4,mix(stalk,(.37,.281,.136),r(.13,1.)),True)

    def flower(self, root, h, angle, poppy):
        x,y,z = root
        r = self.r
        ink = (.061,.088,.024)
        shoot = (.092,.133,.039)
        tip = (x+h*.25*cos(angle),y+h*.25*sin(angle),z+h)
        mid = (x+h*.06*cos(angle-.6),y+h*.06*sin(angle-.6),z+h*.62)
        self.stem(root,mid,.27,shoot)
        self.stem(mid,tip,.21,shoot)
        for j in range(3):
            self.leaf(mix(root,mid,(j+1)*.24),h*r(.13,.25),h*.16,1.,r(.45,1.1),angle+j*2.4,ink)
        groups = 1 if poppy else (3 if self.far else 5)
        for g in range(groups):
            a = angle+g*2.4
            p = tip
            if g:
                p = (tip[0]+2.35*cos(a),tip[1]+2.35*sin(a),tip[2]+r(-.92,.26))
                self.stem(mix(mid,tip,.76),p,.12,shoot)
            color = ((r(.31,.53),.031,.015) if poppy else (r(.53,.67),.52,.36))
            size = r(2.3,3.2) if poppy else r(.85,1.29)
            # A cupped flower with a crinkled rim and a dark seed center.
            center = self.point(p,(.024,.014,.008) if poppy else (.395,.22,.022))
            n = 12 if poppy else 6
            for k in range(n):
                az = a+k*tau/n
                span = size*(.68 if k%3==0 else r(.91,1.09))
                height = size*(.43+.22*cos(az-a)+r(-.16,.16))
                self.point((p[0]+span*cos(az),p[1]+span*sin(az),p[2]+height),color,r(.74,1.07))
                self.faces.append((center,center+1+k,center+1+(k+1)%n))

    def plant(self, kind, x, y, h, warm):
        r = self.r
        self.ground = floor_height(x,y)
        self.phase = r(0,tau)
        self.flex = .00091 if kind=='brome' else .00058
        root = (x,y,self.ground-.68)
        az = r(0,tau)
        self.count[kind] += 1
        if kind=='brome':
            self.tuft(root,h,az,warm)
        elif kind in ('poppy','yarrow'):
            self.flower(root,h,az,kind=='poppy')
        else:
            sage = kind=='sage'
            if sage:
                stem = (x+h*.17*cos(az),y+h*.17*sin(az),root[2]+h*.64)
                self.stem(root,stem,.49,(.099,.085,.037))
            color = mix((.092,.142,.075) if sage else (.049,.101,.034),
                        (.197,.185,.068),warm*.61)
            n = self.rng.randint(8,13)
            for i in range(n):
                t = i/(n-1)
                p = mix(root,stem,t) if sage else root
                a = az+i*(2.98 if sage else 2.40)+r(-.28,.28)
                self.leaf(p,h*(1.-.58*t)*r(.31,.58),h*(.11+.31*t),h*r(.05,.16),
                          h*r(.037,.073),a,mix(color,(.216,.169,.064),r(0,.43)*(1-t)))

    def encode(self):
        v = np.array(self.vertices,dtype='<f4')
        f = np.array(self.faces,dtype='<i4')
        verify_mesh(self.name,v,f)
        return np.array([len(v),len(f)],dtype='<i4').tobytes()+v.tobytes()+f.tobytes()


def verify_mesh(name,v,f):
    assert 0<len(v)<300000 and 0<len(f)<300000, name
    assert np.isfinite(v).all() and f.min()==0 and f.max()==len(v)-1
    assert v[:,5:].min()>0 and v[:,5:].max()<1 and v[:,4].min()==0
    assert abs(v[:,1]).min()>126, name
    assert np.all(np.ptp(v[f,3],axis=1)==0), 'stems share the wind phase'
    p,q,r = v[f,:3].transpose(1,0,2)
    assert np.linalg.norm(np.cross(q-p,r-p),axis=1).min()>1e-5, name
    assert np.unique(f).size==len(v)


def bake():
    plots = {name:Plot(name) for name in LAYERS}
    for layer,*args in populations():
        plots[layer].plant(*args)
    docs = {}
    for name,plot in plots.items():
        blob = plot.encode()
        docs[name] = dict(vertices=len(plot.vertices),triangles=len(plot.faces),
                          plants=dict(plot.count),sha256=sha256(blob).hexdigest())
        (DEST/(name+'.bin')).write_bytes(blob)
    (DEST/'beds.json').write_text(json.dumps(docs,indent=2)+'\n')


def check():
    docs = json.loads((DEST/'beds.json').read_text())
    assert set(docs)==set(LAYERS)
    counts = Counter()
    for layer,kind,x,y,h,warm in populations():
        assert safe(x,y) and 0<h<90 and 0<=warm<=1
        counts[layer,kind]+=1
    for name,d in docs.items():
        blob = (DEST/(name+'.bin')).read_bytes()
        assert sha256(blob).hexdigest()==d['sha256']
        n,t = map(int,np.frombuffer(blob,'<i4',2))
        assert (n,t)==(d['vertices'],d['triangles']) and len(blob)==8+32*n+12*t
        v = np.frombuffer(blob,'<f4',8*n,8).reshape(n,8)
        f = np.frombuffer(blob,'<i4',3*t,8+32*n).reshape(t,3)
        verify_mesh(name,v,f)
        # Recompute support using the same triangulated terrain used by the
        # player. Check every root, including those among the stall props.
        roots = v[v[:,4]==0,:3]
        assert len(roots)>=sum(d['plants'].values())
        assert all(-1.7<z-floor_height(x,y)<0 for x,y,z in roots.astype(float)), name
        assert all(counts[name,k]==d['plants'].get(k,0) for k in
                   ('sage','plantain','brome','yarrow','poppy'))
        print(name, d['plants'], t, 'triangles')
    assert sum(d['triangles'] for d in docs.values())<340000
    print('Validated',sum(counts.values()),'rooted plants')


if __name__=='__main__':
    if '--check' not in sys.argv:
        DEST.mkdir(parents=True,exist_ok=True)
        bake()
    check()
