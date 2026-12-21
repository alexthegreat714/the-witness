"""Export selected uninterrupted, real-time takes from tailor_reel.py --film --hd."""
import argparse
import json
from pathlib import Path
import re
import subprocess

import numpy as np
from spatial_ambience import ambience
from street_reel import EAR, FPS, RATE, SPF


def export(folder, destination):
    log = (folder/'session.log').read_text(errors='replace')
    if re.search(r'Fatal error|Ensure condition|Failed to compile Material|Missing street VO',log,re.I):
        raise ValueError('Inspect the Unreal log before encoding')
    # Count actual simulation ticks. The log flush prefix can be shared by
    # adjacent updates when the renderer stalls, as in ride_review.verify.
    ears, traced = [], {}
    for row in log.splitlines():
        if sample := EAR.search(row):
            ears.append(list(map(float, sample.groups())))
        if shot := re.search(r'Tracing Screenshot "view(\d+)" taken with size: 1920 x 1080',row):
            index = int(shot[1])
            assert index == len(traced)
            traced[index] = len(ears)-1
    commands = {}
    for f in (folder/'Binaries').glob('*.txt'):
        if match:=re.search(r'/view(\d+)\.png',f.read_text()):
            commands[int(match[1])] = int(f.stem)+1
    assert len(traced)==len(commands)==452 and traced==commands
    # Drop the preroll stills, unoccupied shoreline and final framing test.
    starts = [9,69,129,189,249,369]
    first, last = starts[0],starts[-1]+60
    keep = []
    listeners = []
    for start in starts:
        indices = range(start,start+60)
        assert all(commands[i]==traced[i]==commands[start]+i-start for i in indices)
        keep.append(f'between(n,{start-first},{start-first+59})')
        take = [ears[commands[i]] for i in indices]
        assert np.ptp(np.array(take)[:,:2],axis=0).max() < 1.
        listeners.extend(take)
    # Only environmental stems in this wardrobe review. Smooth abrupt camera cuts.
    audio = ambience(listeners)
    for n in range(len(starts)):
        section = audio[n*60*SPF:(n+1)*60*SPF]
        fade = np.linspace(0.,1.,int(.06*RATE))
        section[:len(fade)] *= fade[:,None]
        section[-len(fade):] *= fade[::-1,None]
    audio *= min(3.,.85/max(.00001,abs(audio).max()))
    assert np.isfinite(audio).all() and abs(audio).max() > .001
    destination.mkdir(exist_ok=True,parents=True)
    target=destination/'The-Witness-Capernaum.mp4'
    filters = f"trim=end_frame={last-first},select='{'+'.join(keep)}',setpts=N/({FPS}*TB)"
    subprocess.run(['ffmpeg','-nostdin','-v','error','-xerror','-y','-threads','4',
        '-framerate',str(FPS),'-start_number',str(first),'-i',str(folder/'view%04d.png'),
        '-f','f32le','-ar',str(RATE),'-ac','2','-i','pipe:0','-vf',filters,
        '-c:v','libx264','-pix_fmt','yuv420p','-threads','5','-crf','15','-preset','fast',
        '-g','60','-c:a','aac','-b:a','192k','-movflags','+faststart',
        '-metadata','title=The Witness | Capernaum',str(target)],
        input=audio.astype('<f4').tobytes(),check=True)
    streams=json.loads(subprocess.check_output(['ffprobe','-v','error','-count_frames','-show_streams',
            '-of','json',str(target)]))['streams']
    v,a=streams
    assert (v['codec_name'],v['width'],v['height'],v['avg_frame_rate'],int(v['nb_read_frames']))==(
        'h264',1920,1080,'24/1',len(listeners))
    assert a['codec_name']=='aac' and abs(float(a['duration'])-len(listeners)/FPS)<.025
    subprocess.run(['ffmpeg','-v','error','-xerror','-threads','3','-i',str(target),'-f','null','-'],check=True)
    print(target,len(listeners),'consecutive frames in six cuts, stereo',a['duration'],'s')


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('capture',type=Path)
    parser.add_argument('output',type=Path)
    args=parser.parse_args()
    export(args.capture,args.output)
