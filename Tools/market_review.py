"""Validate footage from capture_witness.py --market --reel and encode the recorded game frames."""
from pathlib import Path
import argparse
import json
import re
import struct
import subprocess

def analyze(folder):
    count = int((folder/'frames.txt').read_text())
    log = (folder/'session.log').read_text(errors='replace')
    assert not any(word in log for word in ('Fatal error','Ensure condition failed','save=0'))
    assert 'MARKET merchants joints=35/35 sections=71' in log
    assert 'STALL 30 mesh sections' in log
    assert 'SUPPORT steadied' in log
    assert set(map(int,re.findall(r'ARBEL bend=(\d+)',log)))==set(range(1,6))
    assert set(map(int,re.findall(r'STALL closed scene=(\d+)',log))) == {*range(7),13,14,16}
    assert 'FISHER mode=2 scene=17' in log and 'save=1' in log
    gestures = {tuple(map(int,pair)) for pair in re.findall(r'MARKET merchant=(\d) gesture=(\d)',log)}
    assert {(0,5),(1,4),(2,2),(3,4),(4,3)} <= gestures, gestures
    frames = sorted(folder.glob('view*.png'))
    assert len(frames)==count
    for index, frame in enumerate(frames):
        assert frame.name==f'view{index:04d}.png' and frame.stat().st_size>10_000,frame
        with frame.open('rb') as f:
            header=f.read(24)
        assert header[:8]==b'\x89PNG\r\n\x1a\n' and struct.unpack('>II',header[16:24])==(1280,720)
    cuts = json.loads((folder/'segments.json').read_text())
    assert sum(end-start for label,start,end in cuts)==count
    print('Unreal playback checks passed.',len(gestures),'merchant/gesture pairs,',len(frames),'frames.')
    return cuts

def encode(folder,cuts):
    # Preserve a one-to-one relationship between physical engine captures and video frames.
    # Use chapter metadata so the file remains navigable offline.
    track = folder/'chapters.ffmeta'
    chapters=[';FFMETADATA1','title=The Fisherman’s Son | Capernaum to Arbel']
    length=0
    for label,a,b in cuts:
        chapters+=['[CHAPTER]','TIMEBASE=1/24',f'START={length}',f'END={length+b-a}',f'title={label}']
        length+=b-a
    track.write_text('\n'.join(chapters)+'\n',encoding='utf8')
    clip=folder/'Capernaum-to-Arbel.mp4'
    subprocess.run(['ffmpeg','-y','-v','error','-threads','3','-framerate','24','-i',str(folder/'view%04d.png'),
        '-f','ffmetadata','-i',str(track),'-map','0:v','-map_metadata','1','-map_chapters','1',
        '-an','-pix_fmt','yuv420p','-threads','4','-c:v','libx264','-crf','16','-preset','veryfast',
        '-g','48','-movflags','+faststart',str(clip)],check=True)
    data=json.loads(subprocess.check_output(['ffprobe','-v','error','-show_streams','-show_chapters','-of','json',str(clip)]))
    video=next(s for s in data['streams'] if s['codec_type']=='video')
    assert (video['width'],video['height'])==(1280,720) and video['avg_frame_rate']=='24/1'
    assert int(video['nb_frames'])==length and abs(float(video['duration'])-length/24)<.05
    assert len(data['chapters'])==len(cuts)
    subprocess.run(['ffmpeg','-v','error','-xerror','-threads','3','-i',str(clip),'-f','null','-'],check=True)
    print('Verified',length,'Unreal frames,',video['duration'],'seconds,',len(cuts),'chapters,',clip.stat().st_size,'bytes')
    print(clip)
if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('capture',type=Path)
    folder=parser.parse_args().capture.resolve()
    encode(folder,analyze(folder))
