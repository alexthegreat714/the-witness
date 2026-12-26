"""Build /Game/LakeRegion/LakeRegion from the terrain data. Run lake_region_data.py first, then run_shore.py lake_region_build.py."""
import json
from pathlib import Path
import unreal as u

root = Path(__file__).resolve().parents[1]
src, made = root/'ArtSource/LakeRegion', root/'Unreal/Saved/LakeRegion'
HOME, MAP = '/Game/LakeRegion', '/Game/LakeRegion/LakeRegion'
lib, e = u.EditorAssetLibrary, u.MaterialEditingLibrary
tools = u.AssetToolsHelpers.get_asset_tools()
level = u.get_editor_subsystem(u.LevelEditorSubsystem)
actors = u.get_editor_subsystem(u.EditorActorSubsystem)
data = lambda name: json.load(open(src/name))


def mask():
    task = u.AssetImportTask()
    task.filename, task.destination_path = str(made/'GroundMask.png'), HOME
    task.automated, task.replace_existing, task.save, task.factory = True, True, False, u.TextureFactory()
    tools.import_asset_tasks([task])
    t = task.get_objects()[0]
    t.set_editor_property('srgb', False)
    t.set_editor_property('compression_settings', u.TextureCompressionSettings.TC_DEFAULT)
    assert lib.save_loaded_asset(t, False)
    return t


class Graph:
    def __init__(self, name):
        path = f'{HOME}/{name}'
        self.mat = u.load_asset(path) if lib.does_asset_exist(path) else tools.create_asset(name, HOME, u.Material, u.MaterialFactoryNew())
        e.delete_all_material_expressions(self.mat)
        self.y = -900

    def node(self, kind, **kw):
        self.y += 90
        n = e.create_material_expression(self.mat, getattr(u, 'MaterialExpression'+kind), -900, self.y)
        for k, v in kw.items(): n.set_editor_property(k, v)
        return n

    def link(self, a, b, pin, out=''):
        assert e.connect_material_expressions(a, out, b, pin), pin

    def out(self, a, prop, out=''):
        assert e.connect_material_property(a, out, getattr(u.MaterialProperty, 'MP_'+prop)), prop

    def code(self, text, inputs, size=3):
        pins = []
        for k in inputs:
            pin = u.CustomInput(); pin.set_editor_property('input_name', k); pins.append(pin)
        n = self.node('Custom', code=text, output_type=getattr(u.CustomMaterialOutputType, f'CMOT_FLOAT{size}'), inputs=pins)
        for k, v in inputs.items():
            self.link(v[0] if isinstance(v, tuple) else v, n, k, v[1] if isinstance(v, tuple) else '')
        return n

    def flat(self, metres, turn=0):                # world position as texture coordinates
        return self.code(f'float2 p=W.xy/{metres*100:.1f}; return float2(p.x*{1-turn:.2f}-p.y*{turn:.2f},p.x*{turn:.2f}+p.y*{1-turn:.2f});', {'W': self.world}, 2)

    def tex(self, path, uv, kind):
        n = self.node('TextureSample', texture=u.load_asset(path), sampler_source=u.SamplerSourceMode.SSM_WRAP_WORLD_GROUP_SETTINGS,
                      sampler_type=getattr(u.MaterialSamplerType, 'SAMPLERTYPE_'+kind))
        self.link(uv, n, 'UVs')
        return n

    def save(self):
        assert lib.save_loaded_asset(self.mat, False)
        return self.mat


