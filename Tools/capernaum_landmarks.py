"""Pieces for the edges of Capernaum and the roads round the lake: wayside markers, tombs, the Roman post, the bath and the centurion's court."""
import math
import numpy as np
from PIL import Image, ImageDraw, ImageFont
import capernaum_kit as K

LIME, RED = np.array((.40, .355, .285)), np.array((.26, .050, .032))
BASALT = np.array((1.05, 1, .93))


def boundary(name, words):
    """A squared stone with the town's name cut in it, after the ones found round Gezer."""
    m, r = K.Mesh(), np.random.default_rng(len(name)*13)
    m.lump((0, -.04, .40), (.66, .40, 1.22), 'Stone', BASALT*.125, 4, square=.13, rough=.035, n=40)
    im = Image.new('L', (232, 380)); d = ImageDraw.Draw(im); font = ImageFont.truetype('C:/Windows/Fonts/arial.ttf', 84, layout_engine=ImageFont.Layout.BASIC)
    for k, w in enumerate(words): d.text((116, 70+k*92), w[::-1], font=font, fill=255, anchor='mm')
    cut = np.asarray(im.resize((116, 190), Image.LANCZOS))[::-1]/255.
    x, z = np.meshgrid(np.linspace(-.29, .29, 116), np.linspace(.03, .97, 190)); q = np.stack([x, z], -1)*1.+20
    n = K.noise(q*7, 3)*.6+K.noise(q*30, 4)*.4; edge = np.minimum(.29-abs(x), np.minimum(z-.03, .97-z)); back = K.smooth(.05, 0, edge)
    m.grid(np.stack([x, .165+.010*n-.05*back-.013*cut, z], -1), 'Stone', BASALT*(.105+.07*n)[..., None]*(1-.68*cut)[..., None], (0, 1, 0), np.stack([x, z], -1))
    for k in range(9): a = r.uniform(0, 6.28); m.lump((.42*math.cos(a), .32*math.sin(a), .03), (.2, .16, .14), 'Stone', BASALT*r.uniform(.07, .13), k, r.uniform(0, 180))
    m.blocks.append(((-.33, -.24, -.2), (.33, .17, 1.0))); m.write(name)


def wayside():
    r = np.random.default_rng(81)
    for name, words in (('Capernaum', ('תחם', 'כפר', 'נחום')), ('Chorazin', ('תחם', 'כורזין')), ('Magdala', ('תחם', 'מגדלא')), ('Bethsaida', ('תחם', 'בית', 'צידא'))): boundary('Boundary'+name, words)
    m = K.Mesh()                                   # a heap of stones at a fork
    for k in range(120):
        z = 1.75*(1-math.sqrt(1-k/120)); R = 1.15*(1-z/1.95)**.8; a = k*2.39996; s = r.uniform(.26, .46)*(1-.3*z/1.75)
        b = R*(1 if k % 4 else r.uniform(.2, .8)); m.lump((b*math.cos(a), b*math.sin(a), z+.05), (s*1.15, s, s*.72), 'Stone', BASALT*r.uniform(.055, .13), k, r.uniform(0, 180), .6, .12, 12, tilt=r.uniform(-14, 14))
    m.blocks.append(((-.85, -.85, 0), (.85, .85, 1.0))); m.blocks.append(((-.4, -.4, 0), (.4, .4, 1.7))); m.write('Cairn')
    for v in range(2):                             # a grave under stones, whitewashed before the feast
        m = K.Mesh()
        for k in range(78):
            u, w = r.uniform(-1, 1), r.uniform(-.42, .42); top = .52*(1-(w/.5)**2)*(1-(u/1.18)**4); s = r.uniform(.17, .32); white = r.random() < .9
            m.lump((u, w, top*.82), (s*1.2, s, s*.75), 'Lime' if white else 'Stone', LIME*r.uniform(1.15, 1.6) if white else BASALT*.09, k+v*90, r.uniform(0, 180), .55, .1, 10)
        if v: m.lump((-1.12, 0, .35), (.22, .52, .95), 'Lime', LIME*1.45, 9, square=.3, n=18)
        m.blocks.append(((-1.1, -.45, 0), (1.1, .45, .55))); m.write(f'Grave{v}')
    m = K.Mesh()                                   # a tomb cut in the rock, its door stone rolled across
    w, v = np.meshgrid(np.linspace(0, 2*math.pi, 90), np.linspace(-.25, math.pi/2, 40)); f = lambda a, e: np.sign(a)*abs(a)**e
    p = np.stack([3.1*f(np.cos(v), .5)*f(np.cos(w), .7), 2.3*f(np.cos(v), .5)*f(np.sin(w), .5)-1.0, 2.7*f(np.sin(v), .75)], -1); n = K.noise(p*1.1+30, 6)*.6+K.noise(p*3.7+30, 7)*.4
    p = p*(.86+.28*n)[..., None]; front = p[..., 1] > .82; p[..., 1] = np.where(front, .82+(p[..., 1]-.82)*.12, p[..., 1])
    m.grid(p, 'Stone', np.array((.24, .205, .155))*(.6+.75*n)[..., None], ('from', (0, -1, .3)))
    x, z = np.meshgrid(np.linspace(-1.35, 1.35, 90), np.linspace(-.1, 2.05, 74)); q = np.stack([x, z], -1)+20; n = K.noise(q*2.2, 8)*.6+K.noise(q*11, 9)*.4
    e = np.minimum(1.35-abs(x), 2.05-z); hole = (abs(x-.3) < .36) & (z < 1.0); peel = K.smooth(.60, .70, n)[..., None]
    m.grid(np.stack([x, 1.02+.03*n-.25*K.smooth(.12, 0, e)-.55*hole, z], -1), 'Lime', np.where(hole[..., None], .006, (LIME*1.5*(.8+.3*n[..., None])*(1-peel)+np.array((.22, .185, .14))*peel)), (0, 1, 0), np.stack([x, z], -1))
    m.log((-.30, 1.09, .60), (-.30, 1.33, .60), .63, .61, 'Lime', LIME*1.25, 40, 2)
    m.lump((-.2, 1.3, -.02), (2.5, .5, .22), 'Stone', (.17, .145, .11), 5, square=.3)
    m.blocks.append(((-2.6, -2.9, 0), (2.6, 1.05, 2.0))); m.blocks.append(((-.93, 1.0, 0), (.33, 1.34, 1.2))); m.write('Tomb')
    for v in range(2):                             # the great rocks off the shore road
        m = K.Mesh(); w, t = np.meshgrid(np.linspace(0, 2*math.pi, 110), np.linspace(-.4, math.pi/2, 56)); s = np.array(((2.6, 1.9, 2.7), (1.7, 2.1, 1.7))[v])
        q = np.stack([f(np.cos(t), .7)*f(np.cos(w), .75), f(np.cos(t), .7)*f(np.sin(w), .75), f(np.sin(t), .8)], -1)
        n = K.noise(q*1.3+50+v*9, 11)*.55+K.noise(q*3.1+50, 12)*.3+K.noise(q*9+50, 13)*.15; crack = K.smooth(.035, 0, abs(K.noise(q*2.1+70+v*5, 14)-.5))
        p = q*s*(.66+.68*n-.06*crack)[..., None]; m.grid(p, 'Stone', BASALT*(.05+.09*n)[..., None]*(1-.55*crack)[..., None]*(1+.5*K.smooth(.55, .7, K.noise(q*4+20, 15)))[..., None], ('from', (0, 0, .2)))
        m.blocks.append(((-s[0]*.72, -s[1]*.72, -.3), (s[0]*.72, s[1]*.72, s[2]*.85))); m.write(f'Crag{v}')
    K.olive('Terebinth', 5, 10.5, .52, 1.9, 300, ((.085, .125, .040), (.125, .165, .055)))


