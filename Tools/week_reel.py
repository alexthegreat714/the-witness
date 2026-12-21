"""Play through the Jerusalem week, opening the journal and checking travel."""
import re
import sys
import tempfile
from pathlib import Path

sys.argv += ['--banks', '--console-editor']
import capture_witness as c

original = c.banks_route
keys = {}
shots = {}
frame = 1196

def tap(at, name):
    keys[at] = name

for page in range(20):
    if page in (0, 9, 10, 14, 17, 18, 19):
        shots[frame] = 'scene-%d' % page
    if page in (10, 17, 18, 19):
        tap(frame + 3, 'J')
        shots[frame + 9] = 'journal-%d' % page
        tap(frame + 13, 'Two')
        shots[frame + 19] = 'news-%d' % page
        tap(frame + 24, 'J')
        frame += 29
    if page in (10, 19):
        # During the linked week M remains a map, but there is no long
        # journey by either the road keys or the Temple shortcut.
        tap(frame + 3, 'M')
        tap(frame + 9, 'R')
        if page == 10:
            tap(frame + 13, 'Three')
            tap(frame + 18, 'Nine')
        shots[frame + 21] = 'travel-%d' % page
        tap(frame + 26, 'M')
        frame += 31
    tap(frame + 4, ['One', 'Two', 'Three'][page % 3])
    if page == 17:
        shots[frame + 10] = 'sabbath'
    tap(frame + 14, 'E')
    frame += 22
shots[frame] = 'epilogue'

def road(i):
    if i < 1190:
        return [s for s in original(i) if not s.startswith('Shot ')]
    if i in keys:
        return ['Input.+key ' + keys[i] + ' 1']
    if i - 1 in keys:
        return ['Input.-key ' + keys[i-1]]
    return []

def verify(msg):
    assert 'save=0' not in msg and 'WEST travel' not in msg and 'LIFE road' not in msg
    assert 'BANKS stage=17 origin=0 page=20' in msg and 'Ensure condition' not in msg
    calendar = re.findall(r'CALENDAR (\S+) stop=(\d+) day=(\d+) minute=(\d+) week=(\d+) weekday=(\d+) final=(\d+)',msg)
    scenes = [list(map(int,r[1:])) for r in calendar if r[0]=='scene']
    assert [s[0] for s in scenes] == list(range(20)), scenes
    assert [s[1]-scenes[10][1] for s in scenes[10:]] == [0,1,2,3,4,5,5,5,7,56]
    assert [s[0] for s in scenes if s[-1]] == list(range(10,19))
    for action, stop, *values in calendar:
        assert list(map(int,values)) == scenes[int(stop)][1:], (action,stop,values)
    for action, stops in [('journal',[10,17,18,19]),('sheet',[10,17,18,19]),('map',[10,19]),('map-close',[10,19])]:
        assert [int(r[1]) for r in calendar if r[0]==action] == stops
    print('PASS twenty story beats, four journal and news visits, travel gate and read-only maps.')

c.banks_route = road
c.WARM = 22
c.LENGTH = frame + 10
c.SAMPLES = {f:i for i,f in enumerate(shots)}
if __name__ == '__main__':
    print('Frames', list(shots.values()))
    if '--editor-null' in sys.argv:
        import test_lodging_game as game
        game.journey = lambda: ({i: road(i) for i in range(-10,c.LENGTH)},c.LENGTH)
        game.verify = verify
        with tempfile.TemporaryDirectory(prefix='week-',dir=c.PROJECT.parent/'Saved') as directory:
            game.run(Path(directory))
    else:
        c.main()
