from pathlib import Path
import psutil,datetime as dt, re
root=Path(__file__).resolve().parents[1]
print(dt.datetime.now(),flush=True)
for p in psutil.process_iter(['name','pid']):
    if (p.info['name'] or '').lower().startswith(('unrealeditor','shadercompileworker')):
        try: print(p.pid,p.name(),p.memory_info().rss//1048576,'MiB',p.status(),p.num_threads(),p.cpu_times()[:2], 'foam batch' if 'run_all_cases.py' in ' '.join(p.cmdline()) else '')
        except psutil.Error:pass
dirs=sorted((root/'Captures').glob('20*'))
if dirs:
    d=dirs[-1]
    print(d.name,len(list(d.glob('view*.png'))),'frames')
    log=d/'session.log'
    if log.is_file():
        lines=log.read_text(errors='replace').splitlines()
        print('log',len(lines))
        for l in [l for l in lines if any(t in l.lower() for t in ['error:','fatal error','failed to compile material','game class is','gamemode is','logload: took','failed to load /game','game mode is','shadercompiler: display: shaders left','can\'t find file','witness_map'])][-10:]+lines[-6:]:
            print(l[:230].encode('ascii','replace').decode())
