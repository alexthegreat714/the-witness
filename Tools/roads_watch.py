"""Progress in the latest regional playtest and render, without reading other processes."""
from pathlib import Path
root=Path(__file__).resolve().parents[1]
for pattern,log in [('Unreal/Saved/RoadCheck-*','run.log'),('Captures/20*','session.log')]:
 folder=max(root.glob(pattern),key=lambda d:d.stat().st_mtime,default=None)
 if not folder:continue
 p=folder/log
 print(p,len(list(p.parent.glob('view*.png'))))
 if p.exists():
    txt=p.read_text(errors='replace').splitlines()
    print(*[s[:156] for s in txt if 'WEST ' in s or 'Error:' in s or 'Fatal error' in s][-8:],txt[-1][:156],sep='\n')
