"""Precompute Capernaum understory on the workstation. See ArtSource/TreeGen/README.md."""
from pathlib import Path
import subprocess, os, json, math, collections, struct, hashlib
import numpy as np
from strand_detail import floor_height
from verge_field import ROOT, X0, Y0, PEOPLE
from treegen_sites import sites
from treegen_understory import sites as accents

game=Path(__file__).resolve().parents[1]
src=game/'ArtSource/TreeGen'
dest=src/'Marsh'

def sample():
    cache=game/'Unreal/Intermediate/Planting'
    cache.mkdir(parents=True,exist_ok=True)
    sdk=game/'Unreal/Intermediate/WitnessSDK/HostWin64/Win64/VS2022'
    vc=next(sdk.glob('14.44.*'))
    tools=vc/'bin/Hostx64/x64'
    win=Path('C:/Program Files (x86)/Windows Kits/10')
    inc=win/'Include/10.0.26100.0'
    lib=win/'Lib/10.0.26100.0'
    env=dict(os.environ,INCLUDE=';'.join(map(str,[vc/'include',inc/'ucrt',inc/'shared',inc/'um',src/'Scatter'])),
             LIB=';'.join(map(str,[vc/'lib/x64',lib/'ucrt/x64',lib/'um/x64'])))
    env['PATH']=str(tools)+';C:/Windows/System32;'+env.get('PATH','')
    subprocess.run([tools/'cl.exe','/nologo','/std:c++17','/O2','/EHsc','/MT',game/'Tools/shore_scatter.cpp'],env=env,cwd=cache,check=True)
    return subprocess.check_output([cache/'shore_scatter.exe'],cwd=cache,env=env,text=True).splitlines()

def populate(lines):
    with np.load(ROOT/'field.npz') as fields:
        cover,rush,shade,warm,flowers=[fields[k]/255 for k in ('cover','reeds','shelter','warm','blooms')]
    colonies=collections.defaultdict(list)
    occupy=[(x,y,22)for _,x,y,*_ in sites()]+[(x,y,min(20,h*.24))for _,x,y,_,h,_ in accents()]
    # Sculpt two openings between established olive groves and the retaining wall.
    for x,y,h,angle in [(1350,1080,404,92),(880,-1271,337,257)]:
        assert all(math.hypot(x-tx,y-ty)>244 for _,tx,ty,*_ in sites())
        colonies['Carob'].append([x,y,floor_height(x,y)-2.8,h,angle])
        occupy.append((x,y,31))
    shrubs={'Myrtle','Rockrose'}
    for row in lines:
        name,*data=row.split()
        x,y,scale,yaw,u=map(float,data)
        if abs(y)<(335 if name in shrubs else 205):continue
        if abs(y)>795 and name in shrubs and x<1210:continue
        if x<760 and abs(y)>434:continue
        i,j=round((y-Y0)/4),round((x-X0)/4)
        density=cover[i,j]
        if density<.23:continue
        wet,shadow,sun,bloom=rush[i,j],shade[i,j],warm[i,j],flowers[i,j]
        if name=='Reed':
            if wet<.17 or abs(y)<320:continue
            h,gate=107,wet
        else:
            if wet>.17 or x>1660:continue
            h,gate={
                'Rockrose':(54,.41*(1-shadow*.9)),
                'Myrtle':(79,.43*(.33+shadow*.67)),
                'Brome':(36,.92*(.33+.67*sun)),
                'Poppy':(38,.45*bloom*(1-shadow*.8)),
                'Yarrow':(32,.52*(.25+bloom*.75)),
            }[name]
        if u>density*gate:continue
        h*=scale
        clearance=96 if name in shrubs else 72
        if any(math.hypot(x-a,y-b)<clearance for a,b in PEOPLE):continue
        if any(math.hypot(x-a,y-b)<r+(.44*h if name in shrubs else 1) for a,b,r in occupy):continue
        z=floor_height(x,y)
        if z<(-38 if name=='Reed' else -19):continue
        grade=max(abs(floor_height(x+dx,y+dy)-z) for dx,dy in [(13,0),(0,13),(-13,0),(0,-13)])
        if grade>4.5:continue
        if name in shrubs:
            if len(colonies[name])>=(8 if name=='Myrtle' else 18):continue
            occupy.append((x,y,.58*h))
        colonies[name].append([x,y,round(z-.031*h,3),round(h,2),yaw])
    return colonies

def cluster(models,points):
    # Keep expensive trees and shrubs shared. Batch the light seed heads
    # by side of the street and material to keep their draw count low.
    batches={}
    for species in ['Brome','Reed','Yarrow','Poppy']:
        m=models[species]
        part,=m['parts']
        buf=(dest/(part['file']+'.bin')).read_bytes()
        v,f=struct.unpack_from('<II',buf)
        data=np.frombuffer(buf,dtype='<f4',count=v*14,offset=8).reshape(v,14)
        idx=np.frombuffer(buf,dtype='<u4',offset=8+v*56).reshape(f,3)
        for side,sign in [('North',1),('South',-1)]:
            plants=[p for p in points[species] if p[1]*sign>0]
            assert plants
            cards=np.empty((len(plants),v,14),dtype='<f4')
            for k,(x,y,z,h,yaw) in enumerate(plants):
                a=math.radians(yaw)
                co,si=math.cos(a),math.sin(a)
                verts=cards[k]
                verts[:]=data
                verts[:,:3]=data[:,:3]@np.array([[co,si,0],[-si,co,0],[0,0,1]])*(h/m['height'])+[x,y,z]
                verts[:,9]=(verts[:,9]+k*.61803)%1
                verts[:,13]=h/100
                pigment=.83+.15*math.sin(.023*x-.007*y)
                verts[:,5:8]*=[pigment,.86*pigment+.13,.79*pigment+.19]
            indices=idx[None]+np.arange(len(plants),dtype='<u4')[:,None,None]*v
            ct=len(plants)
            blob=struct.pack('<II',v*ct,f*ct)+cards.tobytes()+indices.tobytes()
            name=species+side
            key=name+'_'+hashlib.sha256(blob).hexdigest()[:10]
            assert np.isfinite(cards).all() and indices.max()<v*ct
            (dest/(key+'.bin')).write_bytes(blob)
            batches[name]=dict(parts=[dict(part,file=key,verts=v*ct,triangles=f*ct)],count=ct)
    (dest/'clusters.json').write_text(json.dumps(batches,indent=2))

if __name__=='__main__':
    points=populate(sample())
    models=json.loads((dest/'models.json').read_text())
    assert all(points[key] for key in models)
    triangles=sum(sum(p['triangles'] for p in models[k]['parts'])*len(pts)for k,pts in points.items())
    print({k:len(pts) for k,pts in points.items()},triangles,'triangles')
    cluster(models,points)
    (dest/'sites.json').write_text(json.dumps(points,separators=(',',':')))
