"""Unreal quality checks on an isolated preview. Use Argus for every rendered run.

Default is a dry run. --headless invokes the real game under NullRHI.
--play captures four views of all three tiers and samples uncapped frame times.
--movie --play records a 24 Hz Ultra walk and fisherman sequence separately.
--match --play repeats the pre-rebuild camera marks at their exact simulation ticks.
--reference --play requests a paused path tracing study outside the gameplay tests.
"""
from pathlib import Path
import sys, json, subprocess, re, statistics, math
from types import SimpleNamespace
from datetime import datetime
sys.argv+=['--market','--street','--console-editor','--hd']
import capture_witness as c

def shadow_control():
    """Re-run the same editor build and overrides with pre-conversion caster meshes."""
    import shutil, tempfile
    project=c.PROJECT.parent
    saved=project/'Saved'/'Reconstruction'
    old=json.loads((saved/'preCasterInventory.json').read_text())
    new=json.loads((saved/'inventory.json').read_text())
    orig={row['path']:row['NaniteEnabled'] for row in old}
    changed={row['path'] for row in new if row['NaniteEnabled']=='True' and orig[row['path']]=='False'}
    from market_geometry import broad_caster
    assert changed and changed=={row['path'] for row in new if broad_caster(row['path'])}
    # Keep project and cache paths short on Windows (the DDC caps its root at 119).
    scratch=tempfile.TemporaryDirectory(prefix='VSM-',dir=project/'Saved')
    dst=Path(scratch.name).resolve()
    assert dst.parent==(project/'Saved').resolve() and dst.name.startswith('VSM-')
    shutil.copy2(c.PROJECT,dst/c.PROJECT.name)
    (dst/'Config').mkdir()
    for p in (project/'Config').glob('Default*.ini'):
        # The editor test does not use the Android file server or its credentials.
        config=p.read_text(encoding='utf-8-sig')
        config=re.sub(r'(?im)^SecurityToken=.*$','',config)
        (dst/'Config'/p.name).write_text(config,encoding='utf-8')
    dlls=dst/'Binaries/Win64'
    dlls.mkdir(parents=True)
    for name in ('UnrealEditor-Witness.dll','UnrealEditor.modules','tbb12.dll','tbbmalloc.dll'):
        shutil.copy2(project/'Binaries/Win64'/name,dlls/name)
    for p in (project/'Content').rglob('*'):
        if not p.is_file():continue
        rel=p.relative_to(project/'Content')
        asset='/Game/'+rel.with_suffix('').as_posix()
        source=(saved/'Originals'/rel) if asset in changed else p
        (dst/'Content'/rel.parent).mkdir(exist_ok=True,parents=True)
        shutil.copy2(source,dst/'Content'/rel)
    c.PROJECT=dst/c.PROJECT.name
    return scratch

movie='--movie' in sys.argv
match='--match' in sys.argv
reference='--reference' in sys.argv
stream='--stream-check' in sys.argv
dry='--headless' in sys.argv
assert not (dry and '--play' in sys.argv)
assert sum((dry,movie,match,reference,stream))<=1
c.LIFE=True
c.WARM=50
events={}
samples={}
ranges=[]
def tap(f,k):
    events.setdefault(f,[]).append('Input.+key '+k+' 1')
    events.setdefault(f+1,[]).append('Input.-key '+k)
def mark(f,pos,fov):
    events.setdefault(f,[]).extend(['BugItGo '+pos,'Walk',f'FOV {fov}'])
def shot(f,k): samples[f]=k
views=[
    ('lane','-1720 10 104 -8 0 0',72),
    ('market','117 84 104 -8 119 0',42),
    ('shore','1396 56 104 -10 26 0',58),
    ('grip','1620 -311 110 -16 16 0',54)]
tap(6,'V');tap(14,'V');tap(21,'H')
if stream:
    f=42
    for tier,key in enumerate((None,'Two','Three','One')):
        tap(f,'F7')
        if key:tap(f+4,key)
        events[f+10]=['r.ScreenPercentage','r.Lumen.HardwareRayTracing']
        shot(f+15,'settings-'+str(tier))
        tap(f+19,'BackSpace')
        mark(f+25,*views[0][1:])
        shot(f+65,'lane-'+str(tier))
        f+=73
elif reference:
    mark(36,'-314 -100 104 -9 40 0',45)
    # Offline only. A cold ray tracing pipeline can render a material-less
    # fallback long enough to spoil the entire sample accumulation.
    events[55]=['Pause','r.RayTracing.NonBlockingPipelineCreation 0',
                'r.PathTracing.ProgressDisplay 0','r.PathTracing.SamplesPerPixel 8',
                'r.PathTracing.MaxBounces 5','r.PathTracing.Denoiser 1','viewmode pathtracing']
    # Discard the first accumulation after streaming and shader creation.
    # Allow the final denoiser pass to run on a stationary, paused scene.
    events[182]=['r.PathTracing.InvalidateOnMaterialParameterChange 0',
                 'r.PathTracing.SamplesPerPixel 96']
    events[310]=['ShowFlag.PathTracing','r.PathTracing.SamplesPerPixel']
    shot(328,'stone-pt')
    events[332]=['viewmode lit','Pause']
    f=340
