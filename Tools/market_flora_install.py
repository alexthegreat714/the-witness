"""Install the market foliage on Kinneret after shore_botany.

  python -B Tools/market_flora.py
  python -B Tools/run_shore.py market_flora_install.py

Desktop-only readback: python -B Tools/market_flora_install.py --check
"""
import gc
from hashlib import sha256
import json
from pathlib import Path
import struct
import sys

TOOLS = Path(__file__).resolve().parent
sys.path.insert(0,str(TOOLS))
GAME = TOOLS.parent
SRC = GAME/'ArtSource/MarketFlora'
MAP = '/Game/FirstCatch/Kinneret'
FILE = GAME/'Unreal/Content/FirstCatch/Kinneret.umap'
ROOT = '/Game/FirstCatch/MarketFlora/Meshes/'
MATERIAL = '/Game/FirstCatch/Finish/Near/Surfaces/M_Orchard'
CARDS = tuple('Understory29_'+plant+side+'_00_Leaf'
              for plant in ('Brome','Poppy','Yarrow') for side in ('North','South'))
RETAIN = ('Understory29_ReedNorth_00_Leaf','Understory29_ReedSouth_00_Leaf',
          'Verge_WallHerbs','Verge_Colonies','Verge_Grasses','Verge_Banks')
LAYERS = ('Stalls','Courtyard','Landing','Meadow')


def plan():
    manifest = json.loads((SRC/'beds.json').read_text())
    assert set(manifest)==set(LAYERS)
    for name in LAYERS:
        row = manifest[name]
        data = (SRC/(name+'.bin')).read_bytes()
        assert sha256(data).hexdigest()==row['sha256'],name
        n,t = struct.unpack_from('<II',data)
        assert 0<n<300000 and 0<t<300000 and len(data)==8+n*32+t*12
        assert (n,t)==(row['vertices'],row['triangles'])
        path = ROOT+'SM_'+name+'_'+row['sha256'][:12]
        yield 'MarketFlora_'+name,path,data


def buffers(blob):
    n,t = struct.unpack_from('<II',blob)
    split = 8+n*32
    pts,uv,colors = [],[],[]
    for x,y,z,phase,flex,r,g,b in struct.iter_unpack('<8f',blob[8:split]):
        pts.append((x,y,z))
        uv.append((phase,flex))
        colors.append((r,g,b))
    tris = list(struct.iter_unpack('<3i',blob[split:]))
    assert len(pts)==n and len(tris)==t and all(0<=min(f) and max(f)<n for f in tris)
    return pts,uv,colors,tris


def validate_map(installed):
    level = FILE.read_bytes()
    for key in (*CARDS,*RETAIN):
        assert level.count(key.encode())==1,key
    for label,path,blob in plan():
        if installed:
            assert level.count(label.encode())==1 and path.encode() in level,label
            asset = GAME/'Unreal/Content'/(path[6:]+'.uasset')
            assert MATERIAL.encode() in asset.read_bytes(),label
        else:
            buffers(blob)


def apply():
    import unreal as u
    import galilee_build as b
    scene = {a.get_actor_label():a for a in b.actors.get_all_level_actors()}
    assert all(k in scene for k in (*CARDS,*RETAIN,'Kinneret','Errand_Catch'))
    material = u.load_asset(MATERIAL)
    assert material
    # M_Orchard already has two-sided foliage transmission, ambient gusts,
    # local curvature response and a root-pinned UV0 wind channel.
    assert material.get_editor_property('two_sided')
    names = []
    for label,path,blob in plan():
        if b.lib.does_asset_exist(path):
            sm = u.load_asset(path)
        else:
            sm = b.mesh(label,buffers(blob),path)
            sm.set_material(0,material)
            assert b.lib.save_loaded_asset(sm,False)
            gc.collect()
        actor = scene.get(label) or b.spawn(u.StaticMeshActor,label)
        actor.modify()
        comp = actor.static_mesh_component
        comp.modify()
        comp.set_static_mesh(sm)
        comp.set_material(0,material)
        comp.set_editor_property('cast_shadow',True)
        comp.set_editor_property('bounds_scale',1.12)
        comp.set_editor_property('affect_distance_field_lighting',False)
        comp.set_collision_profile_name('NoCollision')
        comp.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
        actor.set_actor_enable_collision(False)
        assert comp.get_material(0)==material and comp.get_editor_property('static_mesh')==sm
        assert comp.get_editor_property('visible') and comp.get_editor_property('cast_shadow')
        assert comp.get_collision_enabled()==u.CollisionEnabled.NO_COLLISION
        names.append(label)
        u.log('CHECK '+label+' '+str(struct.unpack_from('<II',blob)[1])+' triangles')
    # Preserve each original actor and its references for reversible editing.
    for label in CARDS:
        actor = scene[label]
        actor.modify()
        actor.set_actor_hidden_in_game(True)
        c = actor.static_mesh_component
        c.modify()
        c.set_visibility(False)
        c.set_editor_property('cast_shadow',False)
        assert not c.get_editor_property('visible')
    labels = [a.get_actor_label() for a in b.actors.get_all_level_actors()]
    assert all(labels.count(k)==1 for k in (*names,*CARDS,*RETAIN))


def run():
    import unreal as u
    import galilee_build as b
    validate_map(False)
    raw = FILE.read_bytes()
    backup = GAME/'Unreal/Saved/MarketBackups'/('Kinneret_'+sha256(raw).hexdigest()[:16]+'.umap')
    backup.parent.mkdir(exist_ok=True,parents=True)
    if not backup.exists():
        with backup.open('xb') as stream:
            stream.write(raw)
    assert backup.read_bytes()==raw
    assert b.level.load_level(MAP)
    apply()
    assert raw==FILE.read_bytes(), 'Kinneret changed during import'
    assert b.level.save_current_level()
    validate_map(True)
    u.log('CHECK four nonblocking foliage meshes installed, six card batches hidden')


if __name__=='__main__':
    if '--check' in sys.argv:
        validate_map('--installed' in sys.argv)
        print('Validated market foliage map and buffers')
    else:
        run()
