"""Keep playing after the three cases. Check lodging food and repeat practice."""
import re
import sys
import tempfile
from types import SimpleNamespace
import life_route
from test_life_game import Entry, EVENT, run_session


def revisit(c):
    steps = dict(life_route.COMMANDS)
    frame = life_route.LENGTH

    def tap(key, delay=14):
        nonlocal frame
        frame += delay
        steps[frame] = [f'Input.+key {key} 1']
        steps[frame+1] = [f'Input.-key {key}']

    # No stat mutations or test-only time jumps. Walk home, eat for free,
    # try a second serving, then sleep until dawn and again until the sixth hour.
    tap('T')
    tap('P')
    tap('E', 175)
    tap('I', 80)
    tap('G', 85)
    tap('One')
    tap('G')
    tap('One')
    tap('BackSpace')
    tap('P')
    for key, delay in [('One', 86), ('Three', 147)]:
        tap('E', delay)
        tap(key)
        tap('E')
    tap('U', 147)
    tap('E', 95)
    tap('M', 54)
    tap('Nine')
    tap('E')
    for i, answer in enumerate(('Two', 'One', 'Three')):
        tap('P', 80 if not i else 16)
        tap('E', 160)
        tap(answer)
    tap('U', 24)
    tap('E', 220)
    c.LENGTH, c.SAMPLES = frame+60, {}
    c.night_route = SimpleNamespace(route=lambda f: steps.get(f, []))


def verify(text):
    for line in text.splitlines():
        if 'LIFE ' in line or 'ATLAS ink' in line:
            print(line)
    assert not re.search(r'(HOME|LIFE) (miss|recover|failed|drop|unbuilt|short)\b', text)
    assert text.count('HOME enter site=1 ') == text.count('HOME exit ') == 1
    assert text.count('HOURS sleep ') == 2
    assert text.count('ATLAS ink id=146 sheet=12 branch=Study') == 1
    path = [Entry(row[0], *map(int, row[1:])) for row in EVENT.findall(text)]
    first, second = [e for e in path if e.event == 'return']
    extra = path[path.index(first)+1:]
    assert [e.event for e in extra if e.event != 'arrive'] == [
        'table','eat','table','full','cancel','road','depart',
        'ask','answer','ask','answer','ask','learned','return']
    meal, full = extra[1], extra[3]
    assert meal[3:] == full[3:] and meal.coins == first.coins == second.coins
    assert meal.hp == meal.strength == 60 and meal.intel == first.intel == 60
    # The fed overnight rest crosses the 24-hour mark since the delivery.
    # It raises health once. Study must wait for the next completed case.
    departure = next(e for e in extra if e.event == 'depart')
    assert (departure.hcap, departure.hp, departure.scap, departure.strength) == (65, 65, 60, 60)
    assert departure.intel == 60 and departure.coins == first.coins
    assert (second.hp, second.strength, second.intel) == (65, 60, 65), second
    assert (second.lessons, second.step, second.court) == (3, 0, 0)
    print('PASS free lodging meal, blocked second serving, two sleeps, repeat exercise, second Intelligence gain and safe return.')


if __name__ == '__main__':
    sys.argv += ['--market', '--hours', '--life']
    import capture_witness as capture
    revisit(capture)
    with tempfile.TemporaryDirectory(prefix='revisit-', dir=capture.PROJECT.parent/'Saved') as folder:
        verify(run_session(capture, folder))