def roman():
    r = np.random.default_rng(91); wood = np.array(K.WOOD)
    m = K.Mesh()                                   # plastered column, its foot painted red
    m.lathe((0, 0, 0), [(.27, 0), (.28, .06), (.24, .10), (.25, .14), (.20, .18), (.198, .85), (.196, .851)], 'Lime', RED, 32, 1, top=9)
    m.lathe((0, 0, 0), [(.196, .851), (.19, 1.6), (.172, 2.22), (.19, 2.25), (.19, 2.28), (.24, 2.36), (.24, 2.39)], 'Lime', LIME*1.25, 32, 1, top=9)
    m.box((0, 0, 2.43), (.54, .54, .09), 'Lime', LIME*1.2); m.blocks.append(((-.2, -.2, 0), (.2, .2, 2.48))); m.write('Column')
    m = K.Mesh()                                   # a metre of tiled lean-to, from the wall out over the columns
    x, y = np.meshgrid(np.linspace(-.5, .5, 61), np.linspace(0, 2.5, 110)); row = np.floor(y/.36); half = x-np.round(x*2)/2
    over = np.sqrt(np.clip(1-(half/.075)**2, 0, 1)); tone = K.noise(np.stack([np.floor(x*2+.5+(over > 0)*7)*3.1+row*7.7+50, row*2.3+over*0+50], -1), 5); fine = K.noise(np.stack([x*14+30, y*14+30], -1), 6)
    z = 3.06-.17*y+.062*over+.028*(1-(y/.36) % 1); m.grid(np.stack([x, y, z], -1), 'Clay', np.array((.33, .125, .060))*(.6+.55*tone+.3*fine)[..., None], (0, 0, 1), np.stack([x, y], -1))
    m.grid(np.stack([x[::27, ::20], y[::27, ::20], 3.0-.17*y[::27, ::20]], -1), 'Wood', wood*.7, (0, 0, -1), np.stack([y[::27, ::20], x[::27, ::20]], -1))
    m.grid(np.array([[(-.5, 2.5, 2.57), (.5, 2.5, 2.57)], [(-.5, 2.5, 2.67), (.5, 2.5, 2.67)]]), 'Clay', (.24, .09, .045), (0, 1, 0))
    for a in (-.25, .25): m.log((a, 0, 2.94), (a, 2.42, 2.53), .045, .045, 'Wood', wood, 8, 3)
    m.box((0, 2.1, 2.52), (1.002, .2, .10), 'Wood', wood*1.1); m.write('Portico')
    m = K.Mesh()                                   # garden bed with a low kerb
    for a, b, s in ((0, -1.2, (4.2, .16, .22)), (0, 1.2, (4.2, .16, .22)), (-2.1, 0, (.16, 2.4, .22)), (2.1, 0, (.16, 2.4, .22))): m.box((a, b, .11), s, 'Lime', LIME*.95)
    x, y = np.meshgrid(np.linspace(-2.05, 2.05, 80), np.linspace(-1.15, 1.15, 50)); n = K.noise(np.stack([x*4+20, y*4+20], -1), 3); m.grid(np.stack([x, y, .09+.07*n], -1), 'Earth', K.DUST*(.35+.35*n)[..., None], (0, 0, 1), np.stack([x, y], -1)); m.write('Bed')
    m = K.Mesh()                                   # bath pool: rim, steps and water
    for a, b, s in ((0, -1.2, (3.6, .3, .62)), (0, 1.2, (3.6, .3, .62)), (-1.65, 0, (.3, 2.1, .62)), (1.65, 0, (.3, 2.1, .62)), (0, 1.5, (1.4, .32, .3)), (1.2, 0, (.7, 2.1, .3))): m.box((a, b, s[2]/2), s, 'Lime', LIME*(1.15 if s[2] > .5 else 1.)); m.blocks.append(((a-s[0]/2, b-s[1]/2, 0), (a+s[0]/2, b+s[1]/2, s[2])))
    m.box((0, 0, .02), (3.2, 2.2, .04), 'Lime', LIME*.6)
    x, y = np.meshgrid(np.linspace(-1.5, 1.5, 60), np.linspace(-1.05, 1.05, 44)); m.grid(np.stack([x, y, .47+.004*np.sin(x*9+y*4)+.003*np.sin(y*13-x*5)], -1), 'Water', (.030, .085, .080), (0, 0, 1)); m.write('Pool')
    m = K.Mesh(); w, x = np.meshgrid(np.linspace(0, math.pi, 60), np.linspace(-6.2, 6.2, 130)); q = np.stack([x, w*2.4], -1)+20; n = K.noise(q*1.1, 5)*.6+K.noise(q*6, 6)*.4      # the hot room's vault
    m.grid(np.stack([x, 2.35*np.cos(w)*(1+.01*n), 3.28+2.0*np.sin(w)+.05*n], -1), 'Lime', LIME*(.62+.6*n)[..., None], ('from', (0, 0, 2.)), np.stack([x, w*2.4], -1))
    for e in (-1, 1):
        a = np.linspace(0, math.pi, 60); p = np.stack([np.stack([np.full(60, e*6.2), 2.35*np.cos(a), np.full(60, 3.2)], -1), np.stack([np.full(60, e*6.2), 2.35*np.cos(a), 3.3+2.03*np.sin(a)], -1)]); m.grid(p, 'Lime', LIME*.95, (e, 0, 0), p[..., 1:])
    for x in (-3.4, 0, 3.4): m.lathe((x, 0, 5.2), [(.26, 0), (.28, .22), (.24, .23), (.2, .1), (.001, .08)], 'Clay', K.CLAY, 20, .3)
    m.write('BathVault')
    m = K.Mesh()                                   # the unit's standard
    m.log((0, 0, 0), (0, 0, 3.25), .028, .024, 'Wood', wood*1.2, 10); m.log((-.42, .03, 2.95), (.42, .03, 2.95), .018, .018, 'Wood', wood, 8); m.log((0, 0, 3.25), (0, 0, 3.55), .035, .002, 'Clay', (.30, .22, .07), 8)
    x, z = np.meshgrid(np.linspace(-.38, .38, 40), np.linspace(0, .78, 40)); gold = (z > .70) | (abs(x) > .345)
    m.grid(np.stack([x, .05+.035*np.sin(x*15)*z, 2.93-z], -1), 'Cloth', np.where(gold[..., None], (.40, .27, .06), RED*1.2), (0, 1, 0))
    for k in range(5): a = k*1.2566; m.lump((.16*math.cos(a), .16*math.sin(a), .05), (.24, .2, .2), 'Stone', BASALT*.09, k)
    m.blocks.append(((-.15, -.15, 0), (.15, .15, 2.4))); m.write('Standard')
    m = K.Mesh()                                   # shields and spears on a rail
    for a in (-1.25, 1.25): m.log((a, 0, 0), (a, 0, 1.25), .04, .035, 'Wood', wood, 8)
    m.log((-1.4, 0, 1.2), (1.4, 0, 1.2), .032, .032, 'Wood', wood, 8)
    for k in range(4):
        a = -.98+k*.65; w, t = np.meshgrid(np.linspace(0, 2*math.pi, 40), np.linspace(0, 1, 14)); x, z = .29*t*np.cos(w), .56*t*np.sin(w); band = (abs(x) < .02) | (t > .93)
        for s in (0, 1): m.grid(np.stack([x+a, .20+.09*(1-t*t)-.012*s+z*-.16, z+.60], -1), 'Wood', np.where(band[..., None], (.32, .23, .07), RED if k % 2 else np.array((.30, .20, .06))) if not s else wood*.8, (0, 1 if not s else -1, 0))
        m.lathe((a, .29, .60), [(.075, -.02), (.07, .02), (.04, .05), (.001, .06)], 'Clay', (.13, .12, .11), 14, 1, top=9)
    for k in range(7): a = -1.1+k*.36; m.log((a, -.42, 0), (a+.05, .03, 2.05), .014, .012, 'Wood', wood*1.2, 7); m.log((a+.05, .03, 2.05), (a+.056, .085, 2.30), .022, .001, 'Clay', (.12, .12, .12), 6)
    m.blocks.append(((-1.4, -.4, 0), (1.4, .35, 1.25))); m.write('ArmsRack')
    m = K.Mesh()                                   # lookout
    for x in (-1.2, 1.2):
        for y in (-1.2, 1.2): m.log((x*1.12, y*1.12, -.3), (x, y, 6.1), .11, .08, 'Wood', wood, 10, 5, .012); m.blocks.append(((x*1.06-.14, y*1.06-.14, 0), (x*1.06+.14, y*1.06+.14, 4)))
    for z in (1.6, 3.7):
        for s in (-1, 1): m.log((-1.35, s*1.2, z), (1.35, s*1.2, z), .06, .06, 'Wood', wood, 8); m.log((s*1.2, -1.35, z), (s*1.2, 1.35, z), .06, .06, 'Wood', wood, 8)
    for s in (-1, 1): m.log((-1.28, s*1.26, .2), (1.24, s*1.22, 3.6), .04, .04, 'Wood', wood, 7); m.log((s*1.26, 1.28, .2), (s*1.22, -1.24, 3.6), .04, .04, 'Wood', wood, 7)
    for k in range(12): m.box((0, -1.32+k*.24, 3.80), (2.8, .225, .05), 'Wood', wood*r.uniform(.75, 1.25))
    for z in (4.35, 4.85):
        for s in (-1, 1): m.log((-1.3, s*1.25, z), (1.3, s*1.25, z), .035, .035, 'Wood', wood, 7); m.log((s*1.25, -1.3, z), (s*1.25, 1.3, z), .035, .035, 'Wood', wood, 7)
    x, y = np.meshgrid(np.linspace(-1.8, 1.8, 50), np.linspace(-1.8, 1.8, 50)); n = K.noise(np.stack([x*20+60, y*2+60], -1), 4)
    for s in (0, 1): m.grid(np.stack([x, y, 6.85-.42*np.maximum(abs(x), abs(y))-.03*s+.03*n], -1), 'Reed', np.array(K.REED)*(.45+.6*n)[..., None], (0, 0, -1 if s else 1))
    for s in (-.24, .24): m.log((1.75, s, 0), (1.32, s, 4.6), .03, .03, 'Wood', wood, 7)
    for k in range(14): z = .3+k*.3; m.log((1.75-z*.0935, -.24, z), (1.75-z*.0935, .24, z), .018, .018, 'Wood', wood, 6)
    m.blocks.append(((-1.4, -1.4, 3.74), (1.4, 1.4, 3.83))); m.write('Lookout')


def flags(m, x0, x1, y0, y1, z, seed, size=.55, tone=(.075, .15)):
    """Worn paving stones with dirt between them."""
    r = np.random.default_rng(seed); x, y = np.meshgrid(np.linspace(x0, x1, int((x1-x0)/.05)+1), np.linspace(y0, y1, int((y1-y0)/.05)+1))
    gx, gy = np.meshgrid(np.arange(x0+size/2, x1, size), np.arange(y0+size/2, y1, size)); pts = np.stack([gx, gy], -1).reshape(-1, 2)+r.uniform(-size*.2, size*.2, (gx.size, 2))
    gap, i = K.cells(x.ravel(), y.ravel(), pts, False, 1.); gap = gap.reshape(x.shape); i = i.reshape(x.shape); q = np.stack([x, y], -1)+40; n = K.noise(q*6, 3); w = K.smooth(.01, .06, gap)
    edge = np.minimum(np.minimum(x-x0, x1-x), np.minimum(y-y0, y1-y))
    m.grid(np.stack([x, y, z-.03+w*(.03+r.uniform(-.008, .008, len(pts))[i])+.008*n-.03*K.smooth(.04, 0, edge)], -1), 'Stone', (np.array((1.08, 1, .9))*(r.uniform(*tone, len(pts))[i]*(.75+.5*n))[..., None])*w[..., None]+K.DUST*.7*(1-w)[..., None], (0, 0, 1), np.stack([x, y], -1))


