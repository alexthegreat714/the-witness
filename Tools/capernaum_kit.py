"""Model the pieces Capernaum is built from: rubble walls, posts, doors, stairs, and the goods in the yards.

Metres, X along a wall, Y out of its face, Z up. Writes Unreal/Saved/Capernaum/*.bin and kit.json for capernaum_install.py.
"""
import json
import math
import os
from pathlib import Path
import numpy as np
from scipy.spatial import cKDTree

root = Path(__file__).resolve().parents[1]
OUT = root/'Unreal/Saved/Capernaum'
MATS = ['Stone', 'Mud', 'Wood', 'Reed', 'Cloth', 'Clay', 'Lime', 'Earth', 'Leaf', 'Water']
JOINT, DUST = np.array([.165, .118, .073]), np.array([.190, .142, .092])
WOOD, REED, CLAY = (.17, .105, .060), (.30, .225, .115), (.36, .175, .090)
SKIN = dict(l=(.37, .32, .245), m=(.255, .190, .120))
LINEN, WOOL, ROPE = (.42, .37, .28), (.30, .21, .13), (.30, .215, .12)


def smooth(a, b, x):
    t = np.clip((x-a)/(b-a), 0, 1)
    return t*t*(3-2*t)


def noise(p, seed=0):
    """Smooth value noise in two or three dimensions, 0 to 1."""
    p = np.asarray(p, float)
    i = np.floor(p).astype(np.int64)
    f = p-i
    f = f*f*(3-2*f)
    total = 0
    for c in np.ndindex(*(2,)*p.shape[-1]):
        w = np.ones(p.shape[:-1])
        h = np.full(p.shape[:-1], seed*7919+13, np.int64)
        for k, o in enumerate(c):
            w = w*(f[..., k] if o else 1-f[..., k])
            h = (h*31+(i[..., k]+o)*(374761393, 668265263, 1274126177)[k]) & 0x7fffffff
        h = ((h ^ (h >> 13))*1274126177) & 0x7fffffff
        total = total+w*((h ^ (h >> 16)) & 0xffff)/65535.
    return total