def ground():
    g = Graph('M_LakeLand')
    g.world = g.node('WorldPosition')
    up = g.node('VertexNormalWS')
    m = g.tex(f'{HOME}/GroundMask', g.code('return (W.xy/100+.5)/4096;', {'W': g.world}, 2), 'LINEAR_COLOR')
    near, far = {}, {}
    # Far off, a small texture shows as a grid. Past some 15 m each ground eases into the same texture at another size and angle.
    away = g.code('return smoothstep(1200,7000,D);', {'D': g.node('PixelDepth')}, 1)
    def wide(name, close, metres, turn): return g.code('return lerp(A,lerp(B,Z,.35*F),F);', dict(A=close, B=g.tex(f'/Game/Galilee/Maps/{name}Color', g.flat(metres, turn), 'COLOR'), Z=g.tex(f'/Game/Galilee/Maps/{name}Color', g.flat(metres*4.3, turn+.2), 'COLOR'), F=away))
    for name, size in dict(Hills=5, Ground=3, Shore=2.5, Rock=7, Mud=3).items():
        uv = g.flat(size)
        near[name] = g.tex(f'/Game/Galilee/Maps/{name}Color', uv, 'COLOR')
        far[name] = g.tex(f'/Game/Galilee/Maps/{name}Normal', uv, 'NORMAL')
        if name in ('Hills', 'Ground', 'Mud'): near[name], far[name] = wide(name, near[name], size*4.7, .3), g.code('return normalize(lerp(A,float3(0,0,1),.75*F));', dict(A=far[name], F=away))
    # Patches some 70 m and 12 m across, 0 to 1
    broad = g.code('struct F{float h(float2 p){p=frac(p*float2(.1031,.1030));p+=dot(p,p.yx+33.33);return frac((p.x+p.y)*p.x);}'
                   'float n(float2 p){float2 i=floor(p),f=frac(p);f=f*f*(3-2*f);return lerp(lerp(h(i),h(i+float2(1,0)),f.x),lerp(h(i+float2(0,1)),h(i+1),f.x),f.y);}};'
                   'F q; float2 p=W.xy/100; return float2(q.n(p/70)*.65+q.n(p/23+7)*.35,q.n(p/12+31)*.6+q.n(p/3.1)*.4);', {'W': g.world}, 2)
    # Rock shows its layers, and mixes two sizes of the texture so that neither can be followed as a pattern
    mixed = g.code('return smoothstep(.30,.62,B.y*.7+B.x*.3);', {'B': broad}, 1); other = g.flat(17.3, .38)
    layers = g.code('float z=W.z/100+B.x*9+B.y*4; float2 a=float2(z/1.9,z/5.3+B.y),i=floor(a),f=smoothstep(.55,1,a-i); float2 u=frac(sin(i*12.9898)*4375.85),v=frac(sin((i+1)*12.9898)*4375.85); float2 t=lerp(u,v,f); '
                    'return lerp(A,Z*1.05,F)*lerp(.80,1.16,t.x)*lerp(.84,1.14,t.y)*float3(1.02,1,.95);',
                    dict(A=near['Rock'], Z=g.tex('/Game/Galilee/Maps/RockColor', other, 'COLOR'), F=mixed, W=g.world, B=broad))
    far['Rock'] = g.code('float3 n=lerp(A,Z,F); return normalize(float3(n.xy*lerp(.8,.3,D),n.z));', dict(A=far['Rock'], Z=g.tex('/Game/Galilee/Maps/RockNormal', other, 'NORMAL'), F=mixed, D=away)); near['Rock'] = layers
    # x rock, y beach, z road; what is left is grass broken up with bare earth
    w = g.code('float n=B.y-.5; float s=1-N.z;'
               'float rock=saturate(max(smoothstep(.17,.32,s+n*.16+(B.x-.5)*.20),M.b));'
               'float beach=(1-smoothstep(70,230,W.z+n*90))*(1-rock);'
               'float road=saturate(M.r*1.35-(B.y-.35)*.45);'
               'return float3(rock,beach,road);', {'B': broad, 'N': up, 'M': m, 'W': g.world})
    mix = ('float bare=smoothstep(.42,.72,B.x*.6+B.y*.4); {t} c=lerp(Hi,Gr,bare*.8);'
           'c=lerp(c,Sh,K.y); c=lerp(c,Ro,K.x); c=lerp(c,lerp(Mu,Sh,smoothstep(.40,.66,B.y)*.8),K.z); ')
    want = dict(Hi=((.074, .080, .034), (.169, .122, .026)), Gr=((.150, .114, .068), (.421, .366, .304)), Sh=((.175, .150, .115), (.193, .153, .107)),
                Ro=((.115, .100, .085), (.015, .012, .009)), Mu=((.172, .127, .082), (.169, .102, .045)))
    tint = ''.join('float3 t%s=%s*float3(%s);' % (k, k, ','.join(f'{a/b:.3f}' for a, b in zip(*v))) for k, v in want.items())
    colors = mix.format(t='float3')
    for k in want: colors = colors.replace(k, 't'+k)
    color = g.code(tint+colors+'float wet=(1-smoothstep(0,45,W.z))*step(-5000,W.z); c*=lerp(.78,1.18,B.x)*lerp(1,lerp(.62,1.12,smoothstep(.25,.7,B.x*.5+B.y*.5)),K.z); return c*(1-.45*wet);',
                   dict(B=broad, K=w, W=g.world, Hi=near['Hills'], Gr=near['Ground'], Sh=near['Shore'], Ro=near['Rock'], Mu=near['Mud']))
    normal = g.code(mix.format(t='float3')+'return normalize(c);',
                    dict(B=broad, K=w, Hi=far['Hills'], Gr=far['Ground'], Sh=far['Shore'], Ro=far['Rock'], Mu=far['Mud']))
    rough = g.code('return lerp(.55,.93,smoothstep(0,45,W.z));', {'W': g.world}, 1)
    g.out(color, 'BASE_COLOR'); g.out(normal, 'NORMAL'); g.out(rough, 'ROUGHNESS')
    g.out(g.node('Constant', r=.25), 'SPECULAR')
    return g.save()


