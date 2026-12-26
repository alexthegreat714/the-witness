"""What Act 1's roads need: a donkey in moving parts with its load, blades wrapped in cloth, a waterskin on a stick, and a cross.

Same units and helpers as capernaum_kit.py, which runs build() with the rest. Run alone, it adds these pieces to kit.json.
"""
import json
import math
import numpy as np
import capernaum_kit as K


def donkey():
    """1.1 m at the withers, facing +X. Each leg hangs from the origin, as the horse's do. S is the size in LakeMission.cpp too."""
    S = .80; coat, dark, pale = np.array((.150, .128, .108)), np.array((.040, .032, .027)), np.array((.36, .33, .285)); o = lambda pts: [(x*S, z*S) for x, z in pts]; w = lambda v: [x*S for x in v]
    m = K.Mesh()
    K.loft(m, o([(-.84, 1.02), (-.78, 1.06), (-.60, 1.09), (-.25, 1.03), (.15, 1.03), (.42, 1.08), (.58, 1.10), (.64, 1.10)]), w([.03, .14, .22, .27, .275, .205, .13, .03]), w([.04, .19, .25, .29, .30, .28, .20, .06]), 'Clay', coat, 28, 7)
    v, a = np.meshgrid(np.linspace(-.34, .30, 9), np.linspace(-1.0, 1.0, 13)); q = np.stack([v, -.262*np.sin(a), 1.028-.297*np.cos(a)], -1)*S; m.grid(q, 'Clay', pale, ('from', (0, 0, 1.03*S)))      # its belly
    m.cord([(x*S, 0, z*S) for x, z in ((-.74, 1.235), (-.5, 1.345), (-.2, 1.328), (.15, 1.336), (.42, 1.362), (.56, 1.30))], .012, 'Clay', dark, 7)
    m.cord([(.40*S, y*S, z*S) for y, z in ((-.205, 1.12), (-.16, 1.27), (0, 1.365), (.16, 1.27), (.205, 1.12))], .012, 'Clay', dark, 7); m.write('DonkeyBody')
    m = K.Mesh()
    K.loft(m, o([(-.10, -.10), (.06, .04), (.22, .21), (.35, .37), (.43, .48), (.47, .54)]), w([.11, .115, .095, .078, .066, .03]), w([.24, .22, .17, .14, .12, .05]), 'Clay', coat, 22, 6)
    K.loft(m, o([(.36, .54), (.42, .53), (.52, .44), (.65, .30), (.70, .24)]), w([.03, .098, .100, .072, .066]), w([.05, .125, .135, .092, .080]), 'Clay', coat, 20, 6)
    K.loft(m, o([(.69, .25), (.76, .17), (.80, .12)]), w([.068, .064, .028]), w([.082, .074, .034]), 'Clay', pale, 20, 6)
    for s in (-1, 1):                              # the ears, hollow in front
        m.log((.40*S, s*.050*S, .58*S), (.36*S, s*.095*S, .76*S), .026, .036, 'Clay', coat, 11, 4); m.log((.36*S, s*.095*S, .76*S), (.33*S, s*.125*S, .97*S), .036, .004, 'Clay', coat*.8, 11, 5)
        m.lump((.405*S, s*.098*S, .77*S), (.016, .036, .17), 'Clay', dark, 1, square=1., tilt=-10)
        m.lump((.545*S, s*.094*S, .465*S), (.040, .02, .032), 'Clay', (.01, .008, .006), 1, square=1.); m.lump((.785*S, s*.034*S, .155*S), (.018, .013, .017), 'Clay', (.02, .012, .01), 1, square=1.)
        m.cord([(x*S, s*y*S, z*S) for x, y, z in ((.69, .076, .22), (.60, .096, .35), (.42, .100, .59))], .007)
    m.cord([((.69+.050*math.cos(a))*S, .080*math.sin(a)*S, (.26+.060*math.cos(a))*S) for a in np.linspace(0, 2*math.pi, 16)], .008)
    r = np.random.default_rng(12)
    for k in range(38): t = k/37; x, z = np.interp(t, [0, .5, 1], [-.15, .12, .41]), np.interp(t, [0, .5, 1], [.16, .37, .64]); m.log((x*S, r.uniform(-.01, .01), z*S), ((x-.03)*S, r.uniform(-.02, .02), (z+r.uniform(.05, .085))*S), .011, .004, 'Clay', dark*r.uniform(.8, 1.6), 5, 2, .003, k)      # a short stiff mane
    m.write('DonkeyNeck')
    legs = dict(DonkeyArm=([(0, .16), (0, 0), (.0, -.20), (.012, -.37), (.014, -.44)], [.03, .075, .056, .042, .040], [.05, .115, .074, .047, .046], coat),
                DonkeyShin=([(0, .03), (0, -.04), (-.005, -.20), (-.004, -.31), (.025, -.375), (.03, -.395)], [.030, .038, .026, .032, .030, .032], [.030, .043, .030, .038, .034, .038], coat*1.15),
                DonkeyThigh=([(.02, .18), (.02, 0), (.04, -.18), (-.06, -.36), (-.105, -.47)], [.05, .105, .086, .048, .040], [.08, .185, .138, .070, .052], coat),
                DonkeyHock=([(-.02, .04), (0, -.04), (.02, -.22), (.025, -.36), (.05, -.435), (.06, -.455)], [.030, .040, .028, .034, .031, .033], [.034, .052, .034, .043, .036, .040], coat*1.15))
    for name, (line, wide, high, color) in legs.items():
        m = K.Mesh(); K.loft(m, o(line), w(wide), w(high), 'Clay', color, 14, 5)
        if name in ('DonkeyShin', 'DonkeyHock'): x, z = line[-1]; m.lathe(((x+.010)*S, 0, (z-.075)*S), [(.001, 0), (.050*S, 0), (.046*S, .04*S), (.038*S, .082*S), (.001, .085*S)], 'Clay', dark*.8, 14, 1, squash=(1.12, .9), top=9)
        m.write(name)
    m = K.Mesh(); m.log((0, 0, 0), (-.10, 0, -.34), .017, .009, 'Clay', coat, 8, 5, .02, 1)
    for k in range(22): m.log((-.09, r.uniform(-.01, .01), -.30-r.uniform(0, .05)), (-.12+r.uniform(-.03, .03), r.uniform(-.03, .03), -.50-r.uniform(0, .07)), .008, .003, 'Clay', dark*r.uniform(.8, 1.6), 5, 3, .01, k)
    m.write('DonkeyTail')


