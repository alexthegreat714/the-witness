"""Frame times for the cooked player with the Development executable. No editor.

Same four views, three presets and 120-frame samples as display_trial.py.
Uses the staged pak from sky_package.py. Launch through Argus:
  python -B Tools/cooked_trial.py --play --label before
  --csv also records Unreal's per-thread breakdown (adds a little overhead).
Shorter runs for finding a cost:
  --quick 1            one preset only (0 Balanced, 1 High, 2 Ultra)
  --trace              save a CPU trace for Unreal Insights (use with --quick)
  --ab "r.X 0|1;r.Y 0|1"  one view, one preset. Each control is switched to its
                       first value for 90 frames, then back, between baselines.
  --burst 12           pictures of one view, 12 frames apart (--every 3 for a clip), at a fixed time step
                       so that two executables show the same moments
  --set r.X=0,r.Y=1    engine settings for the whole run. The game's quality tier overrides
                       the ones it manages; use --cmd for those
  --cmd "r.X 0;r.Y 1"  with --burst, console commands run after the tier is applied
  --fixed              fixed time step for any run, for matched pictures (timings are not valid)
  --at "x y z pitch yaw 0" --fov 40   a camera of your own; choose it with --view at
  --game "-A -B"       extra switches for the game itself
  --home               pictures inside the house, from the door to the bed (use with --quick)
  --night              start before dawn instead of mid-morning
  --stall              start at the fish stall with all five traders
  --draws              list every mesh draw per view in User/Saved/Profiling (use with --quick)
"""
from pathlib import Path
import json, os, subprocess, sys, time
arg=lambda k,d:sys.argv[sys.argv.index(k)+1] if k in sys.argv else d
LABEL,STAGE,CSV=arg('--label','run'),arg('--stage',None),'--csv' in sys.argv
QUICK,AB,TRACE=arg('--quick',None),arg('--ab',None),'--trace' in sys.argv
EXE,BURST,HOME=arg('--exe',None),int(arg('--burst','0')),'--home' in sys.argv
import display_trial as d
c=d.c
game=c.PROJECT.parent
stage=Path(STAGE) if STAGE else game/'Saved/SkyPlay/Standalone/Windows'
smi=r'C:\Windows\System32\nvidia-smi.exe'
def memory():
    return int(subprocess.check_output([smi,'--query-gpu=memory.used','--format=csv,noheader,nounits'],text=True))
def heat():
    return int(subprocess.check_output([smi,'--query-gpu=temperature.gpu','--format=csv,noheader'],text=True))

START,STOP='r.Nanite.MaxPixelsPerEdge','r.SSS.HalfRes'
def short_plan():
    """Replace the three-preset route with one preset, or one view with switches."""
    d.events.clear();d.samples.clear();d.ranges.clear()
    if HOME:
        # The house walk from capture_witness --home-detail, at its 24 frames a second.
        for i,k in {10:'T',25:'P',120:'E',158:'P',354:'E',364:'Six',379:'E'}.items():d.tap(i,k)
        for i in (90,116,122,123,124,126,130,154,232,352,374,388):d.shot(i,f'home{i:03d}')
        # Frame times beside the bed. The step is fixed, so compare only with other --home runs.
        d.events[238]=[START];d.events[348]=[STOP];d.ranges.append([int(QUICK or 1),'house'])
        c.LENGTH=420;c.SAMPLES={t:i for i,t in enumerate(sorted(d.samples))}
        return
    d.tap(6,'V');d.tap(14,'V');d.tap(21,'H')
    f=40
    if BURST:
        d.mark(f,*next(v for v in d.views if v[0]==arg('--view','market'))[1:])
        d.events[f+10]=[x.strip() for x in arg('--cmd','').split(';') if x.strip()]
        f+=60
        for i in range(BURST):d.shot(f,f'burst{i}');f+=int(arg('--every','12'))
    elif AB:
        d.mark(f,*next(v for v in d.views if v[0]==arg('--view','lane'))[1:])
        f+=60
        def sample(name,frames=90):
            nonlocal f
            d.events.setdefault(f,[]).append(START);d.events.setdefault(f+frames+2,[]).append(STOP)
            d.ranges.append([name,frames]);f+=frames+4
        for item in filter(None,(x.strip() for x in AB.split(';'))):
            name,values=item.rsplit(' ',1);on,off=values.split('|')
            sample('base');d.shot(f,f'{len(d.ranges)}-base');d.events[f+8]=[f'{name} {on}'];f+=38
            sample(item);d.shot(f,f'{len(d.ranges)}-switched');d.events[f+8]=[f'{name} {off}'];f+=38
        sample('base')
    else:
        for label,pos,fov in d.views:
            d.mark(f,pos,fov)
            if '--draws' in sys.argv:d.events[f+30]=[f'r.MeshDrawCommands.DumpStats {label}']
            d.events[f+52]=[START];d.events[f+174]=[STOP]
            d.ranges.append([int(QUICK),label]);d.shot(f+181,label);f+=196
    c.LENGTH=f+3
    c.SAMPLES={t:i for i,t in enumerate(sorted(d.samples))}

