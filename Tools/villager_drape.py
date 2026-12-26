"""Cut, sew and drape a belted linen tunic on a measured villager, on the CPU.

  python -B Tools/villager_drape.py [salter|cook|clerk|miriam|widow]

Two woven panels are sewn at the shoulders, sides and under the arms while the
figure stands in the bind pose. The arms then lower into the standing pose, the
belt is tied, and the cloth settles. The result is taken back to the bind pose
through the same skin weights it will use in the game.
"""
import json
import sys
from pathlib import Path
import numpy as np
from numba import njit
from scipy.spatial import cKDTree
from scipy.sparse import coo_matrix, diags
from scipy.spatial.transform import Rotation

GAME = Path(__file__).resolve().parents[1]
CELL = 1.0
THICK = .55
LOOSE, BLOUSE = 1.5, 6.
# Half the width of a panel, the reach of a sleeve, how high the hem stops, and for a
# veil how much room the hair needs. The salter's cut is the one the others follow.
STYLE = dict(salter=dict(half=32, sleeve=43, hem=37), cook=dict(half=35, sleeve=43, hem=31),
             clerk=dict(half=32, sleeve=44, hem=19), miriam=dict(half=31, sleeve=42, hem=17, neck=6.2, hair=3.4, even=0),
             widow=dict(half=30, sleeve=41, hem=17, neck=6., hair=1.7, even=4))


class Body:
    def __init__(self, name):
        d = json.loads((GAME/f'ArtSource/Villager/{name}_body.json').read_text())
        self.points = np.array(d['points'])
        self.faces = np.array(d['faces'])
        self.names = [b['name'] for b in d['bones']]
        self.parents = [b['parent'] for b in d['bones']]
        self.bind = self.mats(d['bones'])
        # Poses come from the running game, because the muscle bones only move there:
        # -VillagerRecord=<file>, walking the lane, with -VillagerStill, and at the stall with
        # -StallGestures -VillagerTrader=<name>.
        stood, walked = self.played(f'{name}_stood.txt'), self.played(f'{name}_played.txt')
        steady = sorted((r for r in walked if r[1] > .66 and 1 <= r[0] < 2.1), key=lambda r: r[0])
        phase = np.array([r[0]-1 for r in steady])
        frames = []
        for t in np.arange(24)/24:
            i = min(max(int(np.searchsorted(phase, t)), 1), len(steady)-1)
            u = np.clip((t-phase[i-1])/(phase[i]-phase[i-1]), 0, 1)
            a, b = steady[i-1][2], steady[i][2]
            q = b[:, 3:]*np.where((a[:, 3:]*b[:, 3:]).sum(1) < 0, -1, 1)[:, None]
            row = np.c_[a[:, :3]*(1-u)+b[:, :3]*u, a[:, 3:]*(1-u)+q*u]
            frames.append({n: dict(p=r[:3], q=r[3:]) for n, r in zip(self.names, row)})
        last = stood[-1][2]
        still = [stood[i][2] for i in np.linspace(0, len(stood)-1, 14).astype(int)]
        work = GAME/f'ArtSource/Villager/{name}_worked.txt'
        self.worked = [r[2] for r in self.played(work.name)] if work.exists() else []
        self.poses = dict(idle=dict(frames=[{n: dict(p=r[:3], q=r[3:]) for n, r in zip(self.names, k)} for k in [last, *still]]),
                          walk=dict(frames=frames))
        n = len(self.points)
        self.w = np.zeros((n, 8))
        self.j = np.zeros((n, 8), int)
        for i, row in enumerate(d['weights']):
            row = sorted(row, key=lambda r: -r[1])[:8]
            for k, (b, v) in enumerate(row):
                self.j[i, k], self.w[i, k] = b, v
        self.w /= np.maximum(self.w.sum(1, keepdims=True), 1e-9)

    def played(self, file):
        out = []
        for line in (GAME/'ArtSource/Villager'/file).read_text().splitlines():
            q = line.split()
            row = {q[i].lower(): [float(v) for v in q[i+1:i+8]] for i in range(2, len(q), 11)}
            out.append((float(q[0]), float(q[1]), np.array([row[n.lower()] for n in self.names])))
        return out

    @staticmethod
    def mats(bones):
        out = np.tile(np.eye(4), (len(bones), 1, 1))
        for i, b in enumerate(bones):
            t = b['world'] if 'world' in b else b
            out[i, :3, :3] = Rotation.from_quat(t['q']).as_matrix()
            out[i, :3, 3] = t['p']
        return out

    def local(self, world):
        out = world.copy()
        for i, p in enumerate(self.parents):
            if p >= 0:
                out[i] = np.linalg.inv(world[p])@world[i]
        return out

    def pose(self, frame):
        """World matrices for a stored frame. Unlisted bones stay with their parent."""
        rest = self.local(self.bind)
        world = self.bind.copy()
        for i, (n, p) in enumerate(zip(self.names, self.parents)):
            if n in frame:
                world[i] = self.mats([frame[n]])[0]
            elif p >= 0:
                world[i] = world[p]@rest[i]
        return world

    def between(self, world, t):
        return self.mix(self.bind, world, t)

    def mix(self, first, second, t):
        a, b = self.local(first), self.local(second)
        out = a.copy()
        # The same normalised blend the game uses.
        p, q = Rotation.from_matrix(a[:, :3, :3]).as_quat(), Rotation.from_matrix(b[:, :3, :3]).as_quat()
        q *= np.where((p*q).sum(1) < 0, -1, 1)[:, None]
        out[:, :3, :3] = Rotation.from_quat(p*(1-t)+q*t).as_matrix()
        out[:, :3, 3] = a[:, :3, 3]*(1-t)+b[:, :3, 3]*t
        for i in range(len(a)):
            if self.parents[i] >= 0:
                out[i] = out[self.parents[i]]@out[i]
        return out

    def skin(self, world, points=None, j=None, w=None, inverse=False):
        points = self.points if points is None else points
        j, w = (self.j, self.w) if j is None else (j, w)
        m = world@np.linalg.inv(self.bind)
        blend = np.einsum('nk,nkab->nab', w, m[j])
        if inverse:
            blend = np.linalg.inv(blend)
        return np.einsum('nab,nb->na', blend[:, :3, :3], points)+blend[:, :3, 3]

    def normals(self, p):
        f = self.faces
        c = np.cross(p[f[:, 1]]-p[f[:, 0]], p[f[:, 2]]-p[f[:, 0]])
        n = np.zeros_like(p)
        for k in range(3):
            np.add.at(n, f[:, k], c)
        n /= np.maximum(np.linalg.norm(n, axis=1, keepdims=True), 1e-9)
        # Outward, whichever way the source is wound.
        centre = p.mean(0)
        return n if np.median(((p-centre)*n).sum(1)) > 0 else -n


