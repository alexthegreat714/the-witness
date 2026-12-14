"""Create a single self-contained chapter. Keep source artwork unmodified."""
from pathlib import Path
import base64
root=Path(__file__).resolve().parents[1]
src=root/'ChapterOne'
images={f.stem:'data:image/png;base64,'+base64.b64encode(f.read_bytes()).decode('ascii') for f in (src/'art').glob('*.png')}
assert set(images)=={'hill','shore','court','lane'}
html=(src/'index.html').read_text(encoding='utf-8').replace('src="art/hill.png"','')
html=html.replace('<link rel="stylesheet" href="game.css">','<style>'+(src/'game.css').read_text(encoding='utf-8')+'</style>')
js=(src/'game.js').read_text(encoding='utf-8').replace("'art/'+img+'.png'","artwork[img]")
html=html.replace('<script src="game.js"></script>',"<script>const artwork="+repr(images)+";</script><script>"+js+"</script>")
(root/'Play Chapter One.html').write_text(html,encoding='utf-8')
