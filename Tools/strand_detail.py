"""Small-scale debris and plants fitted to the actual tessellated ground, in cm."""
from collections import defaultdict
from math import sin,cos,pi,tau,exp,floor
from random import Random
import galilee_model as g

def floor_height(x,y):
    def tri(px,py,f):
        i,j=floor(px),floor(py)
        a,b=px-i,py-j
        base=f(i+1,j)*a+f(i,j+1)*b
        if a+b<=1:return base+(1-a-b)*f(i,j)
        return base+(a+b-1)*(f(i+1,j+1)-f(i+1,j)-f(i,j+1))
    z=tri((x+6540)*160/9300,(y+5200)*174/10400,
        lambda i,j:g.ground(-6540+i*9300/160,-5200+j*10400/174))
    def left(j):
        p=9000*(j/205-.5)
        return 1330+78*sin(.008*p)+50*cos(.018*p)
    v=205*(y/9000+.5)
    j=floor(v)
    u=(x-left(j)-(v-j)*(left(j+1)-left(j)))*49/1280
    if u<=0 or u>=49:return z
    def edge(i,j):
        q=left(j)+1280*i/49
        p=9000*(j/205-.5)
        return g.ground(q,p)+3*sin(i/49*4)+2*cos(.052*p+.034*q)-6*exp(-i/49*20)
    return max(z,tri(u,v,edge))

def generate():
    prior=g.groups,g.R.getstate()
    try:
        g.groups=defaultdict(lambda:([],[],[],[]))
        g.R.seed(285)
        R=Random(1198)
        r=R.uniform
        for k in range(380):
            x=r(-340,1890)
            y=R.choice((-1,1))*r(20,550)
            if abs(y)<110 and x<1350 and R.random()<.79:continue
            for i in range(R.randrange(3,11)):
                xx,yy=x+r(-19,19),y+r(-26,26)
                z=floor_height(xx,yy)
                sz=r(.48,2.1)*(1.52 if x>1320 else 1.)
                c=R.choice([(.36,.27,.18),(.56,.52,.41),(.25,.23,.17),(.105,.096,.09),(.13,.098,.07)])
                g.stone('Talus',(xx,yy,z-.09),(sz*r(1.14,1.77),sz,sz*r(.34,.76)),g.tint(c,r(.45,1)),5,r(.65,1.03))
        for k in range(770):
            x,y=R.choice([(785,-420),(747,464),(1280,-425),(1140,390)])
            x+=r(-564,478);y+=r(-390,390)
            if abs(y)>619 or x>1720:continue
            angle=r(0,tau)
            length=r(4.8,11.3)
            tone=g.tint(R.choice([(.18,.126,.039),(.33,.196,.074),(.119,.118,.031),(.12,.084,.040)]),r(.32,.96))
            def leaf(u,v):
                a,b=g.rot(((u-.5)*length,(v-.5)*2.25*(.16+sin(pi*u)),0),angle)[:2]
                return (x+a,y+b,floor_height(x+a,y+b)+.23+.48*(1.-sin(pi*u))+.17*sin(pi*v),u,v,g.tint(tone,.78+.4*v))
            g.patch('Litter',3,2,leaf)
            if k%7==0:
                p=[]
                for i in range(4):
                    xx=x+i*5*cos(angle)+r(-1,1)
                    yy=y+i*5*sin(angle)+r(-1,1)
                    p.append((xx,yy,floor_height(xx,yy)+.20))
                g.cord('Litter',p,.37,(.11,.054,.022),4)
        # Dense clumps of slender curled blades and seed heads. Keep the lane open.
        for i in range(268):
            x=r(-510,1920)
            y=R.choice((-1,1))*r(224,528)
            if x<620 and abs(y)>415:continue
            if x>1450 and abs(y)<267:continue
            height=r(14.,61.)*(.53 if abs(y)<300 else 1.)
            color=R.choice([(.078,.128,.025),(.147,.157,.031),(.175,.17,.04),(.28,.198,.061)])
            for j in range(24):
                a=r(0,tau)
                cx,cy=x+r(-12,12),y+r(-12,12)
                z=floor_height(cx,cy)-.74
                h=height*r(.62,1.1); bend=r(.24,.96)*h
                w=r(.24,.75)
                def blade(u,v):
                    reach=v*(.1+.9*v)*bend
                    width=w*(u-.5)*2*(1.-.96*v**2)
                    xx=cx+reach*cos(a)+width*sin(a+v)
                    yy=cy+reach*sin(a)-width*cos(a+v)
                    return (xx,yy,z+v*(h-.47*reach),cx*.013+cy*.024,h*.054*v*v,
                            g.tint(color,(.3+.88*v)*(.86+.26*u)))
                g.patch('Rushes',1,3,blade)
        return dict(g.groups)
    finally:g.groups=prior[0];g.R.setstate(prior[1])

if __name__=='__main__':
    for k,(v,uv,col,idx) in generate().items():
        assert len(v)==len(uv)==len(col) and all(0<=min(t)<=max(t)<len(v) for t in idx)
        print(k,len(v),len(idx))
