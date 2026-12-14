"""Run with python Tools/run_shore.py fisher_voice_install.py after baking."""
from pathlib import Path
import unreal as u
import json
folder=Path(__file__).resolve().parents[1]/'ArtSource/FisherVoice'
cues=json.loads((folder/'cast.json').read_text())['cues']
dest='/Game/FirstCatch/Banks/Voice/Fisher'
tasks=[]
for key in cues:
    path=folder/(key+'.wav')
    assert path.stat().st_size>1024
    t=u.AssetImportTask()
    t.filename=str(path)
    t.destination_path=dest
    t.replace_existing=True
    t.automated=True
    t.save=False
    t.factory=u.SoundFactory()
    tasks.append(t)
u.AssetToolsHelpers.get_asset_tools().import_asset_tasks(tasks)
for key,info in cues.items():
    sound=u.load_asset(dest+'/'+key)
    assert isinstance(sound,u.SoundWave),key
    assert abs(sound.get_editor_property('duration')-info['seconds'])<.05,key
    sound.set_editor_property('looping',False)
    assert u.EditorAssetLibrary.save_loaded_asset(sound,False),key
u.log('CHECK Fisher voice assets %d, %.1f seconds'%(len(cues),sum(i['seconds'] for i in cues.values())))
