"""Record the native Lake campaign viewport from an isolated user folder.
Start through the desktop GPU gateway. No UI focus or player save required.
"""
from pathlib import Path
import argparse, subprocess, time, os, re, sys, wave

root=Path(__file__).resolve().parents[1]
exe=root/'Unreal/Saved/Lake/Windows/Witness/Binaries/Win64/Witness.exe'
base=root/'Captures/LakePrimary'
p=argparse.ArgumentParser()
p.add_argument('take',choices=['market','shore','start','night','talk','street','rescue','house','school','walk'])
p.add_argument('--frames',type=int,default=312)
p.add_argument('--warm',type=int,default=84)
p.add_argument('--width',type=int,default=1600)
p.add_argument('--quality',type=int,default=2)
p.add_argument('--offset',nargs=3,type=float)
p.add_argument('--sound',action='store_true')
p.add_argument('--ride',action='store_true')
a=p.parse_args()
if not (0<a.frames<=2000 and 0<=a.warm<=1200 and 480<=a.width<=2560): sys.exit('Bad frame dimensions')
out=root/'Unreal/Saved/Lake/film'/(a.take+'-'+time.strftime('%m%d-%H%M%S')+'-'+str(os.getpid()))
frames=out/'frames'
frames.mkdir(parents=True)
base.mkdir(parents=True,exist_ok=True)
params={'start':[], 'night':['-LakeNight'], 'talk':['-LakeOpen=talk'],
        'rescue':['-LakePlay=halfway','-LakeSave=both','-LakePast=Death and Taxes']}
views={'market':(-101,31,-18),'shore':(-84,21,61),'street':(-4,27,145),'house':(-27,16,165),
       'school':(-12.5,56,18),'walk':(12,24,-6)}
what=params.get(a.take,[])
if a.take in views:
    x,y,yaw=a.offset or views[a.take]
    what=['-LakeMission=4','-LakeWalk',f'-LakeA={x}',f'-LakeB={y}',f'-LakeFacing={yaw}']
    if a.ride:what.append('-LakeRide')
log=out/'session.log'
cmd=[str(exe),*what,'-NoSplash','-RenderOffscreen','-unattended','-NoVSync','-windowed',
     f'-ResX={a.width}',f'-ResY={a.width*9//16}','-ForceRes','-UseFixedTimeStep','-fps=24',
     '-UserDir='+out.as_posix(),'-abslog='+str(log),'-LakeFilm='+frames.as_posix(),f'-LakeWarm={a.warm}',
     f'-LakeLength={a.frames}',f'-LakeQuality={a.quality}','-NoScreenMessages']
if a.sound and a.frames>154 and a.take in views:sys.exit('Use a continuous gameplay take for the audio mix.')
cmd+=['-NonRealtimeAudio','-LakeTape='+(out/'mix').as_posix(),f'-LakeTapeEnd={(a.frames+a.warm-9)/24}'] if a.sound else ['-nosound']
print('Capture directory',out,flush=True)
proc=subprocess.Popen(cmd,cwd=exe.parent,creationflags=subprocess.CREATE_NO_WINDOW)
try:
    remaining=120
    last=-1
    while proc.poll() is None:
        time.sleep(3)
        count=len(list(frames.glob('f*.png')))
        if count!=last:
            print('Rendered',count,'/',a.frames,flush=True)
            remaining=120;last=count
        remaining-=1
        if remaining<=0:raise RuntimeError('No viewport progress for 6 minutes')
        temperature=subprocess.run(['nvidia-smi','--query-gpu=temperature.gpu','--format=csv,noheader'],capture_output=True,text=True)
        if temperature.returncode==0 and max([int(x) for x in temperature.stdout.split() if x.isdigit()] or [0])>=83:
            raise RuntimeError('Thermal cutoff')
finally:
    if proc.poll() is None:proc.kill();proc.wait()
events=log.read_text(errors='replace')
print('\n'.join(re.findall(r'^.*?(?:LAKE |LoadMap:|Fatal error|Error: ).*$',events,re.M)[-28:]))
missing=[i for i in range(a.frames) if not (frames/f'f{i:05}.png').is_file()]
if proc.returncode or missing or 'LAKE recorded' not in events:
    sys.exit(f'Incomplete take, exit {proc.returncode}, {len(missing)} missing frames.')
dst=base/(out.name+'.mp4')
audio=[]
if a.sound:
    # UE's offline mixer can start part way through the warmup. Count actual
    # samples instead of trimming an assumed full warmup from the take.
    with wave.open(str(out/'mix.wav'),'rb') as mix:
        duration=mix.getnframes()/mix.getframerate()
    length=a.frames/24
    audio=['-ss',str(max(duration-length,0)),'-i',str(out/'mix.wav'),
           '-af',f'apad,atrim=duration={length},afade=t=out:st={max(0,length-.2)}:d=0.2',
           '-c:a','aac','-b:a','192k']
subprocess.run(['ffmpeg','-v','error','-framerate','24','-i',str(frames/'f%05d.png'),*audio,
     '-c:v','libx264','-preset','veryfast','-crf','16','-threads','4','-pix_fmt','yuv420p','-movflags','+faststart',str(dst)],check=True)
print(dst)
