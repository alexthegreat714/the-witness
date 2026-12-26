"""The extra moves and dyes Missions 2 and 3 need: running, riding, sitting, a blow, being hit and falling, and the soldiers' red wool.

Run through run_shore.py after villager_install.py. Writes to /Game/FirstCatch/Villagers and touches nothing already there.
"""
import math
import sys
from pathlib import Path
import unreal as u
sys.path.insert(0, str(Path(__file__).resolve().parent))
import villager_pose as V

text = (Path(__file__).resolve().parent/'villager_install.py').read_text()
exec(text[text.index('import json'):text.index("only = next(")].replace('Path(__file__).resolve().parents[1]', f'Path({str(Path(__file__).resolve().parents[1])!r})'))
MANNY = '/Game/Characters/Mannequins/Anims/'
BLOWS = dict(Punch='Unarmed/Attack/MM_Attack_01', Hit='Rifle/HitReact/MM_HitReact_Front_Med_01', Fall='Death/MM_Death_Front_01')
WANT = dict(Salter=('Run', 'Punch', 'Hit', 'Fall', 'Sit'), Clerk=('Run', 'Ride', 'Punch', 'Hit', 'Sit'), Cook=('Run', 'Ride', 'Sit'), Miriam=('Run', 'Sit'), Widow=('Sit',))
V.CLIPS['Run'] = 'AS_MH_Neutral_Run_Loop_F'
MU = u.MathLibrary


# Which joints turn, about which axis, how far; and which of them are mirrored on the right.
SEATS = dict(Ride=(('thigh', 0, 58, 0), ('thigh', 2, -24, 1), ('calf', 0, -50, 0), ('upperarm', 0, 24, 0), ('lowerarm', 0, 48, 0), ('lowerarm', 2, 16, 1)),
             Sit=(('thigh', 0, 80, 0), ('thigh', 2, -9, 1), ('calf', 0, -78, 0), ('upperarm', 0, 22, 0), ('lowerarm', 0, 46, 0), ('lowerarm', 2, 14, 1)))


class Seat(V.Clip):
    """Sitting a horse with no stirrups, thighs forward and apart, shins hanging, hands at the reins; or sitting on a stool."""
    def __init__(self, name, body, bones):
        super().__init__('Idle', body, bones)
        self.turns = SEATS[name]; self.level = name == 'Sit'
        for root in ('thigh_l', 'thigh_r', 'calf_l', 'calf_r'):
            inside = {self.names.index(root)}
            for i, p in enumerate(self.parent):
                if p in inside: inside.add(i)
            self.under[root] = sorted(inside)

    def world(self, t):
        w = super().world(t)
        def swing(root, axis, angle):
            h = math.radians(angle)/2; s = [0, 0, 0]; s[axis] = math.sin(h); turn = u.Quat(*s, math.cos(h)); pivot = w[self.names.index(root)].translation
            for i in self.under[root]: w[i] = u.Transform(pivot+turn.rotate_vector(w[i].translation-pivot), (turn*w[i].rotation).rotator(), w[i].scale3d)
        for side, s in (('l', 1), ('r', -1)):
            for joint, axis, angle, mirrored in self.turns: swing(f'{joint}_{side}', axis, angle*(s if mirrored else 1))
        if self.level:
            # A standing man rests on one hip. Sitting, his thighs are level and his shins hang straight.
            for side in 'lr':
                i, j, k = (self.names.index(f'{b}_{side}') for b in ('thigh', 'calf', 'foot')); out = math.copysign(.24, w[i].translation.x)
                for root, end, aim in ((i, j, (out, .97, -.10)), (j, k, (0, -.06, -1))):
                    pivot = w[root].translation; a = w[end].translation-pivot; a = a/a.length(); b = u.Vector(*aim); b = b/b.length(); n = a.cross(b)
                    if n.length() < 1e-4: continue
                    h = math.atan2(n.length(), a.dot(b))/2; n = n/n.length()*math.sin(h); turn = u.Quat(n.x, n.y, n.z, math.cos(h))
                    for q in self.under[self.names[root]]: w[q] = u.Transform(pivot+turn.rotate_vector(w[q].translation-pivot), (turn*w[q].rotation).rotator(), w[q].scale3d)
        return w


class Blow(V.Clip):
    """A move recorded on the engine's own mannequin, whose joints carry the same names and axes."""
    def __init__(self, name, body, bones):
        super().__init__('Idle', body, bones)
        self.rest = V.Clip.local(self, 0)
        self.move = u.load_asset(MANNY+BLOWS[name]); self.length = self.move.get_play_length()
        self.how = u.AnimPoseEvaluationOptions(); self.how.optional_skeletal_mesh = u.load_asset('/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple')
        pose = u.AnimPoseExtensions.get_anim_pose_at_time(self.move, 0, self.how)
        self.shared = {str(n) for n in u.AnimPoseExtensions.get_bone_names(pose)}
        self.high = self.rest[self.names.index('pelvis')].translation.z/u.AnimPoseExtensions.get_ref_bone_pose(pose, 'pelvis', u.AnimPoseSpaces.LOCAL).translation.z

    def local(self, t):
        pose = u.AnimPoseExtensions.get_anim_pose_at_time(self.move, min(t, self.length-1e-4), self.how); out = []
        for name, rest in zip(self.names, self.rest):
            if name not in self.shared or name == 'root': out.append(rest); continue
            b = u.AnimPoseExtensions.get_bone_pose(pose, name, u.AnimPoseSpaces.LOCAL)
            out.append(u.Transform(b.translation*self.high if name == 'pelvis' else rest.translation, b.rotation.rotator(), rest.scale3d))
        return out


Plain = Clip
Clip = lambda name, body, bones: (Seat if name in SEATS else Blow if name in BLOWS else Plain)(name, body, bones)
ONLY = next((a.split('=')[1] for a in u.SystemLibrary.get_command_line().split() if a.startswith('-WitnessRole=')), None)      # --role=Widow makes hers alone
for NAME, moves in WANT.items():
    if ONLY not in (None, NAME): continue
    body = u.load_asset(f'/Game/MetaHumans/{NAME}/Body/SKM_{NAME}_BodyMesh'); assert body, NAME
    for move in moves: clip(move)
crh, normal = [u.load_asset(f'{OUT}/T_{t}') for t in ('linen_crh', 'linen_normal')]
DUST = (.27, .19, .115)
for name, wool, stripe in (('Soldier', (.27, .035, .022), (.12, .02, .015)), ('Phoebus', (.10, .19, .17), (.40, .32, .18)), ('Neighbor', (.40, .27, .10), (.16, .09, .04)), ('Tamar', (.44, .16, .10), (.52, .42, .26)), ('Pedaiah', (.085, .055, .135), (.42, .30, .10))):
    if not ONLY: cloth(f'M_{name}Linen', crh, normal, wool, stripe, DUST, 1.)
b = u.load_asset('/Game/MetaHumans/Salter/Body/SKM_Salter_BodyMesh')
u.log('CHECK moves and dyes installed')
