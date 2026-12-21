"""Bind the CPU bake in Unreal with run_shore.py lane_rebuild_install.py.

The repeatable source recipe lives in lane_rebuild.py. Back up the exact
project state on entry. No output files outside the street are updated.
"""
import gc,hashlib,json,shutil,sys,struct
from pathlib import Path
from datetime import datetime
import unreal as u

tools=Path(__file__).resolve().parent
sys.path.insert(0,str(tools))
import galilee_build as b
import galilee_materials as m
import lane_install as lane
import lane_surface

root=tools.parent
src=lane.saved/'Rebuild'
content=root/'Unreal/Content'
dst=lane.folder
level=content/'FirstCatch/Kinneret.umap'
labels={'LaneGround':'Ground','StoneCourse':'Masonry_Ashlar','BrokenEaves':'Coping_Sunstone',
        'Wayside':'Kinneret market road fragments'}
surfaces={'LaneGround':lane.surface,'Wayside':'/Game/FirstCatch/Finish/Near/Surfaces/M_Talus',
          'StoneCourse':dst+'/Surfaces/M_CutStone','BrokenEaves':dst+'/Surfaces/M_CutStone'}
material_names=('CutStone','Runoff','Damp')


def backup():
    stamp=datetime.now().strftime('%Y%m%d-%H%M%S-%f')
    out=lane.saved/('BeforeRebuild-'+stamp)
    for p in [level,*lane.source.glob('Lane*.png'),*lane.saved.glob('Lane*.digest'),
              *(content/'FirstCatch/MarketRoad/Surfaces').glob('*.uasset'),
              *(content/'FirstCatch/MarketRoad/Maps').glob('Lane*.uasset')]:
        q=out/p.relative_to(root)
        q.parent.mkdir(parents=True,exist_ok=True)
        shutil.copy2(p,q)
    u.log('CHECK backed up Kinneret, maps and materials in '+out.name)


def textures(prepare=False):
    old=m.folder,m.src
    try:
        missing=[]
        for key in lane.maps:
            p=src/(key+'.png')
            target=lane.source/p.name
            if not target.exists() or p.read_bytes()!=target.read_bytes():
                shutil.copy2(p,target)
            asset=content/'FirstCatch/MarketRoad/Maps'/(key+'.uasset')
            if not asset.exists() or hashlib.md5(p.read_bytes()).hexdigest().encode() not in asset.read_bytes().lower():
                missing.append(key)
        m.folder,m.src=dst,lane.source
        if missing:
            with_maps=lane.maps
            try:
                lane.maps=missing
                lane.ensure_maps()
            finally:lane.maps=with_maps
        for key in missing:
            asset=u.load_asset(dst+'/Maps/'+key)
            png=lane.source/(key+'.png')
            data=asset.get_editor_property('asset_import_data')
            data.scripted_add_filename(png.as_posix(),0,'')
            assert b.lib.save_loaded_asset(asset,False)
            binary=(content/'FirstCatch/MarketRoad/Maps'/(key+'.uasset')).read_bytes()
            assert hashlib.md5(png.read_bytes()).hexdigest().encode() in binary.lower()
            assert b'ArtSource/MarketRoad' in binary
            if b'C:/Users/' in binary:
                u.log('CHECK run isolated path normalization before publishing '+key)
        if prepare:
            for name in material_names:m.surface(name,None,lane_surface.graph)
    finally:m.folder,m.src=old


def read(key):
    data=(src/(key+'.bin')).read_bytes()
    n,t=struct.unpack_from('<II',data,0)
    assert 0<n<210000 and 0<t<260000 and len(data)==8+n*32+t*12
    pts,uv,colors=[],[],[]
    for x,y,z,u,v,r,g,c in struct.iter_unpack('<8f',data[8:8+n*32]):
        pts.append((x,y,z))
        uv.append((u,v))
        colors.append((r,g,c))
    return pts,uv,colors,list(struct.iter_unpack('<3i',data[8+n*32:]))