@njit(cache=True, fastmath=True)
def advance(x, v, near, waist, p, n, pairs, rest, stiff, seams, pull, band, lo, hi, limit, thick, grip, g, dt, drag, subs):
    """Small steps: each one moves the cloth, then corrects its length, seams, belt and contact."""
    old = x.copy()
    for _ in range(subs):
        for i in range(len(x)):
            v[i, 2] -= g*dt
            for c in range(3):
                old[i, c] = x[i, c]
                v[i, c] *= drag
                x[i, c] += v[i, c]*dt
        for k in range(len(pairs)):
            a, b = pairs[k]
            dx, dy, dz = x[a, 0]-x[b, 0], x[a, 1]-x[b, 1], x[a, 2]-x[b, 2]
            d = (dx*dx+dy*dy+dz*dz)**.5+1e-9
            s = .5*stiff[k]*(d-rest[k])/d
            x[a, 0] -= s*dx; x[a, 1] -= s*dy; x[a, 2] -= s*dz
            x[b, 0] += s*dx; x[b, 1] += s*dy; x[b, 2] += s*dz
        for k in range(len(seams)):
            a, b = seams[k]
            for c in range(3):
                d = .5*pull*(x[a, c]-x[b, c])
                x[a, c] -= d; x[b, c] += d
        for i in range(len(x)):
            best, k = -1e9, -1
            for q in near[i]:
                d = (x[i, 0]-p[q, 0])*n[q, 0]+(x[i, 1]-p[q, 1])*n[q, 1]+(x[i, 2]-p[q, 2])*n[q, 2]
                if d > best:
                    best, k = d, q
            if band[i]:
                q = waist[i]
                d = (x[i, 0]-p[q, 0])*n[q, 0]+(x[i, 1]-p[q, 1])*n[q, 1]
                if d > limit:
                    for c in range(2):
                        x[i, c] -= .5*(d-limit)*n[q, c]
                x[i, 2] += .3*(min(max(x[i, 2], lo), hi)-x[i, 2])
            if best < thick and best > -9.:
                for c in range(3):
                    x[i, c] += (thick-best)*n[k, c]
                d = 0.
                for c in range(3):
                    d += (x[i, c]-old[i, c])*n[k, c]
                for c in range(3):
                    x[i, c] -= grip*(x[i, c]-old[i, c]-d*n[k, c])
        for i in range(len(x)):
            for c in range(3):
                v[i, c] = (x[i, c]-old[i, c])/dt


def cut(style, shoulder_z, neck_z, centre):
    """Flat panels. Returns material coordinates, start points, faces and seams."""
    half, sleeve, drop = float(style['half']), float(style['sleeve']), 20.
    length = float(round(shoulder_z-7.+20.8-style['hem']))
    nx, nz = int(round(2*sleeve/CELL)), int(round(length/CELL))
    u = np.linspace(-sleeve, sleeve, nx+1)
    v = np.linspace(0, length, nz+1)
    ids = -np.ones((2, nz+1, nx+1), int)
    mat, start = [], []
    for side in range(2):
        for r, z in enumerate(v):
            for c, a in enumerate(u):
                if abs(a) > half+.01 and z > drop+.01:
                    continue
                neck = style.get('neck', 7.4)
                deep = neck*.95 if side == 0 else 1.8
                if (a/neck)**2+(z/deep)**2 < 1.:
                    continue
                ids[side, r, c] = len(mat)
                mat.append((a, z, side))
                start.append((a, centre[side], shoulder_z+1.5-z))
    faces = []
    for side in range(2):
        for r in range(nz):
            for c in range(nx):
                q = ids[side, r, c], ids[side, r, c+1], ids[side, r+1, c+1], ids[side, r+1, c]
                if min(q) < 0:
                    continue
                two = [(q[0], q[1], q[2]), (q[0], q[2], q[3])] if (r+c) & 1 else [(q[0], q[1], q[3]), (q[1], q[2], q[3])]
                faces += [t if side == 0 else t[::-1] for t in two]
    seams = []
    cols = np.abs(u)
    inner = np.where(cols <= half+.01)[0]
    under = int(np.where(v <= drop+.01)[0][-1])
    for c in range(nx+1):
        if min(ids[:, 0, c]) >= 0:
            seams.append(tuple(ids[:, 0, c]))
        if cols[c] > half-.5*CELL and min(ids[:, under, c]) >= 0:
            seams.append(tuple(ids[:, under, c]))
    for r in range(under, nz+1):
        for c in (inner[0], inner[-1]):
            seams.append(tuple(ids[:, r, c]))
    return np.array(mat), np.array(start), np.array(faces), np.array(sorted(set(seams)))


def springs(mat, faces):
    edge = {}
    for t in faces:
        for a, b, c in ((t[0], t[1], t[2]), (t[1], t[2], t[0]), (t[2], t[0], t[1])):
            edge.setdefault((min(a, b), max(a, b)), []).append(c)
    pairs, rest, stiff = [], [], []
    for (a, b), other in edge.items():
        d = np.linalg.norm(mat[a, :2]-mat[b, :2])
        diagonal = abs(mat[a, 0]-mat[b, 0]) > .1 and abs(mat[a, 1]-mat[b, 1]) > .1
        pairs.append((a, b)); rest.append(d); stiff.append(.42 if diagonal else 1.)
        if len(other) == 2:
            pairs.append(tuple(other)); rest.append(np.linalg.norm(mat[other[0], :2]-mat[other[1], :2])); stiff.append(.10)
    # Longer spans give linen its broad folds.
    index = {(round(m[0]/CELL*4), round(m[1]/CELL*4), int(m[2])): i for i, m in enumerate(mat)}
    for i, m in enumerate(mat):
        for du, dv in ((3, 0), (0, 3)):
            k = index.get((round((m[0]+du*CELL)/CELL*4), round((m[1]+dv*CELL)/CELL*4), int(m[2])))
            if k is not None:
                pairs.append((i, k)); rest.append(np.linalg.norm(mat[i, :2]-mat[k, :2])); stiff.append(.045)
    order = np.random.default_rng(4).permutation(len(pairs))
    return np.array(pairs)[order], np.array(rest)[order], np.array(stiff)[order]


def iron(x, faces, seams, times=3):
    """Take out ripples the size of one grid square. Folds are far wider and stay."""
    n = len(x)
    e = np.vstack([faces[:, [0, 1]], faces[:, [1, 2]], faces[:, [2, 0]], np.repeat(seams, 6, 0)])
    link = coo_matrix((np.ones(2*len(e)), (np.r_[e[:, 0], e[:, 1]], np.r_[e[:, 1], e[:, 0]])), (n, n)).tocsr()
    link = diags(1/np.maximum(np.asarray(link.sum(1)).ravel(), 1))@link
    for _ in range(times):
        x = x+.5*(link@x-x)
        x = x-.52*(link@x-x)
        x[seams] = x[seams].mean(1, keepdims=True)
    return x


