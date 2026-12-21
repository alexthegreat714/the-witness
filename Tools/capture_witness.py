"""Prepare/execute a bounded standalone player test. Use the approved Argus launcher for --play."""
from pathlib import Path
from datetime import datetime
import subprocess,sys,os,time,shutil
ROOT=Path(__file__).resolve().parents[1]
UE=Path(os.environ.get("UE_WITNESS","D:/Games/Epic Games/UE_5.9"))
PROJECT=ROOT/"Unreal"/"Witness.uproject"
EDITOR=UE/"Engine/Binaries/Win64"/("UnrealEditor-Cmd.exe" if '--console-editor' in sys.argv else "UnrealEditor.exe")
FPS=24
PILGRIM='--pilgrim' in sys.argv or '--recruit' in sys.argv
ROADS='--roads' in sys.argv
MARKET='--market' in sys.argv
NIGHT='--night' in sys.argv or '--full' in sys.argv or MARKET
BANKS='--banks' in sys.argv or PILGRIM or ROADS or NIGHT
ERRAND='--errand' in sys.argv
CLOUDS='--clouds' in sys.argv
GROVE='--grove' in sys.argv
WATER='--water' in sys.argv or CLOUDS or GROVE
LENGTH=384 if GROVE else 288 if CLOUDS else 432 if WATER else 654 if ERRAND else 240
SHORE='--blockout' not in sys.argv
WARM=365 if SHORE else 120
MAP=('Galilee/FirstLight' if '--first-light' in sys.argv else 'Galilee/Lakeside') if SHORE else 'CapernaumShore'
HARBOR=SHORE and '--first-light' not in sys.argv and '--lakeside' not in sys.argv
if HARBOR:MAP='Harbor/MarketDay'
CAST='--cast' in sys.argv
if CAST:MAP='Villagers/Landing'
if ERRAND:MAP='FirstCatch/Kinneret' if '--kinneret' in sys.argv else 'FirstCatch/Landing'
if WATER:MAP='FirstCatch/Kinneret'
if BANKS:
    MAP='FirstCatch/Kinneret'
    LENGTH=284 if PILGRIM else 1376
PORTRAITS='--portraits' in sys.argv
STREET='--street' in sys.argv
HOURS='--hours' in sys.argv
ATLAS='--atlas' in sys.argv
LIFE='--life' in sys.argv
if LIFE:
    assert HOURS and not ATLAS and not any(arg in sys.argv for arg in ('--home-detail','--home-film','--street','--reel'))
if ATLAS:
    assert HOURS and not any(arg in sys.argv for arg in ('--home-detail','--home-film','--street','--reel'))
if HOURS:
    assert MARKET and not STREET
    if LIFE:import life_route as night_route
    elif ATLAS:import atlas_route as night_route
    else:import hours_route as night_route
    LENGTH=night_route.LENGTH
    WARM=88
elif STREET:
    assert MARKET and not PORTRAITS
    import street_route as night_route
    LENGTH=night_route.LENGTH
    WARM=88
elif MARKET:
    if PORTRAITS:import portrait_route as night_route
    elif '--dialogue' in sys.argv:import dialogue_route as night_route
    else:import market_route as night_route
    LENGTH=night_route.LENGTH
    WARM=405
    if '--dialogue' in sys.argv or PORTRAITS:WARM=85
elif NIGHT:
    import night_route
    LENGTH=night_route.LENGTH
    WARM=480
elif ROADS:
    import roads_route
    LENGTH=roads_route.LENGTH
    WARM=480
STRIDE=3 if ROADS or NIGHT else 2 if BANKS else 1
if MARKET:STRIDE=2
if STREET:STRIDE=1
if MARKET and '--errands' in sys.argv:
    STRIDE=60
    WARM=90
    LENGTH+=720
REEL=MARKET and '--reel' in sys.argv
if PORTRAITS:
    assert MARKET and REEL
SAMPLES={i:n for n,i in enumerate(
    (i for _,a,b in night_route.reel() for i in range(a,b)) if REEL else range(0,LENGTH,STRIDE))}