def load(name, pots):
    """The pack: a folded cloth, a wooden saddle, and a deep basket on each side, of salted fish or a potter's jars in straw."""
    r = np.random.default_rng(31); m = K.Mesh(); S = .80
    v, a = np.meshgrid(np.linspace(-.30, .26, 9), np.linspace(-1.75, 1.75, 21)); q = np.stack([v, .245*np.sin(a), .824+.262*np.cos(a)], -1)
    m.grid(q, 'Cloth', np.where((abs(v+.02) > .21)[..., None], (.16, .10, .06), (.33, .26, .17)), ('from', (0, 0, .82)))
    for x in (-.22, .18):
        for s in (-1, 1): m.log((x, s*.25, .90), (x, -s*.05, 1.18), .020, .016, 'Wood', K.WOOD, 8, 3, .01, 3)
    for s in (-1, 1): m.log((-.30, s*.17, 1.0), (.26, s*.17, 1.0), .018, .018, 'Wood', K.WOOD, 8, 3, .01, 4)
    for s in (-1, 1):
        n, rows = 26, 15; w = np.linspace(0, 2*math.pi, 4*n+1); t = np.linspace(0, 1, rows*4)[:, None]; rad = .175+.055*t**.8+.007*np.sin(w*n+np.round(t*rows)*math.pi)+.006*np.sin(t*rows*2*math.pi); at = np.array((-.02, s*.44, .50))
        p = np.stack([rad*1.25*np.cos(w), rad*.86*np.sin(w), np.broadcast_to(t*.46, rad.shape)], -1); c = np.array(K.REED)*(.7+.45*K.noise(np.stack([w[None]*3+t*0, t*rows+w[None]*0], -1), 2))[..., None]
        m.grid(p+at, 'Reed', c, ('from', at+(0, 0, .2))); m.grid(p*(.95, .95, 1)+at, 'Reed', c*.4, ('to', at+(0, 0, .2)))
        m.cord([(at[0]+.29*math.cos(a), at[1]+.20*math.sin(a), .96) for a in np.linspace(0, 2*math.pi, 25)], .015, 'Reed', np.array(K.REED)*.8, 6)
        m.lathe(tuple(at), [(.225, .40), (.16, .43), (.07, .445), (.001, .45)], 'Reed' if pots else 'Lime', (.42, .33, .17) if pots else (.62, .60, .55), 24, 1, squash=(1.15, .8), top=9)
        if pots:
            for x, y, k in ((-.13, -.03, .50), (.11, .04, .54), (-.01, .09, .40), (.02, -.10, .42)): m.lathe((at[0]+x, at[1]+y, .96-.33*k), [(p*k, z*k) for p, z in K.JARS['Jar']], 'Clay', np.array(K.CLAY)*r.uniform(.7, 1.15), 22)
        for k in range(0 if pots else 17): K.fish(m, (at[0]+r.uniform(-.17, .17), at[1]+r.uniform(-.10, .10), .945+r.uniform(0, .05)), r.uniform(0, 360), r.uniform(.17, .25))
        for x in (-.20, .16): m.cord([(x, s*.30, .95), (x, s*.24, 1.02), (x, s*.17, 1.01)], .010)
        m.cord([(-.02+.27*math.cos(a), s*.44+.19*math.sin(a), .72) for a in np.linspace(0, 2*math.pi, 21)], .009)
    m.cord([(.0, .26*math.sin(a), .824-.255*math.cos(a)) for a in np.linspace(-1.5, 1.5, 15)], .012); m.write(name)


