from pathlib import Path
import datetime
d=sorted((Path(__file__).resolve().parents[1]/'Captures').glob('20*'))[-1]
print(datetime.datetime.now(),d.name,len(list(d.glob('view*.png'))))
if (d/'session.log').exists():
    log=(d/'session.log').read_text(errors='replace').splitlines()
    for l in [l for l in log if any(k in l for k in ['WITNESS ', 'Failed to compile material','Fatal error','LoadMap(/Game','LogWindows: Error','[SM6]','Assertion failed:'])][-15:]+log[-1:]:
        print(l[:200].encode('ascii','replace').decode())
