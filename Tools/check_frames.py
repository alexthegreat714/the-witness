from pathlib import Path
from PIL import Image,ImageStat
import subprocess,sys,shutil
out=sorted((Path(__file__).resolve().parents[1]/'Captures').glob('20*'))[-1]
frames=sorted(out.glob("view*.png"))
if not frames:sys.exit("No frames yet")
print(out,len(frames))
last=None
for i in [0,14,40,74,85,105,123,145,165,200,239]:
    f=out/f'view{i:04d}.png'
    if not f.exists():continue
    with Image.open(f) as image:
        raw=image.convert('L').resize((80,45)).tobytes()
        print(f.name,image.size,round(sum(raw)/len(raw),1),'difference',round(sum(abs(a-b) for a,b in zip(raw,last))/len(raw),1) if last else '-')
        last=raw
if '--encode' in sys.argv:
    total=int((out/'frames.txt').read_text()) if (out/'frames.txt').is_file() else 240
    assert len(frames)==total and all(p.name==f'view{i:04d}.png' for i,p in enumerate(frames))
    first=int(sys.argv[sys.argv.index('--start')+1]) if '--start' in sys.argv else 0
    assert 0<=first<len(frames)
    subprocess.run(['ffmpeg','-hide_banner','-loglevel','error','-n','-framerate','24','-start_number',str(first),'-i','view%04d.png','-an','-c:v','libx264','-threads','4','-crf','16','-preset','fast','-pix_fmt','yuv420p','-movflags','+faststart','Witness-gameplay.mp4'],check=True,cwd=out)
    subprocess.run(['ffprobe','-v','error','-show_entries','stream=codec_name,width,height,nb_frames,duration','Witness-gameplay.mp4'],cwd=out,check=True)
