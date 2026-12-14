"""Generate layered shoreline plant communities. Only local, seeded inputs."""
from math import sin,cos,tau,pi,sqrt
from random import Random
from collections import Counter
import numpy as np
from verge_field import ROOT,X0,Y0,W,H,PEOPLE,WALLS
from verge_plants import plant
from strand_detail import floor_height
from galilee_model import tint
import olive_crowns

def blade(dst,r,x,y,z,h,c,az,lean,width,reed=False,far=False):
    vs,uv,cs,tr=dst
    n=len(vs)
    ax,ay=cos(az),sin(az)
    roll=r(-1.32,1.32)
    wx,wy=sin(az+roll)*width,-cos(az+roll)*width
    phase=x*.013+y*.024
    # Curved blades with a tapered, turned tip. Small variation in the lean
    # within each tussock, but ultimately the same prevailing breeze.
    for v in ((0.,.54) if far else (0.,.38,.73)):
        widthscale=1.-.83*v**1.92
        bend=lean*(.09+.91*v)*v
        xx=x+ax*bend
        yy=y+ay*bend+.081*h*v*v
        zz=z+v*(h-.37*bend)
        k=len(vs)
        for sign in (1.,-1.):
            vs.append((xx+wx*sign*widthscale, yy+wy*sign*widthscale,zz+.16*width*sign))
            uv.append((phase,h*.038*v*v))
            cs.append(tint(c,(.22+.93*sqrt(v))*(1.+.086*sign)))
        if v>0:tr.extend(((k-2,k,k-1),(k,k+1,k-1)))
    t=len(vs)
    vs.append((x+ax*lean,y+ay*lean+h*.081,z+h-.37*lean))
    uv.append((phase,h*.038))
    cs.append(tint(c,1.32))
    tr.append((t-2,t,t-1))
    if reed:
        # The panicle and stalk share the endpoint's wind vector.
        xx,yy,zz=vs[-1]
        w=width*.57
        for q in (0,1):
            dx,dy=(w,.1) if q else (.03,w)
            k=len(vs)
            for f,sg in [(0,0),(.27,1),(.3,-1),(1,0)]:
                vs.append((xx+ax*f*3+sg*dx,yy+f*(ay*2+1.5)+sg*dy,zz+f*h*.15))
                uv.append((phase,h*.038*(1+.11*f)))
                cs.append(tint((.28,.164,.056),.54+.77*f))
            tr.extend(((k,k+1,k+2),(k+2,k+1,k+3)))

def export(name,dst):
    vs,uv,cs,fs=dst
    v=np.asarray(vs,dtype='<f4')
    c=np.asarray(cs,dtype='<f4')
    u=np.asarray(uv,dtype='<f4')
    f=np.asarray(fs,dtype='<i4')
    assert len(v)==len(u)==len(c) and f.min()>=0 and f.max()<len(v)
    assert np.isfinite(v).all() and np.isfinite(u).all() and c.min()>=0 and c.max()<=1.
    # Verify triangle areas after conversion to the game buffer precision.
    a,b,d=v[f].transpose(1,0,2)
    good=np.linalg.norm(np.cross(b-a,d-a),axis=1)>1.e-5
    assert good.all(),(name,(~good).sum())
    with (ROOT/(name+'.bin')).open('wb') as out:
        np.array((len(v),len(f)),dtype='<i4').tofile(out)
        np.column_stack((v,u,c)).astype('<f4').tofile(out)
        f.tofile(out)
    print(name,len(v),'vertices',len(fs),'triangles',flush=True)