def rest():
    m = K.Mesh(); r = np.random.default_rng(77); leaf = np.array(K.WOOD)*.75                       # Ezra's tablet: two leaves of wood, laced together, with writing scratched in dark wax. It faces +X
    for s in (-1, 1):
        y = s*.062; m.box((0, y, 0), (.010, .114, .165), 'Wood', leaf); m.box((.0045, y, 0), (.004, .094, .143), 'Clay', (.030, .022, .017))
        for k in range(8):
            z = .055-.0155*k; e = y-.040
            while e < y+.036-(.03 if k == 7 else 0):
                w = r.uniform(.004, .010); q = r.uniform(-.0035, .0035); m.log((.0068, e, z+q), (.0068, e+w, z-q+r.uniform(-.003, .003)), .0007, .0006, 'Lime', (.42, .33, .22), 4, 2, caps=False); e += w+r.uniform(.001, .005)
    for z in (-.05, .05): m.cord([(.007*math.cos(a), .009*math.sin(a), z) for a in np.linspace(0, 2*math.pi, 9)], .0016)
    m.write('Tablet')
    iron, wood = np.array((.20, .195, .185)), np.array(K.WOOD); m = K.Mesh()                     # five short blades on the cloth they came in
    v, w = np.meshgrid(np.linspace(-.42, .42, 22), np.linspace(-.24, .24, 14)); m.grid(np.stack([v, w, .012+.016*K.noise(np.stack([v*9, w*9], -1), 4)], -1), 'Cloth', (.20, .155, .105), (0, 0, 1))
    for k in range(5):
        y, a = -.15+.075*k, math.radians((-4, 3, -2, 5, -3)[k]); on = lambda x: (x*math.cos(a), y+x*math.sin(a), .040+.004*k)
        m.box(on(.10), (.42, .042, .008), 'Clay', iron*(1.2-.08*k), yaw=math.degrees(a)); m.box(on(.325), (.045, .024, .007), 'Clay', iron, yaw=math.degrees(a)); m.log(on(-.12), on(-.24), .013, .012, 'Wood', wood*.8, 8); m.box(on(-.11), (.018, .075, .018), 'Clay', iron*.6, yaw=math.degrees(a))
    m.write('Blades')
    m = K.Mesh(); m.log((0, 0, 0), (1.72, 0, 0), .014, .010, 'Wood', wood*1.2, 8, 9, .015, 2)      # a waterskin held up on a stick, along +X
    m.lump((1.66, 0, -.13), (.13, .12, .24), 'Clay', (.115, .062, .034), 5, square=.9, rough=.07, n=18); m.log((1.70, 0, -.01), (1.77, 0, .045), .016, .012, 'Clay', (.09, .05, .03), 8); m.cord([(1.62, .02, .02), (1.66, -.02, .0), (1.70, .02, .02), (1.68, 0, -.02)], .006); m.write('Waterskin')
    m = K.Mesh(); old = np.array((.165, .130, .098))                                             # a cross. The one on it faces +Y with his back to the post; his wrists are at BEAM
    m.box((0, 0, 1.28), (.18, .16, 3.0), 'Wood', old, rough=.03); m.box((0, .02, 2.28), (2.02, .15, .15), 'Wood', old*1.12, roll=1, rough=.03); m.box((0, .15, .72), (.28, .16, .08), 'Wood', old*.8, rough=.02)
    for s in (-1, 1): [m.cord([(s*(.70+.018*k), .02+.10*math.cos(a), 2.28+.10*math.sin(a)) for a in np.linspace(0, 2*math.pi, 13)], .010) for k in range(4)]
    for k in range(3): m.cord([(.11*math.cos(a), .02+.11*math.sin(a), 2.20+.02*k) for a in np.linspace(0, 2*math.pi, 13)], .011)
    r = np.random.default_rng(5)
    for k in range(9): t = k*.7; q = r.uniform(.18, .36); m.lump((.28*math.cos(t), .26*math.sin(t), q*.25), (q*1.1, q, q*.9), 'Stone', (.10, .098, .092), 60+k, r.uniform(0, 180), .5, .1, 9)
    m.blocks.append(((-.10, -.10, -.2), (.10, .10, 2.7))); m.write('Cross')


def build():
    donkey(); load('DonkeyLoad', False); load('DonkeyPots', True); rest()


if __name__ == '__main__':
    build(); kit = json.loads((K.OUT/'kit.json').read_text()) | K.KIT; (K.OUT/'kit.json').write_text(json.dumps(kit)); print('CHECK', {n: k['triangles'] for n, k in K.KIT.items()})
