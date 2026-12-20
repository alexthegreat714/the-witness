"""One continuous 24 Hz take of the dawn net rack, with optional participation."""
import math
import sys

LENGTH = 410

def route(frame):
    steps = []
    if frame == 0:
        steps += ['FOV 77']
    for start,end,key in [(4,20,'W'), (348,356,'A')]:
        if frame == start:
            steps.append('Input.+key '+key+' 1')
        if frame == end:
            steps.append('Input.-key '+key)
    for start,end,axis,degrees in [(6,47,'X',54.), (14,46,'Y',-10.5),
                                    (70,106,'X',-5.), (114,166,'X',11.),
                                    (192,232,'X',-5.), (305,382,'X',-57.),
                                    (325,367,'Y',10.)]:
        if start <= frame < end:
            arc = math.pi/(end-start)
            n = degrees/.1695*math.sin(.5*arc)*math.sin((frame-start+.5)*arc)
            steps.append(f'Input.+key Mouse{axis} {n:.5f}')
        if frame == end:
            steps.append('Input.-key Mouse'+axis)
    if '--join' in sys.argv or '--ask' in sys.argv or '--leave' in sys.argv:
        keys = {107:'Q', 174:'Two' if '--ask' in sys.argv else 'One'}
        if '--leave' in sys.argv:
            keys = {107:'Q', 128:'S'}
            if frame == 151:steps.append('Input.-key S')
        if frame in keys:steps.append('Input.+key '+keys[frame]+' 1')
        if frame-1 in keys and keys[frame-1]!='S':steps.append('Input.-key '+keys[frame-1])
    return steps
