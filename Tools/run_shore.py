from pathlib import Path
import sys,subprocess
root=Path(__file__).resolve().parents[1]
script=Path(__file__).parent.resolve()/sys.argv[1]
log=script.with_suffix('.log')
if script.name=='market_assembly.py':
    private=root/'Unreal/Saved/MarketCast'
    private.mkdir(exist_ok=True,parents=True)
    log=private/'market_assembly.log'
args=['D:/Games/Epic Games/UE_5.9/Engine/Binaries/Win64/UnrealEditor-Cmd.exe',str(root/'Unreal/Witness.uproject'),'-run=pythonscript','-script='+str(script),'-EnablePlugins=GeometryScripting','-nullrhi','-nosound','-unattended','-nop4','-stdout','-NoSplash','-NoShaderCompile','-NoTrace','-abslog='+str(log),'-forcelogflush']
if script.name.startswith('villager_'):
    args.extend('-WitnessRole='+a[7:] for a in sys.argv if a.startswith('--role='))
    args.extend('-VillagerPart='+a[7:] for a in sys.argv if a.startswith('--part='))
    args[4]='-EnablePlugins=GeometryScripting,MetaHumanCharacter,PythonScriptPlugin'
if script.name in ('market_metahumans.py','market_assembly.py','market_studio.py'):
    args[4]='-EnablePlugins=GeometryScripting,MetaHumanCharacter,PythonScriptPlugin'
    if script.name=='market_metahumans.py':
        args.append('-WitnessCreateMarketCast' if '--create' in sys.argv else '-WitnessCheckMarketCast')
    if '--grooms' in sys.argv:args.append('-WitnessGrooms')
    if script.name in ('market_assembly.py','market_studio.py'):
        if '--stage' in sys.argv and script.name=='market_assembly.py':args.append('-WitnessStageMarketCast')
        if '--epic' in sys.argv and script.name=='market_assembly.py':args.append('-WitnessEpicMarketRig')
        if '--all' in sys.argv:args.append('-WitnessAllMarketCast')
        args.extend('-WitnessRole='+a[7:] for a in sys.argv if a.startswith('--role='))
        if '--build' in sys.argv or script.name=='market_studio.py':
            import os
            sys.path.insert(0,str(root.parents[1]))
            from common.argus_provenance import current
            from common.forge_resources import forge_gpu_block
            if not os.environ.get('ARGUS_3090_URL') or not current(): raise RuntimeError('Use the GPU gateway for assembly')
            blocked=forge_gpu_block('desktop')
            if blocked:raise SystemExit(blocked)
            args.remove('-nullrhi')
            args.remove('-NoShaderCompile')
            args.extend(['-WitnessBuildMarketCast','-RenderOffscreen','-AllowCommandletRendering','-corelimit=6','-NoLoadingScreen'])
            args[2:2]=['/Engine/Maps/Entry']
            # Creator bakes its textures only in a full editor, never in a commandlet.
            if script.name=='market_studio.py' or '--build' in sys.argv:
                studio=root/'Unreal/Saved/MarketGaze/StudioUser'
                studio.mkdir(parents=True,exist_ok=True)
                args[3:5]=['-ExecutePythonScript='+str(script),'-UserDir='+studio.as_posix(),
                           '-NoRestoreOpenAssetTabs','-NoLoadStartupPackages','-NoSound','-NoSourceControl',
                           '-NoSaveConfig','-NoAutoSave','-NoLiveCoding','-NoAssetRegistryCache','-NoCompile']
cache=root/'Unreal/DerivedDataCache/Playback'
cache.mkdir(exist_ok=True,parents=True)
args+=['-DDC=(InstalledEnginePak,Local)','-LocalDataCachePath='+cache.as_posix(),'-DDC-ForceMemoryCache','-NoZenAutoLaunch','-Multiprocess']
with open(log.with_suffix('.stdout'),'w') as f:
    code=subprocess.call(args,cwd=root/'Unreal',stdout=f,stderr=subprocess.STDOUT,
                         stdin=subprocess.DEVNULL,creationflags=getattr(subprocess,'CREATE_NO_WINDOW',0))
log_text=log.read_text(errors='replace')
if script.name=='market_studio.py' and ('CHECK Creator portraits complete' not in log_text or 'LogPython: Error:' in log_text):
    code=code or 1
for line in log_text.splitlines():
 if script.name=='market_assembly.py' and not any(tag in line for tag in ('LogPython:','LogPythonScriptCommandlet:','LogMetaHumanCharacterEditor:')): continue
 if any(k in line for k in ['CHECK ','Error:','GALILEE','Traceback','script executed']): print(line[:1600].encode('ascii','replace').decode())
sys.exit(code)
