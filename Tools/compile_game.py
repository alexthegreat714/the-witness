"""Rebuild the native Unreal module using UBT. No changes to machine settings."""
from pathlib import Path
import os,subprocess,sys
root=Path(__file__).resolve().parents[1]
engine=Path(os.environ.get('UE_WITNESS','D:/Games/Epic Games/UE_5.9'))/'Engine'
sdk=Path(os.environ.get('UE_SDKS_ROOT',root/'Unreal/Intermediate/WitnessSDK'))
os.environ['PATH']='C:/Windows/System32;C:/Windows;'+os.environ['PATH']
if (root/'Unreal/Intermediate/WitnessSDK/HostWin64/Win64/VS2022').exists():
    sdk=root/'Unreal/Intermediate/WitnessSDK'
if (sdk/'HostWin64/Win64/VS2022').exists():
    os.environ.setdefault('UE_SDKS_ROOT',str(sdk))
target='Witness' if '--game' in sys.argv else 'WitnessEditor'
ubt=engine/'Binaries/DotNET/UnrealBuildTool/UnrealBuildTool.exe'
runtime=next((engine/'Binaries/ThirdParty/DotNet').glob('10*/win-x64/dotnet.exe'),None)
if runtime:
    os.environ['DOTNET_ROOT']=str(runtime.parent)
    os.environ['DOTNET_ROOT_X64']=str(runtime.parent)
command=[str(ubt),target,'Win64','Development','-Project='+str(root/'Unreal/Witness.uproject'),'-WaitMutex','-NoHotReloadFromIDE','-NoUBA','-MaxParallelActions=5','-NoUBALocal','-NoXGE','-NoFASTBuild']
command+=['-Verbose']
with (root/'Tools/compile.log').open('w') as out:
    result=subprocess.run(command,env=os.environ,cwd=engine/'Source',stdout=out,stderr=subprocess.STDOUT)
print((root/'Tools/compile.log').read_text(errors='replace')[-2600:])
sys.exit(result.returncode)
