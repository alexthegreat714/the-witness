"""Stage five editable MetaHuman Character sources for Kinneret, locally.

Desktop preflight, no UE process:
  python -B Tools/market_metahumans.py [--engine D:/path/to/UE_5.9]
  python -B Tools/market_metahumans.py --verify-saved Geometry
  python -B Tools/market_metahumans.py --grooms

Run this file in the Witness 5.9 editor using its Python script commandlet
with -EnablePlugins=MetaHumanCharacter,PythonScriptPlugin and the explicit
switch -WitnessCreateMarketCast. Use -WitnessCheckMarketCast instead for
readback in a fresh editor. Both switches together are rejected.
Add -WitnessGrooms to either command to stage or inspect the five distinct
preset-based heads with their local wardrobe selections. This creates its
own set of assets. Existing Geometry and Skin sources remain untouched.

No map loads, live cast swaps, wardrobe downloads, auto-rigging, assembly,
or high-resolution texture requests. The folder is for editable source only.
Geometry and locally textured stages use separate names. Existing assets
are never overwritten. See Content/Python/examples in MetaHumanCharacter
for the factory, sculpt and skin APIs. UE 5.9 uses centimeters and Z up for
face landmark editing (MetaHumanCharacterIdentity.cpp).
"""
import argparse
from dataclasses import dataclass, asdict
from hashlib import sha256
import json
import math
import os
from pathlib import Path
import re


GAME = Path(__file__).resolve().parents[1]
PROJECT = GAME/'Unreal/Witness.uproject'
PACKAGE = '/Game/Developers/Witness/MarketCast'
PLUGIN = 'Engine/Plugins/MetaHuman/MetaHumanCharacter'
REVISION = 1


@dataclass(frozen=True)
class Role:
    name: str
    height: float
    shoulders: float
    waist: float
    hip: float
    muscle: float
    jaw: float      # normalized sculpt magnitudes, small changes in cm
    cheek: float
    chin: float
    bridge: float
    iris: tuple
    skin: tuple     # local synthesis U, V, roughness, freckles


# Index order and eye height references are from MarketRuntime / MarketJoints.
# These are starting compositions for review, never character progression.
CAST = (
    Role('Miriam',162,38.2,80,96,.44,-.09,.15,-.03,.09,(.17,.30),(.34,.47,.73,.24)),
    Role('Widow',157,36.4,73,90,.32,-.18,.09,.12,.15,(.26,.43),(.41,.51,.79,.31)),
    Role('Salter',174,44.0,81,94,.71,.16,-.06,-.14,.12,(.13,.22),(.46,.58,.70,.12)),
    Role('Cook',171,45.5,94,101,.60,.21,.12,.09,-.06,(.21,.32),(.39,.53,.76,.16)),
    Role('Clerk',167,39.7,71,88,.37,-.12,-.04,-.10,-.12,(.28,.37),(.30,.45,.71,.11)),
)


# The direction of the stock hair leaves room behind the ear for the two
# future veils. Use names on disk instead of unstable palette indices. These
# are external MetaHuman wardrobe items, never raw grooms or static meshes.
HEADS = {
    'Miriam': ('Jelena','S_UpdoBraids','M_Natural','L_SlightCurl',None,None),
    'Widow':  ('Sunita','S_PulledBack','M_Fine','S_Thin',None,None),
    'Salter': ('Lorenzo','M_Layered','M_Thick','S_Fine','M_Curly','M_Curly'),
    'Cook':   ('Jorge','S_RecedeMessy','M_Unruly','S_Sparse','S_Full','S_Full'),
    'Clerk':  ('Mateo','S_Messy','M_SlightArch','S_Fine',None,None),
}
SLOTS = {'Hair':'Hair','Eyebrows':'Eyebrows','Eyelashes':'Eyelashes',
         'Beard':'Beards','Mustache':'Mustaches','Peachfuzz':'Peachfuzz'}
