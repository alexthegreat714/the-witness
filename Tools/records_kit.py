"""What Avtalion's records room needs: its board floor, a rack and a basket of scrolls, a writing table, the ledger, and the night guard's club.

Same units and helpers as capernaum_kit.py, which runs build() with the rest. Run alone, it adds these pieces to kit.json.
"""
import json
import math
import numpy as np
import capernaum_kit as K

# Boards that creak, as (row from the door, x from, x to). BetweenTheLines.cpp holds the same three.
LOOSE = ((2, 2.5, 4.5), (5, 3.0, 4.5), (6, 1.15, 2.55))


def floor():
    """Eleven rows of boards from the door inward, placed from the middle of the house. The loose ones are pale and stand up at one end."""
    m, r, wood = K.Mesh(), np.random.default_rng(31), np.array(K.WOOD)
    for k in range(11):
        y = -2.95-.30*k; mine = [q[1:] for q in LOOSE if q[0] == k]
        joint = mine[0][0] if mine and mine[0][0] > 1.2 else mine[0][1] if mine else r.uniform(2.1, 3.7)
        for a, b in ((1.15, joint), (joint, 4.5)):
            loose = bool(mine) and abs(a-mine[0][0]) < .01
            m.box(((a+b)/2, y, .065 if loose else .045), (b-a-.012, .272 if loose else .288, .026), 'Wood', wood*(1.75 if loose else r.uniform(.62, .85)), pitch=1.1 if loose else 0, roll=2.5 if loose else 0, rough=.005 if loose else .003)
            for x in (a+.07, b-.07): m.lump((x, y+r.uniform(-.05, .05), .079 if loose else .059), (.014, .014, .006), 'Clay', (.03, .025, .02), 1, square=1.)
    m.write('RecordsFloor')


def roll(m, a, b, r, seed):
    """One scroll: rolled papyrus with a darker end and a tie."""
    q = np.random.default_rng(seed); a, b = np.array(a, float), np.array(b, float); c = np.array((.44, .33, .17))*q.uniform(.75, 1.15)
    m.log(a, b, r, r, 'Lime', c, 12, 3); d = (b-a)/np.linalg.norm(b-a); m.log(b-d*.002, b+d*.002, r*.62, r*.55, 'Lime', c*.35, 10, 2)
    h = a+(b-a)*q.uniform(.4, .6); m.log(h-d*.006, h+d*.006, r*1.10, r*1.10, 'Reed', K.ROPE, 10, 2)


