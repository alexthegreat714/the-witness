"""Generate a standalone local gameplay and comparison viewer. Data stays local."""
from pathlib import Path
import csv,base64,sys,html
p=Path(sys.argv[1])
def url(name):
    mime='video/mp4' if name.endswith('.mp4') else 'image/jpeg'
    return 'data:'+mime+';base64,'+base64.b64encode((p/name).read_bytes()).decode()
places={'Market':'At the stall','Merchant':'Skin and stone','Shore':'The landing','Fisherman':'Mending the net'}
options=''.join(f'<option value="{k}">{label}</option>' for k,label in places.items())
pairs=''.join(f'<div class="pair" data-place="{k}" {"hidden" if k!="Fisherman" else ""}><img alt="Ultra" src="{url(k+"-after.jpg")}"><img class="before" alt="Previous build" src="{url(k+"-before.jpg")}"></div>' for k in places)
rows=list(csv.DictReader((p/'Frame-times.csv').open()))
assert len(rows)==12
table=''
for loc,title in [('lane','Street'),('market','Market'),('shore','Shore'),('grip','Fisherman')]:
    table+='<tr><th>'+title+'</th>'
    for tier in ('Balanced','High','Ultra'):
        row=next(s for s in rows if s['view']==loc and s['tier']==tier)
        table+='<td>'+html.escape(row['fps'])+'</td>'
    table+='</tr>'
page="""<!doctype html><html lang="en"><meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>The Witness • Capernaum</title>
<style>
*{box-sizing:border-box}body{margin:0;background:#101918;color:#f8f2e6;font:16px/1.55 system-ui}
main{width:min(100% - 28px,1050px);margin:42px auto 90px}h1,h2{font:normal clamp(34px,6vw,60px)/1.08 Georgia;margin:.25em 0 .52em}
h2{font-size:clamp(27px,4vw,40px);margin:1.2em 0 .45em}p{color:#cccec5;max-width:78ch;margin:.8em 0}
small{color:#efc381;letter-spacing:3px;font-weight:650}video,img{width:100%;display:block;background:#080d0c;aspect-ratio:16/9}
select,button{border-radius:6px;font:inherit;color:inherit;padding:8px 14px;border:1px solid #4e6963;background:#1d2f2b}
button{cursor:pointer}button:hover,select:hover{background:#2f4740}nav,.tools{display:flex;gap:8px;flex-wrap:wrap;margin:.8em 0;align-items:center}
.tools{justify-content:space-between}#comparison{position:relative;--x:50%;background:#080d0c}#comparison:after{content:"";position:absolute;left:var(--x);top:0;bottom:0;border-left:2px solid white;pointer-events:none}
.before{clip-path:inset(0 calc(100% - var(--x)) 0 0);position:absolute;inset:0}
input{width:100%;accent-color:#efc381;cursor:ew-resize;margin:12px 0 0}
table{width:100%;border-collapse:collapse;text-align:right;font-variant-numeric:tabular-nums}th,td{padding:10px 4px;border-bottom:1px solid #38504c}th:first-child{text-align:left}thead{color:#efc381}section{margin-top:38px;border-top:1px solid #38504c}
@media(max-width:480px){table,nav,.tools{font-size:14px}button{padding:6px 10px}main{margin-top:22px}}
</style>
<main><small>THE WITNESS &nbsp; / &nbsp; UNREAL ENGINE</small>
<h1>Capernaum, from the street</h1>
<video controls playsinline muted preload="metadata" poster="POSTER" src="MOVIE"></video>
<nav aria-label="Film chapters">CHAPTERS</nav>
<p>Six shots from the playable scene on Ultra. Each cut follows three seconds of game time. The silent recording uses 24 frames per second.</p>
<section><h2>Before and after</h2>
<div class="tools"><select aria-label="View" id="view">OPTIONS</select><span>Earlier build &nbsp; | &nbsp; Ultra</span></div>
<div id="comparison">PAIRS</div>
<input type="range" aria-label="Before and after split" min="0" max="100" value="50">
<p>Drag the slider to compare the same camera marks and simulation time. Look at the wrist above the net, the joints in the wall and the grasses at the edge of the lane. Ground height and collisions can shift the camera slightly. The characters still use the existing face meshes.</p></section>
<section><h2>Frame rate at 1080p</h2>
<table><thead><tr><th>View</th><th>Balanced</th><th>High</th><th>Ultra</th></tr></thead><tbody>ROWS</tbody></table>
<p>Mean FPS for 120 frames per view, from an uncapped Unreal development session on the RTX 3090. Camera changes, menu time and screenshot writes fall outside the sample windows. The world keeps moving, so the characters and lighting vary. These numbers exclude phone streaming and network delay.</p>
<p>Press P or F7 to open Settings. Choose 1, 2 or 3 for graphics. E toggles Realistic lighting separately. Backspace closes the panel.</p></section>
</main><script>
const q=s=>document.querySelector(s), video=q('video');
document.querySelectorAll('button').forEach(b=>b.onclick=()=>{video.currentTime=Number(b.dataset.time);video.play()});
q('select').value='Fisherman';
q('select').onchange=()=>document.querySelectorAll('.pair').forEach(el=>el.hidden=el.dataset.place!==q('select').value);
q('input').oninput=e=>q('#comparison').style.setProperty('--x',e.target.value+'%');
</script></html>"""
chapters=''.join(f'<button type="button" data-time="{i*3}">{s}</button>' for i,s in enumerate(['Street','Stall','Merchant','Lane','Shore','Net']))
page=page.replace('OPTIONS',options).replace('CHAPTERS',chapters).replace('ROWS',table).replace('PAIRS',pairs).replace('POSTER',url('Street.jpg')).replace('MOVIE',url('Capernaum.mp4'))
(p/'Capernaum.html').write_text(page,encoding='utf8')
