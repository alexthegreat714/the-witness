"""Match recorded Witness cue frames to the exact PCM takes in the voice bank."""
import re,sys,json
from pathlib import Path
import subprocess as sp
import numpy as np
import soundfile as sf
from fisher_reel import root, mix, sr, dest, cue
from dialogue_route import reel
take=root/'Captures'/sys.argv[1]
text=(take/'session.log').read_text(errors='replace')
assert 'FACIAL sections=84' in text and 'UV=8' in text
assert 'Failed to compile Material' not in text
frames=[int(i) for i in re.findall(r'Tracing Screenshot "view(\d+)"',text)]
assert frames==list(range(sum(b-a for _,a,b in reel())))
wanted=['Widow1','Widow2','Salt2','Salt1','Catfish','Toll','Clerk']
lines=[]
for key in wanted:
    matches=list(re.finditer(r'\]\[\s*(\d+)\]LogTemp: Display: FISHER_VO '+key+r' duration=[\d.]+ audio=1',text))
    event=matches[0]
    assert 'FACE_CUE '+key+' ' in text
    # Counter changed at the start of this game tick. Use the next captured
    # frame in this same tick, or the following tick if capture came first.
    marker=re.search(r'\]\[\s*(\d+)\]LogCore: Display: Tracing Screenshot "view(\d+)"',text[event.end():])
    assert marker and (int(marker[1])-int(event[1]))%1000<2,key
    index=int(marker[2])
    lines.append((index/24,key))
    print(key,index,round(len(cue(key))/sr,2))
secs=len(frames)/24
sound=mix(secs,lines,{'Olive':[(0,.095),(10,.09),(18,.07),(22,.115)],'Foreshore':[(0,.045),(12,.07),(18,.09),(23,.02)],'Reeds':[(0,.036),(22,.045)]})
sf.write(take/'Sync.wav',sound,sr)
out=dest/'The-Witness-Market-Closeups.mp4'
sp.run(['ffmpeg','-v','error','-y','-framerate','24','-i',str(take/'view%04d.png'),
        '-i',str(take/'Sync.wav'),'-map','0:v','-map','1:a','-c:v','libx264','-threads','6','-crf','16','-preset','fast',
        '-pix_fmt','yuv420p','-c:a','aac','-b:a','192k','-ar','48000','-movflags','+faststart',
        '-metadata','title=The Witness | One copper',str(out)],check=True)
print(out,secs)
