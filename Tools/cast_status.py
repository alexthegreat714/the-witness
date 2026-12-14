from pathlib import Path
import datetime,sys
root=Path(__file__).resolve().parents[1]
print(datetime.datetime.now())
log=root/'Tools/cast_scene.log'
if '--play' in sys.argv:
    folder=sorted((root/'Captures').glob('20*'))[-1]
    print(folder.name,len(list(folder.glob('view*.png'))))
    log=folder/'session.log'
if log.exists():
    lines=log.read_text(errors='replace').splitlines()
    for l in [l for l in lines if 'GALILEE' in l or 'Error:' in l or 'Failed to compile material' in l or 'LoadMap(/Game' in l or 'ActorLocation =' in l][-9:]+lines[-2:]:print(l[:200].encode('ascii','replace').decode())