elif match:
    c.WARM=64
    for i,(at,pos,lens) in enumerate(((29,'-314 -100 104 -9 40 0',45),(69,'-115 58 104 -6 43 0',36),
                (102,*views[1][1:]),(139,'510 14 103 -12 -84 0',64),(179,*views[2][1:]),
                (214,*views[3][1:]),(248,'272 183 104 -11 174 0',49))):
        mark(at,pos,lens)
    for i,t in enumerate((9,25,61,95,132,171,207,241,277)):shot(t,str(i))
    f=281
elif not movie:
    f=42
    for tier,key in enumerate(('One','Two','Three')):
        tap(f,'F7');tap(f+5,key)
        shot(f+10,'settings-'+str(tier))
        tap(f+15,'BackSpace')
        f+=20
        for label,pos,fov in views:
            mark(f,pos,fov)
            # Leave transforms and temporal history to settle. Two literal log
            # delimiters, rather than guessed frame numbers, bracket each sample.
            if not dry:
                events[f+52]=['r.Nanite.MaxPixelsPerEdge']
                events[f+174]=['r.SSS.HalfRes']
                ranges.append([tier,label])
                shot(f+181,f'{tier}-{label}')
                f+=196
            else:f+=6
    tap(f,'F7');tap(f+4,'D');tap(f+8,'A');tap(f+12,'Two')
    tap(f+16,'E');tap(f+20,'E');tap(f+24,'BackSpace')
    f+=35
else:
    f=34
    for label,pos,fov in [views[0],('stall','-314 -100 104 -9 40 0',45),
                 ('portrait','-115 58 104 -6 43 0',36),
                 ('lane-edge','272 183 104 -13 174 0',49),
                 views[2], ('grip','1620 -311 110 -22 9 0',61)]:
        mark(f,pos,fov)
        for j in range(72):shot(f+24+j,label+str(j))
        if label=='lane':
            events[f+24]=['Input.+key W 1']
            events[f+86]=['Input.-key W']
        f+=104
c.LENGTH=f+3
c.SAMPLES={t:i for i,t in enumerate(sorted(samples))}
c.night_route=SimpleNamespace(route=lambda t:events.get(t,[]))
def setup(cmd,out):
    if '--before-casters' in sys.argv:
        # Use the same content-keyed cache as the main capture.
        key='-LocalDataCachePath='
        index=next(i for i,s in enumerate(cmd) if s.startswith(key))
        cmd[index]=key+(c.ROOT/'Unreal/DerivedDataCache/Playback').as_posix()
    if stream:
        cmd.append('-WitnessStream')
    else:cmd.append('-WitnessQuality='+('2' if movie or match or reference else '1'))
    cmd[cmd.index('-corelimit=4')]='-corelimit=8'
    # Do not synchronously flush the gameplay and timing log on every frame.
    cmd.remove('-forcelogflush')
    if reference:cmd.append('-ForceDebugViewModes')
    if '--shadow-report' in sys.argv:
        cmd.append('-ini:Engine:[SystemSettings]:r.Shadow.Virtual.NonNanite.NumPageAreaDiagSlots=-1')
    if '--shadow-frames' in sys.argv or ('--shadow-report' in sys.argv and match):
        # Unreal only logs the first queue overflow. Capture its actual per-frame
        # bitfield, leaving time at the end for the asynchronous CSV readback.
        cmd.append(f'-ini:Engine:[SystemSettings]:r.Shadow.Virtual.AccumulateStats={c.WARM+c.LENGTH-18}')
    steps=out/'Binaries'
    if stream:
        init=steps/'0000.txt'
        init.write_text(init.read_text().replace('r.ScreenPercentage 100','').replace('r.Streaming.FullyLoadUsedTextures 1','r.Streaming.FullyLoadUsedTextures 0'))
    elif not (movie or match or reference):
        cmd.remove('-UseFixedTimeStep')
        cmd.remove('-FPS=24')
        cmd.append('-QualityTrace')
        init=steps/'0000.txt'
        init.write_text(init.read_text().replace('t.MaxFPS 24','t.MaxFPS 0').replace('r.Streaming.FullyLoadUsedTextures 1','r.Streaming.FullyLoadUsedTextures 0'))
    (out/'cuts.json').write_text(json.dumps({k:c.SAMPLES[t] for t,k in samples.items()},indent=2))
    (out/'ranges.json').write_text(json.dumps(ranges))
    cmd.extend(['-UserDir='+out.as_posix()+'/User','-NoSaveConfig'])
    global session
    session=out
