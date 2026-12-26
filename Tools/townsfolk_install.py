"""Make the crowd's people: each of the five in one mesh, with cloth, hair and skin that differ from one to the next.

Run through run_shore.py after villager_install.py. Every person in the crowd carries eight numbers:
0-2 the dye of the tunic, 3 how grey the hair is, 4-6 the dye of the veil, 7 how dark the skin is.
"""
import unreal as u
OUT = '/Game/LakeRegion/People'
lib = u.EditorAssetLibrary
tools = u.AssetToolsHelpers.get_asset_tools()
mel = u.MaterialEditingLibrary
MP = u.MaterialProperty
ST = u.MaterialSamplerType
PEOPLE = 'Salter', 'Miriam', 'Widow', 'Cook', 'Clerk'
linen = [u.load_asset(f'/Game/FirstCatch/Villagers/T_{t}') for t in ('linen_crh', 'linen_normal')]


def fresh(name):
    path = f'{OUT}/{name}'
    if lib.does_asset_exist(path):
        assert lib.delete_asset(path), path
    return path


class Paint:
    """One material and the few joins it needs."""
    def __init__(self, name, two_sided=False, masked=False):
        fresh(name)
        self.m = tools.create_asset(name, OUT, u.Material, u.MaterialFactoryNew())
        self.m.set_editor_property('two_sided', two_sided)
        if masked:
            self.m.set_editor_property('blend_mode', u.BlendMode.BLEND_MASKED)
        for use in ('used_with_skeletal_mesh', 'used_with_nanite', 'used_with_instanced_skinned_mesh'):
            self.m.set_editor_property(use, True)

    def node(self, cls, **kw):
        e = mel.create_material_expression(self.m, getattr(u, 'MaterialExpression'+cls))
        for k, v in kw.items():
            e.set_editor_property(k, v)
        return e

    def join(self, a, b, into, out=''):
        assert mel.connect_material_expressions(a, out, b, into), (self.m.get_name(), out, into)
        return b

    def two(self, cls, a, b, ao='', bo='', **kw):
        n = self.node(cls, **kw)
        self.join(a, n, 'A', ao)
        self.join(b, n, 'B', bo)
        return n

    def mix(self, a, b, by, ao='', bo='', byo=''):
        n = self.two('LinearInterpolate', a, b, ao, bo)
        self.join(by, n, 'Alpha', byo)
        return n

    def colour(self, c):
        return self.node('Constant3Vector', constant=u.LinearColor(*c, 1))

    def number(self, v):
        return self.node('Constant', r=v)

    def own(self, at, usual):
        """One of the numbers this person carries."""
        return self.node('PerInstanceCustomData', data_index=at, const_default_value=usual)

    def dye(self, at, usual):
        a = self.two('AppendVector', self.own(at, usual[0]), self.own(at+1, usual[1]))
        return self.two('AppendVector', a, self.own(at+2, usual[2]))

    def out(self, a, where, o=''):
        assert mel.connect_material_property(a, o, where), (self.m.get_name(), where)

    def done(self):
        lib.save_loaded_asset(self.m, False)
        return self.m


def cloth(name, usual, at, tile, dust=.6):
    """Woven wool. at is where the person's own dye starts, or None when it is the same for all."""
    p = Paint(name, two_sided=True)
    uv = p.node('TextureCoordinate', u_tiling=tile, v_tiling=tile)
    tex = p.node('TextureSample', texture=linen[0], sampler_type=ST.SAMPLERTYPE_MASKS)
    nrm = p.node('TextureSample', texture=linen[1], sampler_type=ST.SAMPLERTYPE_NORMAL)
    p.join(uv, tex, 'UVs')
    p.join(uv, nrm, 'UVs')
    # The wear and the dust lie in the second map, since a crowd mesh loses its painted colours when built
    paint = p.node('TextureCoordinate', coordinate_index=1)
    stripe, soil = p.node('ComponentMask', r=True, g=False), p.node('ComponentMask', r=False, g=True)
    p.join(paint, stripe, '')
    p.join(paint, soil, '')
    base = p.colour(usual) if at is None else p.dye(at, usual)
    banded = p.mix(base, p.two('Multiply', base, p.number(.38)), stripe)
    dirt = p.two('Multiply', soil, p.number(dust))
    worn = p.mix(banded, p.colour((.27, .19, .115)), dirt)
    p.out(p.two('Multiply', worn, tex, '', 'R'), MP.MP_BASE_COLOR)
    p.out(tex, MP.MP_ROUGHNESS, 'G')
    p.out(nrm, MP.MP_NORMAL, 'RGB')
    p.out(p.number(.25), MP.MP_SPECULAR)
    return p.done()


