from pathlib import Path
from urllib.request import urlopen
import json,hashlib
folder=Path(__file__).resolve().parents[2]/'ArtSource/RigLab/Movement'
folder.mkdir(exist_ok=True)
for name, metadata in json.loads((folder/'sources.json').read_text()).items():
    path=folder/name
    data=path.read_bytes() if path.exists() else urlopen(metadata['url'],timeout=10).read()
    if hashlib.sha256(data).hexdigest()!=metadata['sha256']:
        raise ValueError('Unexpected digest: '+name)
    if not path.exists():
        path.write_bytes(data)
    print('Verified',name)
