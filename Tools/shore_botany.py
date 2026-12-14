"""TreeGen Studio 2.9.0 & Terrain3D Scatter. Call apply() on open Kinneret."""
from pathlib import Path
import json
import unreal as u
import galilee_build as b
import treegen_install as studio

ROOT=Path(__file__).resolve().parents[1]/'ArtSource/TreeGen/Marsh'
DST='/Game/FirstCatch/Understory29'

def apply():
    points=json.loads((ROOT/'sites.json').read_text())
    plants=json.loads((ROOT/'models.json').read_text())
    batches=json.loads((ROOT/'clusters.json').read_text())
    actors={a.get_actor_label():a for a in b.actors.get_all_level_actors()}
    assert 'TreeGen_000_Leaf' in actors, 'Load the planted Kinneret first'
    library={key:plants[key] for key in ('Carob','Rockrose','Myrtle')}
    library.update(batches)
    meshes=studio.library(ROOT,DST,library,library.keys())
    expected=set()
    for key,model in library.items():
        group=key in batches
        sites=[(0,0,0,1,0)] if group else points[key]
        for i,(x,y,z,height,yaw) in enumerate(sites):
            for part in model['parts']:
                leaf=part['leaf']
                label='Understory29_%s_%02d_%s'%(key,i,'Leaf' if leaf else 'Bark')
                expected.add(label)
                a=actors.get(label) or b.spawn(u.StaticMeshActor,label,x,y,z,yaw)
                a.modify()
                a.set_actor_location_and_rotation(u.Vector(x,y,z),u.Rotator(roll=0,pitch=0,yaw=yaw),False,True)
                c=a.static_mesh_component
                c.modify()
                mesh=meshes[part['file']]
                c.set_static_mesh(mesh)
                scale=1 if group else height/model['height']
                a.set_actor_scale3d(u.Vector(scale,scale,scale))
                c.set_editor_property('bounds_scale',1.08)
                solid=key=='Carob' and not leaf
                c.set_collision_profile_name('BlockAll' if solid else 'NoCollision')
                c.set_collision_enabled(u.CollisionEnabled.QUERY_AND_PHYSICS if solid else u.CollisionEnabled.NO_COLLISION)
                if not solid:c.set_editor_property('affect_distance_field_lighting',False)
                if group and not key.startswith('Reed'):c.set_editor_property('cast_shadow',False)
                a.set_actor_enable_collision(solid)
                assert c.get_material(0).get_name()=='M_'+part['material'],label
    for label,actor in actors.items():
        if label.startswith('Understory29_') and label not in expected:
            b.actors.destroy_actor(actor)
    actual=[a for a in b.actors.get_all_level_actors() if a.get_actor_label().startswith('Understory29_')]
    assert len(actual)==len(expected)
    u.log('GALILEE OK Understory29 %d plants, %d components'%(sum(map(len,points.values())),len(actual)))
