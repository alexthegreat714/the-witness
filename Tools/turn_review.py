"""Two locked-camera takes. EXE/Editor run is separate. CPU-only encoding and log checks."""
from pathlib import Path
import argparse, subprocess, re, json, math
root=Path(__file__).resolve().parent.parent
args=argparse.ArgumentParser()
args.add_argument("before",type=Path)
args.add_argument("after",type=Path)
args.add_argument("--out",type=Path,default=root/'Captures/Turns')
opt=args.parse_args()
opt.out.mkdir(parents=True,exist_ok=True)
def inspect(folder):
    log=(folder/'session.log').read_text(errors='replace')
    assert not any(msg in log for msg in ['Fatal error','Ensure condition failed','Failed to compile Material'])
    assert len(list(folder.glob('view*.png')))==156
    assert 'STREET_PHASE id=0 phase=7' in log
    phase=int(re.search(r'\[(\d+)\].*?STREET_PHASE id=0 phase=6',log)[1])
    first=int(re.search(r'\[(\d+)\].*?Tracing Screenshot "view0000"',log)[1])
    return phase-first, log
before,_=inspect(opt.before)
after,log=inspect(opt.after)
assert after==before,(after,before)
for side in [0,1]:
    data=[tuple(map(float,m)) for m in re.findall('TURN side='+str(side)+r' sec=([\d.]+) yaw=([-\d.]+) head=([-\d.]+) ribs=([-\d.]+) feet=([\d.]+),([\d.]+) speed=([\d.]+)',log)]
    assert len(data)>60
    early=next(i for i,r in enumerate(data) if abs(r[2])>.22)
    # First degree of pelvis movement, before the walk speed ramps up.
    hip=next(i for i,r in enumerate(data) if abs(r[1]-data[0][1])>math.radians(1))
    moving=next(i for i,r in enumerate(data) if r[-1]>2.)
    assert early<hip<moving
    assert all(r[4]*r[5]==0 for r in data)
    assert all(max(r[k] for r in data)>2.5 for k in [4,5])
    peak=max(abs(b[1]-a[1]) for a,b in zip(data,data[1:]))
    assert peak<.32
    print('Worker',side,'head / hip / travel frames',early,hip,moving,'peak degrees per frame',round(math.degrees(peak),2))
def encode(path,inputs,filters,frames):
    cmd=['ffmpeg','-v','error','-xerror','-nostdin','-y']
    for folder in inputs:
        cmd+=['-framerate','24','-threads','2','-i',str(folder/'view%04d.png')]
    if filters:
        cmd+=['-filter_complex_threads','3','-filter_complex',filters,'-map','[film]']
    cmd+=['-an','-c:v','libx264','-pix_fmt','yuv420p','-threads','4','-preset','fast','-crf','15','-movflags','+faststart',str(path)]
    subprocess.run(cmd,check=True)
    subprocess.run(['ffmpeg','-v','error','-xerror','-threads','3','-i',str(path),'-f','null','-'],check=True)
    info=json.loads(subprocess.check_output(['ffprobe','-v','error','-show_streams','-of','json',str(path)]))['streams'][0]
    assert (info['width'],info['height'],info['pix_fmt'],int(info['nb_frames']))==(1920,1080,'yuv420p',frames),info
    print(path.name,info['duration'],path.stat().st_size)
def title(text,x,y,size=32,color='0xf6eedd',extra=''):
    return f"drawtext=fontfile='C\\:/Windows/Fonts/segoeuib.ttf':text='{text}':fontsize={size}:fontcolor={color}:x={x}:y={y}{extra}"
def panel(i,label):
    return f"[{i}:v]crop=1344:1080:288:0,scale=952:764:flags=lanczos,setsar=1,pad=960:1080:4:158:color=0x10191a,"+title(label,'(w-text_w)/2',82,36)+f'[p{i}];'
filters=panel(0,'BEFORE')+panel(1,'UPDATED')+'[p0][p1]hstack=inputs=2,split=2[a][b];'
filters+='[a]'+title('NET RACK     /     REAL TIME','(w-text_w)/2',984,28,'0xe6c792')+'[live];'
filters+='[b]trim=start_frame=31:end_frame=103,setpts=2*(PTS-STARTPTS),fps=24,'+title('TURN DETAIL     /     HALF SPEED','(w-text_w)/2',984,28,'0xe6c792')+'[slow];'
filters+='[live][slow]concat=n=2:v=1:a=0,fps=24[film]'
encode(opt.out/'Turn-comparison.mp4',[opt.before,opt.after],filters,300)
encode(opt.out/'Net-rack.mp4',[opt.after],None,156)
