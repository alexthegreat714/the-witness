"""Join consecutive Unreal frames, then align production dialogue to in-game cues."""
import json, math, re, subprocess, sys
from pathlib import Path
import numpy as np
from scipy.signal import resample_poly
import soundfile as sf
from PIL import Image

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

def cue_sheet(folder,segments):
    log=(folder/'session.log').read_text(errors='replace')
    assert all(i in log for i in ('MARKET fitted grooms=10 loom=22','FINGER_RIG active=10/10','MARKET materials ready'))
    assert not re.search('Error:|Fatal error|Failed to compile Material|Missing face',log,re.I)
    shots={int(n):int(t) for t,n in re.findall(r'\[\s*(\d+)\]LogCore: Display: Tracing Screenshot "view(\d+)" taken with size: 1920 x 1080',log)}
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

def sound(count,sheet):
    t=np.arange(count*spf)/rate
    mix=np.zeros((len(t),2))
    for s,level,pan in [('Foreshore',.14,-.15),('Reeds',.12,.34),('Olive',.23,-.33),('Hullwash',.032,.21)]:
        x=read(art/'LandingAudio'/('Cove'+s+'.wav'))[:len(t)]
        gain=level*np.interp(t,[0,3.5,5.,17.,20.,23.],[1.35,1.35,.79,.79,1.08,.66])
        mix[:,0]+=x*gain*(1.-pan)
        mix[:,1]+=np.roll(x,round(46*pan))*gain*(1.+pan)
    mix*=.035/max(.01,np.sqrt(np.mean(mix**2)))
    last=0
    for name,pos in sheet.items():
        x=read(art/'FisherVoice'/(name+'.wav'))
        begin=pos*spf
        assert begin+len(x)<=len(t) and begin>=last,name
        last=begin+len(x)
        mix[begin:last]+=x[:,None]*(.68/max(abs(x).max(),.02))
    mix*=np.minimum(np.clip(t*6,0,1),np.clip((t[-1]-t)*3.6,0,1))[:,None]
    mix*=min(1.,.94/abs(mix).max())
    return np.asarray(mix,dtype='<f4').tobytes()

def render(folder):
    segments=json.loads((folder/'segments.json').read_text())
    count,sheet=cue_sheet(folder,segments)
    for i in range(count):
        with Image.open(folder/f'view{i:04d}.png') as im:
            assert im.size==(1920,1080)
            im.verify()
    movie=captures/'The-Witness-Market-Performances.mp4'
    out=folder/'encoded.mp4'
    subprocess.run(['ffmpeg','-v','error','-y','-nostdin','-framerate','24','-threads','3',
      '-start_number','0','-i',str(folder/'view%04d.png'),'-f','f32le','-ar',str(rate),'-ac','2','-i','pipe:0',
      '-t',str(count/fps),'-c:v','libx264','-threads','6','-preset','fast','-crf','15','-pix_fmt','yuv420p',
      '-movflags','+faststart','-metadata','title=The Witness | The Booth · Capernaum',
      '-c:a','aac','-b:a','192k',str(out)],input=sound(count,sheet),check=True)
    info=json.loads(subprocess.check_output(['ffprobe','-v','error','-count_frames','-show_streams','-of','json',str(out)]))
    v,a=info['streams']
    assert v['codec_name']=='h264' and int(v['nb_read_frames'])==count and v['avg_frame_rate']=='24/1'
    assert (v['width'],v['height'])==(1920,1080) and a['codec_name']=='aac' and abs(float(a['duration'])-count/fps)<.035
    (folder/'verified.json').write_text(json.dumps(dict(lines=sheet,streams=info['streams']),indent=2))
    out.replace(movie)
    write_gallery(folder)
    print(movie,count,'frames',a['duration'],'s',movie.stat().st_size,'bytes')

def write_gallery(folder):
    before='20261214-132306'
    html=Path(__file__).with_name('portrait_review.html').read_text(encoding='utf-8')
    html=html.replace('@BEFORE@',before).replace('@AFTER@',folder.name)
    (captures/'Market-Performances.html').write_text(html,encoding='utf-8')

if __name__=='__main__':render(captures/sys.argv[1])
