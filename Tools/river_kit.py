"""What stands at the Jordan's ford: the river's moving surface, the fallen tree below the crossing, the ferryman's raft, and what pilgrims carry.

Run after river_plan.py; adds its pieces to kit.json, and the surface to Unreal/Saved/LakeRegion/river.bin for lake_region_build.py.
"""
import json, math
from pathlib import Path
import numpy as np
import capernaum_kit as K

root = Path(__file__).resolve().parents[1]
WOOD, PALE = np.array(K.WOOD), np.array((.30, .255, .20))


def surface():
    """A sheet along the stream. Its texture place is metres across and metres along; red is how it breaks over the shallows and the banks, green how far it has left the lake."""
    r = json.loads((root/'ArtSource/LakeRegion/river.json').read_text()); p, half, deep = (np.array(r[k]) for k in ('points_game_m', 'half_width_m', 'depth_m')); f = np.array(r['ford'])
    s = np.r_[0, np.cumsum(np.hypot(*np.diff(p, axis=0).T))]; way = np.gradient(p, s, axis=0); way /= np.hypot(*way.T)[:, None]; side = np.stack([-way[:, 1], way[:, 0]], -1)
    n = 17; v = np.linspace(-1, 1, n); wide = (half+1.6)[:, None]*v[None]
    q = p[:, None]+side[:, None]*wide[..., None]; far = np.hypot(q[..., 0]-f[0], q[..., 1]-f[1])
    leaves = np.clip((s-6)/26, 0, 1); shoal = np.exp(-((s-s[np.argmin(np.hypot(*(p-f).T))]-5)/9)**2)[:, None]*(1-.5*abs(v)); edge = np.clip((abs(v)-.72)/.2, 0, 1)*.55
    rough = np.clip(shoal*.95+edge+.10, 0, 1)*leaves[:, None]
    z = np.full(q.shape[:2], 5.); g = np.broadcast_to(leaves[:, None], z.shape)
    corner = np.stack([(q[..., 0]-f[0])*100, (q[..., 1]-f[1])*100, z, 0*z, 0*z, 1+0*z, wide, np.broadcast_to(s[:, None], z.shape), rough, g, 0*z, 1+0*z], -1).reshape(-1, 12).astype('<f4')
    i = np.arange(len(p)*n).reshape(len(p), n); a, b, c, d = i[:-1, :-1], i[:-1, 1:], i[1:, :-1], i[1:, 1:]
    t = np.concatenate([np.stack([a, b, d], -1).reshape(-1, 3), np.stack([a, d, c], -1).reshape(-1, 3)]); P = corner[:, :3]
    up = np.cross(P[t[:, 1]]-P[t[:, 0]], P[t[:, 2]]-P[t[:, 0]])[:, 2]; t = np.where(up[:, None] > 0, t[:, [0, 2, 1]], t)      # the engine lists corners the other way round
    t = np.c_[t, 0*t[:, :1]].astype('<i4')
    (root/'Unreal/Saved/LakeRegion/river.bin').write_bytes(np.array([len(corner), len(t)], '<i4').tobytes()+corner.tobytes()+t.tobytes())
    print('CHECK river surface', len(t), 'triangles')


