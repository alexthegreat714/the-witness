"""Play two pilgrim routes. Pass --recruit to start as the auxiliary."""
import tempfile
from pathlib import Path
import test_lodging_game as roads
from test_life_game import EVENT, Entry


def journey():
    steps = {i: roads.c.banks_route(i) for i in range(-10, 80)}
    frame = 80

    def key(name, delay=14):
        nonlocal frame
        frame += delay
        steps[frame] = [f'Input.+key {name} 1']
        steps[frame + 1] = [f'Input.-key {name}']

    # Eat at the Jordan. Put down the case after the first step.
    key('T', 19)
    key('P')
    key('G', 158)
    key('One')
    key('M', 32)
    key('Nine')
    key('E')
    key('P', 65)
    key('E', 156)
    key('Two')
    key('U', 26)
    key('E', 194)
    # Work on the western shore, then take the three-day caravan.
    key('M', 50)
    key('One')
    key('N', 69)
    key('P')
    key('E', 299)
    key('M', 28)
    key('Nine')
    key('E')
    for answer in ['One','Three']:
        key('P',77)
        key('E',210)
        key(answer)
    key('U',26)
    key('E',227)
    key('G',55)
    key('BackSpace')
    return steps, frame + 35


def verify(text):
    for line in text.splitlines():
        if 'LIFE ' in line or 'ATLAS ink' in line:
            print(line)
    assert not any(k in text for k in ('LIFE miss','LIFE recover','LIFE short','save=0'))
    path = [Entry(row[0], *map(int, row[1:])) for row in EVENT.findall(text)]
    events = [e for e in path if e.event not in ('road','ask','arrive','cancel')]
    assert [e.event for e in events] == [
        'table','eat','depart','answer','return','pickup','deliver',
        'depart','answer','learned','return','table'], events
    table, meal, first, answer, back, start, end, west, written, done, port, stall = events
    assert table.coins==meal.coins and meal.hp>=table.hp
    assert first.day==meal.day+1 and first.court==1 and back.day==first.day+1
    assert first.step==0 and answer.step==back.step==west.step==1 and written.step==2
    assert end.coins==start.coins+2
    assert west.day==end.day+3 and west.court==1 and port.day==west.day+3
    assert done.intel==port.intel==60 and port.lessons==1
    assert stall.court==0 and stall.intel==60
    assert 'ATLAS ink id=134 sheet=8 branch=Food' in text
    # Landing 1 is Magdala on the shared Western Galilee sheet.
    assert text.count('ATLAS ink id=135 sheet=11 branch=Food') == 1
    expected = 3 if '--recruit' in roads.sys.argv else 6
    assert f'BANKS stage=12 origin={expected} ' in text
    print('PASS Jordan meal, interrupted case, Magdala delivery, continuing the case, return to port.')


if __name__=='__main__':
    roads.journey = journey
    roads.verify = verify
    with tempfile.TemporaryDirectory(prefix='study-roads-', dir=roads.c.PROJECT.parent/'Saved') as folder:
        roads.run(Path(folder))
