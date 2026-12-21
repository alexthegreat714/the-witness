"""Author the market lane's HISM templates and deterministic root transforms.

Desktop Python only. Run before market_thickets_install.py. No Kinneret edits.
LOD silhouettes use the same stem skeleton, even at the lowest screen size.
"""
from collections import Counter, defaultdict
from hashlib import sha256
import json
from math import cos, pi, sin, hypot, tau
from random import Random
import sys

import numpy as np
from PIL import Image

import market_flora as old
from strand_detail import floor_height
import treegen_sites

ROOT = old.ART.parent
OUT = old.DEST / 'Thickets'
INCLUDE = ROOT / 'Unreal/Source/Witness/MarketThickets.inl'
SEED = 347617
# Template height and nominal wind excursion in cm.
# Small herbs have their own templates to avoid scaling a stalk into a rosette.
SHAPES = {
    'Brome':      (32, 1.12),
    'Straw':      (39, 1.33),
    'Plantain':   (16, .27),
    'Sage':       (31, .57),
    'Poppy':      (37, 1.33),
    'Yarrow':     (31, .92),
    'Hyssop':     (39, .70),
    'Dock':       (26, .46),
    'Sedge':      (46, 1.51),
    'WildOat':    (48, 1.72),
    'Thistle':    (43, .80),
}
# Each bunch has its own dominant species and orientation.
GROUPS = (
    (-5300, 337, 88, 55, -.78, 21, 'Straw'),
    (-4995,-350,140, 44,  .13, 29, 'Hyssop'),
    (-4584, 340, 95, 59,  .23, 26, 'Plantain'),
    (-4485,-282, 67, 58, -.18, 12, 'Brome'),
    (-4150,-390,135, 61, -.15, 31, 'Thistle'),
    (-3972,-222, 46, 27,  .79,  8, 'Plantain'),
    (-3794,-324, 81, 41, -.43, 18, 'Straw'),
    (-3320, 422,103, 32, -.16, 17, 'Hyssop'),
    (-2684, 428, 55, 34, -.31, 12, 'WildOat'),
    (-2258,-260, 77, 33, -.39, 16, 'Plantain'),
    (-2030,-393,144, 56,  .08, 29, 'Sage'),
    (-1685, 295, 42, 24,  .14, 11, 'Brome'),
    (-1128,-247, 67, 32, -.41, 14, 'Straw'),
    (-1000, 391, 67, 39,  .18, 17, 'Sage'),
)
mix = old.mix


def move(p, a, dist, z):
    return p[0]+cos(a)*dist, p[1]+sin(a)*dist, p[2]+z


