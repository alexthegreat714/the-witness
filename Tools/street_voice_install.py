"""Import only the street ensemble. Run with python Tools/run_shore.py street_voice_install.py."""
import json
from pathlib import Path
import unreal as u

root = Path(__file__).resolve().parents[1] / 'Unreal'
source = root / 'SourceAudio/Street'
dest = '/Game/FirstCatch/Banks/Voice/Street'
cues = json.loads((source / 'cast.json').read_text())
assert len(cues) == 75
tasks = []
for key in cues:
    path = source / (key + '.wav')
    assert path.stat().st_size > 1024
    task = u.AssetImportTask()
    task.filename = path.as_posix()
    task.destination_path = dest
    task.replace_existing = True
    task.automated = True
    task.save = False
    task.factory = u.SoundFactory()
    tasks.append(task)

u.AssetToolsHelpers.get_asset_tools().import_asset_tasks(tasks)
for key, info in cues.items():
    sound = u.load_asset(dest + '/' + key)
    assert isinstance(sound, u.SoundWave), key
    assert abs(sound.get_editor_property('duration') - info['seconds']) < .05, key
    sound.set_editor_property('looping', False)
    assert u.EditorAssetLibrary.save_loaded_asset(sound, False), key
    # Keep local workspace details out of the distributed assets.
    data = (root / 'Content/FirstCatch/Banks/Voice/Street' / (key + '.uasset')).read_bytes()
    normalized = data.replace(b'\x00', b'').lower().replace(b'\\', b'/')
    assert b':/users/' not in normalized and b'/desktop/' not in normalized, key

u.log('CHECK Street voice assets %d, %.1f seconds' %
      (len(cues), sum(i['seconds'] for i in cues.values())))
