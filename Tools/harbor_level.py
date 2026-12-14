from pathlib import Path
import sys,unreal as u,gc
sys.path.insert(0,str(Path(__file__).resolve().parent))
import galilee_model as g,galilee_build as base,harbor_people as people,harbor_land as land
from galilee_build import level,spawn,lib
dst='/Game/Harbor/MarketDay'
def place(label,asset,mat,collision):
    assert asset and mat,label
    a=spawn(u.StaticMeshActor,label)
    c=a.static_mesh_component
    c.set_static_mesh(asset);c.set_material(0,mat)
    if not collision:c.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
    if label.startswith(('Residents','Meadow','Sprays','Lake')):
        c.set_editor_property('bounds_scale',1.4)
    u.log('GALILEE placed '+label)
def material(name):
    if name in ('Reed','Rock'):return u.load_asset('/Game/Galilee/Surfaces/M_'+name)
    return u.load_asset('/Game/Harbor/Surfaces/M_'+name)
def main():
    if lib.does_asset_exist(dst):raise RuntimeError('MarketDay already exists')
    g.groups.clear()
    if lib.does_asset_exist('/Game/Harbor/Morning'):
        land.lake()
    else:
        land.build()
    u.log('GALILEE environment ready')
    anim=people.residents()
    u.log('GALILEE poses ready')
    new=[]
    for path in lib.list_assets('/Game/Harbor/Meshes'):
        label=path.split('/')[-1].split('.')[0][3:]
        if label in g.groups:continue
        new.append((label,u.load_asset(path),material(label.split('_')[-1]),label.startswith(('Boughs','Steps','Coping'))))
    for label in list(g.groups):
        data=g.groups.pop(label)
        mat=material(label.split('_')[-1])
        folder='Market' if label.startswith(('Lake','Residents')) else 'Meshes'
        sm=base.mesh(label,data,'/Game/Harbor/'+folder+'/SM_'+label,anim.pop(label,None))
        sm.set_material(0,mat)
        assert lib.save_loaded_asset(sm,False)
        new.append((label,sm,mat,label.startswith(('Boughs','Steps','Coping'))))
        u.log('GALILEE built '+label+' '+str(len(data[3])))
        del data
        gc.collect()
    assert level.new_level(dst)
    spawn(u.PlayerStart,'Village path',-250,0,110)
    sun=spawn(u.DirectionalLight,'Lake sun',0,0,900,66,-29)
    c=sun.light_component
    c.set_editor_property('mobility',u.ComponentMobility.MOVABLE)
    c.set_editor_property('atmosphere_sun_light',True)
    c.set_editor_property('intensity',6.2)
    c.set_light_color(u.LinearColor(1,.871,.73,1))
    spawn(u.SkyAtmosphere,'Air above the lake')
    sky=spawn(u.SkyLight,'Open sky',0,0,850)
    sky.light_component.set_editor_property('mobility',u.ComponentMobility.MOVABLE)
    sky.light_component.set_editor_property('real_time_capture',True)
    sky.light_component.set_editor_property('intensity',1.74)
    haze=spawn(u.ExponentialHeightFog,'Coastal haze').get_component_by_class(u.ExponentialHeightFogComponent)
    haze.set_editor_property('fog_density',.021)
    haze.set_editor_property('fog_height_falloff',.18)
    haze.set_editor_property('start_distance',1400.)
    for args in new:place(*args)
    finish()
def finish():
    src='/Game/Galilee/'
    for path in lib.list_assets(src+'Meshes')+lib.list_assets(src+'LakesideMeshes'):
        name=path.split('/')[-1].split('.')[0]
        lake=name.startswith('SM_Lake_')
        label=name[8:] if lake else name[3:]
        if label.startswith(('Water','Leaves','Trunk','Branch','Grass','Flowers','Grove')):continue
        if not lake and label.startswith(('Hull','Horizon')):continue
        change={'Ground':'Footpath','Plaster_Lime':'Stucco','Walls_Ashlar':'Sunstone','Masonry_Ashlar':'Sunstone','Strand_Shore':'Shingle','Quay_Ashlar':'Sunstone'}.get(label)
        mesh=u.load_asset(path)
        mat=material(change) if change else u.load_asset(src+'Surfaces/M_'+label.split('_')[-1])
        place(label,mesh,mat,not label.startswith(('Pebbles','Horizon','Jetty','Nets','Rigging','Coil','Fringe','Drying','Canopy','Trim','Sails')))
    assert level.save_current_level()
    u.log('GALILEE OK '+dst)
if __name__=='__main__':main()
