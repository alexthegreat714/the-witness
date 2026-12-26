"""What the side quests need: a boar, a jackal, a sheep and a goat in moving parts, fields after the fire and the harvest, and small goods.

Same units and helpers as capernaum_kit.py, which runs build() with the rest. Run alone, it adds these pieces to kit.json.
"""
import json
import math
import numpy as np
import capernaum_kit as K

A = np.array


def legs(name, tall, thick, coat, hoof, claws=False):
    """Legs that hang from the origin as the horse's do. tall is beside the horse's, and LakeScene.cpp has the same number."""
    for part, line, wide, high in (('Arm', [(0, .16), (0, 0), (0, -.20), (.012, -.37), (.014, -.44)], [.03, .085, .060, .042, .040], [.05, .125, .080, .050, .046]),
                                   ('Shin', [(0, .03), (0, -.04), (-.005, -.20), (-.004, -.31), (.03, -.375), (.04, -.395)], [.030, .040, .027, .032, .030, .034], [.030, .046, .032, .038, .034, .040]),
                                   ('Thigh', [(.02, .18), (.02, 0), (.04, -.18), (-.06, -.36), (-.105, -.47)], [.05, .115, .095, .050, .040], [.08, .200, .150, .072, .052]),
                                   ('Hock', [(-.02, .04), (0, -.04), (.02, -.22), (.025, -.36), (.06, -.435), (.07, -.455)], [.030, .042, .029, .034, .031, .035], [.034, .056, .036, .044, .036, .042])):
        m = K.Mesh(); K.loft(m, [(x*tall, z*tall) for x, z in line], [w*thick for w in wide], [h*thick for h in high], 'Clay', coat, 12, 4)
        if part in ('Shin', 'Hock'):
            x, z = line[-1]; x, z = x*tall, z*tall
            if claws: m.lump((x+.018, 0, z-.040*tall), (.075, .045, .040), 'Clay', coat, 3, square=.9, n=9)
            else:
                for s in (-1, 1): m.lump((x+.012, s*.017*thick, z-.036*tall), (.062*thick+.02, .030*thick, .080*tall), 'Clay', hoof, 4, square=.7, rough=.04, n=8)
        m.write(name+part)


def hair(m, r, spots, long, color, thin=.004, lean=(-.5, 0, .8)):
    for p in spots:
        d = A(lean)+r.normal(0, .22, 3); d /= np.linalg.norm(d); m.log(p, A(p)+d*long*r.uniform(.6, 1.2), thin, .0008, 'Clay', A(color)*r.uniform(.6, 1.6), 4, 2, caps=False)


