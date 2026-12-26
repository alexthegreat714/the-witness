"""Bring Capernaum's pieces into Unreal: its surfaces and every mesh in kit.json. Run through run_shore.py after capernaum_town.py."""
import hashlib
import json
import sys
from pathlib import Path
import unreal as u

root = Path(__file__).resolve().parents[1]
SRC, HOME = root/'Unreal/Saved/Capernaum', '/Game/LakeRegion/Capernaum'
lib, e = u.EditorAssetLibrary, u.MaterialEditingLibrary
tools = u.AssetToolsHelpers.get_asset_tools()
# Texture, metres across, its average colour, how much of its grain to keep, roughness, dent strength
SURFACE = dict(Stone=('Rock', 1.1, (.015, .012, .009), .55, .86, .8), Mud=('Mud', 1.6, (.169, .102, .045), .7, .95, .9), Wood=('Wood', .9, (.120, .073, .044), .8, .80, .8),
               Reed=('Reed', .6, (.157, .135, .108), .5, .88, .6), Cloth=('Sail', .5, (.288, .297, .220), .35, .92, .5), Clay=('Lime', 1.3, (.204, .167, .097), .4, .72, .35),
               Lime=('Lime', 1.5, (.204, .167, .097), .5, .90, .7), Earth=('Ground', 1.8, (.421, .366, .304), .7, .96, .9), Leaf=('Mud', 1., (.169, .102, .045), .2, .8, .3), Water=('Lime', 1.5, (.204, .167, .097), .05, .06, .12))


def surface(name):
    tex, metres, mean, keep, rough, dent = SURFACE[name]
    path = f'{HOME}/M_Town{name}'
    m = u.load_asset(path) if lib.does_asset_exist(path) else tools.create_asset('M_Town'+name, HOME, u.Material, u.MaterialFactoryNew())
    e.delete_all_material_expressions(m)
    for k, v in dict(two_sided=True, used_with_nanite=True, used_with_instanced_static_meshes=True).items(): m.set_editor_property(k, v)
    y = [-600]
    def node(kind, **kw):
        y[0] += 110; n = e.create_material_expression(m, getattr(u, 'MaterialExpression'+kind), -700, y[0])
        for k, v in kw.items(): n.set_editor_property(k, v)
        return n
    def link(a, b, pin, out=''): assert e.connect_material_expressions(a, out, b, pin), pin
    def code(text, inputs, size=3):
        pins = []
        for k in inputs: p = u.CustomInput(); p.set_editor_property('input_name', k); pins.append(p)
        n = node('Custom', code=text, output_type=getattr(u.CustomMaterialOutputType, f'CMOT_FLOAT{size}'), inputs=pins)
        for k, v in inputs.items(): link(v, n, k)
        return n
    uv = node('TextureCoordinate', u_tiling=1/metres, v_tiling=1/metres)
    pic = {}
    for kind, s in (('Color', 'COLOR'), ('Normal', 'NORMAL')):
        n = pic[kind] = node('TextureSample', texture=u.load_asset(f'/Game/Galilee/Maps/{tex}{kind}'), sampler_source=u.SamplerSourceMode.SSM_WRAP_WORLD_GROUP_SETTINGS, sampler_type=getattr(u.MaterialSamplerType, 'SAMPLERTYPE_'+s))
        link(uv, n, 'UVs')
    paint, world = node('VertexColor'), node('WorldPosition')
    color = code('struct F{float h(float3 p){p=frac(p*.1031);p+=dot(p,p.zyx+31.32);return frac((p.x+p.y)*p.z);}'
                 'float n(float3 p){float3 i=floor(p),f=frac(p);f=f*f*(3-2*f);return lerp(lerp(lerp(h(i),h(i+float3(1,0,0)),f.x),lerp(h(i+float3(0,1,0)),h(i+float3(1,1,0)),f.x),f.y),'
                 'lerp(lerp(h(i+float3(0,0,1)),h(i+float3(1,0,1)),f.x),lerp(h(i+float3(0,1,1)),h(i+1),f.x),f.y),f.z);}};'
                 'F q; float3 p=W/100; float n=q.n(p/4.3+9)*.6+q.n(p/1.3)*.4;'
                 f'float3 g=lerp(1,T/float3({",".join(map(str, mean))}),{keep});'
                 'return saturate(pow(C,2.2)*g*lerp(.72,1.28,n)*lerp(float3(1.04,1,.94),float3(.97,1,1.04),q.n(p/9+3)));', dict(C=paint, T=pic['Color'], W=world))
    e.connect_material_property(color, '', u.MaterialProperty.MP_BASE_COLOR)
    e.connect_material_property(code(f'return normalize(float3(N.xy*{dent},N.z));', dict(N=pic['Normal'])), '', u.MaterialProperty.MP_NORMAL)
    e.connect_material_property(node('Constant', r=rough), '', u.MaterialProperty.MP_ROUGHNESS)
    e.connect_material_property(node('Constant', r=.3), '', u.MaterialProperty.MP_SPECULAR)
    assert lib.save_loaded_asset(m, False)
    return m


LEAFY = ('Olive', 'Shrub', 'Palm', 'Vine', 'Reeds', 'Weeds', 'Grass', 'Barley')


def install():
    mats = {n: surface(n) for n in SURFACE}
    kit = json.loads((SRC/'kit.json').read_text())
    old = {Path(p).stem for p in lib.list_assets(HOME) if '/SM_' in p}
    bad = []
    note = SRC/'installed.json'; have = json.loads(note.read_text()) if note.exists() else {}      # pieces that have not changed are left alone
    for name, k in kit.items():
        mark = hashlib.md5((SRC/f'{name}.bin').read_bytes()+json.dumps([k['materials'], k['blocks']]).encode()).hexdigest()+('area' if name.startswith(LEAFY) else '')
        if have.get(name) == mark and 'SM_'+name in old: continue
        blocks = [u.Box(u.Vector(*a), u.Vector(*b)) for a, b in k['blocks']]
        mesh = u.LakeLand.make_mesh(f'{HOME}/SM_{name}', str(SRC/f'{name}.bin'), [mats[m] for m in k['materials']], blocks, True)
        if mesh and name.startswith(LEAFY):        # leaves grow as they thin out, or trees stand bare in the distance
            n = mesh.get_editor_property('nanite_settings'); n.set_editor_property('shape_preservation', u.NaniteShapePreservation.PRESERVE_AREA); mesh.set_editor_property('nanite_settings', n)
        if not mesh or not lib.save_loaded_asset(mesh, False): bad.append(name); continue
        b = mesh.get_bounding_box()
        if max(abs(b.max.x-k['high'][0]), abs(b.max.z-k['high'][2]), abs(b.min.y-k['low'][1])) > 2: bad.append((name, b.max.x, k['high'])); continue
        have[name] = mark
    note.write_text(json.dumps(have))
    print('CHECK', len(kit), 'pieces installed, wrong:', bad, 'no longer used:', sorted(old-{'SM_'+n for n in kit}))
    for p in lib.list_assets('/Game/FirstCatch/TreeGen/Meshes'):
        m = u.load_asset(p)
        if isinstance(m, u.StaticMesh):
            b = m.get_bounding_box(); n = m.get_editor_property('nanite_settings').get_editor_property('enabled')
            print('CHECK tree', m.get_name(), [round(v) for v in (b.min.x, b.min.y, b.min.z, b.max.x, b.max.y, b.max.z)], 'nanite', n, 'triangles', m.get_num_triangles(0), 'levels', m.get_num_lods())


install()
