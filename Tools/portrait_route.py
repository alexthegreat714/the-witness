"""Live control sequence. No teleporting or view changes outside the game."""
import sys
import dialogue_route as source

keys = source.keys.copy()
# Time for Miriam's weighing instruction, the offer and the reply before walking.
def pause(at,ticks):
    global keys
    keys = {(t if t<at else t+ticks):k for t,k in keys.items()}
pause(1610,24)
pause(1174,22)
pause(744,68)
LENGTH=max(keys)+30

def route(frame):
    actions=[]
    if frame in keys:actions.append('Input.+key '+keys[frame]+' 1')
    if frame-1 in keys:actions.append('Input.-key '+keys[frame-1])
    return actions

def reel():
    stops=[('Approach',607,724),('Miriam',724,808),('Widow',984,1089),
           ('Magdala',1316,1486),('Cook',1617,1696),('Clerk',1912,1979),
           ('Account',2035,2140)]
    if '--checks' in sys.argv:
        checks=[(name+' '+str(i),i,i+1) for name,a,b in stops for i in (a+11,(a+b)//2,b-7)]
        if '--walk' in sys.argv:
            checks.extend(('Between '+str(i),i,i+1) for i in (516,584,888,923,1252,1285,1528,1577,1730,1770,1802,1831))
        return sorted(checks,key=lambda s:s[1])
    return stops
