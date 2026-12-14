"""Restore the pinned MPFB v2 game armature and mesh weights."""
from pathlib import Path
import json
import hashlib
from urllib.request import urlopen

ROOT = Path(__file__).resolve().parents[2] / 'ArtSource' / 'RigLab'
for name, spec in json.loads((ROOT / 'sources.json').read_text()).items():
    path = ROOT / name
    data = path.read_bytes() if path.exists() else urlopen(spec['url'], timeout=25).read()
    if spec['sha256'] != hashlib.sha256(data).hexdigest():
        raise ValueError('Unexpected digest for '+name)
    if not path.exists():
        path.write_bytes(data)
    print('Verified', name)