def far_ground():                                  # scenery: one texture, no close detail
    g = Graph('M_LakeFar')
    g.world = g.node('WorldPosition')
    c = g.tex('/Game/Galilee/Maps/HillsColor', g.flat(180), 'COLOR')
    g.out(g.code('return lerp(C*float3(.62,1.02,1.6),float3(.13,.135,.07),.5);', {'C': c}), 'BASE_COLOR')
    g.out(g.node('Constant', r=.95), 'ROUGHNESS'); g.out(g.node('Constant', r=.2), 'SPECULAR')
    return g.save()


def water():
    g = Graph('M_LakeWater')
    g.mat.set_editor_property('shading_model', u.MaterialShadingModel.MSM_SINGLE_LAYER_WATER)
    g.world = g.node('WorldPosition')
    waves = []
    for size, turn, sx, sy in ((9, .0, .012, .006), (3.7, .35, -.016, .021), (41, .6, .003, .002)):
        pan = g.node('Panner', speed_x=sx, speed_y=sy); g.link(g.flat(size, turn), pan, 'Coordinate')
        waves.append(g.tex('/Game/Galilee/Maps/LakeNormal', pan, 'NORMAL'))
    g.out(g.code('return normalize(float3((A.xy+B.xy)*.32+C.xy*.3,1));', dict(zip('ABC', waves))), 'NORMAL')
    vec = lambda r, gg, b: g.node('Constant3Vector', constant=u.LinearColor(r, gg, b, 1))
    # The mission cuts the flat lake away where its own waves lie, and both from the inside of the boat.
    g.mat.set_editor_property('blend_mode', u.BlendMode.BLEND_MASKED)
    boat, hole = g.node('VectorParameter', parameter_name='Boat', default_value=u.LinearColor(0, 0, 1, 0)), g.node('ScalarParameter', parameter_name='Hole', default_value=0)
    g.out(g.code('return length(W.xy-P)>H?1:0;', dict(W=g.world, P=boat, H=hole), 1), 'OPACITY_MASK')
    g.out(vec(.004, .012, .014), 'BASE_COLOR')
    g.out(g.node('Constant', r=.09), 'ROUGHNESS'); g.out(g.node('Constant', r=.5), 'SPECULAR'); g.out(g.node('Constant', r=0), 'OPACITY')
    body = g.node('SingleLayerWaterMaterialOutput')
    g.link(vec(.00023, .00060, .00064), body, 'ScatteringCoefficients')
    g.link(vec(.0105, .0052, .0054), body, 'AbsorptionCoefficients')
    return g.save()


