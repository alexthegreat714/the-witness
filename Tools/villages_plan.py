"""Lay out Chorazin on its slope and Bethsaida on its mound, with its landing on the shore and the toll post at the Jordan.

Houses line crooked lanes and turn with them. Town metres: a runs east, b runs north. Writes chorazin.json and bethsaida.json in Unreal/Saved/LakeRegion.
"""
import json
import math
from pathlib import Path
import numpy as np
from shapely.affinity import rotate, translate
from shapely.geometry import LineString, Point, box
from shapely.ops import unary_union
import capernaum_plan_kit as P

root = Path(__file__).resolve().parents[1]
src, out = root/'ArtSource/LakeRegion', root/'Unreal/Saved/LakeRegion'
land = (np.fromfile(src/'heightmap.r16', '<u2').reshape(3151, 2269).astype(float)-6483)*.00171875
listed = {r['name']: (r['width_m'], np.array(r['points_unreal_cm'])[:, :2]/100) for r in json.loads((src/'roads.json').read_text())['roads']}


def height(a, b):
    x, y = P.ground(a, b); i, j = int(x), int(y); u, v = x-i, y-j
    return (land[j, i]*(1-u)+land[j, i+1]*u)*(1-v)+(land[j+1, i]*(1-u)+land[j+1, i+1]*u)*v


