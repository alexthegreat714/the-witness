"""CPU bake for a fitted Capernaum road and surveyed stone facades.

Run python -B Tools/lane_rebuild.py, test_lane_rebuild.py, then
python -B Tools/run_shore.py lane_rebuild_install.py. Existing scan credits
and upstream URLs are in ArtSource/sources.json and ArtSource/Market/sources.json.
All coordinates are Unreal centimetres. No project or level edits here.
"""
from pathlib import Path
from math import sin, cos, pi, floor
from random import Random
from hashlib import sha256
import json
import struct

import cv2
import numpy as np
import lane_fragments
import lane_soil as soil
import galilee_model as g
from strand_detail import floor_height
from village_detail import FRONT

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT/'Unreal/Saved/MarketRoad/Rebuild'
ART = ROOT/'ArtSource'
# The first two houses beyond the survey used in village_detail.
HOUSES = FRONT + [
    (-5010,-491.72,588.99,15.42,351.43),
    (-5010,474.86,673.37,15.76,352.12),
]
# Patch boundaries coincide with whole cells of the old triangulated floor.
I0, I1, J0, J1, SUB = 2, 131, 83, 91, 8
DX,DY = 9300./160,10400./174


def scan_patches(color, masks, slopes):
    """Stochastic texture blend baked offline to avoid extra runtime taps.

    Each patch gets a different offset, rotation and scale in one of two
    registered sandy-gravel scans. Preserve the normal direction under
    rotation. The outer kernel falls smoothly to zero before wrapping a
    scan. Window contrast is normalized to protect the original pigment.
    """
    rng = np.random.default_rng(703)
    packed = np.zeros((soil.H,soil.W,5),np.float32)
    step = 94
    d = step + 40
    y,x = np.mgrid[-d:d,-d:d].astype('f')
    feather = soil.smooth((1-(x*x+y*y)/(d*d))*1.38)
    for variant,name in enumerate(('Market/Footpath','Ground')):
        def source(suffix):
            src=cv2.imread(str(ART/(name+suffix+'.jpg')))
            assert src is not None, name+suffix
            return src.astype('f')/255.
        col=source('Color').mean(axis=2)
        n=source('Normal')/0.5-1.
        r=source('Rough').mean(axis=2)
        src=np.stack((col-cv2.GaussianBlur(col,(0,0),26),
                      n[:,:,2],-n[:,:,1],r-r.mean()),axis=2)
        for j in range(0,soil.H+step,step):
            for i in range(0,soil.W+step,step):
                if (i//step+3*(j//step))%5 in ((2,4) if not variant else (0,1,3)):
                    continue
                xx,yy=rng.integers(-18,19,size=2)+(i,j)
                L,T=max(0,xx-d),max(0,yy-d)
                R,B=min(soil.W,xx+d),min(soil.H,yy+d)
                if R<=L or B<=T:continue
                roi=np.s_[T-yy+d:B-yy+d,L-xx+d:R-xx+d]
                a=rng.uniform(-pi,pi)
                u,v=rng.uniform(0,src.shape[1],2)
                ca,sa=cos(a),sin(a)
                scale=rng.uniform(9.,16.)
                values=cv2.remap(src,u.astype('f')+(ca*x[roi]-sa*y[roi])*scale,
                                 v.astype('f')+(sa*x[roi]+ca*y[roi])*scale,
                                 cv2.INTER_LINEAR,borderMode=cv2.BORDER_WRAP)
                nx,ny=values[:,:,1].copy(),values[:,:,2].copy()
                values[:,:,1]=ca*nx+sa*ny
                values[:,:,2]=sa*nx-ca*ny
                weight=feather[roi]
                dest=packed[T:B,L:R]
                dest[:,:,:4]+=values*weight[:,:,None]
                dest[:,:,4]+=weight
    assert packed[:,:,4].min()>.01
    packed[:,:,:4]/=packed[:,:,4:]
    power=.85+.52*masks[:,:,2]
    color*=np.clip(1+packed[:,:,0]*power*1.37,.62,1.46)[:,:,None]
    slopes[:,:,:2]+=packed[:,:,1:3]*power[:,:,None]*.48
    masks[:,:,0]=np.clip(masks[:,:,0]+.21*packed[:,:,3],.34,.99)
    slopes/=np.linalg.norm(slopes,axis=2,keepdims=True)


def bake(output):
    """Split broad physical relief from fine bumps in the same height field."""
    road=None
    def finish(z,color,masks,slopes):
        nonlocal road
        x=np.arange(soil.W,dtype='f')[None,:]+soil.X0+.5
        y=np.arange(soil.H,dtype='f')[:,None]+soil.Y0+.5
        # Leave the original shore, far fields and wall footings untouched.
        reach=soil.smooth((x+6380)/235)*soil.smooth((870-x)/445)
        width=soil.smooth((228-np.abs(y))/142)
        rise=1.08*np.tanh(cv2.GaussianBlur(z,(0,0),4.1)*.78)*reach*width
        dy,dx=np.gradient(rise)
        slopes[:,:,0]+=dx
        slopes[:,:,1]-=dy
        scan_patches(color,masks,slopes)
        road=Road(rise)
    soil.build(output,finish)
    return road


class Road:
    def __init__(self,z):
        x=(np.arange(I0*SUB,I1*SUB+1)/SUB)*DX-6540
        y=(np.arange(J0*SUB,J1*SUB+1)/SUB)*DY-5200
        mx,my=np.meshgrid(x,y)
        delta=cv2.remap(z,(mx-soil.X0-.5).astype('f'),(my-soil.Y0-.5).astype('f'),cv2.INTER_LINEAR)
        assert not np.any(delta[[0,-1],:]) and not np.any(delta[:,[0,-1]])
        self.heights=np.array([floor_height(a,b) for b in y for a in x]).reshape(delta.shape)+delta

    def height(self,x,y):
        a=((x+6540)/DX-I0)*SUB
        b=((y+5200)/DY-J0)*SUB
        if not (0<=a<(I1-I0)*SUB and 0<=b<(J1-J0)*SUB):
            return floor_height(x,y)
        i,j=floor(a),floor(b)
        a-=i
        b-=j
        tile=self.heights[j:j+2,i:i+2]
        return (tile[0,0]*(1-a-b)+tile[0,1]*a+tile[1,0]*b+
                max(0.,a+b-1.)*(tile[0,0]+tile[1,1]-tile[0,1]-tile[1,0]))

    def ground(self):
        """Subdivide only the strip, with stitched transition cells at its edges."""
        vertices, uv, colors, faces = [],[],[],[]
        graph={}
        def point(i,j):
            p=(i,j)
            if p in graph:return graph[p]
            x=-6540+i*DX/SUB
            y=-5200+j*DY/SUB
            # Away from the lane preserve the original Ground, not Strand_Shore.
            z=(float(self.heights[j-J0*SUB,i-I0*SUB]) if
               I0*SUB<=i<=I1*SUB and J0*SUB<=j<=J1*SUB else g.ground(x,y))
            k=len(vertices)
            s=(.86+.092*sin(x*.008+y*.007)+.05*cos(y*.014-x*.02))*(1-min(.72,max(0,(x-1420)*.0012)))
            vertices.append((x,y,z))
            colors.append(g.tint((.97,.84,.65),s))
            uv.append((x/271,y/271))
            graph[p]=k
            return k
        def quad(x,y,sz):
            a,b,c,d=point(x,y),point(x+sz,y),point(x,y+sz),point(x+sz,y+sz)
            faces.extend(((a,c,b),(c,d,b)))
        for j in range(174):
            for i in range(160):
                x,y=i*SUB,j*SUB
                along=I0<=i<I1
                across=J0<=j<J1
                if along and across:
                    for v in range(y,y+SUB):
                        for u in range(x,x+SUB):quad(u,v,1)
                    continue
                flags=(i==I1 and across,j==J0-1 and along,i==I0-1 and across,j==J1 and along)
                if not any(flags):
                    quad(x,y,SUB)
                    continue
                # Complete each unrefined cell as a fan from its opposite
                # corner, retaining the original diagonal and both planes.
                corners=((x,y),(x,y+SUB),(x+SUB,y+SUB),(x+SUB,y))
                edge=flags.index(True)
                a,b=corners[edge],corners[(edge+1)%4]
                ring=[point(a[0]+t*(b[0]-a[0])//SUB,a[1]+t*(b[1]-a[1])//SUB)
                      for t in range(SUB+1)]
                c,d=point(*corners[(edge+2)%4]),point(*corners[(edge+3)%4])
                pivot=c if edge%2 else d
                faces.extend((u,v,pivot) for u,v in zip(ring,ring[1:]))
                faces.append((ring[0],c,d) if pivot==c else (ring[-1],c,d))
        return vertices,uv,colors,faces


def scan_height():
    """Recover band-limited rock relief from the DirectX tangent scan.

    Integrate slopes in Fourier space, discard DC and the long lighting
    gradient. The resulting height is relative, scaled per cut stone in cm.
    """
    n=cv2.imread(str(ART/'RockNormal.jpg'))
    assert n is not None
    n=cv2.resize(n,(512,512),interpolation=cv2.INTER_AREA).astype('f')/127.5-1
    a,b=-n[:,:,2]/np.maximum(.5,n[:,:,0]),n[:,:,1]/np.maximum(.5,n[:,:,0])
    k=2*np.pi*np.fft.fftfreq(512)
    kx,ky=k[None,:],k[:,None]
    h=np.fft.ifft2(-1j*(kx*np.fft.fft2(a)+ky*np.fft.fft2(b))/(.003+kx*kx+ky*ky)).real
    return np.clip((h-h.mean())/h.std(),-2.4,2.4)


def frontage():
    """Eleven independently laid walls. Preserve the existing openings."""
    rng=Random(71391)
    rnd=rng.uniform
    scan=scan_height()
    groups={k:([],[],[],[]) for k in ('StoneCourse','BrokenEaves')}
    def block(kind,mid,y,base,w,h,d,s,light):
        # Face slopes vary across each hand-dressed block. Rounded outer
        # edges darken into the joint and occasional corners are spalled.
        pts,uv,colors,tris=groups[kind]
        start=len(pts)
        nx,nz=max(4,round(w/6.8)),max(3,round(h/6))
        u0,v0=rnd(0,1),rnd(0,1)
        tilt,slip=rnd(-.94,.94),rnd(-1.1,1.1)
        cuts=[rnd(1.5,3.3)+rnd(0,1)**6*4 for i in range(4)]
        tone=rng.choice(((1.,.92,.83),(.97,.97,.91),(.84,.88,.89),(1.,.90,.72)))
        def point(i,j,off=0):
            a,b=i/nx,j/nz
            x,z=(a-.5)*w,(b-.5)*h
            corner=cuts[(i>nx*.5)+2*(j>nz*.5)]
            loss=max(0.,corner-min(i,nx-i)*w/nx-min(j,nz-j)*h/nz)
            x+=(1 if a<.5 else -1)*loss*.51
            z+=(1 if b<.5 else -1)*loss*.52
            u,v=u0+x/160,v0-z/160
            erode=float(scan[int(v*512)%512,int(u*512)%512])
            frac=.5*min(1.,loss*.26)
            cut=1.7+frac+abs(erode)*.31
            retreat=(0.,cut*.28,cut*1.10,d+4.)[off]
            edge=(1.62,.84,.02,.71)[off]
            x*=1.-edge*2./w
            z*=1.-edge*2./h
            depth=d+tilt*(b-.5)+.38*erode-retreat
            pts.append((mid+x+slip*(b-.5),y+s*depth,base+h*.5+z+tilt*(a-.5)))
            # Expand the UV rim continuously from face to back. Even the
            # steep side triangles need well-conditioned tangent vectors.
            uv.append((u0+(x+(a-.5)*.62*retreat)/160,
                       v0-(z+(b-.5)*.62*retreat)/160))
            ao=(1.,1.03,.77,.38)[off]*(.83+.17*b)
            colors.append(g.tint(tone,light*ao*(1.+erode*.034)))
            return len(pts)-1
        def face(a,b,c):tris.append((a,b,c) if s>0 else (a,c,b))
        for j in range(nz+1):
            for i in range(nx+1):
                p=point(i,j)
                if i and j:
                    face(p-nx-2,p-nx-1,p-1)
                    face(p-1,p-nx-1,p)
        edge=([(i,0) for i in range(nx)]+[(nx,j) for j in range(nz)]+
              [(i,nz) for i in range(nx,0,-1)]+[(0,j) for j in range(nz,0,-1)])
        ring=[start+j*(nx+1)+i for i,j in edge]
        for off in (1,2,3):
            outer=[point(i,j,off) for i,j in edge]
            for k in range(len(ring)):
                face(ring[k-1],outer[k-1],outer[k])
                face(ring[k-1],outer[k],ring[k])
            ring=outer
        center=point(nx*.5,nz*.5,3)
        for k in range(len(ring)):face(center,ring[k],ring[k-1])

    for index,(x,y,w,z,h) in enumerate(HOUSES):
        s=1 if y<0 else -1
        left,right=x-w/2,x+w/2
        door=x-w*.17
        window=x+w*.29
        roof=z+h
        # Courses turn the corner inset from the existing roof. No rocks
        # in the doorway or through the bottom rail of the shutter.
        base=z
        while base<z+132:
            height=min(rnd(24,34),z+147-base)
            for l,r in ((left,door-68),(door+68,right)):
                while r-l>16:
                    span=r-l
                    size=span if span<74 else min(rnd(30,62),span-24)
                    depth=rnd(9,15) if base<z+110 else rnd(7.5,11)
                    block('StoneCourse',l+size/2,y,base+.63,size-1.25,height-1.32,
                          depth,s,rnd(.51,.93))
                    l+=size
            base+=height
        for side in (-1,1):
            a=base
            while a<roof-34:
                height=min(rnd(24,38),roof-10-a)
                size=rnd(24,46)
                block('StoneCourse',x+side*(w-size)*.5,y,a+.42,size-.8,
                      height-1.11,rnd(6,12),s,rnd(.64,.98))
                a+=height
        # Blocks above the door and window are visibly supported by the
        # existing lintels. Vary joints and project one keystone in relief.
        for center,width,count,bottom in ((door,154,5,z+231),(window,101,3,z+230)):
            if index%3==2 and center==window: continue
            for j in range(count):
                size=width/count
                block('StoneCourse',center+(j-(count-1)*.5)*size,y,bottom+.7,
                      size-1.,rnd(12,18),rnd(8,13)+(j==count//2)*3,s,rnd(.63,.99))
        # The existing household pass already supplies upper parapets for
        # some roofs. Others have a ragged cap with a low service opening.
        left+=4
        while right-left>18:
            size=(right-left if right-left<78 else min(rnd(32,61),right-left-24))
            mid=left+size*.5
            left+=size
            block('BrokenEaves',mid,y,roof+2,size-1.22,rnd(17,22),rnd(14,18),s,rnd(.62,.98))
            if index not in (1,3,5,7,8) and abs(mid-x-(.27 if index%2 else -.29)*w)>51:
                block('BrokenEaves',mid,y-s*5,roof+20.5,size-1.43,rnd(15,25),rnd(13,18),s,rnd(.55,.92))
    return groups


def write_mesh(output,key,buffers):
    points,uv,colors,tris=buffers
    assert len(points)==len(uv)==len(colors)
    packed=np.column_stack((points,uv,colors)).astype('<f4')
    faces=np.asarray(tris,dtype='<i4')
    assert np.isfinite(packed).all() and 0<=faces.min() and faces.max()<len(points)
    data=struct.pack('<II',len(points),len(tris))+packed.tobytes()+faces.tobytes()
    (output/(key+'.bin')).write_bytes(data)
    print(key,len(points),'points',len(tris),'triangles',flush=True)
    return sha256(data).hexdigest()


def main(output=OUT):
    output.mkdir(parents=True,exist_ok=True)
    road=bake(output)
    files={'LaneGround':write_mesh(output,'LaneGround',road.ground()),
           'Wayside':write_mesh(output,'Wayside',lane_fragments.generate(road.height))}
    for key,group in frontage().items():files[key]=write_mesh(output,key,group)
    for suffix in ('Color','Rough','Normal'):
        p=output/('Lane'+suffix+'.png')
        files[p.name]=sha256(p.read_bytes()).hexdigest()
    (output/'manifest.json').write_text(json.dumps(files,sort_keys=True,indent=2)+'\n')


if __name__=='__main__':main()
