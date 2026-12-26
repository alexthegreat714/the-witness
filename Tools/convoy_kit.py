"""What Death and Taxes needs: the tax carts and their wheels, the chest of debt records, an armful of scrolls, the rag round Eleazar's arm, and the two landmarks on the Tiberias road, the big rock and the white stone.

Run by capernaum_kit.py, or alone to add its pieces to kit.json; then run_shore.py capernaum_install.py.
"""
import json, math
import numpy as np
import capernaum_kit as K
from records_kit import roll

WOOD, BASALT = np.array(K.WOOD), np.array((.085, .080, .074))


def cart():
    """Forward is +X and the axle is at 0, .55 up. The mule stands between the shafts, its middle 2.15 ahead."""
    m, r = K.Mesh(), np.random.default_rng(41)
    for k in range(7): m.box((0, -.60+k*.2, .78), (2.3, .19, .05), 'Wood', WOOD*r.uniform(.7, 1.15), rough=.004)
    for y in (-.69, .69):
        for z in (.90, 1.10): m.box((0, y, z), (2.3, .035, .17), 'Wood', WOOD*r.uniform(.8, 1.1), rough=.004)
        for x in (-1.08, -.36, .36, 1.08): m.box((x, y*1.03, .98), (.06, .05, .50), 'Wood', WOOD*.7)
        m.log((1.05, y*.62, .74), (2.80, y*.52, .84), .040, .032, 'Wood', WOOD*.9, 9, 4, .01)
    for x in (-1.13, 1.13): m.box((x, 0, .97), (.035, 1.38, .32), 'Wood', WOOD*r.uniform(.8, 1.1), rough=.004)
    m.log((0, -.92, .55), (0, .92, .55), .05, .05, 'Wood', WOOD*.7, 10)
    for y in (-.45, .45): m.box((0, y, .67), (.30, .10, .20), 'Wood', WOOD*.6)
    m.cord([(2.38, .37*math.cos(a), .83+.44*math.sin(a)) for a in np.linspace(0, math.pi, 19)], .022, 'Reed', np.array(K.ROPE)*.6, 7)                    # the band over the mule's back
    m.blocks.append(((-1.15, -.72, 0), (1.15, .72, 1.15))); m.write('TaxCart')
    m = K.Mesh(); a = np.linspace(0, 2*math.pi, 41)                    # the wheel turns about y
    m.cord(np.stack([.50*np.cos(a), 0*a, .50*np.sin(a)], -1), .050, 'Wood', WOOD*.75, 9); m.cord(np.stack([.545*np.cos(a), 0*a, .545*np.sin(a)], -1), .018, 'Clay', (.055, .045, .038), 7)
    m.log((0, -.10, 0), (0, .10, 0), .095, .095, 'Wood', WOOD*.6, 12)
    for k in range(8): t = k*math.pi/4; m.log((.07*math.cos(t), 0, .07*math.sin(t)), (.48*math.cos(t), 0, .48*math.sin(t)), .030, .024, 'Wood', WOOD*r.uniform(.8, 1.05), 7)
    m.write('CartWheel')


def chest(name, broken):
    """Long along Y, opening toward +X."""
    m, r = K.Mesh(), np.random.default_rng(7); L, W, H = .52, .27, .42; dark, iron = WOOD*.55, (.045, .040, .036)
    m.box((0, 0, .03), (W*2, L*2, .05), 'Wood', dark)
    for x in (-W, W): m.box((x, 0, H/2+.02), (.035, L*2, H), 'Wood', dark*r.uniform(.85, 1.15), rough=.003)
    for y in (-L, L): m.box((0, y, H/2+.02), (W*2, .035, H), 'Wood', dark*r.uniform(.85, 1.15), rough=.003)
    for y in (-.36, .36):
        for x in (-W-.02, W+.02): m.box((x, y, H/2+.02), (.010, .055, H+.01), 'Clay', iron)
    if broken:
        # The lid torn off its hinge and thrown back, and the scrolls heaped inside and over the edge.
        m.box((-W-.20, .06, .24), (.035, L*2, .52), 'Wood', dark*1.1, yaw=7, pitch=34, rough=.004); m.box((W+.16, -.30, .03), (.05, .34, .03), 'Wood', dark*1.3, yaw=38)
        for k in range(46):
            q = r.uniform(.020, .030); z = .10+.30*(k/46)+r.uniform(-.01, .03); y = r.uniform(-L+.16, L-.16); x = r.uniform(-W+.06, W-.06); t = r.normal(0, .35); h = r.uniform(.13, .17)
            roll(m, (x-h*math.sin(t), y-h*math.cos(t), z+r.uniform(-.02, .02)), (x+h*math.sin(t), y+h*math.cos(t), z+r.uniform(-.02, .05)), q, 200+k)
        for k in range(11): t = r.uniform(0, math.pi); x, y = W+r.uniform(.12, .75), r.uniform(-.6, .6); roll(m, (x-.14*math.cos(t), y-.14*math.sin(t), .028), (x+.14*math.cos(t), y+.14*math.sin(t), .028), .026, 300+k)
    else:
        w = np.linspace(-1, 1, 15); y = np.linspace(-L-.02, L+.02, 9); a, b = np.meshgrid(w, y); z = H+.03+.13*np.sqrt(np.clip(1-a*a, 0, 1))
        m.grid(np.stack([a*(W+.03), b, z], -1), 'Wood', dark*1.1, ('from', (0, 0, .2)))
        for e in (-L-.02, L+.02): m.lump((0, e, H+.05), (W*1.9, .03, .16), 'Wood', dark, 3, square=.5, rough=.01)
        for e in (-.36, .36): m.cord([((W+.035)*math.cos(t), e, H+.03+.138*math.sin(t)) for t in np.linspace(0, math.pi, 15)], .014, 'Clay', iron, 5)
        m.box((W+.045, 0, H-.03), (.03, .10, .13), 'Clay', (.10, .075, .035))
    m.blocks.append(((-W-.03, -L-.03, 0), (W+.03, L+.03, H+.1))); m.write(name)


