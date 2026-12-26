"""Act 2's poses: walking and standing with a load held in front in both hands, and kneeling.

Run through run_shore.py after villager_act1.py. Writes to /Game/FirstCatch/Villagers and touches nothing already there.
"""
from pathlib import Path
whole = (Path(__file__).resolve().parent/'villager_moves.py').read_text()
exec(whole[:whole.index('\nPlain = Clip')])


class Posed(V.Clip):
    """A move with some joints led somewhere else. The people face +Y."""
    def __init__(self, base, body, bones, roots):
        super().__init__(base, body, bones)
        for root in roots:
            inside = {self.names.index(root)}
            for i, p in enumerate(self.parent):
                if p in inside: inside.add(i)
            self.under[root] = sorted(inside)

    def about(self, w, root, axis, angle):
        n = axis/axis.length()*math.sin(angle/2); turn = u.Quat(n.x, n.y, n.z, math.cos(angle/2)); pivot = w[self.names.index(root)].translation
        for i in self.under[root]: w[i] = u.Transform(pivot+turn.rotate_vector(w[i].translation-pivot), (turn*w[i].rotation).rotator(), w[i].scale3d)

    def swing(self, w, root, a, b):
        a, b = a/a.length(), b/b.length(); n = a.cross(b)
        if n.length() > 1e-4: self.about(w, root, n, math.atan2(n.length(), a.dot(b)))


class Load(Posed):
    """Both hands under something held against the belly, leaning back a little from its weight."""
    FINGERS = [f'{f}_0{k}_{s}' for f in ('index', 'middle', 'ring', 'pinky') for k in (1, 2, 3) for s in 'lr']

    def __init__(self, base, body, bones): super().__init__(base, body, bones, ['spine_01', 'neck_01', 'upperarm_l', 'upperarm_r', 'lowerarm_l', 'lowerarm_r', 'hand_l', 'hand_r']+self.FINGERS)

    def world(self, t):
        w = super().world(t); at = lambda n: w[self.names.index(n)].translation; unit = lambda v: v/v.length(); X = u.Vector(1, 0, 0)
        self.about(w, 'spine_01', X, math.radians(5)); self.about(w, 'neck_01', X, math.radians(-7))
        hips = at('pelvis'); chest = at('spine_03')
        for side in 'lr':
            k = 1 if at(f'upperarm_{side}').x > 0 else -1; grip = u.Vector(chest.x*.5+k*17, hips.y+33, hips.z+7)
            a, b, c = (at(f'{n}_{side}') for n in ('upperarm', 'lowerarm', 'hand')); one, two = (b-a).length(), (c-b).length()
            to = grip-u.Vector(0, 6, 0)-a; far = min(to.length(), (one+two)*.99); d = unit(to)
            along = (one*one-two*two+far*far)/(2*far); high = math.sqrt(max(0, one*one-along*along)); down = u.Vector(k*.45, -.75, -.6); down = unit(down-d*down.dot(d))
            self.swing(w, f'upperarm_{side}', b-a, d*along+down*high); self.swing(w, f'lowerarm_{side}', at(f'hand_{side}')-at(f'lowerarm_{side}'), a+d*far-at(f'lowerarm_{side}'))
            # Palms up and in, the forefinger outward.
            arm = unit(at(f'hand_{side}')-at(f'lowerarm_{side}')); flat = lambda v: unit(v-arm*v.dot(arm)); across = lambda: at(f'index_01_{side}')-at(f'pinky_01_{side}'); want = u.Vector(k*.75, 0, .66)
            p, q = flat(across()), flat(want); self.about(w, f'lowerarm_{side}', arm, .5*math.atan2(p.cross(q).dot(arm), p.dot(q)))
            self.swing(w, f'hand_{side}', at(f'middle_01_{side}')-at(f'hand_{side}'), u.Vector(-k*.38, .90, -.10)); ahead = unit(at(f'middle_01_{side}')-at(f'hand_{side}')); p = across(); p = unit(p-ahead*p.dot(ahead)); q = unit(want-ahead*want.dot(ahead))
            self.about(w, f'hand_{side}', ahead, math.atan2(p.cross(q).dot(ahead), p.dot(q)))
            curl = unit(at(f'index_01_{side}')-at(f'pinky_01_{side}'))*k
            for f in ('index', 'middle', 'ring', 'pinky'):
                for n, angle in ((1, 14), (2, 26), (3, 20)): self.about(w, f'{f}_0{n}_{side}', curl, math.radians(angle))
        return w


class Kneel(Posed):
    """Down on both knees, sitting back a little toward the heels, hands on the thighs."""
    AIM = (('thigh', 'calf', (.16, .62, -.77)), ('calf', 'foot', (.02, -.995, -.06)), ('upperarm', 'lowerarm', (.20, .30, -.93)), ('lowerarm', 'hand', (-.16, .86, -.48)))

    def __init__(self, base, body, bones): super().__init__('Idle', body, bones, [f'{a}_{s}' for a, *_ in self.AIM for s in 'lr']+['foot_l', 'foot_r', 'spine_01', 'neck_01'])

    def world(self, t):
        w = super().world(t); at = lambda n: w[self.names.index(n)].translation
        for a, b, aim in self.AIM:
            for side in 'lr': s = 1 if at(f'upperarm_{side}').x > 0 else -1; self.swing(w, f'{a}_{side}', at(f'{b}_{side}')-at(f'{a}_{side}'), u.Vector(aim[0]*s, aim[1], aim[2]))
        for side in 'lr': self.swing(w, f'foot_{side}', at(f'ball_{side}')-at(f'foot_{side}'), u.Vector(0, -.97, -.22))
        self.about(w, 'spine_01', u.Vector(1, 0, 0), math.radians(-9)); self.about(w, 'neck_01', u.Vector(1, 0, 0), math.radians(-12)); return w


Clip = lambda name, body, bones: Kneel(name, body, bones) if name == 'Kneel' else Load(dict(Carry='Walk', Hold='Idle')[name], body, bones)
for NAME in ('Salter', 'Clerk', 'Cook', 'Miriam', 'Widow'):
    body = u.load_asset(f'/Game/MetaHumans/{NAME}/Body/SKM_{NAME}_BodyMesh'); assert body, NAME
    for move in ('Carry', 'Hold', 'Kneel'):
        clip(move); b = u.load_asset(f'{OUT}/A_{NAME}_{move}'); pose = u.AnimPoseExtensions.get_anim_pose_at_time(b, .1, u.AnimPoseEvaluationOptions()); at = lambda n: u.AnimPoseExtensions.get_bone_pose(pose, n, u.AnimPoseSpaces.WORLD).translation
        print('CHECK', NAME, move, {n: [round(v) for v in at(n).to_tuple()] for n in ('head', 'hand_l', 'hand_r', 'calf_l', 'foot_l', 'ball_l')})
u.log('CHECK Act 2 poses installed')