def verify(text):
    for message in ('Fatal error:', 'Ensure condition failed','Failed to compile Material','missing usage flag Nanite','WITNESS retaining previous planting','WITNESS incomplete HISM','WITNESS unavailable display control'):
        if message in text:raise AssertionError(message)
    tiers=[int(x) for x in re.findall(r'WITNESS quality=(\d)',text)]
    if tiers!=[1,0,1,2,0,2,1]:raise AssertionError(('menu inputs',tiers))
    beds=[int(x) for x in re.findall(r'WITNESS market plants tier=\d HISM=11 roots=(\d+)',text)]
    assert beds==[[1875,3322,4963][t] for t in tiers],beds
    assert text.count('LIGHTS toggle')==2
    print('PASS all three tiers, seven swaps, 11 species, lighting toggle and close')
def headless():
    out=c.PROJECT.parent/'Saved/Reconstruction'/datetime.now().strftime('qa-%H%M%S-%f')
    scripts=out/'Binaries';scripts.mkdir(parents=True)
    for i,s in enumerate(c.plan()):
        actions=[l for l in s.splitlines() if not l.startswith('Shot ')]
        (scripts/f'{i:04d}.txt').write_text('\n'.join(actions).format(directory=out.as_posix())+'\n')
    cmd=[str(c.EDITOR),str(c.PROJECT),'/Game/'+c.MAP,'-game','-nullrhi','-NoShaderCompile','-nosound',
        '-unattended','-NoSplash','-NoLoadingScreen','-NoTrace','-nop4','-UseFixedTimeStep','-FPS=24',
        '-corelimit=4','-WitnessPreview','-BanksPreview','-StreetPreview','-MarketPreview','-LifePreview',
        '-QualityCheck','-UserDir='+out.as_posix()+'/User','-NoSaveConfig','-Exec='+(scripts/'0000.txt').as_posix(),
        '-abslog='+str(out/'session.log'),'-forcelogflush','-DDC=(InstalledEnginePak,Local)',
        '-LocalDataCachePath='+(c.PROJECT.parent/'DerivedDataCache/Playback').as_posix(),'-DDC-ForceMemoryCache','-NoZenAutoLaunch','-Multiprocess']
    print(out,flush=True)
    p=subprocess.run(cmd,cwd=c.PROJECT.parent,creationflags=subprocess.CREATE_NO_WINDOW,timeout=460)
    assert p.returncode==0,p.returncode
    verify((out/'session.log').read_text(errors='replace'))
    prefs=list((out/'User').rglob('WitnessGraphicsTest-*.cfg'))
    assert len(prefs)==1 and prefs[0].read_text().strip()=='1',prefs
    print('PASS saved High in an isolated profile')
def analyze(folder):
    text=(folder/'session.log').read_text(errors='replace')
    verify(text)
    intervals=json.loads((folder/'ranges.json').read_text())
    row=re.compile(r'QUALITY_SAMPLE frame=\d+ wall=([\d.]+) gpu=([\d.]+) game=([\d.]+) render=([\d.]+)')
    data=[]
    inside=False
    for s in text.splitlines():
        if 'r.Nanite.MaxPixelsPerEdge = ' in s and 'GameOverride' in s:
            data.append([])
            inside=True
        if 'r.SSS.HalfRes = ' in s:inside=False
        if not inside:continue
        found=row.search(s)
        if found:data[-1].append(list(map(float,found.groups())))
    assert len(data)==len(intervals),[(i,len(x)) for i,x in enumerate(data)]
    summary=[]
    for (tier,loc),a in zip(intervals,data):
        assert len(a)==122,len(a)
        cols=list(zip(*a[2:]))
        avg=statistics.mean(cols[0])
        stats=dict(tier=tier,view=loc,samples=len(cols[0]),fps=round(1e3/avg,1),
                   p95_ms=round(sorted(cols[0])[math.ceil(len(cols[0])*.95)-1],2),
                   gpu_ms=round(statistics.median(cols[1]),2),game_ms=round(statistics.median(cols[2]),2),
                   render_ms=round(statistics.median(cols[3]),2))
        print(stats);summary.append(stats)
    (folder/'profile.json').write_text(json.dumps(summary,indent=2))
    print('Non-Nanite queue warnings',text.count('Non-Nanite Marking Job Queue overflow'))
if __name__=='__main__':
    if dry:headless()
    elif '--read' in sys.argv:analyze(Path(sys.argv[sys.argv.index('--read')+1]))
    else:
        if '--before-casters' in sys.argv:
            assert match and '--play' in sys.argv and '--shadow-report' in sys.argv
            with shadow_control():
                c.main(display_trial=setup)
        else:
            c.main(display_trial=setup)
        if '--play' in sys.argv and ('--shadow-frames' in sys.argv or ('--shadow-report' in sys.argv and match)):
            from test_shadow_frames import verify as verify_shadows
            verify_shadows(session, before='--before-casters' in sys.argv)
        if '--play' in sys.argv and stream:
            log=(session/'session.log').read_text(errors='replace')
            assert re.findall(r'WITNESS quality=(\d) .*streaming=1',log)==list('0120')
            pct=re.findall(r'r.ScreenPercentage = "([\d.]+)"',log)
            assert list(map(float,pct))==[76,88,100,76],pct
            print('PASS isolated stream graphics changes',pct)
        elif '--play' in sys.argv and not (movie or match or reference):analyze(session)
