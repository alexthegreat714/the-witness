"""Run the student's prologue or --recruit, with isolated saves and no renderer."""
from pathlib import Path
import subprocess,os,time,sys,re
sys.argv.append('--pilgrim')
import capture_witness as c
role,route,town=('Roman auxiliary recruit',3,3) if '--recruit' in sys.argv else ("Pharisee's student",6,2)
out=c.ROOT/'Unreal/Saved'/('FordCheck-'+time.strftime('%H%M%S'))
scripts=out/'Binaries'
scripts.mkdir(parents=True)
for i in range(-10,288):
    actions=[cmd for cmd in c.banks_route(i) if not cmd.startswith('Shot ')]
    # A stale mobile keypad sending one of the retired slots must do nothing.
    if i==3:actions.append('Input.+key Eight 1')
    if i==4:actions.append('Input.-key Eight')
    # Every origin can inspect skills before making its first decision.
    for frame,key in ((16,'J'), (19,'Five'), (21,'J')):
        if i==frame:actions.append(f'Input.+key {key} 1')
        if i==frame+1:actions.append(f'Input.-key {key}')
    if i>=287:actions.append('quit')
    else:actions.append('defer exec '+(scripts/('%04d.txt'%(i+11))).as_posix())
    (scripts/('%04d.txt'%(i+10))).write_text('\n'.join(actions)+'\n')
log=out/'run.log'
args=[str(c.UE/'Engine/Binaries/Win64/UnrealEditor-Cmd.exe'),str(c.PROJECT),'/Game/FirstCatch/Kinneret',
      '-game','-nullrhi','-NoShaderCompile','-nosound','-unattended','-nop4','-NoSplash','-NoTrace',
      '-NoLoadingScreen','-UseFixedTimeStep','-FPS=24','-corelimit=4','-WitnessPreview','-BanksPreview',
      '-Exec='+(scripts/'0000.txt').as_posix(),'-abslog='+str(log),'-forcelogflush',
      '-DDC=(InstalledEnginePak,Local)','-LocalDataCachePath='+(c.PROJECT.parent/'DerivedDataCache/Playback').as_posix(),
      '-DDC-ForceMemoryCache','-NoZenAutoLaunch','-Multiprocess']
print('Testing',role,'with NullRHI',out,flush=True)
with open(out/'stdout.log','w') as f:
    p=subprocess.Popen(args,cwd=c.PROJECT.parent,stdin=subprocess.DEVNULL,stdout=f,stderr=subprocess.STDOUT,creationflags=subprocess.CREATE_NO_WINDOW)
    print(p.pid,flush=True)
    try:p.wait(480)
    except subprocess.TimeoutExpired:
        p.terminate()
        raise
msg=log.read_text(errors='ignore')
for line in msg.splitlines():
    if 'BANKS ' in line or 'Fatal error' in line:print(line[:200])
assert p.returncode==0 and 'save=0' not in msg and 'Ensure condition failed' not in msg
assert 'PRACTICE journal open' in msg
assert all(f'BANKS stage=18 origin={route} page={page}' in msg for page in range(4))
assert msg.count(f'BANKS stage=12 origin={route}')==2 and f'BANKS stage=13 origin={route}' in msg
history=re.findall(r'PRACTICE craft=(\d+) trade=(\d+) insight=(\d+) fellowship=(\d+) save=1',msg)
assert [sum(map(int,sample)) for sample in history[:5]]==[0,1,2,3,4],history
# Public source excludes optional Windows name samples. Check playback when installed.
caller=f'Caller_4_{town}'
if (c.PROJECT.parent/'Content/FirstCatch/Banks/Voice'/f'{caller}.uasset').is_file():
    assert 'BANKS caller '+caller in msg
print(role,'passed.')