def boar():
    r = np.random.default_rng(3); coat, dark = A((.062, .050, .040)), A((.020, .017, .015)); m = K.Mesh()
    K.loft(m, [(-.70, .66), (-.64, .68), (-.44, .69), (-.10, .67), (.20, .70), (.42, .69), (.56, .64)], [.03, .12, .175, .20, .215, .175, .10], [.05, .17, .23, .26, .33, .27, .15], 'Clay', coat, 26, 7)
    spine = [(x, np.interp(x, [-.66, -.4, 0, .2, .45], [.86, .925, .935, 1.03, .96])) for x in np.linspace(-.62, .46, 120)]
    hair(m, r, [(x, r.normal(0, .02), z-.02) for x, z in spine for _ in range(3)], .15, dark*1.6, .0045)                 # the ridge of bristles
    for _ in range(420):
        x, a = r.uniform(-.55, .42), r.uniform(-1.9, 1.9); w, h, z = (np.interp(x, [-.6, -.1, .2, .42], v) for v in ([.15, .20, .215, .175], [.2, .26, .33, .27], [.69, .67, .70, .69])); p = (x, w*math.sin(a), z+h*math.cos(a)); m.log(p, (x-.055, p[1]*1.04, p[2]-.02), .0035, .0008, 'Clay', dark*r.uniform(1., 3.4), 3, 2, caps=False)
    m.blocks.append(((-.6, -.2, .2), (.7, .2, 1.))); m.write('BoarBody')
    m = K.Mesh()                                   # a long wedge of a head, from the shoulder
    K.loft(m, [(-.16, .02), (.04, .0), (.18, -.05), (.34, -.13), (.48, -.205), (.60, -.262), (.64, -.28)], [.13, .165, .145, .115, .068, .050, .046], [.22, .235, .20, .155, .088, .060, .055], 'Clay', coat*.9, 22, 7)
    m.lathe((.645, 0, -.283), [(.001, -.012), (.045, -.012), (.050, .004), (.040, .012), (.001, .010)], 'Clay', (.085, .050, .042), 14, 1, squash=(.45, 1.), top=9)
    for s in (-1, 1):
        m.log((.13, s*.095, .09), (.06, s*.155, .25), .050, .006, 'Clay', dark*1.5, 9, 4); m.lump((.325, s*.095, -.052), (.026, .014, .022), 'Clay', (.02, .008, .005), 1, square=1.)
        c = [(.47, s*.058, -.262), (.50, s*.088, -.235), (.495, s*.100, -.185), (.465, s*.098, -.145)]
        for k in range(3): m.log(c[k], c[k+1], (.013, .011, .007)[k], (.011, .007, .001)[k], 'Lime', (.62, .56, .42), 7, 3)
    m.log((-.02, 0, -.12), (.42, 0, -.29), .075, .030, 'Clay', coat*.8, 10, 4); hair(m, r, [(r.uniform(-.12, .16), r.normal(0, .02), .20-.0*k) for k in range(80)], .13, dark*1.6, .0045); m.write('BoarNeck')
    m = K.Mesh(); m.log((0, 0, 0), (-.05, 0, -.20), .012, .006, 'Clay', coat, 6, 3); hair(m, r, [(-.05, 0, -.19)]*14, .07, dark*2, .003, (-.2, 0, -1)); m.write('BoarTail')
    legs('Boar', .50, .92, dark*1.7, (.02, .018, .016))
    m = K.Mesh(); c = [(-.05, 0, .01), (-.02, 0, .035), (.02, 0, .035), (.05, 0, .012)]
    for k in range(3): m.log(c[k], c[k+1], (.013, .011, .007)[k], (.011, .007, .001)[k], 'Lime', (.62, .56, .42), 8, 3)
    m.write('Tusk')


def jackal():
    r = np.random.default_rng(8); coat, back, pale = A((.250, .165, .085)), A((.085, .068, .052)), A((.40, .32, .22)); m = K.Mesh()
    K.loft(m, [(-.34, .365), (-.30, .375), (-.18, .37), (-.02, .36), (.14, .355), (.24, .37), (.30, .385)], [.02, .062, .078, .068, .088, .072, .03], [.03, .080, .095, .080, .115, .095, .045], 'Clay', coat, 20, 6)
    hair(m, r, [(x, r.normal(0, .035), .445) for x in r.uniform(-.28, .24, 260)], .055, back*1.4, .003, (-.9, 0, .35)); hair(m, r, [(x, y, .30) for x, y in zip(r.uniform(-.2, .2, 60), r.normal(0, .04, 60))], .04, pale, .003, (-.5, 0, -.8)); m.write('JackalBody')
    m = K.Mesh(); K.loft(m, [(-.06, -.05), (.04, .02), (.11, .09), (.16, .13)], [.055, .058, .048, .040], [.090, .080, .062, .045], 'Clay', coat, 16, 5)
    K.loft(m, [(.10, .13), (.15, .145), (.21, .125), (.27, .098), (.335, .080), (.35, .078)], [.025, .050, .046, .026, .017, .010], [.030, .050, .046, .028, .018, .012], 'Clay', coat*1.05, 18, 6)
    for s in (-1, 1): m.log((.135, s*.032, .175), (.115, s*.052, .285), .026, .002, 'Clay', coat*.9, 7, 4); m.lump((.222, s*.036, .142), (.012, .007, .010), 'Clay', (.30, .19, .03), 1, square=1.); m.lump((.224, s*.0385, .142), (.006, .005, .006), 'Clay', (.004, .003, .002), 1, square=1.)
    m.lump((.352, 0, .086), (.014, .016, .012), 'Clay', (.006, .005, .005), 2, square=1.); hair(m, r, [(x, r.normal(0, .03), .05+x*.9) for x in r.uniform(-.04, .12, 120)], .05, back*2., .003, (-.8, 0, .5)); m.write('JackalNeck')
    m = K.Mesh(); m.log((0, 0, 0), (-.10, 0, -.20), .020, .028, 'Clay', coat*.9, 8, 4); hair(m, r, [(-.10*t, r.normal(0, .012), -.20*t) for t in r.uniform(.1, 1, 170)], .075, back*1.8, .003, (-.45, 0, -.9)); m.write('JackalTail')
    legs('Jackal', .335, .46, coat*1.05, pale, True)


