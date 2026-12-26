"""Lay out Magdala on its real shore: a grid of streets, the quay, the market and its 28 shops, the salt works, the synagogue and the baths.

Town metres as in Capernaum: a runs along the shore (72 degrees north of east), b runs inland. Writes Unreal/Saved/LakeRegion/magdala.json.
"""
import json
import math
from pathlib import Path
import numpy as np
from shapely.affinity import rotate, translate
from shapely.geometry import LineString, box
from shapely.ops import unary_union
import capernaum_plan_kit as P

P.use('magdala')
root = Path(__file__).resolve().parents[1]
src, out = root/'ArtSource/LakeRegion', root/'Unreal/Saved/LakeRegion'
land = (np.fromfile(src/'heightmap.r16', '<u2').reshape(3151, 2269).astype(float)-6483)*.00171875
rng = np.random.default_rng(72)


def height(a, b):
    x, y = P.ground(a, b); i, j = int(x), int(y); u, v = x-i, y-j
    return (land[j, i]*(1-u)+land[j, i+1]*u)*(1-v)+(land[j+1, i]*(1-u)+land[j+1, i+1]*u)*v


roads = {r['name']: np.stack(P.town(*(np.array(r['points_unreal_cm'])[:, :2]/100).T), -1) for r in json.loads((src/'roads.json').read_text())['roads']}
main = roads['Shore road']; main = main[(abs(main[:, 0]) < 200) & (abs(main[:, 1]) < 60)]
order = np.argsort(main[:, 0]); road_b = lambda a: float(np.interp(a, main[order, 0], main[order, 1]))
CROSS, SECOND, THIRD, QUAY, PAD = (-108., -56., -4., 48., 100.), 55., 111., -50., 1.12
houses, taken = [], [LineString(roads['Arbel track']).buffer(2.6), LineString(main).buffer(3.4)]


def lot(kind, a, b, grow=0., turn=0.):
    w, d = P.KIT[kind]
    return translate(rotate(box(-w/2-grow, -d/2-grow, w/2+grow, d/2+grow), turn, origin=(0, 0)), a, b)


def put(kind, a, b, quarter, front, name='', level=None, fine=False):
    w, d = P.KIT[kind]; s = lot(kind, a, b)
    if any(s.buffer(-.05).intersects(t) for t in taken): return False
    edge = lambda v: float(np.mean([height(a+u, b+v) for u in np.linspace(-w/2, w/2, 7)]))
    door, back = edge(front*(d/2+.5)), edge(-front*(d/2+.5))
    if min(door, back) < -.2 and level is None: return False
    taken.append(s)
    houses.append(dict(kind=kind, a=round(a, 2), b=round(b, 2), turn=0., level=round(level or max(door*.92+back*.08, .95), 2), name=name, quarter=quarter, front=front, mirror=bool(rng.integers(2)), fine=fine))
    return True


# The places the story names come first.
assert put('hall', 86, 57.7+7.5, 'N', -1, 'Synagogue', fine=True)
assert put('mikveh', 57, 57.7+6, 'N', -1, 'North bath', fine=True) and put('mikveh', 68.4, 57.7+6, 'N', -1, 'South bath', fine=True)
assert put('avtalion', 116, 57.7+15, 'N', -1, 'N3 Shealtiel', fine=True)
for k, a in enumerate((-117.5, -94, -70.5)): assert put('shed', a, -32.6, 'salt', -1, f'Salt shed {k+1}', 1.2)

cells = [(-134, -110.5), (-105.5, -58.5), (-53.5, -6.5), (-1.5, 45.5), (50.5, 97.5), (102.5, 149.5)]
rows = [(lambda a, d: max(road_b(a)+4.4, 1.5)+d/2, -1), (lambda a, d: SECOND-2.6-d/2, 1), (lambda a, d: SECOND+2.7+d/2, -1), (lambda a, d: THIRD-2.6-d/2, 1)]
for r, (base, front) in enumerate(rows):
    for lo, hi in cells:
        a = lo+rng.uniform(0, .6)
        while a < hi-14:
            mid = (lo+hi)/2; q = 'S' if mid < -56 else 'N' if mid > 48 else 'L'
            first = 'D' if rng.random() < (.55 if q == 'S' else .15) else 'ABC'[rng.integers(3)]
            for kind in (first, 'A', 'B', 'D'):
                w, d = P.KIT[kind]
                if a+w > hi+.2: continue
                b = base(a+w/2, d)
                if r == 3 and max(height(a+u, b+v) for u in (0, w) for v in (-d/2, d/2))-min(height(a+u, b+v) for u in (0, w) for v in (-d/2, d/2)) > 2.6: continue
                if put(kind, a+w/2, b, q, front, fine=q == 'N' and rng.random() < .6): a += w+rng.uniform(.1, .3); break
            else: a += 1.
for a in np.arange(46, 160, .5):                   # fishermen's houses between the street and the beach
    if any(abs(a-c) < 11 for c in (64, 112)): continue               # ways down to the boats
    any(put('D', a, road_b(a)-4.4-8.5-e, 'Q', 1) for e in (0, 1.5, 3, 4.5))
for a in (2.5, 18.8): put('D', a, -24.6-8.5, 'Q', 1, level=1.3)

