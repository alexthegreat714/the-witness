"""Join consecutive Unreal frames, then align production dialogue to in-game cues."""
import json, math, re, subprocess, sys
from pathlib import Path
import numpy as np
from scipy.signal import resample_poly
import soundfile as sf
from PIL import Image
from spatial_ambience import ambience

root=Path(__file__).resolve().parents[1]
art=root/'ArtSource'
captures=root/'Captures'
fps=24
rate=48000
spf=rate//fps
lines={'Miriam':['Weight'],'Widow':['Widow1'],'Magdala':['Salt2','Salt1'],
       'Cook':['Catfish'],'Clerk':['Toll'],'Account':['Clerk']}

def read(path):
    x,hz=sf.read(path,always_2d=True)
    g=math.gcd(rate,hz)
    return resample_poly(x.mean(axis=1),rate//g,hz//g)

def shot_times(folder,log,resolution='1920 x 1080',*,paired=False,previews=0,tail_trim=0):
    # The render thread may log a completed PNG on the next tick. Index the
    # actual Shot command in the fixed-step sequence. Reject missing frames,
    # skipped commands and duplicate output. Permit a two-tick backlog
    # only during a paired export that checks adjacent image content.
    records=re.findall(r'\[\s*(\d+)\]LogCore: Display: Tracing Screenshot "view(\d+)" taken with size: '+resolution,log)
    assert [int(n) for t,n in records]==list(range(len(records))) and records
    assert len(records)==len(list(folder.glob('view*.png')))
    # Optional end preroll for the deferred screenshot queue at engine exit.
    assert 0<=tail_trim<len(records)
    retained=len(records)-tail_trim
    commands=folder/'Binaries'
    if not commands.is_dir():
        return {int(n):int(t) for t,n in records[:retained]}
    shots={}
    lag=[]
    for j,script in enumerate(sorted(commands.glob('*.txt'))):
        assert int(script.stem)==j
        body=script.read_text()
        if 'defer exec ' in body:
            assert body.rstrip().endswith('/%04d.txt'%(j+1))
        else:
            assert body.strip()=='quit'
        m=re.search(r'Shot filename=.*?/view(\d+)\.png -nosuffix',body)
        if not m:continue
        i=int(m[1])
        assert i==len(shots)
        frame=(j+1)%1000
        t=int(records[i][0])
        if t!=frame and i<retained:
            # Unused setup stills are spaced several simulation ticks apart.
            # Keep strict timing for every exported shot. A preview must
            # still finish before the next command and pass pair comparison.
            if paired and i<previews:
                assert i+1<len(records) and (t-frame)%1000<12, (i,frame,t)
            else:
                assert (t-frame)%1000<=(2 if paired else 1), (i,frame,t)
            lag.append(i)
        shots[i]=frame
    assert len(shots)==len(records)
    if paired:
        for i in range(previews):
            assert (int(records[i][0])-shots[i])%1000<(shots[i+1]-shots[i])%1000
    if lag:print(folder.name,'late trace timestamps',lag,flush=True)
    return {i:t for i,t in shots.items() if i<retained}

def cue_sheet(folder,segments):
    log=(folder/'session.log').read_text(errors='replace')
    assert all(i in log for i in ('MARKET fitted grooms=10 loom=22','FINGER_RIG active=10/10','MARKET materials ready'))
    assert not re.search('Error:|Fatal error|Failed to compile Material|Missing face',log,re.I)
    shots=shot_times(folder,log)
    cues=re.findall(r'\[\s*(\d+)\]LogTemp: Display: FACE_CUE (\w+) \w+ parts=4 time=([.\d]+)',log)
    count=0; sheet={}
    for title,a,b in segments:
        start=shots[count]
        assert all((shots[i+count]-start-i)%1000==0 for i in range(b-a)),title
        for j,key in enumerate(lines.get(title,[])):
            offsets=[(int(t)-start+500)%1000-500-round(float(local)*fps) for t,name,local in cues if key==name]
            local=min(offsets,key=lambda n:abs(n-(75 if j else 0)))
            assert -6<=local<=b-a,key
            sheet[key]=count+max(0,local)
        count+=b-a
    assert len(shots)==count==len(list(folder.glob('view*.png')))
    assert len(sheet)==7
    print('Dialogue positions',sheet,flush=True)
    return count,sheet

# Listener anchors in cm and degrees. Approach is the pawn at the stall,
# then the table cameras in MarketRuntime.inl. Voice positions stay frame-exact.
def market_ears(segments):
    poses = {
        'Approach':(-2876,0,158,-107), 'Miriam':(-2952,57,160,-77),
        'Widow':(-2949,-91,150,-78), 'Magdala':(-2720,-44,161,-74),
        'Cook':(-3230,-37,157,-80), 'Clerk':(-1487,40,158,75),
        'Account':(-1459,201.5,131,90),
    }
    return np.concatenate([np.tile(poses[name],(end-begin,1)) for name,begin,end in segments])

def closeup_ears():
    # Three 72-frame inserts, from the close-up capture camera positions.
    return np.repeat([[-476,-69,166,-90],[494,-208,167,18],[117,84,168,119]],72,axis=0)

def sound(count,sheet,ears,offset=0):
    assert len(ears)==count
    t=np.arange(count*spf)/rate
    mix=ambience(ears,rate,fps,start=offset/fps)
    last=0
    for name,pos in sheet.items():
        x=read(art/'FisherVoice'/(name+'.wav'))
        begin=pos*spf
        assert begin+len(x)<=len(t) and begin>=last,name
        last=begin+len(x)
        mix[begin:last]+=x[:,None]*(.68/max(abs(x).max(),.02))
    mix*=np.minimum(np.clip(t*6,0,1),np.clip((t[-1]-t)*3.6,0,1))[:,None]
    mix*=.94/max(.94,abs(mix).max())
    return np.asarray(mix,dtype='<f4').tobytes()

def render(folder, name='The-Witness-Market-Performances.mp4'):
    segments=json.loads((folder/'segments.json').read_text())
    count,sheet=cue_sheet(folder,segments)
    for i in range(count):
        with Image.open(folder/f'view{i:04d}.png') as im:
            assert im.size==(1920,1080)
            im.verify()
    movie=captures/name
    out=folder/'encoded.mp4'
    subprocess.run(['ffmpeg','-v','error','-y','-nostdin','-framerate','24','-threads','3',
      '-start_number','0','-i',str(folder/'view%04d.png'),'-f','f32le','-ar',str(rate),'-ac','2','-i','pipe:0',
      '-t',str(count/fps),'-c:v','libx264','-threads','6','-preset','fast','-crf','15','-pix_fmt','yuv420p',
      '-movflags','+faststart','-metadata','title=The Witness | The Booth · Capernaum',
      '-c:a','aac','-b:a','192k',str(out)],input=sound(count,sheet,market_ears(segments)),check=True)
    info=json.loads(subprocess.check_output(['ffprobe','-v','error','-count_frames','-show_streams','-of','json',str(out)]))
    v,a=info['streams']
    assert v['codec_name']=='h264' and int(v['nb_read_frames'])==count and v['avg_frame_rate']=='24/1'
    assert (v['width'],v['height'])==(1920,1080) and a['codec_name']=='aac' and abs(float(a['duration'])-count/fps)<.035
    (folder/'verified.json').write_text(json.dumps(dict(lines=sheet,streams=info['streams']),indent=2))
    out.replace(movie)
    if name=='The-Witness-Market-Performances.mp4':
        write_gallery(folder)
    print(movie,count,'frames',a['duration'],'s',movie.stat().st_size,'bytes')

def write_gallery(folder):
    before='20261214-132306'
    html=Path(__file__).with_name('portrait_review.html').read_text(encoding='utf-8')
    html=html.replace('@BEFORE@',before).replace('@AFTER@',folder.name)
    (captures/'Market-Performances.html').write_text(html,encoding='utf-8')

if __name__=='__main__':render(captures/sys.argv[1],*sys.argv[2:])
