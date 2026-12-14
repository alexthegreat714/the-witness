"""Pack the matched, unmodified Unreal screenshots into a single offline viewer."""
from pathlib import Path
import sys,base64
root=Path(__file__).resolve().parents[1]/'Captures'
before='20261213-174121'
after,grove=sys.argv[1:3]
assert all(d.isdigit() for name in (after,grove) for d in name.split('-'))
def view(folder,n):
    data=(root/folder/f'view{n:04d}.png').read_bytes()
    assert data[:8]==b'\x89PNG\r\n\x1a\n'
    return 'data:image/png;base64,'+base64.b64encode(data).decode('ascii')
def shot(label,n,note,solo=False):
    a=view(grove if solo else after,n)
    b='' if solo else view(before,n)
    return (label,b,a,note)
shots=[
   shot('Olive trees',25,'Follow the trunk on the left into the canopy. The change in shade across the path comes from the new branches.'),
   shot('Village roofs',6,'Look for the overlapping palm fronds at the corners of the frame.'),
   shot('By the jars',18,'Look behind the clay jars for flowering oleander and the low herbs that follow the lane.'),
   shot('Fishing boats',220,'Bulrushes with rust-colored heads fill the gap at the left of the boat.'),
   shot('In the shade',115,'The olive next to the house, seen from the lane.',True),
   shot('At the net rack',246,'A turn toward the sunlit side of the village.',True),
   shot('Reed beds',377,'The boat landing and the reed beds, seen from beside the net rack.',True)
]
import json
page="""<!doctype html>
<html lang="en">
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>The Witness · A walk under the olives</title>
<style>
*{box-sizing:border-box}body{color:#f4efd9;background:radial-gradient(ellipse at 40% 12%,#20322e,#101a19 64%);min-height:100vh;margin:0;font:16px/1.45 system-ui,sans-serif}main{width:min(1360px,100%,156vh);margin:auto;padding:clamp(14px,3vw,34px)}
header,footer,nav,#tags{display:flex;align-items:center;justify-content:space-between;gap:9px;flex-wrap:wrap}
small,#tags,header>div>p{font:bold 11px/1.4 system-ui;letter-spacing:.16em;text-transform:uppercase;color:#dbbd80;margin:0}
h1{font:normal clamp(30px,4vw,52px)/1.1 Georgia,serif;letter-spacing:-.035em;margin:5px 0}
header{margin-bottom:18px}button{color:#f5f1e4;font:500 14px system-ui;background:transparent;border:1px solid #495a52;padding:10px 16px;border-radius:6px;cursor:pointer}
button[aria-pressed=true]{background:#f2e8cf;border-color:#f2e8cf;color:#17251f}button:focus-visible,button:hover{outline:2px solid #dbbd80;outline-offset:1px}
#stage{position:relative;aspect-ratio:16/9;background:#101a19;overflow:hidden;border-radius:7px;isolation:isolate;--pct:48%}img{position:absolute;display:block;inset:0;width:100%;height:100%;object-fit:contain}
#old{clip-path:inset(0 calc(100% - var(--pct)) 0 0)}#tags{pointer-events:none;position:absolute;inset:auto 12px 12px;letter-spacing:.1em;font-size:10px;color:white}#tags span{background:#07120eda;padding:6px 11px;border-radius:4px}
input{position:absolute;inset:0;width:100%;height:100%;margin:0;opacity:0;cursor:ew-resize;touch-action:pan-y}#edge{pointer-events:none;position:absolute;inset:0 auto 0 var(--pct);width:2px;background:ivory;box-shadow:0 0 12px #151c1990}
#edge:after{content:"‹  ›";display:grid;place-items:center;position:absolute;background:#faf3df;color:#302e22;top:50%;left:50%;translate:-50% -50%;border-radius:50%;width:42px;height:42px;font:600 20px system-ui;white-space:pre}
input:focus-visible~#edge:after{outline:3px solid #ac7638}
[hidden]{display:none!important}nav{justify-content:flex-start;gap:7px;margin:19px 0 14px}#note{font:clamp(18px,2.1vw,25px)/1.4 Georgia,serif;margin:0 0 18px}footer{color:#bdc7c2;border-top:1px solid #41504b;padding-top:13px;font-size:13px}
@media(max-width:650px){header{gap:4px;margin-bottom:12px}button{padding:8px 11px;font-size:13px}nav{gap:6px;margin:12px 0}#tags{inset:auto 6px 6px;font-size:9px}#edge:after{width:31px;height:31px}#tags span{padding:4px 7px}}
</style>
<main>
<header><div><p>The Witness &nbsp; / &nbsp; Chapter I</p><h1>A walk under the olives</h1></div><small id="kind"></small></header>
<section id="stage" aria-label="Unreal Engine gameplay views">
<img id="new" alt=""><img id="old" alt="">
<div id="tags"><span id="left">Previous</span><span id="right">TreeGen</span></div>
<input type="range" min="0" max="100" value="48" aria-label="Percentage of the previous image visible on the left" id="range">
<div id="edge"></div></section>
<nav aria-label="Locations"></nav><p id="note" aria-live="polite"></p>
<footer><span>Unreal Engine 5.9 &nbsp; · &nbsp; 1280 × 720 &nbsp; · &nbsp; Kinneret</span><span>TreeGen Studio &nbsp; / &nbsp; SamG-Coder</span></footer>
</main>
<script>
const shots=__SHOTS__;
const $=s=>document.querySelector(s), range=$('#range'),nav=$('nav');
function drag(){
  const p=Number(range.value);
  $('#stage').style.setProperty('--pct',p+'%');
  $('#left').style.visibility=p<24?'hidden':'visible';
  $('#right').style.visibility=p>76?'hidden':'visible';
  range.setAttribute('aria-valuetext',p+'% previous, '+(100-p)+'% TreeGen');
}
function show(i){
  const [title,previous,now,note]=shots[i];
  $('#new').src=now;$('#new').alt=title+' with TreeGen';
  if(previous){$('#old').src=previous;$('#old').alt=title+' before TreeGen'}
  for(const node of [$('#old'),$('#tags'),$('#edge'),range])node.hidden=!previous;
  $('#kind').textContent=previous?'Drag to compare':'Grove walk · TreeGen';
  $('#note').textContent=note;
  [...nav.children].forEach((b,j)=>b.setAttribute('aria-pressed',i===j));
  drag();
}
shots.forEach(([name],i)=>{const b=document.createElement('button');b.textContent=name;b.onclick=()=>show(i);nav.append(b)});
range.oninput=drag;show(0);
</script></html>"""
path=root/'TreeGen.html'
path.write_text(page.replace('__SHOTS__',json.dumps(shots,separators=(',',':'))),encoding='utf8')
print(path,path.stat().st_size)
from playwright.sync_api import sync_playwright
with sync_playwright() as pw:
    browser=pw.chromium.launch(headless=True,channel='chrome',args=['--disable-gpu'])
    try:
        for width,height in [(1440,1000),(390,844)]:
            p=browser.new_page(viewport={'width':width,'height':height},offline=True)
            errors=[]
            p.on('pageerror',lambda err:errors.append(str(err)))
            p.goto(path.as_uri())
            for i in range(len(shots)):
                p.locator('nav button').nth(i).click()
                assert p.evaluate('document.documentElement.scrollWidth<=innerWidth')
                for target in ('#new','#old') if i<4 else ('#new',):
                    el=p.locator(target)
                    el.evaluate('el=>el.decode()')
                    assert el.evaluate('el=>el.naturalWidth===1280 && el.naturalHeight===720')
                slider=p.locator('#range')
                assert slider.is_visible()==(i<4)
                if i<4:
                    slider.press('Home')
                    assert p.locator('#left').is_hidden()
                    slider.press('End')
                    assert p.locator('#right').is_hidden()
                    slider.click(position={'x':width//3,'y':55})
                    assert 25<int(slider.input_value())<55
            assert not errors,errors
            p.locator('nav button').first.click()
            p.screenshot(path=str(root.parent/'Unreal/Saved'/f'TreeGenReview-{width}.png'),full_page=True)
            print(width,'verified seven views offline')
            p.close()
    finally:browser.close()
