from pathlib import Path
import subprocess,sys
root=Path(__file__).resolve().parents[1]
p=root/'Unreal/Content/Harbor'
scene=(p/'MarketDay.umap').read_bytes()
for folder,n in [('Meshes',10),('Market',3),('Surfaces',9)]:
    items=[k for k in (p/folder).glob('*.uasset') if folder!='Meshes' or not k.stem.startswith(('SM_Lake','SM_Residents'))]
    assert len(items)==n and all(k.stem.encode() in scene for k in items)
    print(n,folder,'OK')
d=sorted((root/'Captures').glob('20*'))[-1]
lines=(d/'session.log').read_text(errors='replace').splitlines()
failures=[l for l in lines if any(t in l.lower() for t in ['failed to compile material','failed to load /game','fatal error','missing material','incompatible sampler','missing texture','material: warning','failed to build','[sm6]'])]
print('Map loaded',any('LoadMap(/Game/Harbor/MarketDay)' in l for l in lines),d.name,len(list(d.glob('view*.png'))))
print(*failures[:6],sep='\n')
print(lines[-1][:150])
assert not failures
if '--video' in sys.argv:
    assert any('LoadMap(/Game/Harbor/MarketDay)' in l for l in lines)
    assert len(list(d.glob('view*.png')))==240
    for v in d.glob('*.mp4'):
        subprocess.run(['ffmpeg','-v','error','-xerror','-hwaccel','none','-threads','3','-i',str(v),'-f','null','-'],check=True)
        print('decoded',v.name,v.stat().st_size)
