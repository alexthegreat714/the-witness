"""Check actual captured progress, the delivery clip, and local content references."""
from pathlib import Path
import re,subprocess,json,sys
root=Path(__file__).resolve().parents[1]
out=root/'Captures'/'20261213-185610'
s=(out/'session.log').read_text(errors='ignore')
assert set(map(int,re.findall('BANKS arrived ([0-9]+) at',s)))==set(range(15))
assert set(map(int,re.findall('BANKS stage=[0-9]+ origin=0 page=([0-9]+)',s)))==set(range(21))
assert 'BANKS stage=17 origin=0 page=20' in s and 'save=0' not in s
assert 'Fatal error' not in s and 'Ensure condition failed' not in s
print('Complete 3D walk and journal through Pentecost, 15 waypoint arrivals, save/readback OK.',flush=True)
for name in ('JORDAN.md','README.md'):
    for target in re.findall(r'\]\(([^)]+)\)',(root/name).read_text(encoding='utf8')):
        if ':' not in target and not target.startswith('#') and not (root/target.split('#')[0]).exists():print('Check link',target)
assert len(list((root/'Unreal/Content/FirstCatch/Banks/Voice').glob('*.uasset')))==96
for p in ['Lane','Jordan']:
    for m in json.loads((root/f'ArtSource/Banks/{p}/manifest.json').read_text()):
        assert (root/('Unreal/Content/FirstCatch/Banks/Meshes/SM_'+m['name']+'.uasset')).is_file()
print('Verified presence of spoken calls and active district meshes.',flush=True)
video=out/'The-Jordan.mp4'
assert video.stat().st_size>1000000
info=json.loads(subprocess.check_output(['ffprobe','-loglevel','error','-show_streams','-of','json',str(video)],timeout=45))['streams'][0]
assert 51<=float(info['duration'])<=52 and (info['width'],info['height'])==(1280,720)
subprocess.run(['ffmpeg','-v','error','-xerror','-threads','3','-i',str(video),'-f','null','-'],check=True,timeout=60)
print('Verified',info['duration'],'seconds',video.stat().st_size,'bytes.',flush=True)
