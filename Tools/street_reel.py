"""Encode a continuous UE street take with the game's voice WAVs and captions.

python Tools/street_reel.py CAPTURE_DIR OUTPUT_DIR observe  (or join)

The soundtrack is an offline stereo mix, not a recording of system audio.
Timing, perspective, interruptions and dialogue selection come from the
fixed-step session log, including late arrivals in the middle of a phrase.
"""
import argparse
import json
from pathlib import Path
import re
import subprocess
import tempfile

import numpy as np
from PIL import Image
from portrait_reel import read, shot_times

ROOT = Path(__file__).resolve().parents[1]
CAST = ROOT / 'Unreal/SourceAudio/Street'
FPS = 24
RATE = 48000
SPF = RATE // FPS
XYZ = r'([-\d.]+),([-\d.]+),([-\d.]+)'
EAR = re.compile(r'STREET_EAR xyz=' + XYZ + r' yaw=([-\d.]+)')
START = re.compile(r'STREET_VO (Street\d\d_\d) duration=[\d.]+ audio=(\d) offset=([\d.]+) xyz=' + XYZ)


def timeline(folder, variant):
    log = (folder/'session.log').read_text(errors='replace')
    if re.search(r'Fatal error|Failed to compile Material|Missing street VO|Ensure condition failed', log, re.I):
        raise ValueError('Unreal reported a capture error. Inspect session.log.')
    shots = shot_times(folder, log, resolution='1280 x 720', paired=True)
    n = len(shots)
    assert all((shots[i] - shots[0] - i) % 1000 == 0 for i in range(n)), 'Discontinuous take'
    if (folder/'frames.txt').exists():
        assert int((folder/'frames.txt').read_text()) == n
    first = next((i+1 for i, p in enumerate(sorted((folder/'Binaries').glob('*.txt')))
                  if '/view0000.png' in p.read_text()), shots[0])
    assert first % 1000 == shots[0]
    # UE prefixes its log with the low three digits of the tick counter.
    # Unwrap against sequential real-time listener samples, including warmup.
    records = re.findall(r'\[\s*(\d+)\]LogTemp: Display: (STREET_(?:EAR|VO|STOP|DUCK)[^\r\n]*)', log)
    ears = {}
    cues = []
    turn = None
    for tick, row in records:
        raw = int(tick)
        turn = raw if turn is None else turn + (raw-turn+500) % 1000 - 500
        frame = turn - first
        if match := EAR.match(row):
            ears[frame] = tuple(map(float, match.groups()))
        elif match := START.match(row):
            key, enabled, skip, *xyz = match.groups()
            if enabled == '1':
                cues.append(dict(key=key, start=frame, skip=float(skip),
                                 xyz=list(map(float, xyz)), stop=n, duck=[]))
        elif cues and row.startswith('STREET_STOP'):
            cues[-1]['stop'] = min(cues[-1]['stop'], frame)
        elif cues and row.startswith('STREET_DUCK'):
            cues[-1]['duck'].append((frame, int(row.split()[1])))
    assert ears, 'Missing STREET_EAR samples'
    if not (folder/'Binaries').exists() and max(ears) >= 1000 and min(ears) > 0:
        # Only possible with a log-only session whose first shot wrapped.
        shift = (min(ears)+999)//1000 * 1000
        ears = {i-shift: v for i, v in ears.items()}
        for cue in cues:
            cue['start'] -= shift
            if cue['stop'] != n:
                cue['stop'] -= shift
            cue['duck'] = [(f-shift, d) for f, d in cue['duck']]
    missing = [i for i in range(n) if i not in ears]
    assert not missing, f'No listener for frames {missing[:8]}'
    cast = json.loads((CAST/'cast.json').read_text())
    for cue in cues:
        cue.update(cast[cue['key']])
        cue['end'] = min(n, cue['stop'], cue['start']+(cue['seconds']-cue['skip'])*FPS)
    cues = [c for c in cues if c['end'] > max(c['start'], 0)]
    keys = [c['key'] for c in cues]
    expected = ['Street00_0', 'Street00_1', 'Street00_3' if variant == 'join' else 'Street00_2']
    assert [k for k in keys if k.startswith('Street00_')] == expected, keys
    print('Logged speech', [(c['key'], c['start'], round(c['end'], 1)) for c in cues], flush=True)
    return np.array([ears[i] for i in range(n)]), cues


