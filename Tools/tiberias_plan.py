"""Lay out Tiberias: the south gate, the colonnaded cardo, the low city with its square, the dyers, the terraces, the palace on the height, the racecourse and Hammath.

Town metres: a runs east, b runs north, from map (790, 1970). Writes Unreal/Saved/LakeRegion/tiberias.json.
"""
import math
import numpy as np
from shapely.affinity import rotate, translate
from shapely.geometry import LineString, Point, box
import capernaum_plan_kit as P
import villages_plan as V

P.use('tiberias')
at = lambda x, y: (x-790., 1970.-y)
cardo = np.stack(P.town(*V.listed['Shore road'][1].T), -1)
cardo = cardo[(cardo[:, 1] < 146) & (cardo[:, 1] > -156) & (abs(cardo[:, 0]) < 60)]
SQUARE, PALACE, RACE, GATE = at(745, 1893), at(695, 2220), at(692, 1822), at(816, 2112)
STREETS = [('North street', 4.5, [at(772, 1853), at(735, 1853), at(690, 1855), at(650, 1856)]), ('Bank street', 4.5, [at(764, 1874.5), at(727.5, 1874.5), at(690, 1878), at(655, 1884)]), ('Bath street', 4.5, [at(764, 1911.5), at(727.5, 1911.5), at(672, 1911.5)]),
           ('South street', 4.5, [at(784, 1945), at(735, 1945), at(690, 1943)]), ('West street', 4.5, [at(725, 1853), at(725, 1945)]), ('Dyers\' lane', 3., [at(770, 1829), at(742, 1828)]),
           ('First terrace', 3.6, [at(787, 1975), at(748, 1976), at(712, 1973), at(692, 1968)]), ('Second terrace', 3.6, [at(799, 2017), at(762, 2016), at(722, 2012)]), ('Terrace steps', 3., [at(735, 1945), at(744, 1976), at(750, 2016), at(750, 2036)]),
           ('Palace road', 4., [at(813, 2094), at(796, 2100), at(786, 2084), at(770, 2090), at(764, 2114), at(776, 2134), at(764, 2150), at(744, 2142), at(728, 2154), at(732, 2176), at(716, 2192), at(706, 2198)]),
           ('Hammath lane', 3., [at(866, 2166), at(872, 2152)])]


def box_at(p, w, d, turn=0.):
    return translate(rotate(box(-w/2, -d/2, w/2, d/2), turn, origin=(0, 0)), *p)


def main():
    v = V.Village('tiberias', 19, STREETS, [])
    v.taken += [LineString(cardo).buffer(6.6), box_at(SQUARE, 35, 29), box_at(RACE, 124, 39, 10), box_at(GATE, 26, 12), box_at(at(816, 2097), 20, 18), box_at(at(866, 2150), 16, 14)]
    s = {q['name']: q for q in v.streets}
    # The palace: two colonnaded courts on the height, and the kitchens a terrace below with their own way out.
    for k, name in ((-13.2, 'P1 Palace, the tetrarch'), (13.2, 'P2 Palace, Chuza and Joanna')): assert v.put('centurion', PALACE[0]+k*math.cos(math.radians(30)), PALACE[1]-k*math.sin(math.radians(30)), -30, 1, 'P', name, 9., True)
    v.near('post', *at(722, 2246), 'P', 'P3 Palace kitchens, Glaphyros', -30, 1, 7., reach=30)
    # The places the story names come first.
    v.near('hall', *at(745, 1865), 'L', 'Prayer house', 0, 1, fine=True); v.near('store', *at(712, 1884), 'L', 'L2 Royal bank', 90, -1, fine=True, reach=12)
    v.near('bath', *at(745, 1923.5), 'L', 'Bathhouse', 0, 1, fine=True, reach=14); v.near('D', *at(801, 2116), 'G', 'G1 Guardhouse', 90, -1, 5., reach=30)
    v.near('D', *at(836, 2094), 'G', 'G2 Theudas', 90, 1, reach=26); v.near('D', *at(842, 2110), 'G', 'G3 Sabbaios, the inn', 90, 1, 5., reach=70)
    v.near('avtalion', *at(768, 1995), 'H', 'H1 Dositheos', 0, 1, 5.5, fine=True, reach=50); v.near('avtalion', *at(728, 1993), 'H', 'H4 Theron', 0, 1, 5.5, fine=True, reach=50)
    v.line(s["Dyers' lane"], 'D', 4, ['E'], 4.4); v.line(s['North street'], 'D', 9, ['E', 'E', 'D'], 4.4)
    v.line(s['Bank street'], 'L', 9, ['A', 'D', 'E', 'E'], 4.4); v.line(s['Bath street'], 'L', 9, ['A', 'D', 'E', 'E'], 4.4); v.line(s['South street'], 'L', 9, ['A', 'D', 'E', 'E'], 4.4)
    v.line(s['First terrace'], 'H', 6, ['C', 'D', 'E', 'E'], 5.5); v.line(s['Second terrace'], 'H', 6, ['C', 'D', 'E', 'E'], 5.5)
    v.line(dict(points=cardo.tolist(), width=12.6), 'C', 24, ['E', 'E', 'D'], 5.5)
    v.near('D', *at(862, 2138), 'X', 'X1 Old Ahimelech', 0, -1, 5., reach=80); v.near('D', *at(884, 2196), 'X', 'X3 Abda', 0, 1, 5., reach=80)
    for h in v.houses:                             # doors on the cardo open level with its covered walk
        if h['quarter'] in 'CG': way = LineString(cardo); q = way.interpolate(way.project(Point(h['a'], h['b']))); h['level'] = round(max(h['level'], V.height(q.x, q.y)+.14), 2) if q.distance(Point(h['a'], h['b'])) < 18 else h['level']
    v.people(dict(D='D1 Igal the dyer|D2 Sheva|D3 Ziza|D4 Machir|D5 Jeiel|D6 Nephthalim|D7 Onias', H='H2 Asklepiades|H3 Phineas|H5 Eutychos|H6 Herakleides|H7 Ananias|H8 Menandros',
                  L='L1 Meshullam|L3 Elzabad|L4 Sheshan|L5 Hakupha|L6 Chloe|L7 Amasai|L8 Ptolemaios', C='C1 Heber|C2 Abdon|C3 Simonides|C4 Hashabiah|C5 Yeshebeab|C6 Nikanor|C7 Pythion'))
    pads = [dict(ring=[list(q) for q in box_at(p, w, d, t).exterior.coords[:4]], level=round(float(np.median([V.height(*q) for q in np.array(box_at(p, w, d, t).buffer(-1).segmentize(3.).exterior.coords)])), 2))
            for p, w, d, t in ((SQUARE, 34, 28, 0), (PALACE, 64, 44, -30), (RACE, 120, 28, 10))]; pads[2]['bank'] = 13
    v.write([-190, 110, -300, 180], cardo=cardo.round(2).tolist(), square=SQUARE, palace=[*PALACE, -30], race=[*RACE, 10], gate=GATE, pools=at(866, 2150), pads=pads, yards=[(*SQUARE, 15), (*at(816, 2097), 9), (*at(866, 2150), 8), *[(RACE[0]+u*math.cos(math.radians(10)), RACE[1]+u*math.sin(math.radians(10)), 13.5) for u in range(-48, 49, 8)], *[(PALACE[0]+u, PALACE[1]+24-u*.58, 8) for u in range(-14, 27, 8)]])
    print('pads', [p['level'] for p in pads]); print([(h['name'], h['kind'], h['quarter']) for h in v.houses])


main()