class Crown:
    def __init__(self, name, lod):
        self.name, self.lod = name, lod
        self.v, self.tri = [], []
        self.h, self.wind = SHAPES[name]
        self.r = Random(SEED + list(SHAPES).index(name)).uniform
        self.shape()

    def vertex(self,p,c,lum=1.):
        # Local Z=0 is the pivot and all base vertices enter the ground.
        t = min(1.,max(0.,p[2]/self.h))
        lum *= .43+.57*min(1.,t*3.2)
        self.v.append((*p, t, self.wind*t*t, *(k*lum for k in c)))
        return len(self.v)-1

    def stem(self,b,t,width,c):
        # At distance use a single folded ribbon on subordinate stems.
        n = (5,3,2)[self.lod]
        first=len(self.v)
        for p,scale in ((b,1.),(t,.73)):
            for j in range(n):
                self.vertex(move(p,tau*j/n,width*scale*(1.+.21*self.lod),0),c,.89+.15*(j%2))
        for j in range(n if n>2 else 1):
            i,k=first+j,first+(j+1)%n
            self.tri.extend([(i,k,i+n),(k,k+n,i+n)])

    def blade(self,b,a,reach,rise,arch,w,c,strap=False,teeth=False):
        # Curved midrib, rolled lips and a bend off axis. Two lower levels
        # decimate the stations without resampling the shoot's direction.
        roll,twist,bow=self.r(-.68,.68),self.r(-1.,1.),self.r(-.18,.18)
        n=(6 if teeth else (4 if strap else 5),3,2)[self.lod]
        rib=self.lod==0
        breadth=3 if rib else 2
        for j in range(n):
            t=j/n
            p=move(b,a,reach*t*(.28+.72*t) if strap else reach*t,rise*t+arch*sin(t*pi))
            p=move(p,a+pi/2,bow*reach*sin(t*pi),0)
            tilt=roll+twist*t if j or b[2]>0. else 0.
            width=w*(1.-.65*t*t if strap else .13+.87*sin(pi*t)**.69)
            if teeth and j%2 and not self.lod: width*=1.29
            width*=1.+.10*self.lod
            gain=.75+.36*t
            left=self.vertex(move(p,a+pi/2,width*cos(tilt),width*sin(tilt)),c,.91*gain)
            if rib:self.vertex(move(p,a,0,width*.30 if p[2]>0 else 0.),c,1.18*gain)
            right=self.vertex(move(p,a-pi/2,width*cos(tilt),-width*sin(tilt)),c,.82*gain)
            if j:
                for k in range(left,right):
                    self.tri.extend([(k-breadth,k,k-breadth+1),(k-breadth+1,k,k+1)])
        tip=self.vertex(move(b,a,reach,rise),c,1.17)
        self.tri.extend((k,tip,k+1) for k in range(left,right))

    def cup(self,p,a,r,c,heart):
        # A scalloped flared rim, folded outer petals and a visible seed cup.
        n=(16,9,6)[self.lod]
        start=self.vertex(p,heart)
        for ri,rad in enumerate((.28,1.) if not self.lod else (1.,)):
            for j in range(n):
                angle=a+j*tau/n
                w=r*rad*(.86+.15*sin(5*angle))
                h=r*rad*(.38+.12*sin(angle*3)+.21*rad)
                self.vertex(move(p,angle,w,h),c if rad==1 else heart,.90+.16*sin(7*angle))
            for j in range(n):
                i,k=start+1+n*ri+j,start+1+n*ri+(j+1)%n
                if not ri:self.tri.append((start,i,k))
                else:self.tri.extend([(i-n,i,k),(i-n,k,k-n)])

    def shape(self):
        r,k,h=self.r,self.name,self.h
        b=(0.,0.,0.)
        green=(.088,.135,.047)
        ochre=(.325,.226,.087)
        if k in ('Sedge','Brome','Straw','WildOat'):
            stalk={'Sedge':(.039,.104,.048),'Brome':(.127,.153,.049),
                   'Straw':(.265,.193,.08),'WildOat':(.187,.158,.056)}[k]
            for j in range(13):
                a=2.4*j+r(-.24,.24)
                spread=r(.21,.76)
                reach=h*spread*r(.45,.86)
                tall=h*(1.-spread)*r(.64,1.04)
                if j==0:tall=.83*h
                if k=='Straw' and j%3:tall*=.51
                wide=r(.35,.80)* (1.35 if k=='Sedge' else 1.)
                shade=mix(stalk,ochre,spread**2*r(.42,.97))
                if j<(13,9,6)[self.lod]:
                    self.blade(b,a,reach,tall,h*.18*spread,wide,shade,True)
                else:
                    # Keep the same RNG sequence at all levels.
                    for _ in range(3):r(0.,1.)
            if k=='Sedge':return
            for j in range(2 if k!='Brome' else 1):
                a=j*2.4+.62
                mid=move(b,a-.3,h*.07,h*(.48-.08*j))
                tip=move(b,a,h*(.21+.19*j),h*(1.-.24*j))
                self.stem(b,mid,.23,stalk)
                self.stem(mid,tip,.18,mix(stalk,ochre,.48))
                for i in range((7,4,2)[self.lod]):
                    d=a+i*2.41
                    p=mix(tip,mid,.042+i*.048)
                    self.blade(p,d,2.4 if k!='WildOat' else 3.7,
                               -3. if k=='WildOat' else 2.3,1.26,.46,ochre,True)
            return
        if k in ('Dock','Plantain'):
            for j in range(11):
                a=j*2.4+r(-.28,.28)
                t=1.-j/13.
                w=h*r(.079,.143)
                if j in ((),(2,5,8),(1,2,4,5,7,8))[self.lod]:
                    for _ in range(3):r(0.,1.)
                    continue
                self.blade(b,a,h*(.14+.71*t),h*(.78-.54*t),h*.14,
                           w,mix((.041,.105,.042),(.21,.144,.051),t*t*.61))
            return
        herb=k in ('Sage','Hyssop')
        shoot=(.094,.138,.044) if not herb else (.128,.133,.074)
        tips=3 if herb else 1
        for i in range(tips):
            a=.42+2.39*i
            top=move(b,a,h*(.16+.17*i),h*(1.-.11*i))
            bend=move(b,a-.51,h*(.048+.085*i),h*(.60-.07*i))
            self.stem(b,bend,.44 if herb else .29,shoot)
            self.stem(bend,top,.25,shoot)
            total=7 if herb else (9 if k=='Thistle' else 5)
            for j in range(total):
                t=(j+.68)/total
                p=mix(b,bend,t*1.3) if t<.76 else mix(bend,top,(t-.76)*2.6)
                az=a+j*(2.91 if herb else 2.4)
                if j%3==2 and self.lod>0 or j%3 and self.lod==2:continue
                c=mix((.11,.145,.078) if herb else green,ochre,.28*(1.-t))
                leaf=h*(.32-.16*t)
                self.blade(p,az,leaf,h*.12,h*.056,h*(.046 if herb else .035),c,teeth=k=='Thistle')
            if k=='Yarrow':
                for j in range((6,4,3)[self.lod]):
                    t=move(top,a+j*2.4,2.8 if j else 0.,-.12*j)
                    self.stem(mix(bend,top,.77),t,.13,green)
                    self.cup(t,a,1.51,(.56,.48,.31),(.37,.24,.065))
            if k=='Poppy':self.cup(top,a,3.21,(.38,.031,.019),(.025,.013,.009))
            if k=='Thistle':
                for j in range((9,5,3)[self.lod]):
                    self.blade(mix(top,bend,.09),a+j*2.4,2.1,2.8,.15,.59,green)
                self.cup(top,a,2.19,(.26,.078,.131),(.24,.111,.129))
            if k=='Hyssop':
                for j in range((7,4,2)[self.lod]):
                    t=mix(top,bend,.048*j)
                    self.cup(t,a+j*2.4,.84,(.39,.35,.306),(.22,.19,.16))

    def encode(self):
        v,t=np.asarray(self.v,dtype='<f4'),np.asarray(self.tri,dtype='<i4')
        assert t.min()==0 and t.max()==len(v)-1 and len(np.unique(t))==len(v)
        assert np.isfinite(v).all() and .001<v[:,5:].min()<v[:,5:].max()<1.
        assert v[:,2].min()>=-1.2 and len(v[v[:,2]==0])>=1
        assert not np.count_nonzero(v[v[:,2]<=0,4])
        p,q,r=v[t,:3].transpose(1,0,2)
        assert np.linalg.norm(np.cross(q-p,r-p),axis=1).min()>1e-5,self.name
        return np.array([len(v),len(t)],dtype='<i4').tobytes()+v.tobytes()+t.tobytes()


