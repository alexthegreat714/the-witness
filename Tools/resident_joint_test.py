"""CPU-only regression check for the seven local resident and dialogue mesh banks.

Run with desktop Python after villagers.py, the clothing bake and face_bake.py.
Coordinates are centimetres in mesh space. No Unreal project writes or graphics device.
"""
import ast
import os
import pickle
import re
from math import sin, cos, tau
from pathlib import Path

os.environ.setdefault("OPENBLAS_NUM_THREADS", "1")
import numpy as np
import resident_joint as joint
import villagers as cast

TOOLS = Path(__file__).resolve().parent
SOURCE = TOOLS.parent / "Unreal/Source/Witness"
BAKED = TOOLS / "baked"


def load(path):
    with path.open("rb") as stream:
        return pickle.load(stream)


def mesh(bank):
    (points, _, tint, _), anim = bank
    channels = np.asarray(anim).transpose(1, 0, 2).reshape(len(points), -1)
    return np.asarray(points), channels, np.asarray(tint)


def yaw(a):
    return np.array([[cos(a), -sin(a), 0], [sin(a), cos(a), 0], [0, 0, 1]])


def spine(i, phase):
    # Sample the original spine(141) in harbor_people.pose, before its Fourier bake.
    x, y, h, size, role = cast.ROSTER[i]
    worker = role in ('haul', 'net')
    a = phase + 1.71*i
    lean = (10 if worker else 1) + (-.7, 1.3, 1., -2., 1.8, -1., -.6)[i]
    lean += (3.2 if worker else .9)*(sin(a) + .18*sin(2*a-.52))
    side = (-1.4, 1., -.6, 1.6, 1., -.5, 1.2)[i] + 1.42*sin(a-.6) + .54*sin(2*a+i)
    local = np.array([lean*55/61, side*91/95, 141+.44*cos(a+.4)*51/60])
    return size*(yaw(h) @ local) + [x, y, cast.g.ground(x, y)+.08]


def runtime_pivots():
    cpp = (SOURCE / "ResidentMotion.inl").read_text()
    pivots = cpp.split("Pivot[]=", 1)[1].split(";", 1)[0]
    result = np.array(ast.literal_eval(pivots.replace("{", "[").replace("}", "]")))
    assert result.shape == (7, 3)
    assert "SetCustomPrimitiveDataFloatArray(17," in cpp
    assert list(joint.inputs(lambda *a, **k: k['primitive_data_index'], {}).values()) == list(range(17, 36))
    for script in ("face_install", "footfall_materials"):
        source = (TOOLS / (script + ".py")).read_text()
        assert "joint.JOINT" in source and "TRANSFORMSOURCE_LOCAL" in source and "TRANSFORM_WORLD" in source
    assert "joint.resident(" in (TOOLS / "people_finish.py").read_text()
    return result


def shader_math():
    """Run the shared JOINT expression itself on float32 arrays, independently of the matrix oracle."""
    def smoothstep(a, b, x):
        w = np.clip((x-a)/(b-a), 0, 1)
        return w*w*(3-2*w)

    def float3(*items):
        return np.array(items, dtype=np.float32)

    def dot(x, y):
        return np.sum(x*y, axis=-1, keepdims=True)

    def lerp(a, b, t):
        return a + (b-a)*t

    def saturate(x):
        return np.clip(x, 0, 1)

    # Only the joint's scalar/vector arithmetic needs adapting. A trailing singleton
    # dimension broadcasts one scalar per vertex over all three Cartesian components.
    src = joint.JOINT.replace("float sy,cy,sp,cp;", "").replace("Bind.xyz", "Bind")
    src = re.sub(r"//[^\n]*","",src)
    src = re.sub(r"sincos\((\w+),(\w+),(\w+)\)", r"\2,\3=np.sin(\1),np.cos(\1)", src)
    src = re.sub(r"\bfloat3? +", "", src).replace(", sideways=", "; sideways=")
    src = src.replace(".z", "[:,2:3]").replace("return ", "out=")
    program = compile("\n".join(line.strip() for line in src.splitlines()), "resident_joint.JOINT", "exec")
    ops = dict(np=np, dot=dot, float3=float3, lerp=lerp, smoothstep=smoothstep, saturate=saturate)

    def run(points, pose, detail, controls):
        args = dict(zip(joint.CONTROL_NAMES, np.float32(controls), strict=True))
        args.update(Bind=np.float32(points), P=np.float32(pose), detailDelta=np.float32(detail))
        exec(program, ops, args)
        return args["out"]
    return run


