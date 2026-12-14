from pathlib import Path
import sys,subprocess
root=Path(__file__).resolve().parents[1]
script=Path(__file__).parent.resolve()/sys.argv[1]
log=script.with_suffix('.log')
args=['D:/Games/Epic Games/UE_5.9/Engine/Binaries/Win64/UnrealEditor-Cmd.exe',str(root/'Unreal/Witness.uproject'),'-run=pythonscript','-script='+str(script),'-EnablePlugins=GeometryScripting','-nullrhi','-nosound','-unattended','-nop4','-stdout','-NoSplash','-NoShaderCompile','-NoTrace','-abslog='+str(log),'-forcelogflush']
cache=root/'Unreal/DerivedDataCache/Playback'
cache.mkdir(exist_ok=True,parents=True)
args+=['-DDC=(InstalledEnginePak,Local)','-LocalDataCachePath='+cache.as_posix(),'-DDC-ForceMemoryCache','-NoZenAutoLaunch','-Multiprocess']
with open(script.with_suffix('.stdout'),'w') as f:
    code=subprocess.call(args,cwd=root/'Unreal',stdout=f,stderr=subprocess.STDOUT,
                         stdin=subprocess.DEVNULL,creationflags=getattr(subprocess,'CREATE_NO_WINDOW',0))
for line in log.read_text(errors='replace').splitlines():
 if any(k in line for k in ['CHECK ','Error:','GALILEE','Traceback','script executed']): print(line[:1600].encode('ascii','replace').decode())
sys.exit(code)