def tree():
    """A willow the flood brought down: its roots on the bank at 0, its trunk out along +X over the water and its boughs in the stream."""
    m, r = K.Mesh(), np.random.default_rng(77)
    m.log((-1.2, 0, .55), (4.2, .25, .42), .34, .25, 'Wood', PALE*.75, 13, 8, .035, 3); m.log((4.2, .25, .42), (8.6, -.2, .16), .25, .11, 'Wood', PALE*.8, 11, 8, .05, 5)
    for k in range(17):
        a, e = r.uniform(0, 2*math.pi), r.uniform(.6, 1.35); m.cord([(-1.2, 0, .55), (-1.5-.25*e, .32*e*math.cos(a), .55+.36*e*math.sin(a)), (-1.9-.3*r.uniform(), .85*e*math.cos(a), .55+.8*e*math.sin(a))], .055*r.uniform(.5, 1.2), 'Wood', PALE*.55, 6)
    for k in range(15):
        x = r.uniform(3.2, 8.2); y0 = np.interp(x, (4.2, 8.6), (.25, -.2)); side = 1 if k % 2 else -1; long = r.uniform(1.1, 2.6); up = r.uniform(-.35, 1.0)
        a = np.array((x, y0, .34)); b = a+np.array((r.uniform(.1, .7), side*long*.55, up*.6)); c = b+np.array((r.uniform(.0, .6), side*long*.5, up*.4-.12)); w = r.uniform(.035, .075)
        m.log(a, b, w, w*.7, 'Wood', PALE*r.uniform(.6, .95), 7, 4, .02, k); m.log(b, c, w*.7, w*.25, 'Wood', PALE*r.uniform(.6, .95), 6, 4, .02, k+50)
        for _ in range(5): q = b+(c-b)*r.uniform(.1, 1.); m.log(q, q+np.array((r.uniform(-.3, .5), side*r.uniform(.1, .6), r.uniform(-.1, .5))), .014, .005, 'Wood', PALE*.7, 5, 3, .01, k)
    m.blocks.append(((-1.3, -.35, .15), (4.2, .5, .85))); m.write('FallenTree')


def raft():
    """The ferryman's raft, drawn up: long along X."""
    m, r = K.Mesh(), np.random.default_rng(12)
    for k in range(11): m.log((-2.6+r.uniform(-.15, .1), -1.25+k*.25, .14), (2.6+r.uniform(-.1, .15), -1.25+k*.25, .14), .125, .115, 'Wood', PALE*r.uniform(.6, .95), 10, 5, .012, k)
    for x in (-1.9, 0, 1.9): m.log((x, -1.4, .30), (x, 1.4, .30), .055, .05, 'Wood', PALE*.6, 8, 4, .01)
    for x in (-1.9, 0, 1.9):
        for k in range(11): m.cord([(x+.07*math.cos(a), -1.25+k*.25, .24+.12*math.sin(a)) for a in np.linspace(0, math.pi, 5)], .012, 'Reed', np.array(K.ROPE)*.7, 5)
    m.log((-2.4, .9, .40), (2.5, .55, .42), .028, .022, 'Wood', PALE, 8, 6, .01)
    m.blocks.append(((-2.6, -1.35, 0), (2.6, 1.35, .3))); m.write('Raft')


def carried():
    m = K.Mesh(); m.log((0, 0, 0), (.02, .01, 1.62), .019, .015, 'Wood', PALE*.75, 8, 9, .007, 9); m.lump((.02, .01, 1.63), (.052, .050, .07), 'Wood', PALE*.7, 3); m.write('Staff')
    m, r = K.Mesh(), np.random.default_rng(4)                                      # a blanket rolled round what he owns, tied, and worn across the back; long along X
    m.lump((0, 0, 0), (.62, .27, .27), 'Cloth', (.36, .27, .19), 6, square=.72, rough=.10, n=18)
    for x in (-.17, .17): m.cord([(x, .142*math.cos(a), .142*math.sin(a)) for a in np.linspace(0, 2*math.pi, 15)], .011, 'Reed', np.array(K.ROPE)*.7, 5)
    m.lump((.16, -.10, -.15), (.15, .13, .19), 'Clay', (.30, .17, .10), 8, square=.9, rough=.03, n=14); m.write('Bundle')


def build():
    surface(); tree(); raft(); carried()


if __name__ == '__main__':
    K.KIT.update(json.loads((K.OUT/'kit.json').read_text())); build()
    (K.OUT/'kit.json').write_text(json.dumps(K.KIT)); print('CHECK pieces', len(K.KIT))
