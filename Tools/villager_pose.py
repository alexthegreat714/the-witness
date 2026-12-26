"""The recorded clips with the arms brought in to hang at the sides. Used inside the editor."""
import math
import unreal as u

ANIM = '/MetaHumanCharacter/Optional/Animation/UEFNAnimPreset/Locomotion/'
CLIPS = {'Idle': 'AS_MH_Neutral_Stand_Idle_Loop', 'Walk': 'AS_MH_Neutral_Walk_Loop_F'}
# Degrees from the side for the upper arm and the forearm, and how much of the recorded
# swing outward stays. His shoulders and forearms sit wider in the game than in the clip.
REST, FORE, KEEP = 5., -6., .3


def spin(q, p, pivot, angle):
    """Turn a place and rotation about the forward axis through a joint."""
    s, c = math.sin(angle/2), math.cos(angle/2)
    d = p-pivot
    ca, sa = math.cos(angle), math.sin(angle)
    return u.Quat(0, s, 0, c)*q, pivot+u.Vector(d.x*ca+d.z*sa, d.y, d.z*ca-d.x*sa)


class Clip:
    def __init__(self, name, body, bones):
        self.seq = u.load_asset(ANIM+CLIPS[name])
        self.length = self.seq.get_play_length()
        self.names = [str(b.name) for b in bones]
        self.parent = [b.parent_index for b in bones]
        self.options = u.AnimPoseEvaluationOptions()
        self.options.optional_skeletal_mesh = body
        self.options.should_retarget = True
        self.under = {}
        for root in ('upperarm_l', 'upperarm_r', 'lowerarm_l', 'lowerarm_r'):
            inside = {self.names.index(root)}
            for i, p in enumerate(self.parent):
                if p in inside:
                    inside.add(i)
            self.under[root] = sorted(inside)

    def world(self, t):
        pose = u.AnimPoseExtensions.get_anim_pose_at_time(self.seq, min(t, self.length-1e-4), self.options)
        w = [u.AnimPoseExtensions.get_bone_pose(pose, n, u.AnimPoseSpaces.WORLD) for n in self.names]
        q, p = [x.rotation for x in w], [x.translation for x in w]
        for side, sign in (('l', 1), ('r', -1)):
            a, b = self.names.index('upperarm_'+side), self.names.index('lowerarm_'+side)
            d = p[b]-p[a]
            out = math.degrees(math.atan2(sign*d.x, -d.z))
            turn = math.radians(max(0., out-REST)*(1-KEEP))*sign
            pivot = p[a]
            for i in self.under['upperarm_'+side]:
                q[i], p[i] = spin(q[i], p[i], pivot, turn)
            pivot, d = p[b], p[self.names.index('hand_'+side)]-p[b]
            out = math.degrees(math.atan2(sign*d.x, max(1., -d.z)))
            turn = math.radians(max(0., out-FORE)*(1-KEEP))*sign
            for i in self.under['lowerarm_'+side]:
                q[i], p[i] = spin(q[i], p[i], pivot, turn)
        return [u.Transform(p[i], q[i].rotator(), w[i].scale3d) for i in range(len(w))]

    def local(self, t):
        w = self.world(t)
        return [x if p < 0 else u.MathLibrary.make_relative_transform(x, w[p]) for x, p in zip(w, self.parent)]
