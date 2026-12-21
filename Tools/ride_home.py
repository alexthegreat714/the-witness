"""Isolated walk to the donkey, ride, dismount, door, mattress, wake."""
import re
import sys
import tempfile
from pathlib import Path
from types import SimpleNamespace
sys.argv.extend(['--market', '--console-editor'])
import capture_witness as c
from test_hours_game import run_session

buttons={}
def tap(at,k,n=1):
    buttons.setdefault(at,[]).append('Input.+key '+k+' 1')
    buttons.setdefault(at+n,[]).append('Input.-key '+k)

tap(18,'J')
tap(24,'Y')
tap(28,'Six')
tap(38,'E')
tap(44,'T')
tap(51,'J')
tap(58,'T')
tap(70,'Y')
tap(92,'W',142)
tap(128,'J')
tap(137,'Y')
tap(145,'Three')
tap(149,'E')
tap(160,'J')
tap(251,'E')
tap(262,'Y')
tap(276,'P')
tap(331,'E')
tap(360,'E')
tap(375,'P')
tap(449,'E')
tap(462,'Six')
tap(498,'J')
tap(511,'Three')
tap(517,'E')
tap(525,'J')
tap(537,'E')
tap(552,'Six')
tap(571,'Right')
tap(586,'Left')
tap(613,'E')
tap(758,'U')
tap(844,'E')
def route(frame):
    actions=buttons.get(frame,[]).copy()
    if frame in (67,89,122,191,211,233,315,350,430,450,470,594,739,880):
        actions.append('GetAll BP_FirstPersonCharacter_C ActorLocation')
    return actions
c.night_route=SimpleNamespace(route=route)
c.WARM=0
c.LENGTH=885
samples=[65,88,121,151,186,205,229,255,270,316,350,447,492,507,580,606,659,735,877]
if '--film' in sys.argv:
    samples=[*range(53,128),*range(162,311),*range(322,359),*range(375,498),*range(535,739)]
c.SAMPLES={f:i for i,f in enumerate(samples)}
def verify(log):
    assert not re.search('Fatal error|Ensure condition|save=0|HOME (failed|recover)',log)
    # E at the entrance, from across the room, must not open the bed.
    assert re.findall('HOME (enter|miss|bed) ',log)==['enter','miss','bed','bed']
    assert re.findall(r'HITCH (mount|dismount|blocked|no-room|track)',log)==['mount','dismount']
    assert re.findall(r'HOME (track|enter|bed|cancel|wake|exit) ',log)==['track','enter','bed','cancel','bed','wake','exit']
    assert log.count('HOURS sleep ')==1 and 'HOME wake site=1' in log and 'minute=1260 sleeps=1' in log
    assert 'HOURS wait ' not in log and 'WEST travel' not in log
    positions=re.findall(r'HITCH (?:mount|dismount) x=([-.\d]+)',log)
    assert float(positions[0])-float(positions[1])>1210,positions
    print('PASS donkey controls, bedside only, journal and mounted locks, wake, exit')
if __name__=='__main__':
    if '--editor-null' in sys.argv:
        with tempfile.TemporaryDirectory(prefix='Ride-',dir=c.PROJECT.parent/'Saved') as temp:
            log=run_session(c,temp)
            for row in log.splitlines():
                if 'HITCH ' in row or 'ActorLocation =' in row: print(row)
            verify(log)
    else:
        c.main()
