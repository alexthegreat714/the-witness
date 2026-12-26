"""Lay out Capernaum on the lake region's real shore, road and slope. Writes Unreal/Saved/LakeRegion/capernaum.json and a plan picture.

Town metres: a runs along the shore (29 degrees north of east), b runs inland. The storyboard's Map and
Capernaum tabs give the sizes, the quarters and the households. The town is laid out along the first shore road, then moved
8 m inland as the Map tab says, leaving the jetties, the quay and the stalls at the water.
"""
import json
import math
from pathlib import Path
import numpy as np
from shapely.geometry import LineString, Point, Polygon, box
from shapely.affinity import rotate, translate
from shapely.ops import unary_union
from capernaum_plan_kit import KIT

root = Path(__file__).resolve().parents[1]
src, out = root/'ArtSource/LakeRegion', root/'Unreal/Saved/LakeRegion'
W, H = 2269, 3151
CENTRE, TURN = np.array([1126., 589.]), math.radians(29)
A, B = np.array([math.cos(TURN), -math.sin(TURN)]), np.array([-math.sin(TURN), -math.cos(TURN)])
land = (np.fromfile(src/'heightmap.r16', '<u2').reshape(H, W).astype(float)-6483)*.00171875
rng = np.random.default_rng(27)



def world(a, b):
    """Game metres from the map's corner, x east and y south."""
    return CENTRE+np.multiply.outer(a, A)+np.multiply.outer(b, B)


def height(a, b):
    p = world(np.asarray(a, float), np.asarray(b, float))
    x, y = np.clip(p[..., 0], 0, W-2), np.clip(p[..., 1], 0, H-2)
    i, j = np.floor(x).astype(int), np.floor(y).astype(int)
    u, v = x-i, y-j
    return (land[j, i]*(1-u)+land[j, i+1]*u)*(1-v)+(land[j+1, i]*(1-u)+land[j+1, i+1]*u)*v


def local(p):
    q = np.asarray(p, float)-CENTRE
    return np.stack([q@A, q@B], -1)


roads = {r['name']: (local(np.array(r['points_unreal_cm'])[:, :2]/100), r['width_m']) for r in json.loads((src/'roads_first.json').read_text())['roads']}
shore_road = roads['Shore road'][0]
near = shore_road[(abs(shore_road[:, 0]) < 260) & (abs(shore_road[:, 1]) < 90)]
order = np.argsort(near[:, 0])
road_b = lambda a: float(np.interp(a, near[order, 0], near[order, 1]))
shore = {a: next(b for b in np.arange(-60, 90, .5) if height(a, b) > .25) for a in range(-230, 231)}
shore_b = lambda a: float(np.interp(a, list(shore), list(shore.values())))

# The street that climbs from the road, past the synagogue's east side, to the Chorazin road.
climb = roads['Chorazin road'][0]
start = climb[np.argmin(np.hypot(climb[:, 0]-45, climb[:, 1]-114))]
main = LineString([(13, road_b(13)), (14, 48), (19, 66), (27, 84), (37, 101), tuple(start)])
streets = [dict(name='Shore street', width=8., line=LineString([p for p in shore_road if abs(p[0]) < 260 and abs(p[1]) < 90])),
           dict(name='Synagogue street', width=7., line=main)]
taken = [streets[0]['line'].buffer(3.6), main.buffer(3.5)]
for n in ('Chorazin road', 'Tombs track'):
    taken.append(LineString(roads[n][0]).buffer(roads[n][1]/2+1))
houses, doors, blocks = [], [], []


def lot(kind, a, b, turn, grow=0.):
    w, d = KIT[kind]
    return translate(rotate(box(-w/2-grow, -d/2-grow, w/2+grow, d/2+grow), turn, origin=(0, 0)), a, b)


def lane(kind, a, b, turn, front):
    """The strip a street door opens on. No house may stand in it."""
    w, d = KIT[kind]
    y = front*(d/2+1.25)
    return translate(rotate(box(-w/2+1, y-1.2, w/2-1, y+1.2), turn, origin=(0, 0)), a, b)


