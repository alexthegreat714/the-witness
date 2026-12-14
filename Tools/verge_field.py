"""Kinneret, cm. Project the planting plan onto both ground surfaces at 4 cm/texel."""
from pathlib import Path
import numpy as np
from scipy.ndimage import gaussian_filter,map_coordinates
from PIL import Image

ROOT=Path(__file__).resolve().parents[1]/'ArtSource'/'Verge'
X0,Y0=-1664,-3072
W,H=1024,1536
PEOPLE=[(447,-281),(626,-166),(50,205),(1336,-195),(1678,105),(1618,277),(1808,-257)]
WALLS=[(-821,-191,-435,-613),(44,642,-461,241),(-863,-149,434,-628),(17,669,478,232)]
OLIVES=[(799,-518),(775,735),(1330,-1290),(-820,-422),(-1160,620)]
def s(x):
    a=np.clip(x,0,1)
    return a*a*(3-2*a)
def build():
    rng=np.random.default_rng(4718)
    i,j=np.mgrid[0:H,0:W].astype('f')
    x,y=X0+4*j,Y0+4*i
    def noise(size):
        knots=rng.normal(size=(int(H*4/size)+5,int(W*4/size)+5)).astype('f')
        return map_coordinates(knots,[4*i/size+2,4*j/size+2],order=3)
    broad,small,grain=noise(157),noise(48),noise(14)
    a=np.abs(y)
    fringe=10*small+6*grain
    # Exposed dirt bends and broadens at the landing. The approaches to both
    # stalls, the net and the doorsteps eat into it on independent curves.
    axis=32*np.sin(.0075*x)+14*np.sin(.017*x)
    shoulder=np.abs(y-axis)-123-18*np.sin(.006*x+.8)-15*np.cos(.013*x+.9)
    density=s((shoulder+fringe)/90)*s((a-106)/41)
    density*=s((a-85-161*s((x-1230)/495)+fringe)/59)
    density*=s((x+1420)/290)*s((2240-x)/192)*s((2940-a)/435)
    # The three younger trees stand in hollows. Grass and herbs spill towards
    # the road in lobes. The distal bank is broken by a dry stone retaining wall.
    def disc(px,py,rx,ry):
        return ((x-px)/rx)**2+((y-py)/ry)**2
    canopy=np.zeros_like(x)
    for px,py in OLIVES:
        canopy=np.maximum(canopy,s(1.18-disc(px,py,314,270)))
        density*=s((disc(px,py,53,53)-.32)*1.1)
    wall=np.zeros_like(x)
    for lo,hi,face,door in WALLS:
        sign=np.sign(face)
        along=np.maximum.reduce([lo-x,x-hi,np.zeros_like(x)])
        across=face*sign-y*sign
        outside=np.hypot(along,np.maximum(0,across))
        wall=np.maximum(wall,s((147-outside)/107))
        density*=s((outside-5)/13)
        density*=1-s((1.34-disc(door,face-sign*48,97,196)+.045*grain)*2.7)
    cut=1140+58*np.sin(.0027*a)
    density*=1-s((a-798)/68)*s((55-np.abs(x-cut))/35)
    # Dry lanes behind the quay. Declining density outside the visible zone.
    density*=1-s((a-680)/140)*s((762-x)/122)
    density*=1-.97*s((a-780)/150)*s((1070-x+fringe)/100)*s((x-821+fringe)/66)
    # The fishermen must be able to haul nets, reach the boat and stand at
    # their baskets. A hard inner radius is followed by a frayed edge.
    def exclude(px,py,rx,ry,soft=.54):
        ix0=max(0,int((px-rx*(1+soft)-X0)/4)-1);ix1=min(W,int((px+rx*(1+soft)-X0)/4)+2)
        iy0=max(0,int((py-ry*(1+soft)-Y0)/4)-1);iy1=min(H,int((py+ry*(1+soft)-Y0)/4)+2)
        sl=np.s_[iy0:iy1,ix0:ix1]
        d=np.hypot((x[sl]-px)/rx,(y[sl]-py)/ry)
        density[sl]*=s((d-1)/soft)
    for px,py in PEOPLE:exclude(px,py,56,56)
    for box in [(54,157,92,72),(442,-193,60,60),(1184,330,85,111),
                (745,239,102,67),(635,227,54,49),(1650,-141,103,80),
                (-215,327,38,40),(512,-311,44,51),(1260,-263,78,62),(1401,293,75,53),
                (1114,-216,107,69),(1190,510,45,182),(-147,345,61,48),(560,-390,87,46),(556,418,91,40)]:
        exclude(*box)
    for px,py,theta,k in [(1840,-516,-.55,.94),(2120,576,.77,1.04),(2360,1525,.27,.90)]:
        u=((x-px)*np.cos(theta)+(y-py)*np.sin(theta))/k
        v=((y-py)*np.cos(theta)-(x-px)*np.sin(theta))/k
        density*=s((np.hypot(u/356,v/108)-.90)/.31)
    # Match the trampling already visible in the packed-earth material.
    tread=np.asarray(Image.open(ROOT.parent/'Finish'/'TrailRough.png'))[:,:,0]
    wear=map_coordinates(tread,[(y+768)/.75,(x+780)/.75],order=1,mode='constant')/255.
    density*=1-.85*s((wear-.18)/.57)
    shore=1900+np.sin(y*.005)*68+43*np.sin(y*.012)
    water=s((x-shore+291+fringe)/164)*s((shore+100-x+fringe)/110)
    reeds=water*s((a-247)/138)*s(.74+.44*broad+.31*small+.12*grain)
    # The herb layer is nearly continuous in sheltered sites. A separate
    # moisture/seed map breaks up tall growth, leaving gravel visible between.
    sheltered=np.maximum(wall,canopy)
    vigour=s(.58+.32*broad+.24*small+.13*grain+.24*sheltered)
    cover=density*(.41+.59*vigour)*s((shore-46-x+fringe)/122)
    reeds*=density
    cover=np.maximum(cover,reeds*.91)
    herb=s(.25+.27*noise(88)+.28*small+.60*sheltered+.18*vigour)
    blooms=s(.19+.52*noise(67)-.24*canopy+.10*grain)
    warm=s(.55+.28*noise(172)+.22*grain-.39*canopy-.43*water)
    # RGB linear: root darkening, living ground cover, dry husks. Filter so
    # transitions remain legible below the moving leaves at low grazing angles.
    pack=np.stack((gaussian_filter(cover,1.3),cover*(1.-warm*.67),cover*warm),axis=-1)
    Image.fromarray(np.uint8(np.clip(pack,0,1)*255+.5)).save(ROOT/'VergeRough.png')
    np.savez_compressed(ROOT/'field.npz',**{k:np.uint8(255*np.clip(v,0,1)+.5)
        for k,v in dict(cover=cover,vigour=vigour,herb=herb,blooms=blooms,warm=warm,reeds=reeds,
                        shelter=sheltered,canopy=canopy).items()})
    print('Square metres with cover above .2',round((cover>.2).sum()*.0016,1),'reeds',round((reeds>.25).sum()*.0016,1))
if __name__=='__main__':
    ROOT.mkdir(exist_ok=True,parents=True)
    build()