def sheep():
    r = np.random.default_rng(21); wool, face = A((.46, .41, .32)), A((.13, .085, .055)); m = K.Mesh()
    K.loft(m, [(-.40, .52), (-.34, .53), (-.12, .52), (.12, .52), (.30, .54), (.36, .55)], [.06, .15, .185, .185, .145, .05], [.08, .165, .195, .195, .160, .07], 'Clay', wool, 20, 5)
    for k in range(150):                           # locks of wool
        x, a = r.uniform(-.40, .34), r.uniform(-2.5, 2.5); w, h = np.interp(x, [-.4, -.2, .15, .36], [.10, .18, .185, .10]), np.interp(x, [-.4, -.2, .15, .36], [.11, .19, .195, .12]); q = r.uniform(.05, .095); m.lump((x, w*math.sin(a), .525+h*math.cos(a)), (q*1.2, q, q*.95), 'Clay', wool*r.uniform(.78, 1.12), k, r.uniform(0, 180), .9, .22, 6)
    m.blocks.append(((-.35, -.18, .1), (.35, .18, .7))); m.write('SheepBody')
    m = K.Mesh(); K.loft(m, [(-.08, -.04), (.04, .06), (.11, .13)], [.10, .085, .060], [.13, .105, .075], 'Clay', wool*.95, 16, 4)
    for k in range(34): t = r.uniform(0, 1); a = r.uniform(-2.6, 2.6); q = r.uniform(.04, .07); m.lump((-.08+.18*t, (.10-.03*t)*math.sin(a), -.04+.15*t+(.12-.04*t)*math.cos(a)), (q, q, q*.9), 'Clay', wool*r.uniform(.78, 1.1), k, 0, .9, .2, 6)
    K.loft(m, [(.07, .16), (.12, .17), (.20, .135), (.28, .085), (.305, .068)], [.03, .058, .050, .034, .022], [.04, .066, .058, .040, .026], 'Clay', face, 16, 5)
    for s in (-1, 1): m.log((.115, s*.045, .195), (.10, s*.135, .150), .022, .008, 'Clay', face*1.2, 7, 4); m.lump((.19, s*.047, .160), (.014, .008, .011), 'Clay', (.01, .008, .005), 1, square=1.)
    m.write('SheepNeck')
    m = K.Mesh()                                   # the broad fat tail of the sheep of that country
    for k in range(22): t = k/21; m.lump((-.03-.04*math.sin(t*3), r.normal(0, .035), -.02-.26*t), (.09, .14-.05*t, .085), 'Clay', wool*r.uniform(.75, 1.05), k, 0, .9, .2, 7)
    m.write('SheepTail'); legs('Sheep', .46, .52, face*1.1, (.02, .017, .014))


