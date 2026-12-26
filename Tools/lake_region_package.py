"""Cook a Development test package of the lake region map, apart from the release folders."""
import subprocess, sys, os
from capture_witness import UE, PROJECT
game = PROJECT.parent
engine = UE/'Engine'
runtime = next((engine/'Binaries/ThirdParty/DotNet').glob('10*/win-x64/dotnet.exe'))
sdk=game/'Intermediate/WitnessSDK'
if sdk.exists(): os.environ.setdefault('UE_SDKS_ROOT',str(sdk))
os.environ.update(DOTNET_ROOT=str(runtime.parent), DOTNET_ROOT_X64=str(runtime.parent),
                  PATH='C:/Windows/System32;C:/Windows;'+str(runtime.parent)+';'+os.environ['PATH'])
out = game/'Saved/Lake'
out.mkdir(exist_ok=True)
cmd = [str(engine/'Binaries/DotNet/AutomationTool/AutomationTool.exe'), '-ScriptsForProject='+str(PROJECT),
       'BuildCookRun', '-project='+str(PROJECT), '-platform=Win64', '-clientconfig=Development', '-NoP4', '-unattended',
       '-noCompileEditor', '-nocompile', '-build', '-cook', '-map=/Game/LakeRegion/LakeRegion+/Game/FirstCatch/Kinneret', '-stage', '-pak', '-SkipIoStore',
       '-stagingdirectory='+str(out), '-nodebuginfo', '-utf8output',
       '-UbtArgs=-NoUBA -NoUBALocal -MaxParallelActions=5 -NoXGE -NoFASTBuild',
       '-AdditionalCookerOptions=-nullrhi -nosound -corelimit=6 -NoZenAutoLaunch -DDC=(InstalledEnginePak,Local) -LocalDataCachePath='
       + str(game/'DerivedDataCache/Playback')+' -DDC-ForceMemoryCache'
       # what the missions load by name
       + ''.join(f' -cookdir={game}/Content/{d}' for d in ('Story', 'Sound', 'LakeRegion/Capernaum', 'LakeRegion/People'))]
if '--incremental' in sys.argv:
    cmd[-1] += ' -legacyiterative'
if '--skip-cook' in sys.argv:
    cmd[cmd.index('-cook')] = '-skipcook'
with (out/'package.log').open('w') as log:
    sys.exit(subprocess.run(cmd, cwd=engine/'Source', stdout=log, stderr=subprocess.STDOUT).returncode)
