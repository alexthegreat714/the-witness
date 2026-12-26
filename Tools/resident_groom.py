"""Resident hair, hand shaped in the common head frame (units in cm).
Run python Tools/resident_groom.py to refresh only Residents_Skin in the
existing bake, or use villagers.py to regenerate every section together.
"""
from functools import lru_cache
from math import asin, atan2, cos, sin, pi, sqrt, tau
from random import Random
import numpy as np

# Base dye, not the final shading. The shader adds shaft breakup across U.
DYE=((.060,.034,.021),(.063,.031,.016),(.054,.025,.014),
     (.033,.020,.014),(.145,.112,.089),(.081,.047,.026),(.069,.038,.020))
BARE=(1,3,5)

SKULL=np.array((1.35,0.,17.55))
@lru_cache(None)
def skull(i):
    """Farthest scalp point in each direction, on a 6 degree grid."""
    import villagers as v
    from scipy.ndimage import maximum_filter
    d=v.identity(i)[0][v.HEAD[0]]-SKULL
    r=np.linalg.norm(d,axis=1)
    use=d[:,2]>-6
    a=np.round((np.arctan2(d[:,1],d[:,0])+pi)*30/pi).astype(int)%60
    h=np.clip(np.round(np.arcsin(d[:,2]/r)*30/pi),-15,15).astype(int)+15
    grid=np.zeros((31,60))
    np.maximum.at(grid,(h[use],a[use]),r[use])
    # Close the gaps between vertices, and across the top.
    return maximum_filter(grid,size=(3,5),mode=('nearest','wrap'))
def clear(i,x,y,z,gap):
    """Move a hair point out until it lies over the scalp."""
    dx,dy,dz=x-SKULL[0],y,z-SKULL[2]
    r=sqrt(dx*dx+dy*dy+dz*dz)
    h=asin(max(-1.,min(1.,dz/r)))*30/pi+15
    a=(atan2(dy,dx)+pi)*30/pi
    grid=skull(i)
    j,k=int(h),int(a)
    f,g=h-j,a-k
    j1=min(30,j+1)
    need=(grid[j,k%60]*(1-g)+grid[j,(k+1)%60]*g)*(1-f)+(grid[j1,k%60]*(1-g)+grid[j1,(k+1)%60]*g)*f+gap
    s=max(1.,need/r)
    return SKULL[0]+dx*s,dy*s,SKULL[2]+dz*s

