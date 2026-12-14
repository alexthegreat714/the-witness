"""Bake eroded ranges, low scrub and agricultural mosaics for the distant shoreline.
Desktop Python with numpy, scipy and Pillow. No editor, external art or GPU required.
"""
from pathlib import Path
import numpy as np
from scipy.ndimage import gaussian_filter,map_coordinates
from PIL import Image

ROOT=Path(__file__).resolve().parents[1]/'ArtSource/Ridge'
NAMES=['Terraces','Gorges','Bashan']
W,H=4096,256

def smooth(t):
    x=np.clip(t,0,1)
    return x*x*(3-2*x)

def mix(a,b,t):
    return np.array(a,dtype='f')+(np.array(b,dtype='f')-a)*t[...,None]

def generate(i):
    rng=np.random.default_rng(295+i*331)
    v,u=np.mgrid[0:H,0:W].astype('f')
    v/=H-1
    u/=W
    a=np.pi*((2*u-1)*.48+.52*(2*u-1)**3)
    rad=(38500,71800,125000)[i]
    def noise(t,p,n,m):
        tab=rng.normal(size=(m,n)).astype('f')
        return map_coordinates(tab,[p*m,t*n],order=3,mode='grid-wrap')
    t=a/(2*np.pi)
    def profile(n):
        return noise(t[:1],0*t[:1],n,2)
    # Angular and radial coordinates. Only the former may wrap around the horizon.
    shelf=.026*profile(10)+.017*profile(29)+.006*profile(74)
    radius=.805+.64*v+shelf+.016*profile(5)
    x,y=radius*np.cos(a),radius*np.sin(a)
    # Use Cartesian noise in world space to prevent radial streaks.
    def land(n,xx=x,yy=y):
        return noise(xx*.17,yy*.17,n*6,n*6)
    # A broken plateau with tributaries meandering down to alluvial flats.
    step=land(4)
    warpX=x+.036*step+.009*land(18)
    warpY=y+.028*land(6)+.006*land(28)
    def rock(n):return land(n,warpX,warpY)
    bulk=rock(3)*.58+rock(7)*.29+rock(14)*.12
    grain=rock(21)*.48+rock(41)*.28+rock(74)*.15+rock(128)*.076
    # Variable-width arroyos converge toward the water.
    runoff=np.abs(rock(5)+.29*rock(12)+.103*rock(27))
    side=np.abs(rock(16)+.16*rock(35))
    valley=np.exp(-runoff*2.8)*.76+np.exp(-side*4)*.24
    main=.82-.28*np.cos(a*5.3)*np.exp(-a*a*1.95)*[.6,-.3,1][i]
    height=(.048,.098,.165)[i]*np.clip(main+.164*bulk+.101*grain,.34,1.43)
    climb=v+.062*land(3)+.017*land(9)
    shape=smooth((climb-.008)/(.54 if i<2 else .44))*(1.-smooth((climb-.567)/.377))
    shape*=smooth(v/.17)*(1.-smooth((v-.74)/.26))
    z=shape*height*(1.-(.55,.39,.23)[i]*valley)-.007
    if i==0:
        z+=(.010+.0019*land(6)+.00064*land(33))*smooth(v/.105)*(1.-smooth((v-.19)/.34))
    # Eroded beds produce short terraces in stable areas, exposed strata in cuts.
    strike=(z+.002*land(4)+.00035*land(45))*147
    z+=.00055*shape*np.sin(6.283*strike)
    z=gaussian_filter(z,(.89,1.12),mode=('nearest','wrap'))
    dzdv,dzdu=np.gradient(z)
    slope=dzdv/(.64/(H-1))
    sideSlope=(dzdu-slope*np.gradient(radius,axis=1))/np.maximum(.0004,np.gradient(a,axis=1)*radius)
    grade=np.hypot(sideSlope,slope)
    speck=rng.normal(size=z.shape).astype('f')
    # Habitat, soil, rock and grazing fields are driven by slope and runoff.
    heath=land(29)*.31+land(98)*.19+step*.2+grain*.27+speck*.13
    greens=smooth(.24+1.18*valley+heath-.8*grade)
    field=noise(np.floor((warpX+.036*y)*58)/58,np.floor(warpY*56)/56,53,53)
    buff=mix([.074,.056,.025],[.315,.201,.079],smooth(.52+.23*grain-.15*land(6)+.117*field))
    leaf=mix([.019,.029,.016],[.087,.091,.028],smooth(.49+.25*land(23)+.21*grain))
    col=mix(buff,leaf,greens)
    faces=smooth((grade-.31)*1.81+.15*heath)
    ledge=.54+.27*grain+.11*speck+.20*np.sin(6.283*strike)
    col=mix(col,mix([.068,.055,.046],[.322,.24,.166],smooth(ledge)),faces)
    if i==0:
        edge=smooth((.003-z)*355)
        col=mix(col,[.21,.163,.11],edge)
        col=mix(col,leaf,smooth((v-.051)*35)*smooth((.235-v)*17)*smooth(.38+heath))
    # Concave gullies and fine relief occlude ambient light. Shift hue with depth.
    shadow=np.clip(.874+(z-gaussian_filter(z,(4,8),mode=('nearest','wrap')))*64+.102*speck+.105*grain,.42,1.15)
    col*=shadow[...,None]
    col=mix(col,[[.07,.083,.10],[.061,.075,.091],[.06,.079,.105]][i],np.full(z.shape,[.044,.26,.59][i],'f'))
    def save(key,data):
        Image.fromarray(np.uint8(255*np.clip(data,0.,1.)+.5)).save(ROOT/(NAMES[i]+key+'.png'))
    save('Color',np.clip(col,0.,1.)**(1/2.2))
    # Detail normals in the local angular/radial axes, with smooth slopes left to geometry.
    def high(s):
        return s-gaussian_filter(s,(3.,4.),mode=('nearest','wrap'))
    ax=-high(sideSlope)*.72-.11*speck
    ay=high(slope)*.61+.08*land(72)
    normals=np.stack([ax,ay,np.ones_like(ax)],axis=-1)
    normals/=np.sqrt((normals*normals).sum(axis=-1,keepdims=True))
    save('Normal',normals*.5+.5)
    # Match the linear RGB texture-sample type in the Unreal material graph.
    rough=.925-.15*faces-.041*greens+.03*speck
    save('Rough',np.repeat(rough[...,None],3,axis=2))
    mesh=np.stack((x,y,z,greens*(1-faces)),axis=-1)[::5,::2,:]
    mesh=np.concatenate((mesh,mesh[:,:1]),axis=1)
    mesh[...,:3]*=rad
    mesh.astype('<f4').tofile(ROOT/(NAMES[i]+'.bin'))
    assert mesh.shape==(52,2049,4) and np.isfinite(mesh).all()
    assert mesh[[0,-1],:,2].max() < -32
    assert np.min(np.diff(np.hypot(mesh[:,:,0],mesh[:,:,1]),axis=0))>10
    horizon=(z/radius).max(axis=0)[W//3:W*2//3]
    print(NAMES[i],'height per radius min/mean/max',horizon.min(),horizon.mean(),horizon.max(),flush=True)

if __name__=='__main__':
    ROOT.mkdir(exist_ok=True,parents=True)
    for i in range(3):generate(i)