OPTIONAL = '/MetaHumanCharacter/Optional'


def dressing(role):
    head,*grooms = HEADS[role.name]
    slots = {}
    for slot,suffix in zip(SLOTS,[*grooms,'M_Thin']):
        if suffix:
            slots[slot] = f'{OPTIONAL}/Grooms/Bindings/{SLOTS[slot]}/WI_{slot}_{suffix}'
    # A fitted role-specific garment can be dropped in without modifying
    # any old stage. The stock WI_DefaultGarment is a shirt and shorts.
    tunic = f'{PACKAGE}/Wardrobe/WI_{role.name}_Tunic'
    if (PROJECT.parent/'Content'/(tunic[6:]+'.uasset')).is_file():
        slots['Outfits'] = tunic
    return f'{OPTIONAL}/Presets/{head}',slots


def verify_wardrobe(engine):
    for role in CAST:
        head,slots = dressing(role)
        for item in [head,*slots.values()]:
            if item.startswith(OPTIONAL+'/'):
                source = engine/PLUGIN/'Content'/(item[len('/MetaHumanCharacter/'):]+'.uasset')
            else:
                source = PROJECT.parent/'Content'/(item[6:]+'.uasset')
            if not source.is_file() or source.stat().st_size<256:
                raise FileNotFoundError(source)
        print(role.name,head.split('/')[-1],*(v.split('/')[-1] for v in slots.values()))


def preset_shape(u,api,role):
    # The 5.9 C++ InitializeFromPreset helper isn't a UFUNCTION. Transfer the
    # native model parameter array via test_sculpt_character.py's exposed API
    # instead. No preset package is saved, duplicated, or used as an outfit.
    head,_ = dressing(role)
    preset = u.load_asset(head)
    if not isinstance(preset,u.MetaHumanCharacter) or not api.try_add_object_to_edit(preset):
        raise RuntimeError('Cannot read local preset '+head)
    try:
        values = list(api.get_face_model_coefficients(character=preset))
        if len(values)<10 or not all(map(math.isfinite,values)):
            raise ValueError('Invalid local model parameters '+head)
        body = {str(c.name).lower():c.target_measurement for c in api.get_body_constraints(preset)}
        skin = preset.skin_settings.skin
        return values,body.get('masculine/feminine'),skin.face_texture_index,skin.body_texture_index
    finally:
        api.remove_object_to_edit(preset)


def selections(asset,role):
    _,expected = dressing(role)
    selected = {}
    for record in asset.internal_collection.default_instance.get_slot_selection_data():
        key = record.selection.selected_item
        slot = str(record.selection.slot_name)
        if slot in SLOTS or slot=='Outfits':
            selected[slot] = key
    if set(selected)!=set(expected):
        raise RuntimeError(f'Unexpected slots {role.name} {list(selected)}')
    for slot,path in expected.items():
        if selected[slot].to_asset_name_string()!=path.split('/')[-1]:
            raise RuntimeError('Incorrect wardrobe selection '+role.name+' '+slot)
    return selected


# Applied to an open, transient edit session after the original source
# recipe has been checked. Never write these overrides to the source.
# Primary iris UV, hair melanin.
FINISH = {
    'Miriam': (.78, .106, .61),
    'Widow':  (.48, .164, .64),
    'Salter': (.68, .138, .71),
    'Cook':   (.82, .076, .78),
    'Clerk':  (.60, .106, .69),
}


