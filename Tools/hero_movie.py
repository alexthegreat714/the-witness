"""Encode the two playable takes in hero_reel. Mix the recorded dialogue cues offline."""
import json
import subprocess
import sys
from pathlib import Path
from street_reel import timeline, mix, FPS, RATE, SPF, stamp


def main(folder, out):
    # Discard the final two frames. UE may flush them on shutdown without
    # a distinct tick for the listener. Validate all retained frame times.
    ears, cues = timeline(folder, 'observe', tail_trim=2)
    log = (folder / 'session.log').read_text(errors='replace')
    assert 'STREET_CLUE id=0 cover=1' in log and 'STREET_LISTEN id=0 cover=1 low=1' in log
    assert len(ears) == 681
    # Exclude the reset between the two takes. Leave time after the last line.
    a, b = 404, 440
    assert cues[-1]['end'] < a
    soundtrack = mix(ears, cues)
    track = soundtrack[:a*SPF*8] + soundtrack[b*SPF*8:]
    frames = len(ears)-(b-a)
    assert len(track)==frames*SPF*8
    out.mkdir(exist_ok=True, parents=True)
    movie=out/'The-Witness-Third-Person.mp4'
    subprocess.run(['ffmpeg','-v','error','-xerror','-nostdin','-y',
        '-framerate',str(FPS),'-threads','3','-i',str(folder/'view%04d.png'),
        '-f','f32le','-ar',str(RATE),'-ac','2','-i','pipe:0',
        '-vf',f"trim=end_frame={len(ears)},select='lt(n,{a})+gte(n,{b})',setpts=N/({FPS}*TB)",
        '-c:v','libx264','-threads','5','-crf','16','-pix_fmt','yuv420p','-g','48',
        '-c:a','aac','-b:a','160k','-metadata','title=The Witness | Third person and listening',
        '-movflags','+faststart',str(movie)],input=track,check=True)
    streams=json.loads(subprocess.check_output(['ffprobe','-v','error','-count_frames',
        '-show_streams','-of','json',str(movie)]))['streams']
    v, s = streams
    assert (v['codec_name'],v['avg_frame_rate'],int(v['nb_read_frames']))==('h264','24/1',frames)
    assert (v['width'],v['height'],v['pix_fmt'])==(1280,720,'yuv420p')
    assert (s['codec_name'],s['channels'])==('aac',2) and abs(float(s['duration'])-frames/FPS)<.035
    data=movie.read_bytes()
    assert 0<data.find(b'moov')<data.find(b'mdat')
    captions=['WEBVTT','']
    for line in cues:
        captions.extend([f"{stamp(line['start'])} --> {stamp(line['end'])}",
                         f"{line['actor']}: {line['text']}",''])
    movie.with_suffix('.vtt').write_text('\n'.join(captions)+'\n',encoding='utf-8')
    print(movie, frames, v['duration'],len(data))


if __name__=='__main__':
    main(*map(Path, sys.argv[1:]))
