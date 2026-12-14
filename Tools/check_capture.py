import psutil, ctypes as ct, time, shutil, importlib.util as util, pathlib, subprocess
from ctypes import wintypes
class LastInput(ct.Structure):
    _fields_=[('cbSize',wintypes.UINT),('dwTime',wintypes.DWORD)]
state=LastInput()
state.cbSize=ct.sizeof(state)
if ct.windll.user32.GetLastInputInfo(ct.byref(state)):
    print('seconds since input',((ct.windll.kernel32.GetTickCount()-state.dwTime)&0xffffffff)//1000)
print('Free GB RAM',round(psutil.virtual_memory().available/2**30,1),'of',round(psutil.virtual_memory().total/2**30,1))
print('CPU%',psutil.cpu_percent(interval=2))
print('UE active',[(p.pid,p.info['name']) for p in psutil.process_iter(['name']) if 'UnrealEditor' in str(p.info['name'])])
print('ffmpeg',shutil.which('ffmpeg'),[k for k in ['imageio_ffmpeg','cv2','PIL','numpy'] if util.find_spec(k)])
ue=pathlib.Path('D:/Games/Epic Games/UE_5.9/Engine')
print('source', (ue/'Source/Runtime/Engine/Private/GameViewportClient.cpp').is_file())
print('ue', (ue/'Binaries/Win64/UnrealEditor.exe').is_file())
print('project',[(p.name,p.stat().st_size) for p in (pathlib.Path(__file__).resolve().parents[1]/'Unreal/Content').glob('*.umap')],flush=True)
try:
 print(subprocess.check_output([r'C:\Windows\System32\nvidia-smi.exe','--query-gpu=name,utilization.gpu,memory.free,memory.total,temperature.gpu','--format=csv'],timeout=10).decode())
except Exception as e: print(str(e))
