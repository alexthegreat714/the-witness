"""Inputs for deterministic walkthrough and longer NullRHI traversal checks."""
def plan():
    keys={}
    def tap(i,key):
        assert i not in keys
        keys[i]=key
    for i,k in [(2,'L'),(7,'Two'),(12,'One'),(20,'M'),(42,'One')]:tap(i,k)
    frame=55;stops=[]
    for area,times in [(1,[111,134,180]),(2,[103,147,126]),(3,[105,51,130]),(4,[65]),(5,[84]),(6,[84]),(7,[65])]:
        if area!=1:
            tap(frame,'M');tap(frame+16,['','One','Two','Three','Four','Five','Six','Seven'][area]);frame+=31
        for j,t in enumerate(times):
            stops.append((frame,frame+t,area,j))
            tap(frame,'P');tap(frame+t,'E');tap(frame+t+14,['One','Two','One'][j]);tap(frame+t+24,'E')
            frame+=t+34
    tap(frame,'M');tap(frame+27,'Eight');frame+=46
    return keys,stops,frame
KEYS,STOPS,LENGTH=plan()
def route(i):
    out=[]
    if i==0:out.append('FOV 78')
    if i in KEYS:out.append('Input.+key '+KEYS[i]+' 1')
    if i-1 in KEYS:out.append('Input.-key '+KEYS[i-1])
    return out
