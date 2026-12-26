"""Check staged content and compare every staged file with its copy inside the ZIP."""
from pathlib import Path
import subprocess
import zipfile
from capture_witness import UE,PROJECT

work=PROJECT.parent/'Saved/SkyPlay'
stage=work/'Standalone/Windows'
pak=stage/'Witness/Content/Paks/Witness-Windows.pak'
paktool=UE/'Engine/Binaries/Win64/UnrealPak.exe'
assert pak.stat().st_size>1_000_000
listing=subprocess.check_output([str(paktool),str(pak),'-List'],stderr=subprocess.STDOUT,
                                creationflags=subprocess.CREATE_NO_WINDOW,timeout=90).decode('utf8','replace')
needed=['Engine/Content/BasicShapes/Cube.uasset','Witness/Content/Lettering/Kalam-Regular.ttf',
        'Witness/Content/Lettering/Kalam-OFL.txt','Witness/Content/FirstCatch/Kinneret.umap',
        'Witness/Content/FirstPerson/Blueprints/BP_FirstPersonGameMode.uasset',
        'Witness/Content/Galilee/Surfaces/M_Botanical.uasset',
        'Witness/Content/FirstCatch/Market/Surfaces/M_Bronze.uasset']
needed += [f'Witness/Content/FirstCatch/Finish/Near/Surfaces/M_{name}.uasset'
           for name in ('Limewash','Masonry','Canvas','Timber')]
needed += [f'Witness/Content/FirstCatch/Banks/Voice/Street/Street{i:02d}_{n}.uasset'
           for i in range(15) for n in range(5)]
needed += [f'Witness/Content/FirstCatch/Finish/People/Meshes/SM_Person{i}_Retouched_Cloth.uasset'
           for i in range(7)]
needed += [f'Witness/Content/FirstCatch/Meshes/SM_Person{i}_Residents_Skin.uasset'
           for i in range(7)]
needed += [f'Witness/Content/FirstCatch/Meshes/SM_Person{i}_Hands_{skin}.uasset'
           for i,skin in enumerate(('Weathered','Young','Woman','Dark','Elder','Weathered','Young'))]
needed += [f'Witness/Content/FirstCatch/Meshes/SM_Person{i}_Face_Iris.uasset' for i in range(7)]
needed += [f'Witness/Content/FirstCatch/Banks/Performance/Meshes/SM_Market{i}_Iris_Portrait.uasset' for i in range(5)]
needed += [f'Witness/Content/FirstCatch/Banks/Performance/Meshes/SM_Resident{i}_{skin}_B.uasset'
           for i,skin in enumerate(('Weathered','Young','Woman','Dark','Elder','Weathered','Young'))]
needed += [f'Witness/Content/FirstCatch/Meshes/SM_Parcel_{name}.uasset'
           for name in ('Hands_Young','Retouched_Cloth')]
needed += [f'Witness/Content/FirstCatch/Market/Meshes/SM_RiderGrip{side}.uasset'
           for side in 'LR']
needed.append('Witness/Content/FirstCatch/Verge/Surfaces/M_VergeSoil.uasset')
needed += [f'Witness/Content/FirstCatch/MarketRoad/Maps/Lane{key}.uasset'
           for key in ('Color','Normal','Rough')]
level=(PROJECT.parent/'Content/FirstCatch/Kinneret.umap').read_bytes()
scatter=[p.name for p in (PROJECT.parent/'Content/FirstCatch/MarketRoad/Meshes').glob('SM_Wayside_*.uasset')
         if p.stem.encode() in level]
assert len(scatter)==1, scatter
needed.append('Witness/Content/FirstCatch/MarketRoad/Meshes/'+scatter[0])
needed.append('Witness/Content/FirstCatch/MarketRoad/Maps/ApronRough.uasset')
for patch in ('Stalls','Meadow','Courtyard','Landing'):
    assets=[p for p in (PROJECT.parent/'Content/FirstCatch/MarketFlora/Meshes').glob('SM_'+patch+'_*.uasset')
            if p.stem.encode() in level]
    assert len(assets)==1, assets
    needed.append('Witness/Content/FirstCatch/MarketFlora/Meshes/'+assets[0].name)
assert '/Developers/Witness/MarketCast/' not in listing
missing=[x for x in needed if x not in listing]
assert not missing, (missing[:4],listing[:250])
print('PASS map, market road, font, Temple, player, 12 iris pairs, 28 resident meshes, 2 parcel meshes and all 75 street voice files.',flush=True)
archive=work/'The-Witness-Win64-candidate.zip'
with zipfile.ZipFile(archive) as z:
    expected={'The Witness/'+p.relative_to(stage).as_posix():p for p in stage.rglob('*')
              if p.is_file() and not p.name.startswith('Manifest_')}
    assert set(z.namelist())==set(expected)|{'The Witness/Start here.txt'}
    assert len(z.namelist())==len(expected)+1
    for name,src in expected.items():
        assert not set(x.lower() for x in Path(name).parts).intersection(
            ('saved','intermediate','approval.json','.env','source','logs'))
        with z.open(name) as packed,src.open('rb') as raw:
            while True:
                chunk=raw.read(1024*1024)
                assert packed.read(1024*1024)==chunk, name
                if not chunk:break
    notes=z.read('The Witness/Start here.txt')
    assert b'Jerusalem' in notes and b'Intelligence' in notes
    print('PASS complete ZIP comparison, CRCs, input guide and player isolation.',archive.stat().st_size)
