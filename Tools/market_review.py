"""Export evidence from actual offscreen Unreal frames, with no frame interpolation."""
from pathlib import Path
import subprocess, json, argparse, csv
parser=argparse.ArgumentParser()
for name in ('baseline','match','film','profile','output'):parser.add_argument(name,type=Path)
args=parser.parse_args()
out=args.output.resolve()
out.mkdir(parents=True,exist_ok=True)

def run(*a):
    subprocess.run(['ffmpeg','-hide_banner','-loglevel','error','-y',*map(str,a)],check=True)

def good(folder):
    log=(folder/'session.log').read_text(errors='replace')
    assert not any(x in log for x in ('Fatal error:', 'Ensure condition failed','Failed to compile Material','missing usage flag Nanite','WITNESS retaining previous planting'))
    return log
for folder in (args.match,args.film):
    text=good(folder)
    assert 'WITNESS light ready tier=2 hwrt=1' in text and 'HISM=11 roots=4963' in text
assert good(args.baseline)
assert good(args.profile)
stats=json.loads((args.profile/'profile.json').read_text())
assert len(stats)==12 and min(s['samples'] for s in stats)>=115
with (out/'Frame-times.csv').open('w',newline='') as f:
    wr=csv.DictWriter(f,fieldnames=list(stats[0]))
    wr.writeheader()
    for s in stats:
        wr.writerow({**s,'tier':['Balanced','High','Ultra'][s['tier']]})
for i,key in ((2,'Market'),(4,'Merchant'),(6,'Shore'),(7,'Fisherman')):
    png='view%04d.png'%i
    for p,tag in [(args.baseline,'before'),(args.match,'after')]:
        run('-i',p/png,'-frames:v',1,'-q:v',1,out/f'{key}-{tag}.jpg')
    run('-i',args.baseline/png,'-i',args.match/png,'-filter_complex',
        '[0:v]scale=1280:720[a];[1:v]scale=1280:720[b];[a][b]vstack=inputs=2',
        '-frames:v',1,'-q:v',1,out/f'{key}-comparison.jpg')
movie=out/'Capernaum.mp4'
run('-i',args.film/'view0058.png','-frames:v',1,'-q:v',1,out/'Street.jpg')
frames=len(json.loads((args.film/'cuts.json').read_text()))
assert frames==432
assert frames==len(list(args.film.glob('view*.png')))
run('-framerate',24,'-start_number',0,'-i',args.film/'view%04d.png','-frames:v',frames,
    '-an','-c:v','libx264','-threads',4,'-preset','fast','-crf',16,'-pix_fmt','yuv420p',
    '-movflags','+faststart',movie)
info=json.loads(subprocess.check_output(['ffprobe','-v','error','-select_streams','v:0','-count_frames',
    '-show_entries','stream=width,height,nb_read_frames,duration,pix_fmt,codec_name','-of','json',movie]))['streams'][0]
assert (info['width'],info['height'],int(info['nb_read_frames']))==(1920,1080,frames)
assert abs(float(info['duration'])-frames/24)<.01
run('-xerror','-i',movie,'-f','null','-')
print('Decoded',info)
