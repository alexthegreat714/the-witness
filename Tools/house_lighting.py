"""Film both lighting settings from Hanan's door in a fresh preview session.

Run without flags for a dry run. Use --play via the desktop gateway to record.
Add --fixtures for lamp and shutter interactions, or --film for a 24 fps take.
Use --check path/to/session.log to verify an existing run without launching UE.
"""
import re
import sys
import tempfile
from pathlib import Path
from types import SimpleNamespace

sys.argv.extend(['--market', '--console-editor'])
# Reproduce the earlier house tour's 76-degree lens for the stills.
# --player-lens keeps the current first-person field of view.
if '--player-lens' not in sys.argv:
    sys.argv.append('--house-lens')
import capture_witness as c


# Step across the threshold once, in first person. Wait out the arrival
# message and let exposure and indirect lighting settle. A world minute
# lasts 72 active frames. Settings pauses the world during both switches.
keys = {
    7: 'V', 14: 'V', 21: 'T', 29: 'P', 150: 'E',
    235: 'F7', 241: 'E', 268: 'F7',
    289: 'F7', 295: 'E', 321: 'F7',
}
shots = {
    'standard': (224, 228, 232),
    'settings-off': (239,),
    'settings-on': (263,),
    'realistic': (275, 280, 286),
    'standard-restored': (328, 332, 336),
}

if '--fixtures' in sys.argv:
    # Use normal interactions and re-enter the door after each change so
    # identical angles can be compared. Leave the save in preview only.
    keys.update({
        342: 'F7', 348: 'E', 363: 'F7',
        369: 'I', 452: 'E', 465: 'U', 551: 'E', 563: 'T', 577: 'E',
        688: 'Y', 768: 'E', 790: 'U', 881: 'E', 893: 'T', 907: 'E',
        995: 'I', 1077: 'E', 1090: 'U', 1176: 'E', 1188: 'T', 1202: 'E',
    })
    shots.update({
        'lamp-out': (660,),
        'lamp-out-shutters-open': (982,),
        'lamp-lit-shutters-open': (1277,),
    })


def route(frame):
    if frame in keys:
        return ['Input.+key ' + keys[frame] + ' 1']
    if frame - 1 in keys:
        return ['Input.-key ' + keys[frame - 1]]
    return []


c.night_route = SimpleNamespace(route=route)
c.WARM = 0
frames = [f for group in shots.values() for f in group]
c.LENGTH = frames[-1] + 5
if '--film' in sys.argv:
    frames = range(211, c.LENGTH)
c.SAMPLES = {frame: i for i, frame in enumerate(frames)}


def verify(log):
    assert not re.search(r'Fatal error|Ensure condition|save=0|HOME (failed|recover|miss|bed)', log)
    assert re.search(r'HOME enter site=1 .*sleeps=0 lamp=1', log)
    events = re.findall(r'LIGHTS (open|toggle|close) realistic=([01]) minute=(\d+) eye=([^\r\n]+)', log)
    assert [(event, value) for event, value, _, _ in events[:6]] == [
        ('open', '0'), ('toggle', '1'), ('close', '1'),
        ('open', '1'), ('toggle', '0'), ('close', '0')], events
    views = {(minute, view) for _, _, minute, view in events[:6]}
    assert len(views) == 1, views
    minute, view = views.pop()
    assert 360 <= int(minute) < 420, minute
    print('PASS both switches, same first-hour minute', minute, 'and view', view)
    if '--fixtures' in sys.argv:
        assert re.findall(r'HOME (?:lamp|window|enter) site=1 .*?lamp=(\d)', log) == list('1000011')
        assert log.count('HOME window site=1') == 1
        print('PASS lamp out, shutters open, lamp lit again')


if __name__ == '__main__':
    if '--check' in sys.argv:
        verify(Path(sys.argv[sys.argv.index('--check') + 1]).read_text(errors='replace'))
    elif '--editor-null' in sys.argv:
        from test_hours_game import run_session
        with tempfile.TemporaryDirectory(prefix='Lighting-', dir=c.PROJECT.parent / 'Saved') as temp:
            verify(run_session(c, temp))
    else:
        for name, group in shots.items():
            print(name, *(f'view{c.SAMPLES[frame]:04d}.png' for frame in group))
        c.main()
