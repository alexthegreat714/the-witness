"""Generate finely sampled facial surfaces from the existing expression bank.
Run in CPython before npc_install. No change to resident meshes or rig indexing.
"""
from pathlib import Path
import pickle
import numpy as np

here=Path(__file__).resolve().parent/'baked'
source=here/'dialogue_faces.bin'
bank=here/'portraits.bin'

def subdivide(points,faces):
    # Split long triangles in skin and interpolated shape space simultaneously.
    # Estimate shared tangent planes across the UV island boundaries so the
    # rest pose remains watertight. Keep thin eyelids & lip seams pinned.
    p=points[:,:3]
    _,v=np.unique(np.round(p,5),axis=0,return_inverse=True)
    v=v.reshape(-1)
    normal=np.zeros((v.max()+1,3))
    a,b,c=p[faces].transpose(1,0,2)
    n=np.cross(b-a,c-a)
    for j in range(3):np.add.at(normal,v[faces[:,j]],n)
    N=normal[v]/np.maximum(np.linalg.norm(normal[v],axis=1,keepdims=True),1e-9)
    edges=faces[:,[0,1,1,2,2,0]].reshape(-1,2)
    e,idx=np.unique(np.sort(edges,axis=1),axis=0,return_inverse=True)
    i,j=e.T
    def tangent(d,n):return n*np.sum(d*n,axis=1,keepdims=True)
    mid=(points[i]+points[j])*.5
    dp=p[j]-p[i]
    delta=(tangent(dp,N[j])-tangent(dp,N[i]))*.125
    roll=np.clip((np.sum(N[i]*N[j],axis=1)-.36)*1.8,0,1)
    mid[:,:3]+=delta*roll[:,None]*.76
    a,b,c=faces.T
    ab,bc,ca=(idx.reshape(-1,3)+len(p)).T
    f=np.vstack([np.stack(t,axis=1) for t in [(a,ab,ca),(ab,b,bc),(ca,bc,c),(ab,bc,ca)]])
    return np.vstack((points,mid)),f

def dentition(points,faces,lip,role):
    # Small, rounded crowns recessed inside the arch. Do not follow lip
    # pursing. The lower incisors instead follow the mandibular displacement.
    size=(.959,.929,1.034,1.016,.995)[role]
    w=(.97,.92,1.06,1.05,1.)[role]
    x0=lip[0]-(.68,.71,.67,.65,.69)[role]
    verts=[];tri=[]
    for lower in (False,True):
        for side in (-1,1):
            edge=.006
            for tooth,width in enumerate((.741,.586,.51) if not lower else (.52,.49,.53)):
                width*=w*size
                root=len(points)+len(verts)
                for j in range(8):
                    lat=(j/7-.5)*np.pi*.982
                    ring=np.cos(lat)**.47
                    z=np.sign(lat)*abs(np.sin(lat))**.62
                    for k in range(16):
                        phi=k*2*np.pi/16
                        a,b=np.cos(phi),np.sin(phi)
                        # The X axis is forward in local head space.
                        y=side*(edge+width*.5)+width*.499*ring*np.sign(b)*abs(b)**.62
                        x=x0-.26*lower-.275*y*y+.147*ring*np.sign(a)*abs(a)**.47
                        dz=(-.765+.367*z if lower else .298+.47*z)+.09*tooth+.012*side
                        q=np.zeros(points.shape[1])
                        q[:3]=(x,y,lip[2]+dz*size)
                        # Reserved oral UVs and the second baked mask provide
                        # attenuation near the gumline without a separate draw.
                        q[3:5]=(.813,.947)
                        q[5:8]=128/255
                        q[8]=1.
                        enamel=(.88-.12*tooth-.24*lower)*(.80+.20*a)*(.83-.17*z)
                        q[9]=enamel
                        if lower:q[14:17]=np.array([-.52,0.,-1.21])*size
                        verts.append(q)
                        if j<7:
                            c=root+j*16+k;d=root+j*16+(k+1)%16
                            tri.extend([(c,c+16,d),(d,c+16,d+16)])
                edge+=width+.008
    return np.vstack((points,verts)),np.vstack((faces,tri))

def build():
    from eye_fit import fit
    import market_people as market
    out={}
    skins={}
    for tag,((verts,uv,tint,tri),a) in pickle.loads(source.read_bytes()).items():
        if not tag.startswith('Market') or tag.endswith(('_Brow','_Skin')):continue
        # Half-precision UVs lose up to 1/64 of the atlas above tile 16.
        # The old tiled identity is unnecessary on the new independent heads.
        uv=np.asarray(uv).copy()
        uv[:,0]-=np.floor(uv[:,0].min())
        assert uv.min()>=0 and uv.max()<=1
        p=np.column_stack((verts,uv,tint,np.asarray(a).transpose(1,0,2).reshape(-1,14)))
        f=np.asarray(tri)
        if not tag.endswith('_Iris'):
            lip=p[520,:3].copy()
            assert abs(lip[1])<.01
            p,f=subdivide(p,f)
            skins[int(tag[6])] = p[:,:3],f
            p,f=dentition(p,f,lip,int(tag[6]))
        else:
            # Restore the slight forward offset so the lids sit at the
            # edge of the cornea even with the denser cheek topology.
            p[:,0]+=.017
            i=int(tag[6])
            p[:,3:5],arm=fit(i,p[:,:3],f,*skins[i],market.SIZES[i],market=True)
            p[:,8:11]=np.cross([0.,0.,1.],arm)
            p[:,11:14]=np.cross([0.,-1.,0.],arm)
        assert p.shape[1]==22 and np.isfinite(p).all() and 0<=f.min()<=f.max()<len(p)
        for jaw in (0.,.48,1.):
            pts=p[:,:3]+jaw*p[:,14:17]
            aa,bb,cc=pts[f].transpose(1,0,2)
            assert np.linalg.norm(np.cross(aa-bb,cc-bb),axis=1).min()>1.e-10
        out[tag]=((p[:,:3].tolist(),p[:,3:5].tolist(),p[:,5:8].tolist(),f.tolist()),
                   p[:,8:].reshape(-1,7,2).transpose(1,0,2).tolist())
    assert len(out)==10
    bank.write_bytes(pickle.dumps(out,protocol=4))
    print('Portrait mesh checks passed',len(out),sum(len(v[0][3]) for v in out.values()))

if __name__=='__main__':build()
