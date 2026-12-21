"""Matched offscreen clothing checks. Call via the Argus desktop gateway with --play."""
import sys
from types import SimpleNamespace
sys.argv += ['--market','--street','--console-editor']
import capture_witness as c

# Standing eye height and lens for each camera mark in this preview session.
marks={
    29:('-314 -100 104 -9 40 0',45),
    69:('-115 58 104 -6 43 0',36),
    102:('117 84 104 -8 119 0',42),
    139:('510 14 103 -12 -84 0',64),
    179:('1396 56 104 -10 26 0',58),
    214:('1620 -311 110 -16 16 0',54),
    248:('272 183 104 -11 174 0',49),
}

def camera(frame):
    actions=[]
    for t,key in ((6,'V'),(14,'V'),(21,'H')):
        if frame==t: actions.append('Input.+key '+key+' 1')
        if frame==t+1: actions.append('Input.-key '+key)
    if frame in marks:
        pose,lens=marks[frame]
        actions+=['BugItGo '+pose, 'Walk',f'FOV {lens}']
    return actions

c.night_route=SimpleNamespace(route=camera)
c.LIFE=True
c.WARM=64
c.LENGTH=284
c.SAMPLES={f:i for i,f in enumerate((9,25,61,95,132,171,207,241,277))}
if '--film' in sys.argv:
    # No tweening. Keep the first marks and timing identical to the before
    # take and extend the scene with held shots for motion checks.
    marks.update({
        283:('-373 -11 104 -9 27 0',45),
        374:('153 67 104 -7 126 0',42),
        465:('288 -71 104 -10 -54 0',50),
        545:('437 -75 104 -10 -24 0',48),
        624:('831 5 100 -11 19 0',57),
        711:('1519 81 105 -11 60 0',43),
        792:('1513 -165 110 -14 -27 0',50),
        872:('0 67 100 -46 72 0',36),
    })
    c.LENGTH=915
    c.SAMPLES={f:i for i,f in enumerate([*c.SAMPLES,*(t for start in tuple(marks)[7:]
                                      for t in range(start+18,min(start+78,913)))])}
if __name__=='__main__':c.main()
