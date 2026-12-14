"""Real campaign keys at 24 ticks/s. P asks the preview pawn to walk, never skips a story beat."""
import sys
keys={}
def tap(i,k):
    assert i not in keys, (i,k)
    keys[i]=k
for i,k in [(2,'One'),(9,'Three'),(16,'One'),(32,'P'),(138,'E'),(144,'P'),(195,'E'),(201,'P'),(251,'E'),(256,'P'),(305,'E'),(315,'P'),(369,'E')]:tap(i,k)
for i in range(624,698,6):tap(i,'E')
for i,key in enumerate("ADAD"):tap(721+10*i,key)
for i in range(791,857,6):tap(i,'E')
for i,key in enumerate("ADAD"):tap(875+10*i,key)
tap(925,'E')
for i in range(938,1110,20):tap(i,'F')
for i in (1150,1195,1238):tap(i,'E')
tap(1328,'Two')
tap(1370,'L')
tap(1540,'B')
tap(1566,'P')
tap(1880,'E')
LENGTH=1936
if '--play' in sys.argv and '--full' not in sys.argv:
    tap(1935,'P')
    tap(2150,'E')
    tap(2190,'A')
    tap(2220,'D')
    tap(2285,'A')
    LENGTH=2380
if '--full' in sys.argv:
    import market_route
    t,_=market_route.schedule(tap,LENGTH)
    route=[2,2,1,1,1,1,1,1,3,1,1,3,1,1,1,2,2,1,3,2,1,1,2,1,1,4,1,2,1]
    for j,answer in enumerate(route):
        if j<17:continue
        if j==27 and '--clerk' in sys.argv:
            tap(t,'Four');tap(t+6,'P')
            t+=136
            for key in ['E','One','One','Three','One','One','One','J','Three','J']:
                tap(t,key);t+=8
            answer=4
        elif j==27:tap(t,'Eight');t+=10
        if j in (8,11):tap(t,'C');t+=6
        tap(t,'P')
        t+= {0:266,1:320,5:152,6:110,8:183,9:211,10:210,11:200,12:99,13:355,17:84,18:87,19:189,20:151,21:337,22:177,24:478,25:376,27:335,28:92}.get(j,15)
        tap(t,'E');tap(t+6,['','One','Two','Three','Four'][answer]);tap(t+12,'BackSpace')
        t+=23
    if '--pentecost' in sys.argv:
        # Walk to the Jordan, watch the baptism and give the courier an account.
        for travel in [125,95,74]:
            tap(t,'P')
            t+=travel
            tap(t,'E')
            t+=12
        for key in ['One','One']:
            tap(t,key);t+=8
        for ch in range(20):
            tap(t,['Two','One','Three'][ch%3]);tap(t+5,'E');t+=10
    LENGTH=t+21
def route(i):
    out=[]
    if i==0:out.append('FOV 78')
    if i in keys:out.append('Input.+key '+keys[i]+' 1')
    if i-1 in keys:out.append('Input.-key '+keys[i-1])
    if i==393:out.append('Input.+key W 1')
    if i==620:out.append('Input.-key W')
    return out

if '--retry' in sys.argv:
    # Leave the sail up long enough to capsize, then play the retry normally.
    keys={i+(66 if i>=925 else 0):k for i,k in keys.items()}
    LENGTH+=66
