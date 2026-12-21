"""Reproject each pair of irises through the character's actual eyelid openings."""
import numpy as np
from eye_aperture import aim


def fit(index, eyes, faces, skin, skin_faces, scale, *, market=False):
    p = np.asarray(eyes, dtype=float)
    targets, basis, sides = aim(index, p, faces, skin, skin_faces, market=market)
    chart = np.empty((len(p), 2))
    arm = np.empty_like(p)
    for side, center, anchor in zip((-1, 1), targets, ((.706,.297),(.292,.711))):
        chosen = sides == side
        q = p[chosen]
        mean = q.mean(0)
        d = q-mean
        sphere = mean+np.linalg.lstsq(np.column_stack((2*d,np.ones(len(q)))),
                                      (d*d).sum(1), rcond=None)[0][:3]
        arm[chosen] = q-sphere
        # UV distances in the two original atlas islands have different
        # handedness and scale. Project into one orthonormal facial frame.
        delta = (q-center) @ basis[1:].T / (5.55*scale)
        delta[:,1] *= -1.
        # Keep the back of each globe in its own chart, away from the seam.
        length = np.linalg.norm(delta,axis=1,keepdims=True)
        delta *= .267/np.maximum(.267,length)
        chart[chosen] = delta+anchor
    assert np.all((chart[:,0] > chart[:,1]) == (sides<0))
    return chart, arm
