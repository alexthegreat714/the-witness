"""Validate the actual rendered sequence, then encode a silent playback reel."""
import argparse
import json
from pathlib import Path
import re
import subprocess

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("capture",type=Path,help="Capture directory containing session.log")
    args=parser.parse_args()
    folder=args.capture.resolve()
    count=int((folder/'frames.txt').read_text())
    assert count>0
    log=(folder/'session.log').read_text(errors='ignore')
    assert 'Fatal error' not in log and 'Ensure condition failed' not in log and 'save=0' not in log
    assert 'NIGHT actors net=2 oars=2 lamp=5 patrol=6 wreck=3 sail=3' in log
    assert 'FISHER mode=2 scene=1' in log
    assert set(map(int,re.findall('FISHER mode=1 scene=0 watch=([0-9]+)',log)))==set(range(14))
    assert 'FISHER mode=1 scene=0 watch=8 catch=2' in log
    frames=sorted(folder.glob('view*.png'))
    assert len(frames)==count and all(p.name==f'view{i:04d}.png' and p.stat().st_size>10_000 for i,p in enumerate(frames))
    clip=folder/'Night-Catch.mp4'
    subprocess.run(['ffmpeg','-y','-loglevel','error','-framerate','8','-i',str(folder/'view%04d.png'),
        '-an','-pix_fmt','yuv420p','-threads','4','-r','24','-c:v','libx264','-crf','16','-preset','veryfast','-movflags','+faststart',str(clip)],check=True)
    stream=json.loads(subprocess.check_output(['ffprobe','-loglevel','error','-show_streams','-of','json',str(clip)]))['streams'][0]
    assert abs(float(stream['duration'])-len(frames)/8)<.25 and (stream['width'],stream['height'])==(1280,720)
    subprocess.run(['ffmpeg','-v','error','-xerror','-threads','3','-i',str(clip),'-f','null','-'],check=True)
    print('Verified',len(frames),'Unreal frames,',stream['duration'],'seconds,',clip.stat().st_size,'bytes')
    print(clip)
if __name__=='__main__': main()
