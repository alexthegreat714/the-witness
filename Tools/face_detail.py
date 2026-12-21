"""Add curved cheek and lid topology to resident faces and bake the gaze axes.
Keep the base banks intact, use a separate output for the installed meshes.
"""
from pathlib import Path
import pickle
import numpy as np
from portrait_mesh import subdivide
import villagers as v
from resident_likeness import sculpt
from eye_fit import fit

folder=Path(__file__).resolve().parent/'baked'
out=folder/'face_detail.bin'

def seat_collar(i,skin,sculpted):
    # The source cut includes the upper edge of the shoulders. In the two
    # bent work poses it tips up through the tunic if rotated with the skull.
    # Taper and counter-rotate only the neck base, in unpitched coordinates.
    _,_,angle,scale,role=v.ROSTER[i]
    if role not in ('haul','net'):
        return sculpted
    neutral=v.identity(i)[0][v.HEAD[0]]
    base=np.asarray(skin)
    u,_,vt=np.linalg.svd((neutral-neutral.mean(0)).T @ (base-base.mean(0)))
    c,s=np.cos(angle),np.sin(angle)
    flat=np.array([[c,s,0.],[-s,c,0.],[0.,0.,1.]])
    collar=neutral.copy()
    collar[:,:2]*=.60
    w=np.clip((4.-neutral[:,2])/7.,0.,1.)[:,None]
    result=sculpted+w*w*(3.-2.*w)*((collar@flat-neutral@(u@vt))*scale)
    assert np.array_equal(result[w[:,0]==0],sculpted[w[:,0]==0])
    return result

def build():
    slots={}
    bank=pickle.loads((folder/'dialogue_faces.bin').read_bytes())
    for i,(_,_,a,size,_) in enumerate(v.ROSTER):
        base=pickle.loads((folder/f'resident{i}.bin').read_bytes())
        (points,uv,c,faces),anim=base['Face_Iris']
        p=np.asarray(points)
        (skin,_,_,skin_tri),_=bank[f'Resident{i}_{v.SKINS[i]}']
        sculpted=seat_collar(i,skin,sculpt(i,skin))
        surface,topology=subdivide(sculpted,np.asarray(skin_tri))
        local,delta=fit(i,p,faces,surface,topology,size)
        # A separate anatomical axis for each globe, projected into model
        # space. CPD supplies the angles.
        other=np.array([-np.sin(a),np.cos(a),0])
        x=p@other
        mask=x<x.mean()
        assert not np.any(np.ptp(mask.astype(int)[np.asarray(faces)],axis=1))
        assert np.max(np.abs(delta))<2.45
        for t in [.16,-.16]:
            for r in [.11,-.145]:
                turned=np.cross([0.,0.,1.],delta)*t+np.cross(-other,delta)*r
                assert np.linalg.norm(turned,axis=1).max()<.54
                assert np.max(abs((turned*delta).sum(1)))<.00001
        # Store local distances in vertex colours. UV0 is now free of the
        # multi-tile index that rounded small pupil movements away.
        enc=(128+np.rint(delta*50))/255
        assert enc.min()>0 and enc.max()<1 and np.max(abs((enc*255-128)/50-delta))<.0101
        slots['SM_Person%d_Face_Iris'%i]=((points,local.tolist(),enc.tolist(),faces),anim)
        for key in [v.SKINS[i],'Brow']:
            (points,uv,c,faces),anim=bank[f'Resident{i}_{key}']
            q=np.column_stack((points,uv,c,np.array(anim).transpose(1,0,2).reshape(len(points),14)))
            q[:,3]-=4*(i+1)
            assert q[:,3:5].min()>=0 and q[:,3:5].max()<=1
            tri=np.array(faces)
            if key!='Brow':
                q[:,:3]=sculpted
                q,tri=subdivide(q,tri)
                if v.ROSTER[i][-1] in ('haul','net'):
                    original,_=subdivide(sculpt(i,skin),np.asarray(skin_tri))
                    def normals(x):
                        a,b,c=x[tri].transpose(1,0,2)
                        return np.cross(b-a,c-a)
                    assert (np.sum(normals(original)*normals(q[:,:3]),axis=1)>0.).all()
                for jaw in [0.,.56,1.]:
                    pos=q[:,:3]+q[:,14:17]*jaw
                    x,y,z=pos[tri].transpose(1,0,2)
                    assert np.linalg.norm(np.cross(y-x,z-x),axis=1).min()>1.e-10
            assert np.isfinite(q).all() and tri.max()<len(q)
            slots[f'SM_Resident{i}_{key}_B']=((q[:,:3].tolist(),q[:,3:5].tolist(),q[:,5:8].tolist(),tri.tolist()),
                q[:,8:].reshape(-1,7,2).transpose(1,0,2).tolist())
    assert len(slots)==21
    out.write_bytes(pickle.dumps(slots,protocol=4))
    print('Checked all 14 eye pivots, 7 speaking faces and 7 brows,',sum(len(d[0][3]) for d in slots.values()),'triangles')
if __name__=='__main__':build()
