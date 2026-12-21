"""Play a chronicle beginning and photograph the outfit at the Jordan.

Default is the student. Use --auxiliary for a separate recruit session.
"""
import math
import sys
sys.argv += ['--banks','--console-editor']
import capture_witness as capture

def origin_route(frame):
    tick=frame
    commands=[]
    # Use the new-game menu in a preview slot. No persistent checkpoints.
    origin={6:'Three' if '--auxiliary' in sys.argv else 'Two',10:'Five',14:'Two',
            24:'Three',30:'E',38:'One',46:'E',54:'Two',62:'E',70:'Three',78:'E',
            90:'H',168:'V',272:'R'}
    if tick in origin:commands.append('Input.+key '+origin[tick]+' 1')
    if tick-1 in origin:commands.append('Input.-key '+origin[tick-1])
    if tick==99:commands.append('Input.+key W 1')
    if tick==119:commands.append('Input.-key W')
    for a,b,axis,amount in [(182,235,'X',177.),(185,214,'Y',-8.),(242,286,'X',-32.)]:
        if a<=tick<b:
            v=amount/.1695*math.sin(math.pi/(2*(b-a)))*math.sin(math.pi*(tick-a+.5)/(b-a))
            commands.append(f'Input.+key Mouse{axis} {v:.5f}')
        if tick==b: commands.append('Input.-key Mouse'+axis)
    return commands

capture.banks_route=origin_route
capture.WARM=60
capture.LENGTH=314
capture.SAMPLES={f:i for i,f in enumerate((110,150,181,210,238,303))}
if __name__=='__main__': capture.main()
