"""Monitor the local Kinneret bake or most recent automated Unreal playthrough."""
from pathlib import Path
import sys, datetime, psutil
root=Path(__file__).resolve().parents[1]
print(datetime.datetime.now())
for p in psutil.process_iter(['name']):
    try:
        if p.name().startswith(('UnrealEditor','ShaderCompileWorker')):
            print(p.pid,p.name(),p.num_threads(),p.memory_info().rss>>20,p.cpu_times()[:2],round(datetime.datetime.now().timestamp()-p.create_time()))
    except psutil.Error:pass
log=root/'Tools/water_scene.log'
if '--play' in sys.argv:
    out=sorted((root/'Captures').glob('20*'))[-1]
    print(out.name,len(list(out.glob('view*.png'))))
    log=out/'session.log'
if log.is_file():
    lines=log.read_text(errors='replace').splitlines()
    for l in [l for l in lines if any(s in l for s in ['Error:', 'Traceback','GALILEE','WITNESS','Failed to compile','[SM6]','LoadMap(/Game'])][-10:]+lines[-1:]: print(l[:270].encode('ascii','replace').decode())