def goat():
    r = np.random.default_rng(31); coat, pale = A((.040, .030, .024)), A((.26, .17, .10)); m = K.Mesh()
    K.loft(m, [(-.38, .585), (-.33, .60), (-.12, .58), (.10, .575), (.28, .60), (.36, .61)], [.04, .105, .130, .130, .095, .04], [.06, .125, .160, .165, .150, .07], 'Clay', coat, 18, 6)
    for _ in range(520): x, a = r.uniform(-.36, .30), r.uniform(-2.2, 2.2); p = A((x, .128*math.sin(a), .59+.158*math.cos(a))); m.log(p, p+(-.03, .02*math.sin(a), -.085-.03*abs(math.sin(a))), .0035, .0008, 'Clay', coat*r.uniform(.8, 2.6), 3, 2, caps=False)
    m.blocks.append(((-.35, -.14, .1), (.35, .14, .75))); m.write('GoatBody')
    m = K.Mesh(); K.loft(m, [(-.06, -.08), (.04, .08), (.10, .19), (.13, .24)], [.070, .055, .045, .035], [.120, .085, .062, .045], 'Clay', coat, 14, 5)
    K.loft(m, [(.08, .26), (.13, .275), (.21, .225), (.29, .160), (.315, .138)], [.025, .050, .042, .030, .020], [.035, .058, .052, .036, .024], 'Clay', pale*.7, 16, 5)
    for s in (-1, 1):
        m.log((.11, s*.042, .27), (.10, s*.080, .115), .020, .016, 'Clay', pale*.8, 7, 4); m.lump((.185, s*.040, .250), (.014, .008, .011), 'Clay', (.32, .22, .05), 1, square=1.)
        c = [(.105, s*.025, .310), (.07, s*.040, .405), (.005, s*.060, .470), (-.08, s*.085, .485), (-.15, s*.105, .455)]
        for k in range(4): m.log(c[k], c[k+1], .020-.004*k, .016-.004*k, 'Clay', (.14, .115, .085), 7, 3)
    hair(m, r, [(.275, r.normal(0, .01), .125) for _ in range(40)], .11, pale*.6, .0025, (-.25, 0, -1)); m.write('GoatNeck')
    m = K.Mesh(); m.log((0, 0, 0), (-.08, 0, .07), .016, .012, 'Clay', coat, 6, 3); hair(m, r, [(-.05, 0, .045)]*40, .06, coat*1.6, .003, (-.7, 0, -.1)); m.write('GoatTail'); legs('Goat', .53, .50, pale*.6, (.02, .017, .014))


def fields():
    """Patches 3.2 m across that lie where the barley stood."""
    r = np.random.default_rng(17); spread = lambda n, w=1.6: np.c_[r.uniform(-w, w, (n, 2)), np.full(n, -.02)]
    def ground(m, color, mat='Earth', rough=.05, rise=.035, w=1.75):
        u, v = np.meshgrid(np.linspace(-w, w, 25), np.linspace(-w, w, 25)); edge = np.clip((w-np.maximum(abs(u), abs(v)))/.45+.5*K.noise(np.stack([u*3, v*3], -1), 9)-.35, 0, 1)
        n = K.noise(np.stack([u*2.4+9, v*2.4], -1), 3)*.6+K.noise(np.stack([u*7, v*7], -1), 5)*.4; m.grid(np.stack([u, v, -.075+rise*2.4*edge+rough*n*edge], -1), mat, A(color)*(.55+.9*n)[..., None], (0, 0, 1.))
    rows = lambda j=.05: (lambda q: np.c_[q+r.normal(0, j, q.shape), np.full(len(q), -.02)])(np.stack(np.meshgrid(np.arange(-1.5, 1.51, .2), np.arange(-1.5, 1.51, .2)), -1).reshape(-1, 2))
    m = K.Mesh(); ground(m, (.030, .026, .024)); q = rows(); q = q[r.random(len(q)) < .8]; K.blades(m, q, 5, .13, .010, (.016, .014, .013), (.075, .062, .052), r, .5)
    for k in range(26): a = spread(1, 1.4)[0]; c = r.uniform(0, 6.3); m.log(a+(0, 0, .03), a+(math.cos(c)*.25, math.sin(c)*.25, .04), .005, .003, 'Clay', (.02, .018, .017), 4, 2, caps=False)
    m.write('BurntField')
    m = K.Mesh(); K.blades(m, rows(), 7, .17, .010, (.30, .23, .11), (.46, .36, .18), r, .22); ground(m, (.24, .175, .105), rough=.035, rise=.028); m.write('Stubble')
    m = K.Mesh(); ground(m, (.15, .095, .055), rough=.26, rise=.05); q = rows(.12); q = q[r.random(len(q)) < .45]; K.blades(m, q, 6, .62, .010, (.17, .15, .055), (.40, .30, .13), r, 2.4)      # what a boar leaves of it
    for k in range(60): a = spread(1, 1.45)[0]; s = r.uniform(.05, .17); m.lump(a+(0, 0, .03), (s*1.3, s, s*.7), 'Earth', A((.16, .10, .058))*r.uniform(.6, 1.3), k, r.uniform(0, 180), .8, .2, 7)
    m.write('TornField')
    m = K.Mesh()                                   # a sheaf standing, tied round the middle
    for k in range(230):
        a, d = r.uniform(0, 6.283), .15*math.sqrt(r.random()); p = A((math.cos(a)*d*1.35, math.sin(a)*d*1.35, 0)); w = A((math.cos(a)*d*.62, math.sin(a)*d*.62, .40)); e = A((math.cos(a)*d*2.1, math.sin(a)*d*2.1, r.uniform(.76, .92)))
        c = A((.38, .29, .13))*r.uniform(.7, 1.25); m.log(p, w, .0042, .0036, 'Reed', c, 3, 2, caps=False); m.log(w, e, .0036, .0028, 'Reed', c, 3, 2, caps=False); m.lump(e, (.014, .014, .065), 'Reed', c*1.12, k, 0, 1., .1, 5)
    for z in (.385, .405): m.cord([(.105*math.cos(a), .105*math.sin(a), z) for a in np.linspace(0, 6.283, 17)], .009, 'Reed', (.30, .23, .10))
    m.write('Sheaf')
    m = K.Mesh()                                   # split hooves pressed into soft earth, going +X
    for k in range(5):
        x, y = -.95+.46*k, (.085 if k % 2 else -.085)
        for s in (-1, 1): m.lump((x, y+s*.026, -.004), (.115, .040, .020), 'Earth', (.045, .030, .020), k, s*7, .8, .06, 9)
        for s in (-1, 1): m.lump((x-.085, y+s*.038, -.004), (.030, .022, .014), 'Earth', (.045, .030, .020), k, 0, .9, .05, 7)
    m.write('Tracks')