def harbor_town():
    r = np.random.default_rng(101); wood = np.array(K.WOOD)
    for v in range(2):                             # two metres of quay: faced with cut blocks, paved on top, the sea on +Y
        m = K.Mesh(); flags(m, -1, 1, 0, 7.45, 0, 11+v, .62)
        for z in range(9):
            row = np.cumsum(np.r_[-1, .5 if z % 2 else 1.0, 1.0])
            for a, b in zip(row, np.r_[row[1:], 1]):
                if b > a+.05: m.lump(((a+b)/2, 7.72+z*.015, -.19-z*.40), (b-a-.012, .62, .39), 'Stone', BASALT*r.uniform(.06, .125)*(.55 if z > 2 else 1), int(z*7+a*3+v*50), 0, .1, .025, 22)
        m.box((0, 3.7, -1.9), (2, 7.4, 3.7), 'Stone', BASALT*.05); m.blocks.append(((-1, 0, -3.7), (1, 8, .0)))
        if v:                                      # a mooring stone with a hole through it, and steps for the boats
            m.lump((-.5, 7.35, .22), (.34, .42, .62), 'Stone', BASALT*.12, 9, square=.3, n=18); m.log((-.5, 7.12, .28), (-.5, 7.58, .28), .07, .07, 'Stone', (.008, .008, .008), 14, 2)
            for k in range(4): m.lump((.35, 8.16, -.30-k*.27), (1.1-k*.0, .55+k*.5, .26), 'Stone', BASALT*r.uniform(.07, .11), 70+k, square=.12, rough=.03, n=18)
        m.write(f'Quay{v}')
    m = K.Mesh(); flags(m, -2.5, 2.5, -2.5, 2.5, 0, 31, .7); m.blocks.append(((-2.5, -2.5, -.3), (2.5, 2.5, -.005))); m.write('Paving')
    m = K.Mesh()                                   # a shop's roof and front, three metres wide, open on +Y
    x, y = np.meshgrid(np.linspace(-1.5, 1.5, 34), np.linspace(-1.9, 1.75, 40)); q = np.stack([x, y], -1)+30; n = K.noise(q*1.3, 4)*.6+K.noise(q*8, 5)*.4
    m.grid(np.stack([x, y, 3.17+.05*n], -1), 'Mud', np.array((.30, .225, .145))*(.7+.5*n)[..., None], (0, 0, 1), np.stack([x, y], -1)); m.grid(np.stack([x, y, 0*x+3.03], -1), 'Reed', np.array(K.REED)*(.5+.5*K.noise(np.stack([y*26+90, x+40], -1), 6))[..., None], (0, 0, -1), np.stack([y, x], -1))
    for a in np.arange(-1.35, 1.4, .45): m.log((a, -1.8, 2.96), (a, 2.0, 2.94), .055, .05, 'Wood', wood*r.uniform(.6, 1.1), 8, 3)
    m.box((0, 1.74, 3.12), (3.0, .05, .18), 'Mud', K.DUST*.9); m.log((-1.5, 1.6, 2.83), (1.5, 1.6, 2.83), .09, .085, 'Wood', wood, 10, 5, .01)
    for a in (-1.38, 1.38): m.log((a, 1.6, 0), (a, 1.6, 2.8), .08, .07, 'Wood', wood, 10, 5, .01)
    m.box((-.45, 1.45, .40), (1.75, .42, .80), 'Mud', np.array(K.SKIN['m'])*.95); m.box((-.45, 1.47, .84), (1.9, .58, .07), 'Stone', BASALT*.13); m.blocks.append(((-1.4, 1.18, 0), (.5, 1.76, .87)))
    x, y = np.meshgrid(np.linspace(-1.5, 1.5, 24), np.linspace(-1.8, 1.7, 26)); n = K.noise(np.stack([x*2+20, y*2+20], -1), 7); m.grid(np.stack([x, y, .02+.02*n], -1), 'Earth', K.DUST*(.7+.4*n)[..., None], (0, 0, 1), np.stack([x, y], -1)); m.blocks.append(((-1.5, -1.8, -.3), (1.5, 1.75, .02))); m.write('ShopFront')
    m = K.Mesh()                                   # a shop shelf stacked with jars
    for z in (.75, 1.3, 1.85):
        m.box((0, 0, z), (2.3, .34, .04), 'Wood', wood*1.1)
        for k in range(9): a = -1.0+k*.25; s = r.uniform(.7, 1.1); m.lathe((a, 0, z+.02), [(.05*s, 0), (.095*s, .10*s), (.085*s, .2*s), (.045*s, .25*s), (.055*s, .29*s), (.04*s, .28*s), (.001, .1*s)], 'Clay', np.array(K.CLAY)*r.uniform(.6, 1.2), 14, .3)
    for a in (-1.1, 1.1): m.box((a, 0, .95), (.05, .32, 1.9), 'Wood', wood)
    m.blocks.append(((-1.15, -.17, 0), (1.15, .17, 1.9))); m.write('JarShelf')
    for v in range(2):                             # salting vat: plastered, brine or fish and salt in it
        m = K.Mesh()
        for a, b, s in ((0, -1.05, (3.0, .3, .62)), (0, 1.05, (3.0, .3, .62)), (-1.35, 0, (.3, 1.8, .62)), (1.35, 0, (.3, 1.8, .62))): m.lump((a, b, .29), (s[0]+.06, s[1]+.05, .66), 'Lime', LIME*r.uniform(.72, .95), int(a*7+b*5)+v, square=.12, rough=.03, n=26); m.blocks.append(((a-s[0]/2, b-s[1]/2, 0), (a+s[0]/2, b+s[1]/2, .62)))
        x, y = np.meshgrid(np.linspace(-1.25, 1.25, 50), np.linspace(-.95, .95, 40)); n = K.noise(np.stack([x*5+20, y*5+20], -1), 5)
        if v: m.grid(np.stack([x, y, .42+.06*n], -1), 'Lime', np.array((.52, .50, .46))*(.8+.35*n)[..., None], (0, 0, 1)); [K.fish(m, (r.uniform(-1.05, 1.05), r.uniform(-.75, .75), .49), r.uniform(0, 360), r.uniform(.2, .3)) for _ in range(34)]
        else: m.grid(np.stack([x, y, .43+.003*np.sin(x*8+y*5)], -1), 'Water', (.050, .065, .045), (0, 0, 1))
        m.write(f'Vat{v}')
    m = K.Mesh()                                   # a heap of salt with a shovel in it
    w, t = np.meshgrid(np.linspace(0, 2*math.pi, 60), np.linspace(0, 1, 26)); n = K.noise(np.stack([np.cos(w)*t*4+9, np.sin(w)*t*4+9], -1), 6); m.grid(np.stack([1.15*t*np.cos(w)*(1+.1*n), 1.0*t*np.sin(w)*(1+.1*n), .82*(1-t**1.25)+.05*n*(1-t)-.02], -1), 'Lime', np.array((.60, .58, .53))*(.8+.3*n)[..., None], (0, 0, 1))
    m.log((.3, .2, .45), (.95, .5, 1.45), .02, .018, 'Wood', wood*1.2, 8); m.blocks.append(((-.8, -.7, 0), (.8, .7, .5))); m.write('SaltHeap')
    m = K.Mesh()                                   # ritual bath, seven steps down into the ground
    n0, run, drop = 7, .42, .25; y0 = -.8
    for k in range(n0): m.box((0, y0-(k+.5)*run, -(k+1)*drop-.30), (3.2, run+.004, .6), 'Lime', LIME*(1.05-.05*k)); m.blocks.append(((-1.6, y0-(k+1)*run, -(k+1)*drop-.6), (1.6, y0-k*run, -(k+1)*drop)))
    floor = -n0*drop; m.box((0, -4.4, floor-.05), (3.2, 1.3, .1), 'Lime', LIME*.7); m.blocks.append(((-1.6, -5.0, floor-.3), (1.6, y0-n0*run, floor)))
    for a, b, s in ((-1.68, -2.9, (.16, 4.4)), (1.68, -2.9, (.16, 4.4)), (0, -5.06, (3.5, .16))): m.box((a, b, floor/2+.03), (*s, -floor+.10), 'Lime', LIME*.95)
    m.box((.0, -2.0, -.55), (.14, 2.4, 1.1), 'Lime', LIME*1.1)
    x, y = np.meshgrid(np.linspace(-1.6, 1.6, 50), np.linspace(-5.0, -1.2, 60)); m.grid(np.stack([x, y, -.72+.003*np.sin(x*7+y*9)], -1), 'Water', (.022, .070, .072), (0, 0, 1)); m.write('RitualBath')
    m = K.Mesh(); x, y = np.meshgrid(np.linspace(-2.1, 2.1, 281), np.linspace(-4.1, 4.1, 547)); cx, cy = np.floor(x/.03), np.floor(y/.03)      # mosaic: a border, a meander and a rosette
    e = np.minimum(2.1-abs(x), 4.1-abs(y)); R, A = np.hypot(x, y), np.arctan2(y, x); red, black, white = np.array((.24, .055, .035)), np.array((.045, .042, .040)), np.array((.42, .38, .30)); c = np.broadcast_to(white, (*x.shape, 3)).copy()
    c[(e > .10) & (e < .17)] = black; s = np.where(2.1-abs(x) < 4.1-abs(y), y, x) % .48; c[(e > .24) & (e < .52) & ((abs(s-.06) < .03) | (abs(e-.27) < .03) & (s < .36) | (abs(s-.33) < .03) & (e < .44) | (abs(e-.42) < .03) & (s > .15) & (s < .36))] = red; c[(e > .58) & (e < .64)] = black
    c[(R < .95) & (R > .86)] = black; c[(R < .80) & (R < .30+.48*abs(np.cos(3*A)))] = red; c[R < .2] = white; c[R < .10] = black
    c *= (.82+.36*K.noise(np.stack([cx*1.7+80, cy*1.7+80], -1), 8))[..., None]; m.grid(np.stack([x, y, .045+0*x], -1), 'Lime', c, (0, 0, 1), np.stack([x, y], -1)); m.write('Mosaic')
    m = K.Mesh()                                   # the carved stone: short legs, a rosette on top, the lamp of seven branches on its face
    m.lump((0, 0, .34), (.60, .50, .34), 'Stone', (.30, .265, .205), 3, square=.09, rough=.015, n=30); [m.box((a, b, .09), (.10, .10, .20), 'Stone', (.26, .23, .18)) for a in (-.22, .22) for b in (-.17, .17)]
    x, z = np.meshgrid(np.linspace(-.25, .25, 150), np.linspace(.20, .49, 90)); lamp = (abs(x) < .010) & (z > .245)
    for R0 in (.055, .105, .155): lamp |= (abs(np.hypot(x, z-.42)-R0) < .009) & (z < .42)
    lamp |= (abs(z-.425) < .008) & (abs(x) < .17); lamp |= (abs(x)+abs(z-.235)*1.2 < .05) & (z > .215); post = (abs(abs(x)-.215) < .014); up = ndi(lamp | post)
    m.grid(np.stack([x, .245+.016*up, z], -1), 'Stone', np.array((.32, .28, .215))*(.62+.55*up)[..., None], (0, 1, 0)); x, y = np.meshgrid(np.linspace(-.26, .26, 100), np.linspace(-.21, .21, 90)); R, A = np.hypot(x, y), np.arctan2(y, x); up = ndi((R < .06+.10*abs(np.cos(3*A))) & (R > .03) | (abs(R-.18) < .009))
    m.grid(np.stack([x, y, .505+.012*up], -1), 'Stone', np.array((.32, .28, .215))*(.62+.55*up)[..., None], (0, 0, 1)); m.blocks.append(((-.3, -.25, 0), (.3, .25, .52))); m.write('CarvedStone')
    m = K.Mesh()                                   # painted wall panel, a metre wide
    x, z = np.meshgrid(np.linspace(-.5, .5, 60), np.linspace(1.3, 2.7, 80)); n = K.noise(np.stack([x*5+20, z*5+20], -1), 9); c = np.where(((abs(x) < .42) & (z > 1.45) & (z < 2.5))[..., None], RED*.95, np.array((.42, .29, .08))); c = np.where((((abs(abs(x)-.42) < .014) & (z > 1.44) & (z < 2.51)) | (abs(x) < .43) & ((abs(z-1.45) < .014) | (abs(z-2.5) < .014)))[..., None], (.45, .42, .36), c)
    m.grid(np.stack([x, 0*x, z], -1), 'Lime', np.where((n > .74)[..., None], np.array(K.SKIN['l']), c*(.8+.35*n)[..., None]), (0, 1, 0)); m.write('Fresco')
    m = K.Mesh()                                   # a floor of the old watchtower, with the hole for its ladder
    for k in range(27):
        y = -2.97+k*.23; wide = (-3.1, 1.9) if y < -1.6 else (-3.1, 3.1); m.box(((wide[0]+wide[1])/2, y, .0), (wide[1]-wide[0], .22, .07), 'Wood', wood*r.uniform(.7, 1.2))
    for a in (-2.4, -.8, .8, 1.95): m.log((a, -3.2, -.14), (a, 3.2, -.14), .10, .09, 'Wood', wood, 9, 4)
    for s in (-.24, .24): m.log((2.5+s, -1.7, -3.9), (2.5+s, -2.9, .6), .035, .03, 'Wood', wood, 7)
    for k in range(13): t = (k+.5)/14; m.log((2.24, -1.7-1.2*t, -3.9+4.5*t), (2.76, -1.7-1.2*t, -3.9+4.5*t), .02, .02, 'Wood', wood, 6)
    m.blocks.append(((-3.1, -3.1, -.1), (1.9, 3.1, .035))); m.blocks.append(((1.9, -1.6, -.1), (3.1, 3.1, .035))); m.write('TowerFloor')


def ndi(a):
    from scipy.ndimage import gaussian_filter
    return np.clip(gaussian_filter(a.astype(float), .9), 0, 1)


def dressed(m, at, along, out, long, high, seed, tone=(.44, .40, .315), hole=None):
    """A face of squared limestone: half-metre courses with fine joints. at is its lower left corner."""
    r = np.random.default_rng(seed); along, out = np.array(along, float), np.array(out, float); u, v = np.meshgrid(np.linspace(0, long, int(long/.06)+1), np.linspace(0, high, int(high/.06)+1))
    row = np.floor(v/.5+1e-6); s = u+row*.53; e = np.minimum(np.minimum(s % 1.06, 1.06-s % 1.06), np.minimum(v % .5, .5-v % .5)); j = K.smooth(.05, .0, e); n = K.noise(np.stack([u*2.2+seed, v*2.2+seed], -1), seed)
    shade = .80+.22*r.random((64, 64))[row.astype(int) % 64, np.floor(s/1.06).astype(int) % 64]
    m.grid(np.array(at)+u[..., None]*along+v[..., None]*(0, 0, 1)-(.018*j+.006*n)[..., None]*out, 'Lime', np.array(tone)*(shade*(.78+.35*n)*(1-.45*j))[..., None], out, np.stack([u, v], -1), None if hole is None else ~hole((u[:-1, :-1]+u[1:, 1:])/2, (v[:-1, :-1]+v[1:, 1:])/2))


