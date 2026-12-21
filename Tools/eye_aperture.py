"""Locate each neutral pupil from the visible opening between its lids.

Coordinates are centimetres. The projection looks along the face's bind
forward axis. The skin and eyeball each get a small, independent depth
buffer. Their overlap accounts for both lid shapes and the socket depth.
"""
import numpy as np


def _frame(index, face, market):
    if market:
        # The market head's reference mesh already faces local +X.
        return np.eye(3)
    import villagers
    # Subdivision retains the original vertices first. Recover the head
    # rotation baked into that ordered reference, including yaw and pitch.
    neutral = villagers.identity(index)[0][villagers.HEAD[0]]
    bind = face[:len(neutral)]
    u, _, vt = np.linalg.svd((neutral-neutral.mean(0)).T @ (bind-bind.mean(0)))
    basis = u @ vt
    if np.linalg.det(basis) < .999:
        raise ValueError(f'Invalid face basis for resident {index}')
    return basis


def _depth(vertices, triangles, grid, uv=None):
    """Project all triangles facing either direction, retaining nearest X."""
    out = np.full(grid.shape[:2], -np.inf)
    if uv is not None:
        coord = np.zeros_like(grid)
    projected = vertices.copy()
    projected[:,1:] -= grid[0,0]
    projected[:,1:] /= grid[1,1]-grid[0,0]
    tris = projected[triangles]
    lo = np.maximum(np.ceil(tris[:,:,1:].min(axis=1)).astype(int), 0)
    hi = np.minimum(np.floor(tris[:,:,1:].max(axis=1)).astype(int)+1, out.shape)
    for i in np.flatnonzero((lo<hi).all(axis=1)):
        (x,y,z), (x1,y1,z1), (x2,y2,z2) = tris[i]
        det = (y1-y)*(z2-z)-(z1-z)*(y2-y)
        if abs(det)<1e-12:
            continue
        left,bottom = lo[i]
        right,top = hi[i]
        across,up = np.ogrid[left:right,bottom:top]
        across,up = across-y, up-z
        s = ((z2-z)*across-(y2-y)*up)/det
        t = ((y1-y)*up-(z1-z)*across)/det
        covered = (s>=0.) & (t>=0.) & (s+t<=1.)
        patch = out[left:right,bottom:top]
        depth = x+s*(x1-x)+t*(x2-x)
        if uv is not None:
            closer = covered & (depth>patch)
            if closer.any():
                a,b,c = uv[triangles[i]]
                coord[left:right,bottom:top][closer] = a + s[closer,None]*(b-a) + t[closer,None]*(c-a)
        np.maximum(patch, depth, where=covered, out=patch)
    return out if uv is None else (out,coord)


def aim(i, eye_xyz, eye_tri, face_xyz, face_tri, market=False):
    """Return (targets, basis, signs) for one pair of eyes.

    targets[0] and targets[1] are the -Y and +Y corneal aim points in
    the incoming mesh's bind space. basis has rows forward, right and up.
    signs contains -1 or +1 per eye vertex. For example, offsets relative
    to each intended pupil in face space are
    (eye_xyz - targets[(signs>0).astype(int)]) @ basis.T
    """
    eye = np.asarray(eye_xyz, dtype=float)
    face = np.asarray(face_xyz, dtype=float)
    triangles = np.asarray(eye_tri, dtype=int)
    basis = _frame(i,face,market)
    origin = eye.mean(0)
    p = (eye-origin) @ basis.T
    q = (face-origin) @ basis.T
    signs = np.where(p[:,1]<0., -1, 1)
    if np.ptp(signs[triangles],axis=1).any():
        raise ValueError(f'Unseparated eye geometry for actor {i}')
    # Sampling at 0.2 mm is finer than a pixel in the dialogue camera.
    grid = np.mgrid[-5.5:5.51:.02,-1.8:1.81:.02].transpose(1,2,0)
    cornea = _depth(p,triangles,grid)
    skin = _depth(q,np.asarray(face_tri,dtype=int),grid)
    visible = (cornea>skin) & np.isfinite(skin)
    result = []
    for sign in (-1,1):
        mask = visible & (grid[:,:,0]*sign>0.)
        area = mask.sum()*.02**2
        if not .35 < area < 3.5:
            raise ValueError(f'Unexpected open eye area {area:.3f} cm² for actor {i}, side {sign}')
        center = grid[mask].mean(0)
        # The upper lid covers a little more of the iris at rest.
        center[1] += .04
        # Interpolate X where the optical axis intersects the front surface.
        nearest = mask & (np.sum((grid-center)**2,axis=2) < .06**2)
        if not nearest.any():
            raise ValueError(f'No visible cornea at target for actor {i}, side {sign}')
        fit = np.column_stack((np.ones(nearest.sum()),grid[nearest]-center))
        x = np.linalg.lstsq(fit,cornea[nearest],rcond=None)[0][0]
        result.append(origin + np.array([x,*center]) @ basis)
    return np.array(result), basis, signs


