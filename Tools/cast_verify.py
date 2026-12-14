from pathlib import Path
import subprocess,sys
root=Path(__file__).resolve().parents[1]
p=root/'Unreal/Content'/sys.argv[1]
scene=(p/'Landing.umap').read_bytes()
for folder,n in [('Meshes',42),('Surfaces',9),('Maps',7)]:
    items=list((p/folder).glob('*.uasset'))
    assert len(items)==n
    if folder!='Maps':assert all(k.stem.encode() in scene for k in items)
    print(n,folder,'OK')
assert b'SM_Residents_Skin' not in scene and b'SM_Residents_Cloth' not in scene
if sys.argv[1]=='FirstCatch':
    for folder,n in [('Backdrop',4),('Errand',10)]:
        items=list((p/folder).glob('*.uasset'))
        assert len(items)==n and all(item.stem.encode() in scene for item in items)
        print(n,folder,'OK')
if '--video' not in sys.argv:
    sys.exit(0)
d=sorted((root/'Captures').glob('20*'))[-1]
lines=(d/'session.log').read_text(errors='replace').splitlines()
failures=[l for l in lines if any(t in l.lower() for t in ['failed to compile material','failed to load /game','fatal error','missing material','incompatible sampler','missing texture','material: warning','failed to build','[sm6]'])]
print(d.name,len(list(d.glob('view*.png'))))
print(*failures[:6],sep='\n')
assert not failures
if '--video' in sys.argv:
    assert any('LoadMap(/Game/'+sys.argv[1]+'/Landing)' in l for l in lines)
    total=int((d/'frames.txt').read_text()) if (d/'frames.txt').is_file() else 240
    assert len(list(d.glob('view*.png')))==total
    if sys.argv[1]=='FirstCatch':
        for entry in ('posture parts=42','stage=0','stage=1 knots=0','knots=1','knots=2','stage=2 knots=3','stage=3','stage=4','stage=5','journal=1'):
            assert any('WITNESS '+entry in line or ('WITNESS stage=' in line and entry in line) for line in lines), entry
        assert sum('WITNESS stage=5' in l for l in lines)==2, 'missing final choice'
    v=d/'Witness-gameplay.mp4'
    subprocess.run(['ffmpeg','-v','error','-xerror','-hwaccel','none','-threads','3','-i',str(v),'-f','null','-'],check=True)
    print('decoded',v.name,v.stat().st_size)