def finish_character(u,api,asset,role):
    hue,value,melanin = FINISH[role.name]
    eyes = asset.eyes_settings
    for eye in (eyes.eye_left,eyes.eye_right):
        iris = eye.iris
        iris.primary_color_u,iris.primary_color_v = hue,value
        iris.secondary_color_u,iris.secondary_color_v = hue-.05,value-.032
        eye.iris = iris
    api.commit_eyes_settings(asset,eyes)
    api.assemble_for_preview(asset)
    instance = api.get_preview_collection(asset).default_instance
    for slot,key in selections(asset,role).items():
        if slot in ('Peachfuzz','Outfits'):
            continue
        path = u.MetaHumanPaletteItemPath(item_key=key)
        params = {str(p.name):p for p in instance.get_instance_parameters(item_path=path)}
        if 'Melanin' not in params:
            raise RuntimeError('Missing groom material on '+role.name+' '+slot)
        for name,level in (('Melanin',melanin),('Roughness',.43),('Whiteness',0.)):
            if name in params:
                if not params[name].set_float(value=level) or abs(params[name].get_float()-level)>.001:
                    raise RuntimeError('Rejected '+role.name+' '+slot+' '+name)
    api.on_edit_preview_collection(asset)


def apply_wardrobe(u,api,asset,role):
    # Edit the preview collection while the source is open and propagate
    # once, as in Epic's test_set_character_instance_params.py. Assembly
    # and changes to the runtime groom shader are separate operations.
    collection = api.get_preview_collection(asset)
    if not collection:
        raise RuntimeError('Missing preview collection '+role.name)
    _,items = dressing(role)
    expected = {}
    for slot,path in items.items():
        item = u.load_asset(path)
        if not isinstance(item,u.MetaHumanWardrobeItem):
            raise TypeError('Expected a MetaHuman wardrobe item '+path)
        key = collection.try_add_item_from_wardrobe_item(slot_name=slot,wardrobe_item=item)
        if key is None:
            raise RuntimeError('Wardrobe rejected '+path)
        choice = u.MetaHumanPipelineSlotSelection(slot_name=slot,selected_item=key)
        if not collection.default_instance.try_add_slot_selection(selection=choice):
            raise RuntimeError('Slot rejected '+path)
        expected[slot] = key
    api.on_edit_preview_collection(asset)
    stored = selections(asset,role)
    if not all(stored[k].references_same_asset(v) for k,v in expected.items()):
        raise RuntimeError('Uncommitted selections for '+role.name)


def validate_cast():
    source = (GAME/'Unreal/Source/Witness/MarketJoints.inl').read_text()
    eyes = source.split('MarketEyes[5] = {',1)[1].split('};',1)[0]
    z = [float(point.split(',')[2]) for point in re.findall(r'FVector\(([^)]+)\)',eyes)]
    if len(z)!=5 or len({r.name for r in CAST})!=5:
        raise ValueError('Reconcile the cast with MarketJoints.inl')
    for role,eye in zip(CAST,z):
        if not 8.<role.height-eye<14.:
            raise ValueError('Check eye height for '+role.name)
        if not all(0<=x<=1 for x in (*role.iris,*role.skin,role.muscle)):
            raise ValueError('Out-of-range controls for '+role.name)


def inventory(engine):
    """Mirror the optional-content checks in MetaHumanCharacterEditorModule."""
    validate_cast()
    mh = engine/PLUGIN
    body = mh/'Content/Body/IdentityTemplate'
    face = mh/'Content/Face/IdentityTemplate'
    dna = mh.parent/'MetaHumanCoreTechLib/Content/ArchetypeDNA'
    optional = mh/'Content/Optional'
    prerequisites = [
        engine/'Engine/Binaries/Win64/UnrealEditor-Cmd.exe',
        mh/'MetaHumanCharacter.uplugin',mh/'Binaries/Win64/UnrealEditor-MetaHumanCharacterEditor.dll',
        mh/'Content/Face/SKM_Face_DNA.uasset',body/'SKM_Body_DNA.uasset',
        *(dna/k for k in ('SKM_Face.dna','SKM_Body.dna','body_head_combined.dna')),
        *(face/k for k in ('asset_generation.binary','face_lod_generation.binary','face_landmarks.json',
                           'landmarks_config.json','bounds_config.json','hf_variants.binary',
                           'eyelashes_variants.binary','teeth_variants.binary','masks_face.json')),
        *(body/k for k in ('body_model.dna','skin_model.binary','rbf_model.binary',
                           'combined_lod_generation.binary','physics_bodies.json','bodies_mask.json',
                           'region_landmarks.json','pipeline_presets.json','body_joint_mapping.json')),
    ]
    missing = [p.relative_to(engine).as_posix() for p in prerequisites if not p.is_file() or p.stat().st_size==0]
    build = engine/'Engine/Build/Build.version'
    version = json.loads(build.read_text(encoding='utf-8-sig')) if build.is_file() else {}
    if (version.get('MajorVersion'),version.get('MinorVersion'))!=(5,9):
        missing.append('Expected Witness engine 5.9')
    if json.loads(PROJECT.read_text(encoding='utf-8-sig'))['EngineAssociation']!='5.9':
        missing.append('Check project engine association')
    synthesis = any(p.stat().st_size for p in (optional/'TextureSynthesis').rglob('*.ar') if p.is_file())
    body_maps = any(p.stat().st_size for p in (optional/'BodyTextures').glob('*.uasset') if p.is_file())
    return dict(engine=engine.as_posix(),missing=missing,texture_synthesis=synthesis,
                body_maps=body_maps,mode='Skin' if synthesis and body_maps else 'Geometry')


