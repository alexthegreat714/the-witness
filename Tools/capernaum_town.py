"""Put Capernaum together from its kit: every house's rooms, yard and roof, then the harbor, market, synagogue site and edges.

Run after capernaum_plan.py, magdala_plan.py, villages_plan.py, tiberias_plan.py, hippos_plan.py, wilds_plan.py, lake_region_data.py and capernaum_kit.py. Writes Unreal/Saved/Capernaum/town.json,
or one named for the town it is given (run Capernaum's first).
"""
import json
import math
import time
import sys
from collections import defaultdict
from pathlib import Path
import numpy as np
import capernaum_kit as K
import capernaum_plan_kit as P

root = Path(__file__).resolve().parents[1]
NAME = sys.argv[1] if len(sys.argv) > 1 and sys.argv[1] in P.PLACES else 'capernaum'
P.use(NAME)
plan = json.loads((root/f'Unreal/Saved/LakeRegion/{NAME}.json').read_text())
raw = np.fromfile(root/'Unreal/Saved/LakeRegion/height.r16', '<u2')
land = (raw.reshape(3151, 2269).astype(float)-6483)*.00171875
OUT = K.OUT
places = defaultdict(list)                         # piece name -> [x, y, z, yaw, scale x, y, z] in centimetres
rng = np.random.default_rng(61)


def height(x, y):
    x, y = min(max(x, 0), 2267.9), min(max(y, 0), 3149.9); i, j = int(math.floor(x)), int(math.floor(y)); u, v = x-i, y-j
    return (land[j, i]*(1-u)+land[j, i+1]*u)*(1-v)+(land[j+1, i]*(1-u)+land[j+1, i+1]*u)*v


def put(name, x, y, z, yaw=0., s=(1, 1, 1)):
    s = (s, s, s) if isinstance(s, (int, float)) else s
    places[name].append([round(x*100, 1), round(y*100, 1), round(z*100, 1), round(yaw % 360, 2), *(round(float(v), 4) for v in s)])


def town(name, a, b, yaw=0., z=None, s=(1, 1, 1), lift=0.):
    """yaw is measured from the shore's own direction, turning inland."""
    x, y = P.ground(a, b)
    put(name, x, y, height(x, y)+lift if z is None else z, -(P.TURN+yaw), s)


def paved(p, d, t):
    """A length of paved street, tilted to run on from the last one."""
    at = lambda k: height(*P.ground(*(p+d*k))); a, b = at(-1.3), at(1.3); town('Cardo', *p, t+90, (a+b)/2+max(at(0)-(a+b)/2, 0)+.02)
    q = places['Cardo'][-1]; (x0, y0), (x1, y1) = P.ground(*p), P.ground(*(p+d)); w = math.radians(q[3]); along = -(x1-x0)*math.sin(w)+(y1-y0)*math.cos(w)
    q += [0, round(-math.degrees(math.atan((b-a)/2.6))*(1 if along > 0 else -1), 2)]


# Rooms as x0, x1, y0, y1 on the walls' middle lines, X across and Y toward the street door. Then the stair (x, foot y, top y) and the street door's x.
def rooms(kind):
    w, d = P.KIT[kind]; X, Y = w/2-.3, d/2-.3
    if kind == 'A':
        b = -Y+4.6
        return X, Y, [(-X, -2.9, -Y, b), (-2.9, 3.1, -Y, b), (3.1, X, -Y, b), (-X, -5.3, b, -.7), (-X, -5.3, -.7, 4.9), (-X, -5.3, 4.9, Y)], (X-.78, b+4.3, b), 2.3
    if kind == 'B':
        b = -Y+4.6
        return X, Y, [(-X, -3.2, -Y, b), (-3.2, 2.9, -Y, b), (2.9, X, -Y, b), (-X, -5.4, b, -.8), (-X, -5.4, -.8, 5.2), (-X, -5.4, 5.2, Y), (5.3, X, -1.1, 4.8), (5.3, X, 4.8, Y)], (X-.78, b+4.3, b), 0.
    if kind == 'C':
        b = -Y+4.5
        return X, Y, [(-X, -3.2, -Y, b), (-3.2, 3.0, -Y, b), (3.0, X, -Y, b), (-X, -5.6, b, -.6), (-X, -2.6, -.6, 4.1), (-.3, 4.6, -.6, 4.1), (4.6, X, -.6, 4.1), (-X, -5.4, 4.1, Y)], (X-.78, b+4.3, b), 2.6
    if kind == 'D':
        b = -Y+4.5
        return X, Y, [(-X, -1.9, -Y, b), (-1.9, 2.7, -Y, b), (2.7, X, -Y, b)], (X-.78, b+4.3, b), -1.2
    if kind == 'E':                                # a town house, tight between its neighbours
        b = -Y+4.2
        return X, Y, [(-X, .3, -Y, b), (.3, X, -Y, b)], (X-.78, b+4.3, b), -1.2
    if kind == 'simon':
        return X, Y, [(-4.8, 2.2, 8.5, Y), (2.2, X, 8.5, Y), (5., X, 2.6, 8.5), (-1.4, 4.2, -2.4, 2.6), (4.2, X, -2.4, 2.6), (-X, -5.2, -7.2, -1.7), (5.3, X, -8.2, -2.4)], (-X+.78, 2.6, -1.7), -7.3
    if kind == 'family':
        return X, Y, [(-X, -1.4, 5.5, Y), (1.6, X, 5.5, Y), (4.1, X, .2, 5.5), (1.6, X, -6.4, .2)], (-X+.78, 1.2, 5.5), .1
    if kind == 'avtalion':
        b = -Y+5.0
        return X, Y, [(-X, -5.4, -Y, b), (-5.4, .6, -Y, b), (.6, 6.4, -Y, b), (6.4, X, -Y, b), (-X, -7.1, b, -2.6), (-X, -7.1, -2.6, 3.4), (-X, -7.1, 3.4, 9.6), (7.0, X, -3.2, 2.4), (7.0, X, 2.4, 9.6),
                      (-X, -6.2, 9.6, Y), (-6.2, -1.8, 9.6, Y), (1.4, 6.6, 9.6, Y), (6.6, X, 9.6, Y)], (X-.78, b+4.4, b), -.2
    if kind == 'centurion':                        # rooms round a colonnaded court
        b = -Y+5.4
        return X, Y, [(-X, -5., -Y, b), (-5., 5., -Y, b), (5., X, -Y, b), (-X, -7.6, b, -3.2), (-X, -7.6, -3.2, 3.), (-X, -7.6, 3., 9.2), (7.6, X, -3.2, 3.), (7.6, X, 3., 9.2),
                      (-X, -6.4, 9.2, Y), (-6.4, -1.8, 9.2, Y), (1.8, 6.4, 9.2, Y), (6.4, X, 9.2, Y)], (X-.78, b+4.4, b), 0.
    if kind == 'post':
        b = -Y+4.4
        return X, Y, [(-X, -2.9, -Y, b), (-2.9, 2.9, -Y, b), (2.9, X, -Y, b), (-X, -4.6, b, 0.), (-X, -4.6, 0., 6.4), (-X, -2.2, 6.4, Y), (2.2, X, 6.4, Y)], (X-.78, b+4.3, b), 0.
    if kind == 'bath':                             # hot room, warm room, cold room, and a yard to exercise in
        return X, Y, [(-X, X, -Y, -4.4), (-X, .6, -4.4, 1.2), (.6, X, -4.4, 1.2)], None, 0.
    if kind == 'shed': return X, Y, [(-X, X, -Y, 1.2)], None, 0.
    if kind == 'saltshed': return X, Y, [(-X, X, -Y, 1.4)], None, 0.
    if kind == 'hall': return X, Y, [(-X, X, -Y, 4.3)], None, 0.
    if kind == 'mikveh': return X, Y, [(-X, X, -Y, 1.4)], None, 0.
    return X, Y, [(-X, 0., -Y, -2.6), (0., X, -Y, -2.6)], None, 1.6


def inside(R, x, y):
    for i, (a, b, c, d) in enumerate(R):
        if a < x < b and c < y < d: return i
    return -1


def layout(kind):
    X, Y, R, stair, gate = rooms(kind)
    xs = sorted({-X, X, *(v for r in R for v in r[:2])}); ys = sorted({-Y, Y, *(v for r in R for v in r[2:])})
    cell = lambda x, y: inside(R, x, y) if abs(x) < X and abs(y) < Y else -2
    walls = []
    for axis, lines, spans in ((0, ys, xs), (1, xs, ys)):
        for at in lines:
            run = None
            for a, b in zip(spans, spans[1:]):
                mid, e = (a+b)/2, .05
                lo = cell(mid, at-e) if axis == 0 else cell(at-e, mid); hi = cell(mid, at+e) if axis == 0 else cell(at+e, mid)
                same = lo == hi
                if run and not same and run[4:] == (lo, hi): run = (*run[:3], b, lo, hi)
                else:
                    if run: walls.append(run)
                    run = None if same else (axis, at, a, b, lo, hi)
            if run: walls.append(run)
    # A yard wall that meets a room partway is cut there, so a post can stand in the joint.
    ends = {(round(p, 3), round(q, 3)) for ax, at, a, b, *_ in walls for p, q in (((a, at), (b, at)) if ax == 0 else ((at, a), (at, b)))}
    out = []
    for ax, at, a, b, lo, hi in walls:
        cuts = sorted({a, b, *(q[ax] for q in ends if abs(q[1-ax]-at) < .01 and a+.01 < q[ax] < b-.01)})
        out += [(ax, at, p, q, lo, hi) for p, q in zip(cuts, cuts[1:])]
    return X, Y, R, stair, gate, out


def build_house(h):
    """List every piece of one house in its own space, then turn it onto its lot."""
    kind, rich = h['kind'], h['kind'] in ('avtalion', 'centurion', 'bath', 'hall', 'mikveh')
    X, Y, R, stair, gate, walls = layout(kind)
    L = 'L' if rich or h.get('fine') else 'M' if kind in 'ABCDE' and rng.random() < .3 else ''      # some are daubed with mud all over
    flip = -1 if h['mirror'] else 1
    yaw0 = -(P.TURN+h['turn'])+(180 if h['front'] > 0 else 0)
    gx, gy = P.ground(h['a'], h['b'])
    c, s = math.cos(math.radians(yaw0)), math.sin(math.radians(yaw0))

    def spot(x, y): x *= flip; return gx+x*c-y*s, gy+x*s+y*c
    def add(name, x, y, z=0., yaw=0., sc=(1, 1, 1)):
        px, py = spot(x, y)
        # A door leaf hangs from one end, so in a mirrored house it points the other way.
        put(name, px, py, h['level']+z, yaw0+(yaw if flip > 0 else 180-yaw if name == 'Door' else -yaw), sc)
    room = lambda i: i >= 0
    doors, clear = [], []
    # Every room opens on the yard; one that cannot opens on its neighbour.
    chosen = {}
    for i in range(len(R)):
        best = None
        for k, (ax, at, a, b, lo, hi) in enumerate(walls):
            if i not in (lo, hi) or b-a < 2.3: continue
            other = hi if lo == i else lo
            if other == -2: continue
            if stair and ax == 0 and abs(at-stair[2]) < .01 and a < stair[0] < b and b-a < 4: continue
            score = (b-a)+(100 if other == -1 else 0)
            if best is None or score > best[0]: best = score, k
        chosen.setdefault(best[1], []).append(i)
    posts = {}
    for k, (ax, at, a, b, lo, hi) in enumerate(walls):
        level = 2 if (room(lo) or room(hi)) and not (room(lo) and room(hi)) else 1 if room(lo) else 0
        if kind == 'simon' and ax == 0 and abs(at+Y) < .01:                # its lower yard is open to the lake, on a low wall with steps down to the beach
            n0 = max(1, round(b-a)); [add(f'Footing{rng.integers(3)}', a+(b-a)*(j+.5)/n0, at, .01, 180, ((b-a)/n0+.004, 1, 1)) for j in range(n0)]
            if a <= 1. < b:
                for j in range(math.ceil((h['level']-height(*spot(1., at-1.6))-.12)/.2)): [add('Step', 1.+x, at-.52-j*.32, -.02-j*.2) for x in (-1.44, 0, 1.44)]
            continue
        for q in (((a, at), (b, at)) if ax == 0 else ((at, a), (at, b))):
            q = round(q[0], 2), round(q[1], 2); posts[q] = max(posts.get(q, -1), {2: 2, 1: 1, 0: 0}[level])
        # The stone face looks away from the room.
        outward = 1 if room(lo) or (lo == -1 and hi == -2) else -1
        turn = {(0, 1): 0, (0, -1): 180, (1, 1): -90, (1, -1): 90}[ax, outward]
        items, a1, b1 = [], a+.25, b-.25
        if k in chosen:
            m = (a1+b1)/2
            if stair and ax == 0 and abs(at-stair[2]) < .01 and a < stair[0] < b: m = a1+1.0 if stair[0] > 0 else b1-1.0
            items.append((m, 1.6, 'Door'))
        if level == 0 and ax == 0 and abs(at-Y) < .01 and a < gate < b: items.append((min(max(gate, a1+.8), b1-.8), 1.6, 'Gate'))
        if level == 2 and -2 in (lo, hi) or level == 2 and rng.random() < .35:
            if stair and ax == 0 and abs(at-stair[2]) < .01 and a < stair[0] < b: pass
            elif b1-a1 > 2.4 and rng.random() < .7:
                at_ = a1+(b1-a1)*(.5 if k not in chosen else .16)
                if not any(abs(at_-i[0]) < 1.35 for i in items): items.append((max(at_, a1+.5), 1., 'Window'))
        if stair and level == 2 and ax == 0 and abs(at-stair[2]) < .01 and a < stair[0] < b: items.append((min(max(stair[0], a1+.5), b1-.5), 1., 'Notch'))
        items.sort(); cur = a1
        for m, w, n in [*items, (b1, 0, None)]:
            gap = m-w/2-cur
            if gap > .02:
                n0 = max(1, round(gap))
                for j in range(n0):
                    p = cur+gap*(j+.5)/n0; x, y = (p, at) if ax == 0 else (at, p)
                    name = {2: 'WallRoom', 1: 'WallInner', 0: 'WallCourt'}[level]+L+str(rng.integers(2 if level == 1 else 4))
                    add(name, x, y, 0, turn+(180 if level != 2 and rng.random() < .5 and not (level == 0) else 0), (gap/n0+.004, 1, 1))
            if n:
                x, y = (m, at) if ax == 0 else (at, m)
                name = {'Door': ('Doorway'+L+str(rng.integers(2))) if level == 2 else 'DoorInner'+L, 'Gate': 'Gate'+L, 'Window': 'Window'+L+str(rng.integers(2)), 'Notch': 'Notch'+L}[n]
                add(name, x, y, 0, turn)
                if n in ('Door', 'Gate'):
                    doors.append((x, y, n)); clear.append((x, y, 1.25))
                    if n == 'Gate':
                        add('Door', x-.475, y-.24, 0, -(88+rng.uniform(0, 9)))
                    elif rng.random() < .75: add(rng.choice(['CurtainRed', 'CurtainWool', 'CurtainWool', 'CurtainLinen']), x, y, 0, turn+180)
                    else: add('Door', x-.475 if ax == 0 else x, y if ax == 0 else y-.475, 0, (90 if ax else 0)-94)
                cur = m+w/2
        # Below the floor the outer walls run down to the slope.
        if -2 in (lo, hi):
            n0 = max(1, round(b-a))
            for j in range(n0):
                p = a+(b-a)*(j+.5)/n0; x, y = (p, at) if ax == 0 else (at, p)
                out = (0, math.copysign(.9, at)) if ax == 0 else (math.copysign(.9, at), 0)
                g = height(*spot(x+out[0], y+out[1]))
                for deep in np.arange(0, h['level']-.04-g, 2.55): add(f'Footing{rng.integers(3)}', x, y, .01-deep, turn, ((b-a)/n0+.004, 1, 1))
    for (x, y), v in posts.items():
        name = {2: 'PostRoom', 1: 'WallInner', 0: 'PostCourt'}[v]
        if v == 1: add('PostRoom'+L+'0', x, y, 0, 0, (1, 1, .772))
        else: add(name+L+str(rng.integers(2)), x, y, 0, rng.choice([0, 90, 180, 270]))
        if abs(abs(x)-X) < .01 or abs(abs(y)-Y) < .01:
            for deep in np.arange(0, max(.1, h['level']-height(*spot(x*1.05, y*1.05))), 2.55): add('PostFooting', x, y, .01-deep)
    shell = f'House_{kind}'+('M' if h['mirror'] else '')
    put(shell, gx, gy, h['level'], yaw0)
    SHELLS[shell] = kind, h['mirror'], rich
    # Steps down to a lower street
    gx1 = next(x for x, y, n in doors if n == 'Gate')
    drop = h['level']-height(*spot(gx1, Y+1.9))
    for j in range(int(max(0, math.ceil((drop-.12)/.2)))): add('Step', gx1, Y+.52+j*.32, -.02-j*.2)
    if kind == 'centurion':
        for x, y, turn, n0 in ((0, -9.05, 0, 15), (0, 8.95, 180, 15), (-7.35, 0, -90, 14), (7.35, 2.95, 90, 12)):
            for j in range(n0): p = j-(n0-1)/2; add('Portico', *((x+p*15.2/15, y) if turn in (0, 180) else (x, y+p)), 0, turn, (1.015, 1, 1) if turn in (0, 180) else (1, 1, 1))
        ring = [(x, y) for y in (-6.95, 6.85) for x in (-5.25, -3.25, -1.25, 1.25, 3.25, 5.25)]+[(x, y) for x in (-5.25, 5.25) for y in (-4.19, -1.43, 1.33, 4.09)]
        for x, y in ring: add('Column', x, y, .01); clear.append((x, y, .75))
        for y in (-2.2, 2.2):
            add('Bed', 0, y, 0); clear += [(x, y, 1.5) for x in (-1.4, 0, 1.4)]
            for x in (-1.5, -.7, .8, 1.6): add('Shrub', x, y+rng.uniform(-.5, .5), .1, rng.uniform(0, 360), (.8, .8, .9))
            add('Palm0', 0, y, .05, rng.uniform(0, 360), (.72, .72, .72))
        add('ArmsRack', 3.4, 8.5, 0, 180); clear.append((3.4, 8.3, 1.4))
    if kind == 'post':
        for n, x, y, turn, r in (('Lookout', 6.3, 4.1, 0, 1.9), ('Standard', -1.6, -3.2, 0, .5), ('Standard', 1.6, -3.2, 0, .5), ('ArmsRack', -3.5, .9, -90, 1.4), ('ArmsRack', 7.6, -1.2, 90, 1.4), ('Table', 1.5, 1.6, 20, .9), ('Stool', 1.4, 2.5, 0, .3), ('Stool', 2.2, .8, 0, .3)): add(n, x, y, .01, turn); clear.append((x, y, r))
    if kind == 'bath':
        add('BathVault', 0, -7.05, 0)
        for n, x, y, turn in (('Pool', 3.4, -7.9, 0), ('Pool', 4.9, -2.45, 90), ('Table', -5.4, -1., 90), ('StoneJar', -6., .4, 0), ('StoneJar', -.1, -3.7, 0), ('Jar', -6., -9., 0), ('Amphora', .3, .5, 0), ('Kiln', -5.2, -11.2, 180), ('Firewood', -2.6, -10.9, 0), ('Firewood', -.9, -10.9, 0), ('Firewood', .8, -10.9, 0), ('ArmsRack', -4.4, 1.9, 0), ('Trough', 5.6, 8.6, 0), ('Stool', 2.4, 1.9, 0), ('Stool', 3.4, 1.9, 0), ('AwningLinen', 3.2, 3.2, 0), ('Shrub', -5.8, 8.8, 0), ('Palm1', -5.6, 7.6, 0)): add(n, x, y, height(*spot(x, y))-h['level'] if y < -Y else .02, turn)
        return doors
    if kind == 'shed':
        goods = ['Sacks', 'Pithos', 'Pithos', 'PithosDark', 'SaltHeap', 'Amphora', 'BasketFish', 'Sacks']
        for a in np.arange(-X+1, X-.9, 1.25):
            if abs(a) > 1.4: add(rng.choice(goods), a, -.1, .02, rng.uniform(-12, 12))
            add(rng.choice(goods), a, -Y+1., .02, 180+rng.uniform(-12, 12))
        for a in (-8.6, -5.8, 5.4, 8.6): add(rng.choice(['Pithos', 'BasketFish', 'Sacks', 'Firewood']), a, 2.6, .02, rng.uniform(-20, 20))
        return doors
    if kind == 'saltshed':                         # the family's: jars along the back with room behind them for a man
        for j, n in enumerate(('Pithos', 'PithosDark', 'Pithos', 'Pithos', 'PithosDark')): add(n, -2.1+j*1.02, -Y+1.5, .02, 40*j)
        for n, x, y, turn in (('SaltHeap', -1.9, -.1, 0), ('BasketFish', -2.2, .9, 20), ('Sacks', 2.1, -.2, 80), ('MatReed', .6, -.5, 90), ('Jar', 2.3, 1., 0)): add(n, x, y, .02, turn)
        return doors
    if kind == 'mikveh':
        add('RitualBath', 0, 0)
        for n, x, y, turn in (('StoneJar', -4., .6, 0), ('StoneJar', -3.4, .8, 0), ('Stool', 3.8, .4, 0), ('StoneJar', 3.4, 3.6, 0), ('Trough', -3.6, 4.6, 0)): add(n, x, y, .02, turn)
        return doors
    if kind == 'hall':                             # benches on three sides, six columns, and the carved stone in the middle
        for j in range(11): add('Bench', -5+j, -Y+.45, .02, 0)
        for j in range(8): add('Bench', -X+.45, -4.9+j, .02, -90); add('Bench', X-.45, -4.9+j, .02, 90)
        for x in (-2.75, 2.75):
            for y in (-4.6, -1.4, 1.8): add('Column', x, y, .02, 0, (1.15, 1.15, 1.19))
        add('Mosaic', 0, -1.4); add('CarvedStone', 0, -2.2, .05)
        for j in range(11): add('Fresco', -5+j, -Y+.335)
        for j in range(9): add('Fresco', -X+.335, -5.2+j, 0, -90); add('Fresco', X-.335, -5.2+j, 0, 90)
        for x in (-5., 5.): add('Bench', x, 5.6, .02, 90 if x > 0 else -90)
        add('StoneJar', 3.6, 6.4, .02); add('StoneJar', -3.6, 6.4, .02)
        return doors
    furnish(h, kind, R, X, Y, stair, clear, gate, add, inside)
    return doors