class Village:
    def __init__(self, name, seed, streets, keep):
        P.use(name); self.name, self.rng, self.houses = name, np.random.default_rng(seed), []
        self.streets = [dict(name=n, width=w, points=[list(map(float, p)) for p in pts]) for n, w, pts in streets]
        self.taken = [LineString(np.stack(P.town(*p.T), -1)).buffer(w/2+.9) for w, p in listed.values()]
        self.taken += [LineString(s['points']).buffer(s['width']/2+.25) for s in self.streets]+[Point(a, b).buffer(r) for a, b, r in keep]

    def lot(self, h, grow=0.):
        w, d = P.KIT[h['kind']]
        return translate(rotate(box(-w/2-grow, -d/2-grow, w/2+grow, d/2+grow), h['turn'], origin=(0, 0)), h['a'], h['b'])

    def put(self, kind, a, b, turn, front, quarter, name='', step=3.2, fine=False):
        w, d = P.KIT[kind]; h = dict(kind=kind, a=round(a, 2), b=round(b, 2), turn=round(turn, 1), front=front, quarter=quarter, name=name, mirror=bool(self.rng.integers(2)), fine=fine)
        s = self.lot(h).buffer(-.05)
        if any(s.intersects(t) for t in self.taken): return False
        c, k = math.cos(math.radians(turn)), math.sin(math.radians(turn)); at = lambda u, v: height(a+u*c-v*k, b+u*k+v*c)
        edges = [at(u, v) for u in np.linspace(-w/2, w/2, 6) for v in np.linspace(-d/2, d/2, 6)]
        if max(edges)-min(edges) > step or min(edges) < -.2: return False
        door, back = (np.mean([at(u, v*front*(d/2+.5)) for u in np.linspace(-w/2, w/2, 7)]) for v in (1, -1))
        h['level'] = round(max(float(door*.92+back*.08), .95), 2); self.houses.append(h); self.taken.append(self.lot(h)); return True

    def near(self, kind, a, b, quarter, name, turn=0., front=-1, step=3.6, fine=False, reach=22):
        """As close to this spot as the ground and the neighbours allow."""
        for more in (0, 1., 2.):                   # a steeper terrace if nothing flatter is free
            for r in np.arange(0, reach, 1.):
                for t in np.linspace(0, 2*math.pi, max(1, int(r*4)), endpoint=False):
                    if self.put(kind, a+r*math.cos(t), b+r*math.sin(t), turn, front, quarter, name, step+more, fine): return
        raise AssertionError((self.name, name, 'has no room'))

    def line(self, street, quarter, count, kinds, step=3.2, sides=(1, -1), gap=.45):
        """Houses along both sides of a lane, turned the way the lane runs."""
        way = LineString(street['points']); done = 0
        for side in sides:
            s = 0.
            while s < way.length and done < count:
                for kind in self.rng.permutation(kinds):
                    w, d = P.KIT[kind]; p, q = (np.array(way.interpolate(min(max(s+e, 0), way.length)).coords[0]) for e in (0, w))
                    if np.hypot(*(q-p)) < w*.6: continue
                    turn = math.degrees(math.atan2(q[1]-p[1], q[0]-p[0])); n = np.array([-(q-p)[1], (q-p)[0]])/np.hypot(*(q-p))*side
                    if any(self.put(kind, *((p+q)/2+n*(street['width']/2+gap+e+d/2)), turn, -side, quarter, '', step) for e in (0, .7, 1.5, 2.6)): done += 1; s += w; break
                else: s += 1.5
        return done

    def people(self, names):
        for q, text in names.items():
            free = [h for h in self.houses if h['quarter'] == q and not h['name']]
            for h, n in zip(free, text.split('|')): h['name'] = n
            if len(free) != len(text.split('|')): print(f'  {self.name} {q}: {len(free)} houses for {len(text.split("|"))} households')
        for i, h in enumerate(self.houses): h['name'] = h['name'] or f'House {i}'

    def write(self, span, **more):
        turned = [self.lot(h, 2.6) for h in self.houses]+[LineString(s['points']).buffer(s['width']/2+1.) for s in self.streets]+[Point(a, b).buffer(r) for a, b, r in more.get('yards', [])]
        area = unary_union(turned).buffer(3).buffer(-3); area = [g for g in (area.geoms if hasattr(area, 'geoms') else [area])]
        plan = dict(centre=list(P.CENTRE), turn=P.TURN, houses=self.houses, streets=self.streets, town=[np.array(g.exterior.coords).round(1).tolist() for g in area], jetties=[], stalls=[], span=span, **more)
        (out/f'{self.name}.json').write_text(json.dumps(plan)); self.picture(plan, span)
        kinds = [h['quarter'] for h in self.houses]; print('CHECK', self.name, len(self.houses), 'buildings', {q: kinds.count(q) for q in sorted(set(kinds))})

    def picture(self, plan, span):
        from PIL import Image, ImageDraw
        a0, a1, b0, b1 = span; S = min(8., 1500/(b1-b0)); aa, bb = np.meshgrid(np.arange(a0, a1, .5), np.arange(b1, b0, -.5)); x, y = P.ground(aa, bb); z = land[y.astype(int).clip(0, 3150), x.astype(int).clip(0, 2268)]
        line = (np.floor(z) != np.floor(np.roll(z, 1, 0))) | (np.floor(z) != np.floor(np.roll(z, 1, 1)))
        im = Image.fromarray(np.where((z < 0)[..., None], (58, 104, 140), np.where(line[..., None], (92, 104, 70), (140, 150, 98))).astype(np.uint8)).resize((int((a1-a0)*S), int((b1-b0)*S))); d = ImageDraw.Draw(im)
        px = lambda p: ((p[0]-a0)*S, (b1-p[1])*S)
        for ring in plan['town']: d.polygon([px(p) for p in ring], outline=(120, 90, 50), fill=(168, 146, 110))
        for w, p in listed.values(): d.line([px(q) for q in np.stack(P.town(*p.T), -1)], fill=(210, 185, 140), width=int(w*S))
        for s in plan['streets']: d.line([px(p) for p in s['points']], fill=(200, 175, 130), width=int(s['width']*S))
        for a, b, r in plan.get('yards', []): d.ellipse([*px((a-r, b+r)), *px((a+r, b-r))], fill=(190, 170, 120), outline=(60, 50, 30))
        for h in self.houses:
            w, e = P.KIT[h['kind']]; d.polygon([px(p) for p in self.lot(h).exterior.coords], fill=dict(U=(190, 110, 110), T=(190, 110, 110), M=(205, 150, 90), H=(205, 150, 90), L=(120, 150, 190)).get(h['quarter'], (150, 150, 150)), outline=(20, 20, 20))
            t = math.radians(h['turn']); v = h['front']*e/2; q = px((h['a']-v*math.sin(t), h['b']+v*math.cos(t))); d.ellipse([q[0]-4, q[1]-4, q[0]+4, q[1]+4], fill=(255, 240, 120)); d.text(px((h['a']-5, h['b']+2)), h['name'].split()[0]+f"\n{h['level']}", fill=(0, 0, 0))
        im.save(out/f'{self.name}.png')


