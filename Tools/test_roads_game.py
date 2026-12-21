"""Play Western Galilee or --night [--full] through the UE pawn and HUD without a renderer."""
from pathlib import Path
import subprocess,os,time,sys,re
import capture_witness as c
if c.NIGHT:
    if '--walk' in sys.argv or '--feast' in sys.argv:
        sys.exit('Choose the fishing story or a legacy route separately.')
    if c.MARKET:import market_route as r
    else:import night_route as r
else:
    import roads_route as r
out=c.ROOT/'Unreal/Saved'/('RoadCheck-'+time.strftime('%H%M%S'))
scripts=out/'Binaries';scripts.mkdir(parents=True)
actions={}
last=r.LENGTH
for i in range(last):actions[i]=list(r.route(i))
if '--boat-book' in sys.argv:
    assert c.NIGHT and not c.MARKET and '--retry' not in sys.argv
    # Read the journal in the middle of the squall. A wait and travel key
    # must have no effect. Resume the exact inputs of the original crossing.
    start=963
    actions={i+(112 if i>=start else 0):row for i,row in actions.items()}
    for i,k in [(0,'J'),(6,'T'),(14,'Four'),(21,'M'),(28,'One'),(60,'M'),(94,'One'),(102,'J')]:
        actions[start+i]=['Input.+key '+k+' 1']
        actions[start+i+1]=['Input.-key '+k]
    last+=112
if '--walk-away' in sys.argv:
    assert c.MARKET and '--market-only' in sys.argv
    # Hold A (strafe left, along the open aisle) during the widow's first
    # offer. Return and pay once. Use the real player inputs, never teleport.
    start=r.STOPS['Widow']
    extra=130
    # The normal approach is only 20 frames. Allow 50 more on the return.
    # Each marker is also the previous sale's final E. Keep its release.
    actions={i+(0 if i<start+2 else extra if i<start+48 else extra+50):v for i,v in actions.items()}
    for offset,key,hold in [(9,'P',1),(33,'E',1),(51,'A',32)]:
        actions[start+offset]=['Input.+key '+key+' 1']
        actions[start+offset+hold]=['Input.-key '+key]
    last+=extra+50
if '--walk' in sys.argv:
    # Walk between towns in both axes. Steering around bends is done in UE test mode.
    actions={2:['Input.+key L 1'],3:['Input.-key L'],6:['Input.+key Two 1'],7:['Input.-key Two'],10:['Input.+key One 1'],11:['Input.-key One'],
             14:['Input.+key M 1'],15:['Input.-key M'],18:['Input.+key One 1'],19:['Input.-key One'],23:['Input.+key F9 1'],24:['Input.-key F9']}
    last=4200
if '--feast' in sys.argv:
    # Use the Capernaum prologue and the actual Jordan testimony screen, then
    # take the hill road, ask the witnesses and return to the same story page.
    actions={i:[a for a in c.banks_route(i) if not a.startswith('Shot ')] for i in range(-10,1190)}
    for i,key in [(1191,'J'),(1195,'M'),(1199,'Three'),(1203,'T'),(1208,'M'),(1212,'J'),
                  (1220,'M'),(1225,'Three'),(1236,'P'),(1341,'E'),(1355,'Three'),(1365,'E'),
                  (1375,'P'),(1426,'E'),(1440,'One'),(1450,'E'),(1457,'Q'),(1460,'E'),
                  (1468,'P'),(1598,'E'),(1612,'Two'),(1622,'E'),(1630,'M'),(1642,'Eight'),(1652,'Two'),(1658,'E')]:
        actions[i]=['Input.+key '+key+' 1']
        actions[i+1]=['Input.-key '+key]
    last=1670
if '--errands' in sys.argv and not c.NIGHT:
    # Leave time in each settlement for both walkers to arrive before moving on.
    actions={}
    for i,k in [(2,'L'),(7,'Two'),(12,'One'),(20,'M'),(42,'One'),
                (2100,'M'),(2116,'Two'),(4200,'M'),(4216,'Three')]:
        actions[i]=['Input.+key '+k+' 1']
        actions[i+1]=['Input.-key '+k]
    last=6350
for i in range(-10,last+1):
    step=actions.get(i,[])
    step.append('quit' if i==last else 'defer exec '+(scripts/('%05d.txt'%(i+11))).as_posix())
    (scripts/('%05d.txt'%(i+10))).write_text('\n'.join(step)+'\n')