def villages():
    r = np.random.default_rng(211); wood = np.array(K.WOOD); straw = np.array((.42, .30, .11))
    for v in range(2):                             # three metres of the old city wall: field boulders as big as a man, half robbed away
        m = K.Mesh(); top = (2.7, 1.5)[v]
        for side in (-1, 1):
            z = 0.
            while z < top:
                tall = r.uniform(.62, .95); x = -1.55
                while x < 1.4:
                    w = r.uniform(.7, 1.35)
                    if z+tall*.5 < top*(.75+.4*r.random()): m.lump((x+w/2, side*.72, z+tall/2-.08), (w+.05, 1.05, tall+.06), 'Stone', BASALT*r.uniform(.07, .16), int(r.integers(1e6)), r.uniform(-3, 3), .22, .07, 20)
                    x += w
                z += tall
        for k in range(26): q = r.uniform(.12, .34); m.lump((r.uniform(-1.4, 1.4), r.uniform(-.5, .5), r.uniform(top*.35, top*.72)), (q*1.3, q, q*.8), 'Stone', BASALT*r.uniform(.08, .18), int(r.integers(1e6)), r.uniform(0, 180), .4, .08, 9)
        for k in range(16): q = r.uniform(.15, .5); m.lump((r.uniform(-1.6, 1.6), r.choice([-1, 1])*r.uniform(1.4, 2.3), q*.22), (q*1.3, q, q*.8), 'Stone', BASALT*r.uniform(.08, .17), int(r.integers(1e6)), r.uniform(0, 180), .4, .08, 10)
        m.blocks.append(((-1.5, -1.2, -.4), (1.5, 1.2, top*.85))); m.write(f'OldWall{v}')
    m = K.Mesh()                                   # a round stone threshing floor with the straw still on it
    w, t = np.meshgrid(np.linspace(0, 2*math.pi, 230), np.linspace(0, 1, 90)); R = 5.0*t; x, y = R*np.cos(w), R*np.sin(w); g = r.uniform(-5.2, 5.2, (260, 2)); gap, i = K.cells(x.ravel(), y.ravel(), g, False, 1.); gap = gap.reshape(x.shape); i = i.reshape(x.shape)
    n, chaff = K.noise(np.stack([x*2+20, y*2+20], -1), 4), K.smooth(.45, .62, K.noise(np.stack([x*.9+30, y*.9+30], -1), 6)+.12*np.sin(R*3)); edge = K.smooth(.03, .10, gap)
    m.grid(np.stack([x, y, .05+.025*edge+.012*n+.02*chaff], -1), 'Stone', (np.array((1.05, 1, .92))*(r.uniform(.12, .22, 260)[i]*(.7+.5*n))[..., None]*edge[..., None]+K.DUST*.7*(1-edge[..., None]))*(1-chaff[..., None])+straw*(.7+.6*n)[..., None]*chaff[..., None], (0, 0, 1), np.stack([x, y], -1))
    for k in range(38): a = k/38*2*math.pi; q = r.uniform(.6, .95); m.lump((5.15*math.cos(a), 5.15*math.sin(a), .12), (q*.5, q, r.uniform(.34, .55)), 'Stone', BASALT*r.uniform(.09, .19), 400+k, math.degrees(a), .3, .06, 14)
    m.blocks.append(((-4.6, -4.6, -.3), (4.6, 4.6, .06))); m.write('ThreshingFloor')
    m = K.Mesh()                                   # winnowed straw with the fork left in it
    w, t = np.meshgrid(np.linspace(0, 2*math.pi, 70), np.linspace(0, 1, 30)); n = K.noise(np.stack([np.cos(w)*t*5+9, np.sin(w)*t*5+9], -1), 6); m.grid(np.stack([1.5*t*np.cos(w)*(1+.12*n), 1.25*t*np.sin(w)*(1+.12*n), 1.0*(1-t**1.4)+.10*n*(1-t)-.02], -1), 'Reed', straw*(.65+.75*n)[..., None], (0, 0, 1), np.stack([w*3, t*2], -1))
    m.log((.35, .2, .55), (1.1, .7, 1.75), .022, .02, 'Wood', wood*1.2, 8); [m.log((.35, .2, .55), (.12+s*.12, .05-s*.10, .18), .014, .009, 'Wood', wood*1.2, 6) for s in (-1, 0, 1)]
    m.blocks.append(((-1., -.8, 0), (1., .8, .6))); m.write('StrawHeap')
    m = K.Mesh()                                   # threshing sledge: boards turned up in front, stone teeth below
    for a in (-.36, -.12, .12, .36): m.box((0, a, .10), (1.5, .225, .05), 'Wood', wood*r.uniform(.8, 1.2)); m.log((.74, a, .10), (1.12, a, .34), .05, .035, 'Wood', wood, 7)
    for a in (-.5, .45): m.box((a, 0, .15), (.09, 1., .06), 'Wood', wood*.8)
    m.log((1.1, 0, .32), (2.5, .1, .06), .018, .018, 'Reed', (.25, .19, .10), 6, 4, .03); m.write('Sledge')
    m = K.Mesh()                                   # basalt being squared: finished blocks, one split along its wedge holes, chips
    for k, (a, b, z, s, t) in enumerate(((-1.1, 0, .28, (1.0, .6, .56), 4), (-1.0, .05, .83, (.9, .56, .52), -5), (.15, .1, .28, (1.05, .62, .56), -3), (1.5, -.2, .36, (1.3, .9, .72), 12))): m.lump((a, b, z), s, 'Stone', BASALT*r.uniform(.10, .16), 60+k, t, .07 if k < 3 else .25, .02 if k < 3 else .06, 24)
    for k in range(6): m.box((1.02+k*.19, -.3+k*.035, .73), (.07, .05, .02), 'Stone', (.012, .012, .012))
    for k in range(30): q = r.uniform(.04, .15); m.lump((r.uniform(-1.8, 2.3), r.uniform(-1.1, 1.), q*.25), (q*1.4, q, q*.6), 'Stone', BASALT*r.uniform(.12, .22), int(r.integers(1e6)), r.uniform(0, 180), .3, .1, 7)
    m.log((.2, .7, .02), (.9, .85, .02), .02, .02, 'Wood', wood*1.2, 7); m.box((.92, .86, .06), (.12, .22, .10), 'Stone', (.05, .05, .055))
    m.blocks += [((-1.6, -.3, 0), (-.5, .35, 1.08)), ((-.4, -.25, 0), (.7, .42, .56)), ((.85, -.65, 0), (2.15, .3, .7))]; m.write('CutBlocks')
    m = K.Mesh()                                   # an old winepress cut in the rock: treading floor, channel, and the vat below it
    x, y = np.meshgrid(np.linspace(-3.2, 3.2, 130), np.linspace(-4.0, 3.6, 150)); n = K.noise(np.stack([x*1.4+20, y*1.4+20], -1), 8); q = lambda x0, x1, y0, y1: K.smooth(0, .12, np.minimum(np.minimum(x-x0, x1-x), np.minimum(y-y0, y1-y)))
    tread, vat, run = q(-1.9, 1.9, -.6, 3.0), q(-.9, .9, -3.2, -1.3), q(-.16, .16, -1.6, -.2); rim = np.clip(np.minimum(np.minimum(x+3.2, 3.2-x), np.minimum(y+4., 3.6-y)), 0, .8)/.8
    z = (.62+.16*n)*rim**.6-.12-.34*tread; z = np.where(run > 0, np.minimum(z, .62-.44*run), z)-vat*1.25; wet = K.smooth(.4, .7, K.noise(np.stack([x*2+50, y*2+50], -1), 3))
    m.grid(np.stack([x, y, z], -1), 'Stone', np.array((.24, .22, .185))*(.6+.6*n)[..., None]*(1-.55*vat)[..., None]*(1-.25*tread*wet)[..., None], (0, 0, 1), np.stack([x, y], -1)); m.box((0, -2.25, -.62), (1.75, 1.85, .01), 'Water', (.03, .035, .025))
    for k in range(22): a = r.uniform(0, 6.28); s = r.uniform(.2, .7); m.lump((3.1*math.cos(a), 3.7*math.sin(a)-.2, s*.2), (s*1.3, s, s*.7), 'Stone', BASALT*r.uniform(.10, .19), int(r.integers(1e6)), r.uniform(0, 180), .4, .08, 11)
    m.blocks += [((-2.9, -.5, -.3), (2.9, 3.3, .22)), ((-2.9, -3.6, -.3), (-.95, -.5, .5)), ((.95, -3.6, -.3), (2.9, -.5, .5)), ((-.95, -3.6, -1.), (.95, -.5, -.4))]; m.write('Winepress')
    for v in range(2):                             # a vine grown as a low bush on a forked prop, two metres of row
        m = K.Mesh(); r2 = np.random.default_rng(300+v); green = np.array((.075, .125, .026))
        for a in (-.55, .5):
            m.log((a, 0, -.05), (a+r2.uniform(-.1, .1), r2.uniform(-.06, .06), .62), .055, .035, 'Wood', (.075, .055, .036), 7, 4, .03); arms = []
            for k in range(7): t = r2.uniform(0, 6.28); e = np.array((a+math.cos(t)*r2.uniform(.4, .75), math.sin(t)*r2.uniform(.3, .55), r2.uniform(.55, 1.15))); m.log((a, 0, .55), e, .014, .006, 'Wood', (.10, .075, .04), 5, 3, .03); arms.append(e)
            for e in arms:
                for k in range(26):
                    c = np.array((a, 0, .58))+(e-(a, 0, .58))*r2.uniform(.25, 1.1)+r2.normal(0, .09, 3); s = r2.uniform(.055, .10); d = r2.normal(size=3); d /= np.linalg.norm(d); f = np.cross(d, (0, 0, 1.)); f /= np.linalg.norm(f)+1e-9; g = np.cross(f, d)
                    u, w = np.meshgrid((-1, 0, 1), (-1, 1)); m.grid(c+u[..., None]*f*s+w[..., None]*g*s+(abs(u)[..., None]*d*s*.35), 'Leaf', np.broadcast_to(green*r2.uniform(.6, 1.7)*(1.25, 1, .8) if r2.random() < .25 else green*r2.uniform(.6, 1.6), (2, 3, 3)), (0, 0, 1))
        m.write(f'Vine{v}')
    # The temple for the emperor's family: twenty metres by six and a half, on a step-up base, its porch at +X
    m = K.Mesh(); pale = (.44, .40, .315); H, B = 5.0, 1.1; L, W = 10., 3.3
    for at, along, out, long in (((-L, -W, 0), (1, 0, 0), (0, -1, 0), 2*L), ((L, W, 0), (-1, 0, 0), (0, 1, 0), 2*L), ((-L, W, 0), (0, -1, 0), (-1, 0, 0), 2*W), ((L, -W, 0), (0, 1, 0), (1, 0, 0), 2*W)): dressed(m, (*at[:2], -.8), along, out, long, B+.8, int(long*7+at[1]))
    flags(m, -L, L, -W, W, B, 77, .8, (.30, .42)); m.blocks.append(((-L, -W, -.8), (L, W, B)))
    for k in range(5): m.box((L+.17+k*.34, 0, (B-.22*(k+1))/2-.3), (.345, 5.2, B-.22*(k+1)+.6), 'Lime', np.array(pale)*r.uniform(.8, 1.)); m.blocks.append(((L+k*.34, -2.6, -.6), (L+(k+1)*.34, 2.6, B-.22*(k+1))))
    c0, c1, w = -9.3, 3.6, 2.7; gate = lambda u, v: (abs(u-w) < .85) & (v < 3.4)
    for s in (0., .45):                            # the room inside: outer and inner faces of its walls
        o = -1 if s else 1; a0, a1, q = c0+s, c1-s, w-s
        dressed(m, (a0, -q, B), (1, 0, 0), (0, -o, 0), a1-a0, H, 5+int(s*9)); dressed(m, (a1, q, B), (-1, 0, 0), (0, o, 0), a1-a0, H, 6+int(s*9)); dressed(m, (a0, q, B), (0, -1, 0), (-o, 0, 0), 2*q, H, 7+int(s*9)); dressed(m, (a1, -q, B), (0, 1, 0), (o, 0, 0), 2*q, H, 8+int(s*9), hole=lambda u, v, q=q: (abs(u-q) < .85) & (v < 3.4))
    for a in (-.93, .93): m.box((c1-.22, a, B+1.7), (.56, .20, 3.4), 'Lime', np.array(pale)*1.05)
    m.box((c1-.22, 0, B+3.55), (.60, 2.3, .34), 'Lime', np.array(pale)*1.05)
    m.blocks += [((c0, -w, B), (c1, -w+.45, B+H)), ((c0, w-.45, B), (c1, w, B+H)), ((c0, -w, B), (c0+.45, w, B+H)), ((c1-.45, -w, B), (c1, -.85, B+H)), ((c1-.45, .85, B), (c1, w, B+H)), ((c1-.45, -.85, B+3.4), (c1, .85, B+H))]
    for a, b in ((9.35, -2.6), (9.35, -.87), (9.35, .87), (9.35, 2.6), (6.4, -2.6), (6.4, 2.6)):
        m.lathe((a, b, B), [(.46, 0), (.46, .12), (.40, .17), (.42, .24), (.36, .30), (.355, 1.6), (.31, H-.55), (.34, H-.5), (.33, H-.44), (.44, H-.20), (.46, H-.16)], 'Lime', np.array(pale)*r.uniform(.92, 1.08), 26, .05); m.box((a, b, B+H-.08), (.98, .98, .16), 'Lime', np.array(pale)*1.05); m.blocks.append(((a-.36, b-.36, B), (a+.36, b+.36, B+H)))
        for k in range(18): t = k/18*2*math.pi; m.log((a+.352*math.cos(t), b+.352*math.sin(t), B+.32), (a+.31*math.cos(t), b+.31*math.sin(t), B+H-.58), .017, .015, 'Lime', np.array(pale)*1.12, 5, 2)
    z = B+H
    for b in (-2.75, 2.75): m.box((0, b, z+.28), (2*L-.3, .75, .56), 'Lime', np.array(pale)); m.box((0, b+math.copysign(.18, b), z+.64), (2*L+.1, .75, .16), 'Lime', np.array(pale)*1.08)
    for a in (-L+.45, L-.55): m.box((a, 0, z+.28), (.7, 6.2, .56), 'Lime', np.array(pale)); m.box((a+math.copysign(.15, a), 0, z+.64), (.75, 6.7, .16), 'Lime', np.array(pale)*1.08)
    for a, o in ((L-.45, 1), (-L+.45, -1)):        # gables
        u, v = np.meshgrid(np.linspace(-1, 1, 61), np.linspace(0, 1, 14)); m.grid(np.stack([0*u+a, u*3.3, z+.72+v*1.45*(1-abs(u))], -1), 'Lime', np.array(pale)*(.85+.2*K.noise(np.stack([u*6+9, v*4+9], -1), 3))[..., None], (o, 0, 0))
    def tiles(s, a0, a1):
        u, v = np.meshgrid(np.linspace(a0, a1, int((a1-a0)/.045)), np.linspace(0, 1, 60)); ridge = abs(np.sin(u*math.pi/.36)); lap = (v*11) % 1
        m.grid(np.stack([u, s*(3.6*(1-v)), z+.70+1.60*v+.06*ridge**.5+.03*(1-lap)], -1), 'Clay', np.array(K.CLAY)*((.55+.55*ridge)*(.75+.4*K.noise(np.stack([u*3+40, v*9+9], -1), 5))*(1-.35*(lap > .9)))[..., None], (0, s, 1.5), np.stack([u, v*4], -1))
    for s in (-1, 1):                              # tiles on the roof but for one bay the roofers have still to lay
        tiles(s, -L-.25, 4.2); tiles(s, 7.0, L+.25)
        for a in (4.6, 5.3, 6.0, 6.7): m.log((a, s*3.5, z+.68), (a, 0, z+2.2), .07, .06, 'Wood', wood*1.2, 8)
    m.log((3.8, 0, z+2.2), (7.4, 0, z+2.2), .09, .09, 'Wood', wood*1.1, 8); m.box((c0+1.5, 0, B+.55), (1.3, 1.5, 1.1), 'Lime', np.array(pale)*1.1); m.box((c0+1.5, 0, B+1.14), (1.5, 1.7, .10), 'Lime', np.array(pale)*1.2); m.blocks.append(((c0+.8, -.8, B), (c0+2.2, .8, B+1.2)))
    m.write('Temple'); tiles(-1, 4.2, 7.0); tiles(1, 4.2, 7.0); m.write('TempleWhole')
    m = K.Mesh()                                   # incense altar, waist high, a wreath carved on it
    m.box((0, 0, .08), (.72, .72, .16), 'Stone', BASALT*.14); m.box((0, 0, .55), (.50, .50, .80), 'Stone', BASALT*.13); m.box((0, 0, 1.0), (.68, .68, .12), 'Stone', BASALT*.15); m.lathe((0, 0, 1.05), [(.2, 0), (.24, .07), (.18, .06), (.001, .03)], 'Stone', BASALT*.08, 20, .05)
    for o in (-1, 1): m.lathe((0, 0, 0), [(.001, 0), (.001, .001)], 'Stone', BASALT*.1, 6, 0); [m.lump((.17*math.cos(t), o*.255, .56+.17*math.sin(t)), (.07, .03, .05), 'Stone', BASALT*.2, int(t*50), 0, .5, .05, 8) for t in np.linspace(0, 2*math.pi, 15)[:-1]]
    m.blocks.append(((-.34, -.34, 0), (.34, .34, 1.1))); m.write('Altar')


