"""Create a portrait comparison for phones from verified, matched market frames."""
import json,os,subprocess,sys
from pathlib import Path
import portrait_reel as r

def mobile(before,after,stem):
    info=json.loads((after/'verified.json').read_text())
    assert info['lines']==json.loads((before/'verified.json').read_text())['lines']
    assert (after/'timing.json').exists()
    font=(Path(os.environ['WINDIR'])/'Fonts'/'segoeuib.ttf').as_posix().replace(':',r'\:')
    def band(idx,label,color):
        title=f"drawtext=fontfile='{font}':text='{label}':x=30:y=36-text_h/2:fontsize=31:fontcolor={color}"
        return f'[{idx}:v]crop=720:564:600:112,setsar=1,pad=720:640:0:76:color=0x101C1B,'+title
    names=[('Widow',0),('Salter',105),('Cook',275),('Clerk',354),('The ledger',421)]
    top=band(0,'Earlier build','0xD8DBD5')
    for (name,t),end in zip(names,[105,275,354,421,526]):
        top+=f",drawtext=fontfile='{font}':text='{name}':x=w-text_w-30:y=36-text_h/2:fontsize=27:fontcolor=0xEFE6D6:enable='between(n,{t},{end-1})'"
    bottom=band(1,'Updated build','0xF2CE91')
    bottom+=f",drawtext=fontfile='{font}':text='THE WITNESS':x=w-text_w-30:y=36-text_h/2:fontsize=21:fontcolor=0xE5D4B8"
    chain=top+'[top];'+bottom+'[bottom];[top][bottom]vstack=shortest=1,format=yuv420p[video]'
    out=after/'mobile.tmp.mp4'
    cmd=['ffmpeg','-v','error','-nostdin','-y']
    for p in (before,after):
        cmd+=['-threads','2','-framerate','24','-start_number','201','-i',str(p/'view%04d.png')]
    lines={k:n-201 for k,n in info['lines'].items() if n>=201}
    cmd+=['-f','f32le','-ar',str(r.rate),'-ac','2','-i','pipe:0','-filter_complex_threads','2','-filter_complex',chain,
          '-map','[video]','-map','2:a','-c:v','libx264','-crf','16','-preset','fast','-threads','4','-movflags','+faststart',
          '-c:a','aac','-b:a','160k','-metadata','title=The Witness | Market close-ups',str(out)]
    ears=r.market_ears(json.loads((after/'segments.json').read_text()))
    subprocess.run(cmd,input=r.sound(526,lines,ears[201:],201),check=True)
    v,a=json.loads(subprocess.check_output(['ffprobe','-v','error','-count_frames','-show_streams','-of','json',str(out)]))['streams']
    assert int(v['nb_read_frames'])==526 and (v['width'],v['height'])==(720,1280)
    assert v['avg_frame_rate']=='24/1' and abs(float(a['duration'])-526/24)<.035
    name=r.captures/(stem+'-Phone.mp4')
    out.replace(name)
    print(name,526,'frames',a['duration'],name.stat().st_size)
if __name__=='__main__':mobile(r.captures/sys.argv[1],r.captures/sys.argv[2],sys.argv[3])