def goods():
    r = np.random.default_rng(41); wood, bronze, gold, iron = A(K.WOOD), A((.42, .25, .09)), A((.62, .43, .12)), A((.16, .105, .075))
    m = K.Mesh(); m.lathe((0, 0, 0), [(.001, 0), (.205, 0), (.215, .05), (.205, .30), (.172, .30), (.176, .20), (.176, .125), (.001, .12)], 'Wood', wood*1.25, 26, .8, top=3)      # the collectors' measure, thick at the bottom
    for z in (.05, .24): m.cord([(.216*math.cos(a), .216*math.sin(a), z) for a in np.linspace(0, 6.283, 27)], .009, 'Clay', iron*1.4)
    m.write('Measure')
    m = K.Mesh(); m.lathe((0, 0, 0), [(.001, 0), (.120, 0), (.126, .02), (.118, .04), (.122, .21), (.132, .225), (.112, .225), (.108, .03), (.001, .025)], 'Lime', bronze*1.5, 28, .7, top=5)
    for s in (-1, 1): m.cord([(0, s*(.12+.045*math.sin(a)), .13+.05*math.cos(a)) for a in np.linspace(0, 3.1416, 9)], .008, 'Lime', bronze*1.5, 6)
    m.cord([(.02*math.sin(k), -.16-.022*k, .10-.012*k+.01*math.cos(k*2)) for k in range(9)], .006, 'Lime', bronze, 5); m.write('TrueMeasure')
    m = K.Mesh()                                   # rusted swords and spearheads tied in a bundle, and rotten planks over them
    for k in range(11):
        y, z, a = -.16+.032*k, .045+.045*(k % 3), r.normal(0, 3.5); m.box((r.uniform(-.05, .05), y, z), (.66, .036, .010), 'Clay', iron*r.uniform(.7, 1.6)*(1.3, .9, .7), yaw=a, pitch=r.normal(0, 2), rough=.3); m.box((-.36, y, z), (.02, .10, .022), 'Clay', iron*.8, yaw=a); m.log((-.37, y, z), (-.49, y, z), .015, .013, 'Clay', iron*.7, 7)
    for k in range(6): m.lump((.42, -.13+.05*k, .05+.03*(k % 2)), (.20, .045, .014), 'Clay', iron*r.uniform(.8, 1.5)*(1.3, .9, .7), k, r.normal(0, 14), .9, .1, 8)
    for x in (-.18, .2): m.cord([(x, .19*math.cos(a), .085+.10*math.sin(a)) for a in np.linspace(0, 6.283, 15)], .010)
    m.write('OldArms')
    m = K.Mesh(); m.lathe((0, 0, 0), [(.001, 0), (.07, 0), (.13, .08), (.145, .17), (.11, .26), (.060, .30), (.066, .33), (.050, .33), (.046, .30), (.001, .285)], 'Clay', A(K.CLAY)*.62, 22, 1, top=6); m.lump((0, 0, .325), (.10, .10, .05), 'Clay', (.05, .03, .02), 3, square=.9, n=10); m.write('SealedJar')
    m = K.Mesh()
    for k in range(34): a, d = r.uniform(0, 6.283), .11*math.sqrt(r.random()); m.lathe((math.cos(a)*d, math.sin(a)*d, .004+.0035*(k % 5)), [(.001, 0), (.0115, 0), (.0118, .0012), (.0112, .0024), (.001, .0024)], 'Clay', A((.20, .125, .060))*r.uniform(.7, 1.6), 11, 1, top=9)
    m.write('Coins')
    m = K.Mesh(); u, v = np.meshgrid(np.linspace(-.12, .12, 12), np.linspace(-.07, .07, 9)); m.grid(np.stack([u+.012*np.sin(v*50), v+.01*np.sin(u*40), .008+.012*K.noise(np.stack([u*20, v*20], -1), 2)], -1), 'Clay', (.095, .055, .032), (0, 0, 1.))
    for k in range(9): x = -.08+.02*k; m.log((x, r.uniform(-.02, .0), .021), (x+r.uniform(-.006, .006), r.uniform(.012, .028), .021), .0016, .0014, 'Clay', (.012, .009, .007), 4, 2)
    m.write('LeatherScrap')
    m = K.Mesh(); m.box((0, 0, 0), (.24, .030, .007), 'Lime', (.52, .52, .50)); m.box((.135, 0, 0), (.05, .018, .006), 'Lime', (.52, .52, .50)); m.box((-.125, 0, 0), (.020, .085, .018), 'Lime', gold*1.3); m.log((-.13, 0, 0), (-.225, 0, 0), .013, .011, 'Lime', gold*1.2, 10)       # the steward's dagger, an eagle on the hilt
    m.lump((-.245, 0, .0), (.035, .030, .028), 'Lime', gold*1.35, 2, square=.9, rough=.05, n=10)
    for s in (-1, 1): m.lump((-.238, s*.030, .004), (.034, .044, .010), 'Lime', gold*1.25, 3, s*24, .8, .05, 8)
    m.log((-.258, 0, .006), (-.276, 0, .002), .007, .001, 'Lime', gold*1.35, 6); m.write('EagleDagger')
    m = K.Mesh()                                   # silver cups
    for x, y in ((0, 0), (.13, .05), (.05, .14)): m.lathe((x, y, 0), [(.001, 0), (.030, 0), (.012, .015), (.012, .045), (.040, .075), (.044, .115), (.040, .115), (.036, .080), (.001, .055)], 'Lime', (.60, .60, .58), 20, .7, top=5)
    m.write('SilverCups')
    m = K.Mesh(); c = A(K.CLAY)*.55                # half a clay lamp in the ash
    m.lathe((0, 0, 0), [(.001, 0), (.035, 0), (.052, .018), (.044, .034), (.018, .036), (.001, .036)], 'Clay', c, 16, 1, top=9); m.log((.04, 0, .02), (.085, 0, .026), .016, .010, 'Clay', c*.7, 8); m.lump((-.09, .05, .008), (.055, .035, .010), 'Clay', c, 5, 40, .8, .1, 7); m.lump((-.05, -.08, .007), (.040, .030, .010), 'Clay', c, 6, 80, .8, .1, 7); m.write('BrokenLamp')
    m = K.Mesh()                                   # a wall of stones and packed earth across a stream, 1.2 m of it along +X
    for k in range(46):
        z = .07+.13*(k//8); half = .42-.052*(k//8); s = r.uniform(.17, .30); m.lump((-.62+1.24*((k % 8)+r.uniform(.1, .9))/8, r.uniform(-half, half), z), (s*1.3, s, s*.8), 'Stone', A((1.05, 1, .93))*r.uniform(.07, .15), k, r.uniform(0, 180), .7, .16, 9)
    u, a = np.meshgrid(np.linspace(-.66, .66, 13), np.linspace(-1.35, 1.35, 13)); m.grid(np.stack([u, .43*np.sin(a), -.16+.70*np.cos(a)+.05*K.noise(np.stack([u*6, a*4], -1), 6)], -1), 'Earth', (.17, .115, .07), (0, 0, 1.)); m.blocks.append(((-.62, -.3, -.2), (.62, .3, .72))); m.write('Dam')
    m = K.Mesh(); u, v = np.meshgrid(np.linspace(-1.75, 1.75, 29), np.linspace(-1.75, 1.75, 29)); d = np.hypot(u, v); n = K.noise(np.stack([u*3, v*3], -1), 8); m.grid(np.stack([u, v, np.where(d > 1.62, .055, .012)+.03*n*(d > 1.4)], -1), 'Earth', A((.42, .33, .20))*(.75+.5*n)[..., None], (0, 0, 1.))       # a wrestlers' ring scratched in the sand
    m.cord([(1.5*math.cos(a), 1.5*math.sin(a), .05+.012*math.sin(a*17)) for a in np.linspace(0, 6.283, 61)], .035, 'Earth', (.30, .225, .135), 6); m.write('SandRing')
    m = K.Mesh(); m.cord([(.0, .0, 0), (.02, .01, -.14), (.05, .0, -.27)], .005, 'Cloth', (.33, .27, .18)); m.cord([(.0, .012, 0), (.0, .02, -.14), (.05, .012, -.27)], .005, 'Cloth', (.33, .27, .18)); m.lump((.052, .006, -.285), (.075, .035, .055), 'Cloth', (.26, .17, .10), 2, square=.8, n=10); m.lump((.055, .006, -.275), (.040, .036, .036), 'Stone', (.17, .16, .15), 4, square=1., n=9); m.write('Sling')
    m = K.Mesh(); m.lump((0, 0, 0), (.050, .046, .046), 'Stone', (.17, .16, .15), 4, square=1., n=10); m.write('SlingStone')
    m = K.Mesh(); m.log((-1.05, 0, 0), (.85, 0, 0), .016, .014, 'Wood', wood*1.2, 9, 9, .006, 2); m.lump((.99, 0, 0), (.30, .052, .012), 'Clay', (.24, .23, .215), 5, square=.8, rough=.04, n=12); m.cord([(.84+.012*k, .017*math.cos(k*1.7), .017*math.sin(k*1.7)) for k in range(12)], .005); m.write('Spear')


def places():
    m = K.Mesh(); c = A((.040, .037, .035))        # the black rock past the springs, like a dog asleep with its chin on its paws
    for k, (at, size, yaw) in enumerate((((-.2, 0, .9), (5.2, 2.5, 2.3), 4), ((-1.9, .1, 1.05), (2.9, 2.7, 2.6), 20), ((1.7, 0, .85), (2.4, 2.1, 1.9), -8), ((3.35, .35, .78), (1.9, 1.35, 1.15), 14), ((4.25, .55, .52), (1.35, .8, .66), 14), ((3.05, -.28, 1.42), (.62, .30, .62), 10), ((2.95, .92, 1.38), (.62, .30, .56), 24),
                                             ((3.7, -.75, .18), (2.3, .62, .55), 3), ((3.6, 1.45, .16), (2.2, .60, .52), 10), ((-2.9, 1.25, .30), (2.2, .60, .55), -38), ((-1.4, -1.25, .35), (1.9, .8, .75), 12))):
        m.lump(at, size, 'Stone', c, k+5, yaw, .84, .13, 22, k < 5)
    m.write('DogRock')
    green = ((.085, .130, .042), (.165, .215, .075)); K.olive('OliveFig0', 41, 3.5, .13, 2.5, 13, green); K.olive('OliveFig1', 47, 6.6, .30, 2.6, 16, green)


def build():
    boar(); jackal(); sheep(); goat(); fields(); goods(); places()


if __name__ == '__main__':
    build(); kit = json.loads((K.OUT/'kit.json').read_text()) | K.KIT; (K.OUT/'kit.json').write_text(json.dumps(kit)); print('CHECK', {n: k['triangles'] for n, k in K.KIT.items()})