SEVEN='--seven' in sys.argv
if SEVEN:
    assert NIGHT and not MARKET and '--full' in sys.argv and not REEL
    WARM=145
    stops=night_route.market_route.schedule(lambda *args:None,1936)[1]
    # Retain the continuous input, but photograph only these real-time windows.
    cuts=[('Home',0,1),('Landing',47,119),('Lamp',411,483),
          ('Squall',971,1067),('Dawn',1965,2037),
          ('Stalls',stops['Stall']+112,stops['Stall']+208),
          ('The toll',stops['Booth']+125,stops['Booth']+197),
          ('Bread',stops['Supplies']+92,stops['Supplies']+140)]
    if '--ledger' in sys.argv:
        # Film the end of the same route. Give each speaker breathing room
        # and let the player study each side of the ledger in turn.
        start=stops['Booth']+160
        assert [night_route.keys[start+i] for i in (0,14,28,42,56)]==['E','E','A','D','E']
        waits=[(start+14,48),(start+28,30),(start+42,36),(start+56,98)]
        night_route.keys={i+sum(d for k,d in waits if i>=k):v for i,v in night_route.keys.items()}
        cuts=[('The toll',start-33,start+231),('Bread',stops['Supplies']+304,stops['Supplies']+352)]
    LENGTH=cuts[-1][2]+1
    SAMPLES={i:n for n,i in enumerate(i for _,a,b in cuts for i in range(a,b))}
# Offscreen regression shot list. Only the isolated editor test world
# receives these camera moves. Include both a relocated face and the original.
if '--residents' in sys.argv:
    assert BANKS and not (MARKET or NIGHT or PILGRIM or ROADS)
    WARM=156
    LENGTH=608
    SAMPLES={i:n for n,i in enumerate([1,18,31,*range(89,281),*range(320,440),*range(480,600)])}
if HOURS:
    SAMPLES={frame:i for i,frame in enumerate(night_route.SHOTS)}
    if '--home-film' in sys.argv:
        # Keep every simulation frame during the rest and wake-up. Trim pauses
        # between moves but never retime a camera blend or fabricate a frame.
        night_route.keys,kept,LENGTH=night_route.home_film()
        SAMPLES={frame:i for i,frame in enumerate(kept)}
    elif '--home-detail' in sys.argv:
        # Check the hanging edge of the blanket from the threshold and
        # from the bedside, then inspect the pillow at the start of sleep.
        night_route.keys={10:'T',25:'P',120:'E',158:'P',234:'E',244:'Six',259:'E'}
        SAMPLES={f:i for i,f in enumerate((116,154,221,232,254,268,276,356))}
        LENGTH=360
def banks_route(frame):
    if '--residents' in sys.argv:
        keys={5:'L',15:'Three',24:'Three',36:'H'}
        views={44:'-476 -69 102 -11 -90 0',281:'494 -208 103 -9 18 0',440:'117 84 104 -11 119 0'}
        steps=[]
        if frame in keys:steps.append('Input.+key '+keys[frame]+' 1')
        if frame-1 in keys:steps.append('Input.-key '+keys[frame-1])
        if frame in views:steps+=['BugItGo '+views[frame],'FOV 45']
        if frame in (79,317,477):steps.append('GetPlayerViewPoint')
        return steps

    # P steers the first-person pawn toward the active objective using movement
    # input. Only the three-day journey to the Jordan changes map coordinates.
    keys={14:'L',23:'Three',32:'Three',45:'P',103:'E',108:'P',165:'E',
          173:'Two',180:'One',187:'Three',193:'P',217:'E',222:'P',311:'E',
          316:'P',364:'E',369:'P',458:'E',464:'P',536:'E',549:'Two',
          553:'P',607:'E',623:'One',628:'P',691:'E',696:'P',764:'E',
          769:'P',824:'E',840:'Three',844:'P',900:'E',911:'One',
          925:'P',1008:'E',1012:'P',1068:'E',1110:'P',1158:'E',
          1170:'One',1180:'One',1194:'Two',1206:'E',1220:'J',1226:'Three',1232:'J'}
    # Finish all twenty scenes before exit. Capture this section in a sparser
    # sequence than the walk so the earlier visuals keep most of the runtime.
    for i in range(19):
        keys[1240+i*6]=['Two','One','Three'][i%3]
        keys[1243+i*6]='E'
    if PILGRIM:
        keys={2:'Y',6:'Three' if '--recruit' in sys.argv else 'Two',10:'Five',14:'Two',
              24:'Three',30:'E',38:'One',46:'E',54:'Two',62:'E',70:'Three',78:'E',
              80:'P',170:'Q',180:'One',190:'E',197:'J',201:'Two',206:'J',212:'P',265:'E'}
    result=[]
    if frame in (-110,-43):result.append('Shot filename={directory}/pre%03d.png -nosuffix'%(-frame))
    if frame==0:result.append('FOV 78')
    if PILGRIM:
        if frame==150:result.append('Input.+key W 1')
        if frame==159:result.append('Input.-key W')
    if frame in keys:result.append('Input.+key '+keys[frame]+' 1')
    if frame-1 in keys:result.append('Input.-key '+keys[frame-1])
    return result
