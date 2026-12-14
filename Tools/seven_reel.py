"""Cut seven consecutive gameplay windows and mix the existing game sounds. CPU only."""
from pathlib import Path
import base64
import json
import math
import subprocess
import sys

import numpy as np
import soundfile as sf
from scipy.signal import resample_poly

root = Path(__file__).resolve().parents[1]
captures = root / 'Captures'
art = root / 'ArtSource'
fps, sr = 24, 24000

def soundtrack(seconds):
    t = np.arange(seconds * sr) / sr
    mix = np.zeros((len(t), 2))
    def wav(path):
        data, hz = sf.read(path, always_2d=True)
        m = math.gcd(sr, hz)
        return resample_poly(data.mean(axis=1), sr // m, hz // m)
    # Each recording is longer than the cut. Preserve the natural sound of the
    # lake between shots, easing the hull wash in and out as we approach land.
    times = [0, 2.7, 3.25, 5.6, 6.6, 9.65, 10.2, 12.7, 13.45, seconds]
    for stem, levels, pan in [
        ('Foreshore',[.43,.52,.2,.18,.27,.29,.44,.42,.14,.11],-.13),
        ('Hullwash',[.02,.03,.42,.49,.73,.67,.04,.03,0,0],.14),
        ('Reeds',[.17,.14,.03,.04,.25,.26,.17,.15,.06,.08],.42),
        ('Olive',[.2,.18,.06,.06,.26,.22,.12,.18,.22,.28],-.39)]:
        x = wav(art/'LandingAudio'/('Cove'+stem+'.wav'))[:len(t)]
        gain = np.interp(t, times, levels)
        mix[:,0] += x * gain * (1-pan)
        mix[:,1] += np.roll(x, int(32*pan)) * gain * (1+pan)
    # Re-cue whole lines across the edits so playback never starts mid-word.
    for name, at in [('Row',1.59),('Gale',5.99),('Dawn',9.83),('Toll',18.43),
                     ('Compare',21.02),('Clerk',24.95)]:
        voice = wav(art/'FisherVoice'/(name+'.wav'))
        i = int(at * sr)
        mix[i:i+len(voice)] += voice[:,None] * (.65 / max(.01, abs(voice).max()))
    mix *= np.clip(np.minimum(t/.2, (seconds-t)/.34), 0, 1)[:,None]
    return (mix * (.89/abs(mix).max())).astype('<f4').tobytes()

def encode(folder, ledger):
    cuts = json.loads((folder/'cuts.json').read_text())
    assert cuts[0] == ['Home',0,1]
    # The second real-time take replaces the final two shots. The first
    # 408 frames end at or before the stalls, preceding the customs booth.
    head = sum(end-start for _,start,end in cuts[1:6])
    tail = sum(end-start for _,start,end in json.loads((ledger/'cuts.json').read_text()))
    assert (head,tail)==(408,312)
    count = head+tail
    for source, first, length in ((folder,1,head),(ledger,0,tail)):
        assert all((source/f'view{i:04d}.png').exists() for i in range(first,first+length))
    movie = captures/'Seven-Passes.mp4'
    out = movie.with_suffix('.writing.mp4')
    subprocess.run(['ffmpeg','-nostdin','-hide_banner','-loglevel','error','-y',
                    '-framerate',str(fps),'-threads','3','-start_number','1',
                    '-t','17','-i',str(folder/'view%04d.png'),
                    '-framerate',str(fps),'-threads','3','-start_number','0','-i',str(ledger/'view%04d.png'),
                    '-f','f32le','-ar',str(sr),'-ac','2','-i','pipe:0',
                    '-filter_complex_threads','2','-filter_complex','[0:v][1:v]concat=n=2:v=1:a=0[v]',
                    '-map','[v]','-map','2:a','-r',str(fps),
                    '-t',str(count/fps),'-c:v','libx264','-threads','4','-preset','fast','-crf','16',
                    '-pix_fmt','yuv420p','-movflags','+faststart','-c:a','aac','-b:a','160k',
                    '-metadata','title=The Witness | Capernaum, AD 27',str(out)],
                   input=soundtrack(count//fps), check=True)
    stats = json.loads(subprocess.check_output(['ffprobe','-v','error','-count_frames','-show_streams',
                                                '-of','json',str(out)]))['streams']
    video, audio = stats
    assert video['codec_name']=='h264' and int(video['nb_read_frames'])==count
    assert audio['codec_name']=='aac' and abs(float(audio['duration'])-count/fps)<.05
    out.replace(movie)
    print(movie, movie.stat().st_size, 'bytes,', video['nb_read_frames'], 'frames,',audio['duration'],'s')
    html = Path(__file__).with_name('seven_review.html').read_text(encoding='utf-8')
    html = html.replace('FINAL_CAPTURE', folder.name)
    (captures/'Seven-Passes.html').write_text(html, encoding='utf-8')
    # A portable copy keeps its media when sent independently of the project.
    def uri(file, mime):
        return 'data:'+mime+';base64,'+base64.b64encode(file.read_bytes()).decode('ascii')
    paths = [folder/'view0282.png'] + [
        captures/group/f'view{n:04d}.png' for group in ['20261214-003032','20261214-093609']
        for n in (7,1,15,24,41)]
    assets = {p.relative_to(captures).as_posix():uri(p,'image/png') for p in paths}
    assets[movie.name] = uri(movie,'video/mp4')
    html = html.replace('poster="'+folder.name+'/view0282.png" src="Seven-Passes.mp4"', 'id="film"')
    html = html.replace('<script>', '<script>\nconst assets='+json.dumps(assets)+';\n'+
        'const player=document.getElementById("film");player.src=assets["Seven-Passes.mp4"];'+
        'player.poster=assets["'+folder.name+'/view0282.png"];'+
        'for (const a of document.querySelectorAll("footer a")) {const src=a.getAttribute("href");'+
        'a.href=assets[src];a.download=src.split("/").pop()}')
    html = html.replace("src='20261214-003032'+path", "src=assets['20261214-003032'+path]")
    html = html.replace("src='20261214-093609'+path", "src=assets['20261214-093609'+path]")
    html = html.replace("Open the dawn frame ↗", "Save the dawn frame ↓")
    (captures/'Seven-Passes-Portable.html').write_text(html, encoding='utf-8')

if __name__ == '__main__':
    encode(captures/sys.argv[1], captures/sys.argv[2])