def site_plan():
    rng=Random(SEED)
    r=rng.uniform
    thickets=[]
    spacing=defaultdict(list)
    atlas=np.asarray(Image.open(old.APRON))
    with np.load(old.VERGE/'field.npz') as fields:
        cover=fields['cover']
    trees=[(x,y,24.) for _,x,y,*_ in treegen_sites.sites()]
    marsh=json.loads(old.SITES.read_text())
    trees.extend((x,y,23. if k=='Carob' else 10.) for k in ('Carob','Rockrose','Myrtle') for x,y,*_ in marsh[k])
    def room(x,y):
        if not old.safe(x,y) or abs(y)>2600 or x>1674:return False
        if x<-1360 and abs(y)>427:return False
        if x>620:
            i,j=round((y-old.Y0)/4),round((x-old.X0)/4)
            if cover[i,j]<49:return False
            if abs(y)>807 and abs(x-(1140+58*sin(.0027*abs(y))))<32:return False
        if any((x-u)**2+(y-v)**2<d*d for u,v,d in trees):return False
        if -960<y<960 and x<1050:
            i,j=int((y+1024)/2),int((x+6656)/2)
            tile=atlas[i-3:i+4,j-3:j+4]
            if tile[:,:,0].max()>161 or tile[:,:,2].max()>164:return False
        return True

    def put(kind,x,y,height,tier):
        x,y=round(x,1),round(y,1)
        if not room(x,y):return False
        i,j=int(x//10),int(y//10)
        for u in range(i-1,i+2):
            for v in range(j-1,j+2):
                if any(hypot(x-a,y-b)<7 for a,b in spacing[u,v]):return False
        spacing[i,j].append((x,y))
        base=SHAPES[kind][0]
        scale=max(.55,min(1.45,height/base))
        dx=(floor_height(x+5,y)-floor_height(x-5,y))*.1
        dy=(floor_height(x,y+5)-floor_height(x,y-5))*.1
        # Align the leaf base to the local grade. Tall stems grow towards
        # vertical so the crowns only inherit part of the gradient.
        factor=.94 if kind in ('Dock','Plantain') else .57
        z=floor_height(x,y)-1.18
        thickets.append((kind,tier,round(x*10),round(y*10),round(z*100),
                         round(dx*factor*1000),round(dy*factor*1000),rng.randrange(3600),
                         round(scale*r(.82,1.21)*100),round(scale*100)))
        return True

    def species(x,y,warm):
        # Patches share seed colour and habit, with smaller outlying volunteers.
        wet=x>1400 and abs(y)>420
        if wet:return 'Sedge' if rng.random()<.64 else 'Dock'
        if warm>.58:return rng.choice(('Straw','WildOat','Straw','Brome','Thistle'))
        return rng.choice(('Sage','Plantain','Dock','Hyssop','Brome','Brome'))
    for layer,name,x,y,height,warm in old.populations():
        kind=name.capitalize()
        if kind=='Brome' and rng.random()<.42:kind=species(x,y,warm)
        if kind in ('Dock','Plantain'):height*=.68
        tier=0 if name in ('poppy','yarrow') or rng.random()<.75 else 1
        if not put(kind,x,y,height,tier):continue
        # Satellite stems turn the original isolated tufts into colonies with a
        # short fringe. Tapered, correlated offsets avoid a ring around a root.
        if rng.random()<(.24 if layer=='Meadow' else .14):continue
        a=r(0,tau)
        for n in range(rng.randint(1,3)):
            p,q,_=move((x,y,0),a+r(-.69,.69),r(8,26)+n*4,0)
            sub=kind if rng.random()<.51 and kind not in ('Poppy','Yarrow','Thistle') else species(p,q,warm)
            if abs(q)>abs(y)+21 and p<620:continue
            put(sub,p,q,SHAPES[sub][0]*r(.52,.91),1 if not n and rng.random()<.64 else 2)
    for cx,cy,rx,ry,az,n,habit in GROUPS:
        for j in range(n*2):
            a,rho=r(0,tau),rng.random()**.64
            u,v=cos(a)*rx*rho,sin(a)*ry*rho
            x,y=cx+u*cos(az)-v*sin(az),cy+u*sin(az)+v*cos(az)
            kind=habit if rng.random()<.5 else species(x,y,.67 if cy<0 else .34)
            if kind=='Thistle' and rng.random()<.79:kind='Straw'
            put(kind,x,y,SHAPES[kind][0]*(1.20-.47*rho)*r(.8,1.12),0 if j<n else rng.choice((1,2)))
    return sorted(thickets,key=lambda s:(list(SHAPES).index(s[0]),s[1]))


def generate(verify=False):
    def save(path,data):
        if verify:
            if path.suffix in ('.inl','.json'):
                assert path.read_text(encoding='utf8')==data.decode('utf8'),path
            else:
                assert path.read_bytes()==data,path
        else:path.write_bytes(data)
    if not verify:OUT.mkdir(parents=True,exist_ok=True)
    rows=site_plan()
    manifest={}
    text=['// Baked by Tools/market_thickets.py. Units are documented in MarketFlora.h.',
          'static constexpr FPlant Roots[]={']
    specs=[]
    for name in SHAPES:
        start=len(text)-2
        counts=[0,0,0]
        for k,tier,*data in rows:
            if k!=name:continue
            for i in range(tier,3):counts[i]+=1
            text.append('    {'+','.join(map(str,data))+'},')
        lods=[Crown(name,l) for l in range(3)]
        tris=[len(c.tri) for c in lods]
        assert 0<tris[2]<tris[1]<tris[0] and tris[2]<tris[0]*.28,(name,tris)
        heights=[max(p[2] for p in c.v) for c in lods]
        assert max(heights)-min(heights)<max(heights)*.19,(name,heights)
        blob=b''.join(c.encode() for c in lods)
        save(OUT/(name+'.bin'),blob)
        digest=sha256(blob).hexdigest()
        mesh='SM_'+name+'_'+digest[:10]
        manifest[name]=dict(mesh=mesh,sha256=digest,triangles=tris,tiers=counts)
        specs.append('    {TEXT("'+mesh+'"),'+str(start)+',{'+','.join(map(str,counts))+'},'+str(SHAPES[name][0])+'},')
    text.extend(['};','static constexpr FSpecies Species[]={',*specs,'};'])
    save(INCLUDE,('\n'.join(text)+'\n').encode())
    save(OUT/'species.json',(json.dumps(manifest,indent=2)+'\n').encode())
    return rows,manifest


def test(rows,manifest):
    assert len(rows)<16000
    for k,tier,x,y,z,nx,ny,yaw,wide,tall in rows:
        assert -65000<x<25000 and -31000<y<31000 and -32768<z<32767
        assert abs(nx)<1000 and abs(ny)<1000 and yaw<3600 and 35<=wide<190 and 50<=tall<155
        assert old.safe(x/10,y/10)
        assert -1.20<z/100.-floor_height(x/10.,y/10.)<-1.16
    previous=set()
    for index,name in enumerate(('Balanced','High','Ultra')):
        plants=[e for e in rows if e[1]<=index]
        pts={(x,y) for k,tier,x,y,*_ in plants}
        assert previous<pts and len(pts)==len(plants)
        previous=pts
        assert len(pts)>1450 and all(sum(1 for e in plants if e[0]==k)>8 for k in SHAPES)
        counts=Counter(e[0] for e in plants)
        levels=[sum(counts[k]*manifest[k]['triangles'][i] for k in SHAPES) for i in range(3)]
        print(name,len(plants),'roots, all visible triangle budgets by level',levels)
    print('Authored',len(manifest),'species, grounded and checked',len(rows),'plants')
    if '--installed' in sys.argv:
        folder=ROOT/'Unreal/Content/FirstCatch/MarketFlora/Thickets'
        assert (folder/'M_Thickets.uasset').is_file()
        for spec in manifest.values():
            assert b'/Game/FirstCatch/MarketFlora/Thickets/M_Thickets' in (folder/(spec['mesh']+'.uasset')).read_bytes()
        print('Static mesh material paths validated')


if __name__=='__main__':
    test(*generate('--check' in sys.argv or '--installed' in sys.argv))
