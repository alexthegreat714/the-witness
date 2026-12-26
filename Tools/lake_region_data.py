"""Work out the lake region's ground from ArtSource/LakeRegion: the land with its roads cut in, and a mask of road, water and cliff.

The source heightmap is never changed. Results go to Unreal/Saved/LakeRegion.
"""
from pathlib import Path
import json
import numpy as np
from PIL import Image, ImageDraw
from scipy import ndimage
from scipy.spatial import cKDTree

root = Path(__file__).resolve().parents[1]
src, out = root/'ArtSource/LakeRegion', root/'Unreal/Saved/LakeRegion'
out.mkdir(parents=True, exist_ok=True)
W, H = 2269, 3151
STEP, SEA = .171875, 6483                       # cm in one height value, and the lake's surface
land = np.fromfile(src/'heightmap.r16', '<u2').reshape(H, W)
height = (land.astype(np.float64)-SEA)*STEP      # cm above the lake
roads = json.load(open(src/'roads.json'))['roads']

near, level, half = np.full((H, W), 1e9), np.zeros((H, W)), np.zeros((H, W))
for road in roads:
    p = np.array(road['points_unreal_cm'], float)
    t = np.r_[0, np.cumsum(np.hypot(*np.diff(p[:, :2], axis=0).T))]
    s = np.arange(0, t[-1], 25)
    line = np.column_stack([np.interp(s, t, p[:, k]) for k in range(3)])
    wide = road['width_m']*50
    x0, y0 = np.maximum((line[:, :2].min(0)/100-12).astype(int), 0)
    x1, y1 = np.minimum((line[:, :2].max(0)/100+13).astype(int), (W, H))
    yy, xx = np.mgrid[y0:y1, x0:x1]
    d, i = cKDTree(line[:, :2]).query(np.column_stack([xx.ravel(), yy.ravel()])*100., distance_upper_bound=1200)
    d = d.reshape(xx.shape); i = np.minimum(i, len(line)-1).reshape(xx.shape)
    edge = d-wide                                # how far past the road's edge
    box = np.s_[y0:y1, x0:x1]
    take = edge < near[box]
    near[box][take] = edge[take]; level[box][take] = line[i, 2][take]; half[box][take] = wide

