"""Export ride_review --film as one continuous take, with game ambience mixed offline.

python -B Tools/ride_movie.py Captures/<session> <output-folder>
"""
import argparse
import json
from pathlib import Path
import subprocess
import tempfile

import numpy as np

from ride_review import FILM, verify
from spatial_ambience import ambience, emitter_gains

FPS, RATE = 24, 48000


def soundtrack(samples):
    ears = np.asarray(samples, dtype=float)
    assert ears.shape == (len(FILM),4)
    # Match the actual playback phase from world start. Apply a single fixed
    # monitoring gain to all sources, never raise quiet sections separately.
    water = emitter_gains(ears, 'Foreshore')[0]
    assert water[0].any() and not water[-90:].any()
    assert emitter_gains(ears, 'LaneBirds')[0][-1].any()
    track = ambience(ears, RATE, FPS, start=(FILM.start+1)/FPS) * 4.
    assert track.shape == (len(FILM)*RATE//FPS, 2)
    fade = np.linspace(0.,1.,int(.09*RATE))[:,None]
    track[:len(fade)] *= fade
    track[-len(fade):] *= fade[::-1]
    assert np.isfinite(track).all() and .001 < abs(track).max() < .93
    assert np.max(np.abs(track[:,0]-track[:,1])) > .0001
    return track.astype('<f4').tobytes()


def check_movie(movie, dimensions, frames):
    info = json.loads(subprocess.check_output([
        'ffprobe', '-v', 'error', '-show_streams', '-show_frames', '-select_streams', 'v',
        '-show_entries', 'frame=best_effort_timestamp_time:stream=width,height,codec_name,avg_frame_rate,pix_fmt',
        '-of', 'json', str(movie)]))
    v, = info['streams']
    assert (v['width'],v['height']) == dimensions
    assert (v['codec_name'],v['avg_frame_rate'],v['pix_fmt']) == ('h264','24/1','yuv420p')
    pts = np.array([float(x['best_effort_timestamp_time']) for x in info['frames']])
    assert len(pts) == frames and np.max(abs(pts-np.arange(frames)/FPS)) < .00001
    audio, = json.loads(subprocess.check_output([
        'ffprobe','-v','error','-select_streams','a','-show_streams','-of','json',str(movie)]))['streams']
    assert audio['codec_name']=='aac' and audio['channels']==2 and int(audio['sample_rate'])==RATE
    assert abs(float(audio['duration'])-frames/FPS)<.002
    # Decode both streams completely. Inspect a thumbnail of every decoded
    # frame to detect blank renders and frozen pictures during movement.
    pixels = subprocess.check_output([
        'ffmpeg','-nostdin','-v','error','-xerror','-threads','4','-i',str(movie),
        '-map','0:v','-vf','scale=256:144','-pix_fmt','gray','-f','rawvideo','pipe:1',
        '-map','0:a','-f','null','-'])
    gray = np.frombuffer(pixels, np.uint8).reshape(frames, -1)
    assert np.all(gray.std(axis=1)>6.), 'Empty frame in export'
    assert np.all((gray[1:]!=gray[:-1]).any(axis=1)), 'Frozen frame in export'
    with movie.open('rb') as file:
        head = file.read(1024)
    assert 0 < head.find(b'moov') and b'mdat' not in head


def export(folder, out):
    dimensions, samples = verify(folder)
    if len(samples) != len(FILM):
        raise ValueError('Need a full --film recording. Stills cannot be retimed.')
    track = soundtrack(samples)
    out.mkdir(parents=True,exist_ok=True)
    target = out/'The-Witness-Riding.mp4'
    with tempfile.TemporaryDirectory(dir=out,prefix='ride-') as tmp:
        movie = Path(tmp)/target.name
        subprocess.run([
            'ffmpeg','-nostdin','-v','error','-xerror','-threads','4','-framerate',str(FPS),
            '-start_number','0','-i',str(folder/'view%04d.png'),
            '-f','f32le','-ar',str(RATE),'-ac','2','-i','pipe:0',
            '-map','0:v','-map','1:a','-c:v','libx264','-threads','5','-preset','fast',
            '-g','48','-crf','15','-pix_fmt','yuv420p','-c:a','aac','-b:a','192k',
            '-movflags','+faststart','-metadata','title=The Witness | Riding through Capernaum',
            str(movie)],input=track, check=True)
        check_movie(movie,dimensions,len(FILM))
        movie.replace(target)
    print('PASS',target, len(FILM), 'successive frames, 24 fps, stereo,',len(FILM)/FPS,'seconds')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('folder',type=Path)
    parser.add_argument('out',type=Path)
    args=parser.parse_args()
    export(args.folder,args.out)
