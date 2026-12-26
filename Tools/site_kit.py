"""The hoist at the synagogue's building site, the block that falls, the stones men carry, and the board Hanan goes home on.

Adds its pieces to kit.json. Called by capernaum_kit.py.
"""
import json, math
import numpy as np
import capernaum_kit as K

WOOD, PALE, BASALT, ROPE = np.array(K.WOOD), np.array((.30, .255, .20)), np.array([1.03, 1, .95])*.088, np.array(K.ROPE)*.8
HEAD = (1.15, 0, 4.75)                             # where the rope leaves the hoist


def hoist():
    """Two legs and a back stay, leaning out over +X, with a windlass between the legs and the rope up to the head."""
    m = K.Mesh()
    for s in (-1, 1): m.log((-.25, s*1.05, 0), (HEAD[0]+.02, s*.09, HEAD[2]+.32), .085, .065, 'Wood', PALE*.8, 10, 8, .025, 3+s)
    m.log((-2.9, 0, 0), (HEAD[0]-.05, 0, HEAD[2]+.18), .07, .05, 'Wood', PALE*.7, 9, 8, .03, 8)
    for z, k in ((1.55, .63), (3.1, .34)): m.log((-.25+z*.28, -k-.18, z), (-.25+z*.28, k+.18, z), .045, .04, 'Wood', WOOD, 8, 4, .01)
    m.log((.02, -.98, .98), (.02, .98, .98), .085, .085, 'Wood', WOOD*1.1, 12, 5, .004)
    for s in (-1, 1):
        for a in (.4, .4+math.pi/2): m.log((.02-.42*math.cos(a), s*.72, .98-.42*math.sin(a)), (.02+.42*math.cos(a), s*.72, .98+.42*math.sin(a)), .024, .02, 'Wood', PALE*.7, 7, 3, .004)
    for k in range(11): m.cord([(.02+.10*math.cos(a), -.24+k*.045, .98+.10*math.sin(a)) for a in np.linspace(0, 2*math.pi, 11)], .021, 'Reed', ROPE, 6)
    m.cord([(.02+.10, .05, 1.0), (.5, .03, 2.6), (HEAD[0]-.13, 0, HEAD[2]+.04)], .021, 'Reed', ROPE, 6)
    m.log((HEAD[0], -.055, HEAD[2]+.02), (HEAD[0], .055, HEAD[2]+.02), .125, .125, 'Wood', WOOD*.8, 18, 3, 0)                # the wheel the rope runs over
    for k in range(6): m.cord([(HEAD[0]-.05+.12*math.cos(a), .14*math.sin(a), HEAD[2]+.14+k*.03) for a in np.linspace(0, 2*math.pi, 11)], .017, 'Reed', ROPE*.9, 5)
    for s in (-1, 1): m.blocks.append(((-.4, s*1.05-.12, 0), (.3, s*1.05+.12, 1.9)))
    m.blocks.append(((-3., -.12, 0), (-2.2, .12, 1.4))); m.write('Hoist')


def stones():
    m = K.Mesh(); m.lump((0, 0, -.72), (.98, .56, .50), 'Stone', BASALT, 21, square=.10, rough=.020, n=30)           # hangs from the knot at 0
    for x in (-.24, .24): m.cord([(x, .30, -.95), (x, .30, -.50), (x*.8, .20, -.44), (0, 0, -.04), (x*.8, -.20, -.44), (x, -.30, -.50), (x, -.30, -.95), (x, 0, -.985), (x, .30, -.95)], .021, 'Reed', ROPE, 6)
    m.lump((0, 0, -.02), (.10, .10, .13), 'Reed', ROPE*.8, 5, square=.9); m.write('HoistBlock')
    m = K.Mesh(); m.lump((0, 0, 0), (.62, .37, .31), 'Stone', BASALT*1.05, 33, square=.16, rough=.03, n=26); m.write('CarryStone')


def board():
    """A scaffold board with two bars under it, long along X, head at +X, and a cloak to lie on."""
    m, r = K.Mesh(), np.random.default_rng(5)
    for k in range(3): m.box((0, -.2+k*.2, 0), (2.05, .19, .042), 'Wood', PALE*r.uniform(.65, .95), rough=.004)
    for x in (-.80, .80): m.log((x, -.47, -.045), (x, .47, -.045), .032, .03, 'Wood', WOOD, 8, 4, .006)
    m.lump((0, 0, .035), (1.75, .52, .045), 'Cloth', (.30, .24, .19), 9, square=.45, rough=.05, n=22); m.lump((.76, 0, .085), (.26, .38, .11), 'Cloth', (.36, .28, .20), 10, square=.7, rough=.08, n=16); m.write('SiteBoard')
    m = K.Mesh()                                   # tied round a broken shin: long along X
    for a in np.linspace(0, 2*math.pi, 5)[:-1]: m.box((0, .063*math.cos(a), .063*math.sin(a)), (.40, .032, .012), 'Wood', PALE*.95, roll=math.degrees(a)+90)
    for x in np.linspace(-.15, .15, 5): m.cord([(x+.004*math.sin(3*a), .072*math.cos(a), .072*math.sin(a)) for a in np.linspace(0, 2*math.pi, 13)], .011, 'Cloth', np.array(K.LINEN)*.7, 5)
    m.write('Splint')


def build(): hoist(); stones(); board()


if __name__ == '__main__':
    K.KIT.update(json.loads((K.OUT/'kit.json').read_text())); build()
    (K.OUT/'kit.json').write_text(json.dumps(K.KIT)); print('CHECK pieces', len(K.KIT))