def rest():
    r, wood = np.random.default_rng(8), np.array(K.WOOD)
    m = K.Mesh()                                   # the rack: its back to a wall, open toward +X
    for y in (-.75, 0, .75): m.box((.16, y, .80), (.30, .04, 1.60), 'Wood', wood*.8, rough=.004)
    m.box((.015, 0, .80), (.02, 1.5, 1.56), 'Wood', wood*.5)
    for i, z in enumerate((.10, .48, .86, 1.24, 1.60)):
        m.box((.16, 0, z), (.31, 1.54, .035), 'Wood', wood*r.uniform(.8, 1.), rough=.004)
        if i == 4: break
        for side in (-1, 1):
            n = int(r.integers(5, 9))
            for k in range(n):
                q = r.uniform(.024, .034); layer = k >= 5; y = side*.375+(k-5 if layer else k)*.115-(.17 if layer else .23)
                roll(m, (.05, y+r.uniform(-.01, .01), z+.018+q+(.062 if layer else 0)), (.29+r.uniform(-.03, .04), y+r.uniform(-.015, .015), z+.018+q+(.062 if layer else 0)), q, int(r.integers(1e6)))
    m.blocks.append(((0, -.77, 0), (.32, .77, 1.62))); m.write('ScrollRack')
    m = K.Mesh(); w, t = np.linspace(0, 2*math.pi, 89), np.linspace(0, 1, 44)[:, None]                    # scrolls standing in a basket
    rad = .19+.06*t+.007*np.sin(w*22+np.round(t*13)*math.pi); p = np.stack([rad*np.cos(w), rad*np.sin(w), np.broadcast_to(t*.36, rad.shape)], -1)
    for s in (1, .95): m.grid(p*(s, s, 1), 'Reed', np.array(K.REED)*(.9 if s == 1 else .4), ('from' if s == 1 else 'to', (0, 0, .15)))
    m.cord([(.25*math.cos(a), .25*math.sin(a), .36) for a in np.linspace(0, 2*math.pi, 25)], .014, 'Reed', np.array(K.REED)*.8, 6)
    for k in range(9):
        a, d = k*2.4, .04+.012*k; roll(m, (d*math.cos(a), d*math.sin(a), .05), (d*1.6*math.cos(a), d*1.6*math.sin(a), r.uniform(.46, .60)), r.uniform(.022, .030), 90+k)
    m.write('BasketScrolls')
    m = K.Mesh()                                   # the writing table, long along Y
    m.box((0, 0, .60), (.58, 1.15, .04), 'Wood', wood*1.05, rough=.004)
    for x in (-1, 1):
        for y in (-1, 1): m.log((x*.24, y*.50, 0), (x*.23, y*.49, .58), .026, .03, 'Wood', wood, 8)
        m.log((x*.235, -.49, .20), (x*.235, .49, .20), .017, .017, 'Wood', wood, 7)
    m.lathe((.12, .42, .62), [(.034, 0), (.036, .03), (.022, .045), (.018, .044), (.001, .030)], 'Clay', (.05, .04, .035), 14, .3); m.log((.05, .40, .626), (-.10, .33, .626), .0035, .0015, 'Reed', (.33, .25, .12), 6, 2)
    m.blocks.append(((-.29, -.58, 0), (.29, .58, .62))); m.write('WritingTable')
    m = K.Mesh(); v, u = np.meshgrid(np.linspace(-1, 1, 70), np.linspace(-1, 1, 24)); z = .004+.05*np.abs(v)**14                    # the ledger, unrolled: columns of names and sums, read from -X
    fiber = .86+.16*K.noise(np.stack([u*3+9, v*90+200], -1), 5)+.12*K.noise(np.stack([u*70+90, v*3+20], -1), 6)
    m.grid(np.stack([u*.125, v*.36, z], -1), 'Lime', np.array((.50, .37, .19))*fiber[..., None], (0, 0, 1))
    for e in (-1, 1): m.log((-.128, e*.365, .024), (.128, e*.365, .024), .023, .023, 'Lime', (.42, .31, .16), 14, 2)
    for col in range(5):
        for line in range(9):
            y, x = .30-.128*col, .094-.0225*line
            for part, wide in ((0, .056), (.070, .026)):
                e = 0
                while e < wide: q = r.uniform(.004, .009); s = r.uniform(-.004, .004); m.log((x+s, y-part-e, .0062), (x-s+r.uniform(-.003, .003), y-part-e-q, .0062), .0008, .0007, 'Clay', (.018, .013, .010), 4, 2, caps=False); e += q+r.uniform(.001, .004)
    m.write('Ledger')
    m = K.Mesh(); m.log((0, 0, -.12), (0, 0, .52), .017, .040, 'Wood', wood*.7, 11, 7, .012, 3)                                    # the club, held near its thin end
    for k in range(6): a = k*2.2; m.lump((.034*math.cos(a), .034*math.sin(a), .30+.035*k), (.03, .03, .03), 'Wood', wood*.55, k, square=1., n=7)
    m.write('Club')


def build():
    floor(); rest()


if __name__ == '__main__':
    build(); kit = json.loads((K.OUT/'kit.json').read_text()) | K.KIT; (K.OUT/'kit.json').write_text(json.dumps(kit)); print('CHECK', {n: k['triangles'] for n, k in K.KIT.items()})