def legacy_slip(eyes, face, headgear, h, neck, actor):
    # Originally the speaking face kept only the first harmonic and rotated with
    # the actor. Eyes and hair received both harmonics directly in world space.
    eye_p, eye_a, _ = eyes
    face_p, face_a, _ = face
    cap_p, cap_a, _ = headgear
    cap = cap_p[:, 2] > neck[2]+10
    assert cap.sum() > 100
    lateral = eye_p @ yaw(h)[:, 1]
    sign = lateral > lateral.mean()
    t = np.arange(80)*tau/80
    basis = np.stack((np.sin(t), np.cos(t), np.sin(2*t), np.cos(2*t)), axis=1)
    assert (eye_p[:, 2] > neck[2]+4).all()
    # Fit the legacy upper face, excluding the jaw. Project each eye and the
    # crown through this fit so legitimate arcs about the neck aren't drift.
    upper = face_p[:, 2] > eye_p[:, 2].mean()-2
    assert upper.sum() > 100
    center = face_p[upper].mean(0)
    relative = face_p[upper]-center
    shift = np.einsum("ai,nij->anj", basis[:, :2], face_a[upper, :6].reshape(-1, 2, 3))
    translation = shift.mean(1)
    u, _, vt = np.linalg.svd(relative.T @ (relative + shift-translation[:, None, :]))
    rotations = u @ vt
    assert (np.linalg.det(rotations) > .999).all()
    def drift(points, channels):
        p = points.mean(0)-center
        target = (p @ rotations-p+translation) @ actor.T
        original = basis @ channels.mean(0).reshape(4, 3)
        return np.linalg.norm(original-target, axis=1).max()

    eyes = max(drift(eye_p[side], eye_a[side]) for side in (sign, ~sign))
    return np.array([eyes, drift(cap_p[cap], cap_a[cap])])


def expression(i, name, channels, tint, weights):
    jaw, corner, lift, blink, rounded = weights
    delta = channels[:, 6:9]*jaw + channels[:, 9:12]*corner
    delta[:, 2] += channels[:, 12]*lift
    if name == cast.SKINS[i]:
        delta += (tint-128/255)*3*blink
        delta += rounded*(.57*channels[:, 13:14]*yaw(cast.ROSTER[i][2])[:, 0] - .56*channels[:, 9:12])
    return delta


