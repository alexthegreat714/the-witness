"""Rebuild the Mouth and Sunlight soundtrack from its cue sheet, retaining the video."""
import argparse
import json
import subprocess
from pathlib import Path

import numpy as np
import portrait_reel as reel
from spatial_ambience import emitter_gains


def video_digest(path):
    return subprocess.check_output(['ffmpeg','-v','error','-nostdin','-i',str(path),
                                    '-map','0:v:0','-c','copy','-f','hash','-hash','sha256','-'])


def decoded(path):
    data = subprocess.check_output(['ffmpeg','-v','error','-nostdin','-i',str(path),
                                    '-map','0:a:0','-f','f32le','-ar','48000','-ac','2','-'])
    return np.frombuffer(data,dtype='<f4').reshape(-1,2).astype(float)


def rms_db(samples):
    return 10*np.log10(np.mean(samples**2))


def remix(out, session):
    out.mkdir(parents=True, exist_ok=True)
    lines = json.loads((session/'verified.json').read_text())['lines']
    ears = reel.market_ears(json.loads((session/'segments.json').read_text()))
    assert len(ears)==727 and len(lines)==7 and min(lines.values())==118
    for water in ('Foreshore','Hullwash','Ford'):
        assert not emitter_gains(ears,water)[0].any(), water
    short = {k:n-201 for k,n in lines.items() if n>=201}
    phone = reel.sound(526, short, ears[201:], 201)
    for suffix, sheet, audio in [
        ('',lines,reel.sound(727,lines,ears)),
        ('-Phone',short,phone),
        ('-Comparison',short,phone+reel.sound(216,{},reel.closeup_ears())),
    ]:
        src = reel.captures/f'The-Witness-Mouth-and-Sunlight{suffix}.mp4'
        target = out/src.name
        if target.resolve()==src.resolve():
            raise ValueError('Select a separate staging directory')
        subprocess.run(['ffmpeg','-v','error','-nostdin','-y','-i',str(src),
                        '-f','f32le','-ar','48000','-ac','2','-i','pipe:0',
                        '-map','0:v:0','-map','1:a:0','-c:v','copy','-c:a','aac',
                        '-b:a','192k','-movflags','+faststart',str(target)], input=audio, check=True)
        assert video_digest(target)==video_digest(src)
        subprocess.run(['ffmpeg','-v','error','-xerror','-threads','3','-i',str(target),'-f','null','-'],check=True)
        video,track=json.loads(subprocess.check_output(['ffprobe','-v','error','-show_streams',
                              '-of','json',str(target)]))['streams']
        frames = int(video['nb_frames'])
        assert frames*reel.spf*8==len(audio) and video['avg_frame_rate']=='24/1'
        assert track['codec_name']=='aac' and abs(float(track['duration'])-frames/reel.fps)<.035
        pcm = decoded(target)
        assert np.max(abs(pcm))<1 and np.isfinite(pcm).all()
        correlations=[]
        for key,frame in sheet.items():
            voice = reel.read(reel.art/'FisherVoice'/(key+'.wav'))
            start = frame*reel.spf
            correlations.append(np.corrcoef(voice,pcm[start:start+len(voice)].mean(axis=1))[0,1])
        assert min(correlations)>.97, correlations
        print(target.name,frames,'frames unchanged, dialogue cues',len(correlations),
              'min correlation',round(min(correlations),4),'peak',round(abs(pcm).max(),3),flush=True)
        if not suffix:
            pre = slice(reel.rate//4,round(4.75*reel.rate))
            before,after = rms_db(decoded(src)[pre]),rms_db(pcm[pre])
            print(f'Opening ambience {before:.1f} to {after:.1f} dBFS ({after-before:+.1f} dB)',flush=True)
            assert np.isfinite(after) and after < -40


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('output',type=Path)
    parser.add_argument('--session',type=Path,default=reel.captures/'20261219-222104')
    args=parser.parse_args()
    remix(args.output,args.session)