def skin():
    p = Paint('M_TownSkin')
    first = '/Game/MetaHumans/Salter/Body/Baked/T_Body_{}_VT'
    tex = p.node('TextureSampleParameter2D', parameter_name='Colour', texture=u.load_asset(first.format('BC')), sampler_type=ST.SAMPLERTYPE_VIRTUAL_COLOR)
    nrm = p.node('TextureSampleParameter2D', parameter_name='Normal', texture=u.load_asset(first.format('N')), sampler_type=ST.SAMPLERTYPE_VIRTUAL_NORMAL)
    p.out(p.two('Multiply', tex, p.own(7, 1.), 'RGB'), MP.MP_BASE_COLOR)
    p.out(nrm, MP.MP_NORMAL, 'RGB')
    p.out(p.number(.52), MP.MP_ROUGHNESS)
    p.out(p.number(.35), MP.MP_SPECULAR)
    return p.done()


def hair():
    """Cards over a solid cap. The cap is the same material with Thin at 0."""
    p = Paint('M_TownHair', two_sided=True, masked=True)
    tex = p.node('TextureSampleParameter2D', parameter_name='Strands', texture=u.load_asset('/Game/MetaHumans/Salter/Grooms/Textures/Hair_M_Layered_CardsAtlas_Attribute'), sampler_type=ST.SAMPLERTYPE_MASKS)
    thin = p.node('ScalarParameter', parameter_name='Thin', default_value=1.)
    brown = p.node('VectorParameter', parameter_name='Brown', default_value=u.LinearColor(.022, .014, .009, 1))
    aged = p.mix(brown, p.colour((.42, .40, .37)), p.own(3, 0.))
    strand = p.mix(p.number(.55), p.number(1.5), tex, byo='G')
    p.out(p.two('Multiply', aged, strand), MP.MP_BASE_COLOR)
    whole = p.node('OneMinus')
    p.join(thin, whole, '')
    cover = p.two('Multiply', tex, p.number(3.2), 'R')
    p.out(p.two('Max', cover, whole), MP.MP_OPACITY_MASK)
    p.out(p.number(.46), MP.MP_ROUGHNESS)
    p.out(p.number(.4), MP.MP_SPECULAR)
    return p.done()


def eye():
    """White, iris and pupil by their distance from the middle of the eye's own map."""
    p = Paint('M_TownEye')
    uv = p.node('TextureCoordinate')
    n = p.node('Distance')
    p.join(uv, n, 'A')
    p.join(p.node('Constant2Vector', r=.5, g=.5), n, 'B')

    def edge(at):
        s = p.node('SmoothStep')
        p.join(p.number(at-.012), s, 'Min')
        p.join(p.number(at+.012), s, 'Max')
        p.join(n, s, 'Value')
        return s
    inner = p.mix(p.colour((.004, .003, .002)), p.colour((.075, .034, .013)), edge(.045))
    p.out(p.mix(inner, p.colour((.52, .46, .41)), edge(.125)), MP.MP_BASE_COLOR)
    p.out(p.number(.12), MP.MP_ROUGHNESS)
    return p.done()


def kind(name, parent, textures=(), numbers=(), colours=()):
    fresh(name)
    i = tools.create_asset(name, OUT, u.MaterialInstanceConstant, u.MaterialInstanceConstantFactoryNew())
    mel.set_material_instance_parent(i, parent)
    for k, v in textures:
        assert v and mel.set_material_instance_texture_parameter_value(i, k, v), (name, k)
    for k, v in numbers:
        mel.set_material_instance_scalar_parameter_value(i, k, v)
    for k, v in colours:
        mel.set_material_instance_vector_parameter_value(i, k, u.LinearColor(*v, 1))
    lib.save_loaded_asset(i, False)
    return i


