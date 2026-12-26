"""Act 1's poses and dyes: the men on the hill outside Tiberias, and cloth for Menahem, his men, Avner, Igal, Dositheos, Yair, Gedaliah, the elders, the smugglers and the lepers.

Run through run_shore.py after villager_moves.py. Writes to /Game/FirstCatch/Villagers and touches nothing already there.
"""
from pathlib import Path
whole = (Path(__file__).resolve().parent/'villager_moves.py').read_text()
exec(whole[:whole.index('\nPlain = Clip')])


class Hang(V.Clip):
    """Arms out along a beam a little above the shoulders, head down, knees given way."""
    AIM = (('thigh', 'calf', (.10, .30, -.95)), ('calf', 'foot', (.0, -.34, -.94)), ('upperarm', 'lowerarm', (.955, -.06, .29)), ('lowerarm', 'hand', (.93, -.05, .36)))

    def __init__(self, name, body, bones):
        super().__init__('Idle', body, bones)
        for root in [f'{a}_{s}' for a, *_ in self.AIM for s in 'lr']+['neck_01', 'spine_03']:
            inside = {self.names.index(root)}
            for i, p in enumerate(self.parent):
                if p in inside: inside.add(i)
            self.under[root] = sorted(inside)

    def world(self, t):
        w = super().world(t)
        def about(root, turn):
            pivot = w[self.names.index(root)].translation
            for i in self.under[root]: w[i] = u.Transform(pivot+turn.rotate_vector(w[i].translation-pivot), (turn*w[i].rotation).rotator(), w[i].scale3d)
        def nod(root, angle): h = math.radians(angle)/2; about(root, u.Quat(math.sin(h), 0, 0, math.cos(h)))
        breath = math.sin(2*math.pi*t/self.length)
        nod('spine_03', -7-1.5*breath); nod('neck_01', -34+2*breath)
        for a, b, aim in self.AIM:
            for side in 'lr':
                i, j = self.names.index(f'{a}_{side}'), self.names.index(f'{b}_{side}'); s = 1 if w[self.names.index(f'upperarm_{side}')].translation.x > 0 else -1
                p = w[j].translation-w[i].translation; p = p/p.length(); q = u.Vector(aim[0]*s, aim[1], aim[2]); q = q/q.length(); n = p.cross(q)
                if n.length() < 1e-4: continue
                h = math.atan2(n.length(), p.dot(q))/2; n = n/n.length()*math.sin(h); about(f'{a}_{side}', u.Quat(n.x, n.y, n.z, math.cos(h)))
        return w



