"""Run with python Tools/run_shore.py sound_install.py after sound_kit.py. Brings the sounds in, the changed ones only."""
from pathlib import Path
import json
import unreal as u
folder=Path(__file__).resolve().parents[1]/'ArtSource/Sound';kit=json.loads((folder/'kit.json').read_text());dest='/Game/Sound'
tasks=[]
for name in kit:
    t=u.AssetImportTask();t.filename=str(folder/(name+'.wav'));t.destination_path=dest;t.replace_existing=True;t.automated=True;t.save=False;t.factory=u.SoundFactory();tasks.append(t)
u.AssetToolsHelpers.get_asset_tools().import_asset_tasks(tasks)
wrong=[]
for name,(loops,) in kit.items():
    s=u.load_asset(dest+'/'+name)
    if not isinstance(s,u.SoundWave):wrong.append(name);continue
    s.set_editor_property('looping',loops)
    if not u.EditorAssetLibrary.save_loaded_asset(s,False):wrong.append(name)
u.log('CHECK %d sounds installed, wrong: %s'%(len(kit),wrong))