def weights(body, x, posed, faces, seams, waist, loose=False):
    """Body weights carried over to the cloth and smoothed along it."""
    # Never from a hand or forearm that happens to rest beside it.
    under = limbs(body)
    d, k = cKDTree(posed[under]).query(x, k=6)
    k = under[k]
    s = 1/(d+.4)
    s /= s.sum(1, keepdims=True)
    n = len(x)
    rows = np.repeat(np.arange(n), 6*8)
    full = coo_matrix(((s[:, :, None]*body.w[k]).ravel(), (rows, body.j[k].ravel())), (n, len(body.names))).tocsr()
    e = np.vstack([faces[:, [0, 1]], faces[:, [1, 2]], faces[:, [2, 0]], np.repeat(seams, 6, 0)])
    link = coo_matrix((np.ones(2*len(e)), (np.r_[e[:, 0], e[:, 1]], np.r_[e[:, 1], e[:, 0]])), (n, n)).tocsr()
    link = diags(1/np.maximum(np.asarray(link.sum(1)).ravel(), 1))@link
    for _ in range(26):
        full = .5*full+.5*(link@full)
    full = full.toarray()
    # A skirt is one tube, not two trouser legs. It hangs from the pelvis and
    # shares the thighs smoothly from side to side.
    names = body.names
    legs = [i for i, m in enumerate(names) if m.startswith(('thigh', 'calf', 'foot', 'ball', 'pelvis'))]
    depth = np.clip((waist-3-x[:, 2])/42, 0, 1)
    side = np.clip((x[:, 0]+13)/26, 0, 1)
    side = side*side*(3-2*side)
    skirt = np.zeros_like(full)
    share = .72*depth**.7
    skirt[:, names.index('pelvis')] = 1-share
    skirt[:, names.index('thigh_l')] = share*side
    skirt[:, names.index('thigh_r')] = share*(1-side)
    arms = [i for i, m in enumerate(names) if m.endswith(('_l', '_r')) and i not in legs]
    below = np.clip((waist-2-x[:, 2])/5, 0, 1)[:, None]
    if loose:
        below = below*(full[:, arms].sum(1, keepdims=True) < .5)
    full = full*(1-below)+skirt*below
    j = np.argsort(-full, 1)[:, :8]
    w = np.take_along_axis(full, j, 1)
    return j, w/w.sum(1, keepdims=True)


def drape(name='salter', report=print):
    body = Body(name)
    at = {n: i for i, n in enumerate(body.names)}
    stand = body.pose(body.poses['idle']['frames'][0])
    bind = body.bind
    shoulder = max(bind[at[b]][2, 3] for b in ('upperarm_l', 'upperarm_r'))
    neck = bind[at['neck_01']]
    torso = body.points[(np.abs(body.points[:, 0]) < 34) & (body.points[:, 2] > 40)]
    centre = torso[:, 1].max()+2.5, torso[:, 1].min()-2.5
    mat, x, faces, seams = cut(STYLE[name], shoulder+7., neck[2, 3], centre)
    pairs, rest, stiff = springs(mat, faces)
    v = np.zeros_like(x)
    band = np.zeros(len(x), bool)
    collar = np.where((np.abs(mat[:, 0]) < 15) & (mat[:, 1] < 11))[0]
    subs = 14
    girth = np.zeros(len(x), int)
    trunk = [i for i, m in enumerate(body.names) if m.startswith(('spine', 'pelvis', 'thigh'))]
    torso_at = np.where((body.w*np.isin(body.j, trunk)).sum(1) > .9)[0]
    dt, close, lower, tie, total = 1/60., 60, 130, 185, 345
    lo = hi = limit = 0.
    posed = body.points
    normal = body.normals(posed)
    tree = cKDTree(posed)
    for f in range(total):
        if close+20 <= f <= lower+40:
            t = min(1., (f-close-20)/(lower+20-close))
            world = body.between(stand, t*t*(3-2*t))
            posed = body.skin(world)
            normal = body.normals(posed)
            tree = cKDTree(posed)
        near = tree.query(x, k=3)[1]
        girth[band] = torso_at[cKDTree(posed[torso_at]).query(x[band])[1]] if band.any() else 0
        if f == tie:
            waist = .5*(world[at['pelvis']][2, 3]+world[at['spine_02']][2, 3])
            # The cloth is drawn up through the belt, so it hangs over it in a soft fold.
            band = np.abs(x[:, 2]-waist+BLOUSE) < 2.6
            # Hands and forearms hang at this height too.
            band &= np.abs(mat[:, 0]) < STYLE[name]['half']+1.1
            report('belt height', round(waist, 1), int(band.sum()), 'points')
        if f >= tie:
            limit = THICK+LOOSE+7.*(1-min(1., (f-tie)/50))
            rise = BLOUSE*(1-min(1., (f-tie)/70))
            lo, hi = waist-rise-2.6, waist-rise+2.6
        advance(x, v, near, girth, posed, normal, pairs, rest, stiff, seams, min(1., (f+1)/close)**2, band, lo, hi, limit,
                THICK, .12, 981.*(.25 if f < close else 1.), dt/subs, .9975 if f < total-60 else .990, subs)
        # He keeps the neck of it straight, as anyone would.
        x[collar, 0] += .06*(mat[collar, 0]-x[collar, 0])
        if f % 60 == 0 or f == total-1:
            stretch = np.linalg.norm(x[pairs[:, 0]]-x[pairs[:, 1]], axis=1)/rest
            report(f, 'speed', round(float(np.quantile(np.linalg.norm(v,axis=1),.99)), 1), 'stretch p99', round(float(np.quantile(stretch[stiff == 1.], .99)), 3),
                   'low', round(float(x[:, 2].min()), 1), 'gap', round(float(np.linalg.norm(x[seams[:, 0]]-x[seams[:, 1]], axis=1).max()), 2))
    x = iron(x, faces, seams)
    j, w = weights(body, x, posed, faces, seams, waist)
    back = body.skin(world, x, j, w, inverse=True)
    quiet = [body.pose({n: dict(p=r[:3], q=r[3:]) for n, r in zip(body.names, k)}) for k in body.worked[::4]]
    quiet = [k for k in quiet if max(aim(body, k, 'l')[0], aim(body, k, 'r')[0]) < .25]
    back = cover(body, back, j, w, faces, seams, [body.pose(f) for f in body.poses['idle']['frames']]+quiet, report)
    x = body.skin(world, back, j, w)
    reach, places = working(body, x, back, faces, mat, seams, j, w, waist, band, report)
    moving = stride(body, name, x, faces, mat, seams, j, w, waist, band, report)
    np.savez(GAME/f'ArtSource/Villager/{name}_tunic.npz', bind=back, stand=x, faces=faces, mat=mat, seams=seams,
             joints=j, weights=w, waist=waist, band=band, moving=moving, reach=reach, places=places, body=posed, body_faces=body.faces)
    return x, faces, posed, body