def free(shape, gap=0., strip=None):
    test = shape.buffer(gap)
    if any(test.intersects(t) for t in taken) or any(shape.intersects(t) for t in doors):
        return False
    return strip is None or not any(strip.intersects(t) for t in blocks)


def dry(shape):
    return all(height(*p) > -.25 for p in shape.exterior.coords)      # a low footing wall keeps the lake out


def put(kind, a, b, turn, name, quarter, front):
    """A house on its terrace. front is +1 when the street door faces inland and -1 when it faces the lake."""
    shape = lot(kind, a, b, turn)
    w, d = KIT[kind]
    c, s = math.cos(math.radians(turn)), math.sin(math.radians(turn))
    edge = lambda v: float(np.mean([height(a+u*c-v*s, b+u*s+v*c) for u in np.linspace(-w/2, w/2, 7)]))
    door, back = edge(front*(d/2+.5)), edge(-front*(d/2+.5))
    # Level with the street at the door, cut into the slope or built out from it behind.
    level = max(door*.92+back*.08 if kind != 'synagogue' else (door+back)/2, .9)
    taken.append(shape)
    blocks.append(shape)
    doors.append(lane(kind, a, b, turn, front))
    houses.append(dict(kind=kind, a=round(a, 2), b=round(b, 2), turn=round(turn, 2), level=round(level, 2), name=name, quarter=quarter, front=front, mirror=bool(rng.integers(2))))
    return shape


def seek(kind, a, b, name, quarter, front, reach=14, turn=0., near_water=False):
    """The free spot nearest to where the story wants it."""
    best = None
    for da in np.arange(-reach, reach+.1, 1.):
        for db in np.arange(-reach, reach+.1, 1.):
            for dt in (0, -4, 4, -8, 8):
                s = lot(kind, a+da, b+db, turn+dt)
                cost = math.hypot(da, db)+abs(dt)*.3
                if (best is None or cost < best[0]) and free(s, .4, lane(kind, a+da, b+db, turn+dt, front)) and dry(s):
                    best = cost, a+da, b+db, turn+dt
    assert best, name
    return put(kind, *best[1:], name, quarter, front)


# Story places first. Everything else gives way to them.
square = Polygon([(-150, 0), (-52, 0), (-52, 60), (-150, 60)])
bank = [(a, shore_b(a)+1.5) for a in range(-112, -53, 2)]
top = [(a, road_b(a)-3.6) for a in range(-54, -113, -2)]
quay = Polygon(bank+top).buffer(0)
taken.append(quay)
well = Point(24.5, 47).buffer(6.5)
seek('synagogue', 1.5, road_b(1)+15, 'Synagogue building site', 'S', -1)
seek('simon', 1, road_b(1)-19, 'S2 Simon and Andrew', 'S', 1)
seek('family', -21, road_b(-21)-15, 'S1 the family', 'S', 1)
taken.append(well)
oven = Point(-14, road_b(-14)+33).buffer(3.4)
taken.append(oven)
seek('avtalion', -58, 92, 'W1 Avtalion', 'W', -1, 24)
seek('store', -95, 62, 'Avtalion\'s storehouse', 'W', -1, 24)
yard = Polygon([(118, shore_b(118)+1), (150, shore_b(150)+1), (150, shore_b(150)+9), (118, shore_b(118)+11)]).buffer(0)

people = {
    'S': ['S3 Yoezer the elder', 'S4 Old Yohana', 'S5 Martha the baker', 'S6 Shallum the net-maker', 'S7 Elnathan', 'S8 Matthan the cloth trader', 'S9 Asher', 'S10 Iddo'],
    'H': ['H1 Zebedee', 'H2 Nebat', 'H3 Old Malluch', 'H4 Amariah', 'H5 Hannah', 'H6 Ezer', 'H7 Jakim', 'H8 Raddai', 'H9 Tobi the boatwright', 'H10 Mattaniah', 'H11 Shephatiah', 'H12 Mesha', 'H13 Jemuel', 'H14 Big Yoram', 'H15 Pashhur'],
    'W': ['W2 Levi', 'W3 Nahum', 'W4 Hilkiah', 'W5 Merab', 'W6 Gaddiel\'s wine shop', 'W7 Shimei', 'W8 Zebulun the carter', 'W9 Mahalath'],
    'E': ['E1 Shiphrah', 'E2 Abiud the rope-maker', 'E3 Obed', 'E4 Elisheba', 'E5 Rizpah', 'E6 Bela', 'E7 Ithra', 'E8 Zabdi', 'E9 Jerusha', 'E10 Rachel', 'E11 Ahiam'],
    'U': ['U2 Uzziel', 'U3 Ira', 'U4 Amos', 'U5 Azgad', 'U6 Bukki', 'U7 Shelah', 'U8 Shemaiah']}