def grove_route(frame):
    """Approach the olive, tilt down to the herbs and turn toward the sunlit bank."""
    from math import sin,pi
    result=[]
    if frame in (-210,-105,-45):result.append('Shot filename={directory}/pre%03d.png -nosuffix'%(-frame))
    if frame==-22:result+=['FOV 78','Input.+key H 1']
    if frame==-21:result.append('Input.-key H')
    for start,end in [(14,52),(292,327)]:
        if frame==start:result.append('Input.+key W 1')
        if frame==end:result.append('Input.-key W')
    for start,end,axis,degrees in [(49,105,'X',-72),(67,114,'Y',13),
                                  (125,178,'Y',-25),(147,263,'X',142),
                                  (207,247,'Y',10),(268,326,'X',-70),
                                  (285,313,'Y',2),(334,371,'X',24)]:
        # Midpoint sine steps ease in and out and integrate to the desired angle.
        if start<=frame<end:
            v=degrees/.1695*sin(pi/(2*(end-start)))*sin(pi*(frame-start+.5)/(end-start))
            result.append(f'Input.+key Mouse{axis} {v:.5f}')
        if frame==end:result.append('Input.-key Mouse'+axis)
    return result
def cloud_route(frame):
    # Same walk as the skiff test. Hold still for a sky motion comparison,
    # then look along the ridge and back to the landing.
    from math import sin, pi
    result=[]
    if frame in (-210,-105,-45):
        result.append('Shot filename={directory}/pre%03d.png -nosuffix'%(-frame))
    for start,end,key in [(2,65,'W'),(4,5,'H')]:
        if frame==start:result.append('Input.+key '+key+' 1')
        if frame==end:result.append('Input.-key '+key)
    for start,end,rate in [(173,219,-3.3),(226,272,3.3)]:
        if start<=frame<end:
            v=rate*sin(pi*(frame-start+.5)/(end-start))
            result.append(f'Input.+key MouseX {v:.4f}')
        if frame==end:result.append('Input.-key MouseX')
    return result
def water_route(frame):
    result=[]
    for start,end,key in [(2,65,'W'),(72,73,'B'),(102,394,'W'),(129,130,'V'),
                          (208,209,'V'),(257,258,'V'),(264,289,'D'),
                          (304,305,'V'),(317,345,'A'),(395,409,'S'),(422,423,'B')]:
        if frame==start:result.append('Input.+key '+key+' 1')
        if frame==end:result.append('Input.-key '+key)
    return result
def route(frame):
    result=[]
    for start,end,key,amount in [
        (5,33,'W',1),(33,57,'MouseX',-19.25),(96,120,'MouseX',19.25),
        (120,154,'W',1),(154,170,'MouseX',30.5),
        (260,302,'MouseX',-19.9),(330,351,'MouseX',16.56),
        (352,397,'S',1),(397,419,'MouseX',30.4),
        (450,472,'MouseX',-30.4),(472,492,'W',1),
        (494,510,'MouseX',-23.2)]:
        if frame==start:result.append(f'Input.+key {key} {amount}')
        if frame==end:result.append('Input.-key '+key)
    for pos,key in [(59,'E'),(172,'E'),(191,'Two'),(214,'One'),(237,'Three'),(304,'E'),(421,'E'),(511,'E'),(600,'Two'),(620,'J')]:
        if frame==pos:result.append(f'Input.+key {key} 1')
        if frame==pos+1:result.append('Input.-key '+key)
    if frame in (58,510):result.append('FOV 48')
    if frame==419:result.append('FOV 84')
    if frame in (94,448,609):result.append('FOV 90')
    return result