def identity(role, mode):
    fields = [REVISION,mode,asdict(role)]
    if mode=='Groom':
        fields.append(dressing(role))
    spec = json.dumps(fields,sort_keys=True).encode()
    digest = sha256(spec).hexdigest()
    return f'MHC_{role.name}_{mode}_{digest[:10]}',digest


def verify_saved(mode):
    """Offline package and provenance check. Use the UE switch for object load."""
    for role in CAST:
        name,key = identity(role,mode)
        path = PROJECT.parent/'Content'/PACKAGE[6:]/(name+'.uasset')
        raw = path.read_bytes()
        for token in (key,name,'WitnessCast','MarketIndex','/Script/MetaHumanCharacter'):
            if token.encode() not in raw:
                raise ValueError('Source package failed validation '+str(path))
        if mode=='Groom':
            for item in dressing(role)[1].values():
                if item.encode() not in raw:
                    raise ValueError('Missing wardrobe item '+item)
        print('Verified',name,len(raw),'bytes')


def sculpt(points, role):
    """Translate paired cheek and jaw contours. Leave the eye sockets alone.

    Weights follow the current head's dimensions. Using positions keeps the
    recipe independent of the order of the numbered DNA landmarks.
    """
    if len(points)<20 or not all(math.isfinite(v) for p in points for v in p):
        raise ValueError('No usable face landmarks')
    left,right = min(p[0] for p in points),max(p[0] for p in points)
    bottom,top = min(p[2] for p in points),max(p[2] for p in points)
    if not (7<right-left<35 and 8<top-bottom<38):
        raise ValueError(f'Unexpected face dimensions {right-left}, {top-bottom}')
    result = {}
    def falloff(x):
        return math.exp(-x*x)
    for i,(x,_,z) in enumerate(points):
        u = 2*(x-left)/(right-left)-1
        v = (z-bottom)/(top-bottom)
        if v>.53:
            continue
        cheek = falloff((v-.39)/.13)*falloff((abs(u)-.63)/.30)
        jaw = falloff((v-.17)/.15)*falloff((abs(u)-.61)/.30)
        chin = falloff(u/.35)*falloff(v/.14)
        bridge = falloff(u/.17)*falloff((v-.43)/.10)
        delta = (math.copysign(1.,u)*(jaw*role.jaw+cheek*role.cheek),
                 bridge*role.bridge,chin*role.chin)
        if math.hypot(*delta)>.018:
            result[i] = delta
    if len(result)<3:
        raise ValueError('Contour edit found too few landmarks')
    return result


