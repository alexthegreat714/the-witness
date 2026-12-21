"""Bake two clenched forearms in the player's original bind space.
Desktop Python first. Then run_shore.py rider_hands.py in a null-renderer commandlet.
"""
from pathlib import Path
import sys, pickle
ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT/'Tools'))
DATA = ROOT/'Unreal/Saved/Riding/Grips.bin'


def bake():
    import numpy as np
    import market_people as m
    from villagers import arm, SKIN, SKINS
    person = 4
    style = m.STYLES[person]
    joints, wrists, palms = m.rig(person)
    grips = {}
    for i, side in enumerate((-1, 1)):
        shoulder, elbow, wrist = joints[3+i], joints[5+i], wrists[i]
        # A slightly softer index and a closed ring finger. Thumb rests at the
        # forefinger. Keep the neutral forearm's UVs and elbow join unchanged.
        def lower(curl):
            with m.collect() as section:
                point = arm(style, side, shoulder, elbow, wrist, m.LINEN[person], m.TRIM[person],
                            SKIN[style], False, False, 4.2, grip_override=curl)
            assert np.allclose(point, palms[i])
            return m.split_arm(section['Hands_'+SKINS[style]], shoulder, elbow, wrist)[1]
        rest = lower(None)
        grip = lower([1.50, 1.31, 1.28, 1.24, 1.08])
        p, q = np.asarray(rest[0]), np.asarray(grip[0])
        assert p.shape == q.shape and np.array_equal(rest[3],grip[3])
        shift = np.linalg.norm(q-p, axis=1)
        assert shift[np.linalg.norm(p-elbow,axis=1)<18].max()<1.e-5
        assert (shift>1.).sum()>80 and 4 < shift.max() < 20
        grips['LR'[i]] = m.pack(person,'Fore'+'LR'[i],SKINS[style],grip)
        print('Grip',side,len(p),'vertices,',int((shift>1.).sum()),'finger vertices moved')
    DATA.parent.mkdir(parents=True,exist_ok=True)
    DATA.write_bytes(pickle.dumps(grips,protocol=4))


def install(u):
    import galilee_build as b
    mat = u.load_asset('/Game/FirstCatch/Finish/People/Surfaces/M_Young')
    assert mat
    for key,(data,animation) in pickle.loads(DATA.read_bytes()).items():
        tag = 'RiderGrip'+key
        path = '/Game/FirstCatch/Market/Meshes/SM_'+tag
        if b.lib.does_asset_exist(path):
            sm = u.load_asset(path)
            assert sm and sm.get_material(0)==mat
            buffers = u.GeometryScriptSimpleMeshBuffers()
            buffers.vertices = [u.Vector(*p) for p in data[0]]
            buffers.uv0 = buffers.uv1 = [u.Vector2D(*v) for v in data[1]]
            for j,channel in enumerate(animation):
                setattr(buffers,'uv'+str(j+2),[u.Vector2D(*v) for v in channel])
            buffers.vertex_colors = [u.LinearColor(*c,1) for c in data[2]]
            buffers.triangles = [u.IntVector(*t) for t in data[3]]
            dyn = u.DynamicMesh()
            dyn.append_buffers_to_mesh(buffers)
            opts = u.GeometryScriptCopyMeshToAssetOptions()
            opts.enable_recompute_normals = opts.enable_recompute_tangents = True
            result = u.GeometryScript_AssetUtils.copy_mesh_to_static_mesh(dyn,sm,opts,u.GeometryScriptMeshWriteLOD())
            assert 'SUCCESS' in str(result).upper(),result
        else:
            sm = b.mesh(tag, data, path, animation)
        sm.set_material(0,mat)
        assert b.lib.save_loaded_asset(sm,False)
        u.log('CHECK baked '+tag+' with original player elbow and material')


if __name__=='__main__':
    try:
        import unreal
    except ImportError:
        bake()
    else:
        install(unreal)
