"""Read-only Unreal commandlet check of the saved cast materials and mesh data."""
from pathlib import Path
import sys,pickle
import unreal as u
tools=Path(__file__).resolve().parent
sys.path.insert(0,str(tools))
import cast_surfaces
import people_finish as look
import face_install as face
import groom

def check():
    profile=u.load_asset(cast_surfaces.PROFILE)
    assert profile
    params=profile.get_editor_property('settings')
    assert params.enable_burley and params.enable_mean_free_path
    assert abs(params.mean_free_path_distance-.21)<1.e-4
    def validate(folder,key):
        material=u.load_asset(folder+'/Surfaces/M_'+key)
        assert material
        model=material.get_editor_property('shading_model')
        if key in look.skin or key.startswith('Grip_'):
            assert model==u.MaterialShadingModel.MSM_SUBSURFACE_PROFILE
            assert material.get_editor_property('subsurface_profile')==profile
            pin=u.MaterialProperty.MP_OPACITY
        elif key=='Cloth':
            assert model==u.MaterialShadingModel.MSM_CLOTH
            pin=next(getattr(u.MaterialProperty,n) for n in dir(u.MaterialProperty) if n.replace('_','')=='MPCUSTOMDATA0')
        else:
            pin=u.MaterialProperty.MP_ANISOTROPY
        assert u.MaterialEditingLibrary.get_material_property_input_node(material,pin),key
    for folder in (look.folder,face.dest):
        for key in (*look.skin,'Skin','Cloth'):
            validate(folder,key)
    for key in ('Dark','Weathered','Woman','Young'):
        validate(face.dest,'Grip_'+key)
    for key in ('Skin','Cloth'):
        validate('/Game/FirstCatch/Banks/Footfall',key)
    validate(groom.root,'Fibre')
    u.log('CHECK 14 skin slots share the saved Burley profile, 3 cloth and 4 fibre graphs connected')
    scene=(tools.parent/'Unreal/Content/FirstCatch/Kinneret.umap').read_bytes()
    for i in (3,6):
        bank=pickle.loads((tools/'baked'/f'resident{i}.bin').read_bytes())
        hand,=[k for k in bank if k.startswith('Hands_')]
        cloth=pickle.loads((look.source/f'robe{i}.bin').read_bytes())
        for folder,key,data in [('/Game/FirstCatch',hand,bank[hand]),('/Game/FirstCatch','Residents_Skin',bank['Residents_Skin']),
                                (look.folder,'Retouched_Cloth',cloth)]:
            label=f'SM_Person{i}_'+key
            mesh=u.load_asset(folder+'/Meshes/'+label)
            assert mesh and label.encode() in scene
            actual=mesh.get_num_triangles(0)
            expected=len(data[0][3])
            assert abs(actual-expected)<max(10,expected*.002),(label,actual,expected)
            assert mesh.get_material(0)
            u.log(f'CHECK {label} {actual} triangles in LOD0, source {expected}')
    u.log('CHECK worker meshes active')
if __name__=='__main__':
    check()
