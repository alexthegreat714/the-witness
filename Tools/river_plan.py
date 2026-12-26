"""Lay out the Jordan where it leaves the lake, and the pilgrims' road that fords it and climbs the ridge to the east.

Writes ArtSource/LakeRegion/river.json and the road's entry in roads.json. Then run lake_region_data.py, river_kit.py, river_plants.py, capernaum_town.py wilds, capernaum_install.py and lake_region_build.py.
"""
import json
from pathlib import Path
import numpy as np
from scipy import ndimage

root = Path(__file__).resolve().parents[1]
src = root/'ArtSource/LakeRegion'
H = (np.fromfile(src/'heightmap.r16', '<u2').reshape(3151, 2269).astype(float)-6483)*.00171875
at = lambda x, y: ndimage.map_coordinates(H, [np.atleast_1d(y), np.atleast_1d(x)], order=1, mode='nearest')
FORD = (1258., 2990.)


def curve(points, step):
    p = np.array(points, float)
    for _ in range(3): p = np.concatenate([p[:1], np.stack([p[:-1]*.75+p[1:]*.25, p[:-1]*.25+p[1:]*.75], 1).reshape(-1, 2), p[-1:]])
    s = np.r_[0, np.cumsum(np.hypot(*np.diff(p, axis=0).T))]; t = np.linspace(0, s[-1], round(s[-1]/step)+1)
    return np.stack([np.interp(t, s, p[:, k]) for k in (0, 1)], -1)


# The river: wide and shallow at the ford, then narrower and deep as it swings west round the mound
river = curve([(1268, 2926), (1264, 2950), (1261, 2970), FORD, (1252, 3014), (1238, 3044), (1214, 3072), (1190, 3098), (1170, 3122), (1156, 3142), (1144, 3166)], 2)
far = np.hypot(*(river-FORD).T); near = np.exp(-(far/13)**2)
half = 7.4+4.2*near; deep = 1.85-.75*near
json.dump(dict(name='The Jordan', note='Leaves the lake east of Tel Bet Yerah and goes off the south edge. The lake\'s own sheet of water fills it.', ford=list(FORD),
               points_game_m=river.round(2).tolist(), half_width_m=half.round(2).tolist(), depth_m=deep.round(2).tolist()), open(src/'river.json', 'w'), indent=1)

# The road: on from the end of the shore road, through the water, over the flats, and up the ridge
way = curve([(1208, 2942), (1220, 2957), (1236, 2974), (1247, 2983), FORD, (1269, 2997), (1288, 3006), (1330, 3018), (1400, 3032), (1480, 3042), (1556, 3056), (1612, 3064), (1640, 3062), (1660, 3050), (1678, 3032), (1694, 3012),
             (1708, 2994), (1722, 2984), (1742, 2990), (1768, 3012), (1796, 3046), (1822, 3084), (1846, 3126)], 6)
s = np.r_[0, np.cumsum(np.hypot(*np.diff(way, axis=0).T))]
z = np.maximum(ndimage.gaussian_filter1d(at(way[:, 0], way[:, 1]), 1.3, mode='nearest'), .8)
fine = np.linspace(0, s[-1], round(s[-1]/2)+1); way = np.stack([np.interp(fine, s, way[:, k]) for k in (0, 1)], -1); z = np.interp(fine, s, z)
off = np.hypot(*(way-FORD).T); z = np.where(off < 26, np.minimum(z, np.interp(off, [0, 8.5, 12.5, 26], [-.66, -.60, .12, 2.4])), z); z[0] = 2.02
z = ndimage.gaussian_filter1d(z, .8, mode='nearest')
cm = np.c_[way*100, z*100]
roads = json.load(open(src/'roads.json')); name = "Pilgrims' road"
roads['roads'] = [r for r in roads['roads'] if r['name'] != name]
old = roads['roads'][1]
roads['roads'].append({**{k: v for k, v in old.items() if not isinstance(v, list)}, 'name': name, 'kind': 'main', 'width_m': 6.0, 'note': 'From the end of the shore road through the Jordan by the ford, over the flats and up the ridge: the way to Jerusalem east of the river.',
                       'points_game_m': np.c_[way, z].round(3).tolist(), 'points_unreal_cm': cm.round(1).tolist(), **{k: None for k in old if isinstance(old[k], list) and k not in ('points_game_m', 'points_unreal_cm')}})
for k in [k for k, v in roads['roads'][-1].items() if v is None]: del roads['roads'][-1][k]
if 'length_m' in old: roads['roads'][-1]['length_m'] = round(float(fine[-1]), 1)
json.dump(roads, open(src/'roads.json', 'w'), indent=1)
rise = np.abs(np.diff(z))/np.hypot(*np.diff(way, axis=0).T)
print(f'CHECK river {len(river)*2} m, road {fine[-1]:.0f} m, steepest {rise.max()*100:.0f} in 100, top {z.max():.1f} m, ford {z.min():.2f} m deep')
