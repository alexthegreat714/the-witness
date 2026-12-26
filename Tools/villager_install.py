"""Install the villager's outfit and recorded motion as game assets in /Game/FirstCatch/Villagers.

Run through run_shore.py after villager_drape.py and villager_weave.py.
"""
import json
import sys
from pathlib import Path
import unreal as u
sys.path.insert(0, str(Path(__file__).resolve().parent))
from villager_pose import Clip, CLIPS

GAME = Path(__file__).resolve().parents[1]
SRC = GAME/'ArtSource/Villager'
OUT = '/Game/FirstCatch/Villagers'
lib = u.EditorAssetLibrary
tools = u.AssetToolsHelpers.get_asset_tools()
mel = u.MaterialEditingLibrary
MP = u.MaterialProperty
NAME = next((a.split('=')[1] for a in u.SystemLibrary.get_command_line().split() if a.lower().startswith('-witnessrole=')), 'Salter')


def fresh(name):
    path = OUT+'/'+name
    if lib.does_asset_exist(path):
        assert lib.delete_asset(path), path
    return path


def picture(name, normal):
    t = u.AssetImportTask()
    t.filename, t.destination_path, t.destination_name = str(SRC/(name+'.png')), OUT, 'T_'+name
    t.automated = t.replace_existing = t.save = True
    tools.import_asset_tasks([t])
    a = u.load_asset(f'{OUT}/T_{name}')
    a.set_editor_property('srgb', False)
    a.set_editor_property('compression_settings', u.TextureCompressionSettings.TC_NORMALMAP if normal else u.TextureCompressionSettings.TC_MASKS)
    lib.save_loaded_asset(a, False)
    return a


def cloth(name, crh, normal, base, stripe, dust, tile):
    fresh(name)
    m = tools.create_asset(name, OUT, u.Material, u.MaterialFactoryNew())
    m.set_editor_property('two_sided', True)
    m.set_editor_property('used_with_skeletal_mesh', True)
    m.set_editor_property('used_with_morph_targets', True)

    def node(cls, **kw):
        e = mel.create_material_expression(m, cls)
        for k, v in kw.items():
            e.set_editor_property(k, v)
        return e

    def join(a, out, b, into):
        assert mel.connect_material_expressions(a, out, b, into), (name, out, into)

    def colour(c):
        return node(u.MaterialExpressionConstant3Vector, constant=u.LinearColor(*c, 1))

    uv = node(u.MaterialExpressionTextureCoordinate, u_tiling=tile, v_tiling=tile)
    tex = node(u.MaterialExpressionTextureSample, texture=crh, sampler_type=u.MaterialSamplerType.SAMPLERTYPE_MASKS)
    nrm = node(u.MaterialExpressionTextureSample, texture=normal, sampler_type=u.MaterialSamplerType.SAMPLERTYPE_NORMAL)
    join(uv, '', tex, 'UVs')
    join(uv, '', nrm, 'UVs')
    paint = node(u.MaterialExpressionVertexColor)
    one = node(u.MaterialExpressionLinearInterpolate)
    join(colour(base), '', one, 'A'); join(colour(stripe), '', one, 'B'); join(paint, 'R', one, 'Alpha')
    two = node(u.MaterialExpressionLinearInterpolate)
    amount = node(u.MaterialExpressionMultiply, const_b=.6)
    join(paint, 'G', amount, 'A')
    join(one, '', two, 'A'); join(colour(dust), '', two, 'B'); join(amount, '', two, 'Alpha')
    dyed = node(u.MaterialExpressionMultiply)
    join(two, '', dyed, 'A'); join(tex, 'R', dyed, 'B')
    assert mel.connect_material_property(dyed, '', MP.MP_BASE_COLOR)
    assert mel.connect_material_property(tex, 'G', MP.MP_ROUGHNESS)
    assert mel.connect_material_property(nrm, 'RGB', MP.MP_NORMAL)
    assert mel.connect_material_property(node(u.MaterialExpressionConstant, r=.25), '', MP.MP_SPECULAR)
    lib.save_loaded_asset(m, False)
    return m


