from pathlib import Path
import sys,subprocess
root=Path(__file__).resolve().parents[1]
out=sorted((root/'Captures').glob('20*'))[-1]
g=root/'Unreal/Content/Galilee'
latest=(g/'Lakeside.umap').is_file() and '--first-light' not in sys.argv
mapdata=(g/('Lakeside.umap' if latest else 'FirstLight.umap')).read_bytes()
for d,count in [('Surfaces',14),('Maps',37),('Meshes',42)]+([('LakesideMeshes',10)] if latest else []):
    files=list((g/d).glob('*.uasset'))
    print(d,len(files),'%.2f MiB'%(sum(f.stat().st_size for f in files)/2**20))
    assert len(files)>=count
    if d!='Maps':
        for f in files:
            stem=f.stem
            if latest and d=='Meshes' and (g/'LakesideMeshes'/('SM_Lake_'+stem[3:]+'.uasset')).exists():
                continue
            assert stem.encode() in mapdata,stem
lines=(out/'session.log').read_text(errors='ignore').splitlines()
print(out.name,len(list(out.glob('view*.png'))))
for l in lines:
    if any(k in l.lower() for k in ['failed to compile material','failed to load /game','logload: took','game class is','error:', 'fatal error','missing material','incompatible sampler','missing texture','material: warning','failed to build','logexit: exiting']): print(l[:240])
print('recent',*[l[:168] for l in lines[-3:]],sep='\n')
if (out/'Witness-gameplay.mp4').is_file():
    subprocess.run(['ffmpeg','-v','error','-xerror','-hwaccel','none','-threads','3','-i',str(out/'Witness-gameplay.mp4'),'-f','null','-'],check=True)
    print('Decoded gameplay video')
