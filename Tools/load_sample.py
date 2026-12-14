import psutil,time,subprocess
for i in range(3):
 before={p.pid:p for p in psutil.process_iter()}
 for p in before.values():
    try:p.cpu_percent()
    except psutil.Error: pass
 print('CPU',psutil.cpu_percent(interval=6),'free GB',round(psutil.virtual_memory().available/2**30,1))
 top=[]
 for p in before.values():
    try:
        if p.pid:top.append((round(p.cpu_percent()/psutil.cpu_count(),1),p.name()))
    except psutil.Error:pass
 print('CPU jobs',sorted(top,reverse=True)[:6],flush=True)
 try:print(subprocess.check_output([r'C:\Windows\System32\nvidia-smi.exe','--query-gpu=utilization.gpu,memory.free,temperature.gpu','--format=csv,noheader'],timeout=7).decode().strip(),flush=True)
 except Exception:print('GPU unknown',flush=True)