def river():
    """The Jordan in flood where it leaves the lake: brown, quick, and broken over the ford. UV is metres across and metres along; red is how much it breaks, green how far it has left the lake."""
    g = Graph('M_River')
    g.mat.set_editor_property('shading_model', u.MaterialShadingModel.MSM_SINGLE_LAYER_WATER); g.mat.set_editor_property('two_sided', True)
    g.world = g.node('WorldPosition'); uv, paint, time = g.node('TextureCoordinate'), g.node('VertexColor'), g.node('Time')
    waves = [g.tex('/Game/Galilee/Maps/LakeNormal', g.code(f'return float2(U.x/{a}+{k}*sin(U.y/9+T*.3)*.05,(U.y-T*{v})/{b});', {'U': uv, 'T': time}, 2), 'NORMAL') for k, (a, b, v) in enumerate(((2.3, 5.2, 1.15), (1.1, 2.1, 1.7), (6.5, 13., .8)))]
    foam = g.code('struct F{float h(float2 p){p=frac(p*float2(.1031,.1030));p+=dot(p,p.yx+33.33);return frac((p.x+p.y)*p.x);} float n(float2 p){float2 i=floor(p),f=frac(p);f=f*f*(3-2*f);return lerp(lerp(h(i),h(i+float2(1,0)),f.x),lerp(h(i+float2(0,1)),h(i+1),f.x),f.y);}};F q; '
                  'float2 a=float2(U.x*2.6,U.y*.42-T*.75),b=float2(U.x*7+3*q.n(a),U.y*1.5-T*2.4),c=float2(U.x*19+6*q.n(b),U.y*6.5-T*7); float n=q.n(a)*.44+q.n(b)*.34+q.n(c)*.22+.18*(C.r-1); return smoothstep(.56,.84,n)*lerp(.25,1,smoothstep(.25,.75,q.n(c*1.9)))*saturate(C.r*1.5)*C.g;', {'U': uv, 'T': time, 'C': paint}, 1)
    g.out(g.code('float a=lerp(.35,1.05,C.r)*lerp(.4,1,C.g); return normalize(float3(((A.xy+B.xy)*.5+D.xy*.45)*a,1));', dict(A=waves[0], B=waves[1], D=waves[2], C=paint)), 'NORMAL')
    vec = lambda r, gg, b: g.node('Constant3Vector', constant=u.LinearColor(r, gg, b, 1))
    g.out(g.code('return lerp(float3(.020,.018,.010),float3(.36,.345,.29),F);', dict(F=foam)), 'BASE_COLOR'); g.out(g.code('return lerp(.13,.75,F);', dict(F=foam), 1), 'ROUGHNESS')
    g.out(g.node('Constant', r=.45), 'SPECULAR'); g.out(g.code('return saturate(F*.8);', dict(F=foam), 1), 'OPACITY')
    body = g.node('SingleLayerWaterMaterialOutput')
    g.link(vec(.0052, .0044, .0026), body, 'ScatteringCoefficients'); g.link(vec(.0075, .0092, .0160), body, 'AbsorptionCoefficients')
    return g.save()


def spawn(cls, name, x=0, y=0, z=0, yaw=0, pitch=0, scale=None):
    a = actors.spawn_actor_from_class(cls, u.Vector(x, y, z), u.Rotator(roll=0, pitch=pitch, yaw=yaw))
    a.set_actor_label(name)
    if scale: a.set_actor_scale3d(u.Vector(*scale))
    a.set_editor_property('is_spatially_loaded', False)
    return a


def shape(name, mesh, mat, x, y, z, scale, yaw=0, solid=True):
    a = spawn(u.StaticMeshActor, name, x, y, z, yaw, scale=scale)
    c = a.static_mesh_component
    c.set_static_mesh(u.load_asset('/Engine/BasicShapes/'+mesh)); c.set_material(0, mat)
    if not solid: c.set_collision_profile_name('NoCollision')
    return a


