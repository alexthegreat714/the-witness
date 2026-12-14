"""Review rendered western Galilee footage, log checks, and extract a player tour."""
import sys,subprocess,json,re,hashlib,struct
from pathlib import Path
from PIL import Image,ImageDraw
import roads_route as r
root=Path(__file__).resolve().parents[1]
def verify_assets():
    names=set()
    for place in ('Magdala','Tiberias','Cana','Country'):
        folder=root/'ArtSource/Roads'/place
        manifest=json.loads((folder/'manifest.json').read_text(encoding='utf8'))
        triangles=0
        for layer in manifest:
            name=layer['name']
            assert name not in names,name
            names.add(name)
            data=(folder/layer['file']).read_bytes()
            digest=hashlib.sha256(data).hexdigest()[:9]
            n,t=struct.unpack_from('<II',data)
            assert len(data)==8+n*32+t*12 and t>0
            triangles+=t
            assert (root/'Unreal/Content/FirstCatch/West/Meshes'/('SM_'+name+'_'+digest+'.uasset')).is_file(),name
            mat=layer['material']
            if mat=='River':mat='/Game/FirstCatch/Banks/Surfaces/M_River'
            assert (root/'Unreal/Content'/(mat.removeprefix('/Game/')+'.uasset')).is_file(),mat
        print(place,len(manifest),triangles,'triangles')
    assert len(names)==55
if '--verify-assets' in sys.argv:
    verify_assets()
    sys.exit(0)
out=max(d for d in (root/'Captures').glob('20*') if (d/'frames.txt').exists() and (d/'frames.txt').read_text()==str((r.LENGTH+2)//3))
frames=sorted(out.glob('view*.png'))
print(out,len(frames),flush=True)
log=(out/'session.log').read_text(errors='ignore')
print('\n'.join(s[:200] for s in log.splitlines() if 'WEST ' in s or 'Error:' in s)[-590:])
marks=[10]+[t for a,b,i,j in r.STOPS for t in (a//3+2,(a+(b-a)//2)//3,(b-7)//3,(b+7)//3)]+[(r.LENGTH-27)//3]
def sheet(seq,fname):
    w,h=384,216
    rows=(len(seq)+3)//4
    board=Image.new('RGB',(w*4,(h+18)*rows),(12,24,24))
    draw=ImageDraw.Draw(board)
    for n,i in enumerate(seq):
        if i>=len(frames)-1:continue
        x=n%4*w;y=n//4*(h+18)
        with Image.open(frames[i]) as f:board.paste(f.convert('RGB').resize((w,h),Image.Resampling.LANCZOS),(x,y))
        draw.text((x+6,y+h),str(i),fill='white')
    board.save(out/fname,quality=90)
if frames:
    sheet(marks[:28],'Market.jpg');sheet(marks[28:],'Fields.jpg')
if '--encode' in sys.argv:
    assert len(frames)==(r.LENGTH+2)//3
    assert sorted(map(int,re.findall(r'WEST complete job=(\d+)',log)))==list(range(13))
    assert log.count('save=1')>=21 and 'save=0' not in log and 'WEST returned to campaign stage=0' in log
    assert re.findall(r'WEST travel area=(\d+)',log)==list('1234567')
    assert re.findall(r'WEST arrived job=(\d+)',log)==list(map(str,range(13)))
    assert 'Fatal error' not in log and 'Ensure condition failed' not in log
    clip=out/'Western-Galilee.mp4'
    subprocess.run(['ffmpeg','-y','-loglevel','error','-framerate','8','-i',str(out/'view%04d.png'),'-an','-pix_fmt','yuv420p',
        '-threads','4','-r','24','-c:v','libx264','-crf','17','-preset','veryfast','-movflags','+faststart',str(clip)],check=True)
    info=json.loads(subprocess.check_output(['ffprobe','-loglevel','error','-show_streams','-of','json',str(clip)]))['streams'][0]
    assert abs(float(info['duration'])-len(frames)/8)<.25 and (info['width'],info['height'])==(1280,720)
    subprocess.run(['ffmpeg','-v','error','-xerror','-threads','3','-i',str(clip),'-f','null','-'],check=True)
    print('Film verified',info['duration'],clip.stat().st_size)