def plan():
    steps=[]
    for frame in range(-WARM,LENGTH+3):
        cmds=[]
        if frame==-WARM:cmds+=['t.MaxFPS 24','DisableAllScreenMessages']
        if frame==-WARM and SHORE:cmds+=['r.MotionBlurQuality 0','r.ScreenPercentage 100','r.Streaming.FullyLoadUsedTextures 1']
        if frame in (0,75,160,222):cmds+=['GetPlayerViewPoint','GetAll BP_FirstPersonCharacter_C ActorLocation']
        if not (BANKS or CAST or ERRAND or WATER) and frame==15:cmds+=['Input.+key W 1']
        if not (BANKS or CAST or ERRAND or WATER) and frame==75:cmds+=['Input.-key W']
        # Force initial texture/mesh preparation before the recorded quest starts.
        if ERRAND and not WATER and frame in (-210,-105,-45):
            cmds+=['Shot filename={directory}/pre%03d.png -nosuffix'%(-frame)]
        if NIGHT:
            if 0<=frame<LENGTH:cmds+=night_route.route(frame)
        elif ROADS:cmds+=roads_route.route(frame)
        elif BANKS:cmds+=banks_route(frame)
        elif GROVE:cmds+=grove_route(frame)
        elif CLOUDS:cmds+=cloud_route(frame)
        elif WATER:cmds+=water_route(frame)
        elif ERRAND:cmds+=route(frame)
        elif CAST:
            if frame in (-230,-172,-119,-66,-28):cmds+=['Shot filename={directory}/pre%03d.png -nosuffix'%(-frame)]
            if frame==6:cmds+=['Input.+key W 1']
            if frame==34:cmds+=['Input.-key W']
            if frame==28:cmds+=['Input.+key MouseX -7.4']
            if frame==56:cmds+=['Input.-key MouseX']
            if frame==58:cmds+=['FOV 32']
            if frame==111:cmds+=['FOV 90','Input.+key MouseX 7.4']
            if frame==139:cmds+=['Input.-key MouseX']
            if frame==140:cmds+=['Input.+key W 1']
            if frame==177:cmds+=['Input.-key W','Input.+key MouseX 10.4']
            if frame==192:cmds+=['Input.-key MouseX','FOV 51']
        elif HARBOR:
            if frame in (-230,-172,-119,-66,-28):cmds+=['Shot filename={directory}/pre%03d.png -nosuffix'%(-frame)]
            if frame==82:cmds+=['Input.+key MouseX 5.7']
            if frame==127:cmds+=['Input.-key MouseX']
            if frame==211:cmds+=['Input.+key MouseX -5.4']
            if frame==238:cmds+=['Input.-key MouseX']
        else:
            if frame==87:cmds+=['Input.+key MouseX 2.5']
            if frame==159:cmds+=['Input.-key MouseX']
            if frame==168:cmds+=['Input.+key W 1']
            if frame==220:cmds+=['Input.-key W']
        if frame in SAMPLES:cmds+=['Shot filename={directory}/view%04d.png -nosuffix'%SAMPLES[frame]]
        if frame==LENGTH+2:cmds+=['quit']
        else:cmds+=['defer exec {directory}/Binaries/%04d.txt'%(frame+WARM+1)]
        steps.append('\n'.join(cmds)+'\n')
    return steps