log=out/'run.log'
args=[str(c.UE/'Engine/Binaries/Win64/UnrealEditor-Cmd.exe'),str(c.PROJECT),'/Game/FirstCatch/Kinneret',
      '-game','-nullrhi','-NoShaderCompile','-nosound','-unattended','-nop4','-NoSplash','-NoTrace',
      '-NoLoadingScreen','-UseFixedTimeStep','-FPS=24','-corelimit=4','-WitnessPreview','-BanksPreview',
      '-Exec='+(scripts/'00000.txt').as_posix(),'-abslog='+str(log),'-forcelogflush',
      '-DDC=(InstalledEnginePak,Local)','-LocalDataCachePath='+(c.PROJECT.parent/'DerivedDataCache/Playback').as_posix(),
      '-DDC-ForceMemoryCache','-NoZenAutoLaunch','-Multiprocess']
print('Testing fisher' if c.NIGHT else 'Testing roads',out,flush=True)
if c.MARKET:args+=['-MarketPreview']
if '--voice' in sys.argv:
    args.remove('-nosound')
    args+=['-sound','-DeterministicAudio']
with open(out/'stdout.log','w') as f:
    p=subprocess.Popen(args,cwd=c.PROJECT.parent,stdin=subprocess.DEVNULL,stdout=f,stderr=subprocess.STDOUT,creationflags=subprocess.CREATE_NO_WINDOW)
    print(p.pid,flush=True)
    # A cold checkout must build mesh and audio caches before the first input.
    try:p.wait(480)
    except subprocess.TimeoutExpired:
        p.terminate()
        raise
msg=log.read_text(errors='ignore')
for line in msg.splitlines():
    if 'WEST ' in line or (c.NIGHT and 'FISHER ' in line) or 'Fatal error' in line or 'save=0' in line:
        print(line.split('Display: ')[-1])
assert p.returncode==0 and 'save=0' not in msg and 'Ensure condition failed' not in msg
if '--boat-book' in sys.argv:
    checks=re.findall(r'HOURS (journal|map|map-close|close) day=(\d+) minute=(\d+) period=(\d+)',msg)
    assert [p[0] for p in checks[:4]]==['journal','map','map-close','close'],checks
    assert len({v[1:] for v in checks[:4]})==1 and checks[0][-1]=='13',checks
    assert 'HOURS wait' not in msg and 'WEST travel area=' not in msg
    print('Squall paused for reading. The watch and boat were preserved.')
if '--walk-away' in sys.argv:
    exits=re.findall(r'WALKAWAY stall=2 coins=1 debt=12 distance=(\d+) pawn=1 move=1 look=1',msg)
    assert len(exits)==1 and int(exits[0])>=440, 'No free-camera exit from the widow’s offer'
    assert re.findall(r'STALL closed scene=2 answer=(\d+) coins=(\d+) debt=(\d+)',msg)==[('1','2','12')]
    if '--voice' in sys.argv:
        first=msg.split('WALKAWAY stall=2')[0]
        assert 'FISHER_VO Widow1 ' in first and 'FISHER_VO Widow0 ' not in first
    print('Walked away with free camera and original balance. One sale after returning.')
if '--voice' in sys.argv:
    played=re.findall(r'FISHER_VO (\w+) duration=[\d.]+ audio=1',msg)
    assert played and 'Missing Fisher VO' not in msg, 'Offline mixer failed'
    required=['Sort0','Widow1','Clerk'] if c.MARKET else ['Nets','Gale','Dawn']
    if '--full' in sys.argv:required+=['Scene7','Scene12','Scene15','Scene22','Scene25']
    assert set(required)<=set(played),played
    if '--full' in sys.argv and not c.MARKET:
        assert 'FACIAL background=38/38' in msg, 'Background face, eye or hair binding failed'
        assert 'FACIAL sections=84' in msg and 'UV=8' in msg and 'Missing face' not in msg
        hits=set(re.findall(r'FACE_CUE (\w+ \w+) parts=[1-9]',msg))
        for pair in ('Gale Hanan','Haul Eleazar','Widow1 Widow','Scene10 Wounded','Scene15 Menahem','Scene21 Miriam'):
            assert pair in hits, 'Missing facial performance for '+pair
        print('Facial playback verified across five missions',len(hits),'distinct matches')
    print('Mixer verified',len(set(played)),'distinct cues')
