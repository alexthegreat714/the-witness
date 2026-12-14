"""Submerged shelf, cobbles and ribbon weeds for the landing. UE centimetres."""
from collections import defaultdict
from math import sin, cos, pi, tau, isfinite
from random import Random

import galilee_model as g


def smooth(t):
    t = max(0., min(1., t))
    return t*t*(3.-2.*t)


def floor_z(x, y):
    """Analytic height before triangulation. The original Ground ends at x=2760."""
    if x <= 2760:
        return g.ground(x, y)
    t = min(1., (x-2760)/840)
    s = smooth(t)
    # Hermite shoulder matching the beach's mean gradient of -0.108.
    z = (1-s)*g.ground(2760, y) - 360*s - 90.72*t*(1-t)**2
    d = smooth((x-3600)/1300)
    rolling = 21*sin(.003*x+.0016*y)+14*cos(.005*y-.002*x)
    ripples = sin(.114*x+.019*y+1.32*sin(.021*y+.006*x))
    return z + d*(rolling-140) + s*(1-d)*1.4*ripples


def shelf():
    # Reuse Ground boundary samples exactly. The grid grows coarser offshore.
    xs = ([2760+15*i for i in range(56)] + [3600+40*i for i in range(35)]
          + [5000+225*i for i in range(41)])
    ys = [-5200+10400*j/174 for j in range(175)]
    extra = [5200+100*i for i in range(1,27)]
    rows = [-y for y in reversed(extra)] + ys + extra
    # Resolve the sand ridges better in the most frequently visited channel.
    rows += [(a+b)/2 for a,b in zip(ys,ys[1:]) if abs(a+b)<2400]
    rows.sort()
    def grid(columns, lines):
        nx, ny = len(columns)-1, len(lines)-1
        def sample(u,v):
            x, y = columns[round(u*nx)], lines[round(v*ny)]
            z = floor_z(x,y)
            glint = sin(.114*x+.019*y+1.32*sin(.021*y+.006*x))
            silt = .72+.09*sin(.009*x+.002*y)+.07*cos(.021*y-.018*x)
            tone = (silt+.075*glint)*(1-.43*smooth((x-3350)/2400))
            return x,y,z,(x+.175*y)/195,(y-.175*x)/195,g.tint((.95,.87,.70),tone)
        g.patch('Bed_Shore',nx,ny,sample)
    # A midpoint on the joining edge must lie on the original linear segment.
    grid(xs,rows)
    vertices = g.groups['Bed_Shore'][0]
    for j,y in enumerate(rows):
        if -1200 <= y <= 1200 and y not in ys:
            i = j*len(xs)
            z = .5*(vertices[i-len(xs)][2]+vertices[i+len(xs)][2])
            vertices[i] = (2760,y,z)
    inland = [2760-58.125*i for i in reversed(range(23))]
    grid(inland,[5200]+extra)
    grid(inland,[-y for y in reversed(extra)]+[-5200])


def grass(x, y, r):
    """Two tapered faces across each folded blade. UV.v is height along the blade."""
    z = floor_z(x,y)-5
    height = min(r(28,114), -z-48)
    if height < 14:
        return
    hue = r(.7,1.11)
    green = (.107*hue,.205*hue,.046)
    direction = -.50+.5*sin(.007*y+.002*x)
    for j in range(int(r(6,11))):
        a = j*2.399+r(-.28,.28)
        h = height*r(.48,1.)
        width = r(.92,2.87)
        twist = r(-1.62,1.62)
        spread = h*r(.13,.57)
        phase = r(0,tau)
        def blade(u,v):
            k = u*2-1
            lean = .36*h*v*v + .066*h*v*sin(6*v+phase)
            reach = 4.1+spread*v**1.65
            yaw = a+twist*v
            w = width*(.32+.96*sin(pi*v)**.55)*(1.-.87*v**4)
            rib = .31*(1.-abs(k))*w
            xx = x+reach*cos(a)+lean*cos(direction)+w*k*sin(yaw)+rib*cos(yaw)
            yy = y+reach*sin(a)+lean*sin(direction)-w*k*cos(yaw)+rib*sin(yaw)
            zz = z+h*v*(1-.14*v**3)
            tone = (.31+.89*v)*(1+.26*k+.16*sin(phase))
            return xx,yy,zz,u,v,g.tint(green,tone)
        g.patch('Bed_Botanical',2,5,blade)


def shallows(r):
    # Gravel collects in pockets around the larger stones. Leave sandy channels.
    clusters = [(2260,-140),(2390,170),(2640,48),(2870,-156),(3120,204),
                (3330,-370),(3630,90)]
    clusters += [(r(2090,4160),r(-1700,1700)) for _ in range(59)]
    clusters += [(r(2660,5540),r(-5500,5500)) for _ in range(32)]
    for x,y in clusters:
        size = r(14,59)
        for j in range(9):
            a = r(0,tau)
            dist = 0 if not j else size*r(.74,2.84)
            xx,yy = x+dist*cos(a), y+dist*.76*sin(a)
            z = floor_z(xx,yy)
            rad = min(size if not j else size*r(.12,.47), -z-45)
            if rad < 4:
                continue
            c = g.tint((.75,.74,.65),r(.42,1.17))
            g.stone('Bed_Rock',(xx,yy,z-3),(rad*1.31,rad,rad*r(.51,.85)),
                    c,9 if not j else 5,r(.62,.97))
        for j in range(3):
            a = r(0,tau)
            distance = size*r(1.22,3.56)
            grass(x+distance*cos(a),y+distance*sin(a),r)


def build():
    """Return regular Galilee mesh groups, preserving the caller's state."""
    previous, rng = g.groups, g.R.getstate()
    g.groups = defaultdict(lambda:([],[],[],[]))
    try:
        g.R.seed(75126)
        shelf()
        shallows(Random(84136).uniform)
        return dict(g.groups)
    finally:
        g.groups = previous
        g.R.setstate(rng)


if __name__ == '__main__':
    before = g.groups, g.R.getstate()
    parts = build()
    assert g.groups is before[0] and g.R.getstate()==before[1]
    assert set(parts)=={'Bed_Shore','Bed_Rock','Bed_Botanical'}
    assert sum(len(part[3]) for part in parts.values()) < 160000
    for label,(xyz,uv,col,faces) in parts.items():
        print(label,len(xyz),'vertices',len(faces),'triangles',max(p[2] for p in xyz))
        assert len(xyz)==len(uv)==len(col)
        assert all(isfinite(s) for row in xyz+uv+col for s in row)
        assert all(len(set(f))==3 and min(f)>=0 and max(f)<len(xyz) for f in faces)
        assert all(0<=k<=1 for c in col for k in c)
        if label != 'Bed_Shore':
            assert max(p[2] for p in xyz)<-40
    verts = set(parts['Bed_Shore'][0])
    for j in range(175):
        y = -5200+10400*j/174
        assert (2760,y,g.ground(2760,y)) in verts
    print('Lake bed OK')