SASH = dict(Salter=(.165, .078, .034), Cook=(.44, .34, .21), Clerk=(.055, .075, .13), Miriam=(.15, .06, .04), Widow=(.07, .085, .09))
BROWN = dict(Salter=(.020, .013, .009), Cook=(.013, .009, .007), Clerk=(.024, .015, .010), Miriam=(.034, .020, .012), Widow=(.030, .019, .012))
UNDER = ['pelvis', 'spine_01', 'spine_02', 'spine_03', 'thigh', 'clavicle_out', 'spine_04']
tunic = cloth('M_TownWool', (.56, .455, .305), 0, 1.)
veil = cloth('M_TownVeil', (.50, .41, .29), 4, 1.)
leather = cloth('M_TownLeather', (.095, .050, .026), None, 9.)
flesh, strands, sight = skin(), hair(), eye()


def piece(skin=None, still=None, level=0, slots=(), covered=()):
    p = u.LakePiece()
    p.skin, p.still, p.level, p.slots, p.covered = skin, still, level, list(slots), list(covered)
    return p


for n in PEOPLE:
    base, worn = f'/Game/MetaHumans/{n}', f'/Game/FirstCatch/Villagers/SKM_{n}_'
    baked = lambda part, t: u.load_asset(f'{base}/{part}/Baked/T_{"Head_LOD1" if part == "Face" else "Body"}_{t}_VT')
    looks = [kind(f'MI_{n}_{part}', flesh, [('Colour', baked(part, 'BC')), ('Normal', baked(part, 'N'))]) for part in ('Face', 'Body')]
    looks += [sight, tunic, cloth(f'M_{n}Tie', SASH[n], None, 3.), leather, veil]
    layers = [piece(u.load_asset(f'{base}/Body/SKM_{n}_BodyMesh'), level=1, slots=[1], covered=UNDER)]
    # The head's slots: teeth, saliva, eyes, the wet edges, lashes, then the skin at each distance
    layers.append(piece(u.load_asset(f'{base}/Face/SKM_{n}_FaceMesh'), level=1, slots=[-1, -1, 2, 2, -1, -1, -1, -1, 0, -1, 0, 0]))
    for part, slot in (('Tunic', 3), ('Belt', 4), ('Sandals', 5), ('Veil', 6)):
        if lib.does_asset_exist(worn+part):
            layers.append(piece(u.load_asset(worn+part), slots=[slot]))
    grown = sorted({a.split('/')[-1].split('_CardsMesh')[0].split('_Helmet')[0] for a in lib.list_assets(base+'/Grooms', False) if '_CardsMesh_' in a or '_Helmet_' in a})
    for g in grown:
        every = [a.split('.')[0] for a in lib.list_assets(base+'/Grooms', False) if a.split('/')[-1].startswith(g+'_')]
        atlas = u.load_asset(f'{base}/Grooms/{g}').get_editor_property('hair_groups_cards')[0].get_editor_property('textures').get_editor_property('textures')[1]
        looks.append(kind(f'MI_{n}_{g}', strands, [('Strands', atlas)], [('Thin', 1.)], [('Brown', BROWN[n])]))
        for a in every:
            if a.endswith('_LOD3') and '_CardsMesh_' in a:
                layers.append(piece(still=u.load_asset(a), slots=[len(looks)-1]*2))
        cap = [a for a in every if a.endswith('_Helmet_LOD5')]
        if cap:
            looks.append(kind(f'MI_{n}_{g}_Cap', strands, [('Strands', atlas)], [('Thin', 0.)], [('Brown', tuple(c*.6 for c in BROWN[n]))]))
            layers.append(piece(still=u.load_asset(cap[0]), slots=[len(looks)-1]*2))
    path = fresh(f'SKM_Town{n}')
    made = lib.duplicate_asset(f'{base}/Body/SKM_{n}_BodyMesh', path)
    many = u.LakeLand.join_person(made, layers, looks)
    assert many, n
    made.set_editor_property('post_process_anim_blueprint', None)
    lib.save_loaded_asset(made, False)
    u.log(f'CHECK {n} {many} triangles {len(looks)} looks box {made.get_bounds().box_extent} grown {grown}')
