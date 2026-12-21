"""Install the market surface onto Kinneret with run_shore.py lane_install.py.
Run lane_soil.py with desktop Python first. Repeat installs reuse unchanged assets.
"""
from pathlib import Path
import gc, hashlib, shutil, sys
import unreal as u
tools=Path(__file__).resolve().parent
sys.path.insert(0,str(tools))
import galilee_build as b, galilee_materials as m, finish_surfaces as fx
import lane_fragments, strand_detail, verge_install

root=tools.parent
folder='/Game/FirstCatch/MarketRoad'
source=root/'ArtSource/MarketRoad'
saved=root/'Unreal/Saved/MarketRoad'
surface=verge_install.DST+'/Surfaces/M_VergeSoil'
maps=['LaneColor','LaneNormal','LaneRough']


def ensure_maps():
    for key in maps:
        path=folder+'/Maps/'+key
        image=source/(key+'.png')
        digest=hashlib.sha256(image.read_bytes()).hexdigest()
        stamp=saved/(key+'.digest')
        if b.lib.does_asset_exist(path) and (not stamp.exists() or stamp.read_text()!=digest):
            task=u.AssetImportTask()
            task.filename=str(image)
            task.destination_path=folder+'/Maps'
            task.automated=True
            task.save=False
            task.replace_existing=True
            task.replace_existing_settings=False
            task.factory=u.TextureFactory()
            m.assets.import_asset_tasks([task])
            assert task.get_objects(),key
        tex=m.texture(key)
        assert tex and tex.get_name()==key
        tex.set_editor_property('address_x',u.TextureAddress.TA_CLAMP)
        tex.set_editor_property('address_y',u.TextureAddress.TA_CLAMP)
        tex.set_editor_property('compression_settings',u.TextureCompressionSettings.TC_NORMALMAP
                                if key.endswith('Normal') else u.TextureCompressionSettings.TC_DEFAULT)
        tex.set_editor_property('srgb',key.endswith('Color'))
        assert b.lib.save_loaded_asset(tex,False)
        stamp.write_text(digest)
        u.log('CHECK installed '+path+' '+digest[:14])


def install():
    saved.mkdir(exist_ok=True,parents=True)
    for file in [root/'Unreal/Content/FirstCatch/Kinneret.umap',
                 root/'Unreal/Content/FirstCatch/Verge/Surfaces/M_VergeSoil.uasset']:
        backup=saved/'Backup'/file.name
        if not backup.is_file():
            backup.parent.mkdir(exist_ok=True,parents=True)
            shutil.copy2(file,backup)
    prev=m.folder,m.src
    try:
        m.folder,m.src=folder,source
        ensure_maps()
        m.folder,m.src=verge_install.DST,verge_install.ROOT
        m.surface('VergeSoil','Verge',fx.shader)
    finally:
        m.folder,m.src=prev
    assert b.level.load_level('/Game/FirstCatch/Kinneret')
    scene={a.get_actor_label():a for a in b.actors.get_all_level_actors()}
    for name in ['Ground','Strand_Shore']:
        assert scene[name].static_mesh_component.get_material(0).get_path_name().split('.')[0]==surface
    current=scene['Ground'].static_mesh_component.get_editor_property('static_mesh').get_name()
    if current.startswith('SM_LaneGround_'):
        # The rebuilt mesh needs the matching conformed fragments. Running
        # this legacy helper must never reset their baked Z to the flat lane.
        u.log('CHECK preserving fitted road fragments on '+current)
        return
    assert current=='SM_Ground'
    # Hash both the scatter recipe and the sampler that determines footing.
    key=hashlib.sha256(b''.join((tools/name).read_bytes() for name in
                               ['lane_fragments.py','strand_detail.py','galilee_model.py'])).hexdigest()[:12]
    path=folder+'/Meshes/SM_Wayside_'+key
    material=u.load_asset(fx.FOLDER+'/Surfaces/M_Talus')
    assert material
    if b.lib.does_asset_exist(path):
        mesh=u.load_asset(path)
    else:
        data=lane_fragments.generate(strand_detail.floor_height)
        mesh=b.mesh('Wayside',data,path)
        u.log('CHECK lane scatter %d vertices, %d triangles'%(len(data[0]),len(data[3])))
        del data
        gc.collect()
        mesh.set_material(0,material)
        assert b.lib.save_loaded_asset(mesh,False)
    label='Kinneret market road fragments'
    actor=scene.get(label)
    if not actor or actor.static_mesh_component.get_editor_property('static_mesh')!=mesh:
        actor=actor or b.spawn(u.StaticMeshActor,label)
        actor.modify()
        comp=actor.static_mesh_component
        comp.modify()
        comp.set_static_mesh(mesh)
        comp.set_material(0,material)
        comp.set_collision_profile_name('NoCollision')
        comp.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
        actor.set_actor_enable_collision(False)
        comp.set_editor_property('affect_distance_field_lighting',False)
        comp.set_editor_property('bounds_scale',1.04)
        assert b.level.save_current_level()
    assert not actor.get_actor_enable_collision()
    assert actor.static_mesh_component.get_collision_enabled()==u.CollisionEnabled.NO_COLLISION
    assert sum(a.get_actor_label()==label for a in b.actors.get_all_level_actors())==1
    u.log('CHECK identical ground, non-blocking scatter and updated soil on Kinneret')


if __name__=='__main__':
    install()