def armful():
    """Held in front of the eye, long across Y."""
    m, r = K.Mesh(), np.random.default_rng(19)
    for k in range(13):
        row = (0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 3)[k]; n = (5, 4, 3, 1)[row]; i = k-(0, 5, 9, 12)[row]
        x, z, q, t = (i-(n-1)/2)*.058, row*.047, r.uniform(.022, .028), r.normal(0, .09); h = r.uniform(.15, .19); s = r.uniform(-.03, .03)
        roll(m, (x-h*math.sin(t), s-h, z+r.uniform(-.006, .006)), (x+h*math.sin(t), s+h, z+r.uniform(-.006, .006)), q, 400+k)
    m.write('ScrollArmful')


def rag():
    """Wound round a left forearm that hangs down, soaked through on the outside."""
    m, r = K.Mesh(), np.random.default_rng(3); a, v = np.meshgrid(np.linspace(-math.pi, math.pi, 49), np.linspace(-1, 1, 40))
    rad = .054+.006*np.sin(v*19+a)+.003*np.sin(a*5+v*7)-.007*v; wet = np.clip(1.25-np.hypot(a/1.5, (v+.05)/.62)+.35*K.noise(np.stack([a*2+9, v*4+9], -1), 4), 0, 1)[..., None]
    m.grid(np.stack([rad*np.cos(a), rad*np.sin(a), .115*v], -1), 'Cloth', np.array(K.LINEN)*.62*(1-wet)+np.array((.115, .010, .008))*wet, ('from', (0, 0, 0)))
    m.cord([(.058, .02, -.03), (.082, .05, -.07), (.075, .04, -.14)], .008, 'Cloth', (.10, .02, .015), 5); m.write('ArmRag')


def landmarks():
    m = K.Mesh(); r = np.random.default_rng(23)                        # the white stone at the bend: limewashed, with a cap of small stones
    m.lump((0, 0, .52), (.74, .56, 1.42), 'Lime', (.80, .78, .72), 5, 12, square=.42, rough=.07, n=26); m.lump((.42, .24, .06), (.46, .38, .34), 'Lime', (.62, .60, .55), 8, 40, square=.6, rough=.1, n=14); m.lump((-.40, -.20, .02), (.40, .42, .26), 'Stone', BASALT*1.2, 9, 0, square=.6, rough=.1, n=14)
    for k in range(4): m.lump((r.uniform(-.14, .14), r.uniform(-.1, .1), 1.25+.05*k), (.17, .14, .09), 'Stone', BASALT*r.uniform(.8, 1.4), 30+k, r.uniform(0, 180), square=.6, n=9)
    m.blocks.append(((-.36, -.27, 0), (.36, .27, 1.2))); m.write('WhiteStone')
    m = K.Mesh()                                                       # the big rock: basalt, split down the middle, higher on the side that looks over the road (+X)
    for at, size, seed, yaw, tilt in (((.55, .1, 1.0), (4.3, 3.3, 4.2), 2, 12, 6), ((-1.9, .9, .55), (3.0, 2.5, 2.7), 3, 60, -4), ((.7, -2.2, .4), (2.6, 2.1, 2.3), 4, -20, 3), ((2.3, 1.6, .05), (1.9, 1.7, 1.5), 6, 35, 0), ((-2.7, -1.2, .1), (1.6, 1.5, 1.2), 7, 0, 0)):
        m.lump(at, size, 'Stone', BASALT*(.80+.09*(seed % 4)), seed, yaw, square=.50, rough=.13, n=40, tilt=tilt)
    for k in range(26): t, d = r.uniform(0, 6.28), r.uniform(2.6, 4.6); s = r.uniform(.18, .62); m.lump((d*math.cos(t), d*math.sin(t), -.05), (s, s*r.uniform(.6, 1), s*.6), 'Stone', BASALT*r.uniform(.8, 1.3), 50+k, r.uniform(0, 180), square=.6, n=10)
    m.blocks += [((-1.35, -1.35, -1), (2.45, 1.55, 2.7)), ((-3.1, -.2, -1), (-1.2, 1.9, 1.6)), ((-.4, -3.1, -1), (1.8, -1.35, 1.35)), ((1.6, .9, -1), (3.0, 2.3, .7)), ((-3.3, -1.8, -1), (-2.0, -.6, .6))]; m.write('BigRock')


def build():
    cart(); chest('RecordChest', False); chest('ChestBroken', True); armful(); rag(); landmarks()


if __name__ == '__main__':
    build(); kit = json.loads((K.OUT/'kit.json').read_text()) | K.KIT; (K.OUT/'kit.json').write_text(json.dumps(kit)); print('CHECK', {n: k['triangles'] for n, k in K.KIT.items()})