BANK = 400                                       # the ground eases back to its own height over 4 m
k = np.clip(1-near/BANK, 0, 1); k = np.where(near <= 50, 1, k*k*(3-2*k))
river = json.load(open(src/'river.json')); line = np.array(river['points_game_m']); cut_to = height.copy()      # the Jordan is cut out before the roads go over it
x0, y0 = (line.min(0)-30).astype(int); x1, y1 = np.minimum((line.max(0)+30).astype(int), (W, H)); yy, xx = np.mgrid[y0:y1, x0:x1]
d, i = cKDTree(line).query(np.stack([xx, yy], -1)); wide, deep = np.array(river['half_width_m'])[i], np.array(river['depth_m'])[i]
bed = np.where(d < wide, -deep*(1-(d/wide)**2.6), np.minimum((d-wide)*.42, 20))*100
cut_to[y0:y1, x0:x1] = np.minimum(height[y0:y1, x0:x1], bed); wet = cut_to < height
made = cut_to*(1-k)+level*k
# Houses stand on terraces cut into the slope. The plans come from capernaum_plan.py, magdala_plan.py, villages_plan.py tiberias_plan.py, hippos_plan.py and wilds_plan.py.
town = np.zeros((H, W))
around = wet.copy()
WILDS = [(540, 650, 1670, 1770), (120, 300, 520, 700), (590, 710, 290, 380), (780, 860, 680, 740), (1430, 1475, 410, 450), (890, 940, 30, 75), (270, 700, 540, 1060)]
for place, (x0, x1, y0, y1) in [*dict(capernaum=(860, 1400, 340, 800), magdala=(260, 680, 960, 1440), chorazin=(930, 1160, 20, 260), bethsaida=(1660, 1930, 0, 660), tiberias=(580, 930, 1640, 2300), hippos=(1830, 2269, 1880, 2140)).items(), *[('wilds', w) for w in WILDS]]:
    if not (out/f'{place}.json').exists(): continue
    from shapely.geometry import Polygon
    from shapely import contains_xy
    import capernaum_plan_kit as kit
    kit.use(place); plan = json.loads((out/f'{place}.json').read_text())
    around[y0:y1, x0:x1] = True
    yy, xx = np.mgrid[y0:y1, x0:x1]
    a, b = kit.town(xx, yy)
    cut = made[y0:y1, x0:x1]
    held = near[y0:y1, x0:x1] <= 0
    deep = np.full(cut.shape, 40.); apart = np.full(cut.shape, 1e9); low = np.full(cut.shape, 1e9); roof = np.full(cut.shape, 1e9)
    door, step = np.zeros(cut.shape, bool), np.zeros(cut.shape)
    for h in plan['houses']:
        w, d = kit.KIT[h['kind']]
        u, v = kit.house(h, a, b)
        far, z = np.hypot(np.maximum(abs(u)-w/2, 0), np.maximum(abs(v)-d/2, 0)), h['level']*100
        apart = np.minimum(apart, far)
        if h['kind'] == 'mikveh': deep[far <= 0] = 250          # room for the steps down
        low = np.where(far < 1, np.minimum(low, z), low)
        roof = np.where((far > 0) & (far < 1.6), np.minimum(roof, z+60), roof)
        if h['kind'] in kit.GATE:                   # level ground to step out on
            g = kit.GATE[h['kind']]*(-1 if h['mirror'] else 1)*(-1 if h['front'] > 0 else 1)
            at = (abs(u-g) < 1.3) & (v*h['front'] > d/2) & (v*h['front'] < d/2+1.5)
            door |= at; step[at] = z-4
    under = apart <= 0
    lake = (cut < 45) & ~under                      # houses at the water's edge stand on their footings
    town_ground = (apart < 9) & ~held & ~lake & ~under
    z = np.where(door & ~held & ~under, step, cut)
    free = town_ground & ~door
    flat, wide = z.ravel(), z.shape[1]; k = np.flatnonzero(free); base, top = cut.ravel()[k]*.02, roof.ravel()[k]
    for _ in range(700):                            # lanes lean from door to door without humps, and stay near the slope
        flat[k] = np.minimum(((flat[k-wide]+flat[(k+wide) % flat.size]+flat[k-1]+flat[(k+1) % flat.size])/4+base)/1.02, top)
    z = flat.reshape(z.shape)
    edge = np.clip((apart-6)/3, 0, 1)
    done = np.where(under, np.minimum(low-deep, cut), np.where(free, z*(1-edge)+cut*edge, z))
    for pad in plan.get('pads', []):                # made ground behind a quay
        from shapely import distance, points
        gap = distance(Polygon(pad['ring']), points(a, b)); k = np.where(held | under, 0, np.clip(1-gap/pad.get('bank', 4), 0, 1)); done = done*(1-k)+pad['level']*100*k
    made[y0:y1, x0:x1] = done
    inside = np.zeros(cut.shape, bool)
    for ring in plan['town']: inside |= contains_xy(Polygon(ring), a, b)
    lane = Image.new('L', cut.shape[::-1]); pen = ImageDraw.Draw(lane)      # banks too steep to walk go back to grass, but for the lanes and a strip along the walls
    for line, wide in [(q['points'], q['width']) for q in plan['streets']]+[(plan[k], 11.) for k in ('cardo', 'street') if k in plan]:
        pen.line([(float(x)-x0, float(y)-y0) for x, y in (kit.ground(*q) for q in line)], fill=1, width=round(wide+1.2), joint='curve')
    for q in [plan[k] for k in ('well', 'oven', 'booth', 'square', 'market') if k in plan and np.ndim(plan[k]) == 1]+[(q if isinstance(q, list) else (q['a'], q['b'])) for q in plan['stalls']]: x, y = kit.ground(*q[:2]); pen.ellipse([x-x0-13, y-y0-13, x-x0+13, y-y0+13], fill=1)
    lane = np.asarray(lane) > 0
    dy, dx = np.gradient(ndimage.gaussian_filter(done/100, 1.4)); bank = np.clip((np.hypot(dx, dy)-.13)/.12, 0, 1)*np.clip((apart-1.2)/2, 0, 1)*~lane
    town[y0:y1, x0:x1] = np.maximum(town[y0:y1, x0:x1], ndimage.gaussian_filter(inside*(1-bank), 1.3))
import arbel_cliff                                # hollow out the slope behind Arbel's face where the caves go
from shapely import contains_xy
from shapely.geometry import Polygon
for ring, level in arbel_cliff.hollows():
    area = Polygon(ring); x0, y0, x1, y1 = (int(v) for v in area.bounds); yy, xx = np.mgrid[y0:y1+2, x0:x1+2]; inside = contains_xy(area, xx, yy); part = np.s_[y0:y1+2, x0:x1+2]
    made[part] = np.where(inside, np.minimum(made[part], level*100), made[part]); around[part] |= inside
value = np.clip(np.rint(made/STEP)+SEA, 0, 65535).astype('<u2')
value.tofile(out/'height.r16')
np.fromfile(src/'far_terrain.r16', '<u2').tofile(out/'far.r16')

water = np.array(Image.open(src/'lake_mask.png').convert('L')) > 127
cliff = np.array(Image.open(src/'cliff_mask_arbel.png').convert('L')) > 127
mask = np.zeros((4096, 4096, 3), np.uint8)       # one pixel to the metre
mask[:H, :W, 0] = np.maximum(np.clip(1-near/60, 0, 1), town*.93)*255
mask[:H, :W, 1] = water*255
mask[:H, :W, 2] = np.clip(ndimage.gaussian_filter(cliff.astype(float), 1.5), 0, 1)*255
Image.fromarray(mask).save(out/'GroundMask.png')

moved = np.abs(made-height)[near <= 0]
print(f'CHECK roads {len(roads)}, ground under them moved {moved.max()/100:.2f} m at most')
print(f'CHECK unchanged away from roads and town: {bool((abs(value.astype(int)-land)[(near > BANK) & ~around] == 0).all())}')
print(f'CHECK road under water: {int(((made < 0) & (near <= 0)).sum())} m2')
for road in roads:
    p = np.array(road['points_unreal_cm']); x, y = np.rint(p[:, :2]/100).astype(int).T
    x, y = np.clip(x, 0, W-1), np.clip(y, 0, H-1)
    off = np.abs(made[y, x]-p[:, 2]).max()
    if off > 25: print(f'  {road["name"]}: surface is {off:.0f} cm from its listed height somewhere')
