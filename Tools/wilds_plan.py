"""Lay out the country between the towns: the inn, the farmsteads, the shepherds' folds, the warm springs, the camps, the ruin mounds and the flooding wadi.

Here a is the map's own x and b is minus its y. Writes Unreal/Saved/LakeRegion/wilds.json.
"""
import numpy as np
from scipy import ndimage
from scipy.sparse import coo_matrix
from scipy.sparse.csgraph import dijkstra
import capernaum_plan_kit as P
import villages_plan as V

P.use('wilds')
FARMS = [('A', 214, 596, 95, 'F1 Elkanah'), ('C', 176, 640, 8, 'F2 The sons of Hepher'), ('D', 226, 655, 80, 'F3 Old Peresh'), ('A', 196, 548, -6, 'F4 Ulla'), ('D', 150, 588, 12, 'F5 Zoheth')]
FOLDS = [(638, 318, 8.), (676, 345, 6.5), (616, 352, 7.)]


def level_at(x, y, w, d): return round(float(np.median([V.height(x+u*w, -(y+v*d)) for u in np.linspace(-1, 1, 5) for v in np.linspace(-1, 1, 5)])), 2)


def wadi(a, b, x0=140, x1=700, y0=480, y1=1060):
    """The way water takes from the farmsteads' gorge to the lake: the cheapest path along low ground."""
    z = V.land[y0:y1:2, x0:x1:2]; low = z-ndimage.gaussian_filter(z, 9); h, w = z.shape; i = np.arange(h*w).reshape(h, w); cost = np.exp(np.clip(low*1.1, -3, 6)); rows, cols, val = [], [], []
    for dy, dx in ((0, 1), (1, 0), (1, 1), (1, -1)):
        p = np.s_[0:h-dy, max(0, -dx):w-max(0, dx)]; q = np.s_[dy:h, max(0, dx):w-max(0, -dx)]; far = np.hypot(dx, dy); up = z[q]-z[p]
        for s, e, rise in ((i[p], i[q], up), (i[q], i[p], -up)): rows.append(s.ravel()); cols.append(e.ravel()); val.append((far*(cost[p]+cost[q])/2+np.clip(rise, 0, None)*14+.02).ravel())
    g = coo_matrix((np.concatenate(val), (np.concatenate(rows), np.concatenate(cols))), (h*w, h*w)).tocsr(); at = lambda p: i[(p[1]-y0)//2, (p[0]-x0)//2]
    back = dijkstra(g, indices=at(a), return_predecessors=True)[1]; k, path = at(b), []
    while k >= 0: path.append((x0+2*(k % w), y0+2*(k//w))); k = back[k]
    p = np.array(path[::-1], float); return np.stack([ndimage.gaussian_filter1d(p[:, c], 3, mode='nearest') for c in (0, 1)], -1)


def main():
    v = V.Village('wilds', 37, [('Farm lane', 2.4, [(249, -618), (228, -616), (200, -618), (172, -617), (152, -610), (149, -601)]), ('Upper farm lane', 2.2, [(192, -618), (190, -590), (194, -563)]), ('Lower farm lane', 2.2, [(236, -617), (240, -638), (239, -655)])], [(603, -1720, 7.5), (249, -618, 5), (201, -641, 7.5)])
    v.near('avtalion', 578, -1723, 'I', 'The inn on the Tiberias road', 90, -1, 5.)
    for kind, x, y, turn, name in FARMS: v.near(kind, x, -y, 'F', name, turn, -1, 4.2, reach=26)
    v.people({})
    bed = wadi((284, 560), (560, 1010) if V.land[1010, 560] < 1 else (640, 930)); out = next((k for k, p in enumerate(bed) if V.height(p[0], -p[1]) < .1), len(bed)); bed = bed[:out]
    farm = {h['name'][:2]: h for h in v.houses}; floor = (201., 641.)
    pads = [(*floor, 6.2, 6.2), (597+9, 1721, 8.5, 12.), (815, 707, 4.2, 3.4), (830, 713, 4.2, 3.4), (804, 716, 4.2, 3.4), *[(x, y, r*.8, r*.8) for x, y, r in FOLDS]]
    v.write([130, 330, -700, -510], bed=bed.round(1).tolist(), folds=FOLDS, floor=floor, inn=[603, 1720], pools=[(815, 707), (830, 713), (804, 716)],
            pads=[dict(ring=[[x-w, -y-d], [x+w, -y-d], [x+w, -y+d], [x-w, -y+d]], level=level_at(x, y, w, d)) for x, y, w, d in pads],
            yards=[(603, -1720, 9), (floor[0], -floor[1], 7.5), (249, -618, 6), *[(x, -y, r+1) for x, y, r in FOLDS], (817, -710, 9), (1451, -430, 7), (915, -50, 9), *[(float(x), -float(y), 3.2) for x, y in bed[::2]]])
    print('wadi', len(bed), 'points from', bed[0].round(), 'to', bed[-1].round(), 'inn', [round(farm['Th'][k], 1) for k in ('a', 'b', 'level')])


main()