def pad(a, b, w, d):
    """Ground levelled under something that needs a flat floor."""
    return dict(ring=[[a-w, b-d], [a+w, b-d], [a+w, b+d], [a-w, b+d]], level=round(float(np.mean([height(a+u*w, b+v*d) for u in (-1, 0, 1) for v in (-1, 0, 1)])), 2))


def chorazin():
    square = (-1., 7.)
    streets = [('Village lane', 5., [(-55, -26), (-41, -12), (-33, -7), (-23, -4), (-14, -4), (-5, 0), (4, 10), (7, 22), (3, 33), (-6, 44), (-12, 55), (-15, 68), (-17, 84)]),
               ('Well lane', 2.8, [(-3, 0), (6, -12), (8, -28), (2, -46), (-5, -62), (-6, -76)]), ('Lower lane', 2.8, [(-47, -38), (-22, -35), (7, -31), (30, -27), (58, -30)]), ('Oven lane', 2.8, [(4, 10), (22, 6), (42, 9), (60, 4)]),
               ('Upper lane', 2.8, [(-52, 63), (-30, 58), (-12, 56), (14, 60), (38, 57), (56, 62)]), ('Bottom lane', 2.6, [(-38, -66), (-5, -62), (30, -60)])]
    v = Village('chorazin', 11, streets, [(*square, 6.), (62, 80, 7.5), (-52, -52, 9), (-72, -84, 5), *[(a, b, 6.2) for a, b in ((-46, 88), (-32, 94), (-60, 97))]])
    s = v.streets
    v.near('avtalion', 16, 76, 'U', 'U1 Ishmael', -4, -1); v.near('D', 40, 70, 'U', 'U2 Nadab', 4, -1); v.near('A', 18, 22, 'M', 'M1 Jehiah the elder', 0, -1, 4.2)
    v.near('A', -36, -52, 'L', "L1 Bezalel's yard", 4, 1)
    v.line(s[4], 'U', 4, ['D', 'D', 'A'], 4.4); v.line(s[3], 'M', 3, ['D', 'A'], 3.6); v.line(s[0], 'M', 2, ['D'], 3.6); v.line(s[2], 'L', 6, ['D', 'D', 'A'], 3.6); v.line(s[5], 'L', 2, ['D', 'A']); v.line(s[1], 'L', 2, ['D'])
    v.near('A', -30, 74, 'X', "X1 Bela'el", 0, -1, reach=34); v.near('D', -64, 72, 'X', 'X2 Huppah', 10, -1, reach=34); v.near('D', 68, -52, 'X', 'X3 Ahlab', 0, 1)
    v.people(dict(U='U3 Shaphat|U4 Elidad|U5 Shobach|U6 Old Abiasaph', M='M2 Ithmah|M3 Jehallel|M4 Pelet|M5 Kushaiah the potter|M6 Euphemia', L="L2 Uriel|L3 Lysias|L4 Jeriah's wine shop|L5 Talmon|L6 Medad|L7 Beor"))
    v.write([-110, 90, -100, 104], square=square, press=[62, 80], floors=[[-46, 88], [-32, 94], [-60, 97]], stoneyard=[-52, -52], winepress=[-72, -84], quarry=[-97, -24], pads=[pad(-46, 88, 5.6, 5.6), pad(-32, 94, 5.6, 5.6), pad(-60, 97, 5.6, 5.6), pad(-72, -84, 3.4, 4.2)],
            yards=[(*square, 7), (62, 80, 7), (-52, -52, 8), (-46, 88, 6.5), (-32, 94, 6.5), (-60, 97, 6.5), (-72, -84, 4.5)])


