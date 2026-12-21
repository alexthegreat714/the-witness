"""Match gameplay captures by action frame. No frame interpolation or retiming."""
import json, os, re, sys, subprocess
from pathlib import Path
import portrait_reel as reel

HERE = reel.captures
FPS = 24
def verify_alignment(old,new,expected,size,previews=0):
    # Check that each late trace corresponds to the same exposure in the
    # baseline. Most of the face shape moves, so also check the scenery.
    import numpy as np
    docs=[(p/'session.log').read_text(errors='replace') for p in (old,new)]
    timed=[reel.shot_times(p,doc,size,paired=True,previews=previews) for p,doc in zip((old,new),docs)]
    assert timed[0]==timed[1] and len(timed[1])==expected
    report={}
    for p,doc in zip((old,new),docs):
        trace=re.findall(r'\[\s*(\d+)\]LogCore: Display: Tracing Screenshot "view(\d+)" taken with size: '+size,doc)
        for t,n in trace:
            i=int(n)
            if timed[1][i]==int(t):continue
            def frame(d,k):
                with reel.Image.open(d/f'view{k:04d}.png') as im:
                    im.verify()
                with reel.Image.open(d/f'view{k:04d}.png') as im:
                    return np.asarray(im.convert('L'),dtype=np.int16)
            x=frame(new,i)
            distances=[]
            radius=2 if i<previews else max(1,(int(t)-timed[1][i])%1000)
            for k in range(i-radius,i+radius+1):
                if not 0<=k<expected:distances.append(None);continue
                y=frame(old,k)
                diff=np.abs(x-y)
                edge=diff.shape[1]//6
                err=np.mean((diff[:,:edge],diff[:,-edge:]))
                distances.append([round(float(diff.mean()),4),round(float(err),4)])
                if k!=i:assert not np.array_equal(x,frame(new,k))
            center=distances[radius]
            for j,a in enumerate(distances):
                if j==radius or a is None:continue
                # For a batched log (two ticks) require a unique best match
                # for both the scenery and the entire image.
                wins=sum(c<other for c,other in zip(center,a))
                assert wins>=radius, (i,distances)
            report[p.name+'-'+n]=distances
    return report

def matched(old, new, expected, size,previews=0):
    for folder in (old,new):
        text=(folder/'session.log').read_text(errors='replace')
        assert not re.search('Error:|Fatal error|Failed to compile Material|Missing face',text,re.I)
        if folder == new:
            assert 'FACIAL background=38/38' in text
        if expected==727:
            assert (folder/'segments.json').read_text()==(new/'segments.json').read_text()
    report=verify_alignment(old,new,expected,size,previews)
    (new/'timing.json').write_text(json.dumps(report,indent=2))
    return old,new

def titles():
    # Look up the installed system font and use it only when encoding the captions.
    font=Path(os.environ.get('WINDIR','C:/Windows'))/'Fonts'/'segoeuib.ttf'
    assert font.exists()
    file=font.as_posix().replace(':',r'\:')
    def title(x, label, color):
        return f"drawtext=fontfile='{file}':text='{label}':x={x}-text_w/2:y=48-text_h/2:fontsize=34:fontcolor={color}"
    return ','.join(['pad=1600:900:0:100:color=0x101C1B', 'drawbox=x=799:y=0:w=2:h=900:color=0x101C1B:t=fill',
                     title(400,'Earlier build','0xCCD0C9'),title(1200,'Updated build','0xF2CE91'),'format=yuv420p'])

def export(market,port,old_market='20261214-134905',old_port='20261214-182724',stem='The-Witness-Faces'):
    before,now=matched(HERE/old_market,market,727,'1920 x 1080')
    pier,updated=matched(HERE/old_port,port,435,'1280 x 720',previews=3)
    info=json.loads((market/'verified.json').read_text())
    assert info['lines']==json.loads((before/'verified.json').read_text())['lines']
    info['sources']=[p.name for p in (before,now,pier,updated)]
    # 201..726 includes all the complete close-up conversations. Add a
    # last look at the passers-by in the village, harbor and sunlight.
    start=201
    frames=727-start
    lines={key:pos-start for key,pos in info['lines'].items() if pos>=start}
    ears=reel.market_ears(json.loads((market/'segments.json').read_text()))
    audio=reel.sound(frames,lines,ears[start:],start)+reel.sound(216,{},reel.closeup_ears())
    inputs=[]; filters=[]
    for i,folder in enumerate([before,now,pier,updated]):
        skip=start if i<2 else 3
        inputs+=['-threads','2','-framerate','24','-start_number',str(skip),'-i',str(folder/'view%04d.png')]
        scene=f'[{i}:v]'+('crop=800:800:560:0' if i<2 else
            "select='between(n,21,92)+between(n,207,278)+between(n,328,399)',crop=584:584:348:80,scale=800:800:flags=lanczos")
        filters.append(scene+f',setsar=1,setpts=N/(24*TB)[v{i}]')
    filters.extend(['[v0][v1]hstack=shortest=1[m]','[v2][v3]hstack=shortest=1[p]',
                    '[m][p]concat=n=2:v=1:a=0,'+titles()+'[v]'])
    out=market/'paired.tmp.mp4'
    subprocess.run(['ffmpeg','-hide_banner','-loglevel','error','-y','-nostdin',*inputs,
        '-f','f32le','-ar',str(reel.rate),'-ac','2','-i','pipe:0','-filter_complex_threads','3',
        '-filter_complex',';'.join(filters),'-map','[v]','-map','4:a',
        '-r','24','-c:v','libx264','-crf','16','-preset','fast','-threads','5','-movflags','+faststart',
        '-metadata','title=The Witness | Faces of Capernaum | Before and after','-c:a','aac','-b:a','160k',str(out)],
        input=audio,check=True)
    streams=json.loads(subprocess.check_output(['ffprobe','-v','error','-count_frames','-show_streams','-of','json',str(out)]))['streams']
    v,a=streams
    assert v['codec_name']=='h264' and int(v['nb_read_frames'])==frames+216 and v['avg_frame_rate']=='24/1'
    assert (v['width'],v['height'])==(1600,900) and a['codec_name']=='aac' and abs(float(a['duration'])-(frames+216)/FPS)<.035
    (market/'comparison.json').write_text(json.dumps(dict(lines=lines,streams=streams,sources=info['sources']),indent=2))
    name=HERE/(stem+'-Comparison.mp4')
    out.replace(name)
    print(name,frames+216,'frames',a['duration'],'seconds',name.stat().st_size,'bytes')
if __name__=='__main__':export(HERE/sys.argv[1],HERE/sys.argv[2],*sys.argv[3:])
