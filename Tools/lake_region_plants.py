"""Plant the land round the lake, past Capernaum's own fields. Run after lake_region_data.py and capernaum_town.py. Writes Unreal/Saved/LakeRegion/plants.json.

Grass and barley are laid only near the roads, since they are drawn no farther than 140 m. Trees, shrubs and rocks go everywhere.
"""
import json
import math
from pathlib import Path
import numpy as np
from PIL import Image
from scipy import ndimage
from scipy.spatial import cKDTree
import capernaum_kit as K
import capernaum_plan_kit as P

root = Path(__file__).resolve().parents[1]
data = root/'Unreal/Saved/LakeRegion'
Image.MAX_IMAGE_PIXELS = None
W, H = 2269, 3151
land = (np.fromfile(data/'height.r16', '<u2').reshape(H, W).astype(np.float32)-6483)*.00171875
mask = np.asarray(Image.open(data/'GroundMask.png'))[:H, :W].astype(np.float32)/255
gy, gx = np.gradient(ndimage.gaussian_filter(land, 1.2)); steep = np.hypot(gx, gy)
shore = ndimage.distance_transform_edt(land > .1).astype(np.float32)           # metres from the water
roads = [np.array(r['points_unreal_cm'])[:, :2]/100 for r in json.loads((root/'ArtSource/LakeRegion/roads.json').read_text())['roads']]
line = np.concatenate([np.stack([np.interp(np.arange(0, s[-1], 4), s, p[:, k]) for k in (0, 1)], -1) for p in roads for s in [np.r_[0, np.cumsum(np.hypot(*np.diff(p, axis=0).T))]]])
near_road = cKDTree(line)
r, out = np.random.default_rng(12), {}
at = lambda f, x, y: f[np.clip(np.rint(y).astype(int), 0, H-1), np.clip(np.rint(x).astype(int), 0, W-1)]
outside = lambda x, y, d: np.hypot(x-P.CENTRE[0], y-P.CENTRE[1]) > d
n2 = lambda x, y, size, seed: K.noise(np.stack([x, y], -1)/size, seed)


def lay(names, x, y, low, high, tilt=True):
    """One row for each plant: x, y, z in centimetres, yaw, scale, pitch, roll."""
    if not len(x): return
    z = ndimage.map_coordinates(land, [y, x], order=1, mode='nearest'); sx, sy = at(gx, x, y), at(gy, x, y)
    yaw = r.uniform(0, 360, len(x)); c, s = np.cos(np.radians(yaw)), np.sin(np.radians(yaw))
    pitch, roll = (np.degrees(np.arctan(sx*c+sy*s)), -np.degrees(np.arctan(-sx*s+sy*c))) if tilt else (0*yaw, 0*yaw)
    rows = np.stack([x*100, y*100, z*100, yaw, r.uniform(low, high, len(x)), pitch, roll], -1).astype(np.float32)
    pick = r.integers(len(names), size=len(x))
    for k, n in enumerate(names): out.setdefault(n, []).append(rows[pick == k])


def strew(names, tries, keep, low, high, gap, tilt=False):
    x, y = r.uniform(6, W-7, tries), r.uniform(6, H-7, tries); z = at(land, x, y)
    i = (at(mask[..., 0], x, y) < .2) & (at(mask[..., 2], x, y) < .3) & outside(x, y, 422) & keep(x, y, z); x, y = x[i], y[i]
    if gap:                                        # of two too close together, only the first stays
        first = np.ones(len(x), bool)
        for a, b in sorted(cKDTree(np.c_[x, y]).query_pairs(gap)):
            if first[a]: first[b] = False
        x, y = x[first], y[first]
    lay(names, x, y, low, high, tilt); return len(x)


flat = ndimage.gaussian_filter(land, 9); fy, fx = np.gradient(flat); level = np.hypot(fx, fy)
field = lambda x, y: (at(level, x, y) < .10) & (at(land, x, y) > 1.6) & (at(land, x, y) < 45) & (at(shore, x, y) > 14) & (n2(x, y, 95, 51) > .50) & ((x*.8+y*.6) % 74 > 3.5) & ((y*.8-x*.6) % 118 > 4)

x, y = (v.ravel() for v in np.meshgrid(np.arange(8, W-9, 2.35), np.arange(8, H-9, 2.35)))
x, y = x+r.uniform(-.9, .9, x.size), y+r.uniform(-.9, .9, x.size)
far = near_road.query(np.c_[x, y], distance_upper_bound=95)[0]
z = at(land, x, y)
ok = np.isfinite(far) & (z > .75) & (at(mask[..., 0], x, y) < .35) & (at(mask[..., 2], x, y) < .4) & (at(steep, x, y) < .8) & outside(x, y, 428)
x, y, z, far = x[ok], y[ok], z[ok], far[ok]
crop = field(x, y)
lay(['Barley'], x[crop], y[crop], .86, 1.08)
thick = n2(x, y, 14, 21)*.6+n2(x, y, 4, 22)*.4
grow = ~crop & (thick > .34+.22*np.clip((far-45)/50, 0, 1))
dry = np.clip((n2(x, y, 60, 23)-.5)*3.2+.75+np.clip(z/70, 0, 1.1), 0, 2.99).astype(int)
for k, names in enumerate((['GrassGreen0', 'GrassGreen0', 'GrassGreen1'], ['GrassMixed0', 'GrassMixed1'], ['GrassDry0', 'GrassDry0', 'GrassDry1'])): lay(names, x[grow & (dry == k)], y[grow & (dry == k)], .8, 1.2)

grove = lambda x, y, z: (z > 3) & (at(steep, x, y) < .5) & ~field(x, y) & (n2(x, y, 110, 31) > .60)
count = dict(
    olives=strew(['Olive0', 'Olive1', 'Olive2'], 42000, grove, .8, 1.3, 6.4)+strew(['Olive0', 'Olive1'], 1500, lambda x, y, z: (z > 2) & (at(steep, x, y) < .7), .7, 1.1, 12),
    palms=strew(['Palm0', 'Palm1'], 60000, lambda x, y, z: (z > .7) & (z < 7) & (at(shore, x, y) < 45) & (n2(x, y, 70, 33) > .60), .8, 1.25, 6.5),
    shrubs=strew(['Shrub'], 26000, lambda x, y, z: (z > .9) & ~field(x, y) & (n2(x, y, 40, 35) > .42), .7, 2.1, 1.8, True),
    boulders=strew(['Boulder0', 'Boulder1'], 16000, lambda x, y, z: (z > .15) & ~field(x, y) & (n2(x, y, 55, 37)+at(steep, x, y)*.5 > .58), .5, 1.9, 2.4, True),
    crags=strew(['Crag0', 'Crag1'], 2600, lambda x, y, z: (z > 6) & (at(steep, x, y) > .42) & (n2(x, y, 90, 39) > .5), .5, 1.5, 9),
    reeds=strew(['Reeds'], 90000, lambda x, y, z: (z > -.7) & (z < .2) & (n2(x, y, 28, 41) > .50), .7, 1.15, 1.0))
(data/'plants.json').write_text(json.dumps({k: np.concatenate(v).astype(float).round(2).tolist() for k, v in out.items()}))
print('CHECK plants', count, 'grass', sum(len(q) for k, v in out.items() for q in v if k.startswith('Grass')), 'barley', sum(map(len, out['Barley'])))
