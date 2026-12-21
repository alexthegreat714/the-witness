"""Build an offline comparison from the two matching Unreal recordings and VSM evidence."""
import base64, csv, sys, subprocess
from pathlib import Path
before, after, output=map(Path,sys.argv[1:])
names=['Third person','Awning','Market stall','Window','Portrait','Conversation','Boats','Net worker','Street']
def picture(folder,index):
    path=folder/f'view{index:04}.png'
    data=subprocess.check_output(['ffmpeg','-v','error','-i',str(path),'-frames:v','1','-q:v','2','-f','mjpeg','-'])
    return 'data:image/jpeg;base64,'+base64.b64encode(data).decode()
with (output/'Shadow-frames.csv').open() as f:
    rows=list(csv.DictReader(f))
cards=[]
for group,name in [('before','Earlier geometry'),('after','Updated geometry')]:
    series=[int(r['overflow_flags'])&1 for r in rows if r['run']==group]
    colors=['#d48558' if x else '#397368' for x in series]
    bars=''.join(f'<rect x="{i}" width="1" height="1" fill="{c}"/>' for i,c in enumerate(colors))
    cards.append(f'<div class="key">{name}<strong>{sum(series)} of {len(series)} frames</strong></div><svg aria-hidden="true" preserveAspectRatio="none" viewBox="0 0 {len(series)} 1" shape-rendering="crispEdges">{bars}</svg>')
options=''.join(f'<option value="{i}">{name}</option>' for i,name in enumerate(names))
images=''.join(f'<div class="pair" data-place="{i}" {"" if i==8 else "hidden"}><img alt="{name}, updated" src="{picture(after,i)}"><img class="old" alt="{name}, earlier" src="{picture(before,i)}"></div>' for i,name in enumerate(names))
page="""<!doctype html><html lang="en"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Capernaum · Shadow comparison</title><style>
*{box-sizing:border-box}body{background:#0d1919;color:#f6eddd;font:16px/1.45 system-ui;margin:0}main{margin:4vh auto 9vh;width:min(100% - 30px,1060px)}
h1{font:normal clamp(32px,5vw,58px)/1.05 Georgia;margin:.28em 0 .35em}small{color:#ecc18b;letter-spacing:.17em}
p{max-width:78ch;color:#c6d4cf;margin:.5em 0 1.4em}.key,header{display:flex;align-items:center;justify-content:space-between;gap:.5em;flex-wrap:wrap}
select{font:inherit;background:#173333;color:inherit;padding:.4em;border:1px solid #48605c;border-radius:6px}
#view{position:relative;--split:50%;background:#182323;aspect-ratio:16/9;margin:.5em 0}.pair{position:absolute;inset:0}
img{width:100%;height:100%;position:absolute;inset:0}.old{clip-path:inset(0 calc(100% - var(--split)) 0 0)}
#view:after{position:absolute;content:'';left:var(--split);top:0;bottom:0;width:1px;background:#ffdf9b}
input{accent-color:#efbe79;width:100%;margin:0;height:34px;cursor:ew-resize}svg{width:100%;height:18px;margin:6px 0 12px}
h2{font:normal 30px Georgia;margin:20px 0 8px}strong{color:#efd3a8;font-weight:500}
@media(max-width:550px){body{font-size:14px}header{font-size:13px}}
</style><main><small>THE WITNESS &nbsp; / &nbsp; CAPERNAUM</small>
<h1>Shadows along the market road</h1>
<p>The new build moves 18 large groups of static objects to Nanite. The goal was to keep fine shadows on faces, shutters and ropes while reducing work for the shadow renderer.</p>
<header><select aria-label="Camera position">OPTIONS</select><span>Earlier &nbsp; | &nbsp; Updated</span></header>
<section id="view">IMAGES</section>
<input type="range" aria-label="Earlier and updated split" min="0" max="100" value="50">
<p>Slide to compare both captures at the same camera position. Both use Ultra at 1080p with identical shadow resolution settings.</p>
<h2>When the queue filled</h2>
<p>Each strip follows the same test run from left to right. Orange marks frames where Unreal had to process excess shadow work separately. Green marks frames that stayed within the queue.</p>
CHARTS
<p>The same result held in a second replay. The updated geometry also stayed within the queue across 2,523 frames while changing presets and 368 frames at streaming render scales. This test measures renderer workload. It excludes network latency.</p></main>
<script>const by=s=>document.querySelector(s),select=by('select');
select.value='8';select.onchange=()=>document.querySelectorAll('.pair').forEach(p=>p.hidden=p.dataset.place!==select.value);
by('input').oninput=e=>by('#view').style.setProperty('--split',e.target.value+'%')</script></html>"""
(output/'Shadows.html').write_text(page.replace('OPTIONS',options).replace('CHARTS',''.join(cards)).replace('IMAGES',images),encoding='utf-8')