def smoother(n, faces, seams):
    e = np.vstack([faces[:, [0, 1]], faces[:, [1, 2]], faces[:, [2, 0]], np.repeat(seams, 4, 0)])
    link = coo_matrix((np.ones(2*len(e)), (np.r_[e[:, 0], e[:, 1]], np.r_[e[:, 1], e[:, 0]])), (n, n)).tocsr()
    return diags(1/np.maximum(np.asarray(link.sum(1)).ravel(), 1))@link


def limbs(body):
    """Skin that belongs under the tunic. Hands and forearms only pass in front of it."""
    free = [i for i, m in enumerate(body.names) if m.startswith(('lowerarm', 'hand', 'thumb', 'index', 'middle', 'ring', 'pinky', 'wrist'))]
    return np.where((body.w*np.isin(body.j, free)).sum(1) < .3)[0]


def cover(body, back, joints, w, faces, seams, worlds, report):
    """Ease the cloth out wherever a pose would push skin through it."""
    link, deepest, under = smoother(len(back), faces, seams), 0., limbs(body)
    back = back.copy()
    for turn in range(4):
        deepest = 0.
        for world in worlds:
            posed = body.skin(world)
            normal = body.normals(posed)
            y = body.skin(world, back, joints, w)
            q = under[cKDTree(posed[under]).query(y)[1]]
            d = ((y-posed[q])*normal[q]).sum(1)
            push = np.where((d < .6) & (d > -1.6), .6-d, 0)[:, None]*normal[q]
            deepest = max(deepest, np.linalg.norm(push, axis=1).max())
            for _ in range(4):
                wide = link@push
                push = np.where((np.linalg.norm(wide, axis=1) > np.linalg.norm(push, axis=1))[:, None], wide, push)
            back = body.skin(world, y+push, joints, w, inverse=True)
    back[seams] = back[seams].mean(1, keepdims=True)
    report('standing correction', round(float(deepest), 2), 'cm over', len(worlds), 'poses')
    return back


# Where an upper arm hangs at rest: how far forward it swings, and how far it leans from the ribs.
HANG = np.array([0., .12])


def aim(body, world, side):
    """How far forward an upper arm swings and how far out from the ribs it leans."""
    d = world[body.names.index('lowerarm_'+side)][:3, 3]-world[body.names.index('upperarm_'+side)][:3, 3]
    d = d/np.linalg.norm(d)
    return np.array([np.arctan2(d[1], -d[2]), d[0]*(1 if side == 'l' else -1)])


def share(at, places):
    """How much of each stored sleeve an arm wears. The game does the same in Villager.inl."""
    d = ((np.vstack([HANG, places])-at)*[1, 1.2])
    k = 1/((d*d).sum(1)+.004)**2
    return (k/k.sum())[1:]


def working(body, x, bind, faces, mat, seams, joints, w, waist, band, report):
    """Hang the sleeves from each of the places the arms go at the stall."""
    if not body.worked:
        return np.zeros((0, len(x), 3)), np.zeros((0, 3))
    stand = body.pose(body.poses['idle']['frames'][0])
    seen = [body.pose({n: dict(p=r[:3], q=r[3:]) for n, r in zip(body.names, k)}) for k in body.worked]
    aims = {s: np.array([aim(body, k, s) for k in seen]) for s in 'lr'}
    picks = {}
    for s in 'lr':
        near, picks[s] = np.linalg.norm((aims[s]-HANG)*[1, 1.2], axis=1), []
        while near.max() > .3 and len(picks[s]) < 6:
            picks[s].append(int(near.argmax()))
            near = np.minimum(near, np.linalg.norm((aims[s]-aims[s][picks[s][-1]])*[1, 1.2], axis=1))
        report('arm', s, 'places', aims[s][picks[s]].round(2).tolist())
    pairs, rest, stiff = springs(mat, faces)
    trunk = [i for i, m in enumerate(body.names) if m.startswith(('spine', 'pelvis', 'thigh'))]
    torso_at = np.where((body.w*np.isin(body.j, trunk)).sum(1) > .9)[0]
    # The change stays above the belt, and each side has its own. They meet down the chest.
    rise = np.clip((bind[:, 2]-waist-1)/14, 0, 1)[:, None]
    mine = np.clip((mat[:, 0]+6)/12, 0, 1)
    mine = (mine*mine*(3-2*mine))[:, None]
    part, change, places, start = dict(l=mine, r=1-mine), [], [], x
    for turn in range(max(map(len, picks.values()))):
        here, sides = body.local(stand), [s for s in 'lr' if turn < len(picks[s])]
        for s in sides:
            there, inside = body.local(seen[picks[s][turn]]), {body.names.index('clavicle_'+s)}
            for i, p in enumerate(body.parents):
                if p in inside:
                    inside.add(i)
            for i in inside:
                here[i] = there[i]
        end = here
        for i, p in enumerate(body.parents):
            if p >= 0:
                end[i] = end[p]@end[i]
        v, x, hz, subs, girth = np.zeros_like(start), start.copy(), 60, 14, np.zeros(len(start), int)
        for f in range(190):
            t = min(1., f/80)
            if t < 1. or f == 80:
                world = body.mix(stand, end, t*t*(3-2*t))
                posed = body.skin(world)
                normal, tree = body.normals(posed), cKDTree(posed)
            near = tree.query(x, k=3)[1]
            girth[band] = torso_at[cKDTree(posed[torso_at]).query(x[band])[1]]
            advance(x, v, near, girth, posed, normal, pairs, rest, stiff, seams, 1., band, waist-2.6, waist+2.6,
                    THICK+LOOSE, THICK, .12, 981., 1/hz/subs, .9975 if f < 130 else .985, subs)
        back = body.skin(world, iron(x, faces, seams), joints, w, inverse=True)
        for s in sides:
            change.append((back-bind)*rise*part[s])
            places.append(['lr'.index(s), *aims[s][picks[s][turn]].round(2)])
    places = np.array(places)
    change = settle(body, bind, faces, mat, seams, joints, w, change, places, report)
    return bind+change, places


