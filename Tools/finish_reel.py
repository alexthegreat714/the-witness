"""Encode a Kinneret route with a stereo audition of the level's mono sources.
Offscreen UE runs use -nosound. This uses the route's start, end and turn timing,
rather than recording the desktop. No frame grading or interpolation is applied.
"""
from pathlib import Path
from scipy.io import wavfile
import numpy as np,sys,subprocess,re
from landing_audio import sources,root,rate
def listener(d,count,t):
    frames=24*t
    if count==384:
        # Integrate the grove walk's eased camera pans and the two short steps.
        x=np.full(len(t),-250.,dtype='f')
        y=np.zeros_like(x)
        yaw=np.zeros_like(x)
        for start,end,angle in [(49,105,-72),(147,263,142),(268,326,-70),(334,371,24)]:
            yaw+=np.deg2rad(angle)*np.sin(.5*np.pi*np.clip((frames-start-1)/(end-start),0,1))**2
        speed=24.*22.6/rate
        for start,end in [(14,52),(292,327)]:
            go=speed*((frames>=start+2)&(frames<end+2))
            x+=np.cumsum(np.cos(yaw)*go)
            y+=np.cumsum(np.sin(yaw)*go)
        return x,y,yaw
    if count==288:
        x=-250.+np.clip((frames-3.75)/63.,0,1)*1837.
        yaw=-.302*np.sin(.5*np.pi*np.clip((frames-173)/46,0,1))**2
        yaw+=.302*np.sin(.5*np.pi*np.clip((frames-226)/46,0,1))**2
        return x,0.,yaw
    assert count==654
    # Interpolate between UE pawn measurements on each stretch of the errand.
    log=(d/'session.log').read_text(errors='replace')
    poses=re.findall(r'WITNESS input stage=(\d+) position=([-.\d]+),([-.\d]+) yaw=([-.\d]+)',log)
    assert len(poses)==10 and [int(p[0]) for p in poses]==[0,1,1,1,1,2,3,4,5,5]
    a,b,c,e,f=np.asarray(poses,dtype='f')[[0,1,5,6,7],1:]
    xy=[np.interp(frames,[6,35,121,156,353,399,473,494],
                  [-250. if i==0 else 0.,a[i],a[i],b[i],c[i],e[i],e[i],f[i]]) for i in (0,1)]
    # Interpolate along the intended turn across the 0/360 degree boundary.
    yaw=np.interp(frames,[34,58,97,121,155,171,261,303,331,352,398,420,451,473,495,511],
                  [0,a[2]-360,a[2]-360,0,0,b[2],b[2],c[2]-360,c[2]-360,-4,-4,e[2],e[2],-4,-4,f[2]-360])
    return *xy,np.deg2rad(yaw)
def mix(d):
    count=int((d/'frames.txt').read_text())
    t=np.arange(rate*count//24,dtype=np.float32)/rate
    x,ypos,yaw=listener(d,count,t)
    stereo=np.zeros((len(t),2),dtype='f')
    for k,(a,b,c,radius,falloff,volume) in sources.items():
        sr,w=wavfile.read(root/('Cove'+k+'.wav'))
        assert sr==rate
        y=np.take(w,np.arange(len(t))+round(rate*365/24),mode='wrap')/32768.
        d3=np.sqrt((x-a)**2+(b-ypos)**2+(c-168.)**2)
        pan=.83*((b-ypos)*np.cos(yaw)-(a-x)*np.sin(yaw))/d3
        y*=volume*np.clip(1-(d3-radius)/falloff,0.,1.)
        stereo[:,0]+=y*np.sqrt(.5-.5*pan)
        stereo[:,1]+=y*np.sqrt(.5+.5*pan)
    stereo*=np.minimum(1.,np.minimum(t,count/24.-t)*5.)[:,None]
    stereo*=min(1.12,.88/abs(stereo).max())
    wav=d/'Shoreline-stereo.wav'
    wavfile.write(wav,rate,np.int16(stereo*32767))
    print('Left and right RMS, peak',np.sqrt((stereo*stereo).mean(axis=0)),np.max(abs(stereo)))
    return wav
def run(command):
    subprocess.run(command,check=True,creationflags=getattr(subprocess,'CREATE_NO_WINDOW',0),stdin=subprocess.DEVNULL)
if __name__=='__main__':
    path=Path(sys.argv[1]).resolve()
    assert path.parent==Path(__file__).resolve().parents[1]/'Captures'
    count=int((path/'frames.txt').read_text())
    assert len(list(path.glob('view*.png')))==count
    assert all((path/f'view{i:04d}.png').is_file() for i in range(count))
    wav=mix(path)
    video=path/'Witness-gameplay.mp4'
    if not video.exists():
        run(['ffmpeg','-v','error','-n','-threads','3','-framerate','24','-i',str(path/'view%04d.png'),'-i',str(wav),'-ac','2','-ar','48000','-c:a','aac','-b:a','192k','-c:v','libx264','-threads','4','-crf','15','-preset','fast','-pix_fmt','yuv420p','-movflags','+faststart',str(video)])
    run(['ffprobe','-v','error','-show_entries','stream=codec_name,width,height,nb_frames,duration,channels',str(video)])
    if count==384:sys.exit(0) # This route has no matching earlier capture.
    baseline=sys.argv[sys.argv.index('--before')+1] if '--before' in sys.argv else ('20261213-161715' if count==288 else '20261213-145413')
    other=path.parent/baseline
    assert other!=path and len(list(other.glob('view*.png')))==count
    movie=path/'Before-and-after.mp4'
    if not movie.exists():
        cmd=['ffmpeg','-v','error','-n']
        for f in [other,path]:
            cmd+=['-threads','2','-framerate','24','-i',str(f/'view%04d.png')]
        run(cmd+['-i',str(wav),'-filter_complex','[0:v][1:v]vstack=inputs=2[comparison]','-map','[comparison]','-map','2:a','-c:a','aac','-b:a','192k','-ar','48000','-c:v','libx264','-threads','4','-crf','16','-preset','fast','-pix_fmt','yuv420p','-movflags','+faststart',str(movie)])
    run(['ffprobe','-v','error','-show_entries','stream=codec_name,width,height,nb_frames,duration,channels',str(movie)])
