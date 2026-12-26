"""Zakkai the potter's kick wheel, the pot on it, his drying board, and the stone bench the elders hear a man from.

Same units and helpers as capernaum_kit.py, which runs build() with the rest. Run alone, it adds these pieces to kit.json.
"""
import json
import math
import numpy as np
import capernaum_kit as K

WET, DRY, BASALT = np.array((.200, .158, .120)), np.array((.40, .325, .235)), np.array((.090, .085, .080))


def wheel():
    wood = np.array(K.WOOD); m = K.Mesh()          # what stands still. He sits on its -X side with his feet inside
    m.lump((0, 0, .02), (.34, .30, .09), 'Stone', BASALT*1.2, 5, square=.8)
    for x in (-1, 1):
        for y in (-1, 1): m.log((x*.43, y*.43, 0), (x*.42, y*.42, .56), .030, .027, 'Wood', wood*(.9+.1*x*y), 9, 4, .004, 3+x+y)
    for y in (-1, 1):
        for z in (.16, .52): m.box((0, y*.42, z), (.90, .035, .06), 'Wood', wood*(.95 if z > .3 else .7), roll=y*1.5, rough=.05)
    for x in (-1, 1): m.box((x*.42, 0, .53), (.04, .86, .05), 'Wood', wood*1.05, rough=.05)
    m.box((.36, 0, .565), (.17, .84, .022), 'Wood', wood*1.15, rough=.06)
    m.lathe((.36, .20, .576), [(.050, 0), (.082, .035), (.086, .052), (.080, .052), (.070, .030), (.001, .022)], 'Clay', K.CLAY, 20, .5)                     # his water, and the slip he wipes off
    for k in range(7): m.lump((.36+.05*math.sin(k*2.3), -.30+.055*k, .578), (.07, .05, .010), 'Clay', WET*(1+.08*(k % 3)), k, square=1., n=8)
    m.blocks.append(((-.44, -.45, 0), (.45, .45, .56))); m.write('WheelStand')
    m = K.Mesh()                                   # what turns
    w = np.linspace(0, 2*math.pi, 33); prof = np.array([(.001, .07), (.27, .07), (.298, .082), (.300, .135), (.285, .150), (.12, .153), (.001, .153)])
    p = np.stack([np.outer(prof[:, 0], np.cos(w)), np.outer(prof[:, 0], np.sin(w)), np.repeat(prof[:, 1:], 33, 1)], -1)
    m.grid(p, 'Stone', BASALT*(.75+.6*K.noise(p*16+40, 4))[..., None], ('from', (0, 0, .11)))
    for k, a in enumerate((.4, 2.9, 4.3)): m.lump((.24*math.cos(a), .24*math.sin(a), .152), (.075, .045, .008), 'Clay', WET*1.35, k, yaw=math.degrees(a), square=1., n=8)
    m.log((0, 0, .15), (0, 0, .61), .030, .026, 'Wood', wood*.8, 11, 4)
    m.lathe((0, 0, .60), [(.001, 0), (.185, 0), (.190, .008), (.190, .032), (.184, .040), (.001, .040)], 'Wood', wood*1.1, 30, 1.)
    for k, (a, d, s) in enumerate(((.3, .150, .06), (1.9, .160, .045), (3.4, .150, .07), (5.0, .162, .04))): m.lump((d*math.cos(a), d*math.sin(a), .641), (s, s*.6, .006), 'Clay', WET*1.2, 9+k, yaw=math.degrees(a)+90, square=1., n=8)
    m.write('WheelHead')


def vessel(m, at, profile, thick, color, ridge=0., n=26, rings=30):
    """A thrown pot: the outside from the foot up, then the inside down again."""
    q = np.array(profile, float); t = np.r_[0, np.cumsum(np.hypot(*np.diff(q, axis=0).T))]; s = np.linspace(0, t[-1], rings); r, z = np.interp(s, t, q[:, 0]), np.interp(s, t, q[:, 1])
    for _ in range(3): r[1:-1] = (r[:-2]+2*r[1:-1]+r[2:])/4
    r = r+ridge*np.sin(z*260)*(z > .02)
    out = [(.001, 0), *zip(r, z)]; lip = [(r[-1]-thick*.5, z[-1]+thick*.35)]; back = [(max(a-thick, .001), max(b, thick)) for a, b in zip(r[::-1], z[::-1])]+[(.001, thick)]
    m.lathe(at, out+lip+back, 'Clay', color, n, .55, top=len(out))


