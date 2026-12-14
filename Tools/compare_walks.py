"""Synchronize two Unreal viewport recordings by input frame."""
from pathlib import Path
import subprocess,sys
root=Path(__file__).resolve().parents[1]/'Captures'
old,new=(root/key for key in sys.argv[1:3])
first=14
video=new/'Before-and-after.mp4'
for folder in [old,new]:
    assert folder.parent==root and all((folder/f'view{i:04d}.png').is_file() for i in range(first,240))
args=['ffmpeg','-v','error','-n']
for folder in [old,new]:
    args+=['-threads','2','-framerate','24','-start_number',str(first),'-i',str(folder/'view%04d.png')]
filters='[0:v]scale=960:540[left];[1:v]scale=960:540[right];[left][right]hstack=inputs=2'
if '--approach' in sys.argv:
    filters='[0:v][1:v]vstack=inputs=2,trim=end_frame=68,setpts=2*PTS,fps=24,tpad=stop_mode=clone:stop_duration=1'
if '--sky' in sys.argv:
    # Stop before the older route boards the boat. End on the same held pose.
    filters='[0:v][1:v]vstack=inputs=2,trim=end_frame=55,setpts=2*PTS,fps=24,tpad=stop_mode=clone:stop_duration=2'
args+=['-filter_complex',filters,'-an','-c:v','libx264','-threads','4','-crf','16','-preset','fast','-pix_fmt','yuv420p','-movflags','+faststart',str(video)]
subprocess.run(args,check=True)
subprocess.run(['ffmpeg','-v','error','-xerror','-hwaccel','none','-threads','3','-i',str(video),'-f','null','-'],check=True)
subprocess.run(['ffprobe','-v','error','-show_entries','stream=codec_name,width,height,nb_frames,duration',str(video)],check=True)
