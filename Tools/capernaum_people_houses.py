"""Where everything stands in each house of Capernaum: rooms, yard, furniture, and what can be walked to."""
import ast, json, math, sys
from pathlib import Path
import numpy as np
from scipy import ndimage
from scipy.sparse import coo_matrix
from scipy.sparse.csgraph import connected_components, dijkstra
root = Path(__file__).resolve().parents[1]; sys.path.insert(0, str(root/'Tools'))
import capernaum_plan_kit as P
C, S = .8746197, .4848096
to_world = lambda a, b: (112230+100*(a*C-b*S), 58190+100*(-a*S-b*C))
def to_town(X, Y): x, y = (X-112230)/100, (Y-58190)/100; return x*C-y*S, -x*S-y*C
_src = (root/'Tools/capernaum_town.py').read_text(encoding='utf-8')
exec(compile(ast.Module([n for n in ast.parse(_src).body if isinstance(n, ast.FunctionDef) and n.name in ('rooms', 'inside')], []), 'rooms', 'exec'))


class Walk:
    """The game's own walking map."""
    def __init__(self, file=root/'Unreal/Content/Town/capernaum.walk', step=41.9):
        raw = file.read_bytes(); self.low = np.frombuffer(raw, 'f4', 2); self.w, self.d = np.frombuffer(raw, 'i4', 2, 8); n = self.w*self.d
        self.high = np.frombuffer(raw, 'i2', n, 16).reshape(self.d, self.w)/8.+(np.frombuffer(raw, 'f4', 1, 16+n*4)[0] if len(raw) == 20+n*4 else 0); self.free = np.frombuffer(raw, 'u1', n, 16+n*2).reshape(self.d, self.w) > 0
        self.tight = np.frombuffer(raw, 'u1', n, 16+n*3).reshape(self.d, self.w)
        self.side = 374/self.w if abs(374/self.w-.4) < .01 else .4
        ids = np.arange(n).reshape(self.d, self.w); I, J = [], []
        for u, v in ((np.s_[:, :-1], np.s_[:, 1:]), (np.s_[:-1], np.s_[1:])):
            ok = self.free[u] & self.free[v] & (abs(self.high[u]-self.high[v]) <= step); I.append(ids[u][ok]); J.append(ids[v][ok])
        I, J = map(np.concatenate, (I, J)); self.part = connected_components(coo_matrix((np.ones(len(I)), (I, J)), (n, n)), False)[1].reshape(self.d, self.w)
        self.main = np.bincount(self.part[self.free]).argmax(); self.good = self.free & (self.part == self.main)
        self.room = ndimage.distance_transform_edt(self.good)*self.side          # metres to the nearest thing in the way
    def cell(self, a, b): return int((b-self.low[1])/self.side), int((a-self.low[0])/self.side)
    def ok(self, a, b):
        j, i = self.cell(a, b); return 0 <= j < self.d and 0 <= i < self.w and bool(self.good[j, i])
    def lands(self, a, b):
        """Whether the square the game picks for this place can be walked to. It likes open ground."""
        j, i = self.cell(a, b); q = [(u*u+v*v+self.tight[j+v, i+u]*.5, v, u) for v in range(-6, 7) for u in range(-6, 7) if 0 <= j+v < self.d and 0 <= i+u < self.w and self.free[j+v, i+u]]
        return bool(q) and bool(self.good[j+min(q)[1], i+min(q)[2]])
    def way(self, a, b, c, d, most=600):
        """How far it is to walk from the one place to the other, in metres, if it is no farther than the most."""
        if not (self.ok(a, b) and self.ok(c, d)): return 1.9*math.hypot(c-a, d-b)
        if not hasattr(self, 'net'):
            self.num = np.full(self.good.shape, -1); self.num[self.good] = np.arange(self.good.sum()); I, J, L = [], [], []
            for v, u in ((0, 1), (1, 0), (1, 1), (1, -1)):
                p = np.s_[:self.d-v, max(0, -u):self.w-max(0, u)]; q = np.s_[v:, max(0, u):self.w+min(0, u)]; ok = self.good[p] & self.good[q] & (abs(self.high[p]-self.high[q]) <= 41.9)
                if v and u: ok &= self.good[np.s_[v:, max(0, -u):self.w-max(0, u)]] & self.good[np.s_[:self.d-v, max(0, u):self.w+min(0, u)]]
                I.append(self.num[p][ok]); J.append(self.num[q][ok]); L.append(np.full(ok.sum(), math.hypot(v, u)*self.side))
            n = int(self.good.sum()); self.net = coo_matrix((np.concatenate(L), (np.concatenate(I), np.concatenate(J))), (n, n)).tocsr(); self.net = self.net+self.net.T; self.ways = {}
        n, m = self.num[self.cell(a, b)], self.num[self.cell(c, d)]
        if (n, m, int(most)) not in self.ways:      # nobody who gets there in time has been farther from the middle than half the way
            j, i = self.cell((a+c)/2, (b+d)/2); r = int(most/2/self.side)+2; near = self.num[max(0, j-r):j+r+1, max(0, i-r):i+r+1]; near = near[near >= 0]
            far = math.inf
            if n in near and m in near: far = float(dijkstra(self.net[near][:, near], True, int(np.searchsorted(near, n)), limit=most)[np.searchsorted(near, m)])
            self.ways[n, m, int(most)] = far
        return self.ways[n, m, int(most)]
    def late(self, was, to, pace, time):
        """Whether he could not be there in this many seconds, walking round what is in the way."""
        far, can = math.hypot(to[0]-was[0], to[1]-was[1]), .85*time*pace/100
        return 1.5*far > can or 5*far > can and 1.5*self.way(*was[:2], *to[:2], can/1.5+1) > can
    def line(self, a, b, c, d):
        """Whether one could walk straight from the one place to the other."""
        n = int(math.hypot(c-a, d-b)/.2)+1; return all(self.ok(a+(c-a)*k/n, b+(d-b)*k/n) for k in range(n+1))
    def firm(self, spots, away=3, lie=2):
        """Moves those that the game could take for ground out of reach to the nearest square that it cannot."""
        sure = lambda a, b: all(self.lands(a+i, b+j) for i in (-.03, .03) for j in (-.03, .03)); n = 0
        for s in spots:
            if s[4] == lie or sure(*s[:2]): continue
            j, i = self.cell(*s[:2])
            for v, u in sorted(((v, u) for v in range(-15, 16) for u in range(-15, 16)), key=lambda q: q[0]**2+q[1]**2):
                a, b = float(self.low[0]+(i+u+.5)*self.side), float(self.low[1]+(j+v+.5)*self.side)
                if self.ok(a, b) and sure(a, b): s[0], s[1], s[2] = round(a, 2), round(b, 2), round(self.z(a, b), 1) if s[4] == 0 else s[2]; n += 1; break
            else: print('no ground near', s)
        print(n, 'moved onto firm ground')
    def z(self, a, b): return float(self.high[self.cell(a, b)])
    def clear(self, a, b): return float(self.room[self.cell(a, b)])


