"""Verify the bakery, paid delivery and Temple route in an isolated UE game."""
import re
import sys
import tempfile
from collections import namedtuple
from test_hours_game import run_session


Entry = namedtuple('Entry', 'event day minute hp strength intel hcap scap coins lessons step court')
EVENT = re.compile(
    r'LIFE (\w+) day=(\d+) minute=(\d+) hp=(\d+) str=(\d+) intel=(\d+) '
    r'hcap=(\d+) scap=(\d+) coins=(\d+) lessons=(\d+) step=(\d+) court=(\d+)')
BOOK = re.compile(
    r'HOURS journal day=(\d+) minute=(\d+)(.*?)HOURS close day=(\d+) minute=(\d+)', re.S)


def verify(text):
    for line in text.splitlines():
        if 'LIFE ' in line or 'ATLAS ' in line:
            print(line)
    assert not re.search(r'Fatal error|Ensure condition|save=0|LIFE (miss|drop|recover|short|unbuilt)|HOURS (sleep|wait)|WEST travel', text)
    events = [Entry(row[0], *map(int, row[1:])) for row in EVENT.findall(text)]

    def one(kind):
        hits = [e for e in events if e.event == kind]
        assert len(hits) == 1, (kind, hits)
        return hits[0]

    eat, full, pickup, deliver, depart, retry, resume, back = map(
        one, ('eat', 'full', 'pickup', 'deliver', 'depart', 'retry', 'resume', 'return'))
    assert [e.event for e in events if e.event in ('eat','full','pickup','deliver','depart','retry','resume','return')] == [
        'eat','full','pickup','deliver','depart','retry','resume','return']
    assert (eat.hp, eat.strength, eat.coins, eat.day) == (53, 55, 3, 2), eat
    assert eat[3:] == full[3:] == pickup[3:], (eat, full, pickup)
    assert deliver.coins == pickup.coins + 2 and deliver.strength == pickup.strength - 6, deliver
    roads = [e for e in events if e.event == 'road']
    assert len(roads) == 2 and roads[0][3:] == roads[1][3:] == deliver[3:], roads
    assert any(e.event == 'cancel' for e in events[events.index(roads[0])+1:events.index(depart)])
    assert (deliver.hcap, deliver.scap) == (60, 60), deliver
    assert depart.day == deliver.day + 3 and depart.court == 1 and back.court == 0, (depart, back)
    assert deliver[3:9] == depart[3:9], (deliver, depart)
    assert len([e for e in events if e.event == 'ask']) == 9
    all_steps = [e for e in events if e.event in ('answer', 'learned')]
    assert [(e.event, e.lessons, e.step) for e in all_steps] == [
        (event, i + int(step == 0), step)
        for i in range(3) for event, step in [('answer',1), ('answer',2), ('learned',0)]], all_steps
    assert events.index(retry) < events.index(all_steps[0]) < events.index(resume) < events.index(all_steps[1])
    assert retry.lessons == retry.step == 0 and retry.intel == depart.intel == 55
    assert resume[3:] == all_steps[0][3:], (resume, all_steps[0])
    assert all(e.court == 1 for e in all_steps)
    assert [e.intel for e in all_steps] == [55,55] + [60]*7, all_steps
    assert (back.lessons, back.step, back.intel) == (3, 0, 60), back
    assert (back.hcap, back.scap, back.coins) == (deliver.hcap, deliver.scap, deliver.coins)

    # A map opened inside J must not let Nine start a journey. The book also
    # stays open for longer than the live clock tick on both sides of the trip.
    books = list(BOOK.finditer(text))
    assert len(books) == 3, len(books)
    for book in books:
        assert book.group(1,2) == book.group(4,5), book.groups()
        assert not EVENT.search(book[3]) and 'ATLAS ink ' not in book[3]
    assert 'ATLAS view sheet=0 ' in books[0][3] and 'HOURS map ' in books[0][3]
    assert all('ATLAS view sheet=12 ' in b[3] for b in books[1:])
    assert text.index('LIFE depart ') > books[0].end()
    pins = re.findall(r'ATLAS ink id=(\d+) sheet=(\d+) branch=(\w+)', text)
    assert ('132','0','Food') in pins, pins
    assert pins.count(('142','12','Study')) == 1, pins
    for site in ('143','144','145'):
        assert pins.count((site,'12','Study')) == 1, pins
    assert ('146','12','Study') not in pins, pins
    print('PASS one bread purchase, no double charge, delivery, journal clock and travel lock, '
          'Temple retry, restored checkpoint, nine answers, three cases, one daily gain and return.')


if __name__ == '__main__':
    sys.argv += ['--market', '--hours', '--life']
    import capture_witness as c
    with tempfile.TemporaryDirectory(prefix='life-', dir=c.PROJECT.parent/'Saved') as folder:
        verify(run_session(c, folder))
