"""Test the journal, street and bedside load with actual isolated Unreal inputs."""
import re
import sys
import tempfile
from collections import namedtuple
from pathlib import Path

from test_hours_game import run_session

View = namedtuple('View', 'sheet tiles entries pick category zoom marker day minute')
VIEW = re.compile(
    r'ATLAS view sheet=(\d+) tiles=(\d+) entries=(\d+) pick=(-?\d+) '
    r'category=(-?\d+) zoom=(\d+) marker=(-?\d+) day=(\d+) time=(\d+)')
INK = re.compile(r'ATLAS ink id=(\d+) sheet=(\d+) branch=(\w+) x=(-?\d+) y=(-?\d+)')


def verify(text):
    for line in text.splitlines():
        if 'ATLAS ' in line or 'STREET_JOIN' in line:
            print(line)
    assert not re.search(r'HOME (miss|recover|failed)|WEST travel|HOURS (wait|sleep)|save=0',text)
    assert 'STREET_JOIN id=0' in text and 'STREET_ANSWER' not in text
    assert text.count('STALL closed scene=0 ')==1 and 'STALL closed scene=1 ' not in text
    assert 'HOME loaded site=1 ' in text and 'HOME exit site=1 ' in text
    assert INK.findall(text)==[
        ('72','0','Street','1090','246'),
        ('16','0','Story','1390','5'),
        ('17','0','Story','-2950','-124'),
        ('120','0','Rest','-613','-421'),
    ],INK.findall(text)

    # Within each journal visit even M, F, V, T and E leave solar time and
    # explored ground unchanged. A street-only M visit follows the last J.
    visits=[]
    for block in re.finditer(r'HOURS journal day=(\d+) minute=(\d+)(.*?)HOURS close day=(\d+) minute=(\d+)',text,re.S):
        assert block.group(1,2)==block.group(4,5)
        views = [View(*map(int,row)) for row in VIEW.findall(block[3])]
        assert views and len({(v.day,v.minute,v.tiles) for v in views})==1,views
        assert all(v.sheet==0 and 0<v.tiles<96 for v in views)
        assert 'ATLAS ink' not in block[3]
        visits.append(views)
    assert len(visits)==5,len(visits)
    blank, shore, stall, house, restored=visits
    assert len(blank)>=4 and all(v.entries==0 and v.pick==v.marker==-1 for v in blank)
    assert (shore[0].entries,shore[0].pick)==(2,16),shore
    assert (stall[0].entries,stall[0].pick)==(3,17),stall
    assert blank[0].tiles<=shore[0].tiles<stall[0].tiles<=house[0].tiles
    assert [v.pick for v in house[:3]]==[17,72,17],house
    assert [(v.category,v.entries) for v in house[3:7]]==[(0,2),(2,1),(7,1),(-1,4)],house
    assert house[7].zoom and house[7]==house[8] and not house[9].zoom,house
    assert [v.marker for v in house[-2:]]==[17,-1],house
    assert house[0][:7]==restored[0][:7],restored
    assert restored[-1].marker==17
    street=[View(*map(int,row)) for row in VIEW.findall(text.split('HOME exit site=1 ')[-1])]
    assert [(v.entries,v.pick,v.marker) for v in street]==[(4,17,17),(4,17,-1)],street
    assert street[0].tiles==restored[0].tiles and street[0][7:]==street[1][7:]
    print('PASS fog %d -> %d cells, first contact, no duplicates, story/street/rest, '
          'selection, filters, zoom, same maps, frozen clock, bedside reload and guidance.' %
          (blank[0].tiles,restored[0].tiles))


if __name__=='__main__':
    sys.argv += ['--market','--hours','--atlas']
    import capture_witness as c
    with tempfile.TemporaryDirectory(prefix='atlas-',dir=c.PROJECT.parent/'Saved') as folder:
        verify(run_session(c,folder))
