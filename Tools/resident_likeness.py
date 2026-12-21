"""Bind-space portrait corrections for the seven landing residents, in cm.

Apply to the unsplit Resident skin from dialogue_faces before subdivision.
The facial rig, UVs and skinning remain in their original vertex order.
"""
import numpy as np
import villagers as v


# Tip projection, alar width, bridge bend, cheekbone, lower cheek,
# jaw width, chin forward, resting mouth corner, fold, left/right bias.
# Positive lateral numbers describe a change on each side of the face.
PROFILES = (
    (.21, -.08,  .10,  .18, -.17,  .05,  .02, -.085, .115, -.075),
    (-.14, .12, -.05, -.08,  .17, -.28,  .19,  .105, .035,  .046),
    (.17,  .19,  .10,  .28,  .14,  .23, -.12,  .132, .085, -.073),
    (-.15, .18, -.09,  .14,  .24,  .12,  .03,  .060, .065,  .071),
    (.27, -.11,  .13,  .13, -.21, -.08, -.01, -.125, .138,  .051),
    (-.03, .09, -.13, -.14, -.10,  .08,  .01,  .079, .087, -.048),
    (.13, -.15,  .04,  .17,  .11, -.06,  .00, -.047, .061,  .078),
)


def _ease(t):
    t = np.clip(t, 0., 1.)
    return t*t*(3.-2.*t)


def _offset(i, face):
    tip, flare, bridge, cheek, hollow, jaw, chin, corner, fold, bias = PROFILES[i]
    ids, uv, _ = v.HEAD
    x, y, z = face[ids].T
    side = np.tanh(y*1.4)
    w = np.abs(y)
    height = z-face[520,2]  # mouth seam landmark
    nose = x - .12*w - .7*np.abs(height-3.)
    tip_height = z[np.argmax(nose)]
    front = _ease((x-3.)/4.5)
    # Keep eyelids, eye sockets and temples completely fixed. Feather out
    # above the cheekbones and mask both sides of the oral cavity UV split.
    tissue = front*_ease((14.9-z)/1.15)*_ease((z-2.)/2.1)
    cavity_ids = ids[(uv[:,1]>.75) | (uv[:,1]<.25)]
    tissue[np.isin(ids,cavity_ids)] = 0.
    tissue *= _ease((np.hypot(height*.92,w*.55)-1.1)/.66)
    # Leave the highly compressed mouth corner fixed through simultaneous
    # jaw-opening and smile extremes, blending into the soft cheek above.
    tissue *= _ease((np.hypot(height,w*.34)-1.29)/.88)
    # The beard cards are rooted in the existing cheek and jaw surface.
    if i not in (1,2):
        tissue *= _ease((z-6.1-.095*w*w)/1.3)
        tissue *= 1.-_ease((11.1-z)/1.15)*_ease((4.35-w)/.82)

    def patch(lateral, up, width, tall):
        return np.exp(-((w-lateral)/width)**2-((height-up)/tall)**2)

    tip_shape = patch(0.,tip_height-face[520,2],1.09,1.13)*_ease((x-10.)/1.1)
    cheek_shape = patch(4.42,3.25,1.97,1.76)
    side_shape = patch(4.35,1.,1.91,2.)
    lower = patch(4.55,-1.62,2.25,1.98)
    # The smile line curves out towards the mouth corner from the nostril.
    groove = patch(2.94-.34*height,.94,.49,1.51)
    pull = patch(3.68,.72,1.21,1.18)
    dx = tip*tip_shape + bridge*patch(0.,4.27,.79,1.18)
    dx += cheek*cheek_shape + hollow*side_shape + chin*patch(0.,-2.96,1.87,1.06)
    dx -= fold*groove*(1.+bias*side*2.)
    dy = side*(flare*patch(1.47,2.6,.85,.84)+.58*cheek*cheek_shape+jaw*lower)
    dy += bias*(tip_shape+.58*side_shape)
    dz = (corner+side*bias)*pull + bias*side*.74*cheek_shape
    return np.column_stack((dx,dy,dz))*tissue[:,None]


def sculpt(i, points):
    """Return a new array, aligning portrait offsets with the baked head tilt."""
    face = v.identity(i)[0]
    neutral = face[v.HEAD[0]]
    p = np.asarray(points, dtype=float)
    if p.shape != neutral.shape:
        raise ValueError('Expected an original resident skin section')
    u, _, vt = np.linalg.svd((neutral-neutral.mean(0)).T @ (p-p.mean(0)))
    rotation = u @ vt
    size = v.ROSTER[i][3]
    err = (neutral-neutral.mean(0)) @ rotation*size - (p-p.mean(0))
    if np.linalg.det(rotation)<.999 or np.linalg.norm(err,axis=1).max()>.4:
        raise ValueError('Head landmarks do not match the selected resident')
    return p + _offset(i,face) @ rotation*size
