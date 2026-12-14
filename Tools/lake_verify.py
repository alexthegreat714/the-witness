"""Check recorded boat motion, view changes and shader compilation in UE."""
from pathlib import Path
import math, re, subprocess, sys
from lake_waves import header
root=Path(__file__).resolve().parents[1]
p=root/'Unreal/Content/FirstCatch'
scene=(p/'Kinneret.umap').read_bytes()
allparts=list((p/'Water/Meshes').glob('*.uasset'))
assert len(allparts)==15 and all(part.stem.encode() in scene for part in allparts)
assert not b'SM_Lake_Kinneret' in scene and b'M_Lake' in scene
assert len(list((p/'Water/Surfaces').glob('*.uasset')))==5 and b'M_Immersion' in scene
assert (root/'Unreal/Source/Witness/Waves.inl').read_text()==header()
assert b'SM_Person0_' in scene and b'SM_Person6_' in scene
print('Map, wave data, cast and 15 water meshes checked')
if '--video' not in sys.argv:sys.exit(0)
out=sorted((root/'Captures').glob('20*'))[-1]
log=(out/'session.log').read_text(errors='replace')
assert 'LoadMap(/Game/FirstCatch/Kinneret)' in log
assert 'WITNESS lake active hull=5' in log and 'WITNESS posture parts=42' in log
for error in ('Failed to compile Material','Failed to load /Game','[SM6]','Fatal error:', 'Assertion failed:', 'missing texture'):
    assert error.lower() not in log.lower(),error
def report(line):
    return {k:float(v) for k,v in re.findall(r'(\w+)=(-?[\d.]+)',line)}
records=[report(line) for line in log.splitlines() if 'WITNESS boat t=' in line]
aboard=[p for p in records if p['aboard']==1]
assert {p['mode'] for p in aboard}=={0,1,2}
assert records[-1]['aboard']==0
assert max(p['xy'] for p in aboard)>4200.
assert max(p['speed'] for p in aboard)>250
assert max(p['strikes'] for p in aboard)>=8
assert max(p['roll'] for p in aboard)-min(p['roll'] for p in aboard)>.025
assert max(p['z'] for p in aboard)-min(p['z'] for p in aboard)>6.
assert all(-55<p['z']<-9 and abs(p['roll'])<.3 and math.isfinite(p['speed']) for p in records)
print('Verified rowing, all camera modes and return. Max speed %.2f m/s, %d impacts, vertical range %.1f cm.'%
      (max(p['speed'] for p in aboard)*.01,records[-1]['strikes'],max(p['z'] for p in aboard)-min(p['z'] for p in aboard)))
assert len(list(out.glob('view*.png')))==int((out/'frames.txt').read_text())
video=out/'Witness-gameplay.mp4'
subprocess.run(['ffmpeg','-v','error','-xerror','-hwaccel','none','-threads','3','-i',str(video),'-f','null','-'],check=True)
print('Decoded',video,video.stat().st_size)