def bake():
    rng=Random(95337)
    r=rng.uniform
    def empty():return ([],[],[],[])
    with np.load(ROOT/'field.npz') as arr:
        cover,vigour,herb,blooms,warm,reeds,shelter,canopy=[arr[k] for k in ('cover','vigour','herb','blooms','warm','reeds','shelter','canopy')]
    assert cover.shape==(H,W)
    def value(data,x,y):return int(data[round((y-Y0)/4),round((x-X0)/4)])/255
    for x,y in PEOPLE:
        assert value(cover,x,y)==0
    for _,_,y,door in WALLS:assert value(cover,door,y*.9)==0
    assert not cover[int((-103-Y0)/4):int((103-Y0)/4)].any()
    herbs,grass,bank,fallow=empty(),empty(),empty(),empty()
    count=Counter()
    # Approximate blade spacing in cm. Thin distant shoots without reducing
    # the size of the plant colonies. Density varies inside each colony.
    for lo,hi,step in [(-950,950,10),(-2680,-950,21),(950,2680,21)]:
        far=step>10
        for j in range(lo,hi,step):
            for i in range(639 if far else -1310,2060,step):
                x=i+r(.03,.97)*step
                y=j+r(.03,.97)*step
                weight=value(cover,x,y)
                if weight<.07 or rng.random()>weight**.84:continue
                z=floor_height(x,y)
                wet=value(reeds,x,y)
                if z<(-39 if wet>.27 else -25):continue
                near=abs(y)<773 and x>-720
                shade=value(canopy,x,y)
                density=value(vigour,x,y)
                green=value(herb,x,y)
                protected=value(shelter,x,y)
                warmth=value(warm,x,y)
                patches=value(blooms,x,y)
                reach=min(1.,(abs(y)-99)/171)
                mod=(.39+.61*weight**.56)*(.55+.45*reach)
                angle=r(0,tau)
                c0=(.049,.106,.024) if wet>.27 else (.080,.137,.039) if shade>.29 else (.105,.162,.029)
                straw=(.36,.247,.077)
                tone=min(.95,max(.0,warmth*.83+r(-.13,.16)))
                col=tint(tuple(a+tone*(b-a) for a,b in zip(c0,straw)),r(.61,1.21))
                if wet>.22:
                    dst=bank
                    h=(29.+wet*65)*r(.63,1.22)*mod
                    if abs(y)<420:h*=.68
                    sw=.15
                    n=rng.randrange(5,10)
                    count['reeds']+=1
                else:
                    dst=grass if near else fallow
                    h=(8.2+21*density+8*protected)*r(.60,1.13)*mod
                    if far:h*=1.37
                    sw=.53
                    n=rng.randrange(4,9) if near else rng.randrange(4,7)
                    count['grass']+=1
                for k in range(n):
                    az=angle+k*2.399+r(-.22,.22)
                    scale=r(.54,1.2)
                    xx=x+r(-.36,.36)*step
                    yy=y+r(-.36,.36)*step
                    hh=h*scale
                    width=r(.38,.83)*(1.45 if far else 1.)*(1.38 if wet>.22 else 1.)
                    blade(dst,r,xx,yy,floor_height(xx,yy)-.45,hh,tint(col,r(.65,1.23)),az,
                          hh*r(.08,sw*1.46),width,wet>.48 and k==0 and rng.random()<.38,far or hh<14)
                if wet>.27 or z<-21:continue
                # Low fans interlock at the roots. Flowering stems are concentrated
                # in the sunlit openings. Taller grey-green boughs gather at walls.
                p=rng.random()
                kind=None
                if p<.03+.22*green**1.47:
                    kind='rosette'
                    ht=r(9,22)*mod
                    color=(.061,.124,.037) if shade>.25 else (.105,.16,.043)
                elif p>.976-.128*protected*green and weight>.5 and abs(y)>269:
                    kind='scrub'
                    ht=r(23,46)*mod*(1.16 if far else 1.)
                    color=(.093,.146,.069)
                elif p<.30 and p>.255 and patches>.28 and not far:
                    kind='flower'
                    ht=r(22,42)*mod
                    color=(.095,.142,.039)
                if kind:
                    count[kind]+=1
                    plant(herbs,x,y,z,ht,angle,kind,tint(color,r(.64,1.19)),rng)
                    if kind=='rosette' and patches>.64 and not far and rng.random()<.34:
                        plant(herbs,x,y,z,min(39,ht*2.1),angle+.5,'flower',col,rng)
                        count['flower']+=1
    print(count,flush=True)
    for name,d in [('WallHerbs',herbs),('Grasses',grass),('Banks',bank),('Fallow',fallow)]:
        export(name,d)
    export('Crown',olive_crowns.generate())
if __name__=='__main__':bake()