def mix(ears, cues):
    count = len(ears)*SPF
    track = np.zeros((count, 2))
    for name, volume, pan in [('Foreshore', .18, -.13), ('Reeds', .08, .21), ('Olive', .13, -.19)]:
        bed = read(ROOT/'ArtSource/LandingAudio'/f'Cove{name}.wav')
        assert len(bed) >= count
        track[:, 0] += bed[:count]*volume*(1-pan)
        track[:, 1] += np.roll(bed[:count], round(42*pan))*volume*(1+pan)
    track *= .015/max(.0001, np.sqrt(np.mean(track**2)))
    right = np.column_stack((-np.sin(np.radians(ears[:, 3])), np.cos(np.radians(ears[:, 3]))))
    speech = np.zeros_like(track)
    for cue in cues:
        clip = read(CAST/(cue['key'] + '.wav'))
        start = cue['start']*SPF
        offset = round(cue['skip']*RATE)
        i = max(start, 0)
        end = min(count, start+len(clip)-offset, cue['stop']*SPF+round(.1*RATE))
        if end <= i:
            continue
        clip = clip[offset+i-start:offset+end-start]
        # Match the short, linear street attenuation and shoulder-width
        # center blend. Pan relative to the camera as the player turns.
        delta = np.asarray(cue['xyz']) - ears[:, :3]
        dist = np.linalg.norm(delta, axis=1)
        gain = .75*np.clip((1200-dist)/1015, 0, 1)
        lateral = np.sum(delta[:, :2]*right, axis=1)/np.maximum(1, dist)
        pan = .92*lateral*np.clip((dist-32)/83, 0, 1)
        t = np.arange(i, end) / SPF
        y = clip*np.interp(t, np.arange(len(ears)), gain)
        y *= np.minimum(1, np.minimum((t-t[0])/(FPS*.008), (t[-1]-t)/(FPS*.018)))
        y *= np.clip((cue['stop']-t)/(FPS*.1)+1, 0, 1)
        levels = np.ones_like(y)
        for frame, duck in cue['duck']:
            p = t >= frame
            if np.any(p):
                # Ramp between the same two gains as the runtime duck.
                first = np.argmax(p)
                levels[p] = np.interp(t[p], [frame, frame+FPS*(.095 if duck else .32)],
                                      [levels[first], .2 if duck else 1.])
        y *= levels
        x = np.interp(t, np.arange(len(ears)), pan)
        speech[i:end, 0] += y*np.sqrt(1-x)
        speech[i:end, 1] += y*np.sqrt(1+x)
    assert np.sqrt(np.mean(speech**2)) > .009, 'Voice mix is too quiet'
    track += speech
    time = np.arange(count)/RATE
    track *= np.clip(np.minimum(time/.12, (time[-1]-time)/.2), 0, 1)[:, None]
    track *= min(1., .92/np.max(abs(track)))
    return np.asarray(track, dtype='<f4').tobytes()


def stamp(frame):
    minutes, ms = divmod(round(frame*1000/FPS), 60000)
    sec, ms = divmod(ms, 1000)
    return f'00:{minutes:02}:{sec:02}.{ms:03}'


def render(folder, output, variant):
    ears, cues = timeline(folder, variant)
    count = len(ears)
    stem = 'rev-01-' + variant
    title = 'Lend a hand' if variant == 'join' else 'Walk past'
    captions = ['WEBVTT', '']
    for item in cues:
        captions.extend([f"{stamp(max(0, item['start']))} --> {stamp(item['end'])} line:12%",
                         f"{item['actor']}: {item['text']}", ''])
    output.mkdir(exist_ok=True, parents=True)
    with tempfile.TemporaryDirectory(prefix='street-mix-', dir=folder) as tmp:
        movie = Path(tmp)/(stem+'.mp4')
        subprocess.run(['ffmpeg','-v','error','-xerror','-y','-nostdin','-framerate','24','-threads','3',
            '-start_number','0','-i',str(folder/'view%04d.png'),'-f','f32le','-ar',str(RATE),'-ac','2','-i','pipe:0',
            '-t',str(count/FPS),'-map','0:v','-map','1:a','-c:v','libx264','-threads','6','-preset','medium',
            '-crf','18','-maxrate','3200k','-bufsize','3600k','-g','48','-pix_fmt','yuv420p',
            '-movflags','+faststart','-metadata','title=The Witness | Rev 01 | '+title,
            '-c:a','aac','-b:a','144k',str(movie)], input=mix(ears, cues), check=True)
        info = json.loads(subprocess.check_output(['ffprobe','-v','error','-count_frames','-show_streams',
                                                 '-of','json',str(movie)]))
        v, a = info['streams']
        assert v['codec_name']=='h264' and int(v['nb_read_frames'])==count and v['avg_frame_rate']=='24/1'
        assert (v['width'],v['height'],v['pix_fmt'])==(1280,720,'yuv420p')
        assert (a['codec_name'], a['channels']) == ('aac', 2) and abs(float(a['duration'])-count/FPS)<.035
        data = movie.read_bytes()
        assert 0 < data.find(b'moov') < data.find(b'mdat')
        assert len(data) < 8_000_000, 'Check the intended clip length or lower the rate cap'
        with Image.open(folder/f'view{min(count-1,156):04}.png') as img:
            img.convert('RGB').save(output/(stem+'.jpg'), quality=88, optimize=True)
        (output/(stem+'.vtt')).write_text('\n'.join(captions)+'\n', encoding='utf-8')
        (output/movie.name).write_bytes(data)
        (folder/(stem+'-verified.json')).write_text(json.dumps(dict(lines=cues, streams=info['streams']), indent=2))
        print(stem, count, 'frames', a['duration'], 's', len(data), 'bytes')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('capture', type=Path)
    parser.add_argument('output', type=Path)
    parser.add_argument('variant', choices=['observe', 'join'])
    args = parser.parse_args()
    render(args.capture, args.output, args.variant)