@lru_cache(None)
def guides(i):
    import villagers as v
    rnd=Random(271441+i)
    R=rnd.uniform
    points=[]; colors=[]; tex=[]; faces=[]
    def shade(gain, grey=False):
        color=(.334,.293,.229) if grey else DYE[i]
        return tuple(k*gain for k in color)

    region=2  # UV0.y integer marks scalp (2), beard (3), upper lip (4).
    def grid(n,m,at):
        off=len(points)
        for j in range(m+1):
            for k in range(n+1):
                u=k/n;t=j/m
                pt,c=at(u,t)
                points.append(pt);colors.append(c)
                tex.append((u,region+.975*t))
                if j<m and k<n:
                    a=off+j*(n+1)+k;d=a+n+1
                    faces.extend(((a,a+1,d),(d,a+1,d+1)))
    # Convex centre fold and different light/dark edges break up broad cards.
    def lock(path,width,col,steps=9,wide=True):
        skew=R(-.24,.24)
        def at(u,t):
            x,y,z,angle=path(t)
            radius=width*(.032+.968*(1-t**1.59)**.78)
            s=(2*u-1)*radius
            f=radius*(.29-.33*abs(2*u-1))
            intensity=(.72+.4*sin(pi*t*.88)+.27*t)*(.79+.31*sin(pi*u)+skew*(2*u-1))
            return ((x-s*sin(angle)+f*cos(angle),y+s*cos(angle)+f*sin(angle),
                     z+s*skew),tuple(a*intensity for a in col))
        grid(2 if wide else 1,steps,at)

    # Start at the part and sweep towards the temples. Give the three
    # uncovered heads separate receding lines, directions and curl radii.
    if i in BARE:
        cx=1.49
        breadth={1:8.4,3:8.88,5:8.86}[i]
        top={1:28.96,3:28.87,5:29.4}[i]
        sweep={1:-.66,3:.28,5:.92}[i]
        def dome(a,lift,extra):
            front=max(0.,cos(a))
            back=max(0.,-cos(a))
            line=16.1+5.22*front-6.4*back
            line+=.84*sin(3*a+i)+.47*sin(8*a-.9*i)+.25*sin(13*a)
            line+=front*({1:.5,3:1.34,5:1.08}[i]-.84*cos(2*a+i))
            rad=cos(lift)
            dz=line-17.9
            height=17.9+(top-17.9)*sin(lift)+dz*rad**2
            # Tilt the hairline toward the forehead, following the brow.
            volume=rad*(1.-.0038*max(0.,dz)**2*rad**2)
            depth=11.82+.29*back
            x,y,z=(cx+(depth*volume+extra)*cos(a),(breadth*volume+extra)*sin(a),
                    height+.64*extra*sin(lift))
            # The tilted hairline sinks the back of the crown into the skull.
            return clear(i,x,y,z,.34+max(0.,extra)*.8) if lift>.12 else (x,y,z)
        def base(u,t):
            a=tau*u
            lift=1.569*(1-t)
            extra=cos(lift)*(.05*sin(23*a+lift)-.10)
            return dome(a,lift,extra),shade(.64+.08*sin(a*17))
        grid(92,18,base)
        # Conforming underlocks, raised curls and fine flyaways. Each clump
        # has a shared bend and phase while finer strands ease apart at ends.
        for layer,count in enumerate((69,65,52)):
            for j in range(count):
                az=tau*(j+R(-.25,.25))/count
                ph=R(-pi,pi)
                start=R(1.19,1.51) if layer==0 else R(.74,1.39)
                tail=R(-.12,.12)+(.11 if layer==0 else 0)
                if cos(az)>.68: tail=max(-.16,tail-.09)
                drift=sweep*R(.58,1.2)
                amplitude={1:.095,3:.134,5:.115}[i]*R(.60,1.11)
                freq={1:8.,3:15.2,5:9.2}[i]*R(.81,1.18)
                for strand in range((2,3,3)[layer]):
                    shoulder=R(.53,1.28)
                    tip=tail+R(-.072,.073)
                    split=R(-.049,.049)
                    width=R(.34,.63) if strand==0 else R(.039,.154)
                    def curl(t):
                        lift=start*(1-t)+tip*t
                        a=az+drift*(1-t)+amplitude*sin(t*freq+ph)+split*(.25+t)
                        rise=.33*layer+shoulder*sin(t*pi)**.56+.32*cos(t*freq+ph)-.16
                        return (*dome(a,lift,rise),a)
                    lock(curl,width,shade(R(.58,1.53),i==5 and R(0,1)<.048),12 if i==3 else 10,strand==0)
        # A few swept wisps turn across the brow. Keep clear of the eyes.
        for j in range(56):
            az=R(-.86,.86)
            end=R(17.85,21.75)+(.8 if i==3 else 0.)
            mid=R(.87,1.53)
            swing=R(.22,.46)*(1 if i==1 else -1)
            def fore(t):
                a=az+swing*(t-.45)+.095*sin(t*6+j*.4)
                lift=.72*(1.-t)
                x,y,z=dome(a,lift,.24+mid*sin(t*pi*.77))
                return x,y,z+(end-z)*t**2,a
            lock(fore,R(.065,.255),shade(R(.81,1.72)),9,j%4==0)

    # Nape hair hugging the neck behind the ear. The covered styles grow from
    # inside the linen band. Several tapered spirals fall forward at the temples.
    for side in (-1,1):
        for j in range(53 if i in BARE else 35):
            a0=side*R(1.83,3.18)
            start=R(16.4,19.2)
            end=R(4.6,10.2)+(2.55 if i==3 else .12)
            spread=R(-.9,.08)
            def nape(t):
                a=a0+side*(.12*sin(t*7+j)+.11*t)
                r=8.44+spread+.39*sin(t*10+j)-1.52*t**2
                if i==2:r*=.89
                return 1.38+1.28*r*cos(a),r*sin(a),start+(end-start)*t,a
            lock(nape,R(.3,.86),shade(R(.68,1.36)),8)
        for j in range(26 if i!=2 else 38):
            offset=R(-.68,.71)
            root=R(18.15,21.2)
            tip=R(10.25,14.1) if i!=2 else R(5.,13.)
            wobble=R(.28,.67)
            origin=R(2.4,4.46)
            sweep=R(.84,2.) if i!=2 else R(.5,2.4)
            for n in range(3):
                w=R(.25,.54) if n==0 else R(.042,.142)
                dx=R(-.19,.2)
                reach=tip+R(-.84,.67)
                def temple(t):
                    x=origin+dx-sweep*t+wobble*sin(t*9+j*.65)
                    y=(7.46+offset+.45*sin(pi*t)+wobble*.61*cos(9*t+j*.65))
                    if i==2:
                        y=min(7.18,y+.23*sin(t*6.5+offset)-.42)
                        x+=1.1*sin(pi*t)+.63*sin(13*t+j*.7)*t
                        y-=.88*t*t
                    if i in (0,3,5):y+=.46
                    return x,y*side,root+(reach-root)*t,side*1.04+.28*sin(t*6+j)
                lock(temple,w*(.69 if i==2 else .90),shade(R(.59,1.66),i==4 and R(0,1)<.34),10,n==0)
    if i==2:
        # Finer loose strands curve forward of the veil and taper at the jaw.
        for side in (-1,1):
            for j in range(27):
                wave=R(-.35,.35)
                start=R(17.3,19.4)
                tip=R(3.9,9.46)
                length=R(.55,1.21)
                def wisp(t):
                    x=5.21+length*sin(4.9*t+.05)+.44*sin(10*t+wave)+wave
                    y=6.65+.42*sin(3.87*t)+.22*sin(12.8*t+wave*4)-.89*t*t
                    return x,y*side,start+(tip-start)*t,side*1.23+.21*cos(8*t)
                lock(wisp,R(.031,.106),shade(R(.66,1.48)),14,False)
    if i not in (1,2):
        # Uniform samples over actual skin triangles keep the beard rooted
        # between sparse jaw vertices and avoid piling up at the lip seams.
        vertices=v.identity(i)[0][v.HEAD[0]]
        triangles=vertices[v.HEAD[2]]
        a,b,c=triangles.transpose(1,0,2)
        areas=np.linalg.norm(np.cross(b-a,c-a),axis=1)
        gen=np.random.default_rng(8733+i)
        chosen=triangles[gen.choice(len(areas),140000,p=areas/areas.sum())]
        samples=np.einsum('ijk,ij->ik',chosen,gen.dirichlet([1]*3,len(chosen)))
        x,y,z=samples.T
        lat=np.abs(y)
        cheek=(x>2.1)&(z>2.94)&(z<5.94+.095*lat**2)&(x>9.76-lat*1.09)
        cheek&=(lat>2.65)|(z<5.72)
        stache=(x>10.93)&(lat<3.56)&(lat>.18)&(z>8.79)&(z<9.68)
        for roots,total,lip in ((samples[cheek],(1260,0,0,1120,1580,1020,1100)[i],False),
                                (samples[stache],202,True)):
            region=4 if lip else 3
            assert len(roots)>total
            for j,(x,y,z) in enumerate(gen.choice(roots,total,replace=False)):
                side=1 if y>0 else -1
                angle=side*min(1.39,abs(y)*.166)
                length=R(.49,1.29)*(1.2 if lip else (3.6,0,0,1.96,4.67,1.72,2.52)[i])
                length*=1-.43*min(1.,abs(y/6.9)) if not lip else 1
                width=R(.043,.127)
                grey=R(0,1)<(.12,0,0,.021,.46,.086,.01)[i]
                sweep=R(.41,1.45) if lip else R(-.49,.08)
                def jaw(t):
                    lift=(.44 if lip else .59)*sin(pi*.67*t)-.047+.16*t+.081*sin(9*t+j*.15)*t
                    curl=.107*sin(7.1*t+j*.23)*t
                    return (x+lift*cos(angle)-curl*sin(angle),y+lift*sin(angle)+side*sweep*t+curl*cos(angle),
                            z-length*t,angle+.31*t*sin(t*9+j*.37))
                lock(jaw,width,shade(R(.48,1.44),grey),5,False)
    return tuple(np.asarray(a) for a in (points,tex,colors,faces))


