"""Check actual Unreal VSM counters and preserve a compact frame record."""
from pathlib import Path
import argparse, csv, json, re
from statistics import mean
from market_geometry import broad_caster

def verify(folder, before=False):
    log=(folder/'session.log').read_text(errors='replace')
    assert 'Log file closed' in log and 'Writing VSM accumulated stats' in log, folder
    for m in ('Fatal error:', 'Ensure condition failed', 'Failed to compile Material',
              'missing usage flag Nanite','WITNESS unavailable display control','GPU crash detected'):
        assert m not in log, (folder,m)
    paths=list((folder/'User/Saved/Profiling').glob('VSMStats*.csv'))
    assert len(paths)==1,paths
    with paths[0].open(newline='') as file:
        rows=list(csv.DictReader(file))
    expect=int(re.search(r'Writing VSM accumulated stats \((\d+) frames\)',log).group(1))
    assert len(rows)==expect and len(rows)>=300
    assert max(int(r['REQUESTED_THIS_FRAME_PAGES']) for r in rows)>0
    assert max(int(r['NON_NANITE_INSTANCES_DRAWN']) for r in rows)>0
    # UE 5.9 Shaders/Shared/VirtualShadowMapDefinitions.h, bit 0.
    hits=[int(r['OVERFLOW_FLAGS'])&1 for r in rows]
    print(folder.parent.name, sum(hits),'/',len(rows),'overflow frames,',
          round(mean(int(r['NON_NANITE_INSTANCES_DRAWN']) for r in rows),1),
          'mean conventional instances drawn')
    assert bool(sum(hits))==before,folder
    assert ('Non-Nanite Marking Job Queue overflow' in log)==before,folder
    assert not any(int(r['OVERFLOW_FLAGS'])&~1 for r in rows)
    return rows

if __name__=='__main__':
    p=argparse.ArgumentParser()
    for key in ('before','after','sweep','stream','out'):p.add_argument(key,type=Path)
    a=p.parse_args()
    root=Path(__file__).resolve().parents[1]/'Unreal/Saved/Reconstruction'
    meshes=json.loads((root/'inventory.json').read_text())
    casters={m['path'] for m in meshes if broad_caster(m['path'])}
    assert len(casters)==18
    assert all(m['NaniteEnabled']=='True' for m in meshes if m['path'] in casters)
    assert not any(broad_caster('/Game/Galilee/Meshes/SM_'+s) for s in ('Sails_Sail','Nets_Reed','Skiff_Wood'))
    assert (a.before/'cuts.json').read_bytes()==(a.after/'cuts.json').read_bytes()
    for folder in (a.before,a.after):
        assert len(list(folder.glob('view*.png')))==9
        assert 'WITNESS light ready tier=2 hwrt=1' in (folder/'session.log').read_text(errors='replace')
    data={s:verify(getattr(a,s),s=='before') for s in ('before','after','sweep','stream')}
    assert len(data['before'])==len(data['after'])
    assert len(data['sweep'])>2400
    a.out.mkdir(parents=True,exist_ok=True)
    with (a.out/'Shadow-frames.csv').open('w',newline='') as f:
        w=csv.writer(f)
        w.writerow(['run','frame','overflow_flags','non_nanite_instances_drawn','requested_pages'])
        for name,rows in data.items():
            for index,r in enumerate(rows,1):
                w.writerow([name,index,r['OVERFLOW_FLAGS'],r['NON_NANITE_INSTANCES_DRAWN'],r['REQUESTED_THIS_FRAME_PAGES']])
    print('PASS rigid groups, replay, native presets and streaming scales')
