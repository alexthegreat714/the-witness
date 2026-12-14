"""First-century village finishes, native 3D vegetation and water geometry."""
from math import *
from galilee_model import patch,quad,box,tube,cord,stone,ground,plus,tint,rot
import galilee_model as g
from random import Random
R=Random(625);r=R.uniform;choose=R.choice
def leaf(start,end,w,angle,color,flex,stem=False):
    vs,uv,colors,faces=g.groups['Sprays_Orchard' if not stem else 'Meadow_Orchard']
    d=tuple(a-b for a,b in zip(end,start))
    phase=start[0]*.014+start[1]*.011+.58*sin(start[2]*.07)
    n=len(vs)
    for i,(s,k) in enumerate([(0,0),(.45,-1),(.49,0),(.45,1),(1,0)]):
        p=tuple(x+y*s for x,y in zip(start,d))
        dz=(1.7 if stem else .56)*w*sin(pi*s)
        p=plus(p,(k*w*sin(angle),-k*w*cos(angle),dz-.46*abs(k)*w))
        vs.append(p);uv.append((phase,flex*s));colors.append(tint(color,[.35,.88,1.21,.68,1.17][i]))
    for i,j,k in [(0,2,1),(0,3,2),(1,2,4),(2,3,4)]:faces.append((n+i,n+j,n+k))
def olive(x,y,h):
    z=ground(x,y)-6
    s=h/500
    root=(x,y,z);crown=plus(root,(12,-9,s*153))
    for j in range(10):
        a=j*pi/5
        last=plus(root,(r(36,72)*cos(a),r(36,72)*sin(a),-9))
        for i,rad in enumerate([23,18,15,12]):
            t=(i+1)/4
            p=plus(root,(24*s*cos(a+t*1.08)+12*t,24*s*sin(a+t*1.08)-9*t,s*153*t**1.52))
            tube('Boughs_Wattle',last,p,(rad+3)*s,rad*s,(.55,.48,.35),7,148)
            last=p
    for j in range(8):
        a=j*2.399
        elbow=plus(crown,(99*s*cos(a),99*s*sin(a),s*r(37,151)))
        tube('Boughs_Wattle',crown,elbow,26*s,13*s,n=10)
        for k in [-1,1]:
            b=a+k*r(.43,1.28);length=r(77,147)*s
            fork=plus(elbow,(length*cos(b),length*sin(b),s*r(46,108)))
            tube('Boughs_Wattle',elbow,fork,14*s,6*s)
            for i in range(7):
                t=b+r(-1.9,1.9)
                p=plus(fork,(91*s*cos(t),91*s*sin(t),r(-62,99)*s))
                tube('Boughs_Wattle',fork,p,5.5*s,1.6*s,n=4)
                for l in range(7):
                    t=r(0,tau)
                    q=plus(p,(66*s*cos(t),66*s*sin(t),r(-59,66)*s))
                    tube('Boughs_Wattle',p,q,1.75*s,.25*s,n=3)
                    col=choose([(.09,.14,.036),(.19,.24,.072),(.16,.21,.075),(.092,.115,.043),(.25,.286,.107)])
                    for i2 in range(19):
                        a2=t+i2*2.39;length=r(9,22)*s
                        b1=tuple(p[k]+(q[k]-p[k])*i2/19 for k in range(3))
                        b2=plus(b1,(length*cos(a2),length*sin(a2),r(-11,13)*s))
                        leaf(b1,b2,length*.144,a2,tint(col,r(.57,1.12)),1.42)
                    if l%3==0:
                        for m in range(6):
                            center=plus(q,(r(-7,7),r(-7,7),r(-6,6)))
                            for k in range(5):
                                az=tau*k/5
                                leaf(center,plus(center,(4*cos(az),4*sin(az),1.4)),1.92,az,(.95,.63,.52),.95)
def meadow():
    for i in range(1700):
        x=r(-768,1890);y=choose([-1,1])*r(206,858)
        if x>1210 and abs(y)<420 and i%4!=1:continue
        if abs(y)>428 and x<690:continue
        if i%6==1 and x<1210:y*=.74
        z=ground(x,y)-2.64
        h=r(12,48)*(.83+.32*sin(y*.062+x*.015))
        col=choose([(.18,.218,.038),(.186,.179,.051),(.233,.217,.057),(.42,.323,.119),(.089,.13,.028),(.116,.168,.029)])
        for j in range(24):
            a=r(0,tau);l=r(.1,.81)*h
            root=(x+r(-15,15),y+r(-15,15),z)
            tip=plus(root,(l*cos(a),l*sin(a),r(.33,1.17)*h))
            leaf(root,tip,r(.36,1.42),a,tint(col,r(.55,1.3)),h*.052,True)
        if i%3==0:
            tint1=choose([(.91,.51,.036),(.89,.78,.58),(.86,.335,.049),(.44,.169,.13)])
            for j in range(4):
                t=(x+r(-17,17),y+r(-17,17),z+r(.85,1.38)*h)
                tube('Stems_Orchard',(x,y,z),t,.23,.11,col,n=3)
                for k in range(7):
                    a=tau*k/7
                    leaf(t,plus(t,(3*cos(a),3*sin(a),.94)),1.26,a,tint1,.17,True)
                stone('Heart_Orchard',t,(.85,.85,1.46),(.38,.165,.012),4)
