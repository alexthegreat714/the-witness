from pathlib import Path
import sys, subprocess,re,os
from PIL import Image,ImageDraw
root=Path(__file__).resolve().parents[1]
folders=[d for d in (root/'Captures').glob('20*') if (d/'frames.txt').is_file()]
if '--encode' in sys.argv or '--sheet' in sys.argv:
    folders=[d for d in folders if (d/'frames.txt').read_text()=='688']
out=max(folders)
frames=sorted(out.glob('view*.png'))
print(out,len(frames))
if not (out/'session.log').is_file():sys.exit('Unreal has not opened the session log yet.')
log=(out/'session.log').read_text(errors='replace').splitlines()
lines=[s[:280] for s in log if 'BANKS ' in s or 'Fatal error' in s or 'Error:' in s or 'Ensure condition failed' in s]
print('\n'.join(lines[-26:]) or '\n'.join(s[:150] for s in log[-3:]))
if '--sheet' in sys.argv and frames:
    nums=[4,27,89,221,272,301,309,339,407,418,449,465,493,524,547,593,614,683]
    cols=3
    board=Image.new('RGB',(cols*400,6*249),(14,24,24))
    draw=ImageDraw.Draw(board)
    for j,i in enumerate(nums):
        if i>=len(frames):break
        x,y=j%cols*400,j//cols*249
        with Image.open(frames[i]) as pic:
            board.paste(pic.convert('RGB').resize((400,225),Image.Resampling.LANCZOS),(x,y))
        draw.text((x+8,y+228),str(i))
    board.save(out/'Contact.jpg',quality=90)
if '--encode' in sys.argv:
    assert len(frames)==688
    assert all('view%04d.png'%i==frame.name for i,frame in enumerate(frames))
    assert 'BANKS stage=17' in '\n'.join(log) and 'save=0' not in '\n'.join(lines)
    subprocess.run(['ffmpeg','-hide_banner','-loglevel','error','-y','-framerate','12','-i',str(out/'view%04d.png'),
                   '-t','51.5','-r','24','-an','-c:v','libx264','-threads','4','-preset','veryfast','-crf','17',
                   '-pix_fmt','yuv420p','-movflags','+faststart',str(out/'The-Jordan.mp4')],check=True)
