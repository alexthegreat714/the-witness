"""Restore the local MakeHuman and MPFB source files using the pinned manifest."""
import hashlib
import json
from pathlib import Path
import shutil
import urllib.request
import zipfile

dest = Path(__file__).resolve().parents[1] / 'ArtSource/Faces'


def restore(name, spec):
    path = dest / name
    source = path if path.exists() else path.with_suffix('.part')
    if source != path:
        with urllib.request.urlopen(spec['source'], timeout=90) as response, source.open('wb') as out:
            shutil.copyfileobj(response, out)
    digest = hashlib.sha256()
    with source.open('rb') as file:
        for chunk in iter(lambda: file.read(1024 * 1024), b''):
            digest.update(chunk)
    if digest.hexdigest() != spec['sha256']:
        raise ValueError('Unexpected digest for ' + name)
    if source != path:
        source.replace(path)


def main():
    entries = json.loads((dest / 'sources.json').read_text())
    for name, spec in entries.items():
        restore(name, spec)
    assets = {
        'IrisColor.png': 'eyes/materials/brown_eye.png',
        'BrowColor.png': 'eyebrows/eyebrow001/eyebrow001.png',
        'Eyes.obj': 'eyes/high-poly/high-poly.obj',
        'high-poly.mhclo': 'eyes/high-poly/high-poly.mhclo',
        'eyebrow001.obj': 'eyebrows/eyebrow001/eyebrow001.obj',
        'eyebrow001.mhclo': 'eyebrows/eyebrow001/eyebrow001.mhclo',
    }
    skins = dict(Young='young_caucasian_male', Weathered='middleage_caucasian_male',
                 Elder='old_caucasian_male', Woman='young_caucasian_female',
                 Dark='middleage_african_male')
    with zipfile.ZipFile(dest / 'system.zip') as archive:
        for name, kind in skins.items():
            assets[name+'Color.png'] = next(k for k in archive.namelist()
                if k.startswith('skins/'+kind+'/') and k.endswith('.png') and 'diffuse' in k)
        for name, src in assets.items():
            data = archive.read(src)
            path = dest / name
            if not path.exists():
                path.write_bytes(data)
            elif path.read_bytes() != data:
                raise ValueError('Local asset differs from source: ' + name)
    print(len(entries), 'verified sources,', len(assets), 'verified extractions')


if __name__ == '__main__':
    main()