class Row(Seat):
    """Seated, facing aft, with both hands on the one long oar of NoQuestionsAsked.cpp. The game sets the time in it by the stroke."""
    def __init__(self, name, body, bones):
        super().__init__('Sit', body, bones); self.length = 2.4
        fingers = [f'{f}_0{k}_{s}' for f in ('index', 'middle', 'ring', 'pinky') for k in (1, 2, 3) for s in 'lr']
        for root in ['spine_01', 'neck_01', 'hand_l', 'hand_r']+fingers:
            inside = {self.names.index(root)}
            for i, p in enumerate(self.parent):
                if p in inside: inside.add(i)
            self.under[root] = sorted(inside)

    def world(self, t):
        w = super().world(0); s = 2*math.pi*t/self.length; at = lambda n: w[self.names.index(n)].translation
        unit = lambda v: v/v.length()
        def about(root, axis, angle):
            h = angle/2; n = unit(axis)*math.sin(h); turn = u.Quat(n.x, n.y, n.z, math.cos(h)); pivot = at(root)
            for i in self.under[root]: w[i] = u.Transform(pivot+turn.rotate_vector(w[i].translation-pivot), (turn*w[i].rotation).rotator(), w[i].scale3d)
        def swing(root, a, b):
            a, b = unit(a), unit(b); n = a.cross(b)
            if n.length() > 1e-4: about(root, n, math.atan2(n.length(), a.dot(b)))
        X = u.Vector(1, 0, 0); lean = math.radians(17-17*math.sin(s)); about('spine_01', X, -lean); about('neck_01', X, lean*.75)
        dip, sweep = math.radians(9.5+4.5*math.cos(s)), math.radians(-7*math.sin(s))
        for side, k in (('l', 1), ('r', -1)):
            g = 140-k*14; grip = u.Vector(134-g*math.cos(dip)*math.cos(sweep), 34+g*math.cos(dip)*math.sin(sweep), 63.2+g*math.sin(dip))
            a, b, c = (at(f'{n}_{side}') for n in ('upperarm', 'lowerarm', 'hand')); one, two = (b-a).length(), (c-b).length()
            to = grip+u.Vector(0, -8.5, 3.6)-a; far = min(to.length(), (one+two)*.995); d = unit(to)
            along = (one*one-two*two+far*far)/(2*far); high = math.sqrt(max(0, one*one-along*along)); down = u.Vector(k*.55, -.25, -1); down = unit(down-d*down.dot(d))
            swing(f'upperarm_{side}', b-a, d*along+down*high); swing(f'lowerarm_{side}', at(f'hand_{side}')-at(f'lowerarm_{side}'), a+d*far-at(f'lowerarm_{side}'))
            # Palms down on the wood: half the turn in the forearm, the rest at the wrist.
            arm = unit(at(f'hand_{side}')-at(f'lowerarm_{side}')); flat = lambda v: unit(v-arm*v.dot(arm)); across = lambda: at(f'index_01_{side}')-at(f'pinky_01_{side}'); want = u.Vector(-k, 0, 0)
            p, q = flat(across()), flat(want); about(f'lowerarm_{side}', arm, .5*math.atan2(p.cross(q).dot(arm), p.dot(q)))
            swing(f'hand_{side}', at(f'middle_01_{side}')-at(f'hand_{side}'), u.Vector(0, .97, -.24)); ahead = unit(at(f'middle_01_{side}')-at(f'hand_{side}')); p = across(); p = unit(p-ahead*p.dot(ahead)); q = unit(want-ahead*want.dot(ahead))
            about(f'hand_{side}', ahead, math.atan2(p.cross(q).dot(ahead), p.dot(q)))
            for f in ('index', 'middle', 'ring', 'pinky'):
                for n, angle in ((1, 38), (2, 52), (3, 28)): about(f'{f}_0{n}_{side}', X, -math.radians(angle))
            self.miss = max(getattr(self, 'miss', 0), (at(f'hand_{side}')-a-to).length())
        if t > self.length-.02: print('CHECK Row misses the oar by', round(self.miss, 1), 'cm')
        return w


Clip = lambda name, body, bones: (Row if name == 'Row' else Hang)(name, body, bones)
for NAME in ('Salter', 'Clerk', 'Cook'):
    body = u.load_asset(f'/Game/MetaHumans/{NAME}/Body/SKM_{NAME}_BodyMesh'); assert body, NAME
    clip('Hang')
    if NAME == 'Clerk': clip('Row')
    b = u.load_asset(f'{OUT}/A_{NAME}_Hang'); how = u.AnimPoseEvaluationOptions(); pose = u.AnimPoseExtensions.get_anim_pose_at_time(b, .1, how); at = lambda n: u.AnimPoseExtensions.get_bone_pose(pose, n, u.AnimPoseSpaces.WORLD).translation
    print('CHECK', NAME, {n: [round(v) for v in at(n).to_tuple()] for n in ('head', 'hand_l', 'hand_r', 'foot_l', 'calf_l')})
crh, normal = [u.load_asset(f'{OUT}/T_{t}') for t in ('linen_crh', 'linen_normal')]
DUST = (.27, .19, .115)
for name, wool, stripe in (('Menahem', (.075, .062, .052), (.035, .028, .024)), ('Rebel', (.155, .115, .070), (.07, .05, .035)), ('Avner', (.37, .33, .26), (.22, .18, .12)), ('Igal', (.10, .13, .27), (.20, .06, .16)), ('Dositheos', (.21, .028, .045), (.42, .30, .10)), ('Yair', (.47, .45, .40), (.09, .13, .30)), ('Gedaliah', (.20, .17, .12), (.13, .05, .035)), ('Yoezer', (.40, .37, .31), (.05, .07, .16)), ('Zakkai', (.25, .165, .105), (.13, .085, .06)), ('Elder', (.30, .25, .20), (.16, .045, .04)), ('Gidon', (.105, .115, .085), (.05, .045, .035)), ('Pallu', (.21, .13, .085), (.08, .05, .04)), ('Zimri', (.025, .105, .150), (.52, .42, .20)), ('Slave', (.33, .28, .20), (.24, .20, .15)), ('Yose', (.235, .205, .165), (.15, .13, .105)), ('Eliab', (.150, .130, .110), (.09, .078, .066)), ('Rags', (.275, .245, .205), (.19, .165, .14))):
    cloth(f'M_{name}Linen', crh, normal, wool, stripe, DUST, 1.)
u.log('CHECK Act 1 poses and dyes installed')
