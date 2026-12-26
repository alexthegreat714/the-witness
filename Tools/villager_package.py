"""Cook a Development test package with the MetaHuman villager, apart from the release folders."""
import subprocess, sys, os
from capture_witness import UE, PROJECT
game = PROJECT.parent
engine = UE/'Engine'
runtime = next((engine/'Binaries/ThirdParty/DotNet').glob('10*/win-x64/dotnet.exe'))
os.environ.update(UE_SDKS_ROOT=str(game/'Intermediate/WitnessSDK'), DOTNET_ROOT=str(runtime.parent), DOTNET_ROOT_X64=str(runtime.parent),
                  PATH='C:/Windows/System32;C:/Windows;'+str(runtime.parent)+';'+os.environ['PATH'])
out = game/'Saved/Villager'
out.mkdir(exist_ok=True)
cmd = [str(engine/'Binaries/DotNet/AutomationTool/AutomationTool.exe'), '-ScriptsForProject='+str(PROJECT),
       'BuildCookRun', '-project='+str(PROJECT), '-platform=Win64', '-clientconfig=Development', '-NoP4', '-unattended',
       '-noCompileEditor', '-nocompile', '-build', '-cook', '-map=/Game/FirstCatch/Kinneret', '-stage', '-pak', '-SkipIoStore',
       '-stagingdirectory='+str(out), '-nodebuginfo', '-utf8output',
       '-UbtArgs=-NoUBA -NoUBALocal -MaxParallelActions=5 -NoXGE -NoFASTBuild',
       '-AdditionalCookerOptions=-nullrhi -nosound -corelimit=6 -NoZenAutoLaunch -DDC=(InstalledEnginePak,Local) -LocalDataCachePath='
       + str(game/'DerivedDataCache/Playback')+' -DDC-ForceMemoryCache']
if '--incremental' in sys.argv:
    cmd[-1] += ' -legacyiterative'
if '--skip-cook' in sys.argv:
    cmd[cmd.index('-cook')] = '-skipcook'
with (out/'package.log').open('w') as log:
    sys.exit(subprocess.run(cmd, cwd=engine/'Source', stdout=log, stderr=subprocess.STDOUT).returncode)
