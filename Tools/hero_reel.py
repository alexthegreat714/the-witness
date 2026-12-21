"""Capture the playable shoulder rig in a fresh Unreal game at a fixed 24 Hz."""
import sys, math
sys.argv += ['--market','--street','--console-editor']
import capture_witness as c
from types import SimpleNamespace

def camera(f):
    keys=[]
    # BugItGo selects a mark for each take. All following movement, camera
    # rotation, shoulder changes, wall entry and crouching use player inputs.
    marks={0:'235 357 124 -4 0 0',432:'-208 0 114 -3 0 0'}
    if f in marks: keys.extend(['BugItGo '+marks[f],'Walk'])
    for a,b,key in [(14,15,'X'),(24,25,'U'),(38,62,'W'),(79,80,'V'),(209,210,'R'),
                    (361,362,'X'),(375,376,'U'),(385,386,'V'),(414,415,'V'),
                    (418,419,'R'),(443,444,'H'), (454,479,'W'),(505,506,'V'),(648,649,'R')]:
        if f==a:keys.append('Input.+key '+key+' 1')
        if f==b:keys.append('Input.-key '+key)
    for a,b,axis,degrees in [(83,106,'X',-12.),(112,135,'Y',-3.),(400,415,'X',12.),
                             (489,570,'X',178.),(519,575,'Y',-8.),(614,666,'X',-35.)]:
        if a<=f<b:
            v=degrees/.1695*math.sin(math.pi/(2*(b-a)))*math.sin(math.pi*(f-a+.5)/(b-a))
            keys.append(f'Input.+key Mouse{axis} {v:.5f}')
        if f==b:keys.append('Input.-key Mouse'+axis)
    return keys

c.night_route=SimpleNamespace(route=camera)
c.WARM=60
c.LENGTH=692
c.SAMPLES={f:i for i,f in enumerate((10,22,36,63,110,174,240,331,448,470,492,540,574,625,682))}
if '--film' in sys.argv:
    c.SAMPLES={f:i for i,f in enumerate(range(8,691))}
if __name__=='__main__':c.main()