def settle(body, bind, faces, mat, seams, joints, w, change, places, report):
    """Ease the reaching sleeves off the skin over every place the arms go, blended as the game blends them."""
    seen = [body.pose({n: dict(p=r[:3], q=r[3:]) for n, r in zip(body.names, k)}) for k in body.worked]
    mine = np.clip((mat[:, 0]+6)/12, 0, 1)
    mine = (mine*mine*(3-2*mine))[:, None]
    change, part = np.array(change), dict(l=mine, r=1-mine)
    link, under, at = smoother(len(bind), faces, seams), limbs(body), {k: np.where(places[:, 0] == i)[0] for i, k in enumerate('lr')}
    for turn in range(4):
        deepest = 0.
        for world in seen[turn % 2::4]:
            much = np.zeros(len(places))
            for s in 'lr':
                if len(at[s]):
                    much[at[s]] = share(aim(body, world, s), places[at[s], 1:])
            posed = body.skin(world)
            normal = body.normals(posed)
            shape = bind+np.tensordot(much, change, 1)
            y = body.skin(world, shape, joints, w)
            q = under[cKDTree(posed[under]).query(y)[1]]
            d = ((y-posed[q])*normal[q]).sum(1)
            # Not under the arm, where the cloth lies in folds of its own.
            push = np.where((d < .6) & (d > -2.2) & (normal[q][:, 2] > -.35), .6-d, 0)[:, None]*normal[q]
            deepest = max(deepest, np.linalg.norm(push, axis=1).max())
            for _ in range(4):
                wide = link@push
                push = np.where((np.linalg.norm(wide, axis=1) > np.linalg.norm(push, axis=1))[:, None], wide, push)
            more = body.skin(world, y+push, joints, w, inverse=True)-shape
            for k, (s, _, _) in enumerate(places):
                change[k] += more*part['lr'[int(s)]]*much[k]/max((much[at['lr'[int(s)]]]**2).sum(), .3)
    report('reach correction', round(float(deepest), 2), 'cm')
    change[:, seams] = change[:, seams].mean(2, keepdims=True)
    return change


STEPS, MIX, PERIOD = 12, 1., 1.30