def verify(i, pivot, dialogue, detail_bank, run):
    raw = load(BAKED / f"resident{i}.bin")
    raw["Residents_Cloth"] = load(TOOLS.parent / f"ArtSource/PeopleFinish/robe{i}.bin")
    sections = {name: mesh(data) for name, data in raw.items()}
    assert len(sections) == 6
    skin = cast.SKINS[i]
    for name in (skin, "Brow"):
        section = mesh(dialogue[f"Resident{i}_{name}"])
        reference = sections["Face_"+name]
        np.testing.assert_array_equal(section[1][:, :6], reference[1][:, :6])
        # The dialogue fit returns lips to neutral, changing some mouth vertices.
        assert np.max(np.abs(section[0]-reference[0])) < .4
        sections[name] = section

    h = cast.ROSTER[i][2]
    neck = np.mean([spine(i, t*tau/10) for t in range(10)], axis=0)
    np.testing.assert_allclose(neck, pivot, atol=.0001, rtol=0)
    crown = "Residents_Skin" if i in (1, 3, 5) else "Residents_Cloth"
    actors = [np.eye(3), .74*yaw(1.79), 1.12*yaw(-2.49)]
    old = np.array([legacy_slip(sections["Face_Iris"], sections[skin], sections[crown], h, neck, a)
                    for a in actors])
    assert (old[0] > .3).all() and (old[1:] > 1.).all(), old

    # The installed bank has a higher-resolution speaking surface and
    # separately encoded left/right globe offsets. Verify the two worker
    # collar corrections separately from the upper-face identity sculpt.
    for name in (skin, "Brow", "Face_Iris"):
        label = f"SM_Person{i}_Face_Iris" if name=="Face_Iris" else f"SM_Resident{i}_{name}_B"
        refined = mesh(detail_bank[label])
        before = sections[name]
        for channel in [0, 1] if name=="Face_Iris" else [0, 1, 2]:
            expected=before[channel]
            if name==skin and channel==0:
                from resident_likeness import sculpt
                from face_detail import seat_collar
                portrait=sculpt(i,expected)
                expected=seat_collar(i,expected,portrait)
                if i in (3,6):
                    height=cast.identity(i)[0][cast.HEAD[0],2]
                    np.testing.assert_array_equal(expected[height>=4],portrait[height>=4])
                    # Sample only the flared shoulder cut. The transition up
                    # to +4 cm includes the worker's forward-projecting chin.
                    rim=height < -1.
                    old_radius=np.linalg.norm(portrait[rim,:2]-neck[:2],axis=1)
                    new_radius=np.linalg.norm(expected[rim,:2]-neck[:2],axis=1)
                    assert new_radius.max()<old_radius.max()*.66 and new_radius.max()<10.
                else:
                    np.testing.assert_array_equal(expected,portrait)
            np.testing.assert_allclose(refined[channel][:len(before[0])], expected, atol=1e-6)
        if name == skin:
            assert len(refined[0]) > 2*len(before[0])
        sections[name] = refined

    worst = 0.
    max_expression = 0.
    count = 0
    for step in range(15):
        phase = step*tau/15
        amount = .16 + .72*(.5+.5*sin(phase))
        actor = actors[step % 3]
        turn, tilt = .235*cos(phase), .137*sin(phase)
        carry = amount*(spine(i, phase)-neck) + [0, 0, .15*sin(phase*.68)]
        reach = amount*np.array([sin(phase), cos(phase), sin(2*phase), cos(2*phase)])
        lean,shift,twist,roll = 2.8*sin(phase),2.2*cos(phase),.09*sin(phase),.055*cos(phase)
        control = [*reach, *pivot, *carry, turn, tilt, cos(h), sin(h), 0.,lean,shift,twist,roll]
        roll_x=np.array([[1.,0.,0.],[0.,cos(roll),-sin(roll)],[0.,sin(roll),cos(roll)]])
        torso=yaw(h+twist) @ roll_x @ yaw(-h)
        rot_y = np.array([[cos(tilt), 0, sin(tilt)], [0, 1, 0], [-sin(tilt), 0, cos(tilt)]])
        rotation = yaw(h+turn) @ rot_y @ yaw(-h)
        weights = (0.,)*5 if step < 3 else (.63, .21*cos(phase), .4, float(step % 3 == 0), .64)
        for name, (p, channels, tint) in sections.items():
            is_dialogue = name in (skin, "Brow")
            detail = expression(i, name, channels, tint, weights) if is_dialogue else np.zeros_like(p)
            if name == "Face_Iris":
                arm = (np.rint(tint*255)-128)*.02
                omega = np.array([sin(h)*.11*sin(phase), -cos(h)*.11*sin(phase), .16*cos(phase)])
                linear = np.cross(omega, arm)
                detail = linear+.5*np.cross(omega, linear)
                assert np.linalg.norm(detail, axis=1).max() < .55
                np.testing.assert_allclose(np.linalg.norm(arm+detail, axis=1),np.linalg.norm(arm,axis=1),atol=.0004)
            max_expression = max(max_expression, np.max(np.abs(detail)))
            harmonics = 2 if is_dialogue else 4
            pose = channels[:, :3*harmonics].reshape(-1, harmonics, 3)
            body = np.einsum("ijk,j->ik", pose, reach[:harmonics]) + detail
            offset = run(p, body, detail, control)
            # Pose neutral and talking vertices about the same anatomical pivot.
            # Check the entire collar blend and the unaffected torso as well.
            relative = p-neck
            target = (relative+detail) @ rotation.T + carry - relative
            w = np.clip((relative[:, 2:3]+4)/8, 0, 1)
            expected = body + w*w*(3-2*w)*(target-body)
            stance=np.clip((relative[:,2:3]+112)/108,0,1)
            ribs=np.clip((relative[:,2:3]+55)/45,0,1)
            expected += ribs*ribs*(3-2*ribs)*((relative+expected)@(torso.T-np.eye(3)))
            expected += stance*stance*(3-2*stance)*(yaw(h)@np.array([lean,shift,0.]))
            err = np.linalg.norm((offset-expected) @ actor.T, axis=1)
            worst = max(worst, err.max())
            count += len(p)
            if step == 3:
                # Market heads use skeletal rotation. Missing neck axis must leave them untouched.
                np.testing.assert_allclose(run(p, body, detail, [0]*19), body, atol=2e-5)
    assert max_expression > .1
    assert worst < .003, (i, worst)
    print(f"{i} {skin:10} {crown[10:]:5} | original eye/crown drift, mm "
          f"{old[0, 0]*10:5.1f}/{old[0, 1]*10:5.1f} (direct) "
          f"{old[:, 0].max()*10:5.1f}/{old[:, 1].max()*10:5.1f} (worst) "
          f"| max joint error {worst*10:.5f} mm", flush=True)
    return count, worst


def main():
    run = shader_math()
    dialogue = load(BAKED / "dialogue_faces.bin")
    detail_bank = load(BAKED / "face_detail.bin")
    results = [verify(i, pivot, dialogue, detail_bank, run) for i, pivot in enumerate(runtime_pivots())]
    print(f"PASS 7 residents + 14 dialogue sections, 3 instance transforms, "
          f"{sum(n for n, _ in results):,} vertex poses, worst error {max(e for _, e in results)*10:.5f} mm")


if __name__ == "__main__":
    main()
