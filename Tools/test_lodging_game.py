"""Exercise every pilgrim lodging with player inputs in a save-isolated NullRHI game."""
import re
import subprocess
import sys
import tempfile
from pathlib import Path

sys.argv.append('--pilgrim')
import capture_witness as c

# Map slot, home site and allowed walk in ticks from each public landing.
STOPS = [(None, 2, 147), ('One', 5, 235), ('Two', 6, 150), ('Three', 7, 468),
         ('Four', 8, 132), ('Five', 9, 132), ('Six', 10, 132), ('Seven', 11, 132)]


def journey():
    steps = {i: c.banks_route(i) for i in range(-10, 80)}
    frame = 80

    def tap(delay, key):
        nonlocal frame
        frame += delay
        steps[frame] = [f'Input.+key {key} 1']
        steps[frame + 1] = [f'Input.-key {key}']

    for slot, site, walk in STOPS:
        if slot:
            tap(22, 'M')
            tap(12, slot)
        tap(43 if slot else 15, 'T')
        tap(9, 'P')
        tap(walk, 'E')
        tap(16, 'Y')
        tap(80, 'E')
        tap(15, 'P')
        tap(65, 'E')
        tap(9, 'Seven' if slot else 'Two')
        tap(10, 'E')
        tap(110, 'U')
        tap(78, 'E')
    # Browse the western sheet and the river without leaving the last stop.
    # Cycling backwards from Western Galilee must reach the Jordan. The
    # unexplored lake, Arbel and town must stay out of this pilgrim's index.
    tap(38, 'J')
    tap(9, 'Four')
    tap(9, 'Right')
    tap(9, 'Left')
    tap(9, 'M')
    tap(9, 'One')   # Travel is disabled when M came from the book.
    tap(9, 'M')
    tap(9, 'J')
    tap(22, 'M')
    tap(8, 'R')
    tap(12, 'Eight')
    tap(50, 'J')
    tap(9, 'Four')
    tap(9, 'J')
    return steps, frame + 27


def verify(log):
    assert not any(s in log for s in ('Fatal error', 'Ensure condition', 'save=0', 'HOME recover',
                                      'HOME failed', 'HOME miss', 'WEST complete job='))
    assert 'BANKS stage=12 origin=6 page=0' in log
    assert 'WEST returned to campaign stage=12' in log
    assert re.findall(r'WEST travel area=(\d+)', log) == list('1234567')
    visits = re.findall(r'HOME (enter|window|bed|preview|wake|exit) site=(\d+)\b', log)
    assert visits == [(event, str(site)) for _, site, _ in STOPS
                      for event in ('enter', 'window', 'bed', 'preview', 'wake', 'exit')], visits
    wakes = re.findall(r'HOME wake site=\d+ .*minute=(\d+) sleeps=(\d+) lamp=0\b', log)
    assert wakes == [('481' if n == 1 else '180', str(n)) for n in range(1, 9)], wakes
    assert log.count('HOURS sleep ')==8
    views = re.findall(r'ATLAS view sheet=(\d+) tiles=(\d+) entries=(\d+).*?day=(\d+) time=(\d+)', log)
    west, river, back, planner, outside, roads, returned = views[-7:]
    assert west[0] == '11' and west[2] == '7' and west == back == planner, views
    assert river[0] == '8' and river[2] == '1' and river[3:] == west[3:], views
    assert outside[:3] == roads[:3] == west[:3] and returned[:3] == river[:3], views
    print('PASS visited sheets, independent fog and pins, journal travel lock, river return.')
    print('PASS Jordan and seven western lodgings. Walked to each window, slept, exited and returned to the Jordan.')


def story_steps(shot):
    # Upper Arbel starts at the shelter. Tracking never crosses its threshold.
    events={16:'T'}
    t=24
    if shot!=3:
        t=210
        events[26]='P'
    events[t]='E'
    events.update({t+20:'P',t+100:'E',t+113:'Three',t+130:'E',t+260:'F10',
                   t+288:'U',t+375:'E',t+404:'J',t+420:'J'})
    steps={}
    for f,k in events.items():
        steps[f]=[f'Input.+key {k} 1']
        steps[f+1]=[f'Input.-key {k}']
    return steps,t+439

def run(folder, shot=0):
    steps, end = story_steps(shot) if shot else journey()
    scripts = folder / 'Binaries'
    scripts.mkdir()
    for i in range(-10, end+1):
        actions = steps.get(i, [])
        actions.append('quit' if i == end else 'defer exec ' + (scripts/f'{i+11:04}.txt').as_posix())
        (scripts/f'{i+10:04}.txt').write_text('\n'.join(actions)+'\n')
    log = folder / 'session.log'
    args = [str(c.UE/'Engine/Binaries/Win64/UnrealEditor-Cmd.exe'), str(c.PROJECT), '/Game/FirstCatch/Kinneret',
            '-game', '-nullrhi', '-NoShaderCompile', '-nosound', '-unattended', '-nop4', '-NoSplash', '-NoTrace',
            '-NoLoadingScreen', '-UseFixedTimeStep', '-FPS=24', '-corelimit=4', '-WitnessPreview', '-BanksPreview',
            '-Exec='+(scripts/'0000.txt').as_posix(), '-abslog='+str(log), '-forcelogflush',
            '-DDC=(InstalledEnginePak,Local)', '-LocalDataCachePath='+(c.PROJECT.parent/'DerivedDataCache/Playback').as_posix(),
            '-DDC-ForceMemoryCache', '-NoZenAutoLaunch', '-Multiprocess']
    if shot:
        args.extend(['-LodgingPreview',f'-StoryRoom={shot}'])
    print('Testing lodgings with NullRHI', log, flush=True)
    proc = subprocess.run(args, cwd=c.PROJECT.parent, stdin=subprocess.DEVNULL, stdout=subprocess.DEVNULL,
                          stderr=subprocess.STDOUT, creationflags=subprocess.CREATE_NO_WINDOW, timeout=480)
    text = log.read_text(errors='replace')
    for line in text.splitlines():
        if any(k in line for k in ('HOME ', 'HOURS sleep ', 'WEST ', 'ActorLocation =', 'Fatal error',
                                   'Ensure condition', 'save=0', 'Error:')):
            print(line)
    assert proc.returncode == 0, proc.returncode
    if shot:
        site=4 if shot==4 else 3
        scene={3:15,4:17,14:14}[shot]
        assert not any(err in text for err in ('HOME miss', 'HOME failed', 'HOME recover', 'save=0','Ensure condition','Fatal error'))
        assert re.findall(r'HOME (enter|bed|wake|resume|exit) site=(\d+)',text)==[(k,str(site)) for k in ('enter','bed','wake','resume','exit')]
        assert f'HOME loaded site={site} shutters=0 lamp=0' in text
        assert re.search(r'HOURS close .*period=5 .*mission='+str(scene)+r' ',text)
        print('PASS story shelter',shot,'including bedside reload.')
    else:
        verify(text)


if __name__ == '__main__':
    for scene_id in ([14,3,4] if '--story' in sys.argv else [0]):
        with tempfile.TemporaryDirectory(prefix='Lodging-', dir=c.PROJECT.parent/'Saved') as temp:
            run(Path(temp),scene_id)
