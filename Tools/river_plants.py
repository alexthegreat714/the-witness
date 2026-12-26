"""Plant the Jordan's banks and the pilgrims' road, and clear what the river and the road took. Run after lake_region_data.py.

Everything else round the lake stays exactly where lake_region_plants.py put it; that first planting is kept as plants_base.json.
"""
import json, shutil
from pathlib import Path
import numpy as np
from scipy import ndimage
from scipy.spatial import cKDTree
import capernaum_kit as K

root = Path(__file__).resolve().parents[1]
data, src = root/'Unreal/Saved/LakeRegion', root/'ArtSource/LakeRegion'
if not (data/'plants_base.json').exists(): shutil.copy(data/'plants.json', data/'plants_base.json')
base = json.loads((data/'plants_base.json').read_text())
W, H = 2269, 3151
land = (np.fromfile(data/'height.r16', '<u2').reshape(H, W).astype(np.float32)-6483)*.00171875
gy, gx = np.gradient(ndimage.gaussian_filter(land, 1.2))
at = lambda f, x, y: ndimage.map_coordinates(f, [y, x], order=1, mode='nearest')
roads = {r['name']: np.array(r['points_game_m'])[:, :2] for r in json.loads((src/'roads.json').read_text())['roads']}
river = json.loads((src/'river.json').read_text()); stream, half = np.array(river['points_game_m']), np.array(river['half_width_m'])
fine = lambda p: np.concatenate([np.stack([np.linspace(a[k], b[k], 5)[:-1] for k in (0, 1)], -1) for a, b in zip(p, p[1:])])
way, shore = cKDTree(fine(roads["Pilgrims' road"])), cKDTree(fine(roads['Shore road'])); flow = cKDTree(stream)
r = np.random.default_rng(1226)
n2 = lambda x, y, size, seed: K.noise(np.stack([x, y], -1)/size, seed)
BOX = (1060, 2860, 1900, 3148)
inside = lambda x, y: (x > BOX[0]) & (x < BOX[2]) & (y > BOX[1]) & (y < BOX[3])


def bank(x, y):
    """Metres from the water's edge."""
    d, i = flow.query(np.c_[x, y]); return d-half[i]


out, gone = {}, 0
for name, rows in base.items():
    q = np.array(rows, float).reshape(-1, 7); x, y = q[:, 0]/100, q[:, 1]/100; box = inside(x, y)
    room = 3.3 if name.startswith(('Grass', 'Barley', 'Reeds')) else 6.
    bad = box & ((way.query(np.c_[x, y])[0] < room) | (bank(x, y) < (.4 if name.startswith(('Grass', 'Barley')) else 1.5)))
    gone += int(bad.sum()); q[box, 2] = at(land, x[box], y[box])*100; out[name] = [q[~bad]]


def lay(names, x, y, low, high, tilt=True):
    z, sx, sy = at(land, x, y), at(gx, x, y), at(gy, x, y); yaw = r.uniform(0, 360, len(x)); c, s = np.cos(np.radians(yaw)), np.sin(np.radians(yaw))
    pitch, roll = (np.degrees(np.arctan(sx*c+sy*s)), -np.degrees(np.arctan(-sx*s+sy*c))) if tilt else (0*yaw, 0*yaw)
    rows = np.stack([x*100, y*100, z*100, yaw, r.uniform(low, high, len(x)), pitch, roll], -1); pick = r.integers(len(names), size=len(x))
    for k, n in enumerate(names): out.setdefault(n, []).append(rows[pick == k])
    return len(x)


def spread(x, y, gap):
    first = np.ones(len(x), bool)
    for a, b in sorted(cKDTree(np.c_[x, y]).query_pairs(gap)):
        if first[a]: first[b] = False
    return first


count = {}
# Grass beside the new road, where the first planting left the flats bare
x, y = (v.ravel() for v in np.meshgrid(np.arange(BOX[0], BOX[2], 2.35), np.arange(BOX[1], BOX[3], 2.35))); x, y = x+r.uniform(-.9, .9, x.size), y+r.uniform(-.9, .9, x.size)
d, b, z = way.query(np.c_[x, y])[0], bank(x, y), at(land, x, y); steep = np.hypot(at(gx, x, y), at(gy, x, y)); thick = n2(x, y, 14, 21)*.6+n2(x, y, 4, 22)*.4
had = np.concatenate([q[0] for n, q in out.items() if n.startswith(('Grass', 'Barley'))])[:, :2]/100; had = cKDTree(had[inside(*had.T)])
ok = (d > 3.4) & (d < 95) & (b > .6) & (z > .5) & (steep < .8) & (thick > .34+.22*np.clip((d-45)/50, 0, 1)) & (had.query(np.c_[x, y])[0] > 1.6); x, y, z = x[ok], y[ok], z[ok]
dry = np.clip((n2(x, y, 60, 23)-.5)*3.2+.75+np.clip(z/70, 0, 1.1), 0, 2.99).astype(int)
count['grass'] = sum(lay(names, x[dry == k], y[dry == k], .8, 1.2) for k, names in enumerate((['GrassGreen0', 'GrassGreen0', 'GrassGreen1'], ['GrassMixed0', 'GrassMixed1'], ['GrassDry0', 'GrassDry0', 'GrassDry1'])))
# Along the water: beds of reeds, then palms, shrubs and stones, and olives up the ridge
i = r.integers(4, len(stream), 9000); a, e = r.uniform(0, 2*np.pi, 9000), r.uniform(0, 26, 9000); x, y = stream[i, 0]+e*np.cos(a), stream[i, 1]+e*np.sin(a)
ok = inside(x, y); x, y = x[ok], y[ok]; d, b, z = way.query(np.c_[x, y])[0], bank(x, y), at(land, x, y)
for names, keep, low, high, gap in ((['Reeds'], (z > -.75) & (z < .55) & (d > 9) & (n2(x, y, 11, 41) > .40), .8, 1.25, .8), (['Palm0', 'Palm1'], (z > 1.) & (b > 2.2) & (b < 17) & (d > 9) & (n2(x, y, 40, 33) > .46), .8, 1.25, 7),
                                    (['Shrub'], (z > .7) & (b > 1) & (d > 6) & (n2(x, y, 17, 35) > .50), .8, 2.1, 2.2), (['Boulder0', 'Boulder1'], (z > -.4) & (b > -1.6) & (b < 5) & (d > 5) & (n2(x, y, 14, 37) > .55), .4, 1.2, 3)):
    k = np.flatnonzero(keep); k = k[spread(x[k], y[k], gap)]; count[names[0]] = lay(names, x[k], y[k], low, high, names[0] in ('Shrub', 'Boulder0'))
x, y = r.uniform(1290, 1880, 1400), r.uniform(2960, 3146, 1400); d, z = way.query(np.c_[x, y])[0], at(land, x, y); steep = np.hypot(at(gx, x, y), at(gy, x, y))
k = np.flatnonzero((d > 8) & (d < 120) & (steep < .5) & (n2(x, y, 90, 31) > .52)); k = k[spread(x[k], y[k], 9)]; count['olives'] = lay(['Olive0', 'Olive1', 'Olive2'], x[k], y[k], .8, 1.3, False)
(data/'plants.json').write_text(json.dumps({k: np.concatenate(v).round(2).tolist() for k, v in out.items()}))
print('CHECK cleared', gone, 'planted', count)