people = dict(
    N='N1 Nethanel|N2 Mariam|N4 Old Hananel|N5 Hyrcanus|N6 Elzaphan|N7 Ammishaddai|N8 Paltiel the elder', Q='Q1 Shemaryah|Q2 Mered|Q3 Yaddua|Q4 Abishai|Q5 Old Jarib the boatwright|Q6 Zaccur|Q7 Jahath|Q8 Abdi|Q9 Ithamar',
    L='L1 Hanun|L2 Jabal|L3 Shedeur the smith|L4 Malkiel|L5 Zalmon|L6 Rehum|L7 Jeshaiah|L8 Hashum\'s wine shop|L9 Old Ahimaaz|M2 Pagiel|M3 Achbor|M4 Ennan the glassmaker|M5 Jonadab|M6 Zuar|M8 Zabdiel',
    S='S1 Avner|S2 Zabud|S3 Jether|S4 Jashub|S5 Theodosia|S6 Shelesh|S7 Shuthelah|S8 Gazez|S9 Molid')
for q, names in people.items():
    for h, n in zip(sorted((h for h in houses if h['quarter'] == q and not h['name']), key=lambda h: (h['b'] if q in 'SN' else 0, h['a'])), names.split('|')): h['name'] = n
for i, h in enumerate(houses): h['name'] = h['name'] or f'House {i}'

# The market: shops on the two sides and along the street, open to the quay. Each is a, b, and which way its counter faces.
shops = [(-58.2, -49.6+k*3, 90) for k in range(8)]+[(-10.8, -49.6+k*3, -90) for k in range(8)]
shops += [(-55+k*3, -26.6, 0) for k in range(15) if k not in (3, 7, 11)]
streets = [dict(name='Long street', width=8., points=main[order].round(2).tolist())]
streets += [dict(name='Second street', width=5., points=[[-134, SECOND], [150, SECOND]]), dict(name='Upper street', width=4.5, points=[[-134, THIRD], [-60, THIRD]])]
streets += [dict(name=f'Cross street {k+1}', width=5., points=[[a, round(road_b(a), 2)], [a, SECOND if -56 < a < 100 else THIRD]]) for k, a in enumerate(CROSS)]
streets += [dict(name=f'Quay lane {k+1}', width=3.5, points=[[a, round(road_b(a), 2)], [a, -51]]) for k, a in enumerate((-82.3, -44.5, -32.5, -20.5, 10.6))]
pads = [dict(ring=[[-131, -50], [36, -50], [36, -25], [-131, -25]], level=PAD)]
town = unary_union([lot(h['kind'], h['a'], h['b'], 2.4) for h in houses]+[LineString(s['points']).buffer(s['width']/2+1) for s in streets[1:]]+[box(-131, -52, 36, -24)]).buffer(3).buffer(-3)
plan = dict(centre=list(P.CENTRE), turn=P.TURN, houses=houses, shops=shops, streets=streets, pads=pads, quay=[[-128, -50], [28, -50], [28, -58], [-128, -58]], tower=[32.2, -44.5], market=[[-131, -58], [36, -58], [36, -25], [-131, -25]],
            town=[np.array(g.exterior.coords).round(1).tolist() for g in (town.geoms if hasattr(town, 'geoms') else [town])], jetties=[], stalls=[], span=[-150, 165, -52, 122])
(out/'magdala.json').write_text(json.dumps(plan))

from PIL import Image, ImageDraw
S, lo, hi = 5, (-190, -90), (190, 135)
aa, bb = np.meshgrid(np.arange(lo[0], hi[0], .5), np.arange(hi[1], lo[1], -.5)); x, y = P.ground(aa, bb); z = land[y.astype(int), x.astype(int)]
im = Image.fromarray(np.where(z[..., None] < .1, (58, 104, 140), np.stack([96+z*3+8*np.sin(z*6), 116+z*2+8*np.sin(z*6), 62+z*2], -1)).clip(0, 255).astype(np.uint8)).resize(((hi[0]-lo[0])*S, (hi[1]-lo[1])*S)); d = ImageDraw.Draw(im)
px = lambda p: ((p[0]-lo[0])*S, (hi[1]-p[1])*S); poly = lambda ring, c: d.polygon([px(p) for p in ring], fill=c, outline=(20, 20, 20))
for g in plan['town']: poly(g, (150, 125, 92))
for s in streets: d.line([px(p) for p in s['points']], fill=(190, 165, 125), width=int(s['width']*S))
poly(plan['quay'], (120, 120, 120))
for h in houses:
    w, e = P.KIT[h['kind']]; poly(lot(h['kind'], h['a'], h['b']).exterior.coords, dict(N=(190, 110, 110), Q=(90, 140, 190), L=(205, 150, 90), S=(140, 140, 140), salt=(230, 230, 210))[h['quarter']])
    q = px((h['a'], h['b']+h['front']*e/2)); d.ellipse([q[0]-5, q[1]-5, q[0]+5, q[1]+5], fill=(255, 240, 120)); d.text(px((h['a']-7, h['b']+2)), h['name'].split()[0]+'\n'+h['kind']+f"\n{h['level']}", fill=(0, 0, 0))
for a, b, t in shops: poly([(a-1.5, b-1.5), (a+1.5, b-1.5), (a+1.5, b+1.5), (a-1.5, b+1.5)], (240, 210, 100))
im.save(out/'magdala.png')
print('CHECK Magdala', len(houses), 'buildings', {q: sum(h['quarter'] == q for h in houses) for q in ('N', 'L', 'S', 'Q', 'salt')}, 'shops', len(shops))
