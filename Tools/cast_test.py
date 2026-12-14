"""Check each pose before baking, including hand extents and stable topology."""
import numpy as np
import villagers as cast

for sign in (-1, 1):
    hand, _, _ = cast.handmesh(sign)
    # The single arm surface extends through the elbow and inside the sleeve.
    assert np.max(np.abs(hand[:, 1:])) < 14 and hand[:,0].min() < -40
    axis=cast.unit((.685,-.462,.57*sign))
    assert np.allclose(axis @ cast.align(axis,(1,0,0)),(1,0,0))

for i, (_, _, _, _, role) in enumerate(cast.ROSTER):
    baseline = {}
    motion = set()
    for phase in (0, 1.1, 2.2, 3.3):
        cast.g.groups.clear()
        cast.h.pose(role, i, phase, i*1.71, cast)
        assert len(cast.g.groups) == 6
        for key, (verts, uv, colors, faces) in cast.g.groups.items():
            v = np.asarray(verts)
            tri = np.asarray(faces)
            assert v.shape == (len(uv), 3) and len(uv) == len(colors)
            assert np.isfinite(v).all() and np.isfinite(uv).all() and np.isfinite(colors).all()
            assert tri.min() >= 0 and tri.max() < len(v)
            # The Unreal material reads its motion index from the integer UV offset.
            assert np.all(np.floor((np.asarray(uv)[:,0]+.2)/4.) == 0), (i,key)
            if key.startswith('Hands_'):
                n=len(cast.handmesh(-1)[0])
                assert len(v)==n+len(cast.handmesh(1)[0])
                assert np.linalg.norm(v[:n].mean(0)-v[n:].mean(0)) > 9
                assert np.min(v[:,2])>53 and np.max(v[:,2])<151
            if not phase:
                baseline[key] = v, tri
            else:
                ref, indices = baseline[key]
                assert ref.shape == v.shape and np.array_equal(indices, tri)
                if np.max(np.abs(v-ref)) > .05:
                    motion.add(key)
    assert 'Hands_'+cast.SKINS[i] in motion and 'Face_'+cast.SKINS[i] in motion, (i, motion)
    print(i, role, 'OK')