def magdala():
    """The quay, the market and its shops, the salt works, the tower and the boats."""
    TOP = 1.16
    def local(a, b, t, x, y): c, s = math.cos(math.radians(t)), math.sin(math.radians(t)); return a+x*c+y*s, b+x*s-y*c
    for k in range(78): town(f'Quay{int(k % 6 == 3)}', -127+2*k, -50, 0, TOP)
    for i in range(12): town('Jetty', -129.5, -57-i*2, 90, .62)           # the breakwater
    for i in range(6): town('Jetty', -127.5+i*2, -80, 0, .62)
    for i in range(9):
        for j in range(4 if i not in (0, 8) else 0): town('Paving', -54.5+i*5, -31.5-j*5-.0, 0, TOP-.005)
    for j in range(4):
        for a in (-55.2, -13.8): town('Paving', a, -31.5-j*5, 0, TOP-.012)
    wares = ['BasketFish', 'BasketGrain', 'Bowls', 'BasketOlives', 'BasketFigs', 'JarDark', 'Cookpot', 'BasketBread', 'BasketEmpty', 'Jar']
    for k, (a, b, t) in enumerate(plan['shops']):
        t = {0: 0, 90: 90, -90: -90}[t]; yaw = t
        def set_(n, x, y, z=0., turn=0., s=1.): p = local(a, b, t, x, y); town(n, *p, yaw+turn, TOP+z, s)
        set_('ShopFront', 0, 0)
        for x in (-1, 0, 1): set_(f'WallRoomM{rng.integers(4)}', x, -1.78, 0, 180, (1, .8, .85))
        for side in ((-1.5,) if not any(abs(local(a, b, t, 3, 0)[0]-q[0])+abs(local(a, b, t, 3, 0)[1]-q[1]) < .1 for q in plan['shops']) else ())+(1.5,)+((-1.5,) if not any(abs(local(a, b, t, -3, 0)[0]-q[0])+abs(local(a, b, t, -3, 0)[1]-q[1]) < .1 for q in plan['shops']) else ()):
            for y in (-1.2, -.2, .7): set_(f'WallRoomM{rng.integers(4)}', side, y, 0, 90, (1, .7, .80))
            set_('PostRoomM0', side, 1.36, 0, 0, (.8, .8, .80))
        kind = wares[(k*3) % len(wares)]
        for x in (-1.05, -.45, .15): set_(kind if rng.random() < .75 else rng.choice(wares), x, 1.45, .88, rng.uniform(0, 360), .8)
        if k % 3 == 1: set_('JarShelf', 0, -1.25)
        else: [set_(rng.choice(['Pithos', 'Amphora', 'Sacks', 'PithosDark', 'BasketGrain', 'Jar']), x, -1.05, .02, rng.uniform(-20, 20)) for x in (-.9, 0, .85)]
        if k % 2 == 0: set_(['AwningRed', 'AwningLinen', 'AwningBlue', 'AwningReed'][k//2 % 4], 0, 3.0, 0, 0, (.88, .8, 1))
        if rng.random() < .6: set_(rng.choice(['BasketFish', 'Pithos', 'Amphora', 'Stool']), 1.05, 2.2, 0, rng.uniform(0, 360))
    for k, (a, b) in enumerate(((-46, -39), (-39, -44), (-25, -40), (-31, -46), (-20, -45))):      # stalls out in the square
        town('Stall', a, b, 180, TOP); town(['AwningBlue', 'AwningRed', 'AwningLinen'][k % 3], a, b, 180, TOP)
        for x in (-.8, 0, .8): town(rng.choice(wares), a+x, b, 0, TOP+.775, .85)
    town('Well', -34.5, -33.5, 0, TOP); town('Trough', -32, -33.2, 80, TOP)
    # The salt works, between the sheds and the quay
    for i in range(11):
        for j in range(2):
            a, b = -126+i*4.1, -42.2-j*4.4
            if abs(a+82.3) < 2.6: continue
            town(f'Vat{rng.integers(2)}', a, b, 0, TOP-.04)
    for i in range(5):
        for j in range(3): town('FishRack', -78.5+i*3.4, -40.6-j*3.2, rng.uniform(-3, 3), TOP-.04)
    for a, b in ((-104, -39.4), (-101, -39.2), (-88, -39.4), (-64, -48.4), (-62.5, -45)): town('SaltHeap', a, b, rng.uniform(0, 360), TOP-.05, float(rng.uniform(.9, 1.4)))
    for k in range(60):
        a, b = rng.uniform(-126, 24), rng.uniform(-51.2, -50.2)
        if min(abs(a-q) for q in (-82.3, -44.5, -32.5, -20.5, 10.6)) > 1.8: town(rng.choice(['Amphora', 'Pithos', 'BasketFish', 'Sacks', 'BasketEmpty', 'NetHeap'], p=[.3, .15, .25, .15, .1, .05]), a, b, rng.uniform(0, 360), TOP)
    for a in (-115, -66, 4, 20): town('Cart', a, -52.8, rng.uniform(-25, 25), TOP)
    # Boats along the quay, more drawn up on the beach to its north, sails out on the lake
    for a in (-118, -99, -78, -57, -39, -22, -3, 15): town('BoatMoored', a, -60.6-rng.uniform(0, .5), 0 if rng.random() < .5 else 180, .02)
    for a, yaw in ((58, 84), (66, 97), (108, 80), (116, 95), (146, 88)):
        b = next(q for q in np.arange(-90, 0, .5) if height(*P.ground(a, q)) > .3)+2.6; town('BoatMoored', a, b, yaw, lift=.42); town('NetRack', a+5, b+5, 0); town('NetHeap', a-3, b+4.5)
    for a, b, yaw in ((-40, -130, 30), (60, -160, 200), (-150, -190, 80), (10, -240, 140)): town('BoatSail', a, b, yaw, .02)
    # The tower the town is named for: three floors of rubble
    ta, tb = plan['tower']
    for floor in range(3):
        for side in range(4):
            t = side*90
            for k in range(6):
                p = local(ta, tb, t, -2.75+k*1.1, 3.3); n = f'WallRoom{rng.integers(4)}'
                if floor and k == 3: n = f'Window{rng.integers(2)}'
                if not floor and side == 2 and k in (2, 3):
                    if k == 2: town('Doorway0', *local(ta, tb, t, 0, 3.3), t, TOP, (1.375, 1, 1))
                    continue
                town(n, *p, t, TOP+3.9*floor, (1.104, 1, 1))
        for x in (-3.3, 3.3):
            for y in (-3.3, 3.3): town(f'PostRoom{floor % 2}', ta+x, tb+y, 90*floor, TOP+3.9*floor)
        town('TowerFloor', ta, tb, 0, TOP+3.9*(floor+1)-(.9 if floor == 2 else 0))
    town('Firewood', ta, tb, 0, TOP+10.85); town('Lookout', -124.5, 118, 0)


def shut_off(h, kit, near):
    """Rooms and stair a man cannot reach from the street, among these (piece, place) pairs."""
    CELL, RADIUS, shut = .08, .33, []
    gx, gy = P.ground(h['a'], h['b']); w, d = P.KIT[h['kind']]; X, Y, R, stair, gate = rooms(h['kind'])
    size = int((max(w, d)+6)/CELL); wall = np.zeros((size, size), bool); half = size*CELL/2
    yaw = math.radians(-(P.TURN+h['turn'])+(180 if h['front'] > 0 else 0)); c, s = math.cos(yaw), math.sin(yaw); f = -1 if h['mirror'] else 1
    v0, u0 = np.mgrid[0:size, 0:size]*CELL-half
    for name, q in near:
        ox, oy = q[0]/100-gx, q[1]/100-gy
        if math.hypot(ox, oy) > half*1.5+3: continue
        t = math.radians(q[3])-yaw; ct, st = math.cos(t), math.sin(t); px, py = ox*c+oy*s, -ox*s+oy*c
        for lo, hi in kit[name]['blocks']:
            z0, z1 = q[2]/100+lo[2]/100*q[6]-h['level'], q[2]/100+hi[2]/100*q[6]-h['level']
            if z1 < .46 or z0 > 1.70: continue       # stepped over, or above his head
            x0, x1, y0, y1 = lo[0]/100*q[4], hi[0]/100*q[4], lo[1]/100*q[5], hi[1]/100*q[5]
            r = math.hypot(max(abs(x0), abs(x1)), max(abs(y0), abs(y1)))+RADIUS+.1
            I = tuple(slice(max(0, int((m-r+half)/CELL)), max(0, int((m+r+half)/CELL)+1)) for m in (py, px))
            u, v = (u0[I]-px)*ct+(v0[I]-py)*st, -(u0[I]-px)*st+(v0[I]-py)*ct
            wall[I] |= (u > x0-RADIUS) & (u < x1+RADIUS) & (v > y0-RADIUS) & (v < y1+RADIUS)
    from scipy import ndimage
    label = ndimage.label(~wall)[0]; cell = lambda x, y: (int((y+half)/CELL), int((x*f+half)/CELL))
    street = label[cell(gate, Y+1.3)]
    if not street: return ['gate']
    for k, (a, b, lo, hi) in enumerate(R):
        i0, j0 = cell(a+.7, lo+.7); i1, j1 = cell(b-.7, hi-.7)
        if not (label[min(i0, i1):max(i0, i1), min(j0, j1):max(j0, j1)] == street).any(): shut.append(k)
    if stair and label[cell(stair[0], stair[1]+(.75 if stair[1] > stair[2] else -.75))] != street: shut.append('stair')
    return shut


def make_way(kit):
    """Where goods bar the way, take out the ones that do."""
    fixed = ('Wall', 'Window', 'Door', 'Gate', 'Notch', 'Post', 'Footing', 'House', 'Ashlar', 'Step', 'Bench', 'Column', 'Portico', 'Pool', 'BathVault', 'Lookout', 'Quay', 'Paving', 'ShopFront', 'RitualBath', 'CarvedStone', 'TowerFloor')
    near, gone = [(n, q) for n, rows in places.items() if n in kit and kit[n]['blocks'] for q in rows], 0
    for h in plan['houses']:
        if h['kind'] == 'synagogue': continue
        gx, gy = P.ground(h['a'], h['b']); mine = [p for p in near if math.hypot(p[1][0]/100-gx, p[1][1]/100-gy) < 27]
        bad = shut_off(h, kit, mine)
        while bad:
            goods = [p for p in mine if not p[0].startswith(fixed) and math.hypot(p[1][0]/100-gx, p[1][1]/100-gy) < 18]
            if not goods: break
            best = min(goods, key=lambda p: len(shut_off(h, kit, [q for q in mine if q is not p])))
            left = shut_off(h, kit, [q for q in mine if q is not best])
            if len(left) >= len(bad): break
            places[best[0]].remove(best[1]); mine.remove(best); near.remove(best); bad = left; gone += 1
        if bad: print('  still shut off:', h['name'], h['kind'], bad)
    print('CHECK every room reached from the street, but for those listed; goods moved out of the way:', gone)


def furnish(h, kind, R, X, Y, stair, clear, gate, add, inside):
    def spots(box, away, gap=1.0):
        x0, x1, y0, y1 = box; out = []
        for x in np.arange(x0+away, x1-away+.01, gap): out += [(x, y0+away, 0), (x, y1-away, 180)]
        for y in np.arange(y0+away+gap, y1-away-gap+.01, gap): out += [(x0+away, y, -90), (x1-away, y, 90)]
        rng.shuffle(out); return out
    held = list(clear); army = kind in ('centurion', 'post')
    if stair: held += [(stair[0], y, 1.0) for y in np.linspace(min(stair[1:]), max(stair[1:]), 5)]+[(stair[0], stair[1]+(.9 if stair[1] > stair[2] else -.9), 1.35)]
    if kind == 'C': held += [(-1.45, y, 1.5) for y in np.arange(-1.4, 5.1, 1.)]       # the way through to the back yard
    fits = lambda x, y, r: all(math.hypot(x-a, y-b) > r+c-.45 for a, b, c in held)
    pots = ['Jar', 'JarDark', 'Amphora', 'Bowls', 'Cookpot', 'StoneJar', 'BasketEmpty', 'BasketGrain', 'BasketFigs', 'BasketOlives']

    def place(name, box, r, away, z=0., tries=60, court=False, turn=None):
        for x, y, a in (yard_spots(away) if court else spots(box, away, .7)[:tries]):
            if fits(x, y, r):
                add(name, x, y, z, (a if turn is None else turn)+rng.uniform(-6, 6)); held.append((x, y, r)); return True
        return False
    gx, gy = (v.ravel() for v in np.meshgrid(np.arange(-X+.4, X-.39, .3), np.arange(-Y+.4, Y-.39, .3)))
    reach = np.stack([gx+X, X-gx, gy+Y, Y-gy]+[np.hypot(np.maximum(np.maximum(a-gx, gx-b), 0), np.maximum(np.maximum(c-gy, gy-d), 0)) for a, b, c, d in R])
    near = reach.min(0)

    def yard_spots(away):
        """Places in the yard this far from a wall, each with its back to that wall."""
        out = []
        for i in rng.permutation(np.where((near >= away) & (near < away+.45))[0]):
            k = int(reach[:, i].argmin())
            if k < 4: a = (-90, 90, 0, 180)[k]
            else:
                q = R[k-4]; dx, dy = gx[i]-np.clip(gx[i], q[0], q[1]), gy[i]-np.clip(gy[i], q[2], q[3])
                a = (-90 if dx > 0 else 90) if abs(dx) > abs(dy) else (0 if dy > 0 else 180)
            out.append((gx[i], gy[i], a))
        return out
    roles = ['store', 'sleep', 'cook', 'sleep', 'work', 'beasts', 'sleep', 'store', 'work', 'store', 'sleep', 'work', 'store']
    for i, box in enumerate(R):
        role = roles[(i+int(h['a'])) % 6 if kind in 'ABCDE' else i % len(roles)]
        if role == 'sleep':
            for _ in range(3): place(rng.choice(['MatRed', 'MatBlue', 'MatReed']), box, .85, 1.35, .02)
            place('Stool', box, .3, .75); place('JarDark', box, .28, .65)
        if role == 'store':
            for n in ('Pithos', 'PithosDark', 'Pithos', 'Sacks', 'Amphora', 'Amphora', 'Jar'): place(n, box, .42, .75)
        if role == 'cook':
            place('Table', box, .75, 1.5); place('Mortar', box, .35, .75)
            for n in ('Bowls', 'Cookpot', 'BasketBread', 'StoneJar'): place(n, box, .3, .65)
        if role == 'work':
            place('ArmsRack' if army else 'Loom', box, 1.3 if army else .8, .85); place('Stool', box, .3, 1.5); place('BasketEmpty', box, .3, .65)
        if role == 'beasts':
            place('Trough', box, .6, .72); place('Sacks', box, .5, .75)
        for _ in range(2): place(rng.choice(pots), box, .28, .62)
        x, y = (box[0]+box[1])/2, box[2]+.29                    # a shelf, if that wall has no door in it
        if fits(x, y, .6) and rng.random() < .7: add('Shelf', x, y, 1.25)
    yard = (-X, X, -Y, Y)
    place('Oven', yard, .8, 1.15, court=True); place('Mill', yard, .7, 1.4, court=True); place('Firewood', yard, .65, .8, court=True)
    if kind != 'centurion': place(rng.choice(['AwningReed', 'AwningReed', 'AwningRed', 'AwningLinen', 'AwningBlue']), yard, 1.6, 2.1, court=True, turn=0)
    if kind not in ('avtalion', 'store') and not army and rng.random() < .6: place('Pen', yard, 1.35, 1.75, court=True, turn=0)
    place('Trough', yard, .6, .75, court=True); place('Ladder', yard, .5, .55, court=True)
    for _ in range(26 if kind == 'avtalion' else 15): place(rng.choice(pots+['Pithos', 'Stool', 'Stones1', 'BasketBread']), yard, .32, .62, court=True)
    if h['quarter'] in 'H' or kind in ('simon', 'family'):
        place('NetHeap', yard, .7, 1.1, court=True); place('BasketFish', yard, .3, .7, court=True)
    if not army and rng.random() < .45: place('Loom', yard, .85, .9, court=True)
    tree = dict(avtalion=3, centurion=0, post=0).get(kind, 1)
    for _ in range(tree):
        for x, y, _a in yard_spots(1.7):
            if fits(x, y, 1.0) and rng.random() < (.55 if kind != 'avtalion' else 1):
                k = rng.uniform(.8, 1.15); add(rng.choice(['Olive0', 'Olive1', 'Palm0', 'Palm1'], p=[.36, .36, .14, .14]), x, y, -.05, rng.uniform(0, 360), (k, k, k)); held.append((x, y, 1.0)); break
    # What people keep on the roof
    held[:] = [(stair[0], stair[2], 1.6)] if stair else []
    want = ['Roller', 'MatReed', 'DryingFigs', 'Jar', 'BasketFigs'] if kind != 'family' else ['Roller', 'Flax', 'Flax', 'Flax', 'Flax', 'Flax', 'MatReed', 'Jar']
    if rng.random() < .4: want.append('Washing')
    if rng.random() < .3 or kind == 'avtalion': want.append('AwningReed')
    for n in want:
        box = R[rng.integers(len(R))]; r = dict(Washing=1.7, AwningReed=1.7).get(n, .95)
        if min(box[1]-box[0], box[3]-box[2]) > 2*r+.7: place(n, box, r*.8, r+.35, 3.34, turn=0 if box[1]-box[0] > box[3]-box[2] else 90)


SHELLS = {}


def shell(name, kind, mirror, rich):
    """What cannot be repeated from house to house: floors, paving, roof with its beams, and the stair."""
    X, Y, R, stair, gate, walls = layout(kind)
    m, r = K.Mesh(), np.random.default_rng(len(kind)*7+ord(kind[0]))
    f = -1 if mirror else 1
    # The yard: basalt cobbles, with earth trodden over them
    nx, ny = int(2*X/.045), int(2*Y/.045)
    x, y = np.meshgrid(np.linspace(-X, X, nx), np.linspace(-Y, Y, ny))
    gx, gy = np.meshgrid(np.arange(-X, X, .21), np.arange(-Y, Y, .19))
    pts = np.stack([gx, gy], -1).reshape(-1, 2)+r.uniform(-.065, .065, (gx.size, 2))
    gap, i = K.cells(x.ravel(), y.ravel(), pts, False, 1.); gap = gap.reshape(x.shape); i = i.reshape(x.shape)
    q = np.stack([x, y], -1)+40
    cover = K.smooth(.38, .62, K.noise(q*.55, 3)*.65+K.noise(q*2.3, 4)*.35)*.95 if not rich else np.full(x.shape, .1)
    tone = r.uniform(.055, .115, len(pts))[i]
    dome = K.smooth(0, .07, gap)*(.03+r.uniform(-.008, .008, len(pts))[i])*(1-cover)
    z = dome+.012*K.noise(q*1.5, 5)+cover*.028+.006*K.noise(q*14, 6)
    fine = K.noise(q*18, 7)
    c = (np.array([1.05, 1, .92])*(tone*(.8+.4*fine)*K.smooth(.005, .035, gap))[..., None]+K.JOINT*.8*(1-K.smooth(.005, .035, gap))[..., None])*(1-cover)[..., None]+K.DUST*(.78+.34*fine)[..., None]*cover[..., None]
    cx, cy = (x[:-1, :-1]+x[1:, 1:])/2, (y[:-1, :-1]+y[1:, 1:])/2
    keep = np.ones(cx.shape, bool)
    for a, b, lo, hi in R: keep &= ~((cx > a) & (cx < b) & (cy > lo) & (cy < hi))
    m.grid(np.stack([x*f, y, z], -1), 'Stone', c, (0, 0, 1), np.stack([x, y], -1), keep)
    pit = (-1.6, 1.6, -5., -.8) if kind == 'mikveh' else None          # where steps go down through the floor
    if pit: m.blocks += [((-X-.3, -Y-.3, -.5), (pit[0], Y+.3, .02)), ((pit[1], -Y-.3, -.5), (X+.3, Y+.3, .02)), ((pit[0], -Y-.3, -.5), (pit[1], pit[2], .02)), ((pit[0], pit[3], -.5), (pit[1], Y+.3, .02))]
    else: m.blocks.append(((-X-.3, -Y-.3, -.5), (X+.3, Y+.3, .02)))
    for a, b, lo, hi in R:
        x, y = np.meshgrid(np.linspace(a, b, int((b-a)/.12)+2), np.linspace(lo, hi, int((hi-lo)/.12)+2)); q = np.stack([x, y], -1)+40
        n = K.noise(q*2.1, 8); hole = None
        if pit: cx, cy = (x[:-1, :-1]+x[1:, 1:])/2, (y[:-1, :-1]+y[1:, 1:])/2; hole = ~((abs(cx) < 1.66) & (cy > pit[2]) & (cy < pit[3]))
        m.grid(np.stack([x*f, y, .012+.022*n], -1), 'Mud', (np.array((.42, .36, .27)) if rich else K.DUST*.82)*(.8+.35*n)[..., None], (0, 0, 1), np.stack([x, y], -1), hole)
        # Beams across the short way, reeds over them, then mud rolled flat
        wide = b-a > hi-lo
        n0 = int(((b-a) if wide else (hi-lo))/.52)
        for k in range(n0):
            p = (a if wide else lo)+((b-a) if wide else (hi-lo))*(k+.5)/n0; rad = r.uniform(.062, .085)
            e0, e1 = ((p, lo-.12), (p, hi+.12)) if wide else ((a-.12, p), (b+.12, p))
            yardside = [K_ for K_ in (0, 1) if inside(R, *(np.array(e1 if K_ else e0)+(0, .3 if K_ else -.3) if wide else np.array(e1 if K_ else e0)+(.3 if K_ else -.3, 0))) < 0]
            e0, e1 = np.array(e0, float), np.array(e1, float); axis = 1 if wide else 0
            if 0 in yardside: e0[axis] -= r.uniform(.28, .42)
            if 1 in yardside: e1[axis] += r.uniform(.28, .42)
            m.log((e0[0]*f, e0[1], 2.98), (e1[0]*f, e1[1], 2.98), rad, rad*.85, 'Wood', np.array(K.WOOD)*r.uniform(.55, 1.05), 9, 5, .014, k)
        x, y = np.meshgrid(np.linspace(a, b, int((b-a)/.05)), np.linspace(lo, hi, int((hi-lo)/.05))); s = x if not wide else y
        s2 = y if not wide else x
        m.grid(np.stack([x*f, y, 3.07+.014*np.sin(s2*140)], -1), 'Reed', np.array(K.REED)*(.45+.6*K.noise(np.stack([s2*28+90, s*1.3+40], -1), 9))[..., None], (0, 0, -1), np.stack([x, y], -1))
        x, y = np.meshgrid(np.linspace(a, b, int((b-a)/.09)+2), np.linspace(lo, hi, int((hi-lo)/.09)+2)); q = np.stack([x, y], -1)+40
        n, g = K.noise(q*.9, 10), K.noise(q*11, 11)
        edge = np.minimum.reduce([np.where(inside_line(R, a, lo, hi, -1), 9, x-a), np.where(inside_line(R, b, lo, hi, 1), 9, b-x), np.where(inside_row(R, lo, a, b, -1), 9, y-lo), np.where(inside_row(R, hi, a, b, 1), 9, hi-y)])
        z = 3.285+.03*n+.007*g+.10*K.smooth(.52, .22, edge)
        crack = K.smooth(.035, .0, K.cells(x.ravel(), y.ravel(), r.uniform((a, lo), (b, hi), (int((b-a)*(hi-lo)*2.2), 2)), False, 1.)[0].reshape(x.shape))*K.smooth(.5, .65, n)
        m.grid(np.stack([x*f, y, z-.006*crack], -1), 'Mud', np.array((.30, .225, .145) if not rich else (.44, .38, .29))*(.74+.36*n+.16*g)[..., None]*(1-.45*crack)[..., None], (0, 0, 1), np.stack([x, y], -1))
        m.blocks.append(((min(a*f, b*f), lo, 3.0), (max(a*f, b*f), hi, 3.31)))
    if stair:
        sx, foot, top = stair; d = 1 if top > foot else -1
        end = top-d*.30; n0 = 15; run = abs(end-foot)/n0
        for k in range(n0):
            h = 3.31*(k+1)/n0; yy = foot+d*(k+.5)*run
            for j, xx in enumerate((-.23, .23)):
                m.lump(((sx+xx)*f, yy, h-.10), (.475, run+.05, .21), 'Stone', np.array((1.05, 1, .93))*r.uniform(.075, .125), k*2+j, square=.2, rough=.03, n=16)
            m.box((sx*f, yy, (h-.16)/2), (.86, run+.004, h-.16), 'Stone', np.array((1.05, 1, .93))*r.uniform(.055, .08))
            m.blocks.append((((sx*f)-.47, yy-run/2, 0), ((sx*f)+.47, yy+run/2, h)))
    m.write(name)


def inside_line(R, x, lo, hi, s): return inside(R, x+s*.1, (lo+hi)/2) >= 0
def inside_row(R, y, a, b, s): return inside(R, (a+b)/2, y+s*.1) >= 0


def synagogue(h):
    """Half built: walls to different heights, some of the benches in, stone lying ready."""
    yaw0 = -(P.TURN+h['turn']); gx, gy = P.ground(h['a'], h['b']); c, s = math.cos(math.radians(yaw0)), math.sin(math.radians(yaw0))
    add = lambda n, x, y, z=0., yaw=0., sc=(1, 1, 1): put(n, gx+x*c-y*s, gy+x*s+y*c, h['level']+z, yaw0+yaw, sc)
    X, Y = 6.6, 8.1
    for ax, at, lo, hi in ((0, -Y, -X, X), (0, Y, -X, X), (1, -X, -Y, Y), (1, X, -Y, Y)):
        n0 = round((hi-lo)); 
        for j in range(n0):
            p = lo+(hi-lo)*(j+.5)/n0
            if ax == 1 and at > 0 and abs(p-1.) < .8: continue             # the door, on the main street
            k = int(np.clip(1.6+1.5*math.sin(p*.55+at)+rng.uniform(-.5, .5)+(1 if ax == 0 and at < 0 else 0), 0, 3))
            add(f'Ashlar{k}', *((p, at) if ax == 0 else (at, p)), 0, 0 if ax == 0 else 90, ((hi-lo)/n0, 1, 1))
            out = (0, math.copysign(.9, at)) if ax == 0 else (math.copysign(.9, at), 0); q = (p+out[0], at) if ax == 0 else (at+out[0], p)
            if height(gx+q[0]*c-q[1]*s, gy+q[0]*s+q[1]*c) < h['level']: add(f'Footing{j % 3}', *((p, at) if ax == 0 else (at, p)), .01, 0 if ax == 0 else 90, ((hi-lo)/n0, 1.35, 1))
    for j in range(9): add('Bench', -4+j*1.004, -Y+.45, 0, 0)
    for j in range(8): add('Bench', -X+.45, -4.6+j*1.004, 0, -90)
    for j in range(3): add('Bench', 5.2-j*1.004, Y-.45, 0, 180)
    for x, y, k in ((-2.7, -2.6, 3), (2.7, -2.6, 2), (-2.7, 2.4, 1), (2.7, 2.4, 1)):
        for z in range(k): add('Drum', x, y, z*.71, rng.uniform(0, 360))
    for x, y, a in ((3.6, 5.4, 20), (-1.2, 5.6, -12), (.2, -.4, 65), (8.6, 6.4, 5), (9.2, -5.6, 80)):
        # outside the walls they lie on the street, which slopes
        add('Blocks', x, y, 0 if abs(x) < X else min(height(gx+u*c-v*s, gy+u*s+v*c) for u in (x-1.2, x, x+1.2) for v in (y-1.2, y, y+1.2))-h['level'], a)
    for x, y, a in ((-3.4, Y-1.1, 0), (X-1.1, -4.6, 90)): add('Scaffold', x, y, 0, a)
    for x, y in ((1.6, 5.2), (4.6, .5), (-1.4, 1.2), (.4, 3.3)): add('Stones2', x, y, 0, rng.uniform(0, 360))
    add('AwningReed', 3.6, -5.2, 0, 0); add('Table', 3.6, -5.2, 0, 8); add('Stool', 3.4, -4.4); add('Jar', 4.6, -5.9); add('Sacks', 2.5, -6, 0, 30)
    m = K.Mesh(); x, y = np.meshgrid(np.linspace(-7, 7, 160), np.linspace(-8.5, 8.5, 190)); q = np.stack([x, y], -1)+40; n = K.noise(q*1.3, 3); g = K.noise(q*9, 4)
    m.grid(np.stack([x, y, .02+.05*n+.012*g], -1), 'Earth', K.DUST*(.7+.4*n+.15*g)[..., None], (0, 0, 1), np.stack([x, y], -1)); m.blocks.append(((-7, -8.5, -.5), (7, 8.5, .04))); m.write('SynagogueFloor')
    add('SynagogueFloor', 0, 0)
    # steps down to the street
    drop = h['level']-height(gx+(X+1.9)*c-s, gy+(X+1.9)*s+c)
    for j in range(int(max(0, math.ceil((drop-.12)/.2)))): add('Step', X+.5+j*.32, 1., -.02-j*.2, 90)


def outdoors():
    shore = np.array(plan['shore'])
    at = lambda a: float(np.interp(a, shore[:, 0], shore[:, 1]))
    for k, j in enumerate(plan['jetties']):
        for i in range(int(j['length']/2)): town('Jetty', j['a'], j['b']-1-i*2, 90, .32)
        for i in range(1, int(j['length']/2), 2): town('Mooring', j['a']+(.85 if i % 4 == 1 else -.85), j['b']-1-i*2, 0, .55)
    for n, a, b, yaw in (('BoatMoored', -98.2, -14.5, 84), ('BoatMoored', -87.4, -2.5, 96), ('BoatMoored', -80.6, -8, 92), ('BoatMoored', -69.6, 1.5, 86), ('BoatMoored', 41.4, -34, 94), ('BoatSail', -125, -56, 20), ('BoatSail', 22, -96, 150), ('BoatSail', 120, -78, 200)):
        town(n, a, at(a)-14 if a in (-98.2, -87.4, -80.6, -69.6) else b, yaw, .02)
    for a, yaw in ((-108.5, 78), (-93, 101), (-75.5, 88), (-60, 70)):    # drawn up on the shingle
        x, y = P.ground(a, at(a)+2.4); put('BoatMoored', x, y, height(x, y)+.42, -(P.TURN+yaw))
    goods = [['BasketFish']*4, ['BasketBread']*3, ['BasketOlives', 'BasketFigs', 'BasketGrain'], ['Amphora']*3, ['Bowls', 'Cookpot', 'Jar'], ['BasketFish']*3, ['BasketGrain']*3, ['BasketFigs', 'BasketFigs', 'BasketEmpty'], ['Bowls', 'Bowls', 'Jar']]
    for k, q in enumerate(plan['stalls']):
        t = math.radians(q['turn']); town('Stall', q['a'], q['b'], q['turn']+180); town(['AwningRed', 'AwningLinen', 'AwningBlue', 'AwningReed'][k % 4], q['a'], q['b'], q['turn']+180, s=(1, 1, 1))
        base = height(*P.ground(q['a'], q['b']))
        for i, g in enumerate(goods[k]):
            u = (i-(len(goods[k])-1)/2)*.68; town(g, q['a']+u*math.cos(t), q['b']+u*math.sin(t), rng.uniform(0, 360), base+.775, .85)
        for i in range(3): town(rng.choice(['Sacks', 'BasketEmpty', 'JarDark', 'Pithos']), q['a']+rng.uniform(-1, 1), q['b']-1.05-rng.uniform(0, .5), rng.uniform(0, 360))
    ring = np.array(plan['quay'])
    from shapely.geometry import Polygon, Point
    from shapely import contains_xy
    quay = Polygon(ring); used = [Point(q['a'], q['b']).buffer(2.1) for q in plan['stalls']]
    def scatter(names, n, r, lo=1.0):
        for _ in range(n*30):
            if n <= 0: break
            a, b = rng.uniform(ring[:, 0].min(), ring[:, 0].max()), rng.uniform(ring[:, 1].min(), ring[:, 1].max()); p = Point(a, b).buffer(r)
            if quay.contains(p) and not any(p.intersects(u) for u in used) and height(*P.ground(a, b)) > lo:
                town(rng.choice(names), a, b, rng.uniform(0, 360) if r < 1.8 else rng.uniform(-15, 15)); used.append(p); n -= 1
    scatter(['NetRack'], 5, 2.2, .7); scatter(['NetHeap'], 7, .8, .5); scatter(['FishRack'], 3, 1.5, .8); scatter(['BasketFish', 'BasketEmpty', 'Pithos', 'Amphora', 'Sacks', 'Stones1', 'Firewood'], 26, .5, .6); scatter(['Cart'], 2, 1.7)
    a, b = plan['well']; town('Well', a, b, 20); town('Trough', a+2.4, b+.6, 70); town('Trough', a+2.2, b-1.2, 110); town('Jar', a-1.5, b+.8); town('JarDark', a-1.7, b+.35)
    a, b = plan['oven']; town('GreatOven', a, b, 0); town('Firewood', a+2.6, b+.4, 85); town('Table', a-2.7, b-.3, 80); town('BasketBread', a-2.4, b-1.3); town('Sacks', a+2.4, b-1.4, 10)
    a, b = plan['booth']; town('AwningRed', a, b, 0, s=(1.45, 1.35, 1.02)); town('Table', a, b-.3, 0, s=(1.5, 1.1, 1.8)); town('Stool', a, b+.7); town('Pithos', a+1.5, b+.9); town('Sacks', a-1.5, b+.8, 25); town('BasketGrain', a+1.2, b-1.6)
    # The salting shed's racks below the family's house, and Tobi's boatyard
    fam = next(h for h in plan['houses'] if h['kind'] == 'family')
    for i in range(3): town('FishRack', fam['a']-5+i*4, max(at(fam['a']-5+i*4)+1.4, fam['b']-12.6), rng.uniform(-5, 5))
    y = np.array(plan['yard']); a = y[:, 0].mean(); town('BoatMoored', a, at(a)+4.2, 12, height(*P.ground(a, at(a)+4.2))+.55); town('Scaffold', a-6, at(a-6)+5.5, 5); town('Firewood', a+6.5, at(a+6.5)+5); town('Firewood', a+6.5, at(a+6.5)+6); town('NetRack', a+11, at(a+11)+4)
    press = next(h for h in plan['houses'] if 'press' in h['name'])
    for n, u, yaw in (('Press', -11.6, 10), ('BasketOlives', -14.6, 0), ('BasketOlives', -15, 40), ('Pithos', -9.2, 0), ('Pithos', 9.4, 0), ('PithosDark', 10.2, 0), ('AwningReed', 11.2, 90)): town(n, press['a']+u, press['b']-2.5+rng.uniform(-1, 1), yaw)
    # Work that stinks or smokes stays at the edges
    for n, a, b, yaw in (('Kiln', 112, 82, 200), ('Kiln', 117, 84, 170), ('Pithos', 110, 78, 0), ('PithosDark', 110.8, 78.4, 0), ('Jar', 109, 78.6, 0), ('AwningReed', 106, 80, 5), ('Pen', -112, 92, 12), ('Pen', 98, 108, -10), ('Pen', 176, 42, 4)): town(n, a, b, yaw)


def streets():
    """Goods and stones along the house fronts, kept out of the way of doors."""
    from shapely.geometry import LineString, Point, Polygon
    solid = [Polygon([(h['a']+u*math.cos(math.radians(h['turn']))-v*math.sin(math.radians(h['turn'])), h['b']+u*math.sin(math.radians(h['turn']))+v*math.cos(math.radians(h['turn']))) for u, v in ((-w, -d), (w, -d), (w, d), (-w, d))]) for h in plan['houses'] for w, d in [np.array(P.KIT[h['kind']])/2]]
    ways = [LineString(s['points']).buffer(1.7) for s in plan['streets']]; span = plan.get('span', [-175, 190, -14, 150])
    if 'market' in plan: solid.append(Polygon(plan['market']))
    for h, front in zip(plan['houses'], solid[:len(plan['houses'])]):
        w, d = P.KIT[h['kind']]; t = math.radians(h['turn'])
        for k in range(rng.integers(4, 9)):
            u = rng.uniform(-w/2+1, w/2-1); v = h['front']*(d/2+rng.uniform(.4, .7)); gate = rooms(h['kind'])[4]*(-1 if h['mirror'] else 1)*(-1 if h['front'] > 0 else 1)
            if abs(u-gate) < 1.6: continue
            a, b = h['a']+u*math.cos(t)-v*math.sin(t), h['b']+u*math.sin(t)+v*math.cos(t); p = Point(a, b).buffer(.3)
            if any(p.intersects(q) for q in solid if q is not front) or any(p.intersects(q) for q in ways): continue
            town(rng.choice(['Jar', 'JarDark', 'Pithos', 'Firewood', 'Stones1', 'Stones2', 'BasketEmpty', 'Sacks', 'Amphora', 'Stool', 'Trough'], p=[.12, .1, .1, .1, .14, .16, .08, .08, .06, .04, .02]), a, b, h['turn'])
        for v in (-1, 1):                          # weeds and washed-up grit at the foot of the walls
            for u in np.arange(-w/2+.8, w/2-.7, 1.1):
                a, b = h['a']+u*math.cos(t)-v*(d/2+.12)*math.sin(t), h['b']+u*math.sin(t)+v*(d/2+.12)*math.cos(t); p = Point(a, b).buffer(.2)
                gate = rooms(h['kind'])[4]*(-1 if h['mirror'] else 1)*(-1 if h['front'] > 0 else 1)
                if rng.random() > .5 or v == h['front'] and abs(u-gate) < 1.3 or any(p.intersects(q) for q in solid if q is not front): continue
                town('Weeds', a, b, h['turn'], s=float(rng.uniform(.6, 1.3)))
    for _ in range(3000):                          # grit in every lane, thickest away from the middle of the street
        a, b = rng.uniform(*span[:2]), rng.uniform(*span[2:]); p = Point(a, b)
        if height(*P.ground(a, b)) < .25 or any(p.buffer(.9).intersects(q) for q in solid): continue
        if any(p.within(q) for q in ways) and rng.random() < .45: continue
        if not any(Polygon(ring).contains(p) for ring in plan['town']): continue
        town(f'Gravel{rng.choice([0, 1, 2], p=[.4, .4, .2])}', a, b, rng.uniform(0, 360), s=float(rng.uniform(.8, 1.25)))
    for _ in range(900):                           # loose stones in the lanes and on the shore
        a, b = rng.uniform(*span[:2]), rng.uniform(*span[2:]); p = Point(a, b).buffer(.35)
        if height(*P.ground(a, b)) < .1 or any(p.intersects(q) for q in solid) or any(p.intersects(q) for q in ways): continue
        town(f'Stones{rng.choice([0, 1, 2], p=[.12, .4, .48])}', a, b, rng.uniform(0, 360), s=float(rng.uniform(.6, 1.3)))


def landmarks():
    """What people steer by round the lake, at the storyboard's places. Returns the ground each one takes, for the plants to leave clear."""
    from shapely.geometry import Point, Polygon
    roads = [(r['width_m'], np.array(r['points_unreal_cm'])[:, :2]/100) for r in json.loads((root/'ArtSource/LakeRegion/roads.json').read_text())['roads']]
    clear = []
    def set_down(name, x, y, yaw=0., r=1., s=1., sink=0.): put(name, x, y, height(x, y)-sink, yaw, s); clear.append(Point(x, y).buffer(r))
    def beside(name, x, y, side=1., s=1.):
        """Just off the road nearest here, its face to the traffic."""
        wide, pts, k = min(((w, p, int(np.argmin(np.hypot(*(p-(x, y)).T)))) for w, p in roads), key=lambda q: np.hypot(*(q[1][q[2]]-(x, y))))
        d = pts[min(k+1, len(pts)-1)]-pts[max(k-1, 0)]; d /= np.hypot(*d); n = np.array([-d[1], d[0]])*side
        q = pts[k]+n*(wide/2+1.3); set_down(name, *q, math.degrees(math.atan2(-n[1], -n[0]))-90, 1.4, s, .06)
        return q, q-n*2.6+d*.7
    stones = [beside('BoundaryCapernaum', x, y, 1) for x, y in ((946, 611), (1274, 477), (1098, 449))]
    beside('BoundaryChorazin', 992, 245); beside('BoundaryMagdala', 526, 1062); beside('BoundaryMagdala', 428, 1340); beside('BoundaryBethsaida', 1776, 283)
    for x, y in ((925, 45), (654, 331), (950, 640), (645, 837), (374, 837), (388, 1345), (524, 1547), (840, 2144), (1091, 2605), (1927, 2015)): beside('Cairn', x, y, -1, s=float(rng.uniform(.9, 1.25)))
    set_down('Terebinth', 1060, 391, 40, 3.2, 1., .1)
    for a in range(7): t = a*.9; set_down('Stones0', 1060+2.6*math.cos(t), 391+2.6*math.sin(t), a*50, .5, 1.1)
    set_down('Jar', 1061.7, 392.2, 0, .3); set_down('MatReed', 1058.2, 393.3, 30, .9)
    def down(x, y): return math.degrees(math.atan2(height(x, y-2)-height(x, y+2), height(x-2, y)-height(x+2, y)))
    for k, (dx, dy) in enumerate(((-9, -5), (1, -9), (11, -7))): x, y = 1086+dx, 418+dy; set_down('Tomb', x, y, down(x, y)-90, 4.4, 1+.1*(k % 2), .5)
    for k in range(11): x, y = 1086+(k % 4-1.5)*5.4+rng.uniform(-.8, .8), 421+(k//4)*4.6+rng.uniform(-.7, .7); set_down(f'Grave{k % 2}', x, y, 75+rng.uniform(-9, 9), 1.5, float(rng.uniform(.8, 1.05)), .05)
    for k, (dx, dy, s) in enumerate(((0, 0, 1.25), (5.2, 1.8, 1.0), (-4.6, 2.6, .9), (2.2, -4.4, 1.05), (8.8, -2.4, .7), (-7.6, -1.6, .65))): set_down(f'Crag{k % 2}', 1300+dx, 477+dy, k*67, 2.6*s, s, .35)
    for n, dx, dy, yaw in (('AwningReed', 1., 6.2, 10), ('AwningReed', -4.8, 7.4, -25), ('MatReed', .6, 6.2, 20), ('MatReed', -4.6, 7.6, -30), ('Firewood', 4., 7.8, 70), ('Cookpot', 2.8, 9., 0), ('Bowls', 2.1, 9.3, 0), ('BasketEmpty', -1.7, 8.8, 0), ('Jar', -2.2, 6.1, 0)): set_down(n, 1300+dx, 477+dy, yaw, .8)
    set_down('Well', 603, 1720, 20, 2); set_down('Trough', 605.6, 1720.8, 70, 1)
    return clear, stones


def country(clear):
    """Grass, barley, olives and reeds round the town, thinning with distance."""
    from PIL import Image
    from shapely.geometry import Polygon, LineString
    from shapely import contains_xy
    import shapely
    Image.MAX_IMAGE_PIXELS = None
    mask = np.asarray(Image.open(root/'Unreal/Saved/LakeRegion/GroundMask.png'))[..., 0]
    slope = np.hypot(*np.gradient(land[300:1150, 550:1650]))
    houses = [Polygon([P.ground(h['a']+u*math.cos(math.radians(h['turn']))-v*math.sin(math.radians(h['turn'])), h['b']+u*math.sin(math.radians(h['turn']))+v*math.cos(math.radians(h['turn']))) for u, v in ((-w, -d), (w, -d), (w, d), (-w, d))]) for h in plan['houses'] for w, d in [np.array(P.KIT[h['kind']])/2+1.2]]
    solid = shapely.union_all(houses+[Polygon([P.ground(a, b) for a, b in plan['quay']])]+[LineString([P.ground(a, b) for a, b in s['points']]).buffer(s['width']/2+.6) for s in plan['streets']]+clear); shapely.prepare(solid)
    r = np.random.default_rng(5); centre = np.array(P.CENTRE)
    fields = [(-60, 185, 62, 30, 8), (168, 168, 34, 30, -12), (150, 95, 34, 30, 10), (-185, 120, 40, 34, 20)]           # a, b, half across, half up, turn

    def barley(x, y):
        a, b = P.town(x, y); hit = np.zeros(x.shape, bool)
        for fa, fb, w, d, t in fields:
            c, s = math.cos(math.radians(t)), math.sin(math.radians(t)); u, v = (a-fa)*c+(b-fb)*s, -(a-fa)*s+(b-fb)*c
            hit |= (abs(u+3*np.sin(v/9)) < w) & (abs(v+2*np.sin(u/11)) < d)
        return hit

    def lay(names, x, y, size, tilt=True):
        for px, py, k in zip(x, y, size):
            z = height(px, py); gx, gy = height(px+.8, py)-height(px-.8, py), height(px, py+.8)-height(px, py-.8)
            yaw = r.uniform(0, 360); row = [round(px*100, 1), round(py*100, 1), round(z*100, 1), round(yaw, 1), round(float(k), 3), round(float(k), 3), round(float(k), 3)]
            if tilt:                               # lie along the slope
                c, s = math.cos(math.radians(yaw)), math.sin(math.radians(yaw)); ahead, side = (gx*c+gy*s)/1.6, (-gx*s+gy*c)/1.6
                row += [round(math.degrees(math.atan(ahead)), 2), round(-math.degrees(math.atan(side)), 2)]
            places[names[r.integers(len(names))]].append(row)

    def ground_at(x, y): return land[np.rint(y).astype(int), np.rint(x).astype(int)]
    gx, gy = np.meshgrid(np.arange(-430, 430, 2.35), np.arange(-240, 430, 2.35)); x, y = (gx+centre[0]).ravel(), (gy+centre[1]).ravel()
    x, y = x+r.uniform(-.9, .9, x.size), y+r.uniform(-.9, .9, x.size)
    far = np.hypot(x-centre[0], y-centre[1]); z = ground_at(x, y); road_ = mask[np.rint(y).astype(int), np.rint(x).astype(int)]/255.
    steep = slope[np.rint(y).astype(int)-300, np.rint(x).astype(int)-550]; q = np.stack([x, y], -1)
    ok = (z > .75) & (road_ < .35) & (steep < .75) & ~contains_xy(solid, x, y) & (far < 430)
    thick, wet = K.noise(q/14., 21)*.6+K.noise(q/4., 22)*.4, K.noise(q/60., 23)
    crop = barley(x, y); inner = np.zeros(x.shape, bool)
    for ring in plan['town']: inner |= contains_xy(Polygon([P.ground(a, b) for a, b in ring]).buffer(1.5), x, y)
    lay(['Barley'], x[ok & crop & ~inner], y[ok & crop & ~inner], r.uniform(.86, 1.08, (ok & crop & ~inner).sum()))
    grow = ok & ~crop & (thick > np.where(inner, .60, .33))
    kinds = [['GrassGreen0', 'GrassGreen0', 'GrassGreen1'], ['GrassMixed0', 'GrassMixed1'], ['GrassDry0', 'GrassDry0', 'GrassDry1']]
    dry = np.clip(((wet-.5)*3.2+1.05+np.clip(z/60, 0, .6)+np.where(inner, .4, 0)), 0, 2.99).astype(int)
    for k in range(3): i = grow & (dry == k); lay(kinds[k], x[i], y[i], np.where(inner[i], r.uniform(.45, .7, i.sum()), r.uniform(.8, 1.2, i.sum())))
    def strew(names, n, keep, low, high, gap, tilt=False):
        px, py = r.uniform(centre[0]-420, centre[0]+420, n*14), r.uniform(centre[1]-230, centre[1]+420, n*14); zz = ground_at(px, py); i = (mask[np.rint(py).astype(int), np.rint(px).astype(int)] < 60) & ~contains_xy(solid.buffer(gap), px, py) & (np.hypot(px-centre[0], py-centre[1]) < 420) & keep(px, py, zz)
        px, py = px[i], py[i]; chosen = []
        for k in range(len(px)):
            if len(chosen) >= n: break
            if all((px[k]-px[j])**2+(py[k]-py[j])**2 > gap*gap for j in chosen): chosen.append(k)
        lay(names, px[chosen], py[chosen], r.uniform(low, high, len(chosen)), tilt)
        return len(chosen)
    grove = lambda px, py, zz: (zz > 4) & ~barley(px, py) & ((K.noise(np.stack([px, py], -1)/75., 31) > .52) | (np.hypot(px-1078, py-408) < 62))
    palms = strew(['Palm0', 'Palm1'], 46, lambda a, b, zz: (zz > .6) & (zz < 5) & ~barley(a, b), .85, 1.2, 7)
    n = [palms, strew(['Olive0', 'Olive1', 'Olive2'], 330, grove, .8, 1.25, 6.2), strew(['Shrub'], 900, lambda a, b, zz: (zz > .8) & ~barley(a, b), .6, 1.5, 1.6),
         strew(['Boulder0', 'Boulder1'], 420, lambda a, b, zz: (zz > .2) & ~barley(a, b), .4, 1.3, 2.5), strew(['Reeds'], 520, lambda a, b, zz: (zz > -.7) & (zz < .2) & (K.noise(np.stack([a, b], -1)/28., 41) > .42), .7, 1.1, .8)]
    print('CHECK country: palms, olives, shrubs, boulders, reeds', n, 'grass', sum(len(v) for k, v in places.items() if k.startswith('Grass')), 'barley', len(places['Barley']))


def main():
    K.OUT.mkdir(parents=True, exist_ok=True)
    kit = json.loads((OUT/'kit.json').read_text())
    doors = {}
    for h in plan['houses']:
        if h['kind'] == 'synagogue': synagogue(h)
        else:
            state = rng.bit_generator.state
            doors[h['name']] = build_house(h)
            if h['kind'] == 'saltshed': rng.bit_generator.state = state      # added last, and nothing else moves for it
    for name, (kind, mirror, rich) in SHELLS.items():
        if NAME == 'capernaum' or name not in kit: shell(name, kind, mirror, rich)
    dict(capernaum=outdoors, magdala=magdala, chorazin=chorazin, bethsaida=bethsaida, tiberias=tiberias, hippos=hippos, wilds=wilds)[NAME]()
    streets()
    kit.update(K.KIT)
    make_way(kit)
    if NAME == 'capernaum': clear, stones = landmarks(); country(clear)
    lock = OUT/'kit.lock'                          # towns are built side by side, and each adds its houses to the one list
    while True:
        try: lock.mkdir(); break
        except FileExistsError: time.sleep(.05)
    try: kit = json.loads((OUT/'kit.json').read_text()) | K.KIT; (OUT/'kit.json').write_text(json.dumps(kit))
    finally: lock.rmdir()
    missing = [n for n in places if n not in kit and not n.startswith('Tree|')]
    assert not missing, missing
    if NAME != 'capernaum': return write(kit, *dict(magdala=magdala_views, chorazin=chorazin_views, bethsaida=bethsaida_views, tiberias=tiberias_views, hippos=hippos_views, wilds=wilds_views)[NAME]())
    # A walk through town, and where to stand for pictures. Eye and target in town metres, heights above the ground.
    by = {h['name'].split()[0]: h for h in plan['houses']}
    spots = [((-150, 62, 2.2), (-90, 24, 3)), ((-40, road(-40), 1.7), (20, road(20), 2)), ((8, road(8)-1, 1.7), (22, 60, 3)), ((-108, 27, 1.7), (-60, 22, 1.6)), ((-86, -27, 1.9), (-40, 40, 4)), ((19, 41.5, 1.7), (25, 48, 1.0)),
             ((-10, -70, 14), (0, 50, 4)), ((60, 150, 14), (-20, 20, 0)), ((17, 45, 1.7), (-4, 36, 1.4))]
    pts = []
    for e, t in spots:
        for q in (e, t): x, y = P.ground(q[0], q[1]); pts.append([x*100, y*100, (max(height(x, y), 0)+q[2])*100])
    for e, t in (((1046, 402, 1.8), (1060, 391, 4)), ((1090, 434, 1.8), (1086, 414, .8)), ((*stones[2][1], 1.6), (*stones[2][0], .6)), ((1292, 492, 1.7), (1300, 478, 1.5))):
        for q in (e, t): pts.append([q[0]*100, q[1]*100, (height(q[0], q[1])+q[2])*100])
    for key, eye, look in (("Centurion's", (4.3, 6, 1.65), (-4, -9, 1.7)), ('Roman', (.6, 9.4, 1.7), (-.4, -4, 2.)), ('Bathhouse', (1.4, .4, 1.65), (5, -3, .6)), ('S1', (-5.5, -6, 1.65), (3.5, 2, 1.4)), ('W1', (3.5, 6.5, 1.65), (-5, -8, 1.6)), ('S2', (3, 11, 5.0), (0, -14, 1.5)), ('S3', (3, 6, 1.65), (-3, -6, 1.5)), ('S3', (0, -8.4, 1.6), (3, -9, 1.2))):
        h = by[key]; f = -1 if h['mirror'] else 1; yaw = math.radians(-(P.TURN+h['turn'])+(180 if h['front'] > 0 else 0)); gx, gy = P.ground(h['a'], h['b'])
        for q in (eye, look): x, y = q[0]*f, q[1]; pts.append([(gx+x*math.cos(yaw)-y*math.sin(yaw))*100, (gy+x*math.sin(yaw)+y*math.cos(yaw))*100, (h['level']+q[2])*100])
    walk = []
    for q in [(-160, road(-160)), *[(a, road(a)) for a in range(-150, 14, 6)], *[tuple(p) for p in np.array(plan['streets'][1]['points'])[1:]]]: x, y = P.ground(*q); walk.append([x*100, y*100, height(x, y)*100])
    write(kit, pts, walk)


def chorazin():
    """The cistern and oven in the bend of the lane, the press, the threshing floors, and the stonecutter's yard and quarry by the wadi."""
    level = lambda a, b: next(p['level'] for p in plan['pads'] if abs(np.mean([q[0] for q in p['ring']])-a) < 1 and abs(np.mean([q[1] for q in p['ring']])-b) < 1)
    for n, a, b, yaw in (('Well', -5, 8.2, 20), ('Trough', -6.8, 6.6, 100), ('Jar', -3.4, 9.6, 0), ('JarDark', -6.4, 9.6, 0), ('GreatOven', 3.8, 1.2, 200), ('Firewood', 6.4, 2.6, 80), ('Table', 1.5, -.9, 30), ('BasketBread', 2.5, -1.9, 0), ('PlankSeat', -7.5, 9.2, 60)): town(n, a, b, yaw)
    a, b = plan['press']
    for n, x, y, yaw in (('Press', 0, 0, 10), ('AwningReed', -4.4, 1, 80), ('Pithos', -3.6, -2, 0), ('PithosDark', -2.6, -2.6, 0), ('Pithos', -4.6, -1.4, 0), ('BasketOlives', -1.8, 2.9, 0), ('BasketOlives', -1, 3.3, 40), ('BasketEmpty', -.2, 3.1, 0), ('PlankSeat', 3.9, -2.4, -50), ('Olive1', 5.6, 3.4, 0), ('Olive0', -6.2, 4.6, 90), ('Firewood', 3.8, 2.7, 60)): town(n, a+x, b+y, yaw)
    for k, (a, b) in enumerate(plan['floors']):
        z = level(a, b); town('ThreshingFloor', a, b, k*50, z-.02)
        for n, x, y, yaw, s in (('StrawHeap', 1.7, .8, k*70, 1.15), ('StrawHeap', -1.9, -1.8, 100+k*40, .7), ('Sledge', -1.3, 1.7, 40+k*90, 1), ('BasketGrain', .4, -2.5, 0, 1), ('Sacks', 2.2, -2.6, 20, 1)): town(n, a+x, b+y, yaw, z+.05, s)
        town(['StrawHeap', 'Cart', 'BasketEmpty'][k], a-6.4, b-1.5, 60)
    a, b = plan['stoneyard']
    for n, x, y, yaw in (('CutBlocks', -3.4, 3, 20), ('CutBlocks', 2.2, 4.2, 95), ('CutBlocks', -3.8, -3.2, 160), ('CutBlocks', 3.2, -2.6, -30), ('Blocks', -.4, -5.6, 5), ('Drum', .3, .6, 0), ('AwningLinen', -.2, .8, 10), ('Stool', 1.3, 1.1, 0), ('Cart', -6.3, .2, 80), ('Stones0', 0, 3., 0), ('Stones1', 5.3, .6, 0), ('Roller', 1.6, -.9, 60)): town(n, a+x, b+y, yaw)
    a, b = plan['quarry']
    for k in range(11): t = k*.62; r = 5.5+2.4*(k % 3); town(f'Crag{k % 2}', a+r*math.cos(t)*1.3, b+r*math.sin(t), k*77, None, float(rng.uniform(.6, 1.2)), -.4)
    for n, x, y, yaw in (('CutBlocks', 0, .6, 30), ('CutBlocks', 3.8, -2.6, -40), ('CutBlocks', -4.2, -1.6, 120), ('Stones0', 1.6, 2.4, 0), ('Stones0', -1.5, -2.8, 70), ('Ladder', -2.4, 3.5, 0)): town(n, a+x, b+y, yaw)
    a, b = plan['winepress']; z = level(a, b); town('Winepress', a, b, 30, z-.35); town('Shrub', a+4.6, b+2, 0); town('Pithos', a+3.9, b-2.5, 0)
    for a, b, yaw in ((-74, 88, 10), (74, -38, 20), (50, 44, -5)): town('Pen', a, b, yaw)


def bethsaida():
    """The robbed-out wall and gate, the temple going up, the vineyards, the landing, and Philip's toll post at the river."""
    ga, gb = plan['gate']; lanes = [np.array(s['points']) for s in plan['streets'][:4]]
    def crossed(b): return any(np.hypot(*(np.stack([np.interp(np.linspace(0, len(p)-1, 200), range(len(p)), p[:, k]) for k in (0, 1)], -1)-(ga, b)).T).min() < 4.2 for p in lanes)
    for k, b in enumerate(np.arange(-37.5, 45, 3.)):
        if not crossed(b): town(f'OldWall{int(rng.random() < .55)}', ga+rng.uniform(-.2, .2), b, 90+rng.uniform(-3, 3), None, 1., -.15)
    for a in (ga-3.4, ga, ga+3.4):                 # the gate's two towers
        for b in (gb-5.4, gb+5.8): town('OldWall0', a, b, 90 if a == ga else 0, None, (1.05, 1.1, 1.35 if a > ga else 1.05), -.15)
    a, b = plan['well']
    for n, x, y, yaw in (('Well', 0, 0, 0), ('Trough', 2.4, .5, 80), ('Trough', -1.6, 2.2, 10), ('Jar', 1.2, -1.9, 0), ('JarDark', .6, -2.1, 0)): town(n, a+x, b+y, yaw)
    a, b = plan['temple']; z = plan['pads'][0]['level']; town('Temple', a-1, b, 0, z-.05); town('Altar', a+14.2, b, 90)
    for n, x, y, yaw in (('Scaffold', 5.2, -5.3, 0), ('Scaffold', 5.2, 5.3, 180), ('Drum', 13.6, -4.4, 0), ('Drum', 14.9, -4.1, 40), ('Drum', 14.4, 4.6, 0), ('CutBlocks', -4.5, -5.4, 5), ('Blocks', -9, -5.6, 0), ('Cart', 11.2, 6, 20), ('Roller', 12.2, -6.1, 80), ('Ladder', -2, 5, 0), ('Table', 9, -6.2, 0)): town(n, a+x, b+y, yaw)
    down = lambda x, y: math.degrees(math.atan2(height(x, y-2)-height(x, y+2), height(x-2, y)-height(x+2, y)))
    x, y = P.ground(*plan['tomb']); put('Tomb', x, y, height(x, y)-.5, down(x, y)-90, (1.2, 1.2, 1.2))
    from shapely.geometry import Point, Polygon
    lots = [Polygon([(h['a']+u*math.cos(math.radians(h['turn']))-v*math.sin(math.radians(h['turn'])), h['b']+u*math.sin(math.radians(h['turn']))+v*math.cos(math.radians(h['turn']))) for u, v in ((-w, -d), (w, -d), (w, d), (-w, d))]) for h in plan['houses'] for w, d in [np.array(P.KIT[h['kind']])/2+1.4]]+[Polygon(p) for p in plan['town']]
    for ca, cb, w, d, turn in plan['vines']:
        c, s = math.cos(math.radians(turn)), math.sin(math.radians(turn))
        for v in np.arange(-d, d+.1, 2.2):
            for u in np.arange(-w, w+.1, 2.):
                a, b = ca+u*c-v*s, cb+u*s+v*c
                if rng.random() < .95 and not any(q.contains(Point(a, b)) for q in lots): town(f'Vine{rng.integers(2)}', a, b, turn+rng.uniform(-5, 5)+180*rng.integers(2), s=float(rng.uniform(.85, 1.15)))
    a, b = plan['landing']
    for i in range(12): town('Jetty', a, b-1-i*2, 90, .32)
    for i in range(1, 12, 2): town('Mooring', a+(.85 if i % 4 == 1 else -.85), b-1-i*2, 0, .55)
    for x, y, yaw in ((-2.9, -13, 90), (3., -17, 270), (3., -8.5, 90)): town('BoatMoored', a+x, b+y, yaw, .02)
    town('BoatSail', a+60, b-70, 40, .02); town('BoatSail', a-90, b-40, 200, .02)
    for a in (-56, -63, -12, 2, 17):               # drawn up on the shingle
        b = next(q for q in np.arange(-590, -470, .5) if height(*P.ground(a, q)) > .3)+2.8; town('BoatMoored', a, b, 90+rng.uniform(-10, 10), None, 1., .42); town(rng.choice(['NetHeap', 'NetRack', 'BasketFish']), a+4.5, b+3.5, rng.uniform(0, 360))
    for i in range(3):
        for j in range(3): town('FishRack', 4.4+i*4.6, -486.6-j*4.4, rng.uniform(-4, 4))
    for n, a, b, yaw in (('Vat1', 18.2, -489, 90), ('Vat0', 18.2, -493.4, 90), ('SaltHeap', 17.6, -497.5, 0), ('NetRack', -33, -486, 10), ('NetRack', -29, -489.5, 80), ('NetHeap', -31, -491.5, 0), ('BasketFish', -36.6, -499, 0), ('Pithos', -36.4, -500.6, 0), ('Amphora', -44.8, -501, 0), ('AwningBlue', -36, -482, 0), ('Table', -36, -482, 0)): town(n, a, b, yaw)
    a, b = plan['toll']; h = next(h for h in plan['houses'] if 'toll post' in h['name'])
    for n, x, y, yaw in (('AwningRed', 0, 4.6, 0), ('Table', 0, 4.4, 0), ('Stool', 0, 5.6, 0), ('PlankSeat', 2.6, 5.2, 0), ('Sacks', -2.2, 5, 0), ('Pithos', 3.6, 3.6, 0)): town(n, a+x, b+y, yaw)
    town('Pen', h['a']+12.5, h['b']-2, 0); town('ArmsRack', h['a']-3, h['b']+h['front']*9.4, 0)
    wet = [(r, t) for r in np.arange(4, 60, 1.) for t in np.arange(0, 6.28, .1) if height(*P.ground(a+r*math.cos(t), b+r*math.sin(t))) < -.3]
    if wet:                                        # Philip's patrol boat, at the nearest deep water
        r, t = wet[0]; yaw = math.degrees(t)
        for i in range(5): town('Jetty', a+(r-3+i*2)*math.cos(t), b+(r-3+i*2)*math.sin(t), yaw, .32)
        town('BoatMoored', a+(r+4)*math.cos(t)-2.9*math.sin(t), b+(r+4)*math.sin(t)+2.9*math.cos(t), yaw, .02)


def tiberias():
    """The gate, the paved and colonnaded cardo with its shops, the square, the dyers, the racecourse, the palace's painted walls and Hammath's pools."""
    from shapely.geometry import LineString, Point, box as rect
    from shapely.affinity import rotate, translate
    lot = lambda h, g=0.: translate(rotate(rect(-P.KIT[h['kind']][0]/2-g, -P.KIT[h['kind']][1]/2-g, P.KIT[h['kind']][0]/2+g, P.KIT[h['kind']][1]/2+g), h['turn'], origin=(0, 0)), h['a'], h['b'])
    lots = [lot(h) for h in plan['houses']]; gates = []
    for h in plan['houses']:
        f, t = h['front']*(P.KIT[h['kind']][1]/2+1.5), math.radians(h['turn']); u = P.GATE.get(h['kind'], 0)*(-1 if h['mirror'] else 1)*(-1 if h['front'] > 0 else 1)
        gates.append((h['a']+u*math.cos(t)-f*math.sin(t), h['b']+u*math.sin(t)+f*math.cos(t)))
    lanes = [LineString(s['points']).buffer(s['width']/2+.4) for s in plan['streets']]; ga, gb = plan['gate']; sa, sb = plan['square']
    line = np.array(plan['cardo']); line = line[np.argsort(-line[:, 1])]; way = LineString(line); way = LineString([way.interpolate(s) for s in np.arange(0, way.length, 5.)]); wares = ['BasketFish', 'BasketGrain', 'Bowls', 'BasketOlives', 'BasketFigs', 'JarDark', 'Cookpot', 'BasketBread', 'Jar']
    def along(s): p, q = way.interpolate(max(s-.6, 0)), way.interpolate(min(s+.6, way.length)); m = way.interpolate(s); d = np.array([q.x-p.x, q.y-p.y]); d /= np.hypot(*d); return np.array([m.x, m.y]), d, math.degrees(math.atan2(d[1], d[0]))
    level = lambda p: height(*P.ground(*p))
    first, last = 14., next(s for s in np.arange(0, way.length, .5) if along(s)[0][1] < gb+7)
    for s in np.arange(first, last+2.6, 2.6): p, d, t = along(s); paved(p, d, t)
    shops = 0
    for side in (1, -1):
        free = 0
        for s in np.arange(first+1.5, last-1, 3.):
            p, d, t = along(s); n = np.array([-d[1], d[0]])*side; q = p+n*5.05; at = Point(*q); free += 1
            if any(l.intersects(at.buffer(1.5)) for l in lanes) or level(p+n*6.6) < .35: free = 0; continue
            turn = t+(0 if side > 0 else 180); z = level(p)-.04
            if abs(level(q)-z) > 1.3: free = 0; continue
            town('Colonnade', *q, turn+0, z)
            back = p+n*8.55; hit = any(l.intersects(Point(*back).buffer(1.9)) for l in lots); door = min(np.hypot(*(np.array(g)-back)) for g in gates) < 3.7
            if hit or door or not -.6 < level(p+n*10)-z < 3.2 and side < 0: continue
            if level(p+n*10.2) < .2: continue
            shops += 1; f = lambda x, y: (back[0]+(-d[0]*x*side)+(-n[0])*y, back[1]+(-d[1]*x*side)+(-n[1])*y)      # a shop behind the columns
            town('ShopFront', *back, turn, z+.2)
            for x in (-1, 0, 1): town(f'WallRoomL{rng.integers(4)}', *f(x, -1.78), turn+180, z+.2, (1, .8, .85))
            for x in (-1.5, 1.5):
                for y in (-1.2, -.2, .7): town(f'WallRoomL{rng.integers(4)}', *f(x, y), turn+90, z+.2, (1, .7, .80))
                town('PostRoomL0', *f(x, 1.36), turn, z+.2, (.8, .8, .80))
            kind = rng.choice(wares)
            for x in (-1.05, -.45, .15): town(kind if rng.random() < .7 else rng.choice(wares), *f(x, 1.45), rng.uniform(0, 360), z+1.08, .8)
            if shops % 2: town('JarShelf', *f(0, -1.25), turn, z+.2)
            else: [town(rng.choice(['Pithos', 'Amphora', 'Sacks', 'PithosDark', 'BasketGrain', 'Jar']), *f(x, -1.05), rng.uniform(0, 360), z+.22) for x in (-.9, 0, .85)]
    # The gate, and the paved square inside it where every load is checked
    s = min(np.arange(0, way.length, .5), key=lambda s: np.hypot(*(along(s)[0]-(ga, gb)))); p, d, t = along(s); n = np.array([-d[1], d[0]]); z = level(p)
    town('GateArch', *p, t+90, z-.05)
    for k in (-1, 1): town('GateTower', *(p+n*7.1*k), 40*k, z-.1)
    for k in np.arange(-6.5, 8, 2.6): paved(p+d*k, d, t)
    c = np.array(plan['yards'][1][:2])
    for x in (-7.6, 7.6): [town(m, c[0]+x, c[1]+y, w) for m, y, w in (('Table', 1.5, 90), ('Stool', 2.9, 0), ('Sacks', -2.2, 20), ('Pithos', -3.6, 0), ('PlankSeat', 4.6, 90))]
    town('Cart', c[0]-5.6, c[1]-6.2, 70); town('ArmsRack', c[0]-6.4, c[1]+6.8, 0); town('Standard', p[0]-4.4, p[1]+3.4); town('Standard', p[0]+4.4, p[1]+3.4)
    # The market square: columns round three sides, stalls, and a basin in the middle
    z = plan['pads'][0]['level']
    for i in range(7):
        for j in range(5): town('Paving', sa-15+i*5, sb-10+j*5, 0, z+.02)
    for a in np.arange(-15, 15.1, 3): town('Colonnade', sa+a, sb+15.2, 0, z-.05); town('Colonnade', sa+a, sb-15.2, 180, z-.05) if abs(a) > 1 else None
    for k, (a, b) in enumerate(((-11, 6), (-5, 7), (6, 7), (12, 5), (-12, -5), (-6, -7), (7, -7), (13, -4), (-13, .5))):
        town('Stall', sa+a, sb+b, 180*(b < 0), z+.02); town(['AwningBlue', 'AwningRed', 'AwningLinen'][k % 3], sa+a, sb+b, 180*(b < 0), z+.02)
        for x in (-.8, 0, .8): town(rng.choice(wares), sa+a+x, sb+b, 0, z+.80, .85)
    town('Well', sa, sb, 0, z+.02); town('Trough', sa+2.6, sb+.3, 80, z+.02); town('Column', sa-3, sb, 0, z+.02, (1.3, 1.3, 1.9)); town('Column', sa+4.4, sb, 0, z+.02, (1.3, 1.3, 1.9))
    # The dyers: vats before their doors and cloth in every gap
    dyers = [h for h in plan['houses'] if h['quarter'] == 'D']; spots = []
    for k, h in enumerate(dyers):
        w, e = P.KIT[h['kind']]; f = h['front']; c1, s1 = math.cos(math.radians(h['turn'])), math.sin(math.radians(h['turn'])); on = lambda u, v: (h['a']+u*c1-v*s1, h['b']+u*s1+v*c1)
        for u in (-w/2+1.2, w/2-1.2):
            q = on(u, f*(e/2+1.25))
            if min(np.hypot(*(np.array(g)-q)) for g in gates) > 2.6: town(['DyeVatBlue', 'DyeVatRed', 'DyeVatPurple'][int(rng.integers(3))], *q, rng.uniform(0, 360), None, 1., .03)
        town('DyedCloth', *on(rng.uniform(-1, 1), -f*(e/2-2.2)), h['turn'], h['level']+3.62) if k % 2 else None
    for a, b, t in ((-40, 142, 5), (-46, 142.5, -8), (-34, 128.6, 90), (-85, 128, 0), (-92, 127.5, 4)):
        if not any(l.intersects(Point(a, b).buffer(2.4)) for l in lots+lanes): town('DyedCloth', a, b, t)
    # The racecourse
    ra, rb, rt = plan['race']; z = plan['pads'][2]['level']; c1, s1 = math.cos(math.radians(rt)), math.sin(math.radians(rt)); on = lambda u, v: (ra+u*c1-v*s1, rb+u*s1+v*c1)
    for k in range(38):
        u = -55.5+k*3; town('RaceSeats', *on(u, 15.6), rt+0, z)
        if abs(u) > 4.6: town('RaceSeats', *on(u, -15.6), rt+180, z)
    for k in range(18): town('RaceWall', *on(-34+k*4, 0), rt, z)
    for u in (-38.2, 38.2): town('RacePost', *on(u, 0), rt, z)
    for v in np.arange(-10, 10.1, 4): town('ShopFront', *on(-57.5, v), rt+90, z); town('Standard', *on(-55, v+2), 0, z)
    for u in (-20, 0, 20): town('Column', *on(u, 0), rt, z+1.1, (1.1, 1.1, 1.6))
    # The palace: animals on its walls, columns before its doors, and its terrace
    for h in plan['houses']:
        if h['kind'] == 'centurion':
            c1, s1 = math.cos(math.radians(h['turn'])), math.sin(math.radians(h['turn'])); on = lambda u, v: (h['a']+u*c1-v*s1, h['b']+u*s1+v*c1); f = h['front']
            for u in (-9.8, -7.6, -5.4, 5.4, 7.6, 9.8): town('AnimalFresco', *on(u, f*(P.KIT['centurion'][1]/2+.16)), h['turn']+(180 if f > 0 else 0), h['level']+.1)
            for u in (-10.5, -7.5, -4.5, 4.5, 7.5, 10.5): town('Colonnade', *on(u, f*(P.KIT['centurion'][1]/2+1.65)), h['turn']+(180 if f > 0 else 0), h['level']-.22)
            for u in (-13, 13): town('Palm1', *on(u*.72, f*(P.KIT['centurion'][1]/2+6)), rng.uniform(0, 360))
    # Hammath: the hot pools, the sick on their mats, Menekrates and his jars
    pa, pb = plan['pools']
    for a, b, t, s in ((0, 0, 30, 1.), (-9, 6.5, 50, .8)):
        a, b = min(((a+u, b+v) for u in np.arange(-6, 6.1, .5) for v in np.arange(-6, 6.1, .5)), key=lambda q: np.ptp([level((pa+q[0]+3.6*s*math.cos(w), pb+q[1]+3.6*s*math.sin(w))) for w in np.arange(0, 6.2, .5)]+[level((pa+q[0], pb+q[1]))])+.03*math.hypot(q[0]-a, q[1]-b)); x, y = P.ground(pa+a, pb+b); print('CHECK pool at', round(x, 1), round(y, 1)); town('HotPool', pa+a, pb+b, t, None, s, .06)
    for n, a, b, t in (('AwningLinen', 5.4, 3.4, 30), ('AwningReed', -4.6, -5.4, 20), ('PlankSeat', 4.2, 4.6, 120), ('PlankSeat', -5.4, 1.2, 30), ('Stool', -4.4, -4.4, 0), ('Jar', -5.2, -5.2, 0), ('JarDark', -5.6, -4.6, 0), ('Amphora', -4.8, -6, 0), ('Table', -3.6, -5.6, 20)): town(n, pa+a, pb+b, t)
    # Boats drawn up below the fish market
    for b in (62, 50, 6, -28, -52):
        a = next((q for q in np.arange(60, 0, -.5) if level((q, b)) > .25), None)
        if a is not None and not any(l.intersects(Point(a-3, b).buffer(3.4)) for l in lots): town('BoatMoored', a-1.2, b, rng.uniform(-14, 14), None, 1., .42); town('NetHeap', a-5, b+3.2)
    for a, b, t in ((110, 60, 60), (150, -20, 100), (95, 150, 200)): town('BoatSail', a, b, t, .02)
    print('CHECK shops on the cardo', shops)
    # The north gate, where the road from Magdala comes in between the racecourse and the lake; below its wall the beach is open
    p, d = np.array((-20.6, 150.)), np.array((.316, -.949)); n = np.array([-d[1], d[0]]); t = math.degrees(math.atan2(d[1], d[0]))
    town('GateArch', *p, t+90, level(p)-.05)
    for k in (*(-5.1-3*k for k in range(5)), 5.1): q = p+n*k; town('OldWall0', *q, t+90, min(level(q-n*1.4), level(q+n*1.4))-.1, (1.02, 1, 1.5))
    for m, u, v, w in (('AwningRed', 4.6, -4.6, t+90), ('Table', 4.6, -4.8, t+90), ('Stool', 5.4, -5.8, 0), ('ArmsRack', -4.6, -2.6, t+90), ('Standard', -3.2, -2.2, t+90)): q = p+n*u+d*v; town(m, *q, w)


def tiberias_views():
    ga, gb = plan['gate']; sa, sb = plan['square']; pa, pb, pt = plan['palace']; ra, rb, rt = plan['race']; h = next(h for h in plan['houses'] if h['kind'] == 'centurion'); z = lambda p: height(*P.ground(*p))
    line = np.array(plan['cardo']); line = line[np.argsort(line[:, 1])]; at = lambda b: (float(np.interp(b, line[:, 1], line[:, 0])), b)
    return look([((130, 0, 34), (-40, 20, 4)), ((*at(gb+30), 1.8), (*at(gb), 4.6)), ((*at(-96), 1.7), (*at(-60), 3)), ((*at(-30), 1.7), (*at(10), 2.6)), ((sa-16, sb-9, 1.8), (sa+6, sb+4, 1.6)), ((-22, 138.5, 2.2), (-50, 141.5, 1.0)),
                 ((ra+44, rb-2, 7), (ra-20, rb-8, 1)), ((pa+34, pb+16, 3.2), (pa-6, pb+16, 2.6)), ((pa+20, pb+60, 8), (0, 80, -60)), ((plan['pools'][0]+8, plan['pools'][1]+7, 2.1), (*plan['pools'], .2)), ((-150, -40, 30), (0, 60, 0))],
                [at(b) for b in np.arange(gb-14, 140, 6)])


def hippos():
    """The paved main street, the temple behind its wall of statues, the agora with its pork stall, the gymnasium's games, the east gate and the harbor."""
    from shapely.geometry import LineString, Point, box as rect
    from shapely.affinity import rotate, translate
    lots = [translate(rotate(rect(-P.KIT[h['kind']][0]/2, -P.KIT[h['kind']][1]/2, P.KIT[h['kind']][0]/2, P.KIT[h['kind']][1]/2), h['turn'], origin=(0, 0)), h['a'], h['b']) for h in plan['houses']]
    line = np.array(plan['street']); line = line[np.argsort(line[:, 0])]; mid = lambda a: float(np.interp(a, line[:, 0], line[:, 1])); turn = math.degrees(math.atan2(line[-1, 1]-line[0, 1], line[-1, 0]-line[0, 0]))
    level = lambda a, b: height(*P.ground(a, b)); ta, tb = plan['temple']; sa, sb = plan['square']; ga, gb = plan['gate']; ha, hb = plan['harbor']; wares = ['BasketFish', 'BasketGrain', 'Bowls', 'BasketOlives', 'BasketFigs', 'JarDark', 'Cookpot', 'BasketBread', 'Jar', 'Amphora']
    for a in np.arange(-82, ga-3, 2.6): paved(np.array([a, mid(a)]), np.array([math.cos(math.radians(turn)), math.sin(math.radians(turn))]), turn)
    # The temple in its court: a colonnade on three sides, statues along the street wall
    z = plan['pads'][0]['level']
    for i in range(7):
        for j in range(5): town('Paving', ta-15+i*5, tb-9.6+j*5, 0, z)
    town('TempleWhole', ta-3, tb+1, 0, z-.05); town('Altar', ta+13.4, tb+1, 90, z+.02)
    for a in np.arange(-16.5, 16.6, 3): town('Colonnade', ta+a, tb+12.4, 0, z-.05)
    for b in np.arange(-9, 10, 3): town('Colonnade', ta-17.4, tb+b, -90+180, z-.05); town('Colonnade', ta+17.4, tb+b, -90, z-.05)
    for k, a in enumerate(np.arange(-17, 17.1, 1.0)):
        if abs(a) > 1.6: town(f'WallCourtL{rng.integers(4)}', ta+a, tb-12.6, 0, z-.1, (1.004, 1, .62))
    for k, a in enumerate((-15, -11, -7, -3, 3, 7, 11, 15)): town('Statue2' if a == 3 else f'Statue{k % 2}', ta+a, mid(ta+a)+4.35, 0, z)
    # The agora: shops on its south side, columns east and west, the pig on its spit
    z = plan['pads'][1]['level']
    for i in range(8):
        for j in range(5): town('Paving', sa-17.5+i*5, sb-9.8+j*5, 0, z)
    for a in np.arange(-16.5, 16.6, 3):
        town('Colonnade', sa+a, sb-9.4, 180, z-.05); town('ShopFront', sa+a, sb-13., 180, z+.16)
        for x in (-1, 0, 1): town(f'WallRoomL{rng.integers(4)}', sa+a+x, sb-14.8, 0, z+.16, (1, .8, .85))
        for y in (-1.2, -.2, .7): town(f'WallRoomL{rng.integers(4)}', sa+a-1.5, sb-13+y, 90, z+.16, (1, .7, .80))
        kind = rng.choice(wares)
        for x in (-.15, .45, 1.05): town(kind if rng.random() < .7 else rng.choice(wares), sa+a+x, sb-11.55, rng.uniform(0, 360), z+1.04, .8)
        [town(rng.choice(['Pithos', 'Amphora', 'Sacks', 'PithosDark', 'Jar']), sa+a+x, sb-14.05, rng.uniform(0, 360), z+.18) for x in (-.85, 0, .9)] if rng.random() < .55 else town('JarShelf', sa+a, sb-14.25, 180, z+.16)
    for b in np.arange(-5, 11, 3): town('Colonnade', sa-18.2, sb+b, 90, z-.05); town('Colonnade', sa+18.2, sb+b, -90, z-.05)
    for k, (a, b) in enumerate(((-12, 7), (-6, 8), (10, 8), (-12, -1), (-5, -2.5), (12, 0))):
        town('Stall', sa+a, sb+b, 180*(k % 2), z+.02); town(['AwningRed', 'AwningLinen', 'AwningBlue'][k % 3], sa+a, sb+b, 180*(k % 2), z+.02)
        for x in (-.8, 0, .8): town(rng.choice(wares), sa+a+x, sb+b, 0, z+.80, .85)
    for n, a, b, t in (('PorkSpit', 4.5, 1, 25), ('Table', 6.8, 2.6, 25), ('Firewood', 3.2, 3.3, 60), ('Stool', 6.4, -.8, 0), ('Statue0', 0, 6.6, 0), ('Well', -.5, -4.6, 0), ('PlankSeat', 11.5, 4.6, 0), ('PlankSeat', -9, 3.6, 90)): town(n, sa+a, sb+b, t, z+.02)
    # The gymnasium keeps a statue before its door, racks of javelins and benches within
    g = next(h for h in plan['houses'] if h['kind'] == 'centurion')
    for u in (-3.4, 3.4): town('Statue0', g['a']+u, g['b']+15.7, 180, g['level']-.1)
    # The east gate: an arch across the street with one round tower, and wall to the edges of the hill
    town('GateArch', ga, mid(ga), turn+90, level(ga, mid(ga))-.05); town('GateTower', ga, mid(ga)+7.1, 20, level(ga, mid(ga))-.1)
    for side in (1, -1):
        for b in np.arange(12.1 if side > 0 else 5.1, 34, 3.): q = (ga, mid(ga)+side*b); town('OldWall0', *q, 90, level(*q)-.1, (1.02, 1, 1.5))
    # The harbor below: a jetty, boats, nets, and the dues table
    wet = [(r, t) for r in np.arange(2, 60, 1.) for t in np.arange(2.6, 5.3, .1) if height(*P.ground(ha+r*math.cos(t), hb+r*math.sin(t))) < -.5]
    r, t = wet[0]; yaw = math.degrees(t); on = lambda d, s: (ha+d*math.cos(t)-s*math.sin(t), hb+d*math.sin(t)+s*math.cos(t))
    for i in range(12): town('Jetty', *on(r-4+i*2, 0), yaw, .32)
    for i in range(1, 12, 2): town('Mooring', *on(r-4+i*2, .85*(-1)**(i//2)), 0, .55)
    for d, s in ((r+5, -2.9), (r+11, 3.), (r+15, -2.9)): town('BoatMoored', *on(d, s), yaw+90, .02)
    for n, d, s in (('Table', r-8, 2.6), ('Stool', r-8.6, 3.6), ('NetRack', r-9, -4), ('NetHeap', r-7, -5.4), ('BasketFish', r-6.5, 1.8), ('BasketFish', r-6, -1.9), ('Amphora', r-7.4, 1.4)): town(n, *on(d, s), rng.uniform(0, 360))
    for x, y, w in ((1880, 1960, 30), (1850, 2060, 110), (1800, 1990, 200)): put('BoatSail', x, y, .02, w)


def hippos_views():
    ta, tb = plan['temple']; sa, sb = plan['square']; ga, gb = plan['gate']; ha, hb = plan['harbor']; g = next(h for h in plan['houses'] if h['kind'] == 'centurion'); line = np.array(plan['street']); line = line[np.argsort(line[:, 0])]; mid = lambda a: float(np.interp(a, line[:, 0], line[:, 1]))
    return look([((-190, 10, 45), (0, 0, 0)), ((-60, mid(-60), 1.7), (0, mid(0), 2.6)), ((14, mid(14)-2, 1.8), (0, tb-4, 4)), ((ta+14, tb-8, 1.8), (ta-2, tb+2, 4)), ((sa-13, sb+4, 1.8), (sa+8, sb-6, 1.8)), ((sa+9, sb+5, 1.7), (sa+3, sb, .9)),
                 ((g['a']+4, g['b']+6, 1.8), (g['a']-4, g['b']-9, 1.8)), ((ga-26, mid(ga-26), 1.7), (ga, mid(ga)+2, 4.4)), ((-104, -10, 6), (ha, hb, 0)), ((ha+16, hb+12, 5), (ha-14, hb-10, 0)), ((120, 90, 50), (0, 0, -5))],
                [(a, mid(a)) for a in np.arange(90, -84, -6)])


def wilds():
    """The inn's walled yard, five farms, the folds on the hill, the springs at Tabgha, the camps, the ruin mounds, the posts above the shore road and the wadi's bed."""
    from shapely.geometry import LineString, Point, Polygon
    tracks = [LineString(np.array(r['points_unreal_cm'])[:, :2]/100).buffer(r['width_m']/2+1.) for r in json.loads((root/'ArtSource/LakeRegion/roads.json').read_text())['roads']]+[LineString([(a, -b) for a, b in q['points']]).buffer(q['width']/2+.8) for q in plan['streets']]
    lots = [Polygon([(h['a']+u*math.cos(math.radians(h['turn']))-v*math.sin(math.radians(h['turn'])), -h['b']-u*math.sin(math.radians(h['turn']))-v*math.cos(math.radians(h['turn']))) for u, v in ((-w, -d), (w, -d), (w, d), (-w, d))]) for h in plan['houses'] for w, d in [np.array(P.KIT[h['kind']])/2+.4]]
    def at(n, x, y, yaw=0., z=None, s=1., lift=0.): town(n, x, -y, yaw, z, s, lift)
    def group(x, y, items, turn=0.):
        c, k = math.cos(math.radians(turn)), math.sin(math.radians(turn))
        for n, u, v, yaw, *s in items: at(n, x+u*c+v*k, y-u*k+v*c, yaw+turn, None, s[0] if s else 1.)
    def fence(pts, broken=.12, gaps=()):
        """A field wall along these points, open where a track goes through."""
        way = LineString(pts); n = max(1, round(way.length/2.94))
        for k in range(n):
            p, q = (np.array(way.interpolate(way.length*(k+e)/n).coords[0]) for e in (0, 1)); m = (p+q)/2
            if any(t.contains(Point(m)) for t in tracks) or any(t.buffer(.3).contains(Point(e)) for t in lots for e in (p, q, m)) or any(math.hypot(m[0]-x, m[1]-y) < r for x, y, r in gaps): continue
            z = [height(*e) for e in (p, q)]; at('FieldWall2' if rng.random() < broken else f'FieldWall{rng.integers(2)}', *m, math.degrees(math.atan2(-(q-p)[1], (q-p)[0]))+rng.choice([0, 180]), min(z)*.6+max(z)*.4-.12)
    def ring(x, y, r, gap, broken=.1): t = np.linspace(0, 2*math.pi, 40); fence(np.c_[x+r*np.cos(t), y+r*np.sin(t)], broken, [(x+r*math.cos(gap), y+r*math.sin(gap), 1.6)])
    def ruin(x, y, spread, n, seed):
        """Stubs of house walls set square to each other, half swallowed by the mound."""
        g = np.random.default_rng(seed); turn = g.uniform(0, 90)
        for k in range(n):
            u, v = g.uniform(-1, 1, 2)*spread; w, d = g.choice([3., 6., 6., 9.], 2); c, s = math.cos(math.radians(turn)), math.sin(math.radians(turn))
            for e, (p, q, yaw, L) in enumerate(((0, -d/2, 0, w), (0, d/2, 0, w), (-w/2, 0, 90, d), (w/2, 0, 90, d))):
                for i in range(int(L/3)):
                    if g.random() < .38: continue
                    o = -L/2+1.5+i*3; a, b = (p+o, q) if e < 2 else (p, q+o); m = (x+(u+a)*c-(v+b)*s, y+(u+a)*s+(v+b)*c)
                    if not any(t.contains(Point(m)) for t in tracks): at('FieldWall2' if g.random() < .55 else 'OldWall1' if g.random() < .5 else 'FieldWall1', *m, yaw-turn, None, float(g.uniform(.8, 1.05)), -g.uniform(.15, .5))
        for k in range(n*9):
            m = (x+g.normal(0, spread*.75), y+g.normal(0, spread*.75))
            if not any(t.contains(Point(m)) for t in tracks): at(['Stones0', 'Stones1', 'Stones2', 'Boulder0', 'CutBlocks', 'Gravel1'][g.choice(6, p=[.2, .25, .25, .12, .06, .12])], *m, g.uniform(0, 360), None, float(g.uniform(.6, 1.2)))
    # The inn: a walled yard round the well, a stable of awnings along one side, a dog's corner by the door
    x, y = plan['inn']; inn = plan['houses'][0]; ax = inn['a']+15.6
    fence([(ax, y-14), (x+10, y-14), (x+13, y-5), (x+13, y+12), (x+9, y+15), (ax, y+15)], .06, [(x+7, y+4, 3.6)])
    group(x, y, [('AwningReed', -9, -11.5, 0), ('AwningReed', -4.4, -11.5, 0), ('AwningReed', .2, -11.5, 0), ('Trough', -9, -10.2, 0), ('Trough', -4.4, -10.2, 0), ('Trough', .2, -10.2, 0), ('StrawHeap', 5.2, -10.8, 40, .8), ('Cart', 6.8, -6, 70), ('Cart', -8.6, 12, 10), ('Sacks', 5.4, -4, 0), ('Firewood', -12, 9.6, 90), ('Firewood', -12, 11, 90),
                 ('GreatOven', -4.6, 12.2, 0), ('Table', -1, 9.6, 10), ('PlankSeat', -1, 8.5, 10), ('PlankSeat', -1, 10.7, 10), ('Amphora', 1.2, 11.6, 0), ('Pithos', 2.2, 11.8, 0), ('Pithos', 3.2, 11.4, 0), ('AwningLinen', -1, 9.6, 10), ('Palm0', 9.6, 9, 0), ('Olive1', 7.2, 11.6, 60), ('StoneJar', 1.6, 1.8, 0), ('Jar', -1.7, 1.2, 0), ('BasketBread', -1.4, 9.7, 0)])
    # The farms
    for k, h in enumerate(plan['houses'][1:]):
        w, d = np.array(P.KIT[h['kind']])/2; f = h['front']; t = math.radians(h['turn']); L = lambda u, v: (h['a']+u*math.cos(t)-f*v*math.sin(t), -(h['b']+u*math.sin(t)+f*v*math.cos(t)))
        fence([L(*q) for q in ((-w-1.5, d+9), (-w-14, d+7), (-w-15, -d-7), (w+13, -d-9), (w+14, d+6), (w+2, d+9))], .16)
        for n, u, v, yaw, s in (('Pen', w+6.5, -d+5, 0, 1), ('Trough', w+3, -d+7, 90, 1), ('StrawHeap', -w-5, -2, 30, 1.2), ('StrawHeap', -w-6, 2.4, 80, .9), ('Cart', w-3, d+3.6, 20, 1), ('Firewood', -w-1.2, 5, 90, 1), ('Firewood', -w-1.2, 3.8, 90, 1), ('Olive0', -w-9, -d+1, k*50, 1.1), ('Olive2', w+8, d+1, k*80, 1.), ('Sledge', -w-4, 7, 60, 1), ('Stones1', w+3, 2, 0, 1), ('BasketOlives', w+2, d+1.4, 0, 1)):
            m = L(u, v)
            if not any(q.contains(Point(m)) for q in lots+tracks): at(n, *m, h['turn']+yaw, None, s)
    x, y = plan['floor']; z = height(x, y); at('ThreshingFloor', x, y, 25, z-.02)
    for n, u, v, yaw, s in (('StrawHeap', 1.8, .8, 70, 1.2), ('StrawHeap', -1.9, -1.8, 10, .7), ('Sledge', -1.2, 1.8, 40, 1), ('BasketGrain', .4, -2.6, 0, 1), ('Sacks', 2.2, -2.5, 20, 1)): at(n, x+u, y+v, yaw, z+.05, s)
    for cx, cy, w, d, turn in ((162, 562, 13, 9, -8), (236, 578, 8, 12, 4), (140, 655, 13, 12, 10)):
        c, k = math.cos(math.radians(turn)), math.sin(math.radians(turn)); fence([(cx+u*c-v*k, cy+u*k+v*c) for u, v in ((-w-2, -d-2), (w+2, -d-2), (w+2, d+2), (-w-2, d+2), (-w-2, -d-2))], .2, [(cx+k*-d, cy+c*d, 2.4)])
        for v in np.arange(-d, d+.1, 2.2):
            for u in np.arange(-w, w+.1, 2.):
                m = (cx+u*c-v*k, cy+u*k+v*c)
                if rng.random() < .94 and math.hypot(u-w+1.5, v+d-1.5) > 4 and not any(q.buffer(1.2).contains(Point(m)) for q in lots+tracks): at(f'Vine{rng.integers(2)}', *m, -turn+rng.uniform(-5, 5)+180*rng.integers(2), None, float(rng.uniform(.85, 1.15)))
        at('FieldTower', cx+(w-1.5)*c+(d-1.5)*k, cy+(w-1.5)*k-(d-1.5)*c, 40)
    # The folds, with the shepherds' tents and the flat rock with the names on it
    for k, (x, y, r) in enumerate(plan['folds']):
        ring(x, y, r, 1.2+k, .14); at('Trough', x-r*.5, y, k*40); at('StrawHeap', x+r*.35, y-r*.4, k*70, None, .6)
    group(652, 322, [('Tent', 0, 0, 0), ('Firewood', 4.6, 2.2, 80), ('MatRed', -1.2, .2, 0), ('MatReed', 1.2, .1, 5), ('Cookpot', 2.4, 4., 0), ('Stones1', 2.4, 4.2, 0), ('Jar', -2.4, -.8, 0), ('Sacks', 2.2, -1., 0), ('Stool', .8, 4.4, 0)], 25)
    group(663, 352, [('Tent', 0, 0, 0), ('Firewood', -4.6, 1.2, 80), ('MatBlue', 0, .2, 0), ('Bowls', 1.6, 3.2, 0), ('Stones2', 1.6, 3.6, 0)], -140)
    at('FieldTower', 628, 338, 200); at('Boulder1', 646, 338, 20, None, (3.2, 2.6, .55)); at('Terebinth', 634, 366, 0, None, .8, -.1)
    # Tabgha: three springs running together down to the lake, where fishermen wait out the winter
    pools = plan['pools']; low = pools[2]; way = [np.array(low, float)]
    for _ in range(60):
        p = way[-1]; g = np.array([height(p[0]+1.5, p[1])-height(p[0]-1.5, p[1]), height(p[0], p[1]+1.5)-height(p[0], p[1]-1.5)])/3+(0, -.10); way.append(p-g/np.hypot(*g)*1.5)
        if height(*way[-1]) < -.15: break
    brooks = [np.array(way[1:]), *[np.linspace(p, q, max(2, round(math.dist(p, q)/1.5))) for p, q in ((pools[0], low), (pools[1], pools[0]))]]
    for x, y in pools: at('Spring', x, y, rng.uniform(-30, 30), height(x, y)-.02)
    for b in brooks:
        for k in range(1, len(b)-1, 2):
            p = b[k]; d = b[min(k+1, len(b)-1)]-b[k-1]
            if min(math.dist(p, q) for q in pools) > 2.9: at('Brook', *p, math.degrees(math.atan2(-d[1], d[0]))+90, (height(*b[k-1])+height(*b[min(k+1, len(b)-1)]))/2-.06)
    end = brooks[0][-1]
    group(822, 721, [('AwningReed', 0, 0, 0), ('MatReed', .3, 0, 0), ('PlankSeat', -.8, -1.4, 0), ('Firewood', 3, .6, 70), ('Cookpot', 1.6, 2.6, 0), ('Stones1', 1.6, 2.8, 0), ('NetRack', -5, 2, 20), ('NetHeap', -3.4, 4, 0), ('BasketFish', 2.6, 3.6, 0), ('Jar', -1.8, .8, 0), ('Crag1', 6.5, -1.5, 40, .75), ('Crag0', 9.5, .5, 120, .6), ('Palm0', 12, -5, 0), ('Palm1', -9, -8, 0), ('Palm0', -13, 3, 0, .8), ('Palm1', 20, -3, 0, 1.1)])
    for k in range(3): x = 824+k*5; y = next(q for q in np.arange(760, 700, -.25) if height(x, q) > .3); at('BoatMoored', x, y-2, 90+rng.uniform(-12, 12), None, 1., .42)
    for k in range(150):
        b = brooks[rng.integers(3)]; p = b[rng.integers(len(b))]+rng.normal(0, 1.5, 2); near = min(np.hypot(*(q-p).T).min() for q in brooks)
        if near > .95 and not any(t.contains(Point(p)) for t in tracks): at(rng.choice(['Reeds', 'GrassGreen0', 'GrassGreen1']), *p, rng.uniform(0, 360), None, float(rng.uniform(.6, 1.)))
    # The lepers' camp by the shore, and the stone where their bread is left
    group(1451, 430, [('AwningReed', -4, -1.5, 10), ('MatReed', -4, -1.4, 10), ('AwningLinen', 1.6, -3, -14), ('MatReed', 1.6, -2.8, -14), ('AwningReed', 6.4, -.4, 30), ('MatReed', 6.2, -.4, 30), ('AwningReed', -8.6, 1.6, 60), ('MatReed', -8.6, 1.6, 60), ('Firewood', -.6, 2.4, 80), ('Cookpot', 1.2, 2., 0), ('Stones1', 1.2, 2.2, 0), ('Bowls', 2.4, 2.4, 0), ('Jar', -2, .6, 0), ('BasketEmpty', 4, 1.6, 0), ('PlankSeat', .2, 3.8, 5), ('Crag1', -13, -2, 30, .7), ('Crag0', 11.5, -2.4, 90, .6), ('Boulder0', 9, 2.6, 0, 1.2)])
    group(1441, 411, [('FieldStone', 0, 0, 0), ('BasketBread', .7, .5, 0), ('Jar', -.7, .5, 0), ('Bowls', .2, .8, 0)])
    # The bandits' hollow off the Chorazin hill track, a wall half built across its mouth
    group(915, 50, [('Tent', -3, -3.4, 20), ('Tent', 4.6, -1.6, -35), ('AwningReed', -6.2, 2.8, 70), ('Firewood', 1.4, 3, 40), ('Cookpot', .2, 1.8, 0), ('Stones1', .2, 2., 0), ('ArmsRack', -.2, -3.6, 0), ('CutBlocks', 5.4, 4.6, 30), ('CutBlocks', 2.8, 6.8, -20), ('Stones0', 4, 6, 0), ('Sacks', -4.6, .4, 0), ('Amphora', -5.2, 1.2, 0), ('Pithos', -4.8, -.6, 0), ('BasketFigs', -1.4, 2.6, 0), ('Stool', 1.4, .4, 0)])
    fence([(905, 59), (912, 62), (921, 61), (926, 57)], .5)
    for k, t in enumerate(np.linspace(2.4, 6.0, 8)): at(f'Crag{k % 2}', 915+13*math.cos(t), 50+12*math.sin(t), k*61, None, float(rng.uniform(.7, 1.3)), -.4)
    # The posts above the shore road, where the men hang for days and the wood stays
    for k, (x, y) in enumerate(((607, 1787), (611, 1791.5), (616, 1794), (609, 1799), (615, 1803))): at(f'ExecutionPost{k % 2}', x, y, -78+rng.uniform(-8, 8), None, 1., 0)
    for k in range(26): at(rng.choice(['Stones0', 'Stones1', 'Stones2', 'Boulder0']), 612+rng.normal(0, 6), 1796+rng.normal(0, 7), rng.uniform(0, 360), None, float(rng.uniform(.6, 1.2)))
    at('Crag0', 601, 1794, 50, None, 1.1, -.4); at('Crag1', 603, 1801, 10, None, 1., -.4)
    # Two mounds that were towns a thousand years before; the southern one with its round granary floors
    ruin(715, 747, 9, 9, 3); ruin(1137, 2866, 20, 16, 4)
    for x, y, r in ((1140, 2846, 4.2), (1131, 2850, 4.2), (1136, 2838, 4.2)): ring(x, y, r, rng.uniform(0, 6), .5)
    # The plain: the old boat in the mud, and the boundary stone two families quarrel over
    x = 640.; y = next(q for q in np.arange(960, 1100, .25) if height(x, q) < .35); px, py = P.ground(x, -y); places['BoatOld'].append([px*100, py*100, height(px, py)*100-22, 214., 1, 1, 1, -4., 17.])
    group(x, y, [('Reeds', 2.6, 1, 0), ('Reeds', -3, 1.4, 50), ('Reeds', 1, 2.6, 90), ('Stones2', -1, -2.4, 0)])
    at('FieldStone', 572, 1003, 20); fence([(566, 1003), (548, 1003)], .3); fence([(578, 1003), (590, 1003)], .3)
    # Old Malluch's boat on the lake bed
    # Off the point past the springs, by the rock like a sleeping dog, with the lamps of Magdala in sight. LakeTalesC.cpp holds the same place.
    places['BoatOld'].append([79000, 84500, height(790, 845)*100+25, 70., 1, 1, 1, 6., 24.]); group(790, 845.1, [('Stones1', 3, 1, 0), ('Amphora', -2.4, 2.6, 0), ('NetHeap', 1.4, -2.6, 0), ('Crag1', -5, -4, 0, .6)]); at('DogRock', 746, 787, 128, -.35)
    # The surveyors' cairn at the top of Arbel
    top = np.array([(x, y) for x in range(180, 312, 2) for y in range(1395, 1470, 2)]); x, y = top[np.argmax([height(*q) for q in top])]; at('Cairn', x, y, 0, None, 1.15); at('CutBlocks', x+2.6, y+1.2, 30, None, .5)
    # Arbel: the face, brush along the ledge and the brow, fallen rock at the foot, and what the men in the caves live with
    arbel = json.loads((OUT/'arbel.json').read_text())
    for n, x, y, z, yaw in arbel['pieces']: put(n, x, y, z, yaw)
    for line, names, share, spread, low, high in ((arbel['ledge'], ['Weeds', 'Weeds', 'Shrub', 'Stones2'], .5, .5, .45, .8), (arbel['brow'], ['Shrub', 'GrassDry0', 'GrassDry1', 'Boulder1'], 1.6, 2.6, .6, 1.4)):
        for q in line:
            for _ in range(rng.poisson(share)): m = np.array(q[:2])+(rng.normal(0, .3, 2) if len(q) < 4 else np.array(q[3:])*rng.uniform(-spread, .3)+np.array((-q[4], q[3]))*rng.uniform(-1, 1)); put(rng.choice(names), *m, q[2]+.02, rng.uniform(0, 360), float(rng.uniform(low, high)))
    track = next(r['points_unreal_cm'] for r in json.loads((root/'ArtSource/LakeRegion/roads.json').read_text())['roads'] if r['name'] == 'Arbel track'); way = LineString([(q[0]/100, q[1]/100) for q in track]+[q[:2] for q in arbel['ledge'][1:14]])
    for q in arbel['toe']:
        for _ in range(rng.poisson(1.3)):
            m = np.array(q[:2])+rng.normal(0, 2.6, 2)
            if way.distance(Point(*m)) < 2.8: continue
            n = rng.choice(['Boulder0', 'Boulder1', 'Crag0', 'Crag1', 'Stones0', 'Shrub'], p=[.26, .26, .08, .08, .2, .12]); put(n, *m, height(*m)-.2, rng.uniform(0, 360), float(rng.uniform(.35, .6) if n.startswith('Crag') else rng.uniform(.6, 1.6)))
    def inside_cave(k, items):
        x, y, z, yaw = arbel['caves'][k][:4]; c, v = math.cos(math.radians(yaw)), math.sin(math.radians(yaw))
        for n, a, b, turn, *q in items: put(n, x+a*c-b*v, y+a*v+b*c, z+.07+(q[1] if len(q) > 1 else 0), yaw+turn, q[0] if q else 1.)
    inside_cave(2, [('Campfire', 0, -3.2, 0), ('Cookpot', .85, -3.1, 0), ('Firewood', 3.9, -3.4, 85, .8), ('MatRed', -3.2, -3., 80), ('MatReed', -3.4, -4.7, 95), ('MatBlue', -2.2, -6.2, 20), ('MatReed', 2.4, -6., 160), ('MatReed', 3.6, -5., 100), ('ArmsRack', .4, -7., 0), ('Sacks', -1.2, -6.9, 20), ('Amphora', 2.9, -6.9, 0), ('Pithos', 1.9, -7., 0), ('JarDark', 3.6, -6.4, 0), ('Stool', 1.4, -2.4, 0), ('Stool', -1.3, -2.6, 40), ('PlankSeat', .2, -4.7, 4, .8), ('Bowls', 1., -3.3, 0), ('BasketBread', -1.2, -3.8, 0)])
    inside_cave(1, [('MatReed', -1.3, -2.2, 90), ('MatRed', 1.2, -2.4, 85), ('Jar', .2, -3.6, 0), ('Sacks', -.6, -3.7, 0)]); inside_cave(3, [('Pithos', -1.4, -3.4, 0), ('Pithos', -.6, -3.8, 0), ('Amphora', .3, -3.9, 0), ('BasketGrain', 1.2, -3.2, 0), ('Sacks', 1.6, -2.2, 30), ('BasketFish', -1.5, -2.2, 0)])
    inside_cave(0, [('StrawHeap', 0, -3., 0, .7), ('Trough', 1.8, -2., 80), ('Stones1', -1.4, -2.4, 0)]); inside_cave(4, [('Grave1', 0, -2.6, 0, .9), ('Lamp' if (OUT/'Lamp.bin').exists() else 'Jar', 1.1, -2., 0)])
    # The wadi: a bed of stones the winter floods have rolled down
    bed = np.array(plan['bed']); step = np.gradient(bed, axis=0); side = np.stack([-step[:, 1], step[:, 0]], -1)/np.hypot(*step.T)[:, None]
    for k in range(len(bed)*16):
        i = rng.integers(len(bed)); o = rng.normal(0, 1.5); m = bed[i]+side[i]*o+rng.uniform(-.8, .8, 2)
        if any(t.contains(Point(m)) for t in tracks) or height(*m) < .1: continue
        big = abs(o) > 1.6 and rng.random() < .5; at(rng.choice(['Boulder0', 'Boulder1', 'Stones0']) if big else rng.choice(['Stones1', 'Stones2', 'Gravel0', 'Gravel1', 'Gravel2']), *m, rng.uniform(0, 360), None, float(rng.uniform(.5, 1.1) if big else rng.uniform(.8, 1.5)))
    for k in range(70):
        i = rng.integers(len(bed)); m = bed[i]+side[i]*rng.choice([-1, 1])*rng.uniform(3.4, 5.5)
        if not any(t.contains(Point(m)) for t in tracks+lots) and height(*m) > .3: at(rng.choice(['Shrub', 'Shrub', 'Reeds']), *m, rng.uniform(0, 360), None, float(rng.uniform(.8, 1.7)))
    # The Tiberias road where it bends under the ridge: the big rock above it, the white stone beside it, and the scrub between them where men can lie. DeathAndTaxes.cpp holds the same places.
    at('BigRock', 706, 704, -48, None, 1., -.25); at('WhiteStone', 721.7, 727.4, 30)
    own = np.random.default_rng(1225)
    for x, y, u, v in ((722.3, 709.6, .88, .48), (728.5, 700.7, .79, .61), (717.4, 715.8, .66, .74), (742.5, 695.2, -.23, .97), (725.0, 704.6, .84, .54), (710.4, 706.6, .5, .87)):
        for k in (-1, 0, 1): at('Shrub', x+u*1.25-v*k*.95+own.uniform(-.2, .2), y+v*1.25+u*k*.95+own.uniform(-.2, .2), own.uniform(0, 360), None, float(own.uniform(1., 1.5)))
    for k in range(60):
        x, y = own.uniform(694, 760), own.uniform(684, 740)
        if any(t.buffer(1.2).contains(Point(x, y)) for t in tracks) or math.hypot(x-706, y-704) < 6 or y > 734: continue
        at(['Shrub', 'Shrub', 'Shrub', 'Boulder0', 'Boulder1', 'Stones0', 'GrassDry1'][own.integers(7)], x, y, own.uniform(0, 360), None, float(own.uniform(.8, 1.6)))
    # The Jordan's ford: a willow brought down by the flood below the crossing, the ferryman's raft, and the pilgrims' resting place under a terebinth on the way there. HalfwayThere.cpp holds the same places.
    at('FallenTree', 1242.6, 3012.5, -18, .08); at('Raft', 1274.5, 2979, -101); at('Terebinth', 1140.5, 2868.5, 40); at('Campfire', 1146.6, 2867.4); at('Cairn', 1331, 3024.5, 20)
    for n, x, y, yaw, s in (('Stones0', 1145.2, 2866.1, 40, .7), ('Stones1', 1148.4, 2868.9, 120, .6), ('Boulder1', 1241, 2968, 70, 1.3), ('Boulder0', 1273.5, 3003.5, 20, 1.1), ('Boulder1', 1277, 2988.5, 140, 1.2), ('Firewood', 1144.6, 2871.5, 60, .8)): at(n, x, y, yaw, None, s)
    # The old shepherd's hut on the flat past the lepers' rocks, open to the west, and Ishmael's table in the square at Chorazin. NobodyHome.cpp and BorrowedTime.cpp hold the same places.
    low = (1, 1, .86); wall = lambda k: f'WallCourt{k % 4}'
    group(1488, 418, [*[(wall(k), 2.5, -1.5+k, 90, low) for k in range(4)], *[(wall(k+s), k-2., 2.3*s, 0, low) for s in (-1, 1) for k in range(5)], *[(wall(k), -2.5, v, 90, low) for k, v in enumerate((-1.75, 1.75))], ('PostCourt0', 2.5, -2.3, 0, low), ('PostCourt1', 2.5, 2.3, 0, low),
                      ('AwningReed', 0, 0, 0, (1.72, 2., .98)), ('MatReed', 1.2, -.7, 90), ('MatReed', 1.2, .5, 90), ('Jar', -1.6, 1.5, 0), ('Firewood', 3.7, .4, 90, .8), ('Stones1', -4.2, 2.4, 20), ('Stones0', 4.2, -2.4, 70, .8)])
    group(1059, 137.5, [('AwningRed', 0, 0, 90), ('Table', 0, 0, 90), ('Sacks', 1.9, 1.3, 20), ('Amphora', 1.8, -1.2, 0)])
    # The stream below the town, with a mill beside it and Phineas's orchard. What follows is held by LakeTalesC.cpp and LakeTalesD.cpp too.
    own = np.random.default_rng(28)
    def scrub(names, x, y, wide, deep, n, low=.6, high=1.1, keep=lambda x, y: True):
        for _ in range(n):
            q = own.uniform(x-wide, x+wide), own.uniform(y-deep, y+deep)
            if keep(*q) and not any(t.contains(Point(q)) for t in tracks+lots): at(names[own.integers(len(names))], *q, own.uniform(0, 360), None, float(own.uniform(low, high)))
    line = LineString([(1283, 330), (1284, 342), (1287, 353), (1291, 369), (1296, 378), (1304, 389), (1311, 402), (1316, 412), (1320, 421), (1322, 430), (1324, 440), (1327, 450), (1329, 458)]); n = int(line.length/2.6)
    for k in range(n):
        p, q = (np.array(line.interpolate(line.length*(k+e)/n).coords[0]) for e in (0, 1)); m = (p+q)/2; at('Brook', *m, math.degrees(math.atan2(-(q-p)[1], (q-p)[0]))+90, (height(*p)+height(*q))/2-.07, (.72, 1., 1.))
    at('Spring', 1319.4, 420, 25, height(1319.4, 420)-.05, (.42, .42, .8)); scrub(['Reeds', 'GrassGreen0', 'GrassGreen1', 'GrassGreen0'], 1304, 392, 26, 62, 900, .5, .9, lambda x, y: 1.1 < line.distance(Point(x, y)) < 2.6)
    group(1303.5, 405, [('AwningReed', 0, 0, 0), ('Mill', 0, .2, 0), ('Sacks', 1.8, -1, 20), ('Stool', -1.6, .8, 0), ('BasketGrain', 1.6, 1.4, 0)])
    fence([(1326, 385), (1346, 385), (1346, 409), (1326, 409)], .12); fence([(1326, 409), (1326, 385)], .2, [(1326, 392, 2)])
    for u in range(4):
        for v in range(4): at(('OliveFig0', 'Olive1')[(u+v) % 2], 1329+u*4.7, 388.4+v*5.6, own.uniform(0, 360), None, float(own.uniform(.8, 1.05)))
    # Reeds along the shore west of the town, where a boar may lie up
    scrub(['Reeds'], 918, 703, 38, 16, 520, .75, 1.15, lambda x, y: -.35 < height(x, y) < .55 and math.hypot(x-921, y-698) > 5)
    # A threshing floor beside the barley, over the town
    z = height(1137, 357); at('ThreshingFloor', 1137, 357, 10, z-.02)
    for n, u, v, yaw, s in (('StrawHeap', 4.6, -4.4, 70, 1.3), ('StrawHeap', -5.4, -3.8, 10, 1.), ('Sledge', -5.6, 3.4, 40, 1), ('Sacks', 5.6, 2.4, 20, 1), ('Sacks', 5.9, 1.2, 80, 1)): at(n, 1137+u, 357+v, yaw, None, s)
    # Hosea's figs in the plain: a wall with a gap to the road, and the one tree that stands over the rest
    fence([(619, 906), (645, 906), (645, 932), (619, 932), (619, 906)], .1, [(619, 919, 1.7)])
    for u in range(5):
        for v in range(5):
            if (u, v) != (2, 2): at('OliveFig0', 622+u*5+own.uniform(-.5, .5), 909+v*5+own.uniform(-.5, .5), own.uniform(0, 360), None, float(own.uniform(.85, 1.15)))
    at('OliveFig1', 632, 919, 40); group(622, 934.6, [('AwningReed', 0, 0, 0), ('Stool', -.8, .4, 0), ('Table', .8, .2, 0), ('BasketFigs', .9, 1.3, 0), ('BasketFigs', 1.6, .9, 30), ('BasketEmpty', -1.7, 1., 0), ('Ladder', 3.2, -1.2, 80)])
    # Philip's toll men on the inlet below Bethsaida: a mud hut, a pen, a table in the shade, and their boat
    group(1701, 536, [*[(wall(k), 2.5, -1.5+k, 90, low) for k in range(4)], *[(wall(k+s), k-2., 2.3*s, 0, low) for s in (-1, 1) for k in range(5)], *[(wall(k), -2.5, v, 90, low) for k, v in enumerate((-1.75, 1.75))], ('PostCourt0', 2.5, -2.3, 0, low), ('PostCourt1', 2.5, 2.3, 0, low),
                      ('AwningReed', 0, 0, 0, (1.72, 2., .98)), ('MatReed', 1.2, .5, 90), ('Pen', -1.5, -7.5, 0), ('AwningRed', -5.8, 1., 90), ('Table', -5.8, 1., 90), ('Stool', -4.7, 1., 0), ('ArmsRack', 3.4, .4, 90), ('Sacks', -4.4, -1.6, 20), ('Amphora', -7, 2.6, 0)])
    at('BoatMoored', 1685.6, 561, 80, None, 1., .3)


def wilds_views():
    v = lambda x, y, z: (x, -y, z); bed = plan['bed']; i, j = bed[len(bed)//2], bed[len(bed)//2-14]; arbel = json.loads((OUT/'arbel.json').read_text()); L, c = arbel['ledge'], arbel['caves'][2]
    pts, walk = look([(v(626, 1742, 7), v(590, 1718, 2)), (v(612, 1728, 1.7), v(598, 1714, 1.2)), (v(262, 668, 14), v(190, 600, 0)), (v(232, 617, 1.8), v(196, 616, 1.6)), (v(178, 578, 1.8), v(160, 560, 1.6)), (v(668, 366, 9), v(640, 326, 0)), (v(655, 330, 1.7), v(652, 322, 1.)),
                      (v(838, 726, 5), v(812, 710, 0)), (v(812, 719, 1.7), v(806, 712, .2)), (v(1462, 440, 3), v(1449, 429, .6)), (v(925, 64, 3), v(914, 49, .8)), (v(622, 1804, 1.7), v(609, 1790, 2.2)), (v(738, 770, 6), v(714, 746, 0)), (v(1160, 2850, 7), v(1136, 2850, 0)), (v(645, 1012, 2), v(640, 1006, 0)), (v(*i, 1.7), v(*j, .5)),
                      (v(300, 1290, 30), v(225, 1405, 14)), (v(306, 1378, 1.7), v(280, 1382, 9))], [(249, -618), (228, -616), (200, -618), (172, -617)])
    track = next(r['points_unreal_cm'] for r in json.loads((root/'ArtSource/LakeRegion/roads.json').read_text())['roads'] if r['name'] == 'Arbel track'); t = math.radians(c[3]); k = min(range(len(L)), key=lambda k: math.dist(L[k][:2], c[:2]))
    walk = [list(q) for q in track[-9:]]+[[v*100 for v in q] for q in L[1:k+2]]+[[(c[0]+5*math.sin(t))*100, (c[1]-5*math.cos(t))*100, c[2]*100]]       # the way up to the caves
    off = lambda a, b, z: [(c[0]+a*math.cos(t)-b*math.sin(t))*100, (c[1]+a*math.sin(t)+b*math.cos(t))*100, (c[2]+z)*100]
    for e, q in (([w*100 for w in L[34][:2]]+[L[34][2]*100+175], [w*100 for w in L[46][:2]]+[L[46][2]*100+140]), (off(1.2, .6, 1.7), off(-.4, -6, .9)), (off(-3, -6, 1.6), off(1.4, 2, 1.3))): pts += [e, q]
    return pts, walk


def chorazin_views():
    s = {q['name']: q['points'] for q in plan['streets']}; f = plan['floors'][1]
    return look([((-40, -120, 24), (0, 10, 4)), ((-50, -22.5, 1.7), (-20, -4, 2)), ((-13, -3, 1.7), (3, 6, 1.4)), ((5, 14, 1.8), (-4, 44, 5)), ((-14, 62, 1.8), (30, 58, 1.6)), ((f[0]+2, f[1]-10, 2.8), (f[0]-1, f[1]+1, .3)), ((-44, -58, 1.9), (-54, -50, .7)), ((7, -26, 1.7), (3, -46, 1.4)), ((-88, -30, 2.2), (-98, -23, .8)), ((-77, -91, 2.6), (-72, -84, .2)), ((40, 120, 26), (0, 0, 0))],
                s['Village lane'])


def bethsaida_views():
    s = {q['name']: q['points'] for q in plan['streets']}
    return look([((-30, -120, 30), (10, 20, 0)), ((-2, -34, 1.7), (3, 8, 3)), ((-36, 14.4, 1.7), (0, 9, 2)), ((80, 61, 2.4), (62, 54, 3.4)), ((44, 8.6, 1.8), (58, 11, 2)), ((-14, 30, 2), (-6, 18, .8)), ((8, -36, 2.4), (30, -56, .6)), ((-24, -470, 6), (-46, -520, 0)), ((26, -502, 2), (8, -488, 1)), ((-108, -196, 2), (-96, -206, 1.2)), ((130, 100, 40), (20, 10, 0))],
                s['Main street'])


def look(views, way):
    pts = []
    for e, t in views:
        for q in (e, t): x, y = P.ground(q[0], q[1]); pts.append([x*100, y*100, (max(height(x, y), 0)+q[2])*100])
    walk = [[*(np.array(P.ground(*q))*100).tolist(), height(*P.ground(*q))*100] for q in way]
    return pts, walk


def magdala_views():
    pts, walk = [], []
    for e, t in (((-20, -140, 26), (-20, -20, 0)), ((20, -54, 2.9), (-60, -54, 2.2)), ((-34, -52, 2.9), (-40, -28, 2.6)), ((-95, -51.5, 2.9), (-120, -40, 1.6)), ((-60, road(-60), 1.7), (-10, road(-10), 2)),
                 ((-30, SECOND, 1.7), (30, SECOND, 1.7)), ((14, -55, 2.9), (32, -44, 6)), ((86, 61.7, 1.75), (86, 69, 1.0)), ((58.3, 62.9, 1.75), (56.8, 66.6, -.4)), ((150, 160, 30), (0, 0, 0)), ((92, -47, 1.7), (60, -45, 1.4))):
        for q in (e, t):
            x, y = P.ground(q[0], q[1]); room = [h['level'] for h in plan['houses'] if abs(q[0]-h['a']) < P.KIT[h['kind']][0]/2 and abs(q[1]-h['b']) < P.KIT[h['kind']][1]/2 and q[2] < 5]
            pts.append([x*100, y*100, ((room[0] if room else max(height(x, y) if q[1] > -50 else 0, 0))+q[2])*100])
    for q in [(150, road(150)), *[(a, road(a)) for a in range(144, 48, -6)], (48, road(48)), (48, 20), (48, SECOND), (20, SECOND), (-4, SECOND), (-30, SECOND), (-56, SECOND), (-56, 20), (-56, road(-56)), (-50, road(-50)), (-44.5, road(-44.5)), (-44.5, -33), (-44.5, -53), (-60, -54), (-90, -54), (-120, -54)]:
        x, y = P.ground(*q); walk.append([x*100, y*100, (height(x, y) if q[1] > -50 else 1.16)*100])
    return pts, walk


def settle(kit):
    """On sloping ground, lay stones and weeds along the slope, sink what stands on it to its lowest corner, and take out what the slope is too steep for."""
    flat = ('Gravel', 'Stones', 'Weeds', 'Net', 'Mat'); rooted = ('Boulder', 'Shrub', 'Palm', 'Olive', 'Terebinth', 'Vine', 'FieldWall', 'OldWall', 'FieldTower', 'Crag', 'Well')
    leave = ('Post', 'Wall', 'Window', 'Door', 'Gate', 'Notch', 'Footing', 'House', 'Ashlar', 'Step', 'Column', 'Portico', 'Pool', 'BathVault', 'Lookout', 'Quay', 'Paving', 'ShopFront', 'RitualBath', 'TowerFloor', 'Arbel', 'Fresco', 'Grass', 'Barley', 'Reeds', 'Boat', 'RaceSeats', 'Spring', 'Brook', 'HotPool')
    laid = sunk = gone = 0
    # An olive this near a doorway grows through the wall and shuts the way in. A palm carries its leaves over the roof.
    doors = np.array([q[:2] for n, rows in places.items() if n.startswith('Doorway') for q in rows] or [(1e9, 1e9)])
    for n in ('Olive0', 'Olive1', 'Olive2'):
        near = [q for q in places.get(n, []) if np.hypot(*(doors-q[:2]).T).min() < 320]
        if near: places[n] = [q for q in places[n] if q not in near]; places.setdefault('Palm0' if n == 'Olive0' else 'Palm1', []).extend(near)
    for n, rows in places.items():
        if n not in kit or n.startswith(leave) or kit[n]['low'][2] < -40 and not n.startswith(rooted): continue
        lo, hi = kit[n]['low'], kit[n]['high']; keep = []
        if n.startswith('Gravel'): rows = [[q[0]+90*q[4]*math.cos(w), q[1]+90*q[4]*math.sin(w), q[2], (q[3]+k*77) % 360, *q[4:]] if k else q for q in rows for k in range(7) for w in (math.radians(q[3]+k*60),)]; [q.__setitem__(2, round(height(q[0]/100, q[1]/100)*100, 1)) for q in rows if abs(q[2]/100-height(q[0]/100, q[1]/100)) < .6]
        for q in rows:
            x, y, z = (v/100 for v in q[:3]); c, s = math.cos(math.radians(q[3])), math.sin(math.radians(q[3])); keep.append(q)
            if len(q) > 7 or abs(z-height(x, y)) > .3: continue
            at = lambda u, v: height(x+(u*c-v*s)/100, y+(u*s+v*c)/100)
            if n.startswith(flat):
                w = max(hi[0]-lo[0], 60)/2*q[4]; g = [(u*w, v*w, at(u*w, v*w)) for u in (-1, -.5, 0, .5, 1) for v in (-1, -.5, 0, .5, 1)]; ahead, side = (100*sum(p[i]*p[2] for p in g)/sum(p[i]**2 for p in g) for i in (0, 1)); mean = sum(p[2] for p in g)/25
                over = sorted(mean+(ahead*p[0]+side*p[1])/100-p[2] for p in g)[20]; q[2] = round((mean-min(max(over, 0), .06))*100, 1)
                if math.hypot(ahead, side) > .02: q += [round(math.degrees(math.atan(ahead)), 2), round(-math.degrees(math.atan(side)), 2)]; laid += 1
                continue
            under = z+max(lo[2], 0)*q[6]/100-min(at(u*q[4]*.8, v*q[5]*.8) for u in (lo[0], hi[0]) for v in (lo[1], hi[1])); tall = (hi[2]-max(lo[2], 0))*q[6]/100
            if under < .05: continue
            if under > .55*tall and not n.startswith(rooted): keep.pop(); gone += 1
            else: q[2] = round(q[2]-min(under, .4*tall)*100, 1); sunk += 1
        places[n] = keep
    print('CHECK on slopes: laid along', laid, 'sunk', sunk, 'taken out', gone)


def write(kit, pts, walk):
    settle(kit)
    (OUT/('town.json' if NAME == 'capernaum' else f'{NAME}.json')).write_text(json.dumps(dict(places=places, spots=pts, walk=walk)))
    n = {k: len(v) for k, v in places.items()}
    tri = sum(kit[k]['triangles']*v for k, v in n.items() if k in kit)
    print('CHECK', sum(n.values()), 'placed from', len(n), 'pieces;', f'{tri/1e6:.0f}M triangles drawn if all were seen')


road_line = np.array(plan['streets'][0]['points']); road_line = road_line[np.argsort(road_line[:, 0])]
SECOND = 55.
def road(a): return float(np.interp(a, road_line[:, 0], road_line[:, 1]))


if __name__ == '__main__':
    main()