def stride(body, name, x, faces, mat, seams, joints, w, waist, band, report):
    """Walk the settled tunic at street speed and keep the shape it takes at each moment of a stride.

    The game mixes this share of the recorded walk into the standing pose, so the cloth is worked over
    the same mixture. Each shape is stored as a change to the bind pose, on top of the skin weights.
    """
    stand = body.pose(body.poses['idle']['frames'][0])
    walk = [body.pose(f) for f in body.poses['walk']['frames']]
    count = len(walk)
    pairs, rest, stiff = springs(mat, faces)
    v = np.zeros_like(x)
    trunk = [i for i, m in enumerate(body.names) if m.startswith(('spine', 'pelvis', 'thigh'))]
    torso_at = np.where((body.w*np.isin(body.j, trunk)).sum(1) > .9)[0]
    girth = np.zeros(len(x), int)
    collar = np.where((np.abs(mat[:, 0]) < 15) & (mat[:, 1] < 11))[0]
    hz, subs = 96, 9
    per = round(PERIOD*hz/STEPS)*STEPS
    lead, cycles = hz*3//4, 4
    kept = np.zeros((cycles, STEPS, len(x), 3))
    x = x.copy()
    pelvis = body.names.index('pelvis')
    x_from, stand_height = None, stand[pelvis][2, 3]
    for f in range(-lead, per*cycles):
        t = min(1., (f+lead)/lead)
        share = MIX*t*t*(3-2*t)
        phase = (f % per)/per*count
        i = int(phase)
        step = body.mix(walk[i % count], walk[(i+1) % count], phase-i)
        world = body.mix(stand, step, share)
        posed = body.skin(world)
        normal = body.normals(posed)
        near = cKDTree(posed).query(x, k=3)[1]
        girth[band] = torso_at[cKDTree(posed[torso_at]).query(x[band])[1]]
        at = waist+world[pelvis][2, 3]-stand_height
        if f >= 0 and f % (per//STEPS) == 0:
            back = body.skin(world, x, joints, w, inverse=True)
            kept[f//per, (f % per)//(per//STEPS)] = back
        advance(x, v, near, girth, posed, normal, pairs, rest, stiff, seams, 1., band, at-2.6, at+2.6,
                THICK+LOOSE, THICK, .12, 981., 1/hz/subs, .9965, subs)
        # Air slows loose cloth a little as he moves through it.
        v[:, 1] -= 14./hz
        x[collar, 0] += .06*(mat[collar, 0]-x[collar, 0])
    report('stride repeats to', round(float(np.quantile(np.linalg.norm(kept[-1]-kept[-2], axis=2), .99)), 2), 'cm')
    shape = .5*(kept[-1]+kept[-2])
    shape = np.stack([iron(q, faces, seams) for q in shape])
    shape = .12*np.roll(shape, 1, 0)+.76*shape+.12*np.roll(shape, -1, 0)
    n = len(x)
    e = np.vstack([faces[:, [0, 1]], faces[:, [1, 2]], faces[:, [2, 0]], np.repeat(seams, 4, 0)])
    link = coo_matrix((np.ones(2*len(e)), (np.r_[e[:, 0], e[:, 1]], np.r_[e[:, 1], e[:, 0]])), (n, n)).tocsr()
    link = diags(1/np.maximum(np.asarray(link.sum(1)).ravel(), 1))@link

    def at(phase):
        i = int(phase)
        return body.mix(stand, body.mix(walk[i % count], walk[(i+1) % count], phase-i), MIX)

    # Skin must stay covered at each kept moment and halfway to the next one.
    left = 0.
    for k in range(STEPS):
        for half in (0., .5, 0., .5, 0.):
            world = at((k+half)/STEPS*count)
            posed = body.skin(world)
            normal, tree = body.normals(posed), cKDTree(posed)
            seen = shape[k]*(1-half)+shape[(k+1) % STEPS]*half
            for turn in range(3):
                y = body.skin(world, seen, joints, w)
                q = tree.query(y)[1]
                d = ((y-posed[q])*normal[q]).sum(1)
                push = np.where((d < .7) & (d > -7), .7-d, 0)[:, None]*normal[q]
                deepest = np.linalg.norm(push, axis=1).max()
                for _ in range(4):
                    wide = link@push
                    push = np.where((np.linalg.norm(wide, axis=1) > np.linalg.norm(push, axis=1))[:, None], wide, push)
                new = body.skin(world, y+push, joints, w, inverse=True)
                shape[k] += new-seen
                if half:
                    shape[(k+1) % STEPS] += new-seen
                seen = new
        left = max(left, deepest)
    report('last correction', round(float(left), 2), 'cm')
    return shape


# Half the width of a veil, then how far it runs in front of the crown and behind it.
# Miriam's has her braids to cover first.
VEIL = dict(miriam=(46, 13, 56), widow=(33, 13, 38))


def veil(body, d, name, report=print):
    """A woollen veil laid over the hair and left to fall round the face and shoulders."""
    p = d['body']
    n = body.normals(p)
    top = p[np.argmax(p[:, 2])]
    middle = np.array([0., top[1]-1., top[2]-10.5])
    way = p-middle
    way /= np.linalg.norm(way, axis=1, keepdims=True)
    # The hair stands off the skull behind the hairline, and most at the back of the crown.
    skull = (body.w*(body.j == body.names.index('head'))).sum(1) > .5
    room = STYLE[name]['hair']*np.clip((way[:, 2]*.9-way[:, 1]*.75+.05)/.35, 0, 1)*skull
    if (GAME/f'ArtSource/Villager/{name}_hair.json').exists():
        # Pinned up, so the cloth rests on the hair as it was measured.
        hair = np.array(json.loads((GAME/f'ArtSource/Villager/{name}_hair.json').read_text()))-middle
        far = np.linalg.norm(hair, axis=1)
        over = np.flatnonzero(skull)
        for i, near in zip(over, cKDTree(hair/far[:, None]).query_ball_point(way[over], .13)):
            if len(near) > 5:
                room[i] = max(room[i], np.quantile(far[near], .97)+.8-np.linalg.norm(p[i]-middle))
        link = cKDTree(way[over]).query(way[over], k=24)[1]
        for _ in range(3):
            room[over] = np.maximum(room[over], room[over][link].mean(1))
    p = p+way*room[:, None]
    n = np.where(skull[:, None], body.normals(p), n)
    # Under the veil the tunic stands a little off the body. Hands stay clear of it.
    under = limbs(body)
    solid, out = (p+n*2.2*(~skull)[:, None])[under], n[under]
    wide, front, back = VEIL[name]
    u, v = np.arange(-wide, wide+1.), np.arange(-front, back+1.)
    ids = np.arange(len(u)*len(v)).reshape(len(v), len(u))
    mat = np.stack([np.tile(u, len(v)), np.repeat(v, len(u)), np.zeros(ids.size)], 1)
    x = np.stack([mat[:, 0], top[1]-1.-mat[:, 1], np.full(len(mat), p[skull, 2].max()+1.5)], 1)
    a, b, c, e = ids[:-1, :-1].ravel(), ids[:-1, 1:].ravel(), ids[1:, 1:].ravel(), ids[1:, :-1].ravel()
    faces = np.vstack([np.stack([a, b, c], 1), np.stack([a, c, e], 1)])
    pairs, rest, stiff = springs(mat, faces)
    seams, nobody = np.zeros((0, 2), int), np.zeros(len(x), bool)
    speed, tree, subs = np.zeros_like(x), cKDTree(solid), 14
    flat = x[:, :2].copy()
    # Pinned to the hair along a band over the crown.
    crown = (np.abs(mat[:, 0]) < 9) & (np.abs(mat[:, 1]) < 5)
    total = 260
    for f in range(total):
        near = tree.query(x, k=3)[1]
        advance(x, speed, near, near[:, 0], solid, out, pairs, rest, stiff, seams, 1., nobody, 0., 0., 9., .8, .22,
                981.*(.3 if f < 40 else 1.), 1/60/subs, .9975 if f < total-60 else .985, subs)
        if f < 40:
            x[crown, :2], speed[crown, :2] = flat[crown], 0.
            speed *= .9
            held = x[crown].copy()
        else:
            x[crown], speed[crown] = held, 0.
    x = iron(x, faces, seams)
    # Ironing drew the cloth back in over the braids. Lift it clear of every measured hair.
    hair = np.array(json.loads((GAME/f'ArtSource/Villager/{name}_hair.json').read_text()))-middle
    far, link = np.linalg.norm(hair, axis=1), smoother(len(x), faces, seams)
    for _ in range(6):
        out = np.linalg.norm(x-middle, axis=1)
        gap, k = cKDTree((x-middle)/out[:, None]).query(hair/far[:, None], k=4)
        need = np.where(gap < .12, far[:, None]+2.6-out[k], 0)
        rise = np.zeros(len(x))
        np.maximum.at(rise, k.ravel(), need.ravel())
        for _ in range(4):
            rise = np.maximum(rise, link@rise)
        x += (x-middle)/out[:, None]*rise[:, None]
    stretch = np.linalg.norm(x[pairs[:, 0]]-x[pairs[:, 1]], axis=1)/rest
    report('veil', len(x), 'points, speed', round(float(np.quantile(np.linalg.norm(speed, axis=1), .99)), 1),
           'stretch p99', round(float(np.quantile(stretch[stiff == 1.], .99)), 3), 'lowest', round(float(x[:, 2].min()), 1))
    j, w = weights(body, x, d['body'], faces, seams, float(d['waist']), True)
    # Over the hair it turns with the head, or a nod would push the hair through it.
    tied = np.clip((9-cKDTree(hair+middle).query(x)[0])/5, 0, 1)[:, None]
    head = body.names.index('head')
    w = w*np.where(j == head, 1, 1-tied)
    slot = np.where((j == head).any(1), (j == head).argmax(1), w.argmin(1))
    at = np.arange(len(x))
    j[at, slot] = head
    w[at, slot] = 0
    w[at, slot] = 1-w.sum(1)
    world = body.pose(body.poses['idle']['frames'][0])
    stripe = np.maximum(np.clip(1.5-np.abs(np.abs(mat[:, 0])-wide+8)/1.2, 0, 1), np.clip(1.4-np.abs(np.abs(mat[:, 0])-wide+3.5)/.6, 0, 1))
    stripe = np.maximum(stripe, np.clip(1.4-np.abs(mat[:, 1]-back+5)/1.2, 0, 1))
    return dict(stand=x, bind=body.skin(world, x, j, w, inverse=True), faces=faces, uv=mat[:, :2]/12., joints=j, weights=w,
                color=np.stack([stripe, np.zeros(len(x)), np.zeros(len(x))], 1))


def tuck(body, d, over, world, size, report=print):
    """Bring in whatever part of the tunic would show through the outside of the veil."""
    v, f = over['stand'], over['faces']
    c = np.cross(v[f[:, 1]]-v[f[:, 0]], v[f[:, 2]]-v[f[:, 0]])
    n = np.zeros_like(v)
    for k in range(3):
        np.add.at(n, f[:, k], c)
    # The sheet was laid flat, wound with its faces to the ground.
    n /= -np.maximum(np.linalg.norm(n, axis=1, keepdims=True), 1e-9)
    edge = (np.abs(over['uv'][:, 0]*12) > size[0]-1.5) | (over['uv'][:, 1]*12 < 1.5-size[1]) | (over['uv'][:, 1]*12 > size[2]-1.5)
    link, x = smoother(len(d['stand']), d['faces'], d['seams']), d['stand'].copy()
    for turn in range(6):
        far, q = cKDTree(v).query(x)
        out = ((x-v[q])*n[q]).sum(1)
        push = np.where((out > -.7) & (far < 9.) & ~edge[q], -.7-out, 0)[:, None]*n[q]
        for _ in range(3):
            wide = link@push
            push = np.where((np.linalg.norm(wide, axis=1) > np.linalg.norm(push, axis=1))[:, None], wide, push)
        x += .7*push
    much = np.linalg.norm(x-d['stand'], axis=1, keepdims=True)
    x = d['stand']+(x-d['stand'])*np.minimum(1, 4/np.maximum(much, 1e-6))
    change = body.skin(world, x, d['joints'], d['weights'], inverse=True)-body.skin(world, d['stand'], d['joints'], d['weights'], inverse=True)
    change[d['seams']] = change[d['seams']].mean(1, keepdims=True)
    report('tucked', int((np.linalg.norm(change, axis=1) > .3).sum()), 'points, most', round(float(np.linalg.norm(change, axis=1).max()), 1), 'cm')
    d['bind'], d['stand'] = d['bind']+change, x
    d['moving'] = d['moving']+change
    # A sleeve that is reaching out has left the veil behind.
    for k, (s, _, _) in enumerate(d['places']):
        arm = [i for i, m in enumerate(body.names) if m.startswith(('upperarm', 'lowerarm')) and m.endswith('_'+'lr'[int(s)])]
        d['reach'][k] += change*(1-np.clip((d['weights']*np.isin(d['joints'], arm)).sum(1, keepdims=True)*2, 0, 1))


def ribbon(rings, closed=True):
    """Faces and texture coordinates for a strip of rings, each the same length."""
    rows, n = len(rings), len(rings[0])
    x = np.concatenate(rings)
    f = []
    for r in range(rows-1):
        for q in range(n if closed else n-1):
            a, b = r*n+q, r*n+(q+1) % n
            f += [(a, b, b+n), (a, b+n, a+n)]
    along = np.arange(n)/n
    uv = np.array([(k*2., r/max(1, rows-1)*.12) for r in range(rows) for k in along])
    return x, np.array(f), uv


def smooth(r, times=3):
    for _ in range(times):
        r = .25*np.roll(r, 1)+.5*r+.25*np.roll(r, -1)
    return r


def belt(x, waist, band):
    """A folded wool sash, wound over the gathered cloth and tied off centre."""
    n = 128
    near = x[band]
    c = .5*(np.quantile(near[:, :2], .02, axis=0)+np.quantile(near[:, :2], .98, axis=0))
    ang = np.arctan2(near[:, 1]-c[1], near[:, 0]-c[0])
    rad = np.linalg.norm(near[:, :2]-c, axis=1)
    h = np.linspace(-np.pi, np.pi, n, endpoint=False)
    r = np.array([np.quantile(rad[np.abs(np.angle(np.exp(1j*(ang-k)))) < .12], .8) for k in h])
    r = smooth(r, 4)
    rng = np.random.default_rng(7)
    sag = smooth(rng.normal(0, 1.6, n), 14)
    rows = []
    # Three turns lie over each other, so the profile has ridges, not one flat strap.
    for z, out in ((-3.1, -.5), (-2.9, .45), (-2.0, .85), (-1.1, .55), (-.8, .8), (.1, 1.1), (1.0, .75), (1.3, .9), (2.2, .95), (3., .4), (3.2, -.6)):
        wander = smooth(rng.normal(0, .5, n), 9)
        R = r+out+wander*.6
        rows.append(np.stack([c[0]+R*np.cos(h), c[1]+R*np.sin(h), waist+z+sag*.6+wander], 1))
    parts = [ribbon(rows)]
    at = int(n*.80)
    p0, away = rows[5][at], np.array([np.cos(h[at]), np.sin(h[at]), 0.])
    side = np.array([-away[1], away[0], 0.])
    knot = []
    for t in np.linspace(0, np.pi, 9):
        q = np.linspace(0, 2*np.pi, 20, endpoint=False)
        knot.append(p0+away*.9+np.outer(2.1*np.sin(t)*np.cos(q)*(1+.13*np.cos(3*q)), side)+np.outer(1.5*np.sin(t)*np.sin(q), away)+np.array([0, 0, 2.4*np.cos(t)]))
    parts.append(ribbon(knot))
    for lean, length in ((-.16, 21.), (.10, 16.5)):
        strip = []
        for k in np.linspace(0, 1, 16):
            mid = p0+away*(1.5+.9*np.sin(k*2.6))+side*(lean*length*k+.35*np.sin(k*7))-np.array([0, 0, 1.+length*k])
            w = 1.1+1.0*min(1, k*2.2)
            strip.append(np.array([mid+side*w*a+away*(.28*np.cos(a*4.5+k*3)) for a in np.linspace(-1, 1, 9)]))
        parts.append(ribbon(strip, False))
    return parts


def sandals(body):
    """Leather soles cut to each foot, with an instep, toe and ankle strap."""
    from scipy.spatial import ConvexHull
    p, parts = body.points, []

    def outline(flat, n, grow):
        hull = flat[ConvexHull(flat).vertices]
        c = hull.mean(0)
        edge = np.vstack([hull, hull[:1]])
        fine = np.concatenate([edge[i]+(edge[i+1]-edge[i])*np.linspace(0, 1, 40, endpoint=False)[:, None] for i in range(len(hull))])
        ang, rad = np.arctan2(*(fine-c).T[::-1]), np.linalg.norm(fine-c, axis=1)
        h = np.linspace(-np.pi, np.pi, n, endpoint=False)
        order = np.argsort(ang)
        r = smooth(np.interp(h, ang[order], rad[order], period=2*np.pi), 2)+grow
        return c+np.stack([r*np.cos(h), r*np.sin(h)], 1), c

    for s in (1, -1):
        foot = p[(p[:, 0]*s > 0) & (p[:, 2] < 16)]
        low = foot[foot[:, 2] < 4.5]
        edge, c = outline(low[:, :2], 72, .35)
        at = lambda k, z: np.column_stack([c+(edge-c)*k, np.full(72, z)])
        parts.append(ribbon([at(.01, .22), at(.95, .22), at(1., .05), at(1.01, -.6), at(1., -1.15), at(.95, -1.3), at(.01, -1.3)]))
        heel, toe = low[low[:, 1] < low[:, 1].min()+3].mean(0), low[low[:, 1] > low[:, 1].max()-5].mean(0)
        fwd = toe-heel
        fwd[2] = 0
        length = np.linalg.norm(fwd)
        fwd /= length
        for along, height, tilt, wide in ((.70, 0, .10, 1.5), (.56, 0, .16, 1.4), (.13, 8.6, 1.50, 1.2)):
            nrm = fwd*np.cos(tilt)+np.array([0, 0, 1.])*np.sin(tilt)
            o = heel+fwd*length*along
            o[2] = height or 1.
            up = np.cross(nrm, np.cross([0, 0, 1.] if tilt < 1.2 else fwd, nrm))
            up /= np.linalg.norm(up)
            across = np.cross(up, nrm)
            d = (foot-o)@nrm
            cutout = foot[np.abs(d) < 1.]-o
            flat = np.stack([cutout@across, cutout@up], 1)
            if tilt > 1.2:
                flat = flat[np.linalg.norm(flat-np.median(flat, 0), axis=1) < 9.]
            rings = []
            for off, grow in ((-1., -.05), (-.92, .30), (0, .36), (.92, .30), (1., -.05)):
                e, _ = outline(flat, 56, grow)
                rings.append(o+nrm*off*wide*.5+np.outer(e[:, 0], across)+np.outer(e[:, 1], up))
            parts.append(ribbon(rings))
    return parts


def join(parts):
    x, f, uv, n = [], [], [], 0
    for a, b, c in parts:
        x.append(a); f.append(b+n); uv.append(c); n += len(a)
    return np.vstack(x), np.vstack(f), np.vstack(uv)


def bound(body, x, posed, count=6):
    d, k = cKDTree(posed).query(x, k=count)
    s = 1/(d+.3)
    s /= s.sum(1, keepdims=True)
    full = np.zeros((len(x), len(body.names)))
    for q in range(count):
        np.add.at(full, (np.arange(len(x))[:, None], body.j[k[:, q]]), s[:, q, None]*body.w[k[:, q]])
    j = np.argsort(-full, 1)[:, :8]
    w = np.take_along_axis(full, j, 1)
    return j, w/w.sum(1, keepdims=True)


def weld(faces, seams, n):
    """Sewn edges share their points, so light runs smoothly over the seam."""
    to = np.arange(n)
    for a, b in seams:
        to[to == to[b]] = to[a]
    faces = to[faces]
    faces = faces[(faces[:, 0] != faces[:, 1]) & (faces[:, 1] != faces[:, 2]) & (faces[:, 0] != faces[:, 2])]
    keep = np.unique(faces)
    new = np.zeros(n, int)
    new[keep] = np.arange(len(keep))
    return new[faces], keep


def dress(name='salter'):
    body = Body(name)
    d = dict(np.load(GAME/f'ArtSource/Villager/{name}_tunic.npz'))
    world = body.pose(body.poses['idle']['frames'][0])
    out = {}
    # Her reaching sleeve bunched into points at the cuff.
    if len(d['reach']) and 'even' in STYLE[name]:
        link = smoother(len(d['bind']), d['faces'], d['seams'])
        for shape in d['reach']:
            change = shape-d['bind']
            for _ in range(STYLE[name]['even']):
                change = link@change
            shape[:] = d['bind']+change
        # Evening them let her skin through under the arm. Ease the cloth back over it at every reach.
        under, at = limbs(body), {s: np.where(d['places'][:, 0] == i)[0] for i, s in enumerate('lr')}
        for turn in range(3):
            deepest = 0.
            for row in body.worked[turn::4]:
                world = body.pose({n: dict(p=q[:3], q=q[3:]) for n, q in zip(body.names, row)})
                m = np.zeros(len(d['places']))
                for s in 'lr':
                    m[at[s]] = share(aim(body, world, s), d['places'][at[s], 1:])
                rest = d['bind']+np.tensordot(m, d['reach']-d['bind'], 1)
                y, posed = body.skin(world, rest, d['joints'], d['weights']), body.skin(world)
                q = under[cKDTree(posed[under]).query(y)[1]]
                normal = body.normals(posed)[q]
                far = ((y-posed[q])*normal).sum(1)
                push = np.where((far < .7) & (far > -1.6), .7-far, 0)[:, None]*normal
                deepest = max(deepest, float(np.linalg.norm(push, axis=1).max()))
                for _ in range(4):
                    wide = link@push
                    push = np.where((np.linalg.norm(wide, axis=1) > np.linalg.norm(push, axis=1))[:, None], wide, push)
                move = body.skin(world, y+push, d['joints'], d['weights'], inverse=True)-rest
                d['reach'] += np.multiply.outer(m/max((m*m).sum(), .3), move)
            print('skin past the sleeve', round(deepest-.7, 2), 'cm')
    x, f, uv = join(belt(d['stand'], float(d['waist']), d['band']))
    # The sash moves with the cloth it is tied over, so the two never cross.
    tied = np.where(d['band'])[0]
    k = tied[cKDTree(d['stand'][tied]).query(x)[1]]
    j, w = d['joints'][k], d['weights'][k]
    out['belt'] = dict(stand=x, bind=body.skin(world, x, j, w, inverse=True), faces=f, uv=uv, joints=j, weights=w)
    x, f, uv = join(sandals(body))
    j, w = bound(body, x, body.points)
    out['sandals'] = dict(stand=body.skin(world, x, j, w), bind=x, faces=f, uv=uv, joints=j, weights=w)
    f, keep = weld(d['faces'], d['seams'], len(d['bind']))
    m = d['mat'][keep]
    # Woven stripes run over each shoulder. The hem carries dust from the road.
    a, z, grain = np.abs(m[:, 0]), m[:, 1], np.random.default_rng(3).random(len(m))
    stripe = np.clip(1.6-np.abs(a-14.)/.9, 0, 1)
    dust = np.clip((z-z.max()+39)/26, 0, 1)**1.6*(.55+.45*grain)
    if 'hair' in STYLE[name]:
        out['veil'] = veil(body, d, name)
        tuck(body, d, out['veil'], world, VEIL[name])
    out['tunic'] = dict(stand=d['stand'][keep], bind=d['bind'][keep], faces=f, uv=m[:, :2]/12., joints=d['joints'][keep],
                        weights=d['weights'][keep], color=np.stack([stripe, dust, np.zeros(len(m))], 1))
    save = {p: dict(points=q['bind'].round(4).tolist(), faces=q['faces'].tolist(), uv=q['uv'].round(5).tolist(),
                    color=q['color'].round(3).tolist() if 'color' in q else [],
                    weights=[[[int(b), round(float(v), 5)] for b, v in zip(jj, ww) if v > .002] for jj, ww in zip(q['joints'], q['weights'])])
            for p, q in out.items()}
    save['bones'] = body.names
    save['steps'] = [(m[keep]).round(3).tolist() for m in d['moving']]
    if len(d['reach']):
        save['works'] = [k[keep].round(3).tolist() for k in d['reach']]
        save['places'] = [f"Reach{'LR'[int(s)]}_{round(a*100)}_{round(b*100)}" for s, a, b in d['places']]
    (GAME/f'ArtSource/Villager/{name}_dress.json').write_text(json.dumps(save))
    out.pop('tunic')
    for part, data in out.items():
        np.savez(GAME/f'ArtSource/Villager/{name}_{part}.npz', **data)
    return d, out


if __name__ == '__main__':
    who = next((a for a in sys.argv[1:] if not a.startswith('-')), 'salter')
    if '--dress' not in sys.argv:
        drape(who)
    dress(who)
