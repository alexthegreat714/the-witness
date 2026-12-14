"""Create three deterministic 3D cumulus density fields, packed into an RGB slice atlas.
The ellipsoid scaffold, billows and erosion are generated locally. No external art inputs.
"""
import numpy as np
from scipy.ndimage import zoom, gaussian_filter
from scipy.spatial import cKDTree
from pathlib import Path
from PIL import Image

N=128
OUT=Path(__file__).resolve().parents[1]/'ArtSource'/'Sky'
SEED=7341

def smooth(x):
    t=np.clip(x,0.,1.)
    return t*t*(3.-2.*t)

def build():
    rng=np.random.default_rng(SEED)
    z,y,x=np.mgrid[:N,:N,:N].astype('f')/(N-1)
    def noise(side):
        grid=rng.normal(size=(side,)*3).astype('f')
        return zoom(grid,N/side,order=3,mode='mirror')
    # Two differently sized, irregular updrafts and a gap between their shoulders.
    shapes=[
        [(.32,.48,.27,.24,.26,.16),(.50,.51,.39,.22,.29,.30),
         (.57,.51,.63,.15,.18,.22),(.69,.49,.36,.145,.21,.22),(.785,.53,.20,.13,.16,.11)],
        [(.22,.55,.18,.15,.19,.105),(.39,.50,.28,.19,.28,.205),
         (.43,.53,.45,.136,.16,.18),(.605,.52,.235,.21,.22,.15),(.78,.54,.168,.11,.18,.094)],
        [(.24,.54,.20,.13,.144,.10),(.36,.48,.32,.15,.16,.22),
         (.48,.52,.45,.12,.135,.154),(.56,.50,.39,.19,.14,.11),
         (.66,.51,.26,.17,.239,.20),(.79,.48,.205,.12,.169,.101)]]
    # Cellular erosion. Avoid holding a full XYZ array for the nearest point queries.
    detail=np.zeros_like(x)
    for rate,weight in [(10,.097),(22,.049),(46,.019),(87,.008)]:
        pts=np.indices((rate,)*3,dtype='f').reshape(3,-1).T
        tree=cKDTree((pts+rng.random(pts.shape,dtype='f'))/rate)
        for i in range(0,N,8):
            q=np.stack((x[i:i+8],y[i:i+8],z[i:i+8]),axis=-1)
            d=tree.query(q,workers=3)[0].astype('f')*rate
            detail[i:i+8]+=weight*(.51-d)
    pack=[]
    for bank in shapes:
        a,b,c=[np.clip(v+.025*noise(7)+.010*noise(16)+.004*noise(34),0,1) for v in (x,y,z)]
        sdf=np.full_like(x,-2.)
        def dome(cx,cy,cz,rx,ry,rz):
            # Only evaluate the neighbourhood contributing to the softened union.
            nonlocal sdf
            sl=tuple(slice(max(0,int((v-r-.14)*N)),min(N,int((v+r+.14)*N)+1))
                     for v,r in [(cz,rz),(cy,ry),(cx,rx)])
            d=(1.-np.sqrt(((a[sl]-cx)/rx)**2+((b[sl]-cy)/ry)**2+((c[sl]-cz)/rz)**2))*min(rx,ry,rz)
            old=sdf[sl]
            sdf[sl]=np.maximum(old,d)+np.maximum(.014-np.abs(d-old),0)**2/.056
        for item in bank:
            dome(*item)
            center=np.array(item[:3])
            radius=np.array(item[3:])
            for _ in range(29):
                n=rng.normal(size=3)
                n[2]=max(-.26,n[2])
                n/=np.linalg.norm(n)
                p=center+radius*n*rng.uniform(.74,.99)
                r=radius*rng.uniform(.16,.44,3)
                dome(*p,*r)
        plume=sdf+detail+.008*noise(53)+.003*noise(100)
        # Cap the lower boundary near the condensation level and soften all tile edges.
        curtain=smooth((z-.065+.009*noise(7))/.059)
        for v in (x,y,z):
            curtain*=smooth(np.minimum(v,1.-v)/.066)
        density=smooth((plume+.032)/.108)*curtain
        density=gaussian_filter(density,.48)
        print('fraction, peak',float(np.mean(density>.16)),float(density.max()),flush=True)
        assert .012<np.mean(density>.16)<.27 and density.max()>.92
        pack.append(np.uint8(np.rint(255*density)))
    stack=np.stack(pack,axis=-1)
    atlas=stack.reshape(8,16,N,N,3).transpose(0,2,1,3,4).reshape(8*N,16*N,3)
    OUT.mkdir(exist_ok=True,parents=True)
    Image.fromarray(atlas).save(OUT/'Cumulus.png')
    # Check the mapping used by the shader, also at the final row of slices.
    for j in [0,1,15,16,59,73,126,127]:
        assert np.array_equal(stack[j],atlas[j//16*N:(j//16+1)*N,j%16*N:(j%16+1)*N])
    print('Density atlas ready',atlas.shape,flush=True)

if __name__=='__main__':build()
