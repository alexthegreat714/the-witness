"""What No Questions Asked needs: the smugglers' flat-bottomed boat, rags for the oars, a shuttered lamp and the buyer's money box.

Run by capernaum_kit.py, or alone to add its pieces to kit.json; then run_shore.py capernaum_install.py.
"""
import json, math
import numpy as np
import capernaum_kit as K
WOOD, TAR = np.array(K.WOOD), np.array(K.WOOD)*(.50, .46, .44)
SEATS = (-1.65, .35, 1.90)


def boat():
    """6.6 m long and flat below, tarred, low in the water and with no mast. The lake's surface is at 0. The ends keep the family boat's line, so the same water fits it."""
    m, r = K.Mesh(), np.random.default_rng(8)
    full = lambda s: .8*(1.15*(1-np.abs(s)**2.6)**.72+.03)
    def side_at(s, t, side, grow=0.):
        s = np.asarray(s, float)
        return np.stack(np.broadcast_arrays(3.28*s*(.93+.07*t), side*(full(s)*(.70+.22*t)+grow), -.20+.62*t+(.10+.16*t)*np.abs(s)**3.2), -1)
    s = np.linspace(-1, 1, 41)[None]
    for side in (-1, 1):
        for i in range(4):
            t = np.linspace(i/4, (i+1.04)/4, 3)[:, None]; c = TAR*r.uniform(.75, 1.35)
            m.grid(side_at(s, t, side, .016*(1-(t*4-i))), 'Wood', c, (0, side, -.15), size=1); m.grid(side_at(s, t, side, -.026), 'Wood', c*.8, (0, -side, .4))
        m.cord(side_at(s[0], 1., side), .034, 'Wood', WOOD*.75, 8)
        for k in np.linspace(-.8, .8, 9): m.cord(side_at(k, np.linspace(0, .97, 5), side, -.045), .024, 'Wood', TAR*1.2, 6)
        for x in (-1.18, -.12): q = side_at(x/3.28, 1., side); m.log(q, q+(0, 0, .14), .018, .016, 'Wood', WOOD, 6)
    # The flat bottom, inside and out, with the planks running along it and cleats across.
    u, v = np.meshgrid(np.linspace(-1, 1, 41), np.linspace(-1, 1, 7)); p = side_at(u, 0., 1); p[..., 1] *= v
    for k in (-1, 1): m.grid(p+(0, 0, k*.010), 'Wood', TAR*(.9 if k > 0 else .7), (0, 0, k))
    for y in (-.42, -.21, 0, .21, .42): m.box((0, y, -.165), (4.1, .195, .022), 'Wood', WOOD*r.uniform(.45, .75))
    for x in (-2.2, -.7, 1.1, 2.4): m.box((x, 0, -.145), (.09, 1.05*float(full(x/3.28)), .03), 'Wood', WOOD*.5)
    for x in SEATS: m.box((x, 0, .245), (.26, 1.72*float(full(x/3.28)), .036), 'Wood', WOOD*r.uniform(.7, .95))
    for e in (-1, 1): m.log((e*3.22, 0, .20), (e*3.40, 0, .74), .055, .040, 'Wood', TAR, 8)
    m.cord([(2.55+.17*math.cos(a), .17*math.sin(a), -.10+a*.006) for a in np.linspace(0, 19, 60)], .015); m.write('FlatBoat')


def sweep():
    """One long oar for a man with both hands on it. It bears on the boat at 0, the blade out along x."""
    m = K.Mesh(); m.log((-1.60, 0, 0), (2.5, 0, 0), .023, .023, 'Wood', WOOD*1.3, 9, 6); m.box((2.86, 0, 0), (.80, .15, .02), 'Wood', WOOD*1.25); m.write('Sweep')


def rag():
    """Wrapped where the oar bears on the boat, along x."""
    m, a = K.Mesh(), np.linspace(0, 2*math.pi*7, 110)
    m.cord(np.stack([-.17+a/(14*math.pi)*.34, .043*np.cos(a), .043*np.sin(a)], -1), .024, 'Cloth', np.array(K.LINEN)*.42, 6)
    m.cord([(.02, .05, -.03), (.03, .075, -.10), (.02, .07, -.17)], .013, 'Cloth', np.array(K.LINEN)*.36, 5); m.write('OarRag')


def lamp():
    """A bronze lantern with three sides shut. The light comes out along x."""
    m = K.Mesh(); h, w = .24, .085; bronze = np.array((.20, .13, .06))
    a = np.linspace(.62, 2*math.pi-.62, 26); z = np.array([.03, h])
    for k in (-1, 1): m.grid(np.stack([np.stack([(w+k*.002)*np.cos(a), (w+k*.002)*np.sin(a), np.full(26, q)], -1) for q in z]), 'Clay', bronze*(1 if k > 0 else 1.6), ('from' if k > 0 else 'to', (0, 0, .13)))
    m.lathe((0, 0, 0), [(0, 0), (.098, 0), (.100, .02), (.088, .034), (0, .036)], 'Clay', bronze*.9, 24); m.lathe((0, 0, 0), [(.100, h), (.098, h+.014), (.05, h+.06), (.018, h+.075), (0, h+.076)], 'Clay', bronze*1.1, 24)
    ring = np.linspace(0, 2*math.pi, 17); m.cord(np.stack([0*ring, .045*np.cos(ring), h+.115+.045*np.sin(ring)], -1), .006, 'Clay', bronze, 6)
    m.lathe((0, 0, 0), [(0, .036), (.030, .036), (.036, .055), (.012, .07), (0, .07)], 'Clay', np.array((.42, .22, .12)), 14); m.write('ShutterLamp')


def box():
    """The buyer's box, open, with silver in it."""
    m, r = K.Mesh(), np.random.default_rng(3); L, W, H, c = .30, .20, .13, WOOD*(.75, .55, .45)
    m.box((0, 0, .010), (L, W, .02), 'Wood', c)
    for e in (-1, 1): m.box((e*(L/2-.008), 0, H/2), (.016, W, H), 'Wood', c*1.05); m.box((0, e*(W/2-.008), H/2), (L, .016, H), 'Wood', c)
    for e in (-1, 1): m.box((e*.10, 0, H/2), (.018, W+.008, H+.004), 'Clay', (.18, .12, .055))
    for back, k in ((0, -1), (.014, 1)):
        m.grid(np.array([[(x, W/2+back, H) for x in (-L/2, L/2)], [(x, W/2+back+.07, H+W*.93) for x in (-L/2, L/2)]]), 'Wood', c*1.05, (0, k, -k*.3))
    for _ in range(46):
        x, y, z, t = r.uniform(-.12, .12), r.uniform(-.07, .07), r.uniform(.045, .075), r.uniform(-.5, .5)
        m.log((x, y, z), (x+.004*t, y+.002, z+.0035), .0095, .0095, 'Clay', np.array((.55, .54, .50))*r.uniform(.7, 1.15), 9)
    m.box((0, 0, .035), (L-.04, W-.04, .025), 'Clay', (.30, .29, .27)); m.write('MoneyBox')


def build():
    boat(); sweep(); rag(); lamp(); box()


if __name__ == '__main__':
    build(); kit = json.loads((K.OUT/'kit.json').read_text()) | K.KIT; (K.OUT/'kit.json').write_text(json.dumps(kit)); print('CHECK', {n: k['triangles'] for n, k in K.KIT.items()})
