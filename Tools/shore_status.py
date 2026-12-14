from pathlib import Path
import psutil as ps,datetime as dt
print(dt.datetime.now())
for p in ps.process_iter(['name']):
    try:
        if p.name().startswith(('UnrealEditor','ShaderCompileWorker')):
            print(p.pid,p.name(),p.status(),p.num_threads(),p.memory_info().rss>>20,p.cpu_times()[:2])
    except ps.Error:pass
for f in Path(__file__).parent.glob('galilee*.log'):
    if f.name!='galilee_scene.log':continue
    lines=f.read_text(errors='replace').splitlines()
    print(f.name,len(lines))
    for l in [l for l in lines if 'GALILEE' in l or 'Error:' in l][-6:]+lines[-2:]:print(l[:200].encode('ascii','replace').decode())
