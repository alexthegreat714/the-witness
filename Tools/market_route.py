"""Real control events for the dawn chapter and Arbel, at 24 ticks/s."""
import sys
def schedule(tap,start=0,film=False):
    t=start
    stops={}
    def sequence(name,steps):
        nonlocal t
        stops[name]=t
        for delay,key in steps:
            t+=delay
            tap(t,key)
    def action(name,walk,keys):
        sequence(name,[(28 if film else 12,'P'),(walk,'E')]+[(wait if film else max(14,wait//4),k) for wait,k in keys])
    action('Shore',98 if film else 280,[(52,'A'),(30,'D'),(49,'D')])
    action('Stall',321,[(42,'D'),(15,'D'),(18,'D'),(31,'E'),(38,'D'),(31,'E')])
    action('Widow',20,[(51,'D'),(49,'A'),(34,'E')])
    action('Salter',43,[(50,'A'),(43,'D'),(36,'E')])
    action('Cook',68,[(65,'E')])
    action('Booth',148,[(52,'E'),(29,'A'),(22,'D'),(53,'E')])
    action('Supplies',105,[(40,'A'),(22,'D'),(39,'E')])
    if '--market-only' in sys.argv:return t+38,stops
    for scene,walk,reply in [(7,16,'One'),(8,180,'Three'),(9,211,'One'),(10,210,'One'),(11,210,'Three'),(12,111,'One')]:
        if scene in [8,11]:tap(t+5,'C')
        if scene==11:
            # Optional playtest lets the grip run out before getting up again.
            late='--rest' in sys.argv
            if late:walk+=72
            for step in ([91,146,201] if late else [48,78,108,138,168]):tap(t+step,'F')
        sequence('Search'+str(scene),[(20,'P'),(walk,'E'),(68 if film else 6,reply),(39 if film else 6,'BackSpace')])
    action('Donkey',111,[])
    sequence('Gate',[(29,'P'),(360,'E')])
    action('Arbel',141,[])
    sequence('Climb',[(29,'P'),(383,'E'),(48 if film else 10,'Two'),(28 if film else 8,'BackSpace')])
    action('Cave',30,[(39,'D'),(44,'E')])
    return t+44,stops
keys={}
def tap(f,k):
    assert f not in keys
    keys[f]=k
LENGTH,STOPS=schedule(tap,0,True)
# Keep the original real-time cadence during dialogue and in motion. All the
# travel and input between cuts still runs in the same uninterrupted session.
def reel():
    assert '--rest' not in sys.argv and '--market-only' not in sys.argv
    segments=[
        ('Morning catch',34,266),('To market',339,410),
        ('Weigh the catch',553,779),('The widow',832,961),
        ('Magdala',1038,1161),('The cook',1269,1323),
        ('Two lines for one boat',1487,1655),('Bread and oil',1793,1888),
        ('The search',2197,2338),('At the shed',2885,3013),
        ('To the stairs',3057,3186),('The captain',3474,3589),
        ('The halter',3630,3754),('On the road',3860,3914),
        ('Arbel',4123,4210),('The ascent',4370,4625),
        ('Menahem',4665,4773),('The mark',4839,4913)]
    assert all(0<=a<b<=LENGTH for _,a,b in segments)
    assert all(a[2]<=b[1] for a,b in zip(segments,segments[1:]))
    return segments
def route(i):
    actions=['FOV 76'] if i==0 else []
    if i in keys:actions+=['Input.+key '+keys[i]+' 1']
    if i-1 in keys:actions+=['Input.-key '+keys[i-1]]
    return actions
if __name__=='__main__':print(STOPS,LENGTH)
