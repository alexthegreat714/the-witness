"""Lay out Hippos on its ridge: the main street, the temple and its wall, the agora, the gymnasium, the east gate, the Jewish lane and the harbor below.

Town metres: a runs east along the ridge, b runs north across it, from map (2157.5, 1991). Writes Unreal/Saved/LakeRegion/hippos.json.
"""
import math
import numpy as np
from shapely.affinity import rotate, translate
from shapely.geometry import LineString, box
import capernaum_plan_kit as P
import villages_plan as V

P.use('hippos')
at = lambda x, y: tuple(float(q) for q in P.town(x, y))
street = np.stack(P.town(*V.listed['Hippos main street'][1].T), -1)
mid = lambda a: float(np.interp(a, *street[np.argsort(street[:, 0])].T))
TEMPLE, AGORA, GYM, GATE, HARBOR = (2., mid(2)+19.), (2., mid(2)-20.), (44., mid(44)-20.6), (97., mid(97)), at(1905, 2030)
STREETS = [('North lane', 2.6, [(-94, mid(-94)+20.), (-19, mid(-19)+20.)]), ('North lane east', 2.6, [(24, mid(24)+20.), (92, mid(92)+20.)]), ('Jewish lane', 2.6, [(-92, mid(-92)-20.), (-20, mid(-20)-20.)]), ('South lane east', 2.6, [(62, mid(62)-20.), (92, mid(92)-20.)]),
           *[(f'Side street {k+1}', 3., [(a, -33), (a, 34)]) for k, a in enumerate((-54., 60.8))],
           ('Harbor lane', 3.2, [(HARBOR[0]-13, HARBOR[1]+74), (HARBOR[0]-6, HARBOR[1]+44), (HARBOR[0]-2, HARBOR[1]+16), (HARBOR[0]+1, HARBOR[1]-6)])]


def box_at(p, w, d, turn=0.):
    return translate(rotate(box(-w/2, -d/2, w/2, d/2), turn, origin=(0, 0)), *p)


def main():
    v = V.Village('hippos', 29, STREETS, []); s = {q['name']: q for q in v.streets}
    v.taken += [LineString(street).buffer(4.6), box_at(TEMPLE, 38, 27), box_at(AGORA, 40, 29), box_at(GATE, 9, 24)]
    assert v.put('centurion', *GYM, 0, 1, 'E', 'E3 Gymnasium, Timoleon', 9., True), 'no room for the gymnasium'
    v.near('A', 80, -32, 'E', 'E1 Abgar, the caravan inn', 0, 1, 9., reach=16)
    main_street = dict(points=street.tolist(), width=9.2)
    v.line(main_street, 'M', 60, ['E', 'E', 'D'], 9.); [v.line(s[n], q, 14, ['E', 'E', 'D'], 9.) for n, q in (('North lane', 'M'), ('North lane east', 'M'), ('Jewish lane', 'J'), ('South lane east', 'M'))]
    v.line(s['Harbor lane'], 'H', 7, ['E', 'E', 'D'], 4.4)
    for h in v.houses:                             # quarters by where they stand
        if h['quarter'] == 'M': h['quarter'] = 'W' if h['a'] < -44 else 'A' if h['a'] < 42 else 'E'
        if h['quarter'] == 'A' and not h['name']: h['fine'] = True
    v.people(dict(A='A1 Aristion|A2 Hegesias|A3 Demetrios|A4 Old Lysimachos|A5 Apollonios|A6 Sosibios|A7 Damon|A8 Kallimachos|A9 Pamphilos', E='E4 Nikandros the smith|E5 Thrasyllos|E6 Mnason|E7 Bacchios|E8 Lampon',
                  W='W1 Philinos|W2 Old Eumelos|W3 Teukros|W4 Chares|W5 Thyonis', J='J1 Lemuel|J2 Zimri|J3 Hezekiel|J4 Hosah', H='H1 Gidon|H2 Pallu|H3 Diokles|H4 Phormion|H5 Herakleon'))
    pads = [dict(ring=[list(q) for q in box_at(p, w, d).exterior.coords[:4]], level=round(float(np.median([V.height(p[0]+u*w/2, p[1]+k*d/2) for u in np.linspace(-1, 1, 7) for k in np.linspace(-1, 1, 7)])), 2)) for p, w, d in ((TEMPLE, 36, 25), (AGORA, 38, 27))]
    v.write([-300, 108, -165, 60], street=street.round(2).tolist(), temple=TEMPLE, square=AGORA, gym=GYM, gate=GATE, harbor=HARBOR, pads=pads,
            yards=[(a, b, 8) for a in range(-88, 97, 10) for b in (-24, -10, 6, 24)]+[(*HARBOR, 10)])
    print('pads', [p['level'] for p in pads], 'street at', [round(mid(a), 1) for a in (-80, 0, 80)], 'harbor', [round(q, 1) for q in HARBOR])


main()
