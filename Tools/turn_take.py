"""Frame-for-frame inspection of the end of the net rack conversation."""
from types import SimpleNamespace
from pathlib import Path
import sys, re
sys.argv+=['--market','--street','--console-editor','--hd']
import capture_witness as c
c.WARM=50
c.LIFE=True
c.LENGTH=555-c.WARM
c.SAMPLES={t-c.WARM:i for i,t in enumerate(range(390,546))}
commands={6:['Input.+key V 1'],7:['Input.-key V'],14:['Input.+key V 1'],15:['Input.-key V'],
          21:['Input.+key H 1'],22:['Input.-key H'],
          48:['BugItGo 1020 -108 103 -12 76 0','Walk','FOV 56']}
c.night_route=SimpleNamespace(route=lambda t:commands.get(t,[]))
def setup(cmd,out):
    global folder
    folder=out
    cmd[cmd.index('-corelimit=4')]='-corelimit=8'
    cmd.remove('-forcelogflush')
    cmd.extend(['-WitnessQuality=2','-TurnTrace','-UserDir='+out.as_posix()+'/User','-NoSaveConfig'])
c.main(display_trial=setup)
if '--play' in sys.argv:
    log=(folder/'session.log').read_text(errors='replace')
    assert all(m not in log for m in ('Ensure condition failed','Fatal error','Failed to compile Material'))
    assert 'STREET_PHASE id=0 phase=6' in log and 'STREET_PHASE id=0 phase=7' in log
    assert len(list(folder.glob('view*.png')))==len(c.SAMPLES)
    print('PASS full take', folder)
