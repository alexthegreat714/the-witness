"""Compress a unique walkable-area mask into wear, sand relief, and gravel concentration."""
from pathlib import Path
import numpy as np
from PIL import Image
from scipy.ndimage import gaussian_filter,zoom
ROOT=Path(__file__).resolve().parents[1]
dest=ROOT/'ArtSource/Finish'
dest.mkdir(parents=True,exist_ok=True)
def build():
    rng=np.random.default_rng(7244)
    w,h=4096,2048
    y,x=np.ogrid[:h,:w]
    x=np.float32(x)*.75-780.
    y=np.float32(y)*.75-768.
    def noise(size):
        g=rng.normal(size=(h//size,w//size)).astype('f')
        return zoom(g,size,order=3,mode='reflect')
    def s(v):
        a=np.clip(v,0.,1.)
        return a*a*(3.-2.*a)
    macro=noise(256)
    mid=noise(64)
    grain=noise(16)*.45+noise(4)*.32
    # Tracks fork out to the stalls, net bench and boats.
    dist=np.abs(y-32.*np.sin(x*.0075)-14.*np.sin(x*.017))-74.
    for cx,cy,span in [(55,150,175),(442,-190,200),(665,-173,164),(1184,344,240),(1340,-280,175),(1650,206,202)]:
        dist=np.minimum(dist,np.hypot((x-cx)*.76,(y-cy)*.88)-span*.46)
    tread=1.-s((dist+14*mid+24*macro+16*grain+26)/130)
    foot=np.zeros((h,w),'f')
    # Individually oriented, partial sandal impressions on the tracks.
    for line in range(6):
        offset=rng.uniform(-93,93)
        for step in range(34):
            if rng.random()<.36:continue
            px=-410+step*65+rng.uniform(-12,12)
            py=offset+32*np.sin(px*.0075)+(-1)**step*10+rng.uniform(-5,5)
            if abs(py)>123 and rng.random()<.6:continue
            ix=int((px+780)/.75)
            iy=int((py+768)/.75)
            a=.24*np.cos(px*.0075)+rng.uniform(-.21,.21)
            sy,sx=slice(iy-24,iy+24),slice(ix-24,ix+24)
            u,v=x[:,sx]-px,y[sy,:]-py
            fwd=1 if line%2 else -1
            u,v=fwd*(u*np.cos(a)+v*np.sin(a)),v*np.cos(a)-u*np.sin(a)
            shape=np.maximum(1-((u-4)/8.45)**2-(v/4.95)**2,1-((u+6)/6.95)**2-(v/3.92)**2)
            mark=s((shape+grain[sy,sx]*.18)*3.)
            foot[sy,sx]+=rng.uniform(.28,.86)*mark
    tread=s(tread*.76+.13*grain+.21*foot)
    soil=.52+.13*macro+.115*mid+.115*grain-.38*foot+.11*tread
    gravel=s(.49+.25*mid+.13*grain+.3*macro-.34*tread+.48*s((x-1300.)/530.))
    mask=np.stack((tread,soil,gravel),axis=2)
    Image.fromarray(np.uint8(np.clip(mask*255+.5,0,255))).save(dest/'TrailRough.png')
    height=gaussian_filter(soil,.72)
    dy,dx=np.gradient(height)
    n=np.stack((-dx*1.18,dy*1.18,np.ones_like(dx)),axis=2)
    n/=np.linalg.norm(n,axis=2,keepdims=True)
    Image.fromarray(np.uint8((n*.5+.5)*255+.5)).save(dest/'TrailNormal.png')
    print('Footprint, stone and soil masks, mean',mask.mean(axis=(0,1)))
if __name__=='__main__':build()
