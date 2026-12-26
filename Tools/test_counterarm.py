"""CPU check of the support wrist in the baked resident hands and finished tunic.

Run after villagers.py --wardrobe and people_maps.py --cloth-only.
"""
from pathlib import Path
import pickle

import numpy as np

from villagers import RINGS, ROSTER, SKINS, handmesh, rot


TOOLS = Path(__file__).resolve().parent


def _sample(bank, indices, phase):
    # Reconstruct the same two UV harmonics as the resident vertex shader.
    (points, *_), uv = bank
    coefficients = np.asarray(uv)[:, indices].transpose(1, 0, 2).reshape(-1, 4, 3)
    modes = np.stack((np.sin(phase), np.cos(phase), np.sin(2*phase), np.cos(2*phase)), axis=1)
    return np.asarray(points)[indices] + np.einsum('tf,vfc->tvc', modes, coefficients)


def test_counterarm():
    gestures = {}
    # Include travelling swing and the stronger accents around the regular
    # presentation. The hand settles with a little drift after an offer.
    arc = np.linspace(-.55, 3.1, 74)
    offer = np.flatnonzero((arc > -.01) & (arc < 2.51))
    settled = np.argmin(abs(arc - .10))
    for style, side in ((0, 1), (1, -1), (2, -1), (4, 1), (5, -1)):
        with (TOOLS/'baked'/f'resident{style}.bin').open('rb') as f:
            hands = pickle.load(f)['Hands_' + SKINS[style]]
        with (TOOLS.parent/'ArtSource'/'PeopleFinish'/f'robe{style}.bin').open('rb') as f:
            robe = pickle.load(f)
        _, _, facing, size, _ = ROSTER[style]
        local = np.array([rot(row, facing) for row in np.eye(3)]).T / size
        phase = np.pi - .35 - style*1.71 + arc
        # The wrist plane is x=0 in handspace. Negative side is emitted first.
        indices = np.flatnonzero(abs(handmesh(side)[0][:, 0]) < 1.)
        if side > 0:
            indices += len(handmesh(-1)[0])
        wrist = _sample(hands, indices, phase) @ local
        rings = (_sample(robe, np.arange(RINGS*121), phase) @ local).reshape(len(arc), RINGS, 121, 3)
        rings = rings[:, :, :-1]  # drop the UV seam
        center = rings.mean(axis=2)
        # Broad-phase only. Above and below the wrist, enclose each nearby
        # tunic ring in a circle. Test actual skin vertices, not just the joint.
        radii = np.linalg.norm((rings-center[:, :, None])[..., :2], axis=-1).max(axis=2)
        offset = wrist[:, :, None] - center[:, None]
        gap = np.linalg.norm(offset[..., :2], axis=-1) - radii[:, None]
        near = abs(offset[..., 2]) < 10.
        assert near.any(axis=2).all(), (style, 'missing tunic rings')
        clearance = gap[near].min()
        assert clearance > 0., (style, 'wrist inside tunic envelope', clearance)

        # Subtract belt motion and mirror the support side so leaning, size
        # and handedness cannot masquerade as a different gesture.
        path = (wrist.mean(axis=1)-center[:, 18]) * [1., side, 1.]
        lift = path[offer[-1], 2]-path[settled, 2]
        assert lift > 1.5 and path[settled, 2] < -2., (style, 'weak recovery', lift)
        displacement = path[offer]-path[offer[0]]
        for other, previous in gestures.items():
            rms = np.sqrt(np.mean(np.sum((displacement-previous)**2, axis=1)))
            assert rms > .5, (style, other, 'copied support motion', rms)
        gestures[style] = displacement
        print(f'Style {style}, wrist drop {lift:.1f} cm, tunic clearance {clearance:.1f} cm')


if __name__ == '__main__':
    test_counterarm()
