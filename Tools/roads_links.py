from html.parser import HTMLParser
from pathlib import Path
import re,subprocess
class Links(HTMLParser):
    def __init__(self):
        super().__init__()
        self.refs=[];self.stops=[];self.pics=[]
    def handle_starttag(self,tag,attrs):
        a=dict(attrs)
        for k in ('href','src','poster'):
            if k in a:
                t=Path('Captures')/a[k]
                assert t.is_file() and t.stat().st_size>1500,t
                self.refs.append(t)
        if tag=='button':self.stops.append(float(a['data-start']))
        if tag=='img':self.pics.append(a['src'])
html=Path('Captures/Western-Galilee.html').read_text('utf8')
a=Links()
a.feed(html)
assert len(a.stops)==7 and len(a.pics)==10 and sorted(a.stops)==a.stops and a.stops[-1]<88
assert len(a.refs)==23
subprocess.run(['node','--check','-'],input=html.split('<script>')[1].split('</script>')[0].encode(),check=True)
for file in ('README.md','STORY.md','JORDAN.md','WESTERN-GALILEE.md','Design/WORLD.md'):
 p=Path(file)
 for k in re.findall(r'\]\(([^)]+)\)',p.read_text('utf8')):
    if '://' not in k and not k.startswith('#') and ('GALILEE' in k.upper() or file=='WESTERN-GALILEE.md'):
        assert (p.parent/k.split('#')[0]).exists(),(file,k)
print('Viewer links, timestamps, JS, full-size screenshots and player guide passed.')
