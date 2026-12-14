"""CPU-only input and save-readback check for the alternate-origin campaign."""
from pathlib import Path
import subprocess,os,time,sys
sys.argv.append('--pilgrim')
import capture_witness as c
out=c.ROOT/'Unreal/Saved'/('FordCheck-'+time.strftime('%H%M%S'))
scripts=out/'Binaries'
scripts.mkdir(parents=True)
for i in range(-10,288):
    actions=[cmd for cmd in c.banks_route(i) if not cmd.startswith('Shot ')]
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
print('Testing Sychar with NullRHI',out,flush=True)
with open(out/'stdout.log','w') as f:
    p=subprocess.Popen(args,cwd=c.PROJECT.parent,stdin=subprocess.DEVNULL,stdout=f,stderr=subprocess.STDOUT,creationflags=subprocess.CREATE_NO_WINDOW)
    print(p.pid,flush=True)
    try:p.wait(150)
    except subprocess.TimeoutExpired:
        p.terminate()
        raise
msg=log.read_text(errors='ignore')
for line in msg.splitlines():
    if 'BANKS ' in line or 'Fatal error' in line:print(line[:200])
assert p.returncode==0 and msg.count('stage=12 origin=7')==2 and 'caller Caller_4_6' in msg and 'save=0' not in msg and 'stage=13 origin=7' in msg
print('Sychar passed.')