def quarter(a, b, row):
    if row == 0 or row == 1 and a > 24: return 'H'
    if a > 56: return 'E'
    if b > 88: return 'U'
    return 'W' if a < -46 else 'S'


def fill(row, base, low, high, front):
    """A crooked row of houses that share walls in twos and threes, with lanes between."""
    a, run = low, 0
    while a < high:
        poor = a > 56 and row > 1
        kind = 'D' if (poor and rng.random() < .75) or rng.random() < .12 else 'ABC'[int(rng.integers(3))]
        placed = False
        for kind in (kind, 'A', 'D'):
            w, d = KIT[kind]
            mid = a+w/2
            slope = math.degrees(math.atan2(base(mid+9)-base(mid-9), 18))
            for turn in (np.clip(slope, -14, 14)+rng.uniform(-1.5, 1.5), 0.):
                for extra in (0, .8, 1.8, 3, 4.5, 6.5, 9):
                    b = base(mid)+(d/2+extra if row else -d/2-extra)
                    s = lot(kind, mid, b, turn)
                    if free(s, .02, lane(kind, mid, b, turn, front)) and dry(s):
                        put(kind, mid, b, turn, '', quarter(mid, b, row), front)
                        placed = True
                        break
                if placed: break
            if placed: break
        if placed:
            run += 1
            a += KIT[kind][0]+.12
            if run >= 2 and rng.random() < .6 or run >= 3:
                a, run = a+rng.uniform(2.3, 3.1), 0
        else:
            a, run = a+1.5, 0


fill(0, lambda a: road_b(a)-4.2, -50, 172, 1)
fill(1, lambda a: road_b(a)+4.4, -152, 160, -1)
fill(2, lambda a: road_b(a)+4.4+27.5, -128, 128, -1)
fill(3, lambda a: road_b(a)+4.4+55., -104, 100, -1)
fill(4, lambda a: road_b(a)+4.4+82.5, -66, 72, -1)

# Above the town and past its east end, where the town's own people seldom go
seek('post', 204, road_b(204)+17, 'Roman post', 'X', -1, 24)
seek('bath', 226, road_b(226)+16, 'Bathhouse', 'X', -1, 24)

for q, names in people.items():
    spots = sorted((h for h in houses if h['quarter'] == q and not h['name']), key=lambda h: h['a'])
    for h, n in zip(spots, names): h['name'] = n
for i, h in enumerate(houses):
    h['name'] = h['name'] or f'House {i}'

town = unary_union([lot(h['kind'], h['a'], h['b'], h['turn'], 2.2) for h in houses]+[t['line'].buffer(4) for t in streets[1:]]+[quay, well, oven])
town = town.buffer(3).buffer(-3)
near_road = streets[0]['line'].intersection(box(-165, -60, 180, 95)).buffer(4)
jetties = []
for a, n in ((-101, 20), (-84, 26), (-66, 18), (38, 16)):
    jetties.append(dict(a=a, b=round(shore_b(a)+2, 2), length=n))
stalls = []
for k in range(9):
    a = -106+k*5.6
    b = road_b(a)-6.1
    if quay.contains(box(a-1.7, b-1.4, a+1.7, b+1.4)):
        stalls.append(dict(a=round(a, 2), b=round(b, 2), turn=round(math.degrees(math.atan2(road_b(a+3)-road_b(a-3), 6)), 1)))
