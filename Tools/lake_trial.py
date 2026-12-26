"""Walk the packaged lake map from Capernaum to Magdala and report the frame rate. --dark checks the ground only, with no graphics. --trace saves half a minute of CPU trace. --night plays Mission 1 through by itself instead, --morning Mission 2, and --penny Mission 3."""
import os, re, subprocess, sys, time
from pathlib import Path
import psutil
game = Path(__file__).resolve().parents[1]/'Unreal'
DARK, MISSION = '--dark' in sys.argv, next((flag for name, flag in (('--morning', '-LakeMorning'), ('--penny', '-LakePenny'), ('--salt', '-LakeSalt'), ('--lines', '-LakeLines'), ('--law', '-LakeLaw'), ('--asked', '-LakeAsked'), ('--sight', '-LakeSight'), ('--taxes', '-LakeTaxes'), ('--night', '-LakeNight'), ('--town', '-LakeTown')) if name in sys.argv), None)
MISSION = MISSION or next((f"-LakePlay={a.split('=')[1]}" for a in sys.argv if a.startswith('--play=')), None)      # --play=halfway: one of those in LakeOffers.cpp
MISSION = MISSION or next((f"-LakeOpen={a.split('=')[1]}" for a in sys.argv if a.startswith('--open=')), None)      # --open=title, talk, haul, nets, crew or cargo
NIGHT = bool(MISSION)
stage = game/'Saved/Lake/Windows/Witness'
exe = stage/'Binaries/Win64/Witness.exe'
out = game/'Saved/Lake/trial'/f"{time.strftime('%m%d-%H%M%S')}-{os.getpid()}"
out.mkdir(parents=True)
heat = lambda: int(subprocess.check_output([r'C:\Windows\System32\nvidia-smi.exe', '--query-gpu=temperature.gpu', '--format=csv,noheader'], text=True))
while not DARK and heat() >= 70: time.sleep(5)
cmd = [str(exe), '/Game/LakeRegion/LakeRegion', MISSION or '-LakeTrial', '-nosound', '-unattended', '-NoSplash', '-NoVSync', '-UserDir='+out.as_posix(),
       '-abslog='+str(out/'session.log'), *[a for a in sys.argv[1:] if a.startswith('-Lake')]]
if DARK and NIGHT: cmd += ['-UseFixedTimeStep' if '--tape' in sys.argv else '-benchmark', '-fps=20']      # as fast as it will go; a benchmark has no sound
cmd += ['-nullrhi'] if DARK else ['-RenderOffscreen', '-windowed', '-ResX=1920', '-ResY=1080', '-ForceRes']
if '--tape' in sys.argv: cmd[cmd.index('-nosound')] = '-NonRealtimeAudio'; cmd += ['-LakeHear', '-LakeTape='+(out/'tape').as_posix()]      # what is heard, in a file and not aloud
for a in sys.argv:      # --kept=<file>: a kept game to go on from
    if a.startswith('--kept='): (out/'Saved/SaveGames').mkdir(parents=True); (out/'Saved/SaveGames'/Path(a[7:]).name).write_bytes(Path(a[7:]).read_bytes())
if '--trace' in sys.argv: cmd += ['-trace=cpu,frame', '-statnamedevents', '-tracefile='+str(out/'run.utrace')]
p = psutil.Popen(cmd, cwd=exe.parent, creationflags=subprocess.CREATE_NO_WINDOW)
peak, start = 0, time.time()
while p.poll() is None and time.time()-start < ((80 if NIGHT else 45) if '--trace' in sys.argv else 900 if NIGHT else 300):
    if not DARK:
        h = heat(); peak = max(peak, h)
        if h >= 83: p.kill(); sys.exit(f'stopped at {h} C')
        if h >= 76:
            p.suspend()
            while heat() >= 70: time.sleep(1)
            p.resume()
    time.sleep(1)
if p.poll() is None: p.kill(); print('ran out of time')
log = (out/'session.log').read_text(errors='replace')
for line in re.findall(r'(?:LAKE|NIGHT|HEAR|TOWN t|TOWN day|TOWN c)[^\n]*|Fatal error.*|Error: .*', log)[:400 if NIGHT else 60]: print(line)
print('exit', p.returncode, 'seconds', int(time.time()-start), 'peak', peak, 'C', out)
if p.returncode or re.search(r'Fatal error|NIGHT stuck|LAKE stuck|Assertion failed',log,re.I):
    sys.exit(1)
if NIGHT and not re.search(r'(?:NIGHT|TOWN[^\n]*) finished|NIGHT goes on from|TOWN waited until',log):
    sys.exit('trial ended without its completion signal')
if '--open=talk' in sys.argv and '-LakeDay=7' in sys.argv:
    if 'TOWN talk finished' not in log or 'LogTemp: Error:' in log:
        sys.exit('Sabbath conversation or reading failed')
if '--play=halfway' in sys.argv:
    import json
    target = next((a.partition('=')[2] for a in sys.argv if a.startswith('-LakeSave=')), None)
    if target and '--dark' in sys.argv:
        save = json.loads((out/'Saved/SaveGames/witness.json').read_text(encoding='utf-8-sig'))
        if save['remembers']['ht_pulled_out'] != target:
            sys.exit('Incorrect rescue credit in checkpoint')
        if target == 'none' and not any('His father reached Avi' in s for s in save['journal']):
            sys.exit('Missing account of missed rescue')
        print('PASS rescue credit',target)
