"""Latest playtest progress. Restrict output to this project's marks."""
from pathlib import Path
root=Path(__file__).resolve().parents[1]
for pattern,name in [('Unreal/Saved/RoadCheck-*','run.log'),('Captures/20*','session.log')]:
    out=max(root.glob(pattern),key=lambda d:d.name)
    p=out/name
    print(out.name,len(list(out.glob('view*.png'))))
    if not p.exists():continue
    lines=p.read_text(errors='ignore').splitlines()
    for s in [s for s in lines if any(k in s for k in ('FEET ','STALL ','ARBEL ','Fatal error','save=0','LogTemp: Error','Ensure condition failed'))][-6:]:
        print(s.split('Display: ')[-1][:130])
    print(lines[-1][:100] if lines else '')