plan = dict(centre=CENTRE.tolist(), turn=29., houses=houses, jetties=jetties, stalls=stalls,
            well=[24.5, 47.], oven=[round(oven.centroid.x, 2), round(oven.centroid.y, 2)], booth=[-168., round(road_b(-168)+5.5, 2)],
            streets=[dict(name=s['name'], width=s['width'], points=np.array(s['line'].coords).round(2).tolist()) for s in streets],
            quay=np.array(quay.exterior.coords).round(2).tolist() if quay.geom_type == 'Polygon' else np.array(max(quay.geoms, key=lambda g: g.area).exterior.coords).round(2).tolist(),
            yard=np.array(yard.exterior.coords).round(2).tolist(),
            town=[np.array(g.exterior.coords).round(1).tolist() for g in (town.geoms if hasattr(town, 'geoms') else [town])],
            shore=[[a, shore_b(a)] for a in range(-230, 231, 2)])


def inland():
    """Move the town by the storyboard's step. Town metres stay the same for whatever moves, so what stays behind shifts the other way."""
    global CENTRE, shore_b
    import capernaum_plan_kit as P
    old, CENTRE = CENTRE, np.array(P.CENTRE); da, db = local(old)
    back = lambda pts: (np.array(pts)+(da, db)).round(2).tolist()
    now = {r['name']: local(np.array(r['points_unreal_cm'])[:, :2]/100) for r in json.loads((src/'roads.json').read_text())['roads']}
    road = now['Shore road']; road = road[(abs(road[:, 0]) < 260) & (abs(road[:, 1]) < 90)]; road = road[np.argsort(road[:, 0])]
    at = lambda a: float(np.interp(a, road[:, 0], road[:, 1]))
    for h in houses:                               # past the end of the move the road eases back to its old line, and its houses with it
        if h['kind'] in ('post', 'bath'): h['b'] = round(h['b']+at(h['a'])-road_b(h['a']), 2)
    a, b = local((1148.2, 408.6)); houses.append(dict(kind='centurion', a=round(a, 2), b=round(b, 2), turn=71., name="Centurion's house", quarter='X', front=1, mirror=True))
    a, b = local((1054, 438)); houses.append(dict(kind='D', a=round(a, 2), b=round(b, 2), turn=1., name="Benjamin's olive press", quarter='X', front=-1, mirror=False))
    houses.append(dict(kind='saltshed', a=-36., b=-5., turn=0., name='The salting shed', quarter='S', front=-1, mirror=False))
    for h in houses:                               # every floor level with the ground at its door
        w, d = KIT[h['kind']]; c, s = math.cos(math.radians(h['turn'])), math.sin(math.radians(h['turn']))
        door, rear = (float(np.mean([height(h['a']+u*c-v*s, h['b']+u*s+v*c) for u in np.linspace(-w/2, w/2, 7)])) for v in (h['front']*(d/2+.5), -h['front']*(d/2+.5)))
        h['level'] = round(max(door*.92+rear*.08 if h['kind'] != 'synagogue' else (door+rear)/2, .9), 2)
    shore = {a: next(b for b in np.arange(-70, 90, .5) if height(a, b) > .25) for a in range(-230, 231)}
    shore_b = lambda a: float(np.interp(a, list(shore), list(shore.values())))
    streets[0]['line'] = LineString(road)
    for q in jetties+stalls: q['a'], q['b'] = round(float(q['a']+da), 2), round(float(q['b']+db), 2)
    plan.update(centre=CENTRE.tolist(), quay=back(plan['quay']), booth=[-168., round(at(-168)+5.5, 2)], shore=[[a, shore_b(a)] for a in range(-230, 231, 2)],
                yard=np.array([(118, shore_b(118)+1), (150, shore_b(150)+1), (150, shore_b(150)+9), (118, shore_b(118)+11)]).round(2).tolist())
    plan['streets'][0]['points'] = road.round(2).tolist()
    town = unary_union([lot(h['kind'], h['a'], h['b'], h['turn'], 2.2) for h in houses]+[main.buffer(4), Polygon(plan['quay']).buffer(0), Polygon([(a, at(a)) for a in range(-114, -51, 2)]+[(a, shore_b(a)+1.5) for a in range(-52, -115, -2)]).buffer(0), well, oven]).buffer(3).buffer(-3)
    plan['town'] = [np.array(g.exterior.coords).round(1).tolist() for g in (town.geoms if hasattr(town, 'geoms') else [town])]
    # The storyboard's own limits: dry walls, clear roads, and graves at least 25 m from any house
    lots = {h['name']: lot(h['kind'], h['a'], h['b'], h['turn']) for h in houses}; water = [Point(a, next(b for b in np.arange(60, -90, -.25) if height(a, b) < 0)) for a in range(-230, 231)]
    wet = sorted((round(min(s.distance(w) for w in water), 1), n) for n, s in lots.items())[:6]
    graves = min((round(s.distance(Point(*local((1086.45, 417.83)))), 1), n) for n, s in lots.items())
    print('CHECK nearest to the water', wet, 'to the tombs', graves)
    for n, s in lots.items():
        for r in ('Shore road', 'Chorazin road', "Centurion's lane", 'Tombs track'):
            if s.intersects(LineString(now[r]).buffer(1.8 if 'road' in r else 1.)): print('  on the', r, n)
        for m, t in lots.items():
            if n < m and s.buffer(-.06).intersects(t): print('  overlap', n, m)
        if 'Centurion' in n: print('  centurion to the next house', round(min(s.distance(t) for m, t in lots.items() if m != n), 1))