class House:
    def __init__(self, h, things):
        self.h, self.name = h, h['name']; self.X, self.Y, self.R, self.stair, self.gate = rooms(h['kind'])
        self.flip = -1 if h['mirror'] else 1; self.yaw0 = -(P.TURN+h['turn'])+(180 if h['front'] > 0 else 0); g = P.ground(h['a'], h['b']); self.g = g
        self.c, self.s = math.cos(math.radians(self.yaw0)), math.sin(math.radians(self.yaw0)); self.things = {}
        for kind, a, b, z, yaw in things:
            x, y = self.back(a, b)
            if abs(x) < self.X and abs(y) < self.Y: self.things.setdefault(kind, []).append((a, b, z, yaw, inside(self.R, x, y)))
    def spot(self, x, y): x *= self.flip; return to_town(100*(self.g[0]+x*self.c-y*self.s), 100*(self.g[1]+x*self.s+y*self.c))
    def back(self, a, b):
        X, Y = to_world(a, b); x, y = X/100-self.g[0], Y/100-self.g[1]; return (x*self.c+y*self.s)*self.flip, -x*self.s+y*self.c


def load():
    d = json.load(open(root/'Unreal/Saved/LakeRegion/capernaum.json')); t = json.load(open(root/'Unreal/Saved/Capernaum/town.json'))['places']
    things = [(k, *to_town(p[0], p[1]), p[2], p[3]) for k, v in t.items() if k in ('Stool', 'PlankSeat', 'Bench', 'MatReed', 'MatRed', 'MatBlue', 'Bed', 'Oven', 'GreatOven', 'Mill', 'Mortar', 'Loom', 'NetHeap', 'NetRack', 'FishRack', 'Kiln', 'Table', 'Cookpot', 'Roller', 'Pen', 'Press', 'StoneJar', 'Trough', 'BasketFish', 'LampStand', 'Lamp', 'CutBlocks', 'Blocks', 'BoatMoored', 'BoatOld', 'AwningReed', 'AwningRed', 'AwningBlue', 'AwningLinen') for p in v]
    things = [q for q in things if -178 < q[1] < 196 and -32 < q[2] < 178]
    return d, things, {h['name']: House(h, things) for h in d['houses']}


if __name__ == '__main__':
    W = Walk(); d, things, H = load(); print('side', W.side, 'reachable', W.good.sum(), 'of', W.free.sum())
    for n, h in H.items():
        rows = []
        for i, (x0, x1, y0, y1) in enumerate(h.R):
            q = [W.ok(*h.spot(x, y)) for x in np.arange(x0+.6, x1-.5, .4) for y in np.arange(y0+.6, y1-.5, .4)]; rows.append(f'{np.mean(q)*100:.0f}' if q else '-')
        yard = [W.ok(*h.spot(x, y)) for x in np.arange(-h.X+.5, h.X-.4, .5) for y in np.arange(-h.Y+.5, h.Y-.4, .5) if inside(h.R, x, y) < 0]
        print(f"{n[:26]:26} rooms {' '.join(rows):34} yard {sum(yard):4}/{len(yard):4}", {k: len(v) for k, v in h.things.items()})
