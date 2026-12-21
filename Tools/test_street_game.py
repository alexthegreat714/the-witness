"""Run an isolated, CPU-only UE take including the real speaker and player inputs."""
import subprocess, sys, re, tempfile
from pathlib import Path
sys.argv += ['--market', '--street']
import capture_witness as c
with tempfile.TemporaryDirectory(prefix='street-',dir=c.ROOT/'Unreal/Saved') as name:
    folder=Path(name)
    scripts=folder/'Binaries'
    scripts.mkdir()
    for tick,step in enumerate(c.plan()):
        commands=[s for s in step.splitlines() if not s.startswith('Shot ')]
        steps_to_end = c.LENGTH + c.WARM - tick
        for when, key in ((30, 'J'), (26, 'Six'), (20, 'J')):
            if steps_to_end == when:
                commands.insert(0, 'Input.+key '+key+' 1')
            if steps_to_end == when-1:
                commands.insert(0, 'Input.-key '+key)
        (scripts/('%04d.txt'%tick)).write_text('\n'.join(commands).format(directory=folder.as_posix())+'\n')
    log=folder/'session.log'
    cmd=[str(c.UE/'Engine/Binaries/Win64/UnrealEditor-Cmd.exe'),str(c.PROJECT),'/Game/FirstCatch/Kinneret',
        '-game','-nullrhi','-NoShaderCompile','-sound','-DeterministicAudio','-unattended','-nop4','-NoSplash','-NoTrace',
        '-NoLoadingScreen','-UseFixedTimeStep','-FPS=24','-corelimit=4','-WitnessPreview','-BanksPreview',
        '-MarketPreview','-StreetPreview','-Exec='+(scripts/'0000.txt').as_posix(),'-abslog='+str(log),'-forcelogflush',
        '-DDC=(InstalledEnginePak,Local)','-LocalDataCachePath='+(c.PROJECT.parent/'DerivedDataCache/Playback').as_posix(),
        '-DDC-ForceMemoryCache','-NoZenAutoLaunch','-Multiprocess']
    if '--head-preview' in sys.argv or '--check-head-fallback' in sys.argv:
        cmd.append('-MerchantHeadPreview')
    proc=subprocess.run(cmd,cwd=c.PROJECT.parent,stdin=subprocess.DEVNULL,stdout=subprocess.DEVNULL,
                        stderr=subprocess.STDOUT,creationflags=subprocess.CREATE_NO_WINDOW,timeout=480)
    lines=log.read_text(errors='replace').splitlines()
    for i,s in enumerate(lines):
        if ('STREET_' in s and ('STREET_EAR' not in s or i%24==0)) or any(k in s for k in ('PRACTICE ','save=0','Fatal error','Ensure condition','Error:')):
            print(s)
    text='\n'.join(lines)
    if '--head-preview' in sys.argv or '--check-head-fallback' in sys.argv:
        results=re.findall(r'MARKET HEAD (\d) fallback, preview stage (\d+)', text)
        print('Head preview fallback probes',results)
        if '--check-head-fallback' in sys.argv:
            assert len(results)==5 and set(results)=={(str(i),'0') for i in range(5)}, results
        else:
            verified=re.findall(r'MARKET HEAD verified (\w+), scale ', text)
            assert len(verified)==5 and not results, (verified,results)
    assert not proc.returncode and not any(err in text for err in ('Fatal error','save=0','Ensure condition','Missing street VO','Missing face'))
    played=re.findall(r'STREET_VO Street00_(\d) .*audio=1',text)
    answer=1 if '--join' in sys.argv else 2 if '--ask' in sys.argv else 0
    assert played==['0','1',str(2+answer)],played
    if answer:
        assert text.count('STREET_ANSWER')==1
        assert f'STREET_ANSWER id=0 answer={answer} pawn=1 move=1 look=1' in text
        assert 'PRACTICE craft=1' in text if answer==1 else 'insight=1' in text
    else:
        assert 'STREET_ANSWER' not in text
        if '--leave' in sys.argv:assert 'STREET_LEAVE id=0' in text
        else:assert 'STREET_JOIN' not in text
    assert 'STREET_PHASE id=0 phase=6' in text
    expected=3 if answer==1 else 4 if answer==2 else 2 if '--leave' in sys.argv else 1
    assert f'STREET_JOURNAL net={expected}' in text
    print('UE street route passed',answer,played)
