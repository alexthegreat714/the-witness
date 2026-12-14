from pathlib import Path
import subprocess,sys,os,shutil
here=Path(__file__).resolve().parent
project=here.parent/'Unreal'
ue=Path(os.environ.get('UE_WITNESS',r'D:\Games\Epic Games\UE_5.9'))
tpl=ue/'Templates/TP_FirstPersonBP'
config=project/'Config'
if (project/'Content/CapernaumShore.umap').exists():
    sys.exit('Preserving the map already on disk.')
shutil.copyfile(tpl/'Config/DefaultInput.ini',config/'DefaultInput.ini')
ini=(tpl/'Config/DefaultEngine.ini').read_text(encoding='utf-8-sig').replace('/Game/FirstPerson/Lvl_FirstPerson.Lvl_FirstPerson','/Game/Capernaum.Capernaum')
ini=ini.replace('/Game/Capernaum.Capernaum','/Game/CapernaumShore.CapernaumShore')
for name in ['Characters','Input']:
    shutil.copytree(ue/'Templates/TemplateResources/High'/name/'Content',project/'Content'/name,dirs_exist_ok=True)
for name in ['Anims','Blueprints']:
    shutil.copytree(tpl/'Content/FirstPerson'/name,project/'Content/FirstPerson'/name,dirs_exist_ok=True)
(config/'DefaultEngine.ini').write_text(ini)
command=[str(ue/'Engine/Binaries/Win64/UnrealEditor-Cmd.exe'),str(project/'Witness.uproject'),'-run=pythonscript','-script='+str(here/'build_level.py'),'-nullrhi','-nosound','-unattended','-nop4','-stdout','-NoSplash','-NoShaderCompile']
with (here/'build.log').open('w') as log:
    code=subprocess.call(command,stdout=log,stderr=subprocess.STDOUT,cwd=project)
log=(project/'Saved/Logs/Witness.log').read_text(errors='replace')
for line in log.splitlines():
    if 'Error:' in line or 'WITNESS_MAP' in line or 'Traceback' in line:print(line[:400])
if code or 'WITNESS_MAP_OK' not in log:sys.exit(code or 1)