def short_report(folder):
    import re,statistics as st
    row=re.compile(r'QUALITY_SAMPLE frame=\d+ wall=([\d.]+) gpu=([\d.]+) game=([\d.]+) render=([\d.]+)')
    data=[];inside=False
    for s in (folder/'session.log').read_text(errors='replace').splitlines():
        if START+' = ' in s:data.append([]);inside=True
        elif STOP+' = ' in s:inside=False
        elif inside and (m:=row.search(s)):data[-1].append([float(x) for x in m.groups()])
    assert len(data)==len(d.ranges),(len(data),len(d.ranges))
    rows=[]
    for name,a in zip(d.ranges,data):
        w,g,m,r=zip(*a[2:])
        rows.append(dict(name=name[0] if AB else name[1],n=len(w),fps=round(1e3/st.mean(w),1),p95=round(sorted(w)[int(len(w)*.95)],1),
            gpu=round(st.median(g),2),game=round(st.median(m),2),render=round(st.median(r),2)))
    for i,r in enumerate(rows):
        gain=''
        if AB and r['name']!='base':
            near=(rows[i-1]['render']+rows[i+1]['render'])/2,(rows[i-1]['game']+rows[i+1]['game'])/2,(rows[i-1]['gpu']+rows[i+1]['gpu'])/2
            gain='  saves render %.2f game %.2f gpu %.2f'%(near[0]-r['render'],near[1]-r['game'],near[2]-r['gpu'])
        print(r,gain)
    (folder/'profile.json').write_text(json.dumps(rows,indent=1))

def player():
    """Hard-link the stage and add the Development executable beside the libraries."""
    home=game/'Saved/Reconstruction/CookedTrial'
    exe=Path(EXE) if EXE else game/'Binaries/Win64/Witness.exe'
    for p in stage.rglob('*'):
        if not p.is_file() or p.name=='Witness-Win64-Shipping.exe' or p.parent==stage:continue
        q=home/p.relative_to(stage)
        q.parent.mkdir(parents=True,exist_ok=True)
        if q.exists() and os.path.samefile(p,q):continue
        q.unlink(missing_ok=True)
        os.link(p,q)
    q=home/'Witness/Binaries/Win64/Witness.exe'
    if not (q.exists() and os.path.samefile(exe,q)):
        q.unlink(missing_ok=True)
        os.link(exe,q)
    return q

