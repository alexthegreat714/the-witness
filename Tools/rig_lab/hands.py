"""Local linear blend skinning of the two MPFB game hands before UE mesh baking."""
from functools import lru_cache
from pathlib import Path
from math import sin, cos
import json

import numpy as np

SOURCE = Path(__file__).resolve().parents[2]/'ArtSource'
DIGITS = ('index','middle','ring','pinky','thumb')


@lru_cache(None)
def _resources():
    rig = json.loads((SOURCE/'RigLab/rig.game_engine.json').read_text())
    weights = json.loads((SOURCE/'RigLab/weights.game_engine.json').read_text())['weights']
    # The MPFB CUBE strategy follows the authored anatomical landmarks in the
    # base mesh. Resolve those vertices in the caller's local wrist frame.
    cubes = {}
    cube = None
    for line in (SOURCE/'Market/human.obj').read_text().splitlines():
        if line.startswith('g '):
            cube = cubes.setdefault(line[2:],set()) if '-finger-' in line else None
        elif cube is not None and line.startswith('f '):
            cube.update(int(x.split('/')[0])-1 for x in line.split()[1:])
    return rig,weights,cubes


def _bones(sign, pts, ids):
    rig, weights, cubes = _resources()
    suffix = 'l' if sign > 0 else 'r'
    def pivot(record):
        assert record['strategy'] == 'CUBE'
        return pts[sorted(cubes[record['cube_name']])].mean(0)
    for digit in DIGITS:
        joints = []
        for joint in (1,2,3):
            name = f'{digit}_0{joint}_{suffix}'
            group = np.zeros(len(pts))
            for idx, weight in weights[name]:
                group[idx] = weight
            subset = group[ids]
            active = np.flatnonzero(subset)
            assert len(active) > 10, name
            joints.append((pivot(rig[name]['head']),pivot(rig[name]['tail']),active,subset[active,None]))
        yield joints


def _rotate(axis, angle):
    x,y,z=axis/np.linalg.norm(axis)
    skew=np.array([[0.,-z,y],[z,0.,-x],[-y,x,0.]])
    return np.eye(3)+sin(angle)*skew+(1-cos(angle))*(skew@skew)


def pose_fingers(p, sign, work, emph, a, pts, ids, grip_override=None, *, relaxed=0.):
    """Pose the five digits independently, preserving unaffected hand vertices."""
    result = p.copy()
    chains = list(_bones(sign,pts,ids))
    across = chains[0][0][0]-chains[3][0][0]
    wave = a+.24*sign
    for i,joints in enumerate(chains):
        axis = -sign*across
        if grip_override is not None:
            grip = grip_override[i]
        elif work:
            grip = .63+.14*sin(wave-.14*i)
        elif emph:
            grip = .15+.095*sin(wave+.21*i)
        else:
            grip = .25+.053*sin(wave-.25*i)
        if i==4:
            thumb = joints[0][0]
            axis = np.cross(joints[-1][1]-thumb,chains[0][1][0]-thumb)
            bends = (.48,.29,.26)
        else:
            grip *= (.76,.96,1.04,1.11)[i]
            bends = (.68,1.04,.62)
        # Carry each child about its transformed pivot, blending the rigid
        # offsets per vertex. Rest contribution is the residual hand weight.
        rot = np.eye(3)
        offset = np.zeros(3)
        if relaxed and i<4:
            # Close the spread of the reference mesh at the knuckles only.
            # An extended hand opens back out as the speaker gestures.
            rot = _rotate(np.cross([1.,0.,0.],across),relaxed*(-.205,-.032,.077,.169)[i])
            base = joints[0][0]
            offset = base-rot@base
        for (head,_,active,weight), bend in zip(joints,bends):
            delta = _rotate(axis,grip*bend)
            offset += rot@(head-delta@head)
            rot = rot@delta
            v = p[active]
            result[active] += (v@rot.T + offset - v)*weight
    return result