def main(*,display_trial=None):
    steps=plan()
    assert EDITOR.is_file() and PROJECT.is_file() and (PROJECT.parent/'Content'/(MAP+'.umap')).is_file()
    mats=list((PROJECT.parent/'Content'/('Galilee/Surfaces' if SHORE else 'Study')).glob('M_*.uasset'))
    assert len(mats)>=(14 if SHORE else 9)
    count=len(SAMPLES)
    assert sum('Shot filename={directory}/view' in x for x in steps)==count and steps[-1]=='quit\n'
    if HARBOR:
        harbor=PROJECT.parent/'Content/Harbor'
        assert len(list((harbor/'Surfaces').glob('M_*.uasset')))==9
        assert len(list((harbor/'Meshes').glob('SM_*.uasset')))>=10 and len(list((harbor/'Market').glob('SM_*.uasset')))==3
    print('Plan OK.',MAP,len(mats),'material files,',count,'stills in',LENGTH,'steps at',FPS,'fps.',flush=True)
    if '--play' not in sys.argv:return
    if not os.environ.get('ARGUS_3090_URL'):sys.exit('Argus desktop gateway required')
    sys.path.insert(0,str(ROOT.parents[1]))
    from common.argus_provenance import current
    from common.forge_resources import forge_gpu_block
    if not current():sys.exit('No verified initiating task for this capture')
    blocked=forge_gpu_block('desktop')
    if blocked:sys.exit(blocked)
    target=Path(os.environ.get('WITNESS_CAPTURES',str(ROOT/'Captures'))).resolve()
    target.mkdir(parents=True,exist_ok=True)
    if shutil.disk_usage(target).free<8*2**30:sys.exit('Insufficient capture disk headroom')
    import psutil
    for p in psutil.process_iter(['pid','name']):
        if p.info['name'] in ('UnrealEditor-Cmd.exe','UnrealEditor.exe'):
            try:
                if str(PROJECT).lower() in [arg.lower() for arg in p.cmdline()] and '-RenderOffscreen' in p.cmdline():
                    sys.exit('A Witness capture is already active')
            except psutil.NoSuchProcess:pass
    out=target/datetime.now().strftime('%Y%m%d-%H%M%S')
    macro=out/'Binaries'
    macro.mkdir(parents=True)
    (out/'frames.txt').write_text(str(count))
    if SEVEN:
        import json
        (out/'cuts.json').write_text(json.dumps(cuts,indent=2))
    if REEL:
        import json
        (out/'segments.json').write_text(json.dumps(night_route.reel(),indent=2))
    assert ' ' not in str(out)
    for i,s in enumerate(steps):
        (macro/('%04d.txt'%i)).write_text(s.format(directory=out.as_posix()),encoding='ascii')
    log=out/'session.log'
    cmd=[str(EDITOR),str(PROJECT),'/Game/'+MAP,'-game','-RenderOffscreen','-windowed',
        '-ResX=1280','-ResY=720','-ForceRes','-nosound','-unattended','-NoSplash','-nop4',
        '-NoScreenMessages','-NoLoadingScreen','-NoVSync','-NoTrace','-UseFixedTimeStep','-FPS=24',
        '-NoAsyncShaderCompile','-corelimit=4','-Exec='+(macro/'0000.txt').as_posix(),
        '-abslog='+str(log),'-forcelogflush']
    if SHORE:
        cache=PROJECT.parent/'DerivedDataCache'/'Playback'
        cache.mkdir(exist_ok=True,parents=True)
        # Keep Epic's precompiled global shaders in front of our writable cache.
        cmd+=['-DDC=(InstalledEnginePak,Local)','-LocalDataCachePath='+cache.as_posix(),'-DDC-ForceMemoryCache','-NoZenAutoLaunch','-Multiprocess']
    if '--inline-shaders' in sys.argv:
        cmd+=['-noshaderworker']
    print('Output',out,flush=True)
    if ERRAND or WATER:cmd+=['-WitnessPreview']
    if BANKS:cmd+=['-WitnessPreview','-BanksPreview']
    if MARKET:cmd+=['-MarketPreview']
    if MARKET and '--head-preview' in sys.argv:
        cmd+=['-MerchantHeadPreview']
    if MARKET and '--house-lens' in sys.argv:cmd+=['-HouseLens']
    if MARKET and '--sun-check' in sys.argv:cmd+=['-CheckCookedSun']
    if LIFE:cmd+=['-LifePreview']
    if PORTRAITS:cmd+=['-PortraitPreview']
    if STREET:cmd+=['-StreetPreview']
    if '--dialogue' in sys.argv or '--errands' in sys.argv or SEVEN or PORTRAITS or STREET:
        cmd.remove('-nosound')
        cmd+=['-sound','-DeterministicAudio']
    if (PORTRAITS or STREET) and '--hd' in sys.argv:
        cmd[cmd.index('-ResX=1280')]='-ResX=1920'
        cmd[cmd.index('-ResY=720')]='-ResY=1080'
        cmd+=['-NoScreenMessages']
    if display_trial:
        display_trial(cmd,out)
    proc=subprocess.Popen(cmd,cwd=PROJECT.parent,stdin=subprocess.DEVNULL,
        creationflags=subprocess.BELOW_NORMAL_PRIORITY_CLASS|subprocess.CREATE_NO_WINDOW)
    start=time.monotonic()
    try:
        while proc.poll() is None:
            elapsed=int(time.monotonic()-start)
            if elapsed>1200:raise TimeoutError('Unreal session exceeded 20 minutes')
            print('elapsed',elapsed,'frames',len(list(out.glob('view*.png'))),flush=True)
            try:proc.wait(timeout=20)
            except subprocess.TimeoutExpired:pass
    finally:
        if proc.poll() is None:
            proc.terminate()
            proc.wait(timeout=30)
    print('Engine exit',proc.returncode,flush=True)
    if proc.returncode:sys.exit('Unreal session failed. See session.log')
    if not all((out/('view%04d.png'%i)).is_file() for i in range(count)):
        sys.exit('Incomplete capture. Inspect log and any remaining stills.')
    print('All frames saved. Inspect actual movement before encoding with ffmpeg.')
if __name__=='__main__':main()