def city():
    """Tiberias: the cardo and its columns, the gate with its round towers, the dyers' vats, the racecourse and the hot springs."""
    r = np.random.default_rng(307); wood = np.array(K.WOOD); pale = np.array((.44, .40, .315))
    m = K.Mesh()                                   # the cardo: basalt slabs laid on the diagonal, a kerb on each side
    x, y = np.meshgrid(np.linspace(-3.1, 3.1, 156), np.linspace(-1.3, 1.3, 66)); c45 = math.sqrt(.5); u, v = (x+y)*c45, (x-y)*c45
    row = np.floor(v/.62); q = u+row*.43; e = np.minimum(np.minimum(q % .95, .95-q % .95), np.minimum(v % .62, .62-v % .62)); j = K.smooth(.045, .008, e); i = (np.floor(q/.95)*7+row*13).astype(int) % 97; tone = r.uniform(.085, .15, 97)[i]; n = K.noise(np.stack([x*5+30, y*5+30], -1), 4)
    m.grid(np.stack([x, y, .06+r.uniform(-.006, .006, 97)[i]+.006*n-.03*j-.0009*x*x*3], -1), 'Stone', np.array((1.05, 1, .93))*(tone*(.75+.45*n)*(1-j))[..., None]+K.DUST*.55*j[..., None], (0, 0, 1), np.stack([x, y], -1))
    for s in (-1, 1):
        for k in range(2): m.lump((s*3.28, -.65+k*1.3, .02), (.36, 1.30, .36), 'Stone', BASALT*r.uniform(.09, .14), int(k*3+s+9), square=.12, rough=.02, n=14)
    m.box((0, 0, -.25), (6.2, 2.6, .5), 'Stone', BASALT*.06); m.blocks.append(((-3.4, -1.3, -.5), (3.4, 1.3, .055))); m.write('Cardo')
    m = K.Mesh()                                   # one bay of the colonnade, three metres of it, the street on +Y
    for k in range(3): m.lump((-1+k, 1.35, -.10), (.995, .62, .62), 'Lime', pale*r.uniform(.72, .9), 20+k, square=.10, rough=.015, n=16)
    flags(m, -1.5, 1.5, -1.6, 1.05, .20, 61, .6, (.20, .30)); m.box((0, -.3, -.12), (3., 2.6, .6), 'Stone', BASALT*.08)
    m.lathe((0, 1.35, .20), [(.40, 0), (.40, .10), (.35, .15), (.37, .22), (.31, .28), (.305, 1.4), (.265, 3.35), (.30, 3.40), (.29, 3.45), (.38, 3.64)], 'Lime', pale*1.02, 24, .05); m.box((0, 1.35, 3.89), (.86, .86, .11), 'Lime', pale*1.08)
    m.box((0, 1.35, 4.12), (3.004, .52, .36), 'Lime', pale); m.box((0, 1.42, 4.35), (3.004, .74, .12), 'Lime', pale*1.1)
    u, v = np.meshgrid(np.linspace(-1.502, 1.502, 90), np.linspace(0, 1, 46)); ridge = abs(np.sin(u*math.pi/.3)); lap = (v*9) % 1
    m.grid(np.stack([u, 1.85-3.45*v, 4.42+.85*v+.05*ridge**.5+.025*(1-lap)], -1), 'Clay', np.array(K.CLAY)*((.55+.55*ridge)*(.75+.4*K.noise(np.stack([u*3+40, v*9+9], -1), 5))*(1-.35*(lap > .9)))[..., None], (0, .3, 1), np.stack([u, v*3], -1))
    for a in (-1.1, -.35, .4, 1.15): m.log((a, 1.5, 4.36), (a, -1.6, 5.13), .06, .055, 'Wood', wood*r.uniform(.8, 1.1), 7)
    m.blocks += [((-1.5, -1.6, -.4), (1.5, 1.66, .20)), ((-.33, 1.02, .2), (.33, 1.68, 4.))]; m.write('Colonnade')
    m = K.Mesh(); R, H = 3.6, 8.6                  # a round gate tower of squared basalt with pale bands
    a, z = np.meshgrid(np.linspace(0, 2*math.pi, 420), np.linspace(-1.2, H, 180)); row = np.floor((z+1.2)/.55); q = a*R+row*.61; e = np.minimum(np.minimum(q % 1.13, 1.13-q % 1.13), np.minimum((z+1.2) % .55, .55-(z+1.2) % .55)); j = K.smooth(.055, .0, e); i = (np.floor(q/1.13)*5+row*11).astype(int) % 89
    n = K.noise(np.stack([a*8+20, z*2+20], -1), 6); band = np.isin(row, (4, 9, 14))[..., None]; o = np.stack([np.cos(a), np.sin(a), 0*a], -1); t = r.uniform(.8, 1.2, 89)[i]*(.72+.5*n)*(1-.5*j); batter = R+.35*np.clip(-z/1.2+.4, 0, 1.2)
    m.grid(np.stack([0*a, 0*a, z], -1)+o*(batter-.03*j+.02*n)[..., None], 'Stone', np.where(band, pale*.85, BASALT*.115)*t[..., None], o, np.stack([a*R, z], -1))
    m.lathe((0, 0, H-.1), [(R, 0), (R+.28, .12), (R+.28, .34), (R-.45, .36), (R-.45, .02), (.001, .02)], 'Lime', pale, 64)
    for k in range(14): t = k/14*2*math.pi; m.box(((R-.05)*math.cos(t), (R-.05)*math.sin(t), H+.72), (.5, .92, .95), 'Stone', BASALT*r.uniform(.10, .15), math.degrees(t), rough=.02)
    for t in (.6, 2.5, 4.0, 5.6): m.box(((R+.0)*math.cos(t), (R+.0)*math.sin(t), 5.2), (.16, .16, .95), 'Stone', (.006, .006, .006), math.degrees(t))
    for t in range(0, 90, 30): c, s = R*math.cos(math.radians(t)), R*math.sin(math.radians(t)); w = R*.72; m.blocks.append(((-w, -w, -1.2), (w, w, H)) if t == 0 else ((-R, -w*.55, -1.2), (R, w*.55, H)) if t == 30 else ((-w*.55, -R, -1.2), (w*.55, R, H)))
    m.write('GateTower')
    m = K.Mesh(); HW, SP, TH, TOP = 2.5, 4.2, 2.0, 8.0      # the arch between them, the road running through along Y
    hole = lambda u, v: (abs(u-3.6) < HW) & ((v < SP) | (np.hypot(u-3.6, v-SP) < HW))
    dressed(m, (-3.6, -TH/2, -.6), (1, 0, 0), (0, -1, 0), 7.2, TOP+.6, 41, hole=lambda u, v: hole(u, v-.6)); dressed(m, (3.6, TH/2, -.6), (-1, 0, 0), (0, 1, 0), 7.2, TOP+.6, 42, hole=lambda u, v: hole(u, v-.6))
    for s in (-1, 1): dressed(m, (s*HW, TH/2 if s < 0 else -TH/2, -.6), (0, s, 0), (-s, 0, 0), TH, SP+.6, 43+s)
    a, y = np.meshgrid(np.linspace(0, math.pi, 70), np.linspace(-TH/2, TH/2, 26)); m.grid(np.stack([HW*np.cos(a), y, SP+HW*np.sin(a)], -1), 'Lime', pale*(.6+.3*K.noise(np.stack([a*5+9, y*4+9], -1), 3))[..., None], np.stack([-np.cos(a), 0*a, -np.sin(a)], -1))
    for s in (-1, 1):
        for k in range(17): t = (k+.5)/17*math.pi; m.box(((HW+.30)*math.cos(t), s*(TH/2+.05), SP+(HW+.30)*math.sin(t)), (.66 if k != 8 else .95, .16, .46), 'Lime', pale*r.uniform(.95, 1.15), 0, math.degrees(t))
        for b in (-HW-.28, HW+.28): m.box((b, s*(TH/2+.06), SP-.08), (.7, .20, .20), 'Lime', pale*1.1)
        for b in (-3.15, 3.15): m.lathe((b, s*(TH/2+.32), 0), [(.36, 0), (.36, .14), (.29, .26), (.28, 1.6), (.24, 5.7), (.36, 6.0)], 'Lime', pale*1.05, 22, .05); m.box((b, s*(TH/2+.30), 6.1), (.80, .72, .20), 'Lime', pale*1.1); m.box((b, s*(TH/2+.30), -.15), (.85, .75, .32), 'Lime', pale*.85)
        m.box((0, s*(TH/2+.20), 6.95), (7.3, .5, .34), 'Lime', pale*1.08)
    m.box((0, 0, TOP+.12), (7.4, TH+.5, .26), 'Lime', pale*1.1)
    m.blocks += [((-3.6, -1.1, -.6), (-HW, 1.1, TOP)), ((HW, -1.1, -.6), (3.6, 1.1, TOP)), ((-HW, -1.1, SP+HW), (HW, 1.1, TOP))]; m.write('GateArch')
    for name, dye in (('DyeVatBlue', (.012, .035, .115)), ('DyeVatRed', (.14, .012, .010)), ('DyeVatPurple', (.050, .010, .060))):
        m = K.Mesh(); dye = np.array(dye)          # a plastered vat, stained down its side, with a stirring pole
        a, z = np.meshgrid(np.linspace(0, 2*math.pi, 90), np.linspace(0, 1, 40)); n = K.noise(np.stack([np.cos(a)*3+20, np.sin(a)*3+20+z*.5], -1), 5); o = np.stack([np.cos(a), np.sin(a), 0*a], -1); run = K.smooth(.42, .60, n)*K.smooth(.05, .75, z)
        m.grid(np.stack([0*a, 0*a, z*.92], -1)+o*(.86+.03*n)[..., None], 'Lime', LIME*(.75+.35*n)[..., None]*(1-run[..., None])+dye*2.2*run[..., None], o, np.stack([a*.9, z], -1))
        m.lathe((0, 0, .90), [(.88, 0), (.89, .05), (.72, .06), (.70, -.12)], 'Lime', LIME*.6+dye, 40); w, t = np.meshgrid(np.linspace(0, 2*math.pi, 50), np.linspace(0, 1, 12)); m.grid(np.stack([.71*t*np.cos(w), .71*t*np.sin(w), .82+.006*np.sin(t*20)], -1), 'Water', dye, (0, 0, 1))
        m.log((.1, .1, .3), (.75, .45, 1.75), .022, .02, 'Wood', wood, 7); g, h = np.meshgrid(np.linspace(0, 2*math.pi, 40), np.linspace(0, 1, 10)); m.grid(np.stack([(1+.9*h)*np.cos(g)*(.75+.25*np.sin(g*3)), (1+.9*h)*np.sin(g), .012+0*g], -1), 'Earth', dye*.7+K.DUST*.42, (0, 0, 1))
        m.blocks.append(((-.75, -.75, 0), (.75, .75, .95))); m.write(name)
    m = K.Mesh()                                   # dyed cloth hung to dry, four metres of it
    for a in (-2.1, 0, 2.1): m.log((a, 0, -.1), (a, 0, 2.25), .045, .035, 'Wood', wood, 8, 4, .02)
    m.log((-2.2, 0, 2.2), (2.2, 0, 2.2), .025, .025, 'Wood', wood*1.1, 7)
    for k, tint in enumerate(((.020, .055, .19), (.22, .020, .014), (.022, .065, .20), (.075, .016, .085))):
        x, v = np.meshgrid(np.linspace(-1.98+k*1.02, -1.08+k*1.02, 36), np.linspace(0, 1, 40)); wave = .05*np.sin(x*17+k)*v+.04*np.sin(x*7+v*3+k)*v; n = K.noise(np.stack([x*4+20, v*4+20], -1), 5+k); long = 1.75+.15*(k % 2)
        for s in (-1, 1): m.grid(np.stack([x, s*(.03+.006)+wave, 2.23-long*v], -1), 'Cloth', np.array(tint)*(.65+.6*n)[..., None], (0, s, 0), np.stack([x, v*2], -1))
    m.blocks.append(((-2.1, -.1, 0), (2.1, .1, 2.2))); m.write('DyedCloth')
    m = K.Mesh()                                   # three metres of the racecourse's stone benches, the track on +Y
    for k in range(5):
        for a in (-1, 0, 1): m.lump((a, .9-k*.72, .19+k*.38-.2), (.995, .76, .40+.38*(k > 0)), 'Lime', pale*r.uniform(.70, .95), int(k*9+a+60), square=.10, rough=.015, n=14)
        m.blocks.append(((-1.5, .9-k*.72-.38, -.8), (1.5, .9-k*.72+.38, .38*(k+1))))
    [m.box((0, .9-k*.72, .19*k-.47), (3, .74, .38*k+.9), 'Stone', BASALT*.08) for k in range(5)]; m.box((0, -2.5, .55), (3., .42, 4.1), 'Stone', BASALT*.12, rough=.03); m.box((0, 1.52, .2), (3., .18, 1.2), 'Lime', pale*.95); m.blocks += [((-1.5, -2.75, -1.5), (1.5, -2.3, 2.6)), ((-1.5, 1.4, -.8), (1.5, 1.62, .8))]; m.write('RaceSeats')
    m = K.Mesh()                                   # the low wall down the middle of the track
    m.box((0, 0, .45), (4., 1.1, 1.1), 'Lime', pale*.92, rough=.015); m.box((0, 0, 1.04), (4., 1.28, .12), 'Lime', pale*1.08); m.blocks.append(((-2, -.6, -.3), (2, .6, 1.1))); m.write('RaceWall')
    m = K.Mesh(); m.lathe((0, 0, -.3), [(1.5, 0), (1.5, 1.45), (1.6, 1.5), (1.6, 1.62), (.001, 1.62)], 'Lime', pale, 40)
    for k in range(3): t = k*2.094; m.lathe((.72*math.cos(t), .72*math.sin(t), 1.32), [(.36, 0), (.36, .12), (.30, .2), (.13, 2.1), (.18, 2.2), (.16, 2.4), (.001, 2.52)], 'Lime', pale*1.12, 20)
    m.blocks.append(((-1.3, -1.3, -.3), (1.3, 1.3, 1.4))); m.write('RacePost')
    m = K.Mesh()                                   # a hot spring's pool, cut in the rock and edged with stone, green with minerals
    x, y = np.meshgrid(np.linspace(-3.6, 3.6, 120), np.linspace(-2.7, 2.7, 90)); n = K.noise(np.stack([x*2+20, y*2+20], -1), 9); m.grid(np.stack([x, y, .28+.004*np.sin(x*5+y*7)], -1), 'Water', np.array((.050, .098, .070))*(.7+.6*n)[..., None], (0, 0, 1))
    for k in range(34):
        t = k/34*2*math.pi; q = r.uniform(.75, 1.15); a, b = 3.75*np.sign(math.cos(t))*abs(math.cos(t))**.55, 2.85*np.sign(math.sin(t))*abs(math.sin(t))**.55
        m.lump((a, b, .16), (q, q*.8, r.uniform(.55, .8)), 'Stone', np.array((.30, .25, .17))*r.uniform(.55, 1.), 600+k, math.degrees(t), .22, .05, 13)
    for k in range(2): m.box((0, 2.35-k*.42, .22-k*.2), (1.7, .44, .3), 'Lime', LIME*.8)
    for k in range(26): t = r.uniform(0, 6.28); q = r.uniform(.12, .4); m.lump((4.4*math.cos(t), 3.5*math.sin(t), q*.2), (q*1.3, q, q*.7), 'Stone', np.array((.42, .30, .15))*r.uniform(.5, 1.), 700+k, 0, .4, .08, 9)
    m.blocks += [((-4.1, -3.2, -.3), (4.1, -2.5, .5)), ((-4.1, 2.6, -.3), (-.9, 3.2, .5)), ((.9, 2.6, -.3), (4.1, 3.2, .5)), ((-4.1, -3.2, -.3), (-3.4, 3.2, .5)), ((3.4, -3.2, -.3), (4.1, 3.2, .5))]; m.write('HotPool')
    m = K.Mesh()                                   # a wall painted with animals, two metres of it: a lion after a gazelle, for the palace
    x, z = np.meshgrid(np.linspace(-1, 1, 260), np.linspace(.9, 2.7, 230)); n = K.noise(np.stack([x*5+20, z*5+20], -1), 9); el = lambda cx, cz, a, b, t=0.: ((x-cx)*math.cos(t)+(z-cz)*math.sin(t))**2/a**2+((z-cz)*math.cos(t)-(x-cx)*math.sin(t))**2/b**2 < 1
    def bar(x0, z0, x1, z1, w): u = np.clip(((x-x0)*(x1-x0)+(z-z0)*(z1-z0))/((x1-x0)**2+(z1-z0)**2), 0, 1); return np.hypot(x-x0-u*(x1-x0), z-z0-u*(z1-z0)) < w*(1-.45*u)
    lion = el(-.48, 1.72, .27, .11, .12) | bar(-.27, 1.72, -.08, 1.45, .045) | bar(-.32, 1.68, -.20, 1.40, .04) | bar(-.70, 1.66, -.86, 1.42, .05) | bar(-.66, 1.66, -.72, 1.38, .045) | bar(-.74, 1.74, -.94, 1.95, .022) | el(-.13, 1.86, .075, .06); mane = el(-.22, 1.84, .13, .13)
    deer = el(.50, 1.80, .20, .085, .15) | bar(.66, 1.86, .76, 2.10, .04) | el(.80, 2.12, .07, .033, -.3) | bar(.64, 1.80, .84, 1.60, .024) | bar(.62, 1.78, .76, 1.54, .022) | bar(.33, 1.76, .18, 1.52, .026) | bar(.36, 1.76, .28, 1.48, .024) | bar(.77, 2.14, .70, 2.32, .014) | bar(.79, 2.14, .75, 2.33, .014)
    c = np.broadcast_to(np.array((.40, .29, .12)), (*x.shape, 3)).copy(); c[z < 1.36+.03*np.sin(x*9)] = (.12, .13, .05); c[mane] = (.12, .045, .015); c[lion & ~mane] = (.30, .15, .045); c[deer] = (.34, .20, .10); c[el(-.105, 1.875, .009, .009) | el(.815, 2.125, .008, .008)] = (.01, .01, .01)
    e = np.minimum(np.minimum(x+1, 1-x), np.minimum(z-.9, 2.7-z)); c[e < .11] = RED*.95; c[(e > .11) & (e < .135)] = (.5, .46, .38); m.grid(np.stack([x, 0*x, z], -1), 'Lime', np.where((n > .76)[..., None], np.array(K.SKIN['l']), c*(.8+.35*n)[..., None]), (0, 1, 0)); m.write('AnimalFresco')