def measure(i, eyes, head, market=False):
    """Rasterize the visible pupil at neutral gaze, measuring offsets in mm.

    Use a finer grid than the bake, and the same island test and pupil core
    as the material after the UVs round to half precision. Unlike reading
    the UV midpoint, this measures pixels in front of the actual lids.
    """
    (points,uv,_,triangles),_ = eyes
    (face,_,_,surface),_ = head
    basis = _frame(i,np.array(face),market)
    origin = np.mean(points,axis=0)
    p = (points-origin) @ basis.T
    q = (face-origin) @ basis.T
    grid = np.mgrid[-5.5:5.51:.0125,-1.8:1.81:.0125].transpose(1,2,0)
    xyz,coord = _depth(p,np.asarray(triangles),grid,np.asarray(uv,dtype=np.float16).astype(float))
    skin = _depth(q,np.asarray(surface),grid)
    visible = (xyz>skin) & np.isfinite(skin)
    coord %= 1.
    center = np.where((coord[:,:,0]>coord[:,:,1])[:,:,None],[.706,.297],[.292,.711])
    dark = np.sum((coord-center)**2,axis=2) < .041**2
    offsets = []
    for sign in (-1,1):
        mask = visible & (grid[:,:,0]*sign>0.)
        pupil = mask & dark
        if pupil.sum()<250 or pupil.sum()>.35*mask.sum():
            raise ValueError(f'Pupil coverage outside expected range for actor {i}, side {sign}')
        offsets.append(10*(grid[pupil].mean(0)-grid[mask].mean(0)))
    return np.array(offsets)


def main():
    import argparse
    import pickle
    from pathlib import Path
    import market_people
    import villagers
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--measure-only',action='store_true',help='Report the old bank without enforcing alignment.')
    group = parser.add_mutually_exclusive_group()
    group.add_argument('--market',action='store_true')
    group.add_argument('--residents',action='store_true')
    args = parser.parse_args()
    banks = Path(__file__).resolve().parent/'baked'
    failures = []
    count = 0
    print('Neutral pupil offsets from visible aperture centroids, mm (horizontal, vertical)')
    for market in (False,True):
        if (args.market and not market) or (args.residents and market):
            continue
        path = banks/('portraits.bin' if market else 'face_detail.bin')
        with path.open('rb') as f:
            slots = pickle.load(f)
        for i in range(5 if market else 7):
            skin = villagers.SKINS[market_people.STYLES[i] if market else i]
            eye = f'Market{i}_Iris' if market else f'SM_Person{i}_Face_Iris'
            head = f'Market{i}_{skin}' if market else f'SM_Resident{i}_{skin}_B'
            offsets = measure(i,slots[eye],slots[head],market)
            (x1,y1),(x2,y2) = offsets
            label = ('Market' if market else 'Resident')+str(i)
            print(f'{label:11} ({x1:+.2f}, {y1:+.2f}) ({x2:+.2f}, {y2:+.2f})')
            if max(abs(x1),abs(x2),abs(y1-y2))>.3 or max(abs(y1-.4),abs(y2-.4))>.35:
                failures.append(label)
            count += 1
    if failures:
        message = 'Check neutral gaze for ' + ', '.join(failures)
        if args.measure_only:
            print(message)
        else:
            raise SystemExit(message)
    else:
        print(f'PASS {count} faces, {count*2} visible pupil centers, neutral alignment.')


if __name__ == '__main__':
    main()
