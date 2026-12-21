"""Refresh active surface and worker assets in place. Kinneret is never loaded.
Run desktop Tools/net_grip.py first, then Tools/run_shore.py cast_detail_install.py.
"""
from pathlib import Path
import sys,pickle
import unreal as u
tools=Path(__file__).resolve().parent
sys.path.insert(0,str(tools))

import cast_surfaces as finish
import cast_life
import people_finish as look
import face_install as face
import footfall_materials as walk
import resident_groom_install as residents
import galilee_materials as mat
import groom

def grip(name,*args):
    current=mat.folder
    try:
        mat.folder=look.folder
        look.shader(name.removeprefix('Grip_'),*args,performance=cast_life.curl)
    finally:
        mat.folder=current

def run():
    surface_sets=[
        (look.folder,look.shader,(*look.skin,'Cloth','Skin')),
        (face.dest,face.shader,(*look.skin,'Cloth','Skin')),
        (face.dest,grip,tuple('Grip_'+key for key in ('Dark','Weathered','Woman','Young'))),
        ('/Game/FirstCatch/Banks/Footfall',walk.shader,('Cloth','Skin')),
        (groom.root,groom.shader,('Fibre',))]
    for folder,_,keys in surface_sets:
        for key in keys:
            assert mat.lib.does_asset_exist(folder+'/Surfaces/M_'+key)
    profile=finish.skin_profile()
    u.log('CHECK Skin '+profile.get_path_name())
    mat.src=look.source
    for folder,shader,keys in surface_sets:
        mat.folder=folder
        for key in keys:
            mat.surface(key,None,shader)
            material=u.load_asset(folder+'/Surfaces/M_'+key)
            model=material.get_editor_property('shading_model')
            if key=='Cloth':
                assert model==u.MaterialShadingModel.MSM_CLOTH
            elif key in look.skin or key.startswith('Grip_'):
                assert model==u.MaterialShadingModel.MSM_SUBSURFACE_PROFILE
                assert material.get_editor_property('subsurface_profile')==profile
        u.log('CHECK '+folder+' '+str(len(keys))+' surfaces')
    for i in (3,6):
        bank=pickle.loads((tools/'baked'/f'resident{i}.bin').read_bytes())
        hand,=[k for k in bank if k.startswith('Hands_')]
        for key in (hand,'Residents_Skin'):
            residents.replace_section(i,key,bank[key])
        cloth=pickle.loads((look.source/f'robe{i}.bin').read_bytes())
        residents.replace_section(i,'Retouched_Cloth',cloth,retouched=True)
    u.log('CHECK 6 worker meshes, 21 cast surfaces and Burley profile')

if __name__=='__main__':
    run()
