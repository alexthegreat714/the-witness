"""Build the local chapter viewer from actual Unreal frames. No online dependencies."""
from pathlib import Path
from html import escape
import roads_route as route
root=Path(__file__).resolve().parents[1]/'Captures'
clip=max(root.glob('20*/Western-Galilee.mp4'))
folder=clip.parent
chapters=['Magdala','Tiberias','Cana','Coast road','Cana spring','Ridge road','Orchard road']
photos=[
 (88,'Magdala','Looking past the drying racks toward the lake'),
 (163,'Magdala','Dan and the clay seals'),
 (211,'Tiberias','The building yard and the steward’s house'),
 (298,'Tiberias','Leah’s accounts'),
 (387,'Cana','Approaching the press'),
 (488,'Cana','At the edge of the vineyard'),
 (529,'Coast road','The driver’s stop'),
 (568,'Cana spring','The climb through the olive groves'),
 (610,'Ridge road','The shelter above the lake'),
 (668,'Orchard road','The pilgrim from Sychar')]
for k,_,_ in photos:assert (folder/f'view{k:04d}.png').exists()
timings=[round((next(a for a,b,i,j in route.STOPS if i==place)-6)/24,2) for place in range(1,8)]
buttons=''.join(f'<button type="button" data-start="{t}"><small>{int(t)//60}:{int(t)%60:02d}</small>{area}</button>' for t,area in zip(timings,chapters))
images=''.join(f'<a href="{folder.name}/view{k:04d}.png" target="_blank" rel="noopener"><figure><img loading="lazy" width="1280" height="720" alt="{escape(note)}" src="{folder.name}/view{k:04d}.png"><figcaption><b>{area}</b> {escape(note)}</figcaption></figure></a>' for k,area,note in photos)
html="""<!doctype html>
<html lang="en"><meta charset="utf-8"><meta name="viewport" content="width=device-width, initial-scale=1">
<title>The Witness · Western Galilee</title>
<style>
*{box-sizing:border-box}body{background:#101d1d;color:#fcf2dc;font:16px/1.5 system-ui,sans-serif;margin:0 auto;padding:clamp(15px,4vw,54px);max-width:1380px}
header{display:flex;flex-wrap:wrap;align-items:center;justify-content:space-between;gap:.8em;border-bottom:1px solid #3c504a;padding-bottom:1.1em}
header span{letter-spacing:.19em;color:#e9bd77;font-weight:650;font-size:12px}h1,h2{font:normal clamp(34px,5vw,64px)/1.1 Georgia,serif;margin:.53em 0 .35em}
h2{font-size:clamp(28px,3vw,39px);margin-top:1.1em}p{color:#c2cdc3;max-width:68ch;margin:0 0 1.45em}
a{color:#efca8c;text-underline-offset:.23em}video{width:100%;aspect-ratio:16/9;background:#071010;display:block}
nav{display:grid;grid-template-columns:repeat(auto-fit,minmax(125px,1fr));gap:3px;margin:5px 0 1em}
button{padding:.87em .85em;display:block;text-align:left;font:inherit;background:#203434;color:#fff6e6;border:0;cursor:pointer;font-size:14px}
button[aria-current],button:hover{background:#edd29c;color:#101d1d}
small{font:12px/1.55 monospace;display:block;opacity:.8}section{display:grid;grid-template-columns:repeat(auto-fit,minmax(min(100%,426px),1fr));gap:1.55em 1.3em;}
figure{margin:0}figcaption{color:#cccfc4;font-size:15px;margin:.68em 0}figcaption b{margin-right:.54em;color:#eed29c}
section a{text-decoration:none}img{width:100%;height:auto;display:block}section a:hover img,:focus-visible{outline:2px solid #eed29c;outline-offset:4px}
details{border-block:1px solid #40504b;padding:1em 0;margin:1.5em 0}summary{cursor:pointer}details p{margin:1em 0 0}
</style>
<header><span>THE WITNESS &nbsp; / &nbsp; GALILEE</span><a href="@DIR/Western-Galilee.mp4" download>Save video ↓</a></header>
<main>
<h1>Western Galilee</h1>
<p>Start at the salt scales in Magdala. Follow a shipment to Tiberias, visit the wedding court in Cana, then meet the travelers along the four roads.</p>
<video playsinline controls preload="metadata" poster="@DIR/view0088.png" src="@DIR/Western-Galilee.mp4" aria-label="Silent first-person walkthrough of Western Galilee"></video>
<nav aria-label="Jump to a place">@BUTTONS</nav>
<p>This silent Unreal Engine test follows one set of choices. It uses the map between stops. Pause to read the conversations. The recording samples eight frames per second.</p>
<details><summary>Take the route yourself</summary>
<p>Open Witness.uproject in Unreal 5.9. Press Play, select an origin and name, then press M and 1. Follow the gold marker. Press E to talk, 1–3 to answer, Q to recall a conversation and T to find a bed.</p>
<p>For a walk around the whole district, follow the shore to Tiberias, head inland over the ridge, round the orchard bend and go down through Cana past the spring. Press M and 8 to return to your campaign.</p></details>
<h2>Along the road</h2><p>Open a frame to view it at full resolution.</p>
<section>@IMAGES</section></main>
<script>
const video=document.querySelector("video"), list=[...document.querySelectorAll('button')];
for(const b of list)b.onclick=()=>{video.currentTime=Number(b.dataset.start);video.play().catch(()=>{});};
video.ontimeupdate=()=>{const active=list.filter(b=>Number(b.dataset.start)<=video.currentTime).pop();
for(const b of list)if(b===active)b.setAttribute("aria-current","true");else b.removeAttribute("aria-current")};
</script></html>""".replace('@DIR',folder.name).replace('@BUTTONS',buttons).replace('@IMAGES',images)
(root/'Western-Galilee.html').write_text(html,encoding='utf8')
print(clip,timings)
