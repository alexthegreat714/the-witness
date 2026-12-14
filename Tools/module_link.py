"""Local fallback for UE 5.9 UBA stalls, using the project's own UBT response files."""
from pathlib import Path
import os,subprocess,sys
project=Path(__file__).resolve().parents[1]/'Unreal'
engine=Path(os.environ.get('UE_WITNESS','D:/Games/Epic Games/UE_5.9'))/'Engine'
tools=project/'Intermediate/WitnessSDK/HostWin64/Win64'
msvc=next((tools/'VS2022').glob('*/bin/Hostx64/x64'))
kits=tools/'Windows Kits/10/bin/10.0.22621.0/x64'
os.environ['PATH']=os.pathsep.join([str(msvc),str(kits),'C:/Windows/System32','C:/Windows',os.environ['PATH']])
base=project/'Intermediate/Build/Win64/x64'
target=base/'WitnessEditor/Development'
mod=base/'UnrealEditor/Development/Witness'
out=project/'Binaries/Win64'
out.mkdir(exist_ok=True,parents=True)
def build(tool, response):
    print('Building',response.name,flush=True)
    subprocess.run([str(msvc/tool),'@'+str(response)],cwd=engine/'Source',check=True)
pch=next((target/'UnrealEd').glob('*Project*.h.obj.rsp'))
if not pch.with_suffix('').exists() or not pch.with_suffix('').with_suffix('.pch').is_file():
    build('cl.exe',pch)
if '--pch' in sys.argv:sys.exit(0)
for rsp in ([] if '--relink' in sys.argv else mod.glob('*.cpp.obj.rsp')):
    if rsp.name.startswith('PerModuleInline') and rsp.with_suffix('').exists():continue
    build('cl.exe',rsp)
args=(mod/'Default.rc2.res.rsp').read_text(encoding='utf-8-sig').replace('\n',' ')
if '--relink' not in sys.argv:
    subprocess.run('"'+str(kits/'rc.exe')+'" '+args,cwd=engine/'Source',check=True)
    build('lib.exe',mod/'UnrealEditor-Witness.lib.rsp')
build('link.exe',mod/'UnrealEditor-Witness.dll.rsp')
if '--relink' in sys.argv:sys.exit(0)
ubt=engine/'Binaries/DotNET/UnrealBuildTool/UnrealBuildTool.exe'
os.environ['DOTNET_ROOT_X64']=str(next((engine/'Binaries/ThirdParty/DotNet').glob('10*/win-x64/dotnet.exe')).parent)
os.environ['UE_SDKS_ROOT']=str(tools.parents[1])
subprocess.run([str(ubt),'-Mode=WriteMetadata','-Input='+str(target/'TargetMetadata.json'),'-Version=4'],cwd=engine/'Source',check=True)
