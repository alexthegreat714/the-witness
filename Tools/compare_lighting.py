"""Build an offline A/B viewer from unchanged Unreal frames. No image processing."""
import argparse
import base64
from pathlib import Path
from shutil import copyfile

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("take",type=Path)
parser.add_argument("output",type=Path)
args=parser.parse_args()
args.output.mkdir(parents=True, exist_ok=True)
pairs = [(1,'Standard'),(6,'Realistic'),(4,'Settings'),(11,'Lamp-out'),
         (12,'Open-shutters'),(13,'Open-and-lit')]
for number, name in pairs:
    copyfile(args.take/f'view{number:04d}.png',args.output/f'{name}.png')

def embed(name):
    data=(args.output/f'{name}.png').read_bytes()
    return 'data:image/png;base64,'+base64.b64encode(data).decode('ascii')

doc="""<!doctype html>
<html lang="en"><head>
<meta charset="utf-8"><meta name="viewport" content="width=device-width, initial-scale=1">
<title>Hanan’s house · The Witness</title>
<style>
*{box-sizing:border-box}body{margin:0;color:#fff3d8;background:#101918;font:16px/1.5 system-ui,sans-serif}
main{max-width:1330px;margin:auto;padding:clamp(16px,3.3vw,48px) clamp(10px,2vw,25px)}
header,nav{display:flex;justify-content:space-between;align-items:center;gap:10px;flex-wrap:wrap}
header{margin-bottom:16px}h1{font:normal clamp(27px,4vw,49px)/1 Georgia,serif;margin:6px 0}
small{font-size:12px;letter-spacing:.17em;color:#e4bb7a}p{color:#c0c6b9;margin:10px 0;font-size:14px}
section{position:relative;aspect-ratio:16/9;overflow:hidden;background:#1d241d;--pos:50%}
img{display:block;width:100%;height:100%;object-fit:contain;position:absolute;inset:0}
#before{clip-path:inset(0 calc(100% - var(--pos)) 0 0)}
#handle{position:absolute;top:0;bottom:0;left:var(--pos);background:#ffe4aa;width:2px;transform:translateX(-1px);box-shadow:0 0 4px #34220a}
#handle:after{content:'↔';position:absolute;display:grid;place-items:center;top:50%;left:50%;transform:translate(-50%,-50%);width:36px;height:36px;background:#11211f;border:2px solid #ffe4aa;border-radius:50%;font-size:20px}
input{position:absolute;inset:0;margin:0;width:100%;height:100%;opacity:0;cursor:ew-resize;touch-action:none}
section:focus-within{outline:2px solid #ffd591;outline-offset:3px}
footer{margin-top:18px;display:flex;gap:10px;align-items:center;justify-content:space-between;flex-wrap:wrap}
button{background:#1b2927;color:#ffe4aa;padding:10px 15px;min-height:44px;font:inherit;cursor:pointer;border-radius:4px;border:1px solid #5b655c}
button[aria-pressed=true]{background:#ffe4aa;color:#111c1a}button:hover{border-color:#ffe4aa}button:focus-visible{outline:2px solid white;outline-offset:3px}
@media(max-width:580px){nav{gap:6px;width:100%}button{font-size:14px;padding:9px;flex:1}#handle:after{width:25px;height:25px;font-size:15px}}
</style></head>
<body><main>
<header><div><small>THE WITNESS &nbsp; / &nbsp; FIRST HOUR</small><h1>Hanan’s house</h1></div>
<p>Oil lamp lit &nbsp;·&nbsp; Shutters closed &nbsp;·&nbsp; Unreal Engine</p></header>
<section id="scene">
<img src="@REALISTIC@" alt="Realistic lighting with cast shadows from the oil lamp">
<img id="before" src="@STANDARD@" alt="Standard lighting with diffuse fill">
<div id="handle"></div>
<input id="slider" aria-label="Percentage of standard lighting visible" type="range" value="50" min="0" max="100">
</section>
<footer><nav aria-label="Compare lighting">
<button data-split="100">Standard</button><button data-split="50">Split view</button><button data-split="0">Realistic</button>
</nav><p>Drag across the room or use the arrow keys. Standard is on the left.</p></footer>
</main><script>
const slider=document.getElementById('slider'), scene=document.getElementById('scene');
const buttons=[...document.querySelectorAll('button')];
function show(value){
 slider.value=Math.min(100,Math.max(0,Math.round(value)));
 scene.style.setProperty('--pos',slider.value+'%');
 document.getElementById('handle').hidden=slider.value==='0'||slider.value==='100';
 slider.setAttribute('aria-valuetext',slider.value+'% Standard, '+(100-slider.value)+'% Realistic');
 buttons.forEach(b=>b.setAttribute('aria-pressed',String(slider.value===b.dataset.split)));
}
function move(e){const rect=slider.getBoundingClientRect();show(100*(e.clientX-rect.left)/rect.width)}
slider.onpointerdown=e=>{e.preventDefault();slider.focus({preventScroll:true});slider.setPointerCapture(e.pointerId);move(e)};
slider.onpointermove=e=>{if(slider.hasPointerCapture(e.pointerId))move(e)};
slider.oninput=()=>show(slider.value);
buttons.forEach(b=>b.onclick=()=>show(b.dataset.split));show(50);
</script></body></html>"""
(args.output/'Compare.html').write_text(doc.replace('@STANDARD@',embed('Standard')).replace('@REALISTIC@',embed('Realistic')),encoding="utf-8")
print('Generated lighting comparison', args.output)
