"""Arbel's rock face, built in front of the smooth slope the terrain has there: a sheer drop, the narrow ledge, the caves and the brow.

Called by capernaum_landmarks.py. Pieces are in their own space; Unreal/Saved/Capernaum/arbel.json says where they go, in map metres.
"""
import json
import math
from pathlib import Path
import numpy as np
from PIL import Image
from scipy import ndimage
import capernaum_kit as K

root = Path(__file__).resolve().parents[1]
src = root/'ArtSource/LakeRegion'
STEP, LONG = .2, 8.                                # metres between points, and along one piece
ROCK = np.array((.330, .262, .180))
CAVES = [(34, 3.0, 2.3, 5.0), (62, 2.6, 2.1, 4.5), (92, 5.4, 3.0, 8.0), (121, 2.8, 2.2, 5.0), (150, 2.4, 2.0, 4.5)]       # metres along, chamber's half width, height, depth


def face():
    """The middle of the marked band from east to west, and at each step the way down, the toe, the brow and the slope behind."""
    land = (np.fromfile(src/'heightmap.r16', '<u2').reshape(3151, 2269).astype(float)-6483)*.00171875
    mark = np.array(Image.open(src/'cliff_mask_arbel.png').convert('L')) > 127
    y0, x0 = 1340, 60; z = ndimage.gaussian_filter(land, 1.2); m = mark[y0:1500, x0:340]; inner = ndimage.distance_transform_edt(m)
    xs = np.arange(x0+30, 340); ang = np.linspace(math.radians(-32), math.radians(-176), 240); c = np.array((262., 1440.)); pts = []
    for x in np.arange(306, 88, -1.):              # the deepest point of the band above each x, then smoothed
        col = inner[:, int(x)-x0]
        if col.max() > 1: pts.append((x, y0+float(np.average(np.arange(len(col)), weights=col**3))))
    p = np.array(pts); p = np.stack([ndimage.gaussian_filter1d(p[:, k], 5, mode='nearest') for k in (0, 1)], -1)
    s = np.r_[0, np.cumsum(np.hypot(*np.diff(p, axis=0).T))]; S = np.arange(0, s[-1], STEP); p = np.stack([np.interp(S, s, p[:, k]) for k in (0, 1)], -1)
    d = np.gradient(p, axis=0); d /= np.hypot(*d.T)[:, None]; d = np.stack([ndimage.gaussian_filter1d(d[:, k], 20, mode='nearest') for k in (0, 1)], -1); d /= np.hypot(*d.T)[:, None]
    n = np.stack([-d[:, 1], d[:, 0]], -1); t = np.arange(-26, 26.01, .25)
    q = p[:, None]+n[:, None]*t[None, :, None]; g = ndimage.map_coordinates(land, [q[..., 1], q[..., 0]], order=1, mode='nearest'); on = ndimage.map_coordinates(mark.astype(float), [q[..., 1], q[..., 0]], order=1) > .5
    assert g[len(g)//2, 0] > g[len(g)//2, -1], 'the face looks the wrong way'
    ease = lambda v, k=30: ndimage.gaussian_filter1d(v, k, mode='nearest')
    out = ease(np.array([t[o].max() if o.any() else 0 for o in on])); back = ease(np.array([t[o].min() if o.any() else 0 for o in on]))
    at = lambda v: np.array([np.interp(a, t, row) for a, row in zip(v, g)])
    return S, p, n, d, t, g, out, back, ease(at(out)), ease(at(back))


def path(S, toe, top):
    """The ledge starts at the foot of the face, where the Arbel track ends, and climbs to three fifths of its height."""
    high = ndimage.gaussian_filter1d(toe+(top-toe)*.60, 40, mode='nearest'); k = K.smooth(3, 33, S); return ndimage.gaussian_filter1d((toe+.15)*(1-k)+high*k, 8, mode='nearest')


def hollows():
    """The ground to take away behind the face, one patch for each cave: its corners in map metres, and the height to cut to."""
    S, p, n, d, t, g, out, back, toe, top = face(); ledge = path(S, toe, top); cut = []
    for at, w, h, deep in CAVES:
        i = int(at/STEP); f = p[i]+n[i]*out[i]; cut.append(([(f+d[i]*u*(w+1.6)+n[i]*v).tolist() for u, v in ((-1, .2), (1, .2), (1, -deep-4.2), (-1, -deep-4.2))], float(ledge[i])-1.))
        print(f'  cave at {at} m: brow {top[i]-ledge[i]:.1f} m over the ledge, rock {out[i]-back[i]:.1f} m deep, ledge {ledge[i]:.1f} m')
    return cut


def build():
    S, p, n, d, t, g, out, back, toe, top = face(); ns = len(S); placed = []
    e = K.smooth(0, 7, S)*K.smooth(0, 16, S[-1]-S); ledge = path(S, toe, top)
    down = np.maximum.accumulate(g[:, ::-1], axis=1)[:, ::-1]          # heights falling steadily outward
    ground = lambda i, z: np.interp(z, down[i, ::-1]+np.arange(len(t))*1e-6, t[::-1])
    parts = [(210, 'low'), (13, 'ledge'), (104, 'high'), (9, 'brow'), (62, 'cap')]; nv = sum(c for c, _ in parts); P, T, Z, kind = (np.zeros((nv, ns)) for _ in range(4)); r0 = 0
    for k, (c, name) in enumerate(parts):
        v = np.linspace(0, 1, c, endpoint=name == 'cap')[:, None]; lean = out+.3
        T[r0:r0+c], Z[r0:r0+c] = dict(low=(lean+.9*(1-v), toe-2+(ledge-toe+2)*v), ledge=(lean-2.4*v, ledge+0*v), high=(lean-2.4-1.5*v, ledge+(top-1.2-ledge)*v), brow=(lean-3.9-1.6*np.sin(v*math.pi/2), top-1.2+1.6*(1-np.cos(v*math.pi/2))), cap=(lean-5.5+(back-1.6-lean+5.5)*v, top+.4-1.5*np.clip(v-.7, 0, 1)/.3))[name]
        kind[r0:r0+c] = k; r0 += c
    q = np.stack([np.broadcast_to(S, Z.shape), Z], -1)
    warp = Z+1.6*(K.noise(np.stack([q[..., 0]/16, Z/22], -1)+30, 3)-.5); bed = warp/1.7; f = bed-np.floor(bed); shelf = np.where(f < .70, f*.28, .196*(1-(f-.70)/.30)); each = K.noise(np.stack([np.floor(bed)*3.7, q[..., 0]/7], -1)+60, 4)
    big = K.noise(np.stack([q[..., 0]/13, Z/11], -1)+10, 5)-.5; mid = K.noise(np.stack([q[..., 0]/3.6, Z/2.4], -1)+15, 6)-.5; fine = K.noise(np.stack([q[..., 0]/.8, Z/.55], -1)+25, 7)-.5
    joint = K.smooth(.045, 0, abs(K.noise(np.stack([q[..., 0]/4.2, Z/26], -1)+45, 8)-.5)); push = 3.4*big+1.3*mid+.34*fine+1.2*(each-.5)+1.1*shelf-1.0*joint
    walk = (kind == 1) | (kind == 4); calm = np.ones_like(Z)
    for at, w, h, _ in CAVES: calm *= 1-K.smooth(w+1.6, w+.3, abs(q[..., 0]-at))*K.smooth(h+2.2, h+.6, Z-ledge)*(Z > ledge-.6)
    lip = np.interp(np.arange(nv), [210-22, 210, 223, 223+14], [1, .0, .0, 1])[:, None]      # the rock comes back to its line at the ledge, so the way along stays wide
    T += np.where(walk, 0, push*calm*lip); Z += np.where(walk, .16*fine+.10*mid, .25*mid*lip)
    G = np.stack([ground(i, Z[:, i]) for i in range(ns)], -1); G = np.minimum(G, out+2.4); T = np.where(kind < 3, np.maximum(T, G+.12), T); T = T*e+(1-e)*(G-1.6); Z -= (1-e)*np.where(kind >= 3, 1.6, 0)
    W = np.stack([p[:, 0]+n[:, 0]*T, p[:, 1]+n[:, 1]*T, Z], -1)
    N = np.cross(np.gradient(W, axis=1), np.gradient(W, axis=0)); N /= np.maximum(np.linalg.norm(N, axis=-1, keepdims=True), 1e-9); up = np.stack([np.broadcast_to(n[:, 0], Z.shape), np.broadcast_to(n[:, 1], Z.shape), 0*Z+.4], -1); N *= np.sign((N*up).sum(-1).mean())
    stain = K.smooth(.52, .78, K.noise(np.stack([q[..., 0]/1.3, Z/17], -1)+80, 9)); rust = K.smooth(.5, .8, K.noise(np.stack([q[..., 0]/9, Z/6], -1)+90, 10)); tone = .62+.55*(fine+.5)+.30*(each-.5)-.45*joint
    col = ROCK*tone[..., None]*(1-.42*stain[..., None])*(1+rust[..., None]*np.array((.16, -.04, -.20))); col = np.where((N[..., 2:3] > .72), col*np.array((.80, .84, .62)), col)
    keep = np.ones((nv-1, ns-1), bool); hole = np.zeros_like(Z, bool)
    for at, w, h, _ in CAVES: m = min(1.15+.12*w, w*.62)*1.5; hole |= (kind == 2) & (abs(q[..., 0]-at) < m) & (Z-ledge < h*1.08*np.sqrt(np.clip(1-(abs(q[..., 0]-at)/m)**3, 0, 1)))
    keep &= ~(hole[:-1, :-1] | hole[1:, :-1] | hole[:-1, 1:] | hole[1:, 1:])
    uv = np.stack([np.broadcast_to(S, Z.shape), np.r_[0, np.cumsum(np.linalg.norm(np.diff(W, axis=0), axis=-1).mean(1))][:, None].repeat(ns, 1)], -1)

    def frame(i): return p[i]+n[i]*out[i], math.atan2(d[i, 1], d[i, 0])
    def local(v, at, th, z): c, s = math.cos(th), math.sin(th); x, y = v[..., 0]-at[0], v[..., 1]-at[1]; return np.stack([x*c+y*s, -x*s+y*c, v[..., 2]-z], -1)
    def turned(v, th): c, s = math.cos(th), math.sin(th); return np.stack([v[..., 0]*c+v[..., 1]*s, -v[..., 0]*s+v[..., 1]*c, v[..., 2]], -1)
    each_ = int(LONG/STEP); count = 0
    for k in range(math.ceil((ns-1)/each_)):
        a, b = k*each_, min((k+1)*each_, ns-1)
        if b-a < 3: continue
        i = (a+b)//2; at, th = frame(i); z = float(ledge[i]); m = K.Mesh(); c = b-a+1; idx = np.arange(nv*c).reshape(nv, c); A, B, D, E = idx[:-1, :-1], idx[:-1, 1:], idx[1:, :-1], idx[1:, 1:]
        tri = np.stack([np.stack([A, B, E], -1), np.stack([A, E, D], -1)], 2)[keep[:, a:b]].reshape(-1, 3); cut = np.s_[:, a:b+1]
        m.put(local(W[cut], at, th, z), turned(N[cut], th), uv[cut], col[cut], tri, 'Stone')
        j = a
        while j < b:                               # solid in lengths of up to four metres, shorter where the ledge climbs
            o = min(j+int(np.clip(.24/max(abs(ledge[min(j+1, ns-1)]-ledge[j]), 1e-4), 2, 5 if any(abs(S[j]-c[0]) < c[1]+5 for c in CAVES) else 20)), b); w = (j+o)//2; j, j0 = o, j
            if e[w] < .35: continue
            x = sorted(local(np.array([[*(p[v]+n[v]*(out[v]-1)), 0] for v in (j0, o)]), at, th, 0)[:, 0]); x = [x[0]-.25, x[1]+.25]; y = lambda off: float(local(np.array([*(p[w]+n[w]*off), 0]), at, th, 0)[1]); L = float(ledge[w])-z
            over = [h for g_, cw, h, _ in CAVES if abs(S[w]-g_) < cw+.45]
            m.blocks.append(((x[0], y(back[w]-1), float(toe[w])-z-2), (x[1], y(out[w]+.35), L)))
            m.blocks.append(((x[0], y(back[w]-1.5), L+(max(over)+.25 if over else 0)), (x[1], y(out[w]-2.6), float(top[w])-z+.35)))
        name = f'Arbel{k}'; m.write(name); placed.append([name, *at, z, math.degrees(th)]); count += 1
    for k, (at_, w, h, deep) in enumerate(CAVES): cave(k, w, h, deep, int(at_/STEP), S, p, n, out, ledge, frame, placed)
    walkway = [[*(p[i]+n[i]*(out[i]-.9)), float(ledge[i])] for i in range(0, ns, 10) if e[i] > .3]
    (K.OUT/'arbel.json').write_text(json.dumps(dict(pieces=placed, ledge=walkway, toe=[[*(p[i]+n[i]*(out[i]+1.5)), float(toe[i])] for i in range(0, ns, 5) if e[i] > .4], brow=[[*(p[i]+n[i]*(out[i]-6)), float(top[i])+.4, *n[i]] for i in range(0, ns, 10) if e[i] > .6],
                                                    caves=[[*(p[int(c[0]/STEP)]+n[int(c[0]/STEP)]*(out[int(c[0]/STEP)]-2.1)), float(ledge[int(c[0]/STEP)]), math.degrees(frame(int(c[0]/STEP))[1]), *c[1:]] for c in CAVES])))
    print(f'CHECK Arbel {S[-1]:.0f} m of cliff in {count} pieces and {len(CAVES)} caves; toe {toe.min():.0f} to {toe.max():.0f} m, brow {top.min():.0f} to {top.max():.0f} m')


def cave(k, w, h, deep, i, S, p, n, out, ledge, frame, placed):
    """A chamber behind the ledge. x runs along the cliff, y out of it; the mouth is at y = 0."""
    m, z = K.Mesh(), float(ledge[i]); at, th = frame(i); at = at-n[i]*2.1; mouth = min(1.15+.12*w, w*.62)
    v, a = np.meshgrid(np.r_[-1, -.66, -.33, np.linspace(0, 1, 74)], np.linspace(0, math.pi, 90), indexing='ij'); rim = np.clip(-v, 0, 1); v = np.clip(v, 0, 1); grow = K.smooth(0, .30, v); wide = (mouth*1.12+(w-mouth*1.12)*grow)*(1+.75*rim); tall = h*(.84+.26*grow)*(1+.55*rim); close = np.sqrt(np.clip(1-(np.clip(v-.62, 0, 1)/.38)**2.4, 0, 1))
    pw = lambda x, q: np.sign(x)*abs(x)**q
    q = np.stack([(v-rim*.1)*7+20, a*3+20], -1); rough = .22*(K.noise(q*.9, 21+k)-.5)+.08*(K.noise(q*3.4, 22+k)-.5); ring = 1+rough*(.35+.65*K.smooth(0, .1, v))*2
    x = pw(np.cos(a), .72)*wide*(.25+.75*close)*ring; zz = pw(np.sin(a), .62)*tall*(.32+.68*close)*ring; y = .20+.10*rough-v*(deep+.20)-.42*rim**1.6-zz*1.5/14*(v < .05)
    soot = K.smooth(.35, 1., zz/h)*K.smooth(.05, .4, v); c = ROCK*(.52+.5*K.noise(q*2.2, 23))[..., None]*(1-.72*soot)[..., None]; m.grid(np.stack([x, y, zz-.02], -1), 'Stone', c, ('to', (0, -deep*.5, h*.4))); m.grid(np.stack([x*np.where(rim > 0, 1, 1.02), y-.06*(rim > 0), zz*np.where(rim > 0, 1, 1.02)], -1), 'Stone', c*.8, ('from', (0, -deep*.5, h*.4)))
    x, y = np.meshgrid(np.linspace(-1, 1, 70), np.linspace(.5, -deep-.05, 80)); half = np.interp(-y, (-.5, 0, deep*.25, deep*.7, deep), (mouth*1.4, mouth*1.4, w*1.3, w*1.3, w*.8)); u = np.stack([x*half+20, y+20], -1); nn = K.noise(u*1.3, 24)
    m.grid(np.stack([x*half, y, .04+.07*(nn-.5)*K.smooth(.4, -.4, y)], -1), 'Earth', np.array((.235, .185, .125))*(.6+.7*nn)[..., None], (0, 0, 1))
    x, zz = np.meshgrid(np.linspace(-1, 1, 60), np.linspace(0, 1, 40)); m.grid(np.stack([x*w*.36, -deep+.10*np.sin(x*4+zz*3), zz*h*.62], -1), 'Stone', ROCK*.32*(.8+.4*K.noise(np.stack([x*4+20, zz*4+20], -1), 25))[..., None], (0, 1, 0))
    for s in (-1, 1): m.blocks += [((min(s*(w-.1), s*(w+.8)), -deep-.6, 0), (max(s*(w-.1), s*(w+.8)), -.5, h+.3)), ((min(s*mouth, s*(w+.8)), -.95, 0), (max(s*mouth, s*(w+.8)), -.35, h+.3))]
    m.blocks.append(((-w-.5, -deep-1., 0), (w+.5, -deep+.35, h+.3))); m.write(f'ArbelCave{k}'); placed.append([f'ArbelCave{k}', *at, z, math.degrees(th)])


if __name__ == '__main__':
    build()