def main():
    if arg('--at',None):d.views.append(('at',arg('--at',None),int(arg('--fov','40'))))
    if QUICK or AB or BURST or HOME:short_plan()
    if CSV:
        for f,cmds in d.events.items():
            if 'r.Nanite.MaxPixelsPerEdge' in cmds:cmds.append('csvprofile start')
            if 'r.SSS.HalfRes' in cmds:cmds.insert(0,'csvprofile stop')
    steps=c.plan()
    if '--play' not in sys.argv:
        print('Plan OK',len(steps),'steps, stage',stage);return
    sys.path.insert(0,str(c.ROOT.parents[1]))
    from common.argus_provenance import current
    from common.forge_resources import forge_gpu_block
    if not os.environ.get('ARGUS_3090_URL') or not current():sys.exit('Approved desktop task required')
    block=forge_gpu_block('desktop')
    if block:sys.exit(block)
    while heat()>=70:print('Cooling',heat(),flush=True);time.sleep(10)
    exe=player()
    out=game/'Saved/Reconstruction/cooked'/f'{LABEL}-{time.strftime("%m%d-%H%M%S")}'
    macro=out/'Binaries';macro.mkdir(parents=True)
    for i,s in enumerate(steps):
        s=s.replace('t.MaxFPS 24','t.MaxFPS 0').replace('r.Streaming.FullyLoadUsedTextures 1','r.Streaming.FullyLoadUsedTextures 0')
        (macro/f'{i:04d}.txt').write_text(s.format(directory=out.as_posix()),encoding='ascii')
    (out/'ranges.json').write_text(json.dumps(d.ranges))
    log=out/'session.log'
    cmd=[str(exe),'/Game/'+c.MAP,'-RenderOffscreen','-windowed','-ResX=1920','-ResY=1080','-ForceRes','-NoVSync',
         '-nosound','-unattended','-NoSplash','-NoLoadingScreen','-NoScreenMessages','-NoTrace','-nop4','-NoSaveConfig',
         '-WitnessPreview','-BanksPreview','-MarketPreview','-StreetPreview','-LifePreview','-QualityTrace','-WitnessQuality='+(QUICK or '1'),
         '-UserDir='+out.as_posix()+'/User','-abslog='+str(log),'-Exec='+(macro/'0000.txt').as_posix()]
    if BURST or HOME or '--fixed' in sys.argv:cmd+=['-UseFixedTimeStep','-FPS='+('24' if HOME else '45')]
    if '--night' in sys.argv:cmd.append('-LodgingPreview')
    if '--stall' in sys.argv:cmd.remove('-LifePreview')
    if arg('--set',None):cmd.append('-dpcvars='+arg('--set',None))
    cmd+=arg('--game','').split()
    if TRACE:
        cmd.remove('-NoTrace');cmd+=['-trace=cpu,frame','-statnamedevents','-tracefile='+str(out/'run.utrace')]
    print('Output',out,flush=True)
    # The result is CPU bound, so other programs matter. Record their load, and run
    # at the priority a foreground game gets instead of the capture tool's low one.
    import psutil
    before=psutil.cpu_percent(3)
    p=subprocess.Popen(cmd,cwd=exe.parent,stdin=subprocess.DEVNULL,
        creationflags=subprocess.CREATE_NO_WINDOW|subprocess.ABOVE_NORMAL_PRIORITY_CLASS)
    game_process=psutil.Process(p.pid)
    others=[];psutil.cpu_percent();game_process.cpu_percent()
    t=time.monotonic();peak=0;idle=memory();most=0
    try:
        while p.poll() is None:
            peak=max(peak,heat());most=max(most,memory())
            try:others.append(psutil.cpu_percent()-game_process.cpu_percent()/psutil.cpu_count())
            except psutil.NoSuchProcess:pass
            if peak>=83:raise SystemExit(f'Stopped at {peak} C')
            if time.monotonic()-t>400:raise TimeoutError('Player exceeded 400 seconds')
            try:p.wait(timeout=5)
            except subprocess.TimeoutExpired:pass
    finally:
        if p.poll() is None:p.terminate();p.wait(timeout=30)
    load=dict(cpu_before=before,other_programs_cpu=round(sum(others)/max(1,len(others)),1),peak_c=peak,gpu_mb=most-idle)
    (out/'load.json').write_text(json.dumps(load));print(load)
    print('exit',p.returncode,'seconds',int(time.monotonic()-t),'peak C',peak,flush=True)
    assert p.returncode==0,p.returncode
    short_report(out) if QUICK or AB or BURST else d.analyze(out)
if __name__=='__main__':main()