def bethsaida():
    streets = [('Main street', 5., [(-2, -30), (-2, -19), (0, -10), (4, 9), (10, 24), (22, 35), (40, 38), (58, 38)]), ('High street', 4., [(-76, 20), (-40, 15), (0, 9), (28, 8), (52, 10), (84, 14)]), ('North lane', 3., [(-72, 56), (-34, 52), (8, 50), (22, 36)]),
               ('South lane', 3., [(-2, -24), (24, -23), (50, -19), (76, -16)]), ('West lane', 3., [(-40, 15), (-38, 34), (-34, 52)]), ('Landing lane', 4., [(-72, -472), (-26, -475), (16, -470)]), ('Jetty lane', 3., [(-40, -474), (-41, -506)])]
    v = Village('bethsaida', 23, streets, [(56, 10, 7.), (62, 54, 12.5), (50, 55, 6), (74, 54, 6), (-10, 22, 4.5), (10, -492, 9), (-31, -488, 4.5), (-98, -206, 1)]); s = v.streets
    v.taken.append(box(50.5, -40, 57.5, 46))        # the old city wall
    v.near('avtalion', 36, 56, 'T', 'T1 Philokrates', 0, -1, fine=True); v.near('C', 100, 46, 'T', 'T3 Zebina', 0, -1, reach=40); v.near('A', 72, 27, 'T', 'T2 Akylas', 2, 1, reach=40); v.near('D', 88, 40, 'T', 'T4 Hilarion', 0, -1, reach=40)
    v.near('store', -52, -484, 'L', 'L1 Shimshai', 0, -1)
    v.line(s[1], 'H', 8, ['A', 'C', 'A', 'D'], 3.6); v.line(s[2], 'H', 5, ['A', 'C', 'D'], 3.6); v.line(s[3], 'H', 4, ['A', 'C', 'D'], 3.6); v.line(s[0], 'H', 2, ['D'], 3.6); v.line(s[5], 'L', 4, ['D'])
    v.near('D', -96, 44, 'X', 'X1 Ahiah', 0, -1); v.near('A', 92, -36, 'X', 'X2 Ishpah', 0, 1); v.near('D', -92, -12, 'X', 'X3 Bimhal', 0, 1); v.near('D', -84, -198, 'X', 'X4 Philotas, the toll post', 0, 1, reach=30)
    v.people(dict(T='', H="H1 Hanameel|H2 Philip the fisherman|H3 Hupham|H4 Mibsam|H5 Gaham the winegrower|H6 Old Ethni|H7 Zabbai|H8 Hasshub|H9 Jamlech|H10 Hiddai|H11 Nikarete|H12 Elpaal|H13 Hasadiah's wine shop|H14 Bechorath|H15 Hothir", L='L2 Nahor|L3 Raamiah the salter|L4 Arza|L5 Old Azrikam'))
    v.write([-120, 125, -540, 90], temple=[62, 54], gate=[54, 10], well=[-10, 22], landing=[-41, -506], pads=[pad(62, 54, 13.5, 6.5)], toll=[-98, -206], tomb=[110, 62], vines=[[-86, 72, 22, 9, 0], [104, -8, 14, 14, 0], [34, -52, 26, 12, 4], [80, -66, 18, 12, -6]],
            yards=[(62, 54, 12.5), (54, 10, 8), (-10, 22, 5), (10, -492, 10), (-31, -488, 5), (-98, -206, 9)])


if __name__ == '__main__':
    chorazin()
    bethsaida()
