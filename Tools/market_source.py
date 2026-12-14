from pathlib import Path
from concurrent.futures import ThreadPoolExecutor
import urllib.request,json,hashlib
dest=Path(__file__).resolve().parents[1]/'ArtSource'/'Market'
dest.mkdir(exist_ok=True)
def fetch(url):
    with urllib.request.urlopen(urllib.request.Request(url,headers={'User-Agent':'TheWitness environment/1.0'}),timeout=22) as resp:return resp.read()
def load(t):
    name,url,md5=t
    f=dest/name
    if not f.exists():
        data=fetch(url)
        assert not md5 or hashlib.md5(data).hexdigest()==md5
        f.write_bytes(data)
    print(f.name,f.stat().st_size,flush=True)
def source(k):
    if k=='Face':
        load(('human.obj','https://raw.githubusercontent.com/makehumancommunity/makehuman/master/makehuman/data/3dobjs/base.obj',None))
        return
    n=allmaps[k]
    j=json.loads(fetch('https://api.polyhaven.com/files/'+n))
    for suffix,tag in [('Color','Diffuse'),('Rough','Rough'),('Normal','nor_dx')]:
        info=(j.get(tag) or j['col_01'])['2k']['jpg']
        load((k+suffix+'.jpg',info['url'],info['md5']))
allmaps={'Sunstone':'rough_block_wall','Stucco':'worn_cracked_plaster','Footpath':'sandy_gravel_02','Shingle':'rocky_gravel','Wattle':'bark_willow','Fibre':'fabric_pattern_05','Face':'MakeHuman'}
if __name__=='__main__':
    with ThreadPoolExecutor(5) as pool:list(pool.map(source,allmaps))
    (dest/'sources.json').write_text(json.dumps({k:('https://github.com/makehumancommunity/makehuman/blob/master/makehuman/data/3dobjs/base.obj' if k=='Face' else 'https://polyhaven.com/a/'+v) for k,v in allmaps.items()},indent=2))