def setup_decal(scene,i,record):
    name,p,size,yaw,pitch=record
    label='Market surface %02d'%i
    actor=scene.get(label) or b.spawn(u.DecalActor,label,*p,yaw=yaw,pitch=pitch)
    actor.modify()
    actor.set_actor_location_and_rotation(u.Vector(*p),u.Rotator(roll=0,yaw=yaw,pitch=pitch),False,True)
    comp=actor.get_component_by_class(u.DecalComponent)
    comp.modify()
    comp.set_editor_property('decal_size',u.Vector(*size))
    comp.set_fade_screen_size(.018)
    material=u.load_asset(dst+'/Surfaces/M_'+name)
    assert material
    comp.set_decal_material(material)
    assert comp.get_decal_material()==material


def verify(files):
    scene={a.get_actor_label():a for a in b.actors.get_all_level_actors()}
    for key,label in labels.items():
        c=scene[label].static_mesh_component
        assert c.get_editor_property('static_mesh').get_name()=='SM_'+key+'_'+files[key][:12]
        assert c.get_material(0).get_path_name().split('.')[0]==surfaces[key]
        if key=='LaneGround':
            assert scene[label].get_actor_enable_collision()
            assert c.get_collision_enabled()!=u.CollisionEnabled.NO_COLLISION
        if key=='Wayside':assert c.get_collision_enabled()==u.CollisionEnabled.NO_COLLISION
        u.log('CHECK fitted '+label+' '+c.get_editor_property('static_mesh').get_name())
    for i,(name,*_) in enumerate(lane_surface.decals()):
        actor=scene['Market surface %02d'%i]
        comp=actor.get_component_by_class(u.DecalComponent)
        assert comp.get_decal_material().get_name()=='M_'+name
    assert len([k for k in scene if k.startswith('Market surface ')])==i+1
    assert scene['Strand_Shore'].static_mesh_component.get_material(0).get_path_name().split('.')[0]==lane.surface
    u.log('CHECK '+str(i+1)+' decals, collision and shoreline verified')


def install():
    files=json.loads((src/'manifest.json').read_text())
    for key,sha in files.items():
        p=src/(key if key.endswith('.png') else key+'.bin')
        assert hashlib.sha256(p.read_bytes()).hexdigest()==sha,p
    prepare=(src/'prepare-only').exists()
    if not prepare:
        assert b.level.load_level('/Game/FirstCatch/Kinneret')
        scene={a.get_actor_label():a for a in b.actors.get_all_level_actors()}
        assert all(label in scene for label in labels.values())
    if (src/'verify-only').exists():
        verify(files)
        return
    backup()
    marker=src/'ready.sha'
    digest=hashlib.sha256((tools/'lane_surface.py').read_bytes()).hexdigest()
    textures(prepare or not marker.is_file() or digest!=marker.read_text()
             or any(not b.lib.does_asset_exist(dst+'/Surfaces/M_'+name) for name in material_names))
    for key,label in labels.items():
        path=dst+'/Meshes/SM_'+key+'_'+files[key][:12]
        mat=u.load_asset(surfaces[key])
        assert mat,key
        if not b.lib.does_asset_exist(path):
            mesh=b.mesh(key,read(key),path)
            mesh.set_material(0,mat)
            assert b.lib.save_loaded_asset(mesh,False)
            gc.collect()
        else:mesh=u.load_asset(path)
        if prepare:
            u.log('CHECK prepared '+key)
            continue
        actor=scene[label]
        actor.modify()
        c=actor.static_mesh_component
        c.modify()
        c.set_static_mesh(mesh)
        c.set_material(0,mat)
        u.log('CHECK bound '+key+' to '+label)
    marker.write_text(digest)
    if prepare:
        u.log('CHECK ready for binding')
        return
    for i,record in enumerate(lane_surface.decals()):setup_decal(scene,i,record)
    verify(files)
    assert b.level.save_current_level()
    u.log('CHECK new Capernaum lane saved')


if __name__=='__main__':install()