def garment(part, data, order, material, steps=(), names=()):
    path = fresh(f'SKM_{NAME}_{part}')
    b = u.GeometryScriptSimpleMeshBuffers()
    b.vertices = [u.Vector(*p) for p in data['points']]
    b.uv0 = [u.Vector2D(*p) for p in data['uv']]
    b.vertex_colors = [u.LinearColor(*c, 1) for c in data['color'] or [(0, 0, 0)]*len(data['points'])]
    b.triangles = [u.IntVector(*t) for t in data['faces']]
    mesh = u.DynamicMesh()
    mesh.append_buffers_to_mesh(b)
    source = u.DynamicMesh()
    lod = u.GeometryScriptMeshReadLOD()
    lod.lod_type, lod.lod_index = u.GeometryScriptLODType.SOURCE_MODEL, 0
    u.GeometryScript_AssetUtils.copy_mesh_from_skeletal_mesh(body, source, u.GeometryScriptCopyMeshFromAssetOptions(), lod)
    W = u.GeometryScript_BoneWeights
    W.copy_bones_from_mesh(source, mesh)
    W.mesh_create_bone_weights(mesh, True)
    found = W.get_all_bones_info(mesh)
    found = found[-1] if isinstance(found, tuple) else found
    assert [str(x.name) for x in found] == order, 'bone order'
    for i, row in enumerate(data['weights']):
        w = []
        for bone, value in row:
            g = u.GeometryScriptBoneWeight()
            g.bone_index, g.weight = bone, value
            w.append(g)
        W.set_vertex_bone_weights(mesh, i, w)
    o = u.GeometryScriptCreateNewSkeletalMeshAssetOptions()
    o.enable_recompute_normals = o.enable_recompute_tangents = True
    o.materials = {u.Name('Cloth'): material}
    # The bind pose has to be this body's own, not the shared skeleton's.
    o.use_mesh_bone_proportions = True
    result = u.GeometryScript_NewAssetUtils.create_new_skeletal_mesh_asset_from_mesh(mesh, body.skeleton, path, o)
    made = u.load_asset(path)
    assert made, result
    for k, shape in enumerate(steps):
        mesh.set_all_mesh_vertex_positions(u.GeometryScript_List.convert_array_to_vector_list([u.Vector(*p) for p in shape]))
        u.GeometryScript_Normals.recompute_normals(mesh, u.GeometryScriptCalculateNormalsOptions())
        mo = u.GeometryScriptCopyMorphTargetToAssetOptions()
        mo.overwrite_existing_target = mo.copy_normals = True
        mo.defer_mesh_post_edit_change = k < len(steps)-1
        lod0 = u.GeometryScriptMeshWriteLOD()
        done = u.GeometryScript_AssetUtils.copy_morph_target_to_skeletal_mesh(mesh, made, names[k], mo, lod0)
        assert 'SUCCESS' in str(done).upper(), done
    assert len(made.get_all_morph_target_names()) == len(steps), made.get_all_morph_target_names()
    assert not steps or u.LakeLand.shade_folds(made), part
    lib.save_loaded_asset(made, False)
    u.log(f'CHECK {part} {len(steps)} shapes {len(data["points"])} points {len(data["faces"])} triangles, bounds {made.get_bounds().box_extent}, slots {[str(s.material_interface.get_name()) for s in made.materials]}')