def append(i,head):
    import villagers as v
    pts,t,c,tri=guides(i)
    v.emit(v.body,v.transform(head,pts),t,c,tri)


def bake(i,old):
    """Use exactly the same ten sampled head poses as the original full bake."""
    import villagers as v
    from types import SimpleNamespace
    heads=[]
    def record(_,head,*args):heads.append(head)
    proxy=SimpleNamespace(SKIN=v.SKIN,HAIR=v.HAIR,arm=v.arm,garments=v.garments,portrait=record)
    x,y,facing,size,role=v.ROSTER[i]
    angles=np.arange(10)*tau/10
    for a in angles:
        v.g.groups=v.g.defaultdict(lambda:([],[],[],[]))
        v.h.pose(role,i,a,i*1.71,proxy)
    p,uv,colors,tri=guides(i)
    before=v.g.groups[v.body]
    off=len(before[0]); index=len(before[3])
    (saved,t,c,f),motion=old
    assert np.array_equal(before[3],f[:index])
    assert np.max(f[:index])==off-1 and np.min(f[index:])==off
    frames=np.array([v.transform(head,p) for head in heads])
    basis=np.stack([np.ones(10),2*np.sin(angles),2*np.cos(angles),2*np.sin(2*angles),2*np.cos(2*angles)])/10
    rotation=np.asarray([v.rot(row,facing) for row in np.eye(3)])
    coeffs=(basis@frames.reshape(10,-1)).reshape(5,-1,3)@rotation*size
    pos=coeffs[0]+[x,y,v.g.ground(x,y)+.08]
    animation=coeffs[1:].transpose(1,0,2).reshape(-1,6,2).transpose(1,0,2)
    uv=uv+[4*(i+1),0]
    assert np.all(np.isfinite(coeffs)) and np.min(colors)>0 and np.max(colors)<=1
    assert uv[:,1].min()>=2 and uv[:,1].max()<5
    assert np.max(t[:off],axis=0)[1]<1
    assert np.max(pos[:,2])-np.min(pos[:,2])<49
    a,b,corners=pos[tri].transpose(1,0,2)
    area=np.linalg.norm(np.cross(b-a,corners-a),axis=1)
    assert area.min()>1e-8
    print(f'Person {i}: {len(p):,} groom vertices, {len(tri):,} triangles. Smallest area {area.min():.6f}',flush=True)
    body=(saved[:off]+pos.tolist(),t[:off]+uv.tolist(),c[:off]+colors.tolist(),f[:index]+(tri+off).tolist())
    return body,[ch[:off]+new.tolist() for ch,new in zip(motion,animation,strict=True)]


if __name__=='__main__':
    from pathlib import Path
    import pickle,sys
    for i in range(7):
        path=Path(__file__).parent/'baked'/f'resident{i}.bin'
        with path.open('rb') as f:sections=pickle.load(f)
        fresh=bake(i,sections['Residents_Skin'])
        if '--check' in sys.argv:
            assert fresh==sections['Residents_Skin']
        else:
            sections['Residents_Skin']=fresh
            tmp=path.with_suffix('.groom')
            with tmp.open('wb') as f:pickle.dump(sections,f,protocol=4)
            tmp.replace(path)
