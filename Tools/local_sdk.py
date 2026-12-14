"""Extract official NuGet Windows SDK payloads inside the ignored Intermediate folder."""
from pathlib import Path
import subprocess,concurrent.futures,zipfile,shutil
d=Path(__file__).resolve().parents[1]/'Unreal/Intermediate/WitnessSDK'
d.mkdir(parents=True,exist_ok=True)
def download(suffix):
    package='microsoft.windows.sdk.cpp'+suffix
    path=d/(package+'.nupkg')
    url='https://api.nuget.org/v3-flatcontainer/'+package+'/10.0.22621.3233/'+package+'.10.0.22621.3233.nupkg'
    if not zipfile.is_zipfile(path):
        subprocess.run(['C:/Windows/System32/curl.exe','--fail','--retry','2','--max-time','165','-sS','-L',url,'-o',str(path)],check=True)
    with zipfile.ZipFile(path) as z:
        print(path.name,len(z.namelist()),path.stat().st_size,[x for x in z.namelist() if x.lower().endswith(('/windows.h','/kernel32.lib','/rc.exe','/stdio.h','/ucrt.lib'))],flush=True)
        for key in z.namelist():
            if key.endswith('/') or not key.lower().startswith(('c/include/','c/bin/','c/lib/','c/references/','c/unionmetadata/','c/um/','c/ucrt/')):continue
            if any('/'+x+'/' in key.lower() for x in ['arm64','x86','arm']):continue
            target=d/'HostWin64/Win64/Windows Kits/10'/('Lib/10.0.22621.0' if suffix else '')/key[2:]
            if target.is_file() and target.stat().st_size==z.getinfo(key).file_size:continue
            assert d in target.resolve().parents
            target.parent.mkdir(exist_ok=True,parents=True)
            with z.open(key) as inp, target.open('wb') as f:shutil.copyfileobj(inp,f)
with concurrent.futures.ThreadPoolExecutor(2) as pool:list(pool.map(download,['','.x64']))
for part in ('VS2022','Windows Kits/NETFXSDK'):
    link=d/'HostWin64/Win64'/part
    source=Path('D:/Games/OffshoreSim/out/Toolchain/HostWin64/Win64')/part
    if source.exists() and not link.exists():
        import _winapi
        _winapi.CreateJunction(str(source),str(link))
