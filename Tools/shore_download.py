import hashlib,json,urllib.request
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
base=Path(__file__).resolve().parents[1]/'ArtSource'
base.mkdir(exist_ok=True)
def grab(url):
    request=urllib.request.Request(url,headers={'User-Agent':'TheWitness/1.0 local Unreal environment study'})
    with urllib.request.urlopen(request,timeout=22) as response:
        return response.read()
assets={'Ground':'sandy_gravel','Rock':'dark_rock','Ashlar':'rustic_stone_wall','Bark':'bark_willow','Wood':'weathered_brown_planks','Mud':'clay_plaster','Lime':'white_plaster_rough_01','Shore':'river_small_rocks','Hills':'aerial_grass_rock','Reed':'brown_planks_03','Sail':'fabric_pattern_05','Rope':'brown_leather','Lake':'damp_sand'}
def download(k):
    name=assets[k]
    try:
        d=json.loads(grab('https://api.polyhaven.com/files/'+name))
        for tag,opt in [('Color','Diffuse'),('Normal','nor_dx'),('Rough','Rough')]:
            if k=='Lake' and tag!='Normal':continue
            try:
                index=d.get(opt) or d.get('col_01')
                size='2k' if k in ('Ground','Wood','Rock','Shore','Ashlar','Hills') else '1k'
                entry=index[size]['jpg']
                file=base/(k+tag+'.jpg')
                if not file.exists():
                    raw=grab(entry['url'])
                    assert hashlib.md5(raw).hexdigest()==entry['md5']
                    file.write_bytes(raw)
                print(k,tag,entry['url'].split('/')[-1],flush=True)
            except Exception as ex:print(k,opt,ex,list(d),flush=True)
    except Exception as ex:print(k,ex,flush=True)
with ThreadPoolExecutor(5) as pool:list(pool.map(download,assets))
(base/'sources.json').write_text(json.dumps({k:'https://polyhaven.com/a/'+v for k,v in assets.items()},indent=2))
