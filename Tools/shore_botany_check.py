"""Check the offline planting data and optionally the installed Unreal packages."""
from pathlib import Path
from collections import Counter
import json, struct, sys, math
from PIL import Image
from strand_detail import floor_height
from verge_field import PEOPLE
from treegen_sites import sites

game=Path(__file__).resolve().parents[1]
root=game/'ArtSource/TreeGen/Marsh'
content=game/'Unreal/Content/FirstCatch'
prefix='/Game/FirstCatch/Understory29/'
def check(installed=False):
    plants=json.loads((root/'models.json').read_text())
    points=json.loads((root/'sites.json').read_text())
    blocks=json.loads((root/'clusters.json').read_text())
    assert set(points)==set(plants)
    level=(content/'Kinneret.umap').read_bytes() if installed else b''
    totals=Counter()
    for k,rows in points.items():
        assert len(rows)>0
        for x,y,z,h,yaw in rows:
            assert all(map(math.isfinite,[x,y,z,h,yaw]))
            assert h>0 and 0<=yaw<=360
            assert abs(y)>=205 and min(math.hypot(x-a,y-b)for a,b in PEOPLE)>=72
            assert abs(floor_height(x,y)-z-(2.8 if k=='Carob' else .031*h))<.003
            if k=='Carob':
                assert abs(y)>900 and min(math.hypot(x-a,y-b) for _,a,b,*_ in sites())>244
            if k=='Reed':assert x>1450 and abs(y)>320
        if k not in ('Rockrose','Myrtle','Carob'):
            for side,sign in [('North',1),('South',-1)]:
                block=blocks[k+side]
                assert block['count']==sum(y*sign>0 for _,y,*_ in rows)
        totals.update(plants=len(rows))
    woody={k:plants[k] for k in ('Myrtle','Rockrose','Carob')}
    for k,m in {**woody,**blocks}.items():
        for part in m['parts']:
            file,mat=part['file'],part['material']
            data=(root/(file+'.bin')).read_bytes()
            v,t=struct.unpack_from('<II',data)
            assert (v,t)==(part['verts'],part['triangles']) and len(data)==8+56*v+12*t
            assert all(max(tri)<v for tri in struct.iter_unpack('<III',data[8+v*56:]))
            for suffix in ['Color','Normal','Rough']:
                with Image.open(root/(mat+suffix+'.png')) as im:
                    if part['leaf'] and suffix=='Color':assert im.mode=='RGBA' and im.getextrema()[-1][1]>185
                    im.load()
            count=1 if k in blocks else len(points[k])
            totals.update(meshes=1,actors=count,triangles=count*t)
            if installed:
                mesh='Meshes/SM_'+file
                shader='Surfaces/M_'+mat
                assert (prefix+mesh).encode() in level,mesh
                assert (prefix+shader).encode() in (content/'Understory29'/(mesh+'.uasset')).read_bytes(),shader
                surface=(content/'Understory29'/(shader+'.uasset')).read_bytes()
                for suffix in ['Color','Normal','Rough']:
                    image='Maps/'+mat+suffix
                    assert (prefix+image).encode() in surface and (content/'Understory29'/(image+'.uasset')).is_file(),image
    print('Kinneret' if installed else 'Baked data',dict(totals))

if __name__=='__main__':check('--installed' in sys.argv)