def architecture():
    g.R.seed(233)
    # Replay the house generator's earlier random draws to match the existing doorways exactly.
    g.landscape()
    g.groups.clear()
    for y in [-765,765]:
        sign=1 if y<0 else -1
        for x in [-5010,-4210,-2840,-1920,-506,343]:
            if (x,y)==(-1920,765):continue
            w,d,h=g.r(585,734),g.r(540,665),g.r(292,359)
            g.house(x,y,w,d,h,True)
            if x<-900:continue
            face=y+sign*d/2
            top=ground(x,y)-20+h
            door=x-.17*w
            for row in range(10):
                xx=x-w/2
                while xx<x+w/2-10:
                    bw=min(r(31,78),x+w/2-xx);mid=xx+bw/2
                    zz=top+43-30*row
                    if zz<205 and abs(mid-door)<74+bw*.34 or 112<zz<229 and abs(mid-x-.29*w)<52+bw*.33:
                        xx+=bw;continue
                    if row<2 or (row>5 and r(0,1)<.22) or xx<x-w/2+52 or xx>x+w/2-88 or row<4 and x>0 and y>0:
                        stone('Coping_Sunstone',(mid,face+sign*(4 if row else -10),zz),(bw*.52,23 if row==0 else 10,r(14,19)),tint((.84,.76,.63),r(.42,.94)),10,.38)
                    xx+=bw
            # Reed bundles, hems and exposed timber ends add an uneven shadow line.
            for t in range(155):
                xx=x+w*(t/154-.5)
                tube('Thatch_Reed',(xx,face-sign*69,top+14),(xx+r(-3,3),face+sign*r(16,31),top+r(9,17)),r(1.2,3.2),1.74,tint((.78,.545,.28),r(.4,.89)),4)
            for dz in [48,121]:
                for dx in [-44,45]:
                    stone('Latch_Rock',(door+dx,face+sign*19,dz),(1.95,2,2),(.26,.23,.205),6)
            cord('Latch_Rock',[(door+32+4*cos(i*pi/9),face+sign*21,95+6*sin(i*pi/9)) for i in range(19)],.83,(.22,.19,.17))
            for j in range(4):
                xx=door+(j-1.5)*33
                stone('Steps_Sunstone',(xx,face+sign*28,ground(xx,face)+2),(18,30,6),(.61,.54,.46),10,.43)
    # Keep the hand-built trims above, discard duplicated houses.
    for k in list(g.groups):
        if not k.startswith(('Coping','Thatch','Latch','Steps')):del g.groups[k]
    for side in [-1,1]:
        for x,y in [(715,619),(450,1020),(87,1420)]:
            x+=r(-37,30);y=side*(y+r(-50,130));h=r(475,715)
            tube('Boughs_Wattle',(x,y,0),(x+22,y,h),21,11,n=12)
            for i in range(21):
                a=i*2.399
                length=r(141,244);dz=r(-137,116)
                def spine(t):
                    return x+22+length*cos(a)*t,y+length*sin(a)*t,h+t*dz+96*sin(pi*t)
                for j in range(12):tube('Palm_Orchard',spine(j/12),spine((j+1)/12),3.4-j*.23,c=(.133,.141,.035),n=4)
                for j in range(43):
                    v=(j+.4)/44
                    for k in [-1,1]:
                        l=(17+46*sin(pi*v))*r(.81,1.21)
                        leaf(spine(v),plus(spine(v),rot((l*.64,k*l,-l*.74),a)),3.32,a+k*.91,tint((.103,.148,.039),r(.58,1.15)),1.38)
def lake():
    def depth(u,v):
        x=1480+u**3*194100
        a=v*2-1
        y=a*(3140+abs(a)**5*8900+u**3*565000)
        return x,y,-32,x/128,y/128
    patch('Lake_Kinneret',388,309,depth)
def build():
    architecture()
    for x,y,h in [(799,-518,532),(775,735,485),(-820,-422,584),(-1160,620,482),(1330,-1290,540)]:
        olive(x,y,h)
    meadow()
    lake()
if __name__=='__main__':
    build()
    for k,data in g.groups.items():print(k,len(data[0]),len(data[-1]))
