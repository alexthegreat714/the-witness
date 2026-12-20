"""Build a portable annotated review from the two verified gameplay captures."""
from pathlib import Path
import base64,json,sys
import soundfile as sf
import fisher_voice
import portrait_reel as r

def review(market,embed=False,stem='The-Witness-Faces',title='Faces-of-Capernaum'):
    template=Path(__file__).with_name('faces_review.html').read_text(encoding='utf-8')
    template=template.replace('The-Witness-Faces',stem)
    data=fisher_voice.lines()
    movies=[];quotes=[]
    for log,suffix in [('verified',''),('comparison','-Comparison')]:
        path=r.captures/(stem+suffix+'.mp4')
        streams=json.loads((market/(log+'.json')).read_text())
        assert path.stat().st_size>1000000
        movies.append("data:video/mp4;base64,"+base64.b64encode(path.read_bytes()).decode() if embed else path.name)
        captions=[]
        for name,start in streams['lines'].items():
            actor,line=data[name][0]
            n=round(sf.info(str(r.art/'FisherVoice'/(name+'.wav'))).duration*r.fps)
            captions.append([start,start+n,actor+'  /  '+line])
        quotes.append(captions)
    assert [len(q) for q in quotes]==[7,6]
    if embed:
        template=template.replace('const movies=@MOVIES@,',"""const movies=@MOVIES@.map(src=>{
 const raw=atob(src.split(',')[1]), bytes=new Uint8Array(raw.length);
 for(let i=0;i<raw.length;i++)bytes[i]=raw.charCodeAt(i);
 return URL.createObjectURL(new Blob([bytes],{type:'video/mp4'}));
}),""")
    html=template.replace('@QUOTES@',json.dumps(quotes)).replace('@MOVIES@',json.dumps(movies))
    target=r.captures/(title+('-Portable' if embed else '')+'.html')
    target.write_text(html,encoding='utf-8')
    print(target.name,target.stat().st_size)

if __name__=='__main__':
    review(r.captures/sys.argv[1], '--portable' in sys.argv)