def lay_out(place, file):
    folder = root/'Unreal/Saved/Capernaum'
    plan, kit = json.loads((folder/file).read_text()), json.loads((folder/'kit.json').read_text())
    town, count = spawn(u.LakeTown, place), 0
    trees = dict(plan.get('trees', {}))
    for name, rows in list(plan['places'].items())+list(trees.items()):
        spots = [u.Transform(u.Vector(*q[:3]), u.Rotator(roll=q[8] if len(q) > 8 else 0, pitch=q[7] if len(q) > 7 else 0, yaw=q[3]), u.Vector(*q[4:7])) for q in rows]
        if '/' in name: meshes, solid, reach = name.split('+'), False, 0
        elif name.startswith('Tree|'):
            meshes, solid, reach = [f'/Game/FirstCatch/TreeGen/Meshes/SM_{name[5:]}{k}' for k in ('Bark', 'Leaf')], False, 0
        else:
            size = max(b-a for a, b in zip(kit[name]['low'], kit[name]['high']))
            meshes, solid, reach = [f'/Game/LakeRegion/Capernaum/SM_{name}'], bool(kit[name]['blocks']), 14000 if name.startswith(('Grass', 'Barley')) else 9000 if size < 60 else 20000 if size < 130 else 0
        for m in meshes:
            n = town.add(u.load_asset(m), spots, solid, reach)
            assert n == len(spots), (m, n)
            count += n
    for name, points in (('Picture spots', plan['spots']), ('TownWalk', plan['walk'])) if place == 'Capernaum' else ((place+'Spots', plan['spots']), (place+'Walk', plan['walk'])):
        a = spawn(u.LakeRoad, name); a.set_editor_property('road_name', name); a.set_editor_property('points', [u.Vector(*p) for p in points])
    print('CHECK', place, count, 'pieces in', len(town.get_components_by_class(u.InstancedStaticMeshComponent)), 'sets')


def plants():
    kit = json.loads((root/'Unreal/Saved/Capernaum/kit.json').read_text()); town, count = spawn(u.LakeTown, 'Plants round the lake'), 0
    for name, rows in json.loads((root/'Unreal/Saved/LakeRegion/plants.json').read_text()).items():
        spots = [u.Transform(u.Vector(x, y, z), u.Rotator(roll=roll, pitch=pitch, yaw=yaw), u.Vector(s, s, s)) for x, y, z, yaw, s, pitch, roll in rows]
        count += town.add(u.load_asset(f'/Game/LakeRegion/Capernaum/SM_{name}'), spots, bool(kit[name]['blocks']), 14000 if name.startswith(('Grass', 'Barley')) else 0)
    print('CHECK plants', count)


