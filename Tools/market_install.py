"""Guarded, headless installation for the market props in The Booth."""
import hashlib
import subprocess
import sys
from night_install import TOOLS, UNREAL, LEVEL, require_closed


def main():
    require_closed()
    source = LEVEL.read_bytes()
    if not source:
        raise RuntimeError('Kinneret map is empty')
    digest = hashlib.sha256(source).hexdigest()[:16]
    backup = UNREAL/'Saved'/'MarketBackups'/('Kinneret_'+digest+'.umap')
    backup.parent.mkdir(parents=True, exist_ok=True)
    if not backup.exists():
        with backup.open('xb') as f:
            f.write(source)
    if backup.read_bytes() != source or LEVEL.read_bytes() != source:
        raise RuntimeError('Could not verify the map backup or the source changed')
    print('Verified map backup', backup, flush=True)
    require_closed()
    log = TOOLS/'market_props.log'
    stamp = log.stat().st_mtime_ns if log.exists() else 0
    subprocess.run([sys.executable,str(TOOLS/'run_shore.py'),'market_props.py'],
                   cwd=TOOLS.parent,check=True)
    if (not log.exists() or stamp==log.stat().st_mtime_ns or
            'CHECK The Booth installed in /Game/FirstCatch/Kinneret' not in
            log.read_text(errors='replace')):
        raise RuntimeError('Unreal did not report a completed market save')


if __name__ == '__main__':
    main()