if c.NIGHT:
    states=re.findall(r'FISHER mode=(\d+) scene=(\d+)\b',msg)
    expected=('4','28') if '--full' in sys.argv else ('2','0')
    if c.MARKET:
        expected=('2','7' if '--market-only' in sys.argv else '17')
        assert 'joints=35/35 sections=71' in msg and 'STALL 30 mesh sections' in msg
        if '--market-only' not in sys.argv:
            assert msg.count('SUPPORT steadied')>=2
            assert re.findall(r'ARBEL bend=(\d+)',msg)==list('12345')
            if '--rest' in sys.argv:
                # Check the focused pawn actually stops moving before F and
                # proceeds beyond that point on the way to Simon's stairs.
                feet=[int(x) for x in re.findall(r'FEET 11/0 (-?\d+)',msg)]
                assert feet and feet[-1]>100,feet
        print(*[line.split('Display: ')[-1] for line in msg.splitlines() if any(k in line for k in ('FEET ','ARBEL ','STALL '))][-21:],sep='\n')
    assert states and states[-1]==expected, f'Expected FISHER mode, scene {expected}, last states {states[-3:]}'
    assert 'save=1' in msg, 'Missing successful save round trip'
    if '--clerk' in sys.argv:
        assert re.search(r'FISHER mode=4 scene=28 .*route=4 save=1',msg), 'Clerk route was not open'
    if '--full' in sys.argv:
        assert 'NIGHT family skiff seized=1' in msg
        if '--clerk' not in sys.argv:
            assert 'NIGHT family skiff seized=0' in msg
    if '--retry' in sys.argv:
        assert msg.count('FISHER mode=1 scene=0 watch=8 catch=2')>=2
    if '--pentecost' in sys.argv:
        assert re.search(r'HOURS scene day=\d+ minute=720 period=5 verse=Jn 4:6 ',msg)
        assert re.search(r'HOURS scene day=\d+ minute=540 period=2 verse=Acts 2:15 ',msg)
        assert re.search(r'HOURS scene day=\d+ minute=540 period=2 verse=Mk 15:25 ',msg)
        assert re.search(r'HOURS scene day=\d+ minute=370 period=0 verse=Mk 16:2 ',msg)
        scenes=[tuple(map(int, row)) for row in re.findall(
            r'CALENDAR scene stop=(\d+) day=(\d+) minute=(\d+) week=(\d+) weekday=(\d+) final=(\d+)',msg)]
        assert [row[0] for row in scenes]==list(range(20)), scenes
        assert [row[1]-scenes[10][1] for row in scenes[10:]]==[0,1,2,3,4,5,5,5,7,56]
        assert [row[4] for row in scenes[10:]]==[0,1,2,3,5,5,5,5,0,0]
        assert [row[0] for row in scenes if row[5]]==list(range(10,19))
        assert scenes[-1][3]==scenes[18][3]+7
        print('PASS rolling weeks, entry through tomb, seven weeks to Pentecost and story references.')
        assert re.search(r'BANKS stage=17 origin=0 page=20 .*report=1 save=1',msg), 'Missing Pentecost'
elif '--errands' in sys.argv:
    for role in [113,115,120,124,128,130]:
        assert msg.count(f'ERRAND depart id={role} ')==1,role
        assert re.search(rf'ERRAND arrival id={role} leg=3 ',msg),role
    assert 'ERRAND depart id=119 ' not in msg
    print('All six town routes reached their stops. The Tiberias mission contact stayed in place.')
elif '--walk' in sys.argv:
    assert 'WEST loop complete' in msg
    assert re.findall(r'WEST walked into (\d+)',msg)==list("4267351")
    assert msg.count('WEST travel area=')==1, 'Unexpected respawn on foot'
elif '--feast' in sys.argv:
    # Try the Cana key from the book first, then on the standalone map.
    journal=msg.split('HOURS journal ',1)[1].split('HOURS close ',1)
    assert len(journal)==2 and 'WEST travel' not in journal[0] and 'HOURS wait' not in journal[0]
    assert journal[0].startswith('day=') and journal[0].split('period=',1)[0]==journal[1].split('period=',1)[0]
    assert 'HOURS map-close ' in journal[0] and msg.count('WEST travel area=3')==1
    assert re.findall(r'WEST complete job=(\d+)',msg)==['6','7','8']
    assert 'WEST returned to campaign stage=16' in msg
    # A visit to Cana costs travel and work time. Returning to the pending
    # story must not fast forward a second time to the following noon.
    arrive=re.search(r'CALENDAR scene stop=0 day=(\d+) minute=720 ',msg)
    back=re.search(r'CALENDAR return stop=0 day=(\d+) minute=(\d+) ',msg)
    assert arrive and back and arrive[1]==back[1] and 720<int(back[2])<1080
    assert 'BANKS stage=16 origin=0 page=1' in msg
    assert re.search(r'BANKS stage=16 .*report=[123] save=1',msg)
else:
    assert sorted(map(int,re.findall(r'WEST complete job=(\d+)',msg)))==list(range(13))
    assert 'WEST returned to campaign stage=0' in msg
print('Fisher route passed.' if c.NIGHT else 'Road route passed.')