def build():
    mask()
    land_mat, far_mat, water_mat = ground(), far_ground(), water()
    if lib.does_asset_exist(MAP):
        assert level.load_level(MAP)
        for a in actors.get_all_level_actors():
            if not isinstance(a, u.WorldSettings) and a.get_class().get_name() not in ('WorldDataLayers', 'WorldPartitionMiniMap', 'Brush'):
                actors.destroy_actor(a)
    else:
        assert level.new_level(MAP, True)
    world = u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world()
    world.get_world_settings().set_editor_property('default_game_mode', u.LakeGame)

    main, far = data('import_settings.json'), data('far_terrain_import_settings.json')
    for name, f, s, sections, mat, walk in (('Lake region', 'height.r16', main, 2, land_mat, True), ('Distant hills', 'far.r16', far, 1, far_mat, False)):
        at, k, n = s['location_cm'], s['scale'], s['number_of_components']
        a = u.LakeLand.make(world, str(made/f), u.IntPoint(n['x'], n['y']), sections, u.Vector(at['x'], at['y'], at['z']), u.Vector(k['x'], k['y'], k['z']), mat, walk)
        assert a, name
        a.set_actor_label(name); a.set_editor_property('is_spatially_loaded', False)
        print('CHECK', name, len(a.get_components_by_class(u.LandscapeComponent)), 'pieces')

    # The lake is flat at height 0 and the shore rises through it, so one sheet does. It stops at the map's edge.
    w = shape('Sea of Galilee', 'Plane', water_mat, 113450, 157550, 0, (2269, 3151, 1), solid=False)
    w.static_mesh_component.set_cast_shadow(False)

    flow = u.LakeLand.make_mesh(f'{HOME}/SM_River', str(made/'river.bin'), [river()], [], False); assert flow and lib.save_loaded_asset(flow, False)
    fx, fy = data('river.json')['ford']; a = spawn(u.StaticMeshActor, 'The Jordan', fx*100, fy*100, 0); a.static_mesh_component.set_static_mesh(flow); a.static_mesh_component.set_collision_profile_name('NoCollision'); a.static_mesh_component.set_cast_shadow(False)

    sun = spawn(u.DirectionalLight, 'Sun', 0, 0, 5000, yaw=-155, pitch=-44).light_component      # mid-morning, east by south
    for k, v in dict(mobility=u.ComponentMobility.MOVABLE, atmosphere_sun_light=True, intensity=8., dynamic_shadow_distance_movable_light=30000.).items(): sun.set_editor_property(k, v)
    spawn(u.SkyAtmosphere, 'Sky')
    sky = spawn(u.SkyLight, 'Sky light', 0, 0, 5000).light_component
    sky.set_editor_property('mobility', u.ComponentMobility.MOVABLE); sky.set_editor_property('real_time_capture', True); sky.set_editor_property('intensity', 2.)      # basalt walls in shade stay readable

    x, y, z, yaw = json.loads((root/'Unreal/Saved/Capernaum/arbel.json').read_text())['caves'][2][:4]; back = u.Rotator(roll=0, pitch=0, yaw=yaw).get_right_vector()
    fire = spawn(u.PointLight, 'Fire in the cave', (x-back.x*3.2)*100, (y-back.y*3.2)*100, z*100+75).point_light_component
    for k, v in dict(mobility=u.ComponentMobility.MOVABLE, intensity_units=u.LightUnits.CANDELAS, intensity=55., attenuation_radius=1300., source_radius=18., light_color=u.Color(r=255, g=146, b=64, a=255)).items(): fire.set_editor_property(k, v)

    eye = spawn(u.PostProcessVolume, 'Eye'); eye.set_editor_property('unbound', True)
    look = eye.get_editor_property('settings')     # eyes that do not open so far in shade that a lit yard burns out
    for k, v in dict(auto_exposure_bias=.6, auto_exposure_speed_up=4., auto_exposure_speed_down=2., vignette_intensity=.2, local_exposure_highlight_contrast_scale=.75, local_exposure_shadow_contrast_scale=.8).items():
        look.set_editor_property('override_'+k, True); look.set_editor_property(k, v)
    eye.set_editor_property('settings', look)

    b, say = data('boundary.json'), {}
    for edge in b['edges']: say[edge['edge']] = edge['messages']['first_release']
    xs, ys = zip(*((p['unreal_x_cm'], p['unreal_y_cm']) for p in b['polygon_clockwise']))
    edge = spawn(u.LakeBounds, 'Edge of the land')
    for k, v in dict(low=u.Vector2D(min(xs), min(ys)), high=u.Vector2D(max(xs), max(ys)), **say).items(): edge.set_editor_property(k, v)

    shore = None
    for r in data('roads.json')['roads']:
        a = spawn(u.LakeRoad, 'Road | '+r['name'])
        a.set_editor_property('road_name', r['name']); a.set_editor_property('width', r['width_m']*100)
        a.set_editor_property('points', [u.Vector(*p) for p in r['points_unreal_cm']])
        if r['name'] == 'Shore road': shore = r['points_unreal_cm']

    lay_out('Capernaum', 'town.json'); lay_out('Magdala', 'magdala.json'); lay_out('Chorazin', 'chorazin.json'); lay_out('Bethsaida', 'bethsaida.json'); lay_out('Tiberias', 'tiberias.json'); lay_out('Hippos', 'hippos.json'); lay_out('Wilds', 'wilds.json'); plants()
    i = min(range(len(shore)), key=lambda k: (shore[k][0]-112573)**2+(shore[k][1]-58887)**2)
    x, y, z = shore[i]
    spawn(u.PlayerStart, 'Start | Capernaum, on the shore road', x, y, z+120, yaw=200)
    assert level.save_current_level() and u.EditorLoadingAndSavingUtils.save_dirty_packages(True, True)
    print('CHECK saved', len(actors.get_all_level_actors()), 'actors')


build()
