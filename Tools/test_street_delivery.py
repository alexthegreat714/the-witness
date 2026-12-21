"""Run a timed delivery, open the book, ignore a conversation and let it finish."""
import re
import sys
import tempfile
from types import SimpleNamespace

from test_hours_game import run_session


def check(text):
    during = text.split('LIFE pickup ', 1)[1].split('LIFE deliver ', 1)[0]
    assert 'LIFE deliver ' in text and not re.search('LIFE miss|LIFE drop|LIFE recover', text)
    for line in during.splitlines():
        if any(k in line for k in ('STREET_PHASE id=6 ', 'STREET_VO Street06_', 'HOURS journal', 'HOURS close')):
            print(line)
    # The widow near the fish stall speaks, listens, concludes, walks away
    # and reaches her destination, all before the delivery ends.
    assert 'STREET_JOIN' not in during and 'STREET_ANSWER' not in during
    phases = re.findall(r'STREET_PHASE id=6 phase=(\d+) answer=0', during)
    assert phases == list('234567'), phases
    heard = re.findall(r'STREET_VO Street06_(\d)', during)
    assert '1' in heard and '2' in heard, heard
    book = re.search(r'HOURS journal day=(\d+) minute=(\d+)(.*?)HOURS close day=(\d+) minute=(\d+)', during, re.S)
    assert book and book.group(1,2)==book.group(4,5) and 'STREET_PHASE' not in book[3]
    print('PASS nearby conversation, both departures, frozen journal and handover on one delivery.')


if __name__=='__main__':
    sys.argv += ['--market','--hours','--life']
    import capture_witness as c
    cmd = {t:v for t,v in c.night_route.COMMANDS.items() if t < 220}
    for t,key in [(220,'J'),(232,'Five'),(385,'J'),(970,'E')]:
        cmd[t]=[f'Input.+key {key} 1']
        cmd[t+1]=[f'Input.-key {key}']
    c.LENGTH, c.SAMPLES = 998, {}
    c.night_route=SimpleNamespace(route=lambda t:cmd.get(t,[]))
    with tempfile.TemporaryDirectory(prefix='street-work-',dir=c.PROJECT.parent/'Saved') as folder:
        check(run_session(c,folder))
