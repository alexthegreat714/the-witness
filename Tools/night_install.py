"""Install the Night Catch actors while Unreal is closed. No rendering."""
import csv
import hashlib
import os
from pathlib import Path
import shutil
import subprocess
import sys

TOOLS = Path(__file__).resolve().parent
UNREAL = TOOLS.parent/'Unreal'
LEVEL = UNREAL/'Content/FirstCatch/Kinneret.umap'


def require_closed():
    # Do not write while an interactive editor or another commandlet may
    # have an unsaved copy in memory. A failed process query also stops us.
    listing = subprocess.check_output(
        [str(Path(os.environ['SystemRoot'])/'System32/tasklist.exe'), '/fo', 'csv', '/nh'],
        creationflags=subprocess.CREATE_NO_WINDOW, text=True, errors='replace')
    rows = [row for row in csv.reader(listing.splitlines()) if len(row)>=2 and row[1].isdigit()]
    if not rows:
        raise RuntimeError('Could not verify that Unreal is closed')
    active = [r[0]+' PID '+r[1] for r in rows if
              r[0].lower().startswith(('unrealeditor','witness.exe','witness-win64-'))]
    if active:
        raise SystemExit('Night Catch install deferred. Unreal is active. '+', '.join(active))


def main():
    require_closed()
    data = LEVEL.read_bytes()
    if not data:
        raise RuntimeError('Kinneret map is empty')
    digest = hashlib.sha256(data).hexdigest()[:16]
    backup = UNREAL/'Saved'/'NightBackups'/('Kinneret_'+digest+'.umap')
    backup.parent.mkdir(parents=True, exist_ok=True)
    if not backup.exists():
        shutil.copy2(LEVEL,backup)
    if data != backup.read_bytes() or data != LEVEL.read_bytes():
        raise RuntimeError('Backup mismatch or source map changed. No install performed.')
    print('Verified map backup',backup,flush=True)
    require_closed()
    subprocess.run([sys.executable,str(TOOLS/'run_shore.py'),'night_props.py'],
                   cwd=TOOLS.parent,check=True)
    if 'CHECK Night Catch installed in /Game/FirstCatch/Kinneret' not in (
            TOOLS/'night_props.log').read_text(errors='replace'):
        raise RuntimeError('Unreal did not report a completed Night Catch save')


if __name__ == '__main__':
    main()