def greek():
    """Hippos: statues on their bases and the pork stall's spit."""
    r = np.random.default_rng(401); wood = np.array(K.WOOD); marble = np.array((.50, .47, .41))
    for v in range(3):                             # a man in a himation, a woman in a peplos, a bronze of the city's horse
        m = K.Mesh(); m.box((0, 0, .14), (1.25, 1.0, .28), 'Lime', marble*.80); m.box((0, 0, .72), (1.0, .78, .90), 'Lime', marble*.9, rough=.01); m.box((0, 0, 1.22), (1.16, .92, .14), 'Lime', marble)
        for k in range(4): m.box((0, .395, .92-k*.12), (.62-.1*(k % 2), .012, .035), 'Stone', marble*.35)
        z0 = 1.29
        if v < 2:
            a, t = np.meshgrid(np.linspace(0, 2*math.pi, 220), np.linspace(0, 1, 150)); prof = np.interp(t, (0, .04, .30, .50, .60, .72, .80, .86, .90), (.27, .25, .215, .225, .185 if v else .205, .225, .235, .15, .075))
            folds = (.020*np.sin(a*17+3*np.sin(t*5))+.012*np.sin(a*29+t*9))*np.interp(t, (0, .55, .8, .9), (1.3, .8, .45, .1)); sweep = .035*np.maximum(np.sin(a*1+t*9+v*2), 0)*np.interp(t, (.25, .4, .8, .88), (0, 1, 1, 0)); R = prof+folds+sweep; lean = .05*np.sin(t*3.1)*(1 if v else -1)
            m.grid(np.stack([R*np.cos(a)*1.12+lean, R*np.sin(a)*.80, z0+t*1.80], -1), 'Lime', marble*(.80+9*folds+.18*K.noise(np.stack([a*4+20, t*9+20], -1), 5))[..., None], np.stack([np.cos(a), np.sin(a), 0*a], -1))
            m.lathe((0, 0, z0+1.50), [(.075, 0), (.062, .10), (.066, .16)], 'Lime', marble, 18); m.lump((0, .012, z0+1.80), (.185, .235, .28), 'Lime', marble*1.02, 5+v, square=.85, rough=.006, n=26); m.lump((0, .128, z0+1.79), (.03, .05, .065), 'Lime', marble, 7, square=.8, rough=0, n=8)
            for k in range(46): b = r.uniform(.2, 2.94)+math.pi*(k % 2 == 0)*0; c = r.uniform(-.2, 1.0); m.lump((.100*math.cos(b)*(1-max(c, 0)*.4), -.02-.10*math.sin(b)*(1-max(c, 0)*.5), z0+1.80+.13*c), (.055, .05, .05), 'Lime', marble*.86, k, square=.8, rough=.05, n=7)
            if v: [m.lump((q*.09, -.05, z0+1.68), (.07, .09, .12), 'Lime', marble*.85, 90+q, square=.8, n=8) for q in (-1, 1)]
            else: [m.lump((.045*math.cos(t), .095+.02*math.sin(t), z0+1.695), (.05, .055, .06), 'Lime', marble*.88, int(t*9), square=.8, rough=.06, n=7) for t in np.linspace(0, 6.28, 9)]
            for q in (-1, 1):                      # one arm bent across the folds, one held out
                s, e = np.array((q*.235+.0, 0, z0+1.42)), np.array((q*.30, .06, z0+1.12)); h = np.array((q*.06, .235, z0+1.20)) if q < 0 else np.array((q*.40, .30, z0+1.22)); m.log(s, e, .062, .050, 'Lime', marble, 14, 5); m.log(e, h, .048, .032, 'Lime', marble, 14, 5); m.lump(h, (.075, .10, .045), 'Lime', marble, 60+q, square=.6, rough=.02, n=10); m.lump(s, (.14, .14, .14), 'Lime', marble, 70+q, square=.9, rough=0, n=12)
        else:
            tone = np.array((.105, .085, .045)); part = lambda at, size, tilt=0., n=22: m.lump((at[1], at[0], at[2]+z0), (size[1], size[0], size[2]), 'Stone', tone*r.uniform(.9, 1.1), int(abs(at[0]*90)+at[2]*70), square=.9, rough=.012, n=n)
            part((0, 0, 1.02), (1.02, .40, .44)); part((.36, 0, 1.06), (.46, .38, .50)); part((-.38, 0, 1.06), (.50, .42, .48))
            for x0, z1, w0, x1, z2, w1 in ((.44, 1.14, .15, .70, 1.62, .085), (.68, 1.62, .095, .96, 1.44, .055)): m.log((0, x0, z0+z1), (0, x1, z0+z2), w0, w1, 'Stone', tone, 16, 6)
            for q in (-1, 1):
                m.log((q*.04, .70, z0+1.68), (q*.055, .69, z0+1.80), .025, .006, 'Stone', tone, 8)
                for x, bend, lift in ((.42, .06, .32 if q > 0 else 0), (-.48, -.10, 0)): knee = (q*.12, x+bend+lift*.6, z0+.56+lift*.5); foot = (q*.12, x+lift*.25, z0+.05+lift*1.1); m.log((q*.11, x, z0+.95), knee, .085, .045, 'Stone', tone, 12, 4); m.log(knee, foot, .042, .030, 'Stone', tone, 12, 4); m.lathe((foot[0], foot[1], foot[2]-.06), [(.05, 0), (.036, .08)], 'Stone', tone, 12)
            for k in range(16): t = k/15; m.log((0, .44+.26*t, z0+1.24+.46*t), (.02*math.sin(k), .36+.24*t, z0+1.20+.42*t), .028, .012, 'Stone', tone*.8, 6)
            m.cord([(0, -.62, z0+1.16), (0, -.76, z0+1.10), (0, -.82, z0+.85), (0, -.78, z0+.55)], .05, 'Stone', tone*.8, 9)
        m.blocks.append(((-.62, -.5, 0), (.62, .5, 1.3))); m.blocks.append(((-.3, -.3 if v < 2 else -.8, 1.3), (.3, .3 if v < 2 else .9, 3.))); m.write(f'Statue{v}')
    m = K.Mesh()                                   # a plain plank seat on two stone blocks
    m.box((0, 0, .43), (1.7, .36, .08), 'Wood', wood*1.25, rough=.006)
    for x in (-.6, .6): m.box((x, 0, .195), (.26, .32, .39), 'Stone', BASALT*.14, rough=.02)
    m.blocks.append(((-.85, -.18, 0), (.85, .18, .47))); m.write('PlankSeat')
    m = K.Mesh()                                   # a pig on the spit over its bed of coals
    for a in (-1.05, 1.05):
        for q in (-1, 1): m.log((a, q*.28, 0), (a, -q*.05, 1.10), .035, .028, 'Wood', wood, 8)
    m.log((-1.35, 0, 1.02), (1.35, 0, 1.02), .022, .022, 'Wood', wood*1.2, 8); m.log((1.35, 0, 1.02), (1.35, 0, 1.30), .02, .02, 'Wood', wood, 7)
    skin = np.array((.24, .085, .028)); m.lump((0, 0, 1.0), (1.05, .40, .42), 'Clay', skin, 5, square=.9, rough=.03, n=26); m.lump((.58, 0, 1.03), (.40, .28, .30), 'Clay', skin*.9, 6, square=.85, rough=.03, n=18); m.log((.70, 0, 1.02), (.88, 0, 1.0), .075, .06, 'Clay', skin*.8, 12)
    for q in (-1, 1): m.lump((.60, q*.12, 1.17), (.05, .10, .12), 'Clay', skin*.8, 8, square=.6, n=8); [m.log((x, q*.12, .88), (x+.16, q*.10, .70), .05, .03, 'Clay', skin*.85, 9) for x in (-.36, .30)]
    for k in range(60): q = r.uniform(.05, .11); hot = r.random() < .3; m.lump((r.normal(0, .42), r.normal(0, .16), q*.35), (q*1.4, q, q*.7), 'Stone', (.42, .07, .012) if hot else np.array((.03, .027, .025))*r.uniform(.6, 2.2), int(r.integers(1e6)), r.uniform(0, 180), .4, .1, 6)
    for k in range(20): t = k/20*6.283; m.lump((1.02*math.cos(t), .52*math.sin(t), .07), (.24, .18, .18), 'Stone', BASALT*r.uniform(.08, .16), 200+k, math.degrees(t), .4, .08, 8)
    m.blocks.append(((-1.1, -.5, 0), (1.1, .5, 1.2))); m.write('PorkSpit')