class Mesh:
    def __init__(self):
        self.parts, self.blocks = [], []

    def put(self, p, n, t, c, f, mat):
        self.parts.append((p.reshape(-1, 3), n.reshape(-1, 3), t.reshape(-1, 2), np.clip(np.broadcast_to(c, p.shape), 0, 1).reshape(-1, 3), f, MATS.index(mat)))

    def grid(self, p, mat, color, out, uv=None, keep=None, size=1.):
        """A sheet of points. out is the side it faces, or the middle of a closed thing as ('from', point)."""
        r, c = p.shape[:2]
        du = np.gradient(p, axis=1) if c > 1 else np.zeros_like(p)
        dv = np.gradient(p, axis=0)
        n = np.cross(du, dv)
        n /= np.maximum(np.linalg.norm(n, axis=-1, keepdims=True), 1e-12)
        want = (p-np.asarray(out[1]))*(-1 if out[0] == 'to' else 1) if isinstance(out[0], str) else np.asarray(out, float)
        # One side for the whole sheet, so a fold never flips part of it.
        if (n*want).sum(-1).mean() < 0: n = -n
        if uv is None:
            uv = np.stack([np.r_[0, np.cumsum(np.linalg.norm(np.diff(p, axis=1), axis=-1).mean(0))][None].repeat(r, 0),
                           np.r_[0, np.cumsum(np.linalg.norm(np.diff(p, axis=0), axis=-1).mean(1))][:, None].repeat(c, 1)], -1)
        i = np.arange(r*c).reshape(r, c)
        a, b, d, e = i[:-1, :-1], i[:-1, 1:], i[1:, :-1], i[1:, 1:]
        f = np.stack([np.stack([a, b, e], -1), np.stack([a, e, d], -1)], 2)
        if keep is not None: f = f[keep]
        self.put(p, n, uv/size, color, f.reshape(-1, 3), mat)

    def box(self, at, size, mat, color, yaw=0., pitch=0., roll=0., solid=False, rough=0.):
        s = np.array(size, float)/2
        R = turn(yaw, pitch, roll)
        for k in range(3):
            for side in (-1, 1):
                u, v = (k+1) % 3, (k+2) % 3
                q = np.zeros((2, 2, 3))
                q[..., k] = side*s[k]
                q[0, :, v], q[1, :, v] = -s[v], s[v]
                q[:, 0, u], q[:, 1, u] = -s[u], s[u]
                uv = np.stack([q[..., u], q[..., v]], -1)
                if s[v] > s[u]: uv = uv[..., ::-1]
                n = np.zeros(3); n[k] = side
                self.grid(q@R.T+at, mat, np.array(color)*(1+rough*(hash((k, side, round(at[0], 2))) % 7-3)/6), R@n, uv)
        if solid: self.blocks.append((np.array(at)-s, np.array(at)+s))

    def log(self, a, b, r0, r1, mat, color, n=9, rings=3, bend=0., seed=0, caps=True):
        a, b = np.array(a, float), np.array(b, float)
        d = (b-a)/np.linalg.norm(b-a)
        x = np.cross(d, (0, 0, 1) if abs(d[2]) < .9 else (1, 0, 0)); x /= np.linalg.norm(x)
        y = np.cross(d, x)
        t, w = np.linspace(0, 1, rings), np.linspace(0, 2*math.pi, n+1)
        g = np.random.default_rng(seed+int(abs(a[0]*100+b[1]*37))).normal(0, bend, (rings, 2)); g[0] = g[-1] = 0
        rad = r0+(r1-r0)*t
        ring = np.cos(w)[None, :, None]*x+np.sin(w)[None, :, None]*y
        p = a+(b-a)*t[:, None, None]+ring*rad[:, None, None]+(g[:, :1]*x+g[:, 1:]*y)[:, None]
        L = np.linalg.norm(b-a)
        uv = np.stack(np.broadcast_arrays(t[:, None]*L, w[None]*max(r0, .02)), -1)
        self.put(p, np.broadcast_to(ring, p.shape), uv, color, quads(rings, n+1), mat)
        if caps:
            for e, s in ((0, -1), (-1, 1)):
                q = np.stack([np.broadcast_to(p[e].mean(0), p[e].shape), p[e]])
                self.grid(q, mat, np.array(color)*1.25, d*s)

    def lathe(self, at, profile, mat, color, n=20, dark=None, squash=(1, 1), top=None):
        """profile is (radius, height) from the foot, over the lip and down inside."""
        q, w = np.array(profile, float), np.linspace(0, 2*math.pi, n+1)
        p = np.stack([np.outer(q[:, 0], np.cos(w))*squash[0], np.outer(q[:, 0], np.sin(w))*squash[1], np.repeat(q[:, 1:2], n+1, 1)], -1)
        d = np.gradient(q, axis=0)
        side = np.stack([d[:, 1], -d[:, 0]], -1); side /= np.maximum(np.linalg.norm(side, axis=1, keepdims=True), 1e-9)
        normal = np.stack([np.outer(side[:, 0], np.cos(w)), np.outer(side[:, 0], np.sin(w)), np.repeat(side[:, 1:], n+1, 1)], -1)
        c = np.repeat(np.array(color, float)[None], len(q), 0)
        k = int(np.argmax(q[:, 1])) if top is None else top
        c[k+1:] *= .35 if dark is None else dark
        s = np.r_[0, np.cumsum(np.linalg.norm(np.diff(q, axis=0), axis=1))]
        uv = np.stack(np.broadcast_arrays(w[None]*q[:, 0].max(), s[:, None]), -1)
        self.put(p+at, normal, uv, np.repeat(c[:, None], n+1, 1), quads(len(q), n+1), mat)

    def lump(self, at, size, mat, color, seed=0, yaw=0., square=.62, rough=.10, n=10, solid=False, tilt=0.):
        """A field stone: a rounded block with worn, uneven faces."""
        w, v = np.linspace(0, 2*math.pi, n+1), np.linspace(-math.pi/2, math.pi/2, n//2+2)
        w = w[None].repeat(len(v), 0); v = v[:, None].repeat(n+1, 1)
        f = lambda x: np.sign(x)*abs(x)**square
        q = np.stack([f(np.cos(v))*f(np.cos(w)), f(np.cos(v))*f(np.sin(w)), f(np.sin(v))], -1)
        k = noise(q*1.7+seed*3.7+40, seed)
        q = q*(1-rough+2*rough*k)[..., None]
        p = q*np.array(size)/2@turn(yaw, tilt, tilt*.6).T
        self.grid(p+at, mat, np.array(color)*(.8+.4*k)[..., None], ('from', np.array(at)))
        if solid: self.blocks.append((np.array(at)-np.array(size)*.45, np.array(at)+np.array(size)*.45))

    def cord(self, pts, r, mat='Reed', color=ROPE, n=5):
        pts = np.array(pts, float)
        for a, b in zip(pts, pts[1:]): self.log(a, b, r, r, mat, color, n, 2, caps=False)

    def join(self, other, at=(0, 0, 0), yaw=0., size=1.):
        R = turn(yaw)
        for p, n, t, c, f, m in other.parts: self.parts.append((p*size@R.T+at, n@R.T, t, c, f, m))
        for lo, hi in other.blocks:
            q = np.array([[x, y, z] for x in (lo[0], hi[0]) for y in (lo[1], hi[1]) for z in (lo[2], hi[2])])*size@R.T+at
            self.blocks.append((q.min(0), q.max(0)))
        return self

    def write(self, name):
        used = sorted({m for *_, m in self.parts})
        slot, start = {m: i for i, m in enumerate(used)}, 0
        ps, ns, ts, cs, fs = [], [], [], [], []
        for p, n, t, c, f, m in self.parts:
            # The engine lists corners the other way round from the right-hand rule.
            x = np.cross(p[f[:, 1]]-p[f[:, 0]], p[f[:, 2]]-p[f[:, 0]])
            out = (x*n[f].sum(1)).sum(1) > 0
            f = np.where(out[:, None], f[:, [0, 2, 1]], f)[np.linalg.norm(x, axis=1) > 1e-10]
            ps.append(p); ns.append(n); ts.append(t); cs.append(c)
            fs.append(np.c_[f+start, np.full(len(f), slot[m])]); start += len(p)
        p, f = np.concatenate(ps)*100, np.concatenate(fs).astype('<i4')
        row = np.concatenate([p, np.concatenate(ns), np.concatenate(ts), np.concatenate(cs), np.ones((len(p), 1))], 1).astype('<f4')
        assert np.isfinite(row).all(), name
        part = OUT/f'{name}.{os.getpid()}.part'; part.write_bytes(np.array([len(p), len(f)], '<i4').tobytes()+row.tobytes()+f.tobytes()); part.replace(OUT/f'{name}.bin')
        KIT[name] = dict(materials=[MATS[m] for m in used], blocks=[[(np.array(a)*100).round(1).tolist(), (np.array(b)*100).round(1).tolist()] for a, b in self.blocks],
                         triangles=len(f), low=p.min(0).round(1).tolist(), high=p.max(0).round(1).tolist())


KIT = {}


def quads(r, c):
    i = np.arange(r*c).reshape(r, c)
    a, b, d, e = (x.ravel() for x in (i[:-1, :-1], i[:-1, 1:], i[1:, :-1], i[1:, 1:]))
    return np.concatenate([np.stack([a, b, e], -1), np.stack([a, e, d], -1)])


def turn(yaw, pitch=0., roll=0.):
    y, p, r = (math.radians(v) for v in (yaw, pitch, roll))
    Y = np.array([[math.cos(y), -math.sin(y), 0], [math.sin(y), math.cos(y), 0], [0, 0, 1]])
    P = np.array([[math.cos(p), 0, -math.sin(p)], [0, 1, 0], [math.sin(p), 0, math.cos(p)]])
    R = np.array([[1, 0, 0], [0, math.cos(r), -math.sin(r)], [0, math.sin(r), math.cos(r)]])
    return Y@P@R


# Rubble. Pieces are a metre long and any piece must meet any other, so the stones that cross a joint are the same in all of them.
def seeds(side, variant, tall=4.4, size=(.31, .185)):
    shared, own = np.random.default_rng(100+side), np.random.default_rng(1000*side+variant+7)
    edge, inner, z = [], [], -.05
    while z < tall:
        step = size[1]*shared.uniform(.72, 1.3)
        edge.append((shared.uniform(-.07, .07), z+step/2+shared.uniform(-.02, .02)))
        n = 3 if own.random() < .3 else 2
        for k in range(n):
            inner.append(((k+1)/(n+1)+own.uniform(-.06, .06), z+step/2+own.uniform(-.045, .045)))
        if own.random() < .5: inner.append((own.uniform(.2, .8), z+own.uniform(-.02, .02)))       # a chinking stone
        z += step
    return np.array(edge), np.array(inner)


def cells(x, z, pts, wrap=True, stretch=1.38):
    q = np.concatenate([pts+(k, 0) for k in (-1, 0, 1)]) if wrap else pts
    d, i = cKDTree(q*(1, stretch)).query(np.stack([x, z*stretch], -1), k=2)
    return d[..., 1]-d[..., 0], i[..., 0] % len(pts)


def tone(i, side, kind=0):
    r = np.random.default_rng(55+side+kind)
    grey = r.uniform(.052, .125, 4000)[:, None]*np.array([1.06, 1, .93])
    grey = np.where(r.random((4000, 1)) < .16, grey*(1.35, 1.12, .85), grey)
    return grey[i], r.uniform(-.018, .022, 4000)[i]


def face(x, z, side, variant, skin):
    """How far a wall's face stands out from its middle, and its colour."""
    edge, inner = seeds(side, variant)
    lone, i0 = cells(x, z, edge)
    full, i1 = cells(x, z, np.concatenate([edge, inner]))
    c0, h0 = tone(i0, side); c1, h1 = tone(i1, side)
    k = smooth(0, .07, np.minimum(x, 1-x))
    gap, h, c = lone*(1-k)+full*k, h0*(1-k)+h1*k, c0*(1-k[..., None])+c1*k[..., None]
    ring = np.stack([np.cos(2*math.pi*x)*.16, np.sin(2*math.pi*x)*.16, z], -1)
    fine = noise(ring*(26, 26, 13)+9, side+3)
    stone = smooth(.004, .075, gap)
    depth = .245+stone*(.052+h)+(fine-.5)*.016+.012*np.sin(z*2.1+side)
    color = JOINT*(1-smooth(.01, .04, gap))[..., None]+c*(smooth(.01, .04, gap)*(.78+.5*fine))[..., None]
    if skin != 's':
        n = noise(ring*(2.2, 2.2, 1.1)+variant*k[..., None]*.0+20, side+8)*.6+noise(ring*(9, 9, 4)+20, side+9)*.4
        # Plaster falls away where the rain splashes, and in patches on some lengths but never across a joint.
        q = np.stack([x*2.3+variant*7.7, z*1.15+variant*3.1], -1)
        patchy = noise(q+50, side+8)*.65+noise(q*3.7+50, side+9)*.35
        worn = smooth(.66, .73, patchy*(.55+.45*smooth(.0, .14, np.minimum(x, 1-x)))+smooth(.7, .0, z)*.16-(.0 if variant % 2 else .16))
        flat = .300+(n-.5)*.02+(fine-.5)*.004
        paint = np.array(SKIN[skin])
        paint = paint*(.82+.36*n)[..., None]
        depth, color = np.maximum(depth, flat*(1-worn)+(depth-.004)*worn), paint*(1-worn)[..., None]+color*worn[..., None]
    foot = smooth(.55, .0, z)[..., None]*.55
    return depth, color*(1-foot)+DUST*.72*foot


STEP = .03


def wall(name, high, front, back, variant, hole=None, wide=1., top=True, low=0.):
    """One length of wall. hole is (width, sill, head) in its middle."""
    m = Mesh()
    nx = round(wide/STEP)+1
    xs = np.linspace(0, 1, nx)
    zs = np.linspace(low, high, round((high-low)/STEP)+1)
    if hole:                                       # rows and columns land on the opening's edges
        w, sill, head = hole
        for v in (.5-w/2/wide, .5+w/2/wide): xs[np.argmin(abs(xs-v))] = v
        for v in (sill, head):
            if v > low: zs[np.argmin(abs(zs-v))] = v
    x, z = np.meshgrid(xs, zs)
    keep = None
    if hole:
        mx, mz = (x[:-1, :-1]+x[1:, 1:])/2, (z[:-1, :-1]+z[1:, 1:])/2
        keep = ~((abs(mx-.5) < w/2/wide) & (mz > sill) & (mz < head))
    u = (x-.5)*wide
    skins = {}
    for side, skin, s in ((1, front, 1), (2, back, -1)):
        d, c = face(x*wide % 1. if wide > 1 else x, z-low, side, variant, skin)
        if wide > 1:                               # ends still match the pieces on either side
            e, ce = face(x, z-low, side, variant, skin)
            k = smooth(0, .07, np.minimum(x, 1-x)*wide)
            d, c = e*(1-k)+d*k, ce*(1-k)[..., None]+c*k[..., None]
        skins[s] = d
        lift = noise(np.stack([np.cos(2*math.pi*x)*.5+3, np.sin(2*math.pi*x)*.5+3], -1), 5)*.05-.025 if top else 0
        zz = z+lift*smooth(high-.4, high, z)
        m.grid(np.stack([u, s*d, zz], -1), 'Stone' if skin == 's' else 'Mud', c, (0, s, 0), np.stack([u, z], -1), keep)
    if top:                                        # mud packed over the last course
        t = np.linspace(-1, 1, 13)[:, None]
        a, b = skins[1][-1], skins[-1][-1]
        y = np.where(t > 0, t*a, t*b)
        lift = noise(np.stack([np.cos(2*math.pi*xs)*.5+3, np.sin(2*math.pi*xs)*.5+3], -1), 5)*.05-.025
        zz = high+lift+.045*(1-abs(t)**3)+(noise(np.stack([np.broadcast_to(np.cos(2*math.pi*xs)*1.5+9, y.shape), y*9+20], -1), 6)-.5)*.03*(1-abs(t)**4)
        m.grid(np.stack([np.broadcast_to((xs-.5)*wide, y.shape), y, zz], -1), 'Mud', DUST*.95, (0, 0, 1))
    if hole:
        w, sill, head = hole
        r = np.random.default_rng(variant+int(head*10))
        for s in (-1, 1):                          # dressed stones up each side
            m.box((s*(w/2+.066), 0, (sill+head)/2), (.12, .63, head-sill), 'Mud', JOINT*.7)
            q = sill
            while q < head-.02:
                h = min(r.uniform(.24, .42), head-q)
                if head-q-h < .12: h = head-q
                g = r.uniform(.06, .11)
                m.box((s*(w/2+.055), 0, q+h/2), (.12, .655+r.uniform(-.01, .025), h-.012), 'Stone', np.array([1.05, 1, .93])*g, rough=.1)
                q += h
        if head-sill > 1:                          # a timber over the door, a worn slab under it
            m.log((-w/2-.3, .17, head+.075), (w/2+.3, .17, head+.075), .085, .08, 'Wood', WOOD, 8, 4, .006)
            m.log((-w/2-.3, -.02, head+.075), (w/2+.3, -.02, head+.075), .08, .085, 'Wood', WOOD, 8, 4, .006)
            m.log((-w/2-.3, -.2, head+.075), (w/2+.3, -.2, head+.075), .085, .08, 'Wood', WOOD, 8, 4, .006)
            m.box((0, 0, head+.165), (w+.5, .59, .02), 'Mud', JOINT)
            m.lump((0, .03, .0), (w+.12, .72, .13), 'Stone', (.10, .094, .085), 5, square=.35, rough=.03, n=16)
        else:
            m.box((0, 0, head+.05), (w+.34, .64, .11), 'Stone', (.085, .08, .074))
            m.box((0, 0, sill-.03), (w+.2, .64, .06), 'Stone', (.10, .093, .085))
            for k in (-1, 0, 1): m.log((k*w/4, .12, sill), (k*w/4, .12, head), .014, .014, 'Wood', WOOD, 6, 2)
            m.box((0, -.2, (sill+head)/2), (w, .01, head-sill), 'Mud', (.02, .016, .012))
    H = high-low
    if hole and hole[2]-hole[1] > 1:
        w, sill, head = hole
        for s in (-1, 1): m.blocks.append(((min(s*w/2, s*wide/2), -.3, low), (max(s*w/2, s*wide/2), .3, high)))
        m.blocks.append(((-w/2, -.3, head), (w/2, .3, high)))
    else: m.blocks.append(((-wide/2, -.3, low), (wide/2, .3, high)))
    m.write(name)


def post(name, high, skin, variant, low=0.):
    """A corner, with long and short stones laid across each other."""
    m = Mesh()
    r = np.random.default_rng(variant+40)
    z, course = low, variant
    core = JOINT*.9 if skin == 's' else np.array(SKIN[skin])*.9
    m.box((0, 0, (low+high)/2), (.55, .55, high-low), 'Mud', core)
    while z < high-.03:
        h = min(r.uniform(.17, .30), high-z)
        if high-z-h < .10: h = high-z
        long = course % 2                          # a long stone and a short one, turned about on each course
        for part, (cx, cy, sx, sy) in enumerate(((0, -.15, .62, .31), (-.15, .155, .30, .30), (.155, .155, .30, .30))):
            if long: cx, cy, sx, sy = cy, cx, sy, sx
            g = r.uniform(.05, .12)
            c = np.array([1.06, 1, .93])*g*(1 if r.random() > .2 else np.array([1.35, 1.1, .85])) if skin == 's' else np.array(SKIN[skin])*r.uniform(.9, 1.03)
            foot = max(0., 1-(z-low)/.55)*.5
            m.lump((cx+r.uniform(-.008, .008), cy+r.uniform(-.008, .008), z+h/2), (sx+r.uniform(-.02, .02), sy+r.uniform(-.02, .02), h-.012), 'Stone' if skin == 's' else 'Mud', c*(1-foot)+DUST*.72*foot,
                   variant*50+int(z*20)+part*7, square=.3 if skin == 's' else .1, rough=.05 if skin == 's' else .012, n=16)
        z += h; course += 1
    m.lump((0, 0, high), (.66, .66, .11), 'Mud', DUST*.95, variant, square=.3, rough=.04, n=16)
    m.blocks.append(((-.3, -.3, low), (.3, .3, high)))
    m.write(name)


def ashlar(name, high, variant):
    """The synagogue's own stone: squared basalt blocks, better cut than any house has."""
    m, r = Mesh(), np.random.default_rng(variant)
    z, course = 0., 0
    while z < high-.02:
        h = .42
        x = -.5
        cuts = [-.5, 0., .5] if course % 2 else [-.5, .5]
        for a, b in zip(cuts, cuts[1:]):
            g = r.uniform(.07, .105)
            for s in (-1, 1):
                m.lump(((a+b)/2, s*.2, z+h/2), (b-a-.008, .41+r.uniform(-.006, .012), h-.008), 'Stone', np.array([1.03, 1, .95])*g, variant*9+course*2+s, square=.09, rough=.018, n=24)
        z += h; course += 1
    m.blocks.append(((-.5, -.4, 0), (.5, .4, z)))
    m.write(name)


def door_leaf():
    m, r = Mesh(), np.random.default_rng(3)
    for k in range(5):
        m.box((.095+k*.19, 0, .92), (.183, .045, 1.80+r.uniform(-.015, .015)), 'Wood', np.array(WOOD)*r.uniform(.75, 1.2))
    for z in (.32, 1.0, 1.55): m.box((.475, -.036, z), (.90, .03, .10), 'Wood', np.array(WOOD)*.85)
    for z in (.32, 1.0, 1.55):
        for k in range(5): m.lump((.095+k*.19, .026, z), (.03, .02, .03), 'Stone', (.03, .026, .022), k, n=6)
    m.box((.80, .05, 1.0), (.16, .05, .06), 'Wood', np.array(WOOD)*.7)
    m.blocks.append(((0, -.04, .02), (.95, .04, 1.82)))
    m.write('Door')


def curtain(name, color, stripe, drawn):
    m = Mesh()
    w = .42 if drawn else .98
    u, v = np.meshgrid(np.linspace(0, 1, 60), np.linspace(0, 1, 30))
    folds = (.045 if drawn else .022)*np.sin(u*(34 if drawn else 23)+np.sin(v*3)*.5)*(.5+.5*v)
    gather = .10*np.sin(v*math.pi)*(u-.5)*(1 if drawn else 0)
    p = np.stack([-.49+u*w-gather, folds+.02, 1.86-v*(1.72+.02*np.sin(u*40))], -1)
    c = np.where(((v > .78) & (v < .84) | (v > .88) & (v < .91))[..., None], stripe, color)*(.9+.2*noise(np.stack([u*20, v*20], -1), 4))[..., None]
    for s in (-1, 1): m.grid(p+(0, s*.003, 0), 'Cloth', c, (0, s, 0))
    m.log((-.6, .02, 1.87), (.6, .02, 1.87), .016, .015, 'Wood', WOOD, 6)
    m.write(name)


JARS = dict(Jar=[(.001, 0), (.075, .0), (.09, .03), (.16, .17), (.205, .32), (.20, .43), (.15, .53), (.085, .59), (.075, .66), (.105, .70), (.10, .715), (.06, .69), (.055, .60), (.13, .50), (.001, .44)],
            Amphora=[(.001, 0), (.03, .01), (.05, .06), (.13, .22), (.17, .42), (.175, .56), (.14, .69), (.07, .77), (.055, .93), (.075, .96), (.07, .975), (.04, .95), (.038, .8), (.001, .72)],
            Pithos=[(.001, 0), (.14, 0), (.17, .04), (.28, .3), (.36, .6), (.37, .82), (.30, 1.02), (.21, 1.10), (.20, 1.15), (.26, 1.19), (.25, 1.22), (.17, 1.18), (.17, 1.08), (.29, .9), (.001, .85)],
            Bowl=[(.001, 0), (.05, 0), (.055, .015), (.12, .05), (.155, .095), (.15, .10), (.11, .06), (.001, .025)],
            Cookpot=[(.001, .0), (.08, .015), (.14, .08), (.15, .14), (.12, .20), (.085, .225), (.10, .25), (.09, .255), (.07, .23), (.11, .18), (.001, .12)],
            StoneJar=[(.001, 0), (.15, 0), (.16, .03), (.17, .06), (.21, .30), (.225, .55), (.235, .60), (.22, .62), (.18, .58), (.15, .3), (.001, .2)])


def pottery():
    for k, (name, prof) in enumerate(JARS.items()):
        for v, shade in enumerate((1., .72) if name in ('Jar', 'Pithos') else (1.,)):
            m, stone = Mesh(), name == 'StoneJar'
            q = np.array(prof)
            t = np.linspace(0, len(q)-1, len(q)*3-2)
            q = np.stack([np.interp(t, range(len(q)), q[:, i]) for i in (0, 1)], -1)
            color = (.47, .43, .37) if stone else tuple(np.array(CLAY)*shade*(1 if name != 'Cookpot' else .45))
            m.lathe((0, 0, 0), q, 'Lime' if stone else 'Clay', color, 28)
            if name in ('Jar', 'Amphora', 'Cookpot'):
                top, neck, wide = {'Jar': (.67, .08, .20), 'Amphora': (.90, .055, .165), 'Cookpot': (.24, .09, .14)}[name]
                for s in (-1, 1):
                    a = np.linspace(0, 1, 8)
                    low = top*.62 if name != 'Cookpot' else .12
                    m.cord(np.stack([s*(neck+(wide-neck)*a+.05*np.sin(a*math.pi)), a*0, top+(low-top)*a], -1), .013 if name != 'Cookpot' else .009, 'Clay', color, 7)
            if name == 'Pithos':
                for z in (.35, .78): m.lathe((0, 0, 0), [(np.interp(z, q[:30, 1], q[:30, 0])-.004, z-.02), (np.interp(z, q[:30, 1], q[:30, 0])+.014, z), (np.interp(z, q[:30, 1], q[:30, 0])-.004, z+.02)], 'Clay', color, 28, 1)
                m.blocks.append(((-.3, -.3, 0), (.3, .3, 1.15)))
            m.write(name+('' if v == 0 else 'Dark'))
    m, r = Mesh(), np.random.default_rng(8)
    for k in range(7):                             # a potter's stack, or a week's washing-up
        m.lathe((r.uniform(-.01, .01), r.uniform(-.01, .01), k*.038), JARS['Bowl'], 'Clay', np.array(CLAY)*r.uniform(.75, 1.1), 20)
    m.write('Bowls')


def baskets():
    def weave(m, r0, r1, h, n=22, rows=11):
        w = np.linspace(0, 2*math.pi, 4*n+1)
        t = np.linspace(0, 1, rows*4)[:, None]
        rad = r0+(r1-r0)*t**.8+.007*np.sin(w*n+np.round(t*rows)*math.pi)+.006*np.sin(t*rows*2*math.pi)
        p = np.stack([rad*np.cos(w), rad*np.sin(w), np.broadcast_to(t*h, rad.shape)], -1)
        c = np.array(REED)*(.75+.45*noise(np.stack([w[None]*3+t*0, t*rows+w[None]*0], -1), 2))[..., None]
        m.grid(p, 'Reed', c, ('from', (0, 0, h*.4)))
        m.grid(p*(.95, .95, 1), 'Reed', c*.45, ('to', (0, 0, h*.4)))
        m.cord([(r1*math.cos(a), r1*math.sin(a), h) for a in np.linspace(0, 2*math.pi, 25)], .014, 'Reed', np.array(REED)*.8, 6)
    r = np.random.default_rng(4)
    fills = dict(Fish=lambda m: [fish(m, (r.uniform(-.14, .14), r.uniform(-.14, .14), .235+r.uniform(0, .05)), r.uniform(0, 360), r.uniform(.17, .26)) for _ in range(16)],
                 Bread=lambda m: [m.lump((r.uniform(-.13, .13), r.uniform(-.13, .13), .24+k*.006), (.2, .19, .035), 'Lime', (.47, .31, .16), k, n=12, square=1.) for k in range(9)],
                 Figs=lambda m: [m.lump((a*math.cos(b), a*math.sin(b), .245+.03*(1-a/.2)), (.05, .05, .045), 'Clay', (.11, .05, .07), int(b*90), n=7, square=1.) for a, b in zip(r.uniform(0, .19, 60), r.uniform(0, 6.3, 60))],
                 Olives=lambda m: [m.lump((a*math.cos(b), a*math.sin(b), .245+.03*(1-a/.2)), (.03, .026, .026), 'Clay', (.08, .085, .03), int(b*90), n=6, square=1.) for a, b in zip(r.uniform(0, .2, 110), r.uniform(0, 6.3, 110))],
                 Grain=lambda m: m.lathe((0, 0, 0), [(.21, .235), (.15, .27), (.07, .295), (.001, .30)], 'Earth', (.46, .33, .16), 24, 1, top=9),
                 Empty=lambda m: m.lathe((0, 0, 0), [(.2, .03), (.1, .03), (.001, .03)], 'Reed', (.1, .07, .04), 12, 1, top=9))
    for name, fill in fills.items():
        m = Mesh(); weave(m, .17, .235, .27); fill(m); m.write('Basket'+name)


def fish(m, at, yaw, size):
    t, w = np.linspace(0, 1, 11), np.linspace(0, 2*math.pi, 11)
    r = size*(.17*np.sin(np.clip(t*1.12, 0, 1)*math.pi)**.7*(1-.35*t)+.012)
    p = np.stack([np.broadcast_to(((t-.5)*size)[:, None], (11, 11)), r[:, None]*np.cos(w)*.42, r[:, None]*np.sin(w)], -1)
    c = np.where(np.sin(w)[None, :, None] > .25, (.13, .15, .15), (.43, .43, .40))
    tilt = turn(yaw, 0, 84)
    m.grid(p@tilt.T+at, 'Clay', np.broadcast_to(c, p.shape), ('from', np.array(at)))
    tail = np.array([[[.44, 0, 0], [.6, 0, .11]], [[.44, 0, 0], [.6, 0, -.11]]])*size
    for s in (-1, 1): m.grid(tail@tilt.T+at, 'Clay', (.2, .2, .19), tilt@np.array([0, s, 0]))


def household():
    r = np.random.default_rng(12)
    m = Mesh()                                     # bread oven: a clay beehive set in a stone collar
    m.lathe((0, 0, 0), [(.52, 0), (.54, .12), (.50, .34), (.40, .54), (.27, .66), (.19, .70), (.17, .69), (.24, .60), (.36, .42), (.001, .1)], 'Mud', (.27, .175, .10), 30, .16)
    for k in range(13):
        a = k*2*math.pi/13
        m.lump((.60*math.cos(a), .60*math.sin(a), .07), (.27, .22, .2), 'Stone', (.085, .08, .073), k, math.degrees(a)+90)
    m.box((0, -.535, .17), (.26, .05, .24), 'Stone', (.012, .01, .009))
    for k in range(6): m.log((r.uniform(-.2, .2), -.62-r.uniform(0, .2), .03+k*.012), (r.uniform(-.2, .2), -.95, .03+k*.01), .016, .01, 'Wood', WOOD, 6)
    m.blocks.append(((-.6, -.6, 0), (.6, .6, .7))); m.write('Oven')
    m = Mesh()                                     # hand mill
    m.lathe((0, 0, 0), [(.33, 0), (.34, .10), (.31, .13), (.001, .15)], 'Stone', (.075, .07, .065), 26, 1, top=9)
    m.lathe((0, 0, .14), [(.27, 0), (.28, .09), (.25, .13), (.09, .11), (.06, .06), (.001, .05)], 'Stone', (.09, .085, .078), 26, 1, top=9)
    m.log((.2, 0, .26), (.2, 0, .44), .018, .015, 'Wood', WOOD)
    m.lathe((0, 0, 0), [(.62, .004), (.5, .014), (.3, .012)], 'Reed', REED, 28, 1, top=9)
    m.write('Mill')
    m = Mesh()                                     # mortar and pestle
    m.lathe((0, 0, 0), [(.17, 0), (.19, .05), (.22, .30), (.21, .33), (.17, .31), (.10, .15), (.001, .1)], 'Stone', (.08, .075, .07), 22, .7)
    m.log((.03, 0, .13), (.15, .05, .62), .035, .028, 'Wood', WOOD, 8); m.write('Mortar')
    for name, c, s in (('MatRed', (.27, .085, .05), (.44, .36, .24)), ('MatBlue', (.09, .13, .19), (.42, .36, .26)), ('MatReed', REED, np.array(REED)*.7)):
        m = Mesh()
        u, v = np.meshgrid(np.linspace(0, 1, 40), np.linspace(0, 1, 80))
        p = np.stack([(u-.5)*.85, (v-.5)*1.85, .018+.012*noise(np.stack([u*5, v*9], -1), 3)], -1)
        band = (np.abs((v*9) % 1-.5) < .13) | (np.abs(u-.5) > .44)
        m.grid(p, 'Reed' if name == 'MatReed' else 'Cloth', np.where(band[..., None], s, c), (0, 0, 1))
        if name != 'MatReed':
            m.log((-.36, .78, .09), (.36, .78, .09), .085, .085, 'Cloth', np.array(LINEN)*.8, 12, 5, .008)
        m.write(name)
    m = Mesh()                                     # upright loom, leaning, with its clay weights
    for s in (-1, 1): m.log((s*.7, .05, 0), (s*.7, -.35, 1.75), .035, .028, 'Wood', WOOD, 8)
    m.log((-.85, -.35, 1.72), (.85, -.35, 1.72), .04, .04, 'Wood', WOOD, 8)
    m.log((-.8, -.12, .72), (.8, -.12, .72), .022, .022, 'Wood', WOOD, 8)
    u, v = np.meshgrid(np.linspace(-.55, .55, 30), np.linspace(0, 1, 20))
    m.grid(np.stack([u, -.33+v*.13, 1.70-v*.62], -1), 'Cloth', np.where((np.abs((v*7) % 1-.5) < .14)[..., None], (.32, .09, .05), LINEN), (0, 1, .2))
    for x in np.linspace(-.55, .55, 23):
        m.log((x, -.2, 1.08), (x, -.03, .30), .003, .003, 'Cloth', LINEN, 4, 2, caps=False)
        if round(x*100) % 10 < 5: m.lump((x, -.02, .25), (.07, .05, .10), 'Clay', CLAY, int(x*50), n=8, square=.8)
    m.blocks.append(((-.8, -.4, 0), (.8, .1, 1.75))); m.write('Loom')
    m = Mesh()                                     # firewood
    for k in range(34):
        row = 0 if k < 11 else 1 if k < 21 else 2 if k < 29 else 3
        x = (k-[0, 11, 21, 29][row])*.115-.57+row*.057
        m.log((x, -.32+r.uniform(-.05, .05), .06+row*.10), (x+r.uniform(-.03, .03), .32+r.uniform(-.05, .05), .06+row*.10), .055, .045, 'Wood', np.array(WOOD)*r.uniform(.7, 1.2), 7, 3, .008, k)
    m.blocks.append(((-.6, -.35, 0), (.6, .35, .42))); m.write('Firewood')
    m = Mesh()                                     # ladder
    for s in (-1, 1): m.log((s*.22, .8, 0), (s*.19, 0, 3.1), .034, .028, 'Wood', WOOD, 8, 4, .012)
    for z in np.arange(.3, 3., .31): m.log((-.27, .8-z*.258, z), (.27, .8-z*.258, z), .018, .018, 'Wood', np.array(WOOD)*1.1, 6)
    m.write('Ladder')
    m = Mesh()                                     # stone roller for the roof
    m.log((-.36, 0, .13), (.36, 0, .13), .13, .125, 'Stone', (.105, .098, .09), 18, 3); m.log((-.5, 0, .13), (.5, 0, .13), .02, .02, 'Wood', WOOD)
    m.write('Roller')
    m = Mesh()                                     # stool
    m.box((0, 0, .36), (.38, .30, .045), 'Wood', WOOD)
    for x in (-1, 1):
        for y in (-1, 1): m.log((x*.18, y*.13, 0), (x*.13, y*.09, .35), .02, .024, 'Wood', WOOD, 7)
    m.write('Stool')
    m = Mesh()                                     # low table laid for a meal
    m.box((0, 0, .34), (1.05, .7, .045), 'Wood', WOOD)
    for x in (-1, 1):
        for y in (-1, 1): m.log((x*.44, y*.27, 0), (x*.44, y*.27, .33), .03, .03, 'Wood', WOOD, 8)
    m.lathe((-.2, .05, .363), JARS['Bowl'], 'Clay', CLAY); m.lathe((.18, -.12, .363), JARS['Bowl'], 'Clay', np.array(CLAY)*.8)
    m.lump((.15, .14, .385), (.24, .22, .035), 'Lime', (.47, .31, .16), 3, square=1.); m.lathe((.38, .16, .363), np.array(JARS['Jar'])*.36, 'Clay', CLAY)
    m.blocks.append(((-.52, -.35, 0), (.52, .35, .37))); m.write('Table')
    m = Mesh()                                     # shelf of pots on two pegs
    m.box((0, .17, 0), (1.25, .28, .04), 'Wood', WOOD)
    for s in (-1, 1): m.log((s*.45, 0, -.03), (s*.45, .3, -.03), .022, .02, 'Wood', WOOD)
    for x, k, n in ((-.45, .4, 'Jar'), (-.2, 1, 'Bowl'), (.08, .9, 'Cookpot'), (.36, .45, 'Jar')): m.lathe((x, .17, .02), np.array(JARS[n])*k, 'Clay', np.array(CLAY)*(.7+k*.3))
    m.write('Shelf')
    m = Mesh()                                     # stone trough
    m.lump((0, 0, .2), (1.15, .5, .42), 'Stone', (.09, .085, .078), 4, square=.2, rough=.04, n=24)
    m.box((0, 0, .40), (.86, .28, .04), 'Stone', (.025, .028, .028)); m.blocks.append(((-.57, -.25, 0), (.57, .25, .42))); m.write('Trough')
    m = Mesh()                                     # sacks
    for k, (x, y, z, a) in enumerate(((-.25, 0, .17, 10), (.27, .04, .17, -20), (.02, .02, .43, 80))):
        m.lump((x, y, z), (.5, .36, .34 if k < 2 else .26), 'Cloth', np.array((.34, .26, .16))*(.85+.12*k), k, a, .75, .14, 18)
        m.cord([(x+.24*math.cos(math.radians(a)), y+.24*math.sin(math.radians(a)), z), (x+.31*math.cos(math.radians(a)), y+.31*math.sin(math.radians(a)), z+.05)], .02)
    m.blocks.append(((-.5, -.2, 0), (.5, .2, .5))); m.write('Sacks')
    m = Mesh()                                     # washing on a line
    pts = np.array([(x, 0, 2.02-.13*(1-(x/1.6)**2)) for x in np.linspace(-1.6, 1.6, 21)]); m.cord(pts, .008)
    for s in (-1, 1): m.log((s*1.6, 0, 0), (s*1.62, 0, 2.1), .035, .025, 'Wood', WOOD, 7, 4, .012)
    for x0, w, h, c in ((-1.25, .75, 1.05, LINEN), (-.3, .55, .8, (.13, .19, .26)), (.42, .85, 1.1, (.42, .30, .17))):
        u, v = np.meshgrid(np.linspace(0, 1, 26), np.linspace(0, 1, 20))
        x = x0+u*w
        p = np.stack([x, .03*np.sin(u*13+v*2)*(.3+v), 2.02-.13*(1-(x/1.6)**2)-v*h], -1)
        for s in (-1, 1): m.grid(p+(0, s*.003, 0), 'Cloth', np.where(((v > .84) & (v < .9))[..., None], (.3, .1, .06), c), (0, s, 0))
    m.write('Washing')
    m = Mesh()                                     # flax or figs drying on a cloth on the roof
    u, v = np.meshgrid(np.linspace(-1, 1, 20), np.linspace(-1, 1, 20)); m.grid(np.stack([u*1.0, v*.7, .015+.01*noise(np.stack([u*4+9, v*4+9], -1), 1)], -1), 'Cloth', np.array(LINEN)*.85, (0, 0, 1))
    for _ in range(150): m.lump((r.uniform(-.9, .9), r.uniform(-.6, .6), .035), (.05, .045, .03), 'Clay', np.array((.17, .075, .06))*r.uniform(.7, 1.3), _, n=6, square=1.)
    m.write('DryingFigs')
    m = Mesh()
    for k in range(120):
        x, a = r.uniform(-1, 1), r.uniform(-.12, .12)
        m.log((x, -.42+a, .02+r.uniform(0, .07)), (x+r.uniform(-.1, .1), .42+a, .02+r.uniform(0, .08)), .007, .003, 'Reed', np.array((.36, .30, .13))*r.uniform(.7, 1.2), 4, 2, caps=False)
    m.write('Flax')
    for name, w, d, c in (('AwningReed', 2.8, 2.2, REED), ('AwningRed', 2.8, 2.2, (.36, .10, .06)), ('AwningLinen', 2.8, 2.2, LINEN), ('AwningBlue', 2.8, 2.2, (.10, .16, .24))):
        m = Mesh()                                 # shade on four poles
        for x in (-1, 1):
            for y in (-1, 1): m.log((x*w/2, y*d/2, 0), (x*w/2, y*d/2, 2.3-(y+1)*.09), .04, .03, 'Wood', WOOD, 8, 4, .015, x+3*y)
        for y in (-1, 1): m.log((-w/2-.1, y*d/2, 2.28-(y+1)*.09), (w/2+.1, y*d/2, 2.28-(y+1)*.09), .028, .028, 'Wood', WOOD, 7)
        u, v = np.meshgrid(np.linspace(-1, 1, 50), np.linspace(-1, 1, 36))
        if name == 'AwningReed':
            z = 2.33-(v+1)*.09+.025*np.sin(u*w*45)+.02*noise(np.stack([u*6+9, v*6+9], -1), 1); col = np.array(REED)*(.65+.6*noise(np.stack([u*60+99, v*2+9], -1), 2))[..., None]
        else:
            z = 2.32-(v+1)*.09-.13*(1-u*u)*(1-v*v)+.012*np.sin(u*9+v*4); col = np.where((np.abs((u*4.5) % 1-.5) < .16)[..., None], np.array(LINEN)*(1 if name != 'AwningLinen' else .6), c)
        for s in (-1, 1): m.grid(np.stack([u*(w/2+.15), v*(d/2+.15), z+s*.004], -1), 'Reed' if name == 'AwningReed' else 'Cloth', col*(1 if s > 0 else .7), (0, 0, s))
        if name != 'AwningReed':
            k = np.linspace(0, 1, 9); uu, kk = np.meshgrid(np.linspace(-1, 1, 60), k)
            for s in (-1, 1): m.grid(np.stack([uu*(w/2+.15), np.full_like(uu, d/2+.15)+s*.004+.01*np.sin(uu*30), 2.14-kk*(.16+.05*np.abs(np.sin(uu*14)))], -1), 'Cloth', c, (0, s, 0))
        m.write(name)
    m = Mesh()                                     # animal pen: hurdles and straw
    for a, b in (((-1.3, -1), (1.3, -1)), ((1.3, -1), (1.3, 1)), ((-1.3, 1), (1.3, 1))):
        a, b = np.array(a, float), np.array(b, float); L = np.linalg.norm(b-a)
        for k in range(int(L/.42)+1):
            q = a+(b-a)*min(1, k*.42/L); m.log((*q, 0), (*(q+r.normal(0, .015, 2)), .95), .024, .017, 'Wood', WOOD, 6)
        for z in np.arange(.15, .9, .075):
            t = np.linspace(0, 1, 15); n = np.array([-(b-a)[1], (b-a)[0]])/L
            q = a+(b-a)*t[:, None]+n*(.025*np.sin(t*L*7.5+(round(z*13) % 2)*math.pi))[:, None]
            m.cord(np.c_[q, np.full(15, z)+r.normal(0, .006, 15)], .012, 'Wood', np.array(WOOD)*r.uniform(.8, 1.3), 5)
        lo, hi = np.minimum(a, b)-.05, np.maximum(a, b)+.05; m.blocks.append(((*lo, 0), (*hi, .95)))
    u, v = np.meshgrid(np.linspace(-1.2, 1.2, 40), np.linspace(-.9, .9, 32)); m.grid(np.stack([u, v, .03+.07*noise(np.stack([u*5+20, v*5+20], -1), 4)], -1), 'Earth', (.36, .27, .13), (0, 0, 1))
    m.write('Pen')
    m = Mesh()                                     # oil lamp, unlit
    m.lathe((0, 0, 0), [(.02, 0), (.045, .012), (.05, .028), (.03, .04), (.012, .038), (.001, .03)], 'Clay', CLAY, 16, .5, (1.25, 1)); m.log((.05, 0, .02), (.085, 0, .03), .014, .010, 'Clay', CLAY, 8); m.write('Lamp')


def works():
    r = np.random.default_rng(31)
    m = Mesh()                                     # market stall
    m.box((0, 0, .74), (2.5, 1.05, .05), 'Wood', WOOD, solid=False)
    for x in (-1, 1):
        for y in (-1, 1): m.log((x*1.12, y*.42, 0), (x*1.12, y*.42, .72), .04, .04, 'Wood', WOOD, 8)
    u, v = np.meshgrid(np.linspace(-1, 1, 60), np.linspace(0, 1, 12)); c = np.where((np.abs((u*5) % 1-.5) < .15)[..., None], (.31, .09, .05), LINEN)
    m.grid(np.stack([u*1.27, .535+.012*np.sin(u*40)*v, .77-v*.46], -1), 'Cloth', c, (0, 1, 0)); m.grid(np.stack([u*1.27, -.535+v*1.07, .772+0*u], -1), 'Cloth', LINEN, (0, 0, 1))
    m.blocks.append(((-1.25, -.55, 0), (1.25, .55, .77))); m.write('Stall')
    m = Mesh()                                     # net hung to dry on a rack
    for x in (-1.9, 0, 1.9): m.log((x, 0, 0), (x+.03, 0, 1.75), .045, .035, 'Wood', WOOD, 8, 4, .012); m.blocks.append(((x-.06, -.06, 0), (x+.06, .06, 1.7)))
    m.log((-2.1, 0, 1.72), (2.1, 0, 1.72), .035, .03, 'Wood', WOOD, 8, 5, .015)
    def net(u, v): return np.stack([u*1.95, .16*np.sin(u*7)*v+.05, 1.74-v*(1.28+.12*np.sin(u*9))], -1)
    for k in range(66):
        t = np.linspace(0, 1, 9); u = k/66*2-1
        for s in (-1, 1): m.cord(net(np.clip(u+s*t*.42, -1, 1), t), .0032, 'Cloth', (.24, .19, .12), 3)
    for k in range(16): m.lump(net(np.array(k/7.5-1), np.array(1.))-(0, 0, .02), (.06, .05, .05), 'Stone', (.1, .095, .09), k, n=7)
    m.write('NetRack')
    m = Mesh()                                     # nets in a heap with floats
    u, w = np.meshgrid(np.linspace(0, 1, 14), np.linspace(0, 2*math.pi, 40)); rad = .55*u; m.grid(np.stack([rad*np.cos(w)*1.2, rad*np.sin(w), .26*(1-u**2)*(.6+.7*noise(np.stack([rad*np.cos(w)*6+9, rad*np.sin(w)*6+9], -1), 3))+.01], -1), 'Cloth', np.array((.21, .165, .10))*(.6+.8*noise(np.stack([rad*np.cos(w)*22+90, rad*np.sin(w)*22+90], -1), 4))[..., None], (0, 0, 1))
    for k in range(50):
        a, b = r.uniform(0, 6.3), r.uniform(0, 6.3); q, s = r.uniform(.1, .5), r.uniform(.1, .5)
        t = np.linspace(0, 1, 6); x, y = 1.2*(q*math.cos(a)*(1-t)+s*math.cos(b)*t), q*math.sin(a)*(1-t)+s*math.sin(b)*t
        m.cord(np.stack([x, y, .27*(1-((x/1.2)**2+y*y)/.3).clip(0)+.02+.03*np.sin(t*math.pi)], -1), .006, 'Reed', ROPE, 4)
    for k in range(9): m.lump((r.uniform(-.5, .5), r.uniform(-.4, .4), .2), (.09, .09, .05), 'Wood', np.array(WOOD)*1.3, k, n=8, square=1.)
    m.write('NetHeap')
    m = Mesh()                                     # jetty: a two-metre length of piled stone, water at 0
    for k in range(150):
        x, side = r.uniform(-1.05, 1.05), r.choice((-1, 1)); z = r.uniform(-1.7, .35); y = side*(1.15+(.45-z)*.45+r.uniform(-.12, .05))
        s = r.uniform(.3, .62); m.lump((x, y, z), (s, s*r.uniform(.7, 1), s*r.uniform(.5, .8)), 'Stone', np.array((1.05, 1, .93))*r.uniform(.05, .115)*(.6 if z < .1 else 1), k, r.uniform(0, 180), tilt=r.uniform(-20, 20))
    for i in range(5):
        for j in range(6): m.lump((-.8+i*.41+r.uniform(-.04, .04), -1.05+j*.42+r.uniform(-.04, .04), .44+r.uniform(-.02, .03)), (r.uniform(.40, .5), r.uniform(.38, .5), .26), 'Stone', np.array((1.05, 1, .93))*r.uniform(.075, .13), i*6+j+300, r.uniform(-12, 12), .42, .06)
    m.box((0, 0, -.6), (2.05, 2.2, 1.9), 'Stone', (.03, .028, .026)); m.blocks.append(((-1.02, -1.25, -1.6), (1.02, 1.25, .56))); m.write('Jetty')
    m = Mesh(); m.log((0, 0, -.6), (0, 0, .75), .09, .075, 'Wood', WOOD, 10, 4, .01)
    for z in (.42, .455, .49, .52): m.cord([(.092*math.cos(a), .092*math.sin(a), z+a*.004) for a in np.linspace(0, 6.3, 15)], .015)
    m.blocks.append(((-.09, -.09, -.6), (.09, .09, .75))); m.write('Mooring')
    m = Mesh()                                     # the well: a round curb, worn by ropes, with a roller over it
    for row in range(3):
        for k in range(16):
            a = (k+row*.5)*2*math.pi/16; m.lump((.92*math.cos(a), .92*math.sin(a), .13+row*.23), (.40, .34, .25), 'Stone', np.array((1.04, 1, .94))*r.uniform(.075, .125), k+row*20, math.degrees(a)+90, .3, .05, 14)
    m.lathe((0, 0, 0), [(.78, .7), (.78, -3)], 'Stone', (.035, .032, .03), 32, 1, top=9); m.lathe((0, 0, 0), [(.8, .25), (.001, .25)], 'Lime', (.004, .010, .012), 24, 1, top=9)
    for s in (-1, 1): m.log((s*1.12, 0, 0), (s*1.12, 0, 1.95), .06, .05, 'Wood', WOOD, 9, 4, .01)
    m.log((-1.25, 0, 1.85), (1.25, 0, 1.85), .05, .05, 'Wood', WOOD, 10); m.cord([(.1, 0, 1.8), (.1, .02, 1.1), (.12, .1, .75)], .012)
    m.lathe((.14, .12, .74), [(.10, 0), (.13, .05), (.15, .27), (.14, .28), (.10, .1), (.001, .05)], 'Wood', (.10, .065, .04), 16)
    for k in range(12):
        a = k*2*math.pi/12; m.blocks.append(((.92*math.cos(a)-.24, .92*math.sin(a)-.24, 0), (.92*math.cos(a)+.24, .92*math.sin(a)+.24, .74)))
    m.write('Well')
    m = Mesh()                                     # the shared oven, big enough for a street's bread
    w, v = np.meshgrid(np.linspace(0, 2*math.pi, 60), np.linspace(0, 1, 22)); rad = 1.38*np.cos(v*math.pi/2)**.62; k = noise(np.stack([rad*np.cos(w)*4+9, rad*np.sin(w)*4+9, v*4], -1), 5)
    p = np.stack([rad*np.cos(w), rad*np.sin(w), .32+1.38*np.sin(v*math.pi/2)], -1)+((k-.5)*.07)[..., None]*np.stack([np.cos(w), np.sin(w), 0*w], -1)
    soot = smooth(.9, .2, np.hypot(p[..., 0], p[..., 2]-1.15))*smooth(-.5, -1.1, p[..., 1]); m.grid(p, 'Mud', np.array((.33, .235, .145))*(.8+.4*k)[..., None]*(1-.85*soot)[..., None], ('from', (0, 0, .5)))
    for a in np.arange(0, 360, 14.): m.lump((1.46*math.cos(math.radians(a)), 1.46*math.sin(math.radians(a)), .18), (.42, .34, .4), 'Stone', np.array((1.04, 1, .94))*r.uniform(.07, .12), int(a), a+90, .4)
    m.box((0, -1.36, .68), (.62, .22, .5), 'Stone', (.008, .007, .006))
    for s in (-1, 1): m.lump((s*.42, -1.42, .62), (.24, .34, .72), 'Stone', (.09, .085, .08), 7+s, square=.3)
    m.lump((0, -1.42, 1.06), (1.15, .36, .2), 'Stone', (.09, .085, .08), 3, square=.25); m.lump((0, -1.62, .32), (1.05, .5, .14), 'Stone', (.10, .094, .087), 3, square=.25)
    m.blocks.append(((-1.3, -1.3, 0), (1.3, 1.3, 1.5))); m.write('GreatOven')
    m = Mesh()                                     # cut blocks waiting to be laid
    for x, y, z, a in ((-.55, 0, 0, 3), (.55, .05, 0, -4), (-.5, .62, 0, 0), (.58, .68, 0, 6), (-.1, .3, 1, 88), (.75, .3, 1, 84), (1.75, .2, 0, 35)): m.lump((x, y, .21+z*.42), (1., .5, .41), 'Stone', np.array((1.03, 1, .95))*r.uniform(.07, .11), int(x*9+y*31+z), a, .1, .02, 24)
    m.blocks.append(((-1.05, -.25, 0), (1.1, .95, .84))); m.write('Blocks')
    m = Mesh()
    for k in range(3): m.box((0, .2+k*.45, .2+k*.4-.2*0), (1., .46, .40), 'Stone', np.array((1.03, 1, .95))*(.09+.01*k)); m.blocks.append(((-.5, -.03+k*.45, 0), (.5, 1.33, .4+k*.4)))
    m.box((0, .9, .2), (1, .9, .4), 'Stone', (.09, .085, .08)); m.box((0, 1.1, .6), (1, .46, .4), 'Stone', (.09, .085, .08)); m.write('Bench')
    m = Mesh(); q = [(.34, 0), (.35, .02), (.33, .06), (.29, .1), (.285, .7), (.28, .71), (.001, .71)]; m.lathe((0, 0, 0), q, 'Stone', (.095, .09, .084), 32, 1, top=9); m.blocks.append(((-.3, -.3, 0), (.3, .3, .7))); m.write('Drum')
    m = Mesh()                                     # scaffold
    for x in (-1.5, 0, 1.5):
        for y in (-.5, .5): m.log((x, y, 0), (x, y, 2.9), .05, .04, 'Wood', WOOD, 8, 4, .015)
    for y in (-.5, .5):
        for z in (1.45, 2.6): m.log((-1.8, y, z), (1.8, y, z), .035, .035, 'Wood', WOOD, 7)
    for k in range(4): m.box((0, -.36+k*.24, 1.51), (3.3, .22, .045), 'Wood', np.array(WOOD)*r.uniform(.8, 1.3))
    m.log((-1.5, .55, .1), (0, .55, 2.7), .03, .03, 'Wood', WOOD, 6); m.blocks.append(((-1.65, -.5, 1.45), (1.65, .5, 1.54))); m.write('Scaffold')
    m = Mesh()                                     # olive press: beam, basin and weights
    m.lathe((0, 0, 0), [(.75, 0), (.78, .4), (.74, .46), (.62, .44), (.56, .34), (.001, .33)], 'Stone', (.085, .08, .075), 32, .6)
    for z in range(5): m.lathe((0, 0, .34+z*.07), [(.36, 0), (.38, .035), (.36, .068), (.001, .07)], 'Reed', np.array(REED)*.55, 22, 1, top=9)
    m.log((-1.5, 0, 1.15), (2.7, 0, .95), .11, .08, 'Wood', WOOD, 10, 5, .02); m.box((-1.5, .22, .8), (.18, .16, 1.6), 'Wood', WOOD); m.box((-1.5, -.22, .8), (.18, .16, 1.6), 'Wood', WOOD)
    for x in (2.05, 2.45): m.lump((x, 0, .32), (.36, .4, .46), 'Stone', (.085, .08, .075), int(x*9)); m.cord([(x, 0, .5), (x, 0, .97)], .014)
    m.lump((0, 0, .78), (.6, .3, .16), 'Wood', WOOD, 1, square=.3); m.blocks.append(((-.75, -.75, 0), (.75, .75, .6))); m.write('Press')
    m = Mesh()                                     # potter's kiln
    m.lathe((0, 0, 0), [(1.0, 0), (1.02, .5), (.95, 1.1), (.75, 1.6), (.42, 1.95), (.30, 2.0), (.26, 1.96), (.4, 1.7), (.001, 1.2)], 'Mud', (.30, .175, .095), 36, .12)
    m.box((0, -.98, .28), (.5, .14, .5), 'Stone', (.01, .008, .007)); [m.lump((1.05*math.cos(a), 1.05*math.sin(a), .1), (.4, .3, .28), 'Stone', (.085, .08, .074), int(a*9), math.degrees(a)+90) for a in np.linspace(0, 6.0, 16)]
    m.blocks.append(((-.9, -.9, 0), (.9, .9, 1.9))); m.write('Kiln')
    m = Mesh()                                     # two-wheeled cart
    for k in range(6): m.box((0, -.5+k*.2, .72), (1.9, .19, .045), 'Wood', np.array(WOOD)*r.uniform(.8, 1.2))
    for y in (-.62, .62):
        m.box((0, y*.94, .92), (1.9, .035, .3), 'Wood', WOOD)
        w = np.linspace(0, 2*math.pi, 29); q = np.stack([.52*np.cos(w), np.full_like(w, y*1.18), .52+.52*np.sin(w)], -1); m.cord(q, .045, 'Wood', np.array(WOOD)*.8, 7)
        for a in np.arange(0, 180, 30.): c, s = math.cos(math.radians(a))*.5, math.sin(math.radians(a))*.5; m.log((-c, y*1.18, .52-s), (c, y*1.18, .52+s), .025, .025, 'Wood', WOOD, 6)
        m.log((.9, y*.55, .70), (2.5, y*.45, .45), .035, .03, 'Wood', WOOD, 8)
    m.log((0, -.78, .52), (0, .78, .52), .045, .045, 'Wood', WOOD); m.blocks.append(((-.95, -.7, 0), (.95, .7, 1.05))); m.write('Cart')
    for v in range(3):                             # loose stones and a step
        m = Mesh(); s = (.55, .36, .22)[v]
        for k in range((1, 3, 7)[v]): m.lump((r.uniform(-.3, .3)*(v > 0), r.uniform(-.3, .3)*(v > 0), s*.25), (s*r.uniform(.8, 1.2), s*r.uniform(.7, 1), s*.65), 'Stone', np.array((1.05, 1, .93))*r.uniform(.06, .12), k+v*10, r.uniform(0, 180))
        m.write(f'Stones{v}')
    m = Mesh()
    for x in (-.47, .02, .5): m.lump((x, 0, -.13), (.5, .40, .27), 'Stone', np.array((1.05, 1, .93))*r.uniform(.085, .125), int(x*20)+30, square=.28, rough=.04, n=16)
    m.blocks.append(((-.72, -.2, -.6), (.72, .2, 0))); m.write('Step')
    m = Mesh()                                     # salt pans and split fish on a rack
    for x in (-1.2, 1.2):
        for y in (-.4, .4): m.log((x, y, 0), (x, y, 1.0), .035, .03, 'Wood', WOOD, 7)
    for y in np.linspace(-.42, .42, 8): m.log((-1.35, y, 1.02), (1.35, y, 1.02), .014, .014, 'Wood', WOOD, 6)
    for i in range(13):
        for j in range(4): fish(m, (-1.2+i*.2, -.33+j*.22, 1.06), 90+r.uniform(-12, 12), .24)
    m.blocks.append(((-1.3, -.45, 0), (1.3, .45, 1.05))); m.write('FishRack')


def night():
    """What Mission 1 needs beyond the town: an oar, and the timber the man clings to."""
    m = Mesh()                                     # held at 0, the blade out along x
    m.log((-.85, 0, 0), (1.9, 0, 0), .024, .021, 'Wood', np.array(WOOD)*1.3, 9, 5); m.box((2.2, 0, 0), (.75, .15, .02), 'Wood', np.array(WOOD)*1.25)
    m.write('Oar')
    m, r = Mesh(), np.random.default_rng(31)
    for k in range(7):
        y, w = (k-3)*.17, r.uniform(1.0, 1.9); m.box((r.uniform(-.25, .25), y, .05+r.uniform(-.03, .03)), (w, .15, .035), 'Wood', np.array(WOOD)*r.uniform(.6, 1.1), r.uniform(-7, 7), r.uniform(-6, 6), r.uniform(-9, 9))
    m.log((-.5, -.7, .0), (-.4, .75, .04), .045, .04, 'Wood', np.array(WOOD)*.7, 8); m.log((.9, -.5, -.12), (1.7, .2, .42), .05, .03, 'Wood', np.array(WOOD)*.8, 8)
    m.cord([(-.4, .1, .09), (0, .3, .1), (.5, .05, .09), (.8, .4, .06)], .012)
    m.write('Wreck')


def loft(m, line, wide, high, mat, color, n=18, rows=5):
    """A smooth body along a line in the x-z plane, wide and high at each of its points."""
    line, t = np.array(line, float), np.arange(len(line)); u = np.linspace(0, len(line)-1, (len(line)-1)*rows+1)
    from scipy.interpolate import PchipInterpolator as curve
    c = curve(t, line)(u); w, h = np.maximum(curve(t, np.array(wide, float))(u), .002), np.maximum(curve(t, np.array(high, float))(u), .002)
    d = np.gradient(c, axis=0); d /= np.linalg.norm(d, axis=1, keepdims=True); up = np.stack([-d[:, 1], d[:, 0]], -1)
    a = np.linspace(0, 2*math.pi, n+1); k, z = np.cos(a)[None], np.sin(a)[None]
    p = np.stack([c[:, :1]+up[:, :1]*h[:, None]*z, w[:, None]*k, c[:, 1:]+up[:, 1:]*h[:, None]*z], -1)
    out = np.stack([up[:, :1]*z, np.broadcast_to(k, (len(u), n+1)), up[:, 1:]*z], -1)
    m.grid(p, mat, np.array(color)*(.82+.36*noise(p*5+30, 3))[..., None], out)


def morning():
    """What Mission 2 needs: the catch to sort, the soldiers' gear, a horse in moving parts, and a potter's broken wares."""
    for name, size, color in (('FishBig', .36, 1), ('FishSmall', .17, 1)):
        m = Mesh(); fish(m, (0, 0, .03), 0, size); m.write(name)
    m, c = Mesh(), np.array((.075, .066, .05))     # the catfish: a broad flat head, bare skin, a pale belly, whiskers
    skin = np.where(np.sin(np.linspace(0, 2*math.pi, 19))[None, :, None] > -.35, c, (.36, .33, .26))
    loft(m, [(-.27, .05), (-.20, .045), (-.05, .045), (.08, .05), (.17, .047), (.225, .042), (.245, .038)], [.004, .010, .026, .042, .058, .050, .012], [.012, .024, .036, .042, .030, .020, .008], 'Clay', skin, 18, 7)
    q = np.array([[[-.25, 0, .062], [-.33, 0, .085], [-.36, 0, .05]], [[-.25, 0, .038], [-.33, 0, .012], [-.36, 0, .05]]]); m.grid(q, 'Clay', c*.8, (0, 1, 0)); m.grid(q, 'Clay', c*.8, (0, -1, 0))
    for s in (-1, 1):
        m.lump((.19, s*.042, .064), (.012, .012, .010), 'Clay', (.42, .36, .2), 1, square=1.); m.lump((.191, s*.043, .069), (.006, .006, .006), 'Clay', (.004, .004, .004), 2, square=1.)
        for x, y, z in ((.12, .16, .03), (.20, .13, .012), (.24, .06, .008)): m.cord([(.235, s*.03, .04), (.235+(x+.1)*.35, s*(.03+y*.6), .045), (.235+x*.6, s*(.03+y), z)], .0022, 'Clay', c*.7)
    m.write('Catfish')
    # Soldiers' gear, worn by someone facing +Y. The helmet's middle is the middle of the head.
    bronze, iron, hide = (.30, .185, .065), (.16, .155, .15), (.16, .075, .035)
    m = Mesh(); m.lathe((0, 0, 0), [(.108, -.015), (.112, .03), (.104, .085), (.078, .128), (.036, .150), (.001, .156)], 'Clay', bronze, 28, 1, squash=(1, 1.22), top=9)
    m.lathe((0, 0, 0), [(.111, -.03), (.126, -.022), (.126, -.012), (.110, 0)], 'Clay', np.array(bronze)*.8, 28, 1, squash=(1, 1.22), top=9)
    m.log((0, 0, .15), (0, 0, .185), .010, .016, 'Clay', bronze, 10)
    for s in (-1, 1):                              # cheek pieces
        v, w = np.meshgrid(np.linspace(0, 1, 7), np.linspace(-1, 1, 6)); q = np.stack([s*(.109-.018*v**2), .045+w*(.040-.016*v)+.016*v, -.015-.115*v], -1)
        m.grid(q, 'Clay', np.array(bronze)*.92, (s, 0, 0)); m.grid(q-(s*.004, 0, 0), 'Clay', np.array(bronze)*.4, (-s, 0, 0))
    v, w = np.meshgrid(np.linspace(0, 1, 6), np.linspace(-1.1, 1.1, 14)); q = np.stack([(.11+.03*v)*np.sin(w), -(.134+.05*v)*np.cos(w), -.02-.055*v], -1)
    m.grid(q, 'Clay', np.array(bronze)*.9, (0, -1, .4)); m.write('Helmet')
    m = Mesh()                                     # a stiff leather corselet with its flaps, measured from the middle of the chest
    m.lathe((0, 0, 0), [(.178, -.31), (.176, -.24), (.196, -.08), (.208, .04), (.182, .13)], 'Clay', hide, 30, 1, squash=(1, .92), top=9)
    for z, r0 in ((-.27, .180), (-.05, .204)): m.lathe((0, 0, 0), [(r0-.004, z-.018), (r0+.006, z-.014), (r0+.006, z+.014), (r0-.004, z+.018)], 'Clay', np.array(hide)*.6, 30, 1, squash=(1, .92), top=9)
    for k in range(18):
        a = 2*math.pi*k/18; m.box((.185*math.cos(a), .172*math.sin(a), -.40), (.010, .056, .19), 'Clay', np.array(hide)*(.9+.25*(k % 2)), math.degrees(math.atan2(math.sin(a)/.92, math.cos(a))), 0, 0)
    for s in (-1, 1): m.cord([(s*.115, .155, .06), (s*.125, .125, .15), (s*.13, .0, .195), (s*.125, -.125, .15), (s*.115, -.155, .06)], .020, 'Clay', np.array(hide)*.8, 8)
    m.lump((0, .192, .06), (.05, .02, .05), 'Clay', bronze, 3, square=1.); m.write('Corselet')
    m = Mesh()                                     # a long oval shield, its face toward +X
    v, w = np.meshgrid(np.linspace(0, 1, 9), np.linspace(0, 2*math.pi, 33)); y, z = .30*v*np.cos(w), .56*v*np.sin(w)
    q = np.stack([.05-.07*(y/.3)**2-.02*(z/.56)**2, y, z], -1); red = np.where((v > .86)[..., None], np.array(hide)*.7, np.array((.23, .045, .03)))*(.8+.35*noise(q*9+20, 5))[..., None]
    m.grid(q, 'Clay', red, (1, 0, 0)); m.grid(q-(.014, 0, 0), 'Wood', np.array(WOOD)*.8, (-1, 0, 0)); m.log((.045, 0, -.5), (.045, 0, .5), .010, .010, 'Wood', np.array(WOOD)*1.3, 8, 7); m.lump((.065, 0, 0), (.05, .13, .24), 'Clay', iron, 5, square=1., rough=.02); m.write('Shield')
    m = Mesh(); m.box((0, 0, -.29), (.030, .058, .50), 'Clay', np.array(hide)*.7); m.box((0, 0, -.545), (.032, .062, .03), 'Clay', bronze); m.box((0, 0, -.03), (.034, .085, .02), 'Clay', bronze); m.log((0, 0, -.02), (0, 0, .09), .013, .013, 'Wood', LINEN, 9); m.lump((0, 0, .105), (.045, .045, .04), 'Wood', np.array(WOOD)*.8, 2, square=1.); m.write('Sword')
    # A small horse of the time, 1.4 m at the withers, facing +X. Each leg hangs from the origin.
    coat, dark = np.array((.155, .068, .032)), np.array((.035, .022, .016))
    m = Mesh()
    loft(m, [(-.86, 1.02), (-.80, 1.06), (-.60, 1.11), (-.25, 1.07), (.15, 1.06), (.42, 1.10), (.60, 1.12), (.66, 1.12)], [.03, .15, .24, .255, .255, .215, .14, .03], [.04, .20, .27, .275, .285, .30, .22, .06], 'Clay', coat, 28, 7)
    v, w = np.meshgrid(np.linspace(-.32, .22, 9), np.linspace(-1.9, 1.9, 21)); q = np.stack([v, .272*np.sin(w), 1.068+.305*np.cos(w)], -1)
    m.grid(q, 'Cloth', np.where((abs(v+.05) > .23)[..., None], (.30, .22, .09), (.20, .035, .025)), ('from', (0, 0, 1.07))); m.lathe((-.05, 0, 1.375), [(.001, 0), (.15, .0), (.17, .02), (.14, .045), (.001, .05)], 'Cloth', (.22, .14, .08), 18, 1, squash=(1.25, 1), top=9)
    m.cord([(.24, .27*math.sin(a), 1.075+.29*math.cos(a)) for a in np.linspace(0, 2*math.pi, 24)], .012, 'Clay', dark); m.write('HorseBody')
    m = Mesh()                                     # the neck and head, from the shoulder
    loft(m, [(-.10, -.10), (.06, .06), (.22, .27), (.35, .47), (.43, .60), (.47, .66)], [.12, .125, .10, .075, .062, .03], [.25, .24, .18, .14, .115, .05], 'Clay', coat, 22, 6)
    loft(m, [(.36, .64), (.42, .63), (.52, .54), (.65, .40), (.76, .27), (.80, .21)], [.03, .085, .088, .060, .052, .025], [.05, .115, .125, .078, .062, .03], 'Clay', coat, 20, 6)
    for s in (-1, 1):
        m.log((.40, s*.055, .70), (.385, s*.075, .84), .030, .004, 'Clay', coat, 9, 4); m.lump((.545, s*.082, .565), (.045, .02, .035), 'Clay', (.01, .008, .006), 1, square=1.); m.lump((.785, s*.032, .245), (.02, .014, .018), 'Clay', (.02, .012, .01), 1, square=1.)
        m.cord([(.69, s*.062, .30), (.60, s*.085, .45), (.42, s*.085, .70)], .007, 'Clay', dark); m.cord([(.69, s*.062, .30), (.35, s*.15, .20), (-.12, s*.10, .33)], .006, 'Clay', dark)
    m.cord([(.69+.055*math.cos(a)*.7, .064*math.sin(a), .36+.055*math.cos(a)) for a in np.linspace(0, 2*math.pi, 16)], .007, 'Clay', dark)
    r = np.random.default_rng(8)
    for k in range(44):                            # its mane, lying to one side
        t = k/43; x, z = np.interp(t, [0, .5, 1], [-.17, .13, .42]), np.interp(t, [0, .5, 1], [.17, .46, .76]); y = r.uniform(.0, .03); m.log((x, y, z), (x+r.uniform(-.02, .05), .09+r.uniform(0, .03), z-r.uniform(.14, .24)), .013, .004, 'Clay', dark*r.uniform(.7, 1.5), 5, 3, .008, k)
    m.write('HorseNeck')
    legs = dict(HorseArm=([(0, .16), (0, 0), (.0, -.20), (.012, -.37), (.014, -.44)], [.03, .085, .062, .045, .044], [.05, .125, .080, .050, .050], coat),
                HorseShin=([(0, .03), (0, -.04), (-.005, -.20), (-.004, -.31), (.03, -.375), (.04, -.395)], [.030, .040, .026, .034, .032, .036], [.030, .046, .032, .042, .036, .044], coat*.45),
                HorseThigh=([(.02, .18), (.02, 0), (.04, -.18), (-.06, -.36), (-.105, -.47)], [.05, .115, .095, .052, .042], [.08, .200, .150, .075, .055], coat),
                HorseHock=([(-.02, .04), (0, -.04), (.02, -.22), (.025, -.36), (.06, -.435), (.07, -.455)], [.030, .042, .029, .036, .033, .037], [.034, .056, .036, .046, .038, .046], coat*.45))
    for name, (line, wide, high, color) in legs.items():
        m = Mesh(); loft(m, line, wide, high, 'Clay', color, 14, 5)
        if name in ('HorseShin', 'HorseHock'): x, z = line[-1]; m.lathe((x+.012, 0, z-.075), [(.001, 0), (.062, 0), (.056, .04), (.044, .082), (.001, .085)], 'Clay', dark*.8, 14, 1, squash=(1.12, .95), top=9)
        m.write(name)
    m = Mesh()
    for k in range(34): a = r.uniform(-1, 1); m.log((0, a*.02, r.uniform(-.02, .02)), (-.10+r.uniform(-.05, .05), a*.07, -r.uniform(.45, .72)), .014, .004, 'Clay', dark*r.uniform(.7, 1.6), 5, 5, .02, k)
    m.write('HorseTail')
    m = Mesh()                                     # broken pots
    for k in range(38):
        a, d, w, h = r.uniform(0, 6.3), r.uniform(.05, .95), r.uniform(.05, .13), r.uniform(.05, .12); u, v = np.meshgrid(np.linspace(-.7, .7, 5), np.linspace(-1, 1, 3))
        q = np.stack([w*np.sin(u), v*h*.6*(1-.3*abs(u)), w*(np.cos(u)-.75)], -1)@turn(r.uniform(0, 360), r.uniform(-14, 14), r.uniform(-14, 14)+(180 if k % 3 == 0 else 0)).T+(d*math.cos(a), d*math.sin(a)*.8, .03)
        m.grid(q, 'Clay', np.array(CLAY)*r.uniform(.7, 1.1), (0, 0, 1)); m.grid(q-(0, 0, .008), 'Clay', np.array(CLAY)*.6, (0, 0, -1))
    m.write('Shards')


# Greek capitals as a clerk's pen makes them, each in a box one high.
PEN = dict(Α=[[(0, 0), (.4, 1), (.8, 0)], [(.17, .38), (.66, .38)]], Γ=[[(0, 0), (0, 1), (.6, 1)]], Δ=[[(0, 0), (.4, 1), (.8, 0), (0, 0)]], Ε=[[(.65, .9), (.3, 1), (0, .5), (.3, 0), (.65, .1)], [(0, .5), (.5, .5)]], Η=[[(0, 0), (0, 1)], [(.65, 0), (.65, 1)], [(0, .5), (.65, .5)]],
           Ι=[[(.1, 0), (.1, 1)]], Κ=[[(0, 0), (0, 1)], [(.6, 1), (.05, .5), (.65, 0)]], Λ=[[(0, 0), (.4, 1), (.8, 0)]], Μ=[[(0, 0), (.12, 1), (.45, .35), (.78, 1), (.9, 0)]], Ν=[[(0, 0), (0, 1), (.65, 0), (.65, 1)]], Ο=[[(.35, 1), (0, .5), (.35, 0), (.7, .5), (.35, 1)]],
           Π=[[(0, 0), (0, 1), (.65, 1), (.65, 0)]], Ρ=[[(0, 0), (0, 1), (.5, .8), (.05, .5)]], Σ=[[(.6, .9), (.3, 1), (0, .5), (.3, 0), (.6, .1)]], Τ=[[(0, 1), (.7, 1)], [(.35, 1), (.35, 0)]], Υ=[[(0, 1), (.35, .5), (.7, 1)], [(.35, .5), (.35, 0)]], Χ=[[(0, 1), (.65, 0)], [(.65, 1), (0, 0)]],
           Ω=[[(.1, .9), (0, .3), (.2, 0), (.4, .5), (.6, 0), (.8, .3), (.7, .9)]], Β=[[(0, 0), (0, 1), (.5, .8), (.05, .52), (.6, .25), (0, 0)]])


def keel(m, hull):
    """The bottom between the lowest planks, so the lake bed does not show."""
    s, v = np.meshgrid(np.linspace(-1, 1, 41), np.linspace(-1, 1, 3)); p = hull(s, 0., 1); p[..., 1] *= v
    for k in (-1, 1): m.grid(p+(0, 0, k*.008), 'Wood', np.array(WOOD)*(.62 if k > 0 else .8), (0, 0, k))


def penny():
    """What Mission 3 needs: a skiff to borrow and its tow line, the debt record, the stern board and what lies under it, a knife, and the family's supper."""
    m, r = Mesh(), np.random.default_rng(12)       # the skiff: the boat's own lines at six tenths, water at 0
    def hull(s, t, side, grow=0.):
        s = np.asarray(s, float); w = (1.15*(1-abs(s)**2.6)**.72+.03)*(np.sin(np.clip(.12+t*.88, 0, 1)*math.pi/2)**.62)
        return np.stack(np.broadcast_arrays(2.54*s*(.86+.14*t), side*(w*.62+grow), -.33+.86*t+.34*abs(s)**3.2), -1)
    s = np.linspace(-1, 1, 41)[None]
    for side in (-1, 1):
        for i in range(6):
            t = np.linspace(i/6, (i+1.03)/6, 3)[:, None]; c = np.array(WOOD)*r.uniform(.8, 1.3)*1.25
            m.grid(hull(s, t, side, .014*(1-(t*6-i))), 'Wood', c, (0, side, -.3), size=1); m.grid(hull(s, t, side, -.022), 'Wood', c*.62, (0, -side, .5))
        m.cord(hull(s[0], 1., side), .030, 'Wood', np.array(WOOD), 8)
        for k in np.linspace(-.78, .78, 9): m.cord(hull(k, np.linspace(0, .97, 7), side, -.040), .020, 'Wood', np.array(WOOD)*.75, 6)
        q = hull(-.18, 1., side); m.log(q, q+(0, 0, .13), .016, .014, 'Wood', WOOD, 6)
    for e in (-1, 1): m.log((e*2.51, 0, .45), (e*2.68, 0, .86), .045, .030, 'Wood', WOOD, 8)
    for x, w in ((-.95, 1.16), (.25, 1.30), (1.35, .92)): m.box((x, 0, .33), (.22, w, .035), 'Wood', np.array(WOOD)*r.uniform(1, 1.4))
    for y in (-.2, 0, .2): m.box((0, y, -.19), (3.1, .19, .025), 'Wood', np.array(WOOD)*r.uniform(.75, .95))
    keel(m, hull)
    m.cord([(1.9+.16*math.cos(a), .16*math.sin(a), .02+a*.006) for a in np.linspace(0, 19, 70)], .014); m.write('Skiff')
    m = Mesh(); x = np.linspace(0, 1, 25); m.cord(np.stack([x, 0*x, -.22*4*x*(1-x)], -1), .013); m.write('TowLine')      # one long, to be stretched
    # The record, its face toward +X: "I, Hanan, acknowledge having from you, Avtalion, thirty-two denarii. 32", and his mark.
    m = Mesh(); v, w = np.meshgrid(np.linspace(-1, 1, 40), np.linspace(-1, 1, 30)); curl = .018*np.abs(v)**6+.004*np.sin(w*5+v*3)
    sheet = np.stack([curl, w*.135, v*.19], -1); fiber = .86+.16*noise(np.stack([w*3+9, v*90+200], -1), 5)+.12*noise(np.stack([w*70+90, v*3+20], -1), 6)
    m.grid(sheet, 'Lime', np.array((.50, .37, .19))*fiber[..., None], (1, 0, 0)); m.grid(sheet-(.0015, 0, 0), 'Lime', np.array((.36, .26, .13))*fiber[..., None], (-1, 0, 0))
    for e in (-1, 1): m.log((.012, -.137, e*.196), (.012, .137, e*.196), .013, .013, 'Lime', (.42, .31, .16), 14, 2)
    ink = (.018, .013, .010)
    def pen(text, y, z, high, thick=.00105):       # +Y is to the reader's left when the face is toward him
        for ch in text:
            wide = max(q[0] for line in PEN[ch] for q in line)
            for line in PEN[ch]: m.cord([(.0035+.018*abs((z+b*high)/.19)**6, -(y+a*high*.8), z+b*high+r.uniform(-.0004, .0004)) for a, b in line], thick, 'Clay', ink, 3)
            y += (wide*.8+.26)*high
        return y
    for i, text in enumerate(('ΑΝΑΝΟΣΟΜΟΛΟΓΩ', 'ΕΧΕΙΝΠΑΡΑΣΟΥ', 'ΑΥΤΑΛΙΩΝΔΗΝ', 'ΑΡΙΑΤΡΙΑΚΟΝΤΑ', 'ΔΥΟ')): pen(text, -.112, .128-i*.036, .0175)
    end = pen('ΛΒ', .028, -.028, .028, .0017); m.cord([(.0045, -.022, .007), (.0045, -end+.004, .008)], .0014, 'Clay', ink, 3)
    pen('Χ', -.095, -.115, .034, .0022); pen('ΑΝΑΝΟΥΧΕΙΡ', -.050, -.108, .0125, .0009); m.write('Record')
    m = Mesh(); m.log((-.14, 0, 0), (.14, 0, 0), .021, .021, 'Lime', (.42, .31, .16), 16, 3); m.log((-.012, 0, 0), (.012, 0, 0), .0235, .0235, 'Reed', ROPE, 14); m.write('RecordRolled')
    m = Mesh(); m.box((.21, 0, 0), (.42, .86, .035), 'Wood', np.array(WOOD)*1.35, rough=.004)                       # hinges on its after edge
    for y in (-.36, .36): m.lump((.03, y, .02), (.016, .016, .008), 'Clay', (.03, .025, .02), 1, square=1.)
    m.write('SternBoard')
    m = Mesh()                                     # and the locker it closes
    for z in (-.10, -.27, -.44): m.box((.43, 0, z), (.03, 1.12-abs(z)*.35, .165), 'Wood', np.array(WOOD)*r.uniform(.85, 1.1), rough=.004)
    for y in (-.46, .46): m.box((.21, y, -.03), (.42, .06, .03), 'Wood', WOOD)
    m.box((.20, 0, -.26), (.42, .84, .03), 'Wood', np.array(WOOD)*.7); m.write('SternLocker')
    m = Mesh()                                     # a leather purse, drawn shut in pleats
    q = np.array([(.001, 0), (.040, .001), (.056, .012), (.064, .034), (.060, .056), (.044, .074), (.022, .088), (.017, .095), (.026, .106), (.036, .117), (.032, .116), (.015, .098), (.001, .094)])
    k, w = np.linspace(0, 1, 34), np.linspace(0, 2*math.pi, 85)[None]; at = np.linspace(0, 1, len(q)); rad, z = np.interp(k, at, q[:, 0])[:, None], np.interp(k, at, q[:, 1])[:, None]
    fold = np.clip((z-.035)/.05, 0, 1); lump = noise(np.stack([np.cos(w)*rad*28+9, np.sin(w)*rad*28+z*30+9], -1), 4)-.5
    rad = rad*(1+fold*(.17*np.cos(w*13)+.06*np.cos(w*5+1))+(1-fold)*.16*lump)
    c = np.array((.155, .072, .032))*(1+.30*fold*np.cos(w*13)+.35*lump)[..., None]*np.where(k > .88, .3, 1.)[:, None, None]
    m.grid(np.stack([rad*np.cos(w)*1.12, rad*np.sin(w)*.9, z+.008*np.sin(w)*k[:, None]], -1), 'Lime', c, ('from', (0, 0, .05)))
    m.cord([(.0215*math.cos(a), .0185*math.sin(a), .0945+.0007*a) for a in np.linspace(0, 13, 44)], .0026)
    for e in (-1, 1): m.cord([(.022, e*.004, .096), (.045, e*.016, .088), (.066, e*.026, .062), (.070, e*.030, .040)], .0022)
    m.write('Purse')
    m = Mesh()                                     # the nets in his arms, hanging down at both ends
    t, w = np.linspace(0, 1, 40)[:, None], np.linspace(0, 2*math.pi, 30)[None]
    def armful(t, w, grow=0.):
        n = noise(np.stack([np.cos(w)*1.4+t*7+9, np.sin(w)*1.4+t*5+9], -1), 8); rad = (.165*np.sin(np.clip(t, .004, .996)*math.pi)**.45*(.72+.6*n)+grow)
        return np.stack(np.broadcast_arrays(rad*np.cos(w)*1.15, (t-.5)*1.05, rad*np.sin(w)*.85-.62*np.abs(2*t-1)**2.2*.5), -1)
    m.grid(armful(t, w), 'Cloth', np.array((.21, .165, .10))*(.5+.9*noise(np.stack([t*30+0*w, w*4+0*t], -1), 6))[..., None], ('from', (0, 0, -.05)))
    for k in range(70):
        a, b = r.uniform(0, 1), r.uniform(0, 6.3); u = np.linspace(0, 1, 8); m.cord(armful(np.clip(a+u*r.uniform(-.35, .35), .01, .99), b+u*r.uniform(-2.6, 2.6), .006), .0042, 'Reed', np.array(ROPE)*r.uniform(.7, 1.1), 3)
    for k in range(8): m.lump(armful(np.array(r.uniform(.03, .97)), np.array(r.uniform(0, 6.3)), .03), (.085, .085, .045), 'Wood', np.array(WOOD)*1.3, k, r.uniform(0, 90), n=8, square=1.)
    m.write('NetArmful')
    u, v = np.meshgrid(np.linspace(-1, 1, 70), np.linspace(0, 1, 56))      # a cloak over the knees of someone sitting, the knees toward +X
    for name, color, stripe in (('LapWool', np.array(WOOL)*.8, (.36, .28, .17)), ('LapBlue', (.075, .10, .135), (.34, .28, .18))):
        m = Mesh(); s = v*.86+.02; knee = .47; bend = .075
        along = np.minimum(s, knee); over = np.clip(s-knee, 0, bend*math.pi/2); down = np.clip(s-knee-bend*math.pi/2, 0, None)
        x = along+bend*np.sin(over/bend)+.02*down; top = .625-.13*along-bend*(1-np.cos(over/bend))-down
        mid = .095+.16*np.minimum(x, .5); half = mid+.10; a = np.abs(u)*(half+.24); out = np.clip(a-mid, 0, .10); side = np.clip(a-half, 0, None)
        dip = .035*np.cos(np.clip(a/mid, 0, 1)*math.pi/2)**2
        y = np.sign(u)*(np.minimum(a, half)+.10*side); z = top-dip-(.10-np.sqrt(np.clip(.01-out**2, 0, None)))*.95-side
        hang = np.clip((side+down)*6, 0, 1); y = y+np.sign(u)*hang*.012*np.sin(s*38+u*3); x = x+hang*.014*np.sin(u*17+1)
        z = np.maximum(z, .03)+.012*(noise(np.stack([x*9+9, y*9+9], -1), 3)-.5)
        c = np.where(((np.abs(u) > .86) & (np.abs(u) < .91) | (v > .88) & (v < .92))[..., None], stripe, color)*(.85+.3*noise(np.stack([x*30+9, y*30+9], -1), 5))[..., None]
        for k in (-1, 1): m.grid(np.stack([x, y, z+k*.003], -1), 'Cloth', c, (0, 0, k))
        m.write(name)
    m = Mesh(); iron = np.array((.20, .195, .19)); u, v = np.meshgrid(np.linspace(0, 1, 14), np.linspace(-1, 1, 5))   # a fisherman's knife, the blade out along x
    for k in (-1, 1): m.grid(np.stack([.05+u*.155, k*.0022*(1-np.abs(v)), v*.0155*(1-u**3)+.006*u**2], -1), 'Clay', iron*(1.25-.4*np.abs(v))[..., None], (0, k, 0))
    m.log((-.055, 0, 0), (.05, 0, 0), .011, .010, 'Wood', np.array(WOOD)*.8, 10, 4, .02); m.log((.045, 0, 0), (.055, 0, 0), .0125, .0125, 'Clay', iron*.6, 10); m.write('Knife')
    m = Mesh(); m.lathe((0, 0, 0), JARS['Bowl'], 'Clay', np.array(CLAY)*.95, 26); m.lathe((0, 0, .046), [(.001, 0), (.07, 0), (.098, .004)], 'Clay', (.13, .075, .030), 20); m.write('BowlFull')
    m = Mesh()                                     # the supper: a low table, bread, a jug, olives, and a lamp
    for y in (-.27, 0, .27): m.box((0, y, .345), (1.62, .262, .04), 'Wood', np.array(WOOD)*r.uniform(1, 1.3), rough=.002)
    for x in (-1, 1):
        for y in (-1, 1): m.log((x*.70, y*.31, 0), (x*.70, y*.31, .33), .034, .030, 'Wood', WOOD, 9)
        m.box((x*.70, 0, .27), (.05, .62, .06), 'Wood', WOOD)
    for k, (x, y, a) in enumerate(((-.34, .06, 10), (-.24, -.09, 50), (.33, .10, 80))): m.lump((x, y, .388), (.21, .20, .038), 'Lime', np.array((.47, .31, .16))*r.uniform(.85, 1.1), k+3, a, square=1.)
    m.lathe((.12, .13, .365), np.array(JARS['Jar'])*.42, 'Clay', CLAY, 24); m.lathe((.16, -.14, .365), np.array(JARS['Bowl'])*.7, 'Clay', np.array(CLAY)*.75, 22)
    for k in range(16): a, d = r.uniform(0, 6.3), r.uniform(0, .055); m.lump((.16+d*math.cos(a), -.14+d*math.sin(a), .400+r.uniform(0, .012)), (.020, .016, .015), 'Clay', (.05, .06, .022), k, square=1.)
    m.lathe((-.02, 0, .365), [(.001, 0), (.055, 0), (.05, .012), (.018, .03), (.016, .10), (.05, .118), (.052, .126), (.001, .122)], 'Clay', np.array(CLAY)*.8, 20)
    m.lathe((-.02, 0, .491), [(.02, 0), (.045, .012), (.05, .028), (.03, .04), (.012, .038), (.001, .03)], 'Clay', CLAY, 18, .5, (1.25, 1)); m.log((.03, 0, .511), (.065, 0, .521), .014, .010, 'Clay', CLAY, 8)
    m.write('Supper')


def boat(name, sail, old=False):
    """The first-century boat: 8.2 m long, 2.3 m in the beam, planked over ribs. The lake's surface is at 0."""
    m, r = Mesh(), np.random.default_rng(5)
    def hull(s, t, side, grow=0.):
        s = np.asarray(s, float); w = (1.15*(1-abs(s)**2.6)**.72+.03)*(np.sin(np.clip(.12+t*.88, 0, 1)*math.pi/2)**.62)
        return np.stack(np.broadcast_arrays(4.1*s*(.86+.14*t), side*(w+grow), -.42+1.16*t+.52*abs(s)**3.2), -1)
    s = np.linspace(-1, 1, 49)[None]
    for side in (-1, 1):
        for i in range(9):
            t = np.linspace(i/9, (i+1.02)/9, 3)[:, None]; c = np.array(WOOD)*r.uniform(.75, 1.25)*1.15
            m.grid(hull(s, t, side, .018*(1-(t*9-i))), 'Wood', c, (0, side, -.3), size=1); m.grid(hull(s, t, side, -.03), 'Wood', c*.62, (0, -side, .5))
        rim = hull(s[0], 1., side); m.cord(rim, .042, 'Wood', np.array(WOOD)*.9, 8)
        for k in np.linspace(-.82, .82, 15): m.cord(hull(k, np.linspace(0, .97, 8), side, -.055), .03, 'Wood', np.array(WOOD)*.75, 6)
        for k in (-.3, .15): q = hull(k, 1., side); m.log(q, q+(0, 0, .16), .02, .018, 'Wood', WOOD, 6)
        a, b = hull(.1, 1., side)+(-.2, -side*.35, .02), hull(.1, 1., side)+(2.4, -side*.55, .06); m.log(a, b, .024, .024, 'Wood', np.array(WOOD)*1.3, 7); m.box((a+b)/2+(-1.35, side*.1, 0), (.75, .16, .02), 'Wood', np.array(WOOD)*1.3, math.degrees(math.atan2((b-a)[1], (b-a)[0])))
    m.log((-4.05, 0, .55), (-4.35, 0, 1.55), .07, .045, 'Wood', WOOD, 8); m.log((4.05, 0, .55), (4.4, 0, 1.45), .07, .045, 'Wood', WOOD, 8)
    for x in (-2.7, -1.5, .1, 1.5, 2.7): w = 2*float(np.interp(abs(x)/4.1, [0, .4, .7, 1], [1.08, 1.0, .72, .1])); m.box((x, 0, .47+.1*abs(x/3)**2), (.27, w, .045), 'Wood', np.array(WOOD)*r.uniform(.9, 1.3))
    keel(m, hull); m.box((0, 0, -.17), (5.2, .9, .035), 'Wood', np.array(WOOD)*.8); m.log((.35, 0, -.3), (.35, 0, .9 if old else 5.1), .075, .06 if old else .05, 'Wood', WOOD, 10, 5, .015)
    u, v = np.meshgrid(np.linspace(-1, 1, 60), np.linspace(0, 1, 40)); yard = 4.55
    if sail:
        m.log((.42, -2.1, yard), (.42, 2.1, yard), .045, .045, 'Wood', WOOD, 8, 5, .02)
        p = np.stack([.48+.75*np.sin(v*math.pi*.8)*(1-u**2*.5), u*(1.95+.06*v), yard-.05-v*2.55], -1); c = np.where((np.abs((v*5) % 1-.5) < .07)[..., None], np.array(LINEN)*.72, np.array(LINEN)*(.85+.25*noise(np.stack([u*5+9, v*5+9], -1), 3))[..., None])
        for k in (-1, 1): m.grid(p+(k*.004, 0, 0), 'Cloth', c, (k, 0, 0))
        for k in (-1, 1): m.cord([(.8, k*2., 2.0), (-2.6, k*.95, .75)], .011)
    elif not old:
        m.log((-1.75, .12, yard-1.5), (2.3, .12, yard-.6), .045, .04, 'Wood', WOOD, 8, 5, .02); w = np.linspace(0, 2*math.pi, 15)[None]; t = np.linspace(0, 1, 40)[:, None]; rad = .13*np.sin(np.clip(t*1.04, 0, 1)*math.pi)**.4*(1+.18*np.sin(t*60)+.2*noise(np.stack(np.broadcast_arrays(t*30, np.cos(w)+5), -1), 3))
        m.grid(np.stack([-1.7+t*3.95+0*w, .12+rad*np.cos(w), yard-1.68+t*.88+rad*np.sin(w)], -1), 'Cloth', np.array(LINEN)*.85, ('from', (.3, .12, 3.3)))
    for e, k in () if old else ((-3.9, -1), (3.9, 1), (0, 0)): m.cord([(.35, 0, 5.0), (e, (0 if k else .95), 1.05 if k else .8)], .010)
    m.blocks += [((-3.2, -1.05, -.45), (3.2, 1.05, -.1)), ((-3.2, -1.15, -.3), (3.2, -.95, .74)), ((-3.2, .95, -.3), (3.2, 1.15, .74))]
    m.write(name)


def blades(m, at, n, tall, wide, color, tip, r, lean=.35, mat='Leaf'):
    """n curved leaves of grass rooted near each place in at."""
    at = np.repeat(np.asarray(at, float), n, 0); k = len(at)
    root = at+np.c_[r.normal(0, .05, (k, 2)), np.zeros(k)]
    h, a, b = tall*r.uniform(.55, 1.15, k), r.uniform(0, 2*math.pi, k), r.uniform(.1, 1, k)*lean
    d, side = np.stack([np.cos(a), np.sin(a), 0*a], -1), np.stack([-np.sin(a), np.cos(a), 0*a], -1)
    t = np.array([0, .4, .75, 1.]); w = wide*np.array([1, .85, .5, .04])/2
    spine = root[:, None]+d[:, None]*(b[:, None]*h[:, None]*t**1.8)[..., None]+np.array([0, 0, 1])*(h[:, None]*(t-.18*b[:, None]*t**2))[..., None]
    p = np.stack([spine-side[:, None]*w[None, :, None], spine+side[:, None]*w[None, :, None]], 2)       # blade, along, edge
    n0 = np.broadcast_to((d*-.35+np.array([0, 0, .94]))[:, None, None], p.shape)                         # lit like the ground it covers
    c = np.array(color)*(1-t[:, None])+np.array(tip)*t[:, None]; c = np.broadcast_to(c[None, :, None], p.shape)*r.uniform(.7, 1.3, k)[:, None, None, None]
    i = np.arange(p.size//3).reshape(k, 4, 2); q = [i[:, :-1, 0], i[:, :-1, 1], i[:, 1:, 0], i[:, 1:, 1]]
    f = np.concatenate([np.stack([q[0], q[1], q[3]], -1).reshape(-1, 3), np.stack([q[0], q[3], q[2]], -1).reshape(-1, 3)])
    m.put(p, n0, np.zeros((*p.shape[:-1], 2)), c, f, mat)
    return spine[:, -1]


def olive(name, seed, tall, trunk=.17, leaf=1., each=34, green=((.21, .235, .165), (.078, .098, .040))):
    """An old olive: a split, twisted trunk and small leaves, dark above and pale beneath."""
    m, r = Mesh(), np.random.default_rng(seed); tips = []
    def limb(a, d, length, rad, depth):
        pts = [np.array(a, float)]
        for k in range(4):
            d = d+r.normal(0, .22 if depth else .12, 3); d /= np.linalg.norm(d); pts.append(pts[-1]+d*length/4)
        for k, (p, q) in enumerate(zip(pts, pts[1:])): m.log(p, q, rad*(1-.13*k), rad*(1-.13*(k+1)), 'Wood', np.array((.15, .125, .10))*r.uniform(.8, 1.1), 11 if depth < 2 else 6, 3 if depth < 2 else 2, rad*.12, seed+k, caps=False)
        if depth >= 3: tips.extend(pts[1:]); return
        for _ in range((4, 3, 3)[depth]):
            e = d*.55+np.array([*r.normal(0, .75, 2), r.uniform(-.05, .75)]); e /= np.linalg.norm(e); limb(pts[-1 if r.random() < .6 else 3], e, length*r.uniform(.6, .85), rad*.56, depth+1)
    g = trunk/.17
    for k in range(3): limb((.13*g*math.cos(k*2.1), .13*g*math.sin(k*2.1), -.15), np.array([.22*math.cos(k*2.1), .22*math.sin(k*2.1), 1]), tall*.34, trunk, 0)
    for k in range(7): a = k*.9; m.log((.16*g*math.cos(a), .16*g*math.sin(a), .35*g), (.52*g*math.cos(a), .52*g*math.sin(a), -.12), .10*g, .03*g, 'Wood', (.13, .11, .09), 8, 3, .02)
    at = np.repeat(np.array(tips), each, 0); at = at+r.normal(0, tall*(.075 if leaf > 1 else .052), at.shape); n = len(at)
    mid = at.mean(0); out = at-mid; out /= np.linalg.norm(out, axis=1, keepdims=True)
    d = out*.5+r.normal(0, .6, (n, 3)); d /= np.linalg.norm(d, axis=1, keepdims=True); s = np.cross(d, r.normal(0, 1, (n, 3))); s /= np.linalg.norm(s, axis=1, keepdims=True)
    L, W = r.uniform(.055, .095, n)[:, None]*leaf, r.uniform(.013, .02, n)[:, None]*leaf*(1.4 if leaf > 1 else 1)
    p = np.stack([at-d*L, at+s*W, at+d*L, at-s*W], 1); nn = np.broadcast_to((out*.8+np.array([0, 0, .5]))[:, None], p.shape); nn = nn/np.linalg.norm(nn, axis=-1, keepdims=True)
    c = np.where(r.random((n, 1)) < .32, *green)*r.uniform(.7, 1.25, (n, 1)); i = np.arange(n*4).reshape(n, 4)
    m.put(p, nn, np.zeros((n, 4, 2)), np.broadcast_to(c[:, None], p.shape), np.concatenate([i[:, [0, 1, 2]], i[:, [0, 2, 3]]]), 'Leaf')
    m.blocks.append(((-.25*g, -.25*g, -.2), (.25*g, .25*g, 1.6*g))); m.write(name)


def plants():
    r = np.random.default_rng(77)
    spread = lambda n, w=1.45: np.c_[r.uniform(-w, w, (n, 2)), np.full(n, -.03)]
    for name, clumps, each, tall, root_, tip in (('GrassGreen', 115, 8, .30, (.060, .085, .022), (.15, .18, .05)), ('GrassMixed', 100, 8, .34, (.09, .10, .03), (.27, .23, .09)), ('GrassDry', 85, 8, .38, (.16, .125, .055), (.36, .28, .13))):
        for v in range(2):
            m = Mesh(); at = spread(clumps); blades(m, at, each, tall, .011, root_, tip, r); blades(m, spread(clumps*2), 4, tall*.45, .010, root_, tip, r, .6)
            if v:                                  # spring flowers: anemone, mustard, chamomile
                for color, n in (((.45, .025, .02), 5), ((.55, .42, .03), 12), ((.6, .58, .5), 9)):
                    for q in blades(m, spread(n), 1, tall*.95, .006, root_, root_, r, .2):
                        for a in np.arange(5)*1.2566: d = np.array([math.cos(a), math.sin(a), .25])*.022; e = np.array([-math.sin(a), math.cos(a), 0])*.011; m.grid(np.array([[q, q+d+e], [q+d-e, q+d*1.5]]), 'Leaf', color, (0, 0, 1))
            m.write(f'{name}{v}')
    m = Mesh(); at = np.stack(np.meshgrid(np.arange(-1.4, 1.41, .2), np.arange(-1.4, 1.41, .2)), -1).reshape(-1, 2); at = np.c_[at+r.normal(0, .035, at.shape), np.full(len(at), -.03)]
    top = blades(m, at, 6, .82, .010, (.17, .15, .055), (.42, .32, .13), r, .22)
    d = r.normal(0, .012, (len(top), 3))-np.array([0, 0, .0]); d[:, 2] = .06; w = np.cross(d, r.normal(0, 1, d.shape)); w *= .009/np.linalg.norm(w, axis=1, keepdims=True); u = np.cross(d, w); u *= .009/np.linalg.norm(u, axis=1, keepdims=True)
    for a, b in ((w, u), (u, w)): p = np.stack([top-d*.3, top+a, top+d, top-a], 1); i = np.arange(len(top)*4).reshape(-1, 4); m.put(p, np.broadcast_to((0, 0, 1.), p.shape), np.zeros((len(top), 4, 2)), np.array((.46, .35, .15)), np.concatenate([i[:, [0, 1, 2]], i[:, [0, 2, 3]]]), 'Leaf')
    m.write('Barley')
    m = Mesh(); at = np.c_[r.normal(0, .55, (46, 2)), np.full(46, -.6)]; top = blades(m, at, 5, 2.5, .022, (.05, .07, .02), (.17, .19, .06), r, .18)
    for q in top[::5]: m.log(q-(0, 0, .28), q-(0, 0, .06), .014, .013, 'Leaf', (.12, .06, .03), 7)
    m.write('Reeds')
    m = Mesh(); at = np.c_[r.normal(0, .2, (60, 2)), np.zeros(60)]; blades(m, at, 9, .42, .02, (.07, .075, .035), (.17, .19, .11), r, .8); [m.log((0, 0, 0), (*r.normal(0, .22, 2), .3), .012, .005, 'Wood', WOOD, 5, 2) for _ in range(12)]; m.write('Shrub')
    for v, tall in enumerate((7.2, 9.4)):          # date palms
        m = Mesh(); q = np.linspace(0, 1, 26); bend = np.stack([.5*q**2*(1 if v else -1), .22*q**2, tall*q-.2], -1)
        shade = r.uniform(.8, 1.2, 25)
        rows = int(tall/.115); f = np.tile((.02, .5, .98), rows); row = np.repeat(np.arange(rows), 3); h = (row+f)/rows; w = np.linspace(0, 2*math.pi, 33)      # the stubs of old leaves, each row between those below
        n = w[None]/(2*math.pi)*8+.5*(row % 2)[:, None]; stub = np.clip((1-np.abs(2*(n % 1)-1))*2.2, 0, 1)*f[:, None]
        R = (.175-.045*h+.09*np.clip(1-h*tall/1.1, 0, 1))[:, None]+.034*stub; mid = np.stack([np.interp(h, q, bend[:, i]) for i in range(3)], -1)[:, None]
        tone = np.random.default_rng(70+v).uniform(.75, 1.25, (rows, 9))[row[:, None], np.floor(n).astype(int) % 8]*np.interp(h, np.linspace(0, 1, 25), shade)[:, None]
        m.grid(mid+np.stack([np.cos(w)*R, np.sin(w)*R, 0*R], -1), 'Wood', np.array((.165, .135, .105))*((.42+.75*stub)*tone)[..., None], ('from', (0, 0, -6)))
        crown = bend[-1]
        for k in range(46):
            old = k > 36; a = k*2.39996; up = -1.15 if old else 1.25-1.75*(k/37)**.8; L = r.uniform(2.3, 3.) if not old else 1.9
            t = np.linspace(0, 1, 9); d = np.array([math.cos(a), math.sin(a)]); run = L*(t*math.cos(up*.8)*.96); rise = L*(t*math.sin(up*.9)-.62*t**2.2)
            rib = crown+np.stack([d[0]*run, d[1]*run, rise], -1); m.cord(rib, .014, 'Leaf', (.16, .14, .06), 4)
            green = np.array((.30, .22, .11)) if old else np.array((.055, .085, .035))*r.uniform(.8, 1.25)
            s = np.linspace(.12, .99, 40); at = np.stack([np.interp(s, t, rib[:, i]) for i in range(3)], -1); along = np.gradient(at, axis=0); along /= np.linalg.norm(along, axis=1, keepdims=True); side = np.array([-d[1], d[0], 0])
            for e in (-1, 1):
                long = (.46*np.sin(np.clip(s*1.05, 0, 1)*math.pi)**.6+.06)[:, None]; tip = at+(side*e*.80+along*.55-np.array([0, 0, .22 if not old else .7]))*long; w = along*.017; mid = at*.55+tip*.45
                p = np.stack([at-w*.6, mid-w, tip, mid+w, at+w*.6], 1); i = np.arange(len(s)*5).reshape(-1, 5); nn = np.broadcast_to((np.array([0, 0, .8])+np.array([*d, 0])*.4)[None, None], p.shape)
                m.put(p, nn, np.zeros((*p.shape[:2], 2)), np.broadcast_to(green*r.uniform(.8, 1.2, (len(s), 1, 1)), p.shape), np.concatenate([i[:, [0, 1, 3]], i[:, [1, 2, 3]], i[:, [0, 3, 4]]]), 'Leaf')
        for k in range(3):                         # dates
            a = k*2.1; q0 = crown+np.array([math.cos(a)*.45, math.sin(a)*.45, -.35]); m.cord([crown, q0], .015, 'Leaf', (.35, .22, .06), 5)
            for _ in range(60): m.lump(q0+r.normal(0, (.09, .09, .16), 3), (.035, .035, .05), 'Clay', (.24, .10, .03), _, n=6, square=1.)
        m.blocks.append(((-.2, -.2, -.2), (.2, .2, 2.5))); m.write(f'Palm{v}')
    for v in range(3):                             # small stones trodden into a lane, and straw
        m = Mesh()
        for k in range(24):
            a, b = r.uniform(0, 6.28), .52*math.sqrt(r.random()); s = r.uniform(.018, .075) if k % 9 else r.uniform(.08, .14)
            m.lump((b*math.cos(a), b*math.sin(a), s*.12), (s*r.uniform(.9, 1.4), s, s*.6), 'Stone', np.array((1.12, 1, .82))*r.uniform(.10, .24), k+v*200, r.uniform(0, 180), .8, .12, 6)
        if v == 2:
            for k in range(26): a, b = r.uniform(0, 6.28), .5*math.sqrt(r.random()); c = r.uniform(0, 3.14); q = np.array([b*math.cos(a), b*math.sin(a), .012]); e = np.array([math.cos(c), math.sin(c), .02])*r.uniform(.04, .11); m.log(q, q+e, .0028, .002, 'Reed', np.array((.36, .28, .13))*r.uniform(.7, 1.1), 3, 2, caps=False)
        m.write(f'Gravel{v}')
    m = Mesh(); at = np.c_[r.uniform(-.8, .8, 26), r.normal(0, .10, 26), np.full(26, -.02)]; blades(m, at, 9, .20, .012, (.06, .075, .025), (.20, .19, .07), r, .7); m.write('Weeds')
    olive('Olive0', 3, 4.4); olive('Olive1', 11, 3.7); olive('Olive2', 23, 5.0)
    for v, (n, s) in enumerate(((1, 1.3), (4, .7))):   # basalt boulders in the fields
        m = Mesh()
        for k in range(n): m.lump((r.uniform(-.6, .6)*(n > 1), r.uniform(-.6, .6)*(n > 1), s*.18), (s*r.uniform(.8, 1.2), s*r.uniform(.6, 1), s*.6), 'Stone', np.array((1.05, 1, .93))*r.uniform(.06, .11), k+v*9, r.uniform(0, 180), .75, .2, 26)
        m.blocks.append(((-s*.35, -s*.3, -.2), (s*.35, s*.3, s*.38))); m.write(f'Boulder{v}')


def build():
    OUT.mkdir(parents=True, exist_ok=True)
    for p in OUT.glob('*.bin'): p.unlink()
    for tag, f, b in (('', 's', 'm'), ('L', 'l', 'l'), ('M', 'm', 'm')):        # rough houses, and plastered ones
        court = f
        for v in range(4):
            wall(f'WallRoom{tag}{v}', 3.9, f, b, v)
            wall(f'WallCourt{tag}{v}', 2.4, f, court, v+10)
        for v in range(2):
            wall(f'WallInner{tag}{v}', 3.02, b, b, v+20, top=False)
            wall(f'Window{tag}{v}', 3.9, f, b, v+30, (.30, 1.9, 2.4))
            wall(f'Doorway{tag}{v}', 3.9, f, b, v+40, (.95, 0, 1.85), 1.6)
        wall(f'DoorInner{tag}', 3.02, b, b, 50, (.95, 0, 1.85), 1.6, False)
        wall(f'Gate{tag}', 2.4, f, court, 51, (1.0, 0, 1.85), 1.6)
        wall(f'Notch{tag}', 3.3, f, b, 52)
        for v in range(2):
            post(f'PostRoom{tag}{v}', 3.9, f, v); post(f'PostCourt{tag}{v}', 2.4, f, v+5)
    for v in range(3): wall(f'Footing{v}', 0., 's', 's', v+60, top=False, low=-2.6)
    post('PostFooting', 0., 's', 9, -2.6)
    for v, h in enumerate((.84, 1.26, 1.68, 2.1)): ashlar(f'Ashlar{v}', h, v+3)
    door_leaf()
    curtain('CurtainRed', (.30, .10, .06), LINEN, False); curtain('CurtainWool', WOOL, (.12, .16, .2), True); curtain('CurtainLinen', LINEN, (.12, .17, .24), True)
    pottery(); baskets(); household(); works(); night(); morning(); penny(); boat('BoatMoored', False); boat('BoatSail', True); boat('BoatOld', False, True); plants()
    import capernaum_landmarks; capernaum_landmarks.build()
    import road_kit, beast_kit; road_kit.build(); beast_kit.build()
    import records_kit; records_kit.build()
    import potter_kit; potter_kit.build()
    import smuggler_kit; smuggler_kit.build()
    import camp_kit; camp_kit.build()
    import convoy_kit; convoy_kit.build()
    import river_kit; river_kit.build()
    import site_kit; site_kit.build()
    (OUT/'kit.json').write_text(json.dumps(KIT))
    print('CHECK', len(KIT), 'pieces', f"{sum(k['triangles'] for k in KIT.values())/1e6:.1f}M triangles", 'largest', sorted(((k['triangles'], n) for n, k in KIT.items()), reverse=True)[:5])


if __name__ == '__main__':
    import capernaum_kit; capernaum_kit.build()
