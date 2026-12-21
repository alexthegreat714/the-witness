"""Persist the Nanite permutations on the actual base materials, including component overrides."""
import unreal as u
import json,shutil
from pathlib import Path
base=Path(__file__).resolve().parents[1]/'Unreal'
saved=base/'Saved/Reconstruction'
lib=u.EditorAssetLibrary
editor=u.MaterialEditingLibrary
usage=next(getattr(u.MaterialUsage,k) for k in dir(u.MaterialUsage) if 'NANITE' in k)
u.log('CHECK '+str(usage))
assets={p['path'] for p in json.loads((saved/'inventory.json').read_text()) if p['NaniteEnabled']=='True'}
mats={}
def add(m):
    if m:
        m=m.get_base_material()
        mats[m.get_path_name().split('.')[0]]=m
for mesh in sorted(assets):
    for slot in u.load_asset(mesh).static_materials:add(slot.material_interface)
for name in ('Masonry','Hull','Litter','Shell','Timber','Talus','Limewash'):
    add(u.load_asset('/Game/FirstCatch/Finish/Near/Surfaces/M_'+name))
for name in ('MarketRoad/Surfaces/M_CutStone','Verge/Surfaces/M_VergeSoil','Water/Surfaces/M_Rock','Water/Surfaces/M_Shore'):
    add(u.load_asset('/Game/FirstCatch/'+name))
for name in ('Ashlar','Ground','Rock','Hills','Mud'):add(u.load_asset('/Game/Galilee/Surfaces/M_'+name))
u.log('CHECK materials '+str(len(mats))+' '+str([x for x in dir(editor) if 'usage' in x]))
changed=0
for name,m in sorted(mats.items()):
    assert name.startswith('/Game/') and '..' not in name
    rel=name[6:]+'.uasset'
    old=saved/'BeforeNaniteFlags'/rel
    old.parent.mkdir(parents=True,exist_ok=True)
    if not old.exists():shutil.copy2(base/'Content'/rel,old)
    if not editor.has_material_usage(m,usage):
        m.modify()
        editor.set_material_usage(m,usage)
        assert editor.has_material_usage(m,usage),name
        assert lib.save_loaded_asset(m,False),name
        changed+=1
        u.log('CHECK saved Nanite '+name)
u.log('CHECK Nanite materials %d, saved %d'%(len(mats),changed))
