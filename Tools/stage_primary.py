"""Build native game code into the private Lake stage. Never target the original worktree."""
import sys, os, subprocess, shutil
from pathlib import Path
project=Path(__file__).resolve().parents[1]
stage=project/'Unreal/Saved/Lake/Windows/Witness'
exe=stage/'Binaries/Win64/Witness.exe'
pak=stage/'Content/Paks/Witness-Windows.pak'
if not pak.is_file() or pak.stat().st_size<100_000_000:
    sys.exit('Run lake_region_package.py first to cook the content.')
if '--stage-only' not in sys.argv:
    subprocess.run([sys.executable,'-B',str(project/'Tools/compile_game.py'),'--game'],check=True)
built=project/'Unreal/Binaries/Win64/Witness.exe'
if built.stat().st_size<100_000_000:
    sys.exit('Refusing incomplete native build')
shutil.copy2(built,exe.with_suffix('.tmp'))
os.replace(exe.with_suffix('.tmp'),exe)
print('Ready:',exe,exe.stat().st_size)