def fit(constraints, role):
    targets = {'height':role.height,'across shoulder':role.shoulders,
               'waist':role.waist,'hip':role.hip}
    actual = {}
    for c in constraints:
        key = str(c.name).lower()
        if key not in targets and key!='muscularity':
            continue
        lo,hi = float(c.min_measurement),float(c.max_measurement)
        if hi<=lo:
            continue
        value = lo+role.muscle*(hi-lo) if key=='muscularity' else targets[key]
        c.is_active = True
        c.target_measurement = actual[key] = min(hi,max(lo,value))
    if abs(actual.get('height',0.)-role.height)>2 or len(actual)<3:
        raise ValueError('Check the UE body constraint names and ranges '+str(actual))
    return actual


def edit(u, api, asset, role, mode):
    template = preset_shape(u,api,role) if mode=='Groom' else None
    if not api.try_add_object_to_edit(asset):
        raise RuntimeError('Cannot edit '+role.name)
    try:
        constraints = list(api.get_body_constraints(asset))
        applied = fit(constraints,role)
        if template:
            for c in constraints:
                if str(c.name).lower()=='masculine/feminine' and template[1] is not None:
                    c.is_active = True
                    c.target_measurement = min(c.max_measurement,max(c.min_measurement,template[1]))
        api.set_body_constraints(asset,constraints)
        api.commit_body_state(asset)
        def landmarks():
            return [(p.x,p.y,p.z) for p in api.get_face_landmarks(character=asset)]
        if template:
            neutral = landmarks()
            api.set_face_model_coefficients(character=asset,coefficients=template[0])
            api.commit_face_state(character=asset)
            displacement = max(math.dist(a,b) for a,b in zip(neutral,landmarks()))
            if not .015<displacement<8.:
                raise ValueError(f'Check preset {role.name} shift {displacement} cm')
            u.log(f'CHECK {role.name} model {HEADS[role.name][0]} shift {displacement:.3f} cm')
        before = landmarks()
        offsets = sculpt(before,role)
        api.translate_face_landmarks(character=asset,landmark_indices=list(offsets),
                                     deltas=[u.Vector(*d) for d in offsets.values()])
        api.commit_face_state(character=asset)
        after = landmarks()
        change = max(math.dist(a,b) for a,b in zip(before,after))
        if len(before)!=len(after) or not .0001<change<1.:
            raise ValueError('Unverified landmark displacement for '+role.name)
        eyes = asset.eyes_settings
        iris = u.MetaHumanCharacterEyeIrisProperties()
        iris.primary_color_u,iris.primary_color_v = role.iris
        iris.secondary_color_u,iris.secondary_color_v = role.iris[0]+.12,role.iris[1]+.04
        eyes.eye_left.iris = iris
        eyes.eye_right.iris = iris
        api.commit_eyes_settings(character=asset,eyes_settings=eyes)
        if mode in ('Skin','Groom'):
            settings = u.MetaHumanCharacterSkinSettings()
            skin = u.MetaHumanCharacterSkinProperties()
            skin.u,skin.v,skin.roughness,density = role.skin
            if template:
                skin.face_texture_index,skin.body_texture_index = template[2:]
            skin.show_top_underwear = True
            spots = u.MetaHumanCharacterFrecklesProperties()
            spots.density,spots.strength = density,.29
            spots.mask = u.MetaHumanCharacterFrecklesMask.TYPE2
            settings.skin,settings.freckles = skin,spots
            asset.preview_material_type = u.MetaHumanCharacterSkinPreviewMaterial.EDITABLE
            api.commit_skin_settings(asset,settings)
        if template:
            apply_wardrobe(u,api,asset,role)
        u.log(f'CHECK {role.name} body targets {applied} max landmark travel {change:.4f} cm')
    finally:
        if api.is_object_added_for_editing(asset):
            api.remove_object_to_edit(asset)


