"""Check the saved FirstCatch/Kinneret and optionally a gameplay capture."""
from pathlib import Path
import subprocess,sys,json
from PIL import Image
import wave
import numpy as np
from landing_audio import sources,root as audio
root=Path(__file__).resolve().parents[1]
scene=root/'Unreal/Content/FirstCatch'
level=(scene/'Kinneret.umap').read_bytes()
if b'/Game/FirstCatch/TreeGen/' in level:
    folder=scene/'TreeGen'
    source=root/'ArtSource/TreeGen/Export'
    models=json.loads((source/'models.json').read_text())
    foliage=set()
    for data in models.values():
        if data.get('sourceOnly'):continue
        for part in data['parts']:
            key=part['file']
            asset=folder/'Meshes'/('SM_'+key+'.uasset')
            assert asset.stat().st_size>10000 and ('/Game/FirstCatch/TreeGen/Meshes/SM_'+key).encode() in level,key
            mat=part['material']
            assert ('/Game/FirstCatch/TreeGen/Surfaces/M_'+mat).encode() in asset.read_bytes()
            material=(folder/'Surfaces'/('M_'+mat+'.uasset')).read_bytes()
            for suffix in ('Normal','Color','Rough'):
                name=mat+suffix
                assert ('/Game/FirstCatch/TreeGen/Maps/'+name).encode() in material
                assert (folder/'Maps'/(name+'.uasset')).stat().st_size>1000
            if part['leaf']:
                with Image.open(source/(mat+'Color.png')) as im:
                    assert im.mode=='RGBA' and im.getextrema()[-1][1]>185
            foliage.add(data['species'])
    print('TreeGen verified',sum(not m.get('sourceOnly') for m in models.values()),'models,',sorted(foliage))
planted=b'/Game/FirstCatch/Verge/Surfaces/M_VergeSoil' in level
if planted:
    mat=(scene/'Verge/Surfaces/M_VergeSoil.uasset').read_bytes()
    for key in ['WallHerbs','Grasses','Fallow','Banks','Crown','Colonies']:
        assert ('/Game/FirstCatch/Verge/Meshes/SM_'+key).encode() in level
        assert (scene/'Verge/Meshes'/('SM_'+key+'.uasset')).stat().st_size>10000
    for key in ['Verge/Maps/VergeRough','Finish/Near/Maps/TrailNormal','Finish/Near/Maps/TrailRough']:
        assert ('/Game/FirstCatch/'+key).encode() in mat
    print('Verge meshes, soil and shared wear masks checked')
for folder,expected in (('Near',15),('Ridge',17),('People',19),('Dressing',7),('Audio',4)):
    items=list((scene/'Finish'/folder).rglob('*.uasset'))
    assert len(items)==expected,folder
    materials=b''.join(f.read_bytes() for f in items if f.stem.startswith('M_'))
    for f in items:
        assert f.stat().st_size>1200
        ref='/Game/FirstCatch/Finish/'+f.relative_to(scene/'Finish').with_suffix('').as_posix()
        if planted and f.stem=='M_Walk':continue  # replaced by M_VergeSoil
        assert ref.encode() in (materials if f.parent.name=='Maps' else level),ref
    print(folder,len(items),'assets')
for k in ('M_Lake','M_Immersion','M_Cumulus','Lane_Rushes','Errand_Catch','Morning at the nets','SM_Trade','M_Orchard'):
    assert k.encode() in level,k
for i in range(7):
    assert ('SM_Person%d_Retouched_Cloth'%i).encode() in level
for key in sources:
    assert ('/Game/FirstCatch/Finish/Audio/Cove'+key).encode() in level
    with wave.open(str(audio/('Cove'+key+'.wav')),'rb') as f:
        assert f.getnchannels()==1 and f.getframerate()==32000 and f.getsampwidth()==2
        y=np.frombuffer(f.readframes(f.getnframes()),dtype='<i2')/32768
        assert .015<y.std()<.18 and np.abs(y).max()<.99
        assert np.max(np.abs(y[:1]-y[-1:]))<.34
print('Level references, seven garments, quest props and four uncompressed sound loops passed')
if len(sys.argv)>1:
    d=Path(sys.argv[1])
    log=(d/'session.log').read_text(errors='replace')
    assert 'LoadMap(/Game/FirstCatch/Kinneret)' in log
    assert 'WITNESS posture parts=42' in log and 'WITNESS lake active hull=5' in log
    for k in ['failed to compile material','failed to load /game','fatal error','missing material','incompatible sampler','missing texture','material: warning','failed to build','[sm6]', 'ensure condition failed','assertion failed:','failed to load /script/witness']:
        assert k not in log.lower(),k
    total=int((d/'frames.txt').read_text())
    frames=sorted(d.glob('view*.png'))
    assert total in (288,384,654)
    assert frames==[d/f'view{i:04d}.png' for i in range(total)]
    brightness=[]
    for frame in frames:
        with Image.open(frame) as im:
            assert im.size==(1280,720)
            brightness.append(im.convert('L').resize((1,1)).getpixel((0,0)))
    print(total,'frames. Luma range',min(brightness),max(brightness))
    assert min(brightness)>12 and max(brightness)<244
    if total==654:
        for k in ['stage=0','stage=1 knots=0','knots=1','knots=2','stage=2','stage=3','stage=4','stage=5','journal=1']:
            assert k in log,k
        assert log.count('WITNESS stage=5')==2
        print('All quest interactions and journal confirmed')
    clips=[('Witness-gameplay.mp4',720)]
    if total!=384:clips.append(('Before-and-after.mp4',1440))
    for name,height in clips:
        path=d/name
        streams=json.loads(subprocess.check_output(['ffprobe','-v','error','-show_streams','-of','json',str(path)],creationflags=getattr(subprocess,'CREATE_NO_WINDOW',0)))['streams']
        assert [s['codec_name'] for s in streams]==['h264','aac']
        v,a=streams
        assert (v['width'],v['height'],int(v['nb_frames']))==(1280,height,total)
        assert a['channels']==2 and all(abs(float(s['duration'])-total/24)<.04 for s in streams)
        subprocess.run(['ffmpeg','-v','error','-xerror','-hwaccel','none','-threads','3','-i',str(path),'-f','null','-'],check=True,creationflags=getattr(subprocess,'CREATE_NO_WINDOW',0))
        print('Decoded',path,path.stat().st_size)
