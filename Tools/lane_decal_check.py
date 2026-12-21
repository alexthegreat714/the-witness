"""Check projection boxes and loaded graphs without saving a map."""
from pathlib import Path
import sys
sys.path.insert(0,str(Path(__file__).resolve().parent))
from lane_rebuild_install import b,u,lane_surface,setup_decal

if __name__=='__main__':
    assert b.level.load_level('/Engine/Maps/Entry')
    for i,record in enumerate(lane_surface.decals()):
        setup_decal({},i,record)
    marks=[a for a in b.actors.get_all_level_actors() if a.get_actor_label().startswith('Market surface ')]
    assert len(marks)==i+1
    for actor in marks:
        comp=actor.get_component_by_class(u.DecalComponent)
        size=comp.get_editor_property('decal_size')
        relative=actor.get_actor_location()
        assert size.x<=14 and size.y<=65 and size.z<=85
        material=comp.get_decal_material()
        assert material.get_editor_property('material_domain')==u.MaterialDomain.MD_DEFERRED_DECAL
        if material.get_name()=='M_Damp':
            assert actor.get_actor_forward_vector().z<-.999 and abs(relative.y)>120
        else:
            assert actor.get_actor_forward_vector().y*relative.y>0
    u.log('CHECK '+str(len(marks))+' projection boxes and deferred domains in an unsaved world')