def stage(u, mode, create):
    lib = u.EditorAssetLibrary
    subsystem = u.get_editor_subsystem(u.MetaHumanCharacterEditorSubsystem)
    if not subsystem:
        raise RuntimeError('No local MetaHumanCharacterEditorSubsystem')
    tools = u.AssetToolsHelpers.get_asset_tools()
    for index,role in enumerate(CAST):
        name,digest = identity(role,mode)
        path = PACKAGE+'/'+name
        if lib.does_asset_exist(path):
            asset = u.load_asset(path)
            if not isinstance(asset,u.MetaHumanCharacter) or lib.get_metadata_tag(asset,'WitnessCast')!=digest:
                raise RuntimeError('Existing asset is unrelated or incomplete, preserved '+path)
        else:
            if not create:
                raise FileNotFoundError(path)
            asset = tools.create_asset(asset_name=name,package_path=PACKAGE,
                        asset_class=u.MetaHumanCharacter,factory=u.new_object(type=u.MetaHumanCharacterFactoryNew))
            if not asset or asset.get_path_name().split('.')[0]!=path:
                raise RuntimeError('Could not create '+path)
            edit(u,subsystem,asset,role,mode)
            lib.set_metadata_tag(asset,'WitnessCast',digest)
            lib.set_metadata_tag(asset,'MarketIndex',str(index))
            if not lib.save_loaded_asset(asset,False):
                raise RuntimeError('Save failed '+path)
        if lib.get_metadata_tag(asset,'MarketIndex')!=str(index):
            raise RuntimeError('Incorrect cast role '+path)
        if abs(asset.eyes_settings.eye_left.iris.primary_color_u-role.iris[0])>.001:
            raise RuntimeError('Iris did not persist '+path)
        if mode=='Groom':
            keys = selections(asset,role)
            u.log('CHECK '+role.name+' '+', '.join(k.to_asset_name_string() for k in keys.values()))
        u.log(f'CHECK editable source {index} {path}')
    u.log('CHECK five market MetaHuman Character sources '+mode)


def main():
    try:
        import unreal as u
    except ImportError:
        u = None
    if u is None:
        parser = argparse.ArgumentParser(description='Inspect local market character prerequisites')
        parser.add_argument('--engine',type=Path,default=Path(os.environ.get(
                            'UE_ROOT','D:/Games/Epic Games/UE_5.9')))
        parser.add_argument('--verify-saved',choices=('Geometry','Skin','Groom'))
        parser.add_argument('--grooms',action='store_true')
        args = parser.parse_args()
        info = inventory(args.engine)
        if args.grooms or args.verify_saved=='Groom':
            if info['mode']!='Skin':
                raise RuntimeError('Grooms require Creator Core Data')
            verify_wardrobe(args.engine)
            info['mode']='Groom'
        print(json.dumps(info,indent=2))
        for i,role in enumerate(CAST):
            print(i,PACKAGE+'/'+identity(role,info['mode'])[0])
        if info['missing']:
            raise SystemExit(1)
        if args.verify_saved:
            verify_saved(args.verify_saved)
        print('Read-only preflight complete. This command did not modify any assets.')
        return
    root = Path(u.Paths.convert_relative_path_to_full(u.Paths.engine_dir())).resolve().parent
    project = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve()
    if project!=PROJECT.parent.resolve():
        raise RuntimeError('Expected the current Witness project')
    info = inventory(root)
    u.log('CHECK market character preflight '+json.dumps(info))
    flags = {s.lower() for s in u.SystemLibrary.get_command_line().split()}
    if '-witnessgrooms' in flags:
        if info['mode']!='Skin':
            raise RuntimeError('Grooms require Creator Core Data')
        verify_wardrobe(root)
        info['mode']='Groom'
    create = '-witnesscreatemarketcast' in flags
    check = '-witnesscheckmarketcast' in flags
    if info['missing'] or (create and check):
        raise RuntimeError('Check local inputs and select one market cast operation')
    if create or check:
        if not hasattr(u,'MetaHumanCharacterEditorSubsystem'):
            raise RuntimeError('Enable MetaHumanCharacter for this editor session')
        stage(u,info['mode'],create)


if __name__=='__main__':
    main()