def pots():
    m = K.Mesh(); vessel(m, (0, 0, 0), [(.062, 0), (.095, .04), (.126, .11), (.122, .155), (.092, .195), (.088, .215), (.106, .236)], .010, WET, .0016, 34); m.write('RawPot')
    wood, r = np.array(K.WOOD), np.random.default_rng(12); m = K.Mesh()
    m.box((0, 0, .105), (.38, 1.50, .03), 'Wood', wood*1.1, rough=.06)
    for y in (-.52, .52):
        m.log((-.17, y, .075), (.17, y, .075), .020, .020, 'Wood', wood*.8, 8)
        for x in (-.14, .14): m.log((x, y, 0), (x*.85, y, .07), .019, .019, 'Wood', wood*.7, 7)
    bowl, jar, jug = [(.035, 0), (.060, .020), (.082, .052), (.088, .066)], [(.042, 0), (.066, .035), (.078, .080), (.064, .125), (.050, .145), (.060, .165)], [(.036, 0), (.054, .040), (.058, .085), (.040, .130), (.030, .160), (.038, .188)]
    for k, (x, y, shape) in enumerate(((-.07, -.62, bowl), (.08, -.46, jar), (-.08, -.31, jug), (.07, -.15, bowl), (-.06, .03, jar), (.08, .19, jug), (-.07, .35, bowl), (.07, .50, bowl), (-.06, .63, jar))):
        g = r.uniform(.92, 1.04); vessel(m, (x, y, .12), [(a*g, b*g) for a, b in shape], .008, WET+(DRY-WET)*(k % 4)/3, .0008, 18, 15)
    m.blocks.append(((-.19, -.75, 0), (.19, .75, .13))); m.write('PotBoard')


def bench():
    m = K.Mesh(); pale = np.array((.36, .31, .235))
    for k, x in enumerate((-1.02, 0, 1.02)):
        for j, z in enumerate((.085, .245)): m.lump((x+.02*(j-k % 2), .01*(k-1), z), (.40-.05*j, .40, .185), 'Stone', BASALT*(1.1+.15*((k+j) % 3)), 20+k*3+j, square=.34, rough=.07, n=16)
    for side in (-1, 1):                           # two slabs, worn hollow where men have sat
        x0, x1 = (-1.30, -.006) if side < 0 else (.006, 1.30); u, v = np.linspace(x0, x1, 40), np.linspace(-.215, .215, 14); X, Y = np.meshgrid(u, v)
        n = K.noise(np.stack([X*7+50, Y*7+9], -1), 6); fine = K.noise(np.stack([X*42+80, Y*42+30], -1), 7)
        Z = .450-.014*np.exp(-((abs(X)-.65)/.36)**2)*np.exp(-(Y/.20)**2)+.006*(n-.5)-.012*(np.abs(Y)/.215)**10-.012*np.clip((np.abs(X)-1.24)/.06, 0, 1)**2
        col = pale*(.80+.22*n+.20*fine)[..., None]; m.grid(np.stack([X, Y, Z], -1), 'Stone', col, (0, 0, 1)); mid = ((x0+x1)/2, 0, .39)
        for e in (0, -1):
            m.grid(np.stack([np.stack([X[e], Y[e], np.full(40, .335)], -1), np.stack([X[e], Y[e], Z[e]], -1)]), 'Stone', col[e]*.80, (0, -1 if e == 0 else 1, 0))
            m.grid(np.stack([np.stack([X[:, e], Y[:, e], np.full(14, .335)], -1), np.stack([X[:, e], Y[:, e], Z[:, e]], -1)]), 'Stone', col[:, e]*.80, (-1 if e == 0 else 1, 0, 0))
        m.box((mid[0], 0, .335), (x1-x0, .43, .002), 'Stone', pale*.5)
    m.blocks.append(((-1.30, -.215, 0), (1.30, .215, .45))); m.write('ElderBench')


def build():
    wheel(); pots(); bench()


if __name__ == '__main__':
    build(); kit = json.loads((K.OUT/'kit.json').read_text()) | K.KIT; (K.OUT/'kit.json').write_text(json.dumps(kit)); print('CHECK', {n: k['triangles'] for n, k in K.KIT.items()})
