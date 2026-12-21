"""Exercise the resident portrait pass on the local dialogue meshes, CPU only."""
from pathlib import Path
import pickle
import numpy as np
import villagers as v
from resident_likeness import sculpt
from portrait_mesh import subdivide


def normals(points, faces):
    a,b,c = points[faces].transpose(1,0,2)
    n = np.cross(b-a,c-a)
    return n / np.linalg.norm(n,axis=1,keepdims=True)


def test_portraits():
    bank = pickle.loads((Path(__file__).parent/'baked/dialogue_faces.bin').read_bytes())
    ids, uv, tri = v.HEAD
    pairs = ids[tri[:,[0,1,1,2,2,0]].reshape(-1,2)]
    edges, counts = np.unique(np.sort(pairs,axis=1),axis=0,return_counts=True)
    border = np.isin(ids,edges[counts==1])
    eye = np.any((v.target('eye-left-closure')+v.target('eye-right-closure'))[ids]!=0,axis=1)
    mouth = (uv[:,1]<.25)|(uv[:,1]>.75)|(ids==520)
    _, first, inv = np.unique(ids,return_index=True,return_inverse=True)
    shapes = []
    for i,skin in enumerate(v.SKINS):
        (points,tex,tint,faces),channels = bank[f'Resident{i}_{skin}']
        assert np.array_equal(faces,tri)
        base = np.array(points)
        result = sculpt(i,base)
        assert np.array_equal(base,points)
        assert np.isfinite(result).all()
        change = result-base
        assert np.allclose(change,change[first][inv],atol=1e-10)
        assert not np.any(change[eye|mouth|border])
        amount = np.linalg.norm(change,axis=1)
        assert .15<amount.max()<.42
        assert np.count_nonzero(amount>.05)>80
        shapes.append(amount)
        offsets = np.asarray(channels).transpose(1,0,2).reshape(len(points),14)
        old, triangles = subdivide(np.column_stack((base,tex,tint,offsets)),tri)
        new, other = subdivide(np.column_stack((result,tex,tint,offsets)),tri)
        assert np.array_equal(triangles,other)
        assert np.array_equal(new[:,3:],old[:,3:])
        score = 1.
        for jaw, corner in ((0.,0.), (.4,.45), (.95,-.05), (1.,.75)):
            pose = old[:,14:17]*jaw+old[:,17:20]*corner
            before = normals(old[:,:3]+pose,triangles)
            after = normals(new[:,:3]+pose,triangles)
            cosines = np.sum(before*after,axis=1)
            assert np.all(cosines>0.)
            score = min(score,cosines.min())
        print(f'Resident {i}   peak {10*amount.max():.2f} mm   minimum normal alignment {score:.3f}')
    assert all(np.linalg.norm(a-b)>.5 for i,a in enumerate(shapes) for b in shapes[:i])
    print('PASS   seven resident portraits, fixed lids and oral surfaces, matching seams and four jaw poses')


if __name__=='__main__':
    test_portraits()