def clip(name):
    """Write a recorded loop, with relaxed arms, onto this character's own skeleton."""
    fresh(f'A_{NAME}_{name}')
    f = u.AnimSequenceFactory()
    f.set_editor_property('target_skeleton', body.skeleton)
    f.set_editor_property('preview_skeletal_mesh', body)
    made = tools.create_asset(f'A_{NAME}_{name}', OUT, u.AnimSequence, f)
    source = u.DynamicMesh()
    lod = u.GeometryScriptMeshReadLOD()
    lod.lod_type, lod.lod_index = u.GeometryScriptLODType.SOURCE_MODEL, 0
    u.GeometryScript_AssetUtils.copy_mesh_from_skeletal_mesh(body, source, u.GeometryScriptCopyMeshFromAssetOptions(), lod)
    bones = u.GeometryScript_BoneWeights.get_all_bones_info(source)
    seq = Clip(name, body, bones[-1] if isinstance(bones, tuple) else bones)
    rate = 30
    count = round(seq.length*rate)
    poses = [seq.local(k/rate) for k in range(count+1)]
    c = made.controller
    c.open_bracket(u.Text('Record'), False)
    c.set_frame_rate(u.FrameRate(rate, 1), False)
    c.set_number_of_frames(u.FrameNumber(count), False)
    for i, bone in enumerate(seq.names):
        t = [p[i] for p in poses]
        c.add_bone_curve(bone, False)
        assert c.set_bone_track_keys(bone, [x.translation for x in t], [x.rotation.quaternion() if isinstance(x.rotation, u.Rotator) else x.rotation for x in t], [x.scale3d for x in t], False), bone
    c.close_bracket(False)
    lib.save_loaded_asset(made, False)
    u.log(f'CHECK clip {name} {made.get_play_length():.2f}s {count} frames {len(seq.names)} bones')


only = next((a.split('=')[1] for a in u.SystemLibrary.get_command_line().split() if a.lower().startswith('-villagerpart=')), '')
# Tunic, its stripes, sash and veil. Undyed wool and linen, madder, weld and a little indigo.
DYES = dict(
    Salter=((.56, .455, .305), (.15, .04, .03), (.165, .078, .034), None),
    Cook=((.31, .205, .115), (.09, .05, .03), (.44, .34, .21), None),
    Clerk=((.62, .54, .41), (.05, .085, .17), (.055, .075, .13), None),
    Miriam=((.36, .105, .045), (.16, .05, .03), (.15, .06, .04), ((.50, .41, .29), (.17, .095, .06))),
    Widow=((.085, .165, .18), (.22, .27, .26), (.07, .085, .09), ((.19, .20, .205), (.10, .11, .12))))
ALL = 'Salter', 'Miriam', 'Widow', 'Cook', 'Clerk'
for NAME in ALL if NAME == 'All' else (NAME,):
    body = u.load_asset(f'/Game/MetaHumans/{NAME}/Body/SKM_{NAME}_BodyMesh')
    assert body, NAME
    if only != 'clips':
        data = json.loads((SRC/f'{NAME.lower()}_dress.json').read_text())
        crh, normal = [u.load_asset(f'{OUT}/T_{t}') for t in ('linen_crh', 'linen_normal')]
        if not crh or not normal or NAME == 'Salter':
            crh, normal = picture('linen_crh', False), picture('linen_normal', True)
        wool, stripe, tie, over = DYES[NAME]
        dust = (.27, .19, .115)
        parts = [('Tunic', cloth(f'M_{NAME}Linen', crh, normal, wool, stripe, dust, 1.)),
                 ('Belt', cloth(f'M_{NAME}Sash', crh, normal, tie, tie, (.2, .15, .1), 3.)),
                 ('Sandals', cloth('M_VillagerLeather', crh, normal, (.095, .050, .026), (.095, .050, .026), (.2, .15, .1), 9.)
                  if NAME == 'Salter' else u.load_asset(f'{OUT}/M_VillagerLeather'))]
        if over:
            parts.append(('Veil', cloth(f'M_{NAME}Veil', crh, normal, over[0], over[1], dust, 1.)))
        for part, material in parts:
            garment(part, data[part.lower()], data['bones'], material, *((data['steps']+data.get('works', []), [f'Step{k:02d}' for k in range(12)]+data.get('places', [])) if part == 'Tunic' else ()))
    if only != 'cloth':
        for name in CLIPS:
            clip(name)
    u.log(f'CHECK {NAME} outfit installed')