def wilds():
    """The country between the towns: dry-stone walls, the field tower, a goat-hair tent, a spring and its stream, a standing stone and the execution posts."""
    wood, r = np.array(K.WOOD), np.random.default_rng(511); tone = lambda lo=.07, hi=.15: BASALT*r.uniform(lo, hi)
    m = K.Mesh()                                   # a small fire in a ring of stones
    for k in range(46): q = r.uniform(.03, .07); hot = r.random() < .45; m.lump((r.normal(0, .15), r.normal(0, .15), .03+q*.4), (q*1.4, q, q*.7), 'Stone', (.62, .11, .015) if hot else np.array((.03, .027, .025))*r.uniform(.6, 2.2), int(r.integers(1e6)), r.uniform(0, 180), .4, .1, 6)
    for k in range(5): t = k/5*6.283+.3; m.log((.40*math.cos(t), .40*math.sin(t), .05), (.05*math.cos(t), .05*math.sin(t), .17), .035, .028, 'Wood', wood*(.35 if k % 2 else .8), 8)
    for k in range(9): t = r.uniform(0, 6.283); a, b = r.uniform(0, .13)*math.cos(t), r.uniform(0, .13)*math.sin(t); m.log((a, b, .10), (a+r.uniform(-.04, .04), b+r.uniform(-.04, .04), r.uniform(.24, .44)), .035, .003, 'Clay', (.95, r.uniform(.30, .55), .05), 7)
    for k in range(11): t = k/11*6.283; m.lump((.52*math.cos(t), .52*math.sin(t), .07), (.17, .13, .13), 'Stone', tone(), 220+k, math.degrees(t), .4, .08, 8)
    m.blocks.append(((-.5, -.5, 0), (.5, .5, .25))); m.write('Campfire')
    for v in range(3):                             # three metres of field wall; the third has slumped
        m = K.Mesh()
        for row in range(5):
            x = -1.5
            while x < 1.5:
                w = r.uniform(.24, .52); top = .98 if v < 2 else .98-.72*math.exp(-((x-.1)/.62)**2); z = .02+row*.215
                if z < top: [m.lump((x+w/2, q*(.21-row*.022)+r.normal(0, .02), z+.09), (w*1.12, r.uniform(.34, .46), r.uniform(.22, .30)), 'Stone', tone(), int(r.integers(1e6)), r.uniform(-9, 9), .45, .11, 8) for q in (-1, 1)]
                x += w
        for x in np.arange(-1.35, 1.4, .42):
            if v < 2 or abs(x-.1) > .85: m.lump((x+r.normal(0, .03), r.normal(0, .03), 1.10), (r.uniform(.36, .5), r.uniform(.4, .52), r.uniform(.16, .24)), 'Stone', tone(.08, .17), int(r.integers(1e6)), r.uniform(0, 30), .5, .12, 9)
        for k in range(9 if v < 2 else 26): q = r.uniform(.12, .32); m.lump((r.uniform(-1.4, 1.4) if v < 2 else r.normal(.1, .6), r.choice([-1, 1])*r.uniform(.42, .8 if v < 2 else 1.3), q*.25), (q*1.3, q, q*.8), 'Stone', tone(), int(r.integers(1e6)), r.uniform(0, 180), .5, .1, 7)
        m.blocks += [((-1.5, -.3, -.4), (1.5, .3, 1.1))] if v < 2 else [((-1.5, -.3, -.4), (-.7, .3, 1.0)), ((.9, -.3, -.4), (1.5, .3, 1.0)), ((-.7, -.3, -.4), (.9, .3, .42))]; m.write(f'FieldWall{v}')
    m = K.Mesh()                                   # the round tower of loose stone a family lives in while the crop ripens
    for row in range(13):
        z, R = row*.21, 1.95-.035*row; n = int(2*math.pi*R/.40)
        for k in range(n):
            t = (k+.5*(row % 2))/n*2*math.pi; door = abs(math.atan2(math.cos(t), math.sin(t))) < .30 and z < 1.6
            if not door: m.lump((R*math.cos(t), R*math.sin(t), z+.10), (r.uniform(.40, .52), r.uniform(.44, .6), r.uniform(.22, .29)), 'Stone', tone(), int(r.integers(1e6)), math.degrees(t)+90, .42, .10, 8)
    t, z = np.meshgrid(np.linspace(math.pi/2+.33, math.pi*2.5-.33, 90), np.linspace(0, 2.7, 24)); n = K.noise(np.stack([t*6, z*4], -1)+20, 6); m.grid(np.stack([(1.80-.03*z)*np.cos(t), (1.80-.03*z)*np.sin(t), z], -1), 'Stone', BASALT*(.035+.05*n)[..., None], ('to', (0, 0, 1.3)))
    m.box((0, 1.95, 1.72), (1.3, .52, .17), 'Stone', BASALT*.12, rough=.02)
    for k in range(11): m.log((-1.9+k*.38, -math.sqrt(max(0, 4.2-(-1.9+k*.38)**2)), 2.76), (-1.9+k*.38, math.sqrt(max(0, 4.2-(-1.9+k*.38)**2)), 2.80), .05, .045, 'Wood', wood, 8, 3, .01)
    a, q = np.meshgrid(np.linspace(0, 2*math.pi, 80), np.linspace(.001, 1, 26)); n = K.noise(np.stack([q*2.2*np.cos(a), q*2.2*np.sin(a)], -1)*3+30, 5); m.grid(np.stack([q*2.15*np.cos(a), q*2.15*np.sin(a), 2.98+.10*n-.13*q**4], -1), 'Mud', np.array((.24, .18, .115))*(.7+.6*n)[..., None], (0, 0, 1)); m.grid(np.stack([q*2.15*np.cos(a), q*2.15*np.sin(a), 2.83+0*q], -1), 'Reed', np.array((.20, .145, .07))*(.6+.6*n)[..., None], (0, 0, -1))
    m.grid(np.stack([2.15*np.cos(a), 2.15*np.sin(a), 2.83+.14*q], -1), 'Mud', np.array((.22, .165, .105)), ('from', (0, 0, 2.9)))
    for s in (-1, 1): m.blocks += [((min(s*1.55, s*2.1), -1.4, -.3), (max(s*1.55, s*2.1), 1.4, 2.9)), ((min(s*.55, s*1.6), 1.35, -.3), (max(s*.55, s*1.6), 2.1, 2.9))]
    m.blocks += [((-1.6, -2.1, -.3), (1.6, -1.5, 2.9)), ((-2.0, -2.0, 2.8), (2.0, 2.0, 3.0))]; m.write('FieldTower')
    m = K.Mesh(); hair = np.array((.030, .024, .020))       # a black goat-hair tent, open to the front
    x, y = np.meshgrid(np.linspace(-3.1, 3.1, 150), np.linspace(-2.1, 2.1, 90)); ridge = 1.95+.28*np.cos(x*3.05)-.22*(x/3.1)**2; f = abs(y)/2.1
    z = ridge*(1-f*.72)-.30*f*(1-f)*2.2-np.where(y < 0, .42*f**3, 0)-.10*np.abs(np.sin(x*1.52))*f; s = .5+.5*np.sin(y*16); band = (np.sin(y*5.2) > .82)[..., None]
    col = hair*(.7+.6*K.noise(np.stack([x*30, y*3], -1)+50, 4))[..., None]*(1+.25*s[..., None])+np.where(band, np.array((.10, .075, .05)), 0); m.grid(np.stack([x, y, z], -1), 'Cloth', col, (0, 0, 1)); m.grid(np.stack([x, y, z-.015], -1), 'Cloth', col*.7, (0, 0, -1))
    x, t = np.meshgrid(np.linspace(-3.1, 3.1, 140), np.linspace(0, 1, 20)); zz = (1.95+.28*np.cos(x*3.05)-.22*(x/3.1)**2)*.28-.42-.10*np.abs(np.sin(x*1.52)); back = np.stack([x, -2.1-.30*t+.05*np.sin(x*9), zz*(1-t)+.0*t], -1); m.grid(back, 'Cloth', hair*1.2, (0, -1, .2)); m.grid(back+(0, .015, 0), 'Cloth', hair*.8, (0, 1, 0))
    for px in (-3.0, -1.03, 1.03, 3.0):
        m.log((px, 0, 0), (px, 0, 1.95+.28*math.cos(px*3.05)-.22*(px/3.1)**2), .035, .03, 'Wood', wood, 8); m.log((px, 2.05, 0), (px, 2.02, (1.95+.28*math.cos(px*3.05))*.30), .028, .024, 'Wood', wood, 7)
        for q in (-1, 1): m.cord([(px, q*2.05, .5), (px*1.04, q*3.25, .02)], .010); m.log((px*1.04, q*3.2, -.12), (px*1.045, q*3.32, .20), .022, .018, 'Wood', wood*.8, 6)
    m.blocks.append(((-3.1, -2.35, 0), (3.1, -2.0, .9))); m.write('Tent')
    m = K.Mesh()                                   # a spring: clear green water standing among boulders
    a, q = np.meshgrid(np.linspace(0, 2*math.pi, 90), np.linspace(.001, 1, 40)); n = K.noise(np.stack([q*np.cos(a)*5+20, q*np.sin(a)*5+20], -1), 9); lip = 1+.16*np.sin(a*3+.6)+.08*np.sin(a*5); P = lambda s, z: np.stack([3.0*q*s*lip*np.cos(a), 2.4*q*s*lip*np.sin(a), z], -1)
    m.grid(P(1., .16+.004*np.sin(a*9+q*22)), 'Water', np.array((.036, .088, .078))*(.65+.7*n)[..., None], (0, 0, 1))
    for k in range(64):
        t = k/64*2*math.pi*2; ring = 1.02+.17*(k >= 32)+r.uniform(-.03, .06); L = 1+.16*math.sin(t*3+.6)+.08*math.sin(t*5); q = r.uniform(.38, .95)*(1 if k < 32 else .75)
        if abs((t % 6.283)-1.57) < .20: continue        # where it runs out
        m.lump((3.0*L*ring*math.cos(t), 2.4*L*ring*math.sin(t), q*.22), (q*1.25, q, q*r.uniform(.6, .85)), 'Stone', tone(.06, .15), int(r.integers(1e6)), r.uniform(0, 180), .6, .13, 12)
    for k in range(40): t, d = r.uniform(0, 6.28), r.uniform(.2, .95); q = r.uniform(.10, .30); m.lump((2.8*d*math.cos(t), 2.2*d*math.sin(t), .09), (q*1.3, q, q*.7), 'Stone', tone(.04, .09), int(r.integers(1e6)), 0, .6, .1, 8)
    m.blocks += [((-3.6, -3.0, -.3), (3.6, -2.2, .5)), ((-3.9, -2.2, -.3), (-2.9, 2.0, .5)), ((2.9, -2.2, -.3), (3.9, 2.0, .5))]; m.write('Spring')
    m = K.Mesh()                                   # three metres of the brook that leaves it
    y, x = np.meshgrid(np.linspace(-1.55, 1.55, 60), np.linspace(-1, 1, 24)); wide = .62+.10*np.sin(y*2.03); n = K.noise(np.stack([x*4+20, y*3+20], -1), 9); m.grid(np.stack([x*wide, y, .07+.012*n+.006*np.sin(y*14+x*5)], -1), 'Water', np.array((.055, .100, .090))*(.6+.8*n)[..., None], (0, 0, 1))
    for k in range(46): s = -1 if k % 2 else 1; q = r.uniform(.16, .48); m.lump((s*r.uniform(.62, .98), -1.5+k/46*3., q*.18), (q*1.2, q, q*.65), 'Stone', tone(.06, .15), int(r.integers(1e6)), r.uniform(0, 180), .6, .12, 9)
    for k in range(18): q = r.uniform(.08, .22); m.lump((r.uniform(-.45, .45), r.uniform(-1.5, 1.5), .05), (q*1.3, q, q*.6), 'Stone', tone(.04, .09), int(r.integers(1e6)), 0, .6, .1, 7)
    m.write('Brook')
    m = K.Mesh()                                   # a stone set up at the edge of a field, lines cut in it
    m.lump((0, 0, .72), (.74, .34, 1.95), 'Stone', BASALT*.12, 14, square=.42, rough=.09, n=34)
    for k in range(4): m.box((r.uniform(-.03, .03), .172-.004*k, 1.22-k*.13), (.42-.05*(k == 3), .03, .028), 'Stone', BASALT*.035, roll=r.uniform(-2, 2))
    for k in range(12): t = r.uniform(0, 6.28); q = r.uniform(.16, .34); m.lump((.55*math.cos(t), .4*math.sin(t), q*.25), (q*1.2, q, q*.8), 'Stone', tone(), 40+k, r.uniform(0, 180), .5, .1, 9)
    m.blocks.append(((-.36, -.17, -.2), (.36, .17, 1.65))); m.write('FieldStone')
    for v in range(2):                             # an execution post left standing; a crossbeam dropped by one of them
        m = K.Mesh(); old = np.array((.155, .125, .095)); m.box((0, 0, 1.15), (.20, .17, 3.1), 'Wood', old, rough=.03); m.box((0, .06, 2.62), (.21, .08, .16), 'Wood', old*.35)
        for k in range(8): t = k*.785; q = r.uniform(.2, .36); m.lump((.27*math.cos(t), .25*math.sin(t), q*.25), (q*1.1, q, q*.9), 'Stone', tone(), 80+k, r.uniform(0, 180), .5, .1, 9)
        for k in range(3): m.log((.04*(k-1), .08, 2.36-.17*k), (.04*(k-1)+.01, .15, 2.35-.17*k), .009, .007, 'Stone', (.10, .035, .018), 6)
        if v: m.box((1.0, .62, .13), (1.95, .16, .15), 'Wood', old*1.15, yaw=24, roll=3, rough=.03); m.cord([(.4, .5, .22), (.52, .62, .24), (.46, .78, .10), (.62, .95, .03), (.86, 1.05, .02)], .014)
        m.blocks.append(((-.12, -.12, -.2), (.12, .12, 2.7))); m.write(f'ExecutionPost{v}')


def build():
    wayside(); roman(); harbor_town(); villages(); city(); greek(); wilds()
    import arbel_cliff; arbel_cliff.build()