inland()
(out/'capernaum.json').write_text(json.dumps(plan))


def picture():
    from PIL import Image, ImageDraw
    S, lo, hi = 5, (-200, -45), (250, 180)
    im = Image.new('RGB', ((hi[0]-lo[0])*S, (hi[1]-lo[1])*S), (96, 116, 62))
    d = ImageDraw.Draw(im)
    px = lambda p: ((p[0]-lo[0])*S, (hi[1]-p[1])*S)
    aa, bb = np.meshgrid(np.arange(lo[0], hi[0], .5), np.arange(hi[1], lo[1], -.5))
    z = height(aa, bb)
    base = np.asarray(im.resize((z.shape[1], z.shape[0]))).astype(float)
    base = base*(1+.35*np.sin(z*np.pi)[..., None]*.3)
    base[z < .1] = (58, 104, 140)
    im.paste(Image.fromarray(base.clip(0, 255).astype(np.uint8)).resize(im.size))
    for g in plan['town']: d.polygon([px(p) for p in g], fill=(150, 125, 92))
    for s in streets: d.line([px(p) for p in s['line'].coords], fill=(190, 165, 125), width=int(s['width']*S))
    d.polygon([px(p) for p in plan['quay']], fill=(170, 160, 145))
    tone = dict(S=(205, 150, 90), H=(90, 140, 190), W=(190, 110, 110), E=(140, 140, 140), U=(130, 170, 90), X=(200, 90, 90))
    for h in houses:
        d.polygon([px(p) for p in lot(h['kind'], h['a'], h['b'], h['turn']).exterior.coords], fill=tone[h['quarter']], outline=(20, 20, 20))
        c, s = math.cos(math.radians(h['turn'])), math.sin(math.radians(h['turn']))
        v = h['front']*KIT[h['kind']][1]/2
        q = px((h['a']-v*s, h['b']+v*c))
        d.ellipse([q[0]-5, q[1]-5, q[0]+5, q[1]+5], fill=(255, 240, 120))
        d.text(px((h['a']-7, h['b']+2)), h['name'].split()[0]+'\n'+h['kind']+f"\n{h['level']}", fill=(0, 0, 0))
    for j in jetties: d.line([px((j['a'], j['b'])), px((j['a'], j['b']-j['length']))], fill=(60, 60, 60), width=10)
    for s in stalls: d.rectangle([*px((s['a']-1.5, s['b']+1)), *px((s['a']+1.5, s['b']-1))], fill=(230, 220, 120))
    for p in (plan['well'], plan['oven'], plan['booth']): q = px(p); d.ellipse([q[0]-8, q[1]-8, q[0]+8, q[1]+8], fill=(255, 80, 60))
    im.save(out/'capernaum.png')


picture()
kinds = {}
for h in houses: kinds[h['quarter']] = kinds.get(h['quarter'], 0)+1
print('CHECK', len(houses), 'buildings', kinds, 'stalls', len(stalls))
