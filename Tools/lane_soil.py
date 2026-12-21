"""Unique centimetre-scale surface relief for the Capernaum gate to lakeshore.
The standalone script bakes the legacy flat surface. For the current relief
mesh and stochastic scan layers run lane_rebuild.py with desktop Python.
"""
from pathlib import Path
from math import cos, sin, pi
import numpy as np
import cv2

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT/'ArtSource'/'MarketRoad'
X0, Y0, W, H = -6656, -512, 8192, 1024
SITE = [(-6110,190),(-5530,-160),(-4740,213),(-3980,-206),(-3320,131),
        (-3080,-85),(-3000,151),(-2680,143),(-2090,-215),(-1470,159),
        (-465,-212),(-624,210),(50,174),(441,-158),(664,-163)]


def smooth(t):
    a = np.clip(t,0,1)
    return a*a*(3.-2.*a)


def axis(x):
    # The width left by the projecting fish canopy pushes traffic north.
    return 17*np.sin(.0027*x-1.2)+12*np.cos(.0053*x+1.2)+41*np.maximum(0.,1-np.abs(x+2910)/500.)


def build(output=OUT, finish=None):
    rng = np.random.default_rng(29042)
    cv2.setNumThreads(3)
    rand, normal = rng.uniform, rng.standard_normal
    y = np.arange(H,dtype='f')[:,None]+Y0+.5
    x = np.arange(W,dtype='f')[None,:]+X0+.5
    def noise(s,sy=None):
        shape = (max(2,round(H/(sy or s))),round(W/s))
        return cv2.resize(normal(shape,dtype='f'),(W,H),interpolation=cv2.INTER_CUBIC)
    def disc(px,py,rx,ry):
        return ((x-px)/rx)**2+((y-py)/ry)**2
    def stamp(px,py,angle,r):
        i,j = round(px-X0),round(py-Y0)
        box = np.s_[max(j-r,0):j+r,max(i-r,0):i+r]
        u,v = x[:,box[1]]-px, y[box[0]]-py
        return box, u*cos(angle)+v*sin(angle), v*cos(angle)-u*sin(angle)

    wide, soil, grit = noise(187), noise(41,37), noise(10)
    fines = .64*noise(4)+.43*noise(2)+.42*normal((H,W),dtype='f')
    broken = .44*noise(29,16)+.41*grit+.36*fines
    offset = y-axis(x)
    width = 101.+17.*noise(294,205)+12.*soil+6.4*grit+4.*fines
    tread = smooth((width+83.-np.abs(offset))/108.)
    # Branches connecting foot traffic to the tax desk, shelter and stalls.
    for px,py in SITE:
        box,u,v = stamp(px,py*.65,rand(-.56,.56),216)
        worn = smooth(1.35-(u/rand(50,98))**2-(v/(abs(py)*.72))**2+.13*broken[box])
        tread[box] = np.maximum(tread[box],worn)
    # Traffic curves, separates and loses definition on dry hardpack.
    track,bank = np.zeros((H,W),'f'),np.zeros((H,W),'f')
    yielding = .52+.48*smooth(.48+.55*soil+.23*grit+.36*wide)
    for drift,gauge,force in [(0.,68.,1.),(22.,61.,.47),(-29.,66.,.36)]:
        line = offset-drift-noise(205,810)*6.9-noise(49,920)*1.65
        for sign in (-1,1):
            side = np.abs(line+sign*gauge+.96*broken+1.08*noise(36,148))
            width = 6.2+2.9*smooth(noise(112,254)+.45)+1.4*broken
            w = np.clip(width,3.8,14.)
            continuity = smooth(.57+.48*noise(205,124)+.30*noise(44,17)+.16*broken)
            pressure = force*(.07+.88*continuity)*yielding
            track = np.maximum(track,pressure*(.64*np.exp(-(side/w)**2)+.36*np.exp(-(side/19.)**2)))
            bank = np.maximum(bank,pressure*np.exp(-((side-1.6*w)/6.2)**2))
    # Older broad hollows and plugs of compacted earth between the wheel runs.
    low = .35*wide+.37*soil+.29*grit+.32*noise(63,17)+.24*broken
    chip = smooth((.5-tread)*.93+low+.36+.36*bank-.25*track)
    hollows = smooth(-.24+.64*noise(105,67)+.25*soil+.16*grit)*(.43+.57*tread)
    # A damp edge and eroded spill below the fish table, localized dark soil
    # where the water jars stand, dusty stones returning at the town gate.
    damp = smooth(1.07-disc(-2926,-99,166,94)+.25*soil+.19*broken)
    damp = np.maximum(damp,.77*smooth(1.08-disc(-2467,208,138,96)+.26*soil+.14*broken))
    damp = np.maximum(damp,.48*smooth(1.-disc(-1636,142,84,81)+.28*broken))
    damp = np.maximum(damp,low*.14+.28*hollows+.14*track)
    damp = smooth(np.clip(damp,0.,1.))
    # Heel and toe are individually compressed. Leave incomplete marks and
    # scuffed rims. Hooves alternate in pairs with variable stride, never a stamp grid.
    marks = np.zeros_like(track)
    lips = np.zeros_like(track)
    def imprint(px,py,angle,hoof=False):
        if abs(py)>456 or not -6615<px<1476:return
        sl,u,v = stamp(px,py,angle,20)
        u = u+broken[sl]*.68
        v = v+fines[sl]*.27
        if hoof:
            d = (u/rand(5.2,6.35))**2+(v/rand(4.05,5.05))**2
            inset = smooth((1.-d)*3.5)*(.45+.55*smooth((d-.34)*3.))
            inset *= smooth((u+5.2)/2.+abs(v)*.27)
        else:
            d = np.minimum(((u-5.)/rand(7.,9.3))**2+(v/4.84)**2,
                           ((u+7.)/rand(5.5,7.2))**2+((v-.37)/3.8)**2)
            inset = smooth((1.-d)*3.2)*np.clip(.83+.036*u*rand(-1.,1.),.27,1.)
        weight = rand(.33,1.02)*smooth(.62+.63*broken[sl]+.18*soil[sl]+.28*fines[sl])
        marks[sl] = np.maximum(marks[sl],inset*weight)
        lips[sl] = np.maximum(lips[sl],weight*smooth(1.-np.abs(d-1.16)*1.95))
    for k in range(42):
        px = rand(-6440,1100)
        hoof = k<13
        path = rand(-36,36) if hoof else rand(-137,137)
        direction = rng.choice([-1,1])
        for step in range(rng.integers(5,26)):
            px += direction*rand(38.,56.) if hoof else direction*rand(51.,78.)
            path += rand(-5.,5.)
            py = axis(px)+path+(-1)**step*rand(6.,13.)
            if rand(0,1)>.28:
                imprint(px,py,(pi if direction<0 else 0.)+rand(-.29,.29),hoof)
    for px,py in SITE:
        for _ in range(rng.integers(7,20)):
            imprint(px+normal()*47,py+normal()*27,rand(-pi,pi))
    # Polygonal dry clay breaks up locally in low packed patches. Use
    # jittered cell boundaries, softened under regular foot traffic.
    cells = np.ones((H,W),'uint8')
    cells[rng.integers(0,H,16790),rng.integers(0,W,16790)] = 0
    _,labels = cv2.distanceTransformWithLabels(cells,cv2.DIST_L2,5,labelType=cv2.DIST_LABEL_PIXEL)
    edge = ((labels!=np.roll(labels,1,0))|(labels!=np.roll(labels,1,1))).astype('f')
    cracks = cv2.GaussianBlur(edge,(5,5),.64)*smooth(noise(75,59)+.35*soil-.52+.47*broken)
    cracks = cv2.remap(cracks,x-X0-.5+1.6*grit+.46*fines,y-Y0-.5+1.3*broken+.25*fines,cv2.INTER_LINEAR)
    cracks *= .88-.44*chip-.32*damp
    # Pockets of mineral grit and flat river stone in the soil itself.
    mineral, fleck = np.zeros_like(track),np.zeros_like(track)
    for j in range(13800):
        px,py = rand(-6536,1300),rand(-395,395)
        ix,iy = int(px-X0),int(py-Y0)
        if rand(0,1)>.32+.68*chip[iy,ix]:continue
        a = rand(1.4,4.)+rand(0,1)**3*(3.+5.*chip[iy,ix])
        if abs(py)<90:a *= .68
        sl,u,v = stamp(px,py,rand(-pi,pi),int(a*1.62)+2)
        d = np.abs(u/a)**2.4+np.abs(v/(a*rand(.45,.94)))**2.4
        f = smooth(1.45-d*1.18+.29*fines[sl])
        mineral[sl] = np.maximum(mineral[sl],f*rand(.45,1.))
        fleck[sl] += f*rand(-.34,.45)
    # Physical relief in cm. Fold local occlusion from the same height field
    # into the pigment at two radii, preserving the broad terrain lighting.
    z = (.69*soil+.87*wide+.29*grit+.13*fines+.16*broken)*(.94-.29*tread+.29*chip)
    z += .58*bank-1.95*track-1.17*hollows-.54*damp+.82*mineral-.46*marks+.19*lips-.39*cracks
    z = cv2.GaussianBlur(z,(5,5),.54)
    dy,dx = np.gradient(z)
    slopes = np.stack((-dx,dy,np.ones_like(z)),axis=2)
    slopes /= np.sqrt((slopes**2).sum(2))[:,:,None]
    inset = .42*(cv2.GaussianBlur(z,(13,13),2.15)-z)+.17*(cv2.GaussianBlur(z,(43,43),7.)-z)
    relief = 1.-np.clip(inset,-.24,.42)
    lightness = (1.+.083*wide+.104*soil+.078*grit+.078*fines+.053*broken+
                 .108*tread-.093*chip-.133*hollows-.22*track+.095*bank-.225*marks+.16*lips+
                 fleck-.37*cracks-.42*damp)
    luma = np.clip(lightness*relief,.24,1.74)
    umber = np.clip(.43+.21*wide-.11*soil+.12*grit-.18*tread+.25*chip+.42*damp,0,1)
    color = np.stack((.248-.093*umber,.151-.054*umber,.081-.019*umber),axis=2)
    color *= luma[:,:,None]
    # RGB = surface roughness, pore occlusion and stony soil contribution.
    rough = np.clip(.865-.102*tread+.052*chip-.047*track-.191*damp-.045*mineral,.48,.96)
    occlusion = np.clip(.98-.31*marks-.29*cracks-.08*track-.12*chip-np.maximum(0.,inset),.32,1.)
    masks = np.stack((rough,occlusion,np.clip(chip+.42*mineral,0,1)),axis=2)
    if finish is not None:
        finish(z,color,masks,slopes)
    output.mkdir(exist_ok=True,parents=True)
    for key,values in [('Color',np.where(color<=.0031308,12.92*color,1.055*color**(1./2.4)-.055)),
                       ('Rough',masks),('Normal',.5+.5*slopes)]:
        assert np.isfinite(values).all()
        pixels = np.uint8(np.clip(values*255+.5,0,255))
        assert cv2.imwrite(str(output/('Lane'+key+'.png')),pixels[:,:,::-1],[cv2.IMWRITE_PNG_COMPRESSION,3])
        print(key,'mean',pixels.mean((0,1)).round(2),'std',pixels.std((0,1)).round(2),flush=True)


if __name__=='__main__':
    build()
