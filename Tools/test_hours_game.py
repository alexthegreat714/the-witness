"""Run the home, daylight cycle and market trip in an isolated Unreal player."""
import re
import subprocess
import sys
import tempfile
from pathlib import Path


def run_session(c, name):
    folder=Path(name)
    scripts=folder/'Binaries'
    scripts.mkdir()
    for tick,step in enumerate(c.plan()):
        commands=[s for s in step.splitlines() if not s.startswith('Shot ')]
        (scripts/('%04d.txt'%tick)).write_text('\n'.join(commands).format(directory=folder.as_posix())+'\n')
    log=folder/'session.log'
    cmd=[str(c.UE/'Engine/Binaries/Win64/UnrealEditor-Cmd.exe'),str(c.PROJECT),'/Game/'+c.MAP,
        '-game','-nullrhi','-NoShaderCompile','-nosound','-unattended','-nop4','-NoSplash','-NoTrace',
        '-NoLoadingScreen','-UseFixedTimeStep','-FPS=24','-corelimit=4','-WitnessPreview','-BanksPreview',
        '-MarketPreview','-Exec='+(scripts/'0000.txt').as_posix(),'-abslog='+str(log),'-forcelogflush',
        '-DDC=(InstalledEnginePak,Local)','-LocalDataCachePath='+(c.PROJECT.parent/'DerivedDataCache/Playback').as_posix(),
        '-DDC-ForceMemoryCache','-NoZenAutoLaunch','-Multiprocess']
    if getattr(c,'LIFE',False):cmd.append('-LifePreview')
    if '--house-lens' in sys.argv:cmd.append('-HouseLens')
    proc=subprocess.run(cmd,cwd=c.PROJECT.parent,stdin=subprocess.DEVNULL,stdout=subprocess.DEVNULL,
                        stderr=subprocess.STDOUT,creationflags=subprocess.CREATE_NO_WINDOW,timeout=480)
    text=log.read_text(errors='replace')
    for s in text.splitlines():
        if any(k in s for k in ('HOME ','HOURS ','STALL closed','SKY minute','save=0','Fatal error','Ensure condition','Error:')):
            print(s)
    assert not proc.returncode and not any(err in text for err in ('Fatal error','save=0','Ensure condition'))
    return text

def verify(text):
    assert 'HOURS handwriting=1' in text
    assert 'HOURS wait ' not in text and 'WEST travel area=' not in text
    assert not re.search(r'HOME (recover|failed|miss)\b',text)
    events=re.findall(r'HOME (enter site=\d+|lamp|chest|cancel|exit)\b|HOURS (closed|sleep)\b|(STALL closed scene=0)\b',text)
    sequence=[home or clock or stall for home,clock,stall in events]
    assert sequence==['enter site=1','lamp','chest','cancel','sleep','sleep','sleep','sleep','exit',
                      'closed','enter site=1','sleep','exit','STALL closed scene=0'],sequence
    assert text.count('HOME track site=0 ')==2
    assert text.count('HOME bed site=1 ')==text.count('HOME preview site=1 ')==6
    assert re.search(r'HOME lamp site=1 .*lamp=0\b',text)
    assert 'HOME window site=1' in text
    assert 'HOME loaded site=1 shutters=1 lamp=0 lead=0' in text
    assert re.search(r'HOME resume site=1 .*minute=126\d sleeps=4 lamp=0',text)
    assert re.search(r'HOME enter site=1 .*sleeps=4 lamp=0',text)
    preview=re.search(r'HOME preview site=1 (day=\d+ minute=\d+ sleeps=0 )',text)
    assert preview and 'HOME cancel site=1 '+preview[1] in text
    # Both the outdoor and indoor book stay open longer than one clock tick.
    reads=re.findall(r'HOURS (journal|map|map-close|sheet|close|sleep|turn) day=(\d+) minute=(\d+)',text)
    start=None
    journals=[]
    for action,day,minute in reads:
        if action=='journal':
            assert start is None
            start=(day,minute)
            journals.append((int(day),int(minute)))
        elif action in ('sleep','turn'):
            assert start is None,'Time advanced while the book was open'
        else:
            assert start==(day,minute), (action,day,minute,start)
            if action=='close':start=None
    assert start is None and len(journals)==9,journals
    day=journals[0][0]
    # Natural walking takes a few minutes. Tracking and previewing a different
    # watch must leave us in the same morning, still able to sort the catch.
    assert all(d==day and 372<=m<=385 for d,m in journals[:3]),journals
    assert re.search(r'HOME enter site=1.*?HOURS journal .*?HOURS close .*?HOME lamp',text,re.S)
    assert re.search(r'HOME cancel.*?HOURS journal .*?HOURS close .*?HOURS sleep',text,re.S)
    assert set(re.findall(r'HOURS sheet .*page=(\d+)',text))==set('012345')
    assert re.search(r'HOURS sheet .*page=3',text)
    assert len(re.findall(r'HOURS map .*mission=0 page=3',text))==2
    assert len(re.findall(r'HOURS map-close .*mission=0 page=3',text))==2
    sleeps=[tuple(map(int,v)) for v in re.findall(r'HOURS sleep day=(\d+) minute=(\d+) period=(\d+)',text)]
    assert sleeps==[(day,661,5),(day,841,8),(day+1,1080,12),(day+1,1260,13),(day+1,360,0)],sleeps
    wakes=re.findall(r'HOME wake site=1 .*minute=(\d+) sleeps=(\d+) lamp=0\b',text)
    assert [(int(m),int(n)) for m,n in wakes]==[(m,n) for n,(_,m,_) in enumerate(sleeps,1)],wakes
    for (d,m),(expected_day,wake,_) in zip(journals[3:8],sleeps):
        assert d==expected_day and 0<=m-wake<=1,(d,m,wake)
    for period,verse in [(5,'Acts 10:9'),(8,'Mt 20:5'),(12,'Mk 13:35'),(13,'Lk 12:38'),(0,'Mt 20:1')]:
        assert f'period={period} verse={verse} ' in text,verse
    # Verify the settled world lighting, ignoring the intermediate frames
    # during the camera fade. Live time may already have advanced one minute.
    lighting={}
    for minute,sun,moon in re.findall(r'SKY minute=(\d+) night=\d settled=1 elevation=[\d.-]+ sun=([\d.]+) moon=([\d.]+).*rig=1111',text):
        lighting[int(minute)]=(float(sun),float(moon))
    def settled(m):
        assert m in lighting or m+1 in lighting,(m,lighting)
        return lighting.get(m,lighting.get(m+1))
    assert settled(661)[0]>settled(841)[0]>settled(1080)[0]>settled(1260)[0]==0,lighting
    assert settled(661)[1]==0 and settled(1260)[1]>0 and settled(360)[0]>0,lighting
    assert re.search(r'HOURS closed .*period=13 .*open=0 mission=0',text)
    assert re.search(r'HOURS sleep .*minute=360 period=0 .*open=1 mission=0',text)
    assert re.search(r'HOURS journal .*open=1 mission=1 page=0',text)

if __name__=='__main__':
    sys.argv += ['--market', '--hours', '--check-door']
    import capture_witness as c
    with tempfile.TemporaryDirectory(prefix='hours-',dir=c.PROJECT.parent/'Saved') as name:
        verify(run_session(c,name))
    print('PASS home entry, lamp and chest, preview cancellation, five sleeps, all pages, both maps, sunset, moonlight, closed market and dawn catch.')
