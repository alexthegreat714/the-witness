"""Higher, older stands on undisturbed soil. Branching runners grow downhill."""
from math import sin,cos,tau
from random import Random
from collections import Counter
from galilee_model import tint
from verge_field import ROOT,X0,Y0,PEOPLE
from verge_plants import plant
from strand_detail import floor_height
from verge_bake import export,blade
import numpy as np

# Each clump has a different local dominant. A few sprawl down into the
# edge of the track. Keep the low mooring rope, net and worktables readable.
def bake():
    color=[(.92,.65,.135),(.83,.72,.45),(.41,.207,.356),(.84,.385,.054)]
    data=([],[],[],[])
    rng=Random(52621)
    r=rng.uniform
    count=Counter()
    with np.load(ROOT/'field.npz') as fields:
        cover=fields['cover']
    # x, y, major axis, spread, tallest stem, flower hue, relative flowering
    islands=[
        (-130,-237, .43, 42,28,1,.35),(-5,-317,-.34,48,36,0,.52),
        (138,-394, .6,45,40,1,.42),(345,-398,-.51,41,42,0,.34),
        (577,-369,-.24,42,36,2,.12),(782,-355,.86,72,53,1,.15),
        (934,-302,.28,65,38,0,.56),(1037,-434,.2,82,54,1,.08),
        (1170,-549,.55,82,50,2,.45),(1477,-330,.23,44,30,1,.29),
        (1520,-599,-.72,86,48,0,.25),(1650,-693,.83,70,55,1,.1),
        (1590,-256,.83,41,24,0,.46),(1748,-326,-.55,23,32,1,.28),
        (456,373,-.36,42,34,0,.42),(382,287,.24,40,25,1,.1),
        (583,332,.18,52,50,1,.38),(695,346,.29,68,43,2,.2),
        (827,266,-.29,36,24,0,.37),(973,424,-.78,75,55,1,.12),
        (1085,512,.27,52,42,0,.31),(1232,281,.65,24,28,0,.19),
        (1336,501,-.6,62,45,1,.42),(1480,388,.76,46,38,0,.42),
        (1558,518,.08,62,61,1,.18),(1702,344,.43,29,31,1,.27),
        (1793,291,.31,37,27,0,.33),(1865,380,.36,50,39,1,.15),
        (1435,-1241,-.71,82,68,1,.38),(1174,-996,-.7,63,49,0,.17),
        (1096,852,.8,61,63,1,.29)]
    for x,y,yaw,spread,h,hue,abundance in islands:
        main=rng.choice([(.086,.14,.058),(.102,.139,.081),(.089,.126,.026),(.129,.144,.04)])
        for _ in range(5):
            a=yaw+r(-1.27,1.27)
            reach=spread*r(.44,1.19)
            for k in range(9):
                u=k/8
                p=x+reach*u*cos(a)+r(-10,10)
                q=y+reach*u*sin(a)+r(-10,10)
                if abs(q)<155 or any((p-i)**2+(q-j)**2<65**2 for i,j in PEOPLE):continue
                c=float(cover[round((q-Y0)/4),round((p-X0)/4)])/255.
                if c<.16:continue
                z=floor_height(p,q)
                if z< -23:continue
                ht=h*(.93+.31*c)*r(.68,1.15)*(1.-.54*u)
                kind='scrub' if k<4 and rng.random()<.75 else 'rosette'
                angle=r(0,tau)
                plant(data,p,q,z,ht*(.59 if kind=='rosette' else 1.),angle,kind,tint(main,r(.64,1.17)),rng)
                count[kind]+=1
                if rng.random()<abundance:
                    plant(data,p,q,z,min(ht*.45+h*r(.5,.87),h*1.35),angle+.8,'flower',tint(main,.93),rng,color[hue])
                    count['flower']+=1
                if k%3==1:
                    blade(data,r,p,q,z-.41,ht*1.23,(.25,.21,.083),angle,.22*ht,.4,True)
    print(count)
    export('Colonies',data)
if __name__=='__main__':bake()
