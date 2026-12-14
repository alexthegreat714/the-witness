"""Bake the English scratch cast directly from Witness subtitles. CPU only.
Use Saved/VoiceEnv (kokoro-onnx==0.4.9, onnx, praat-parselmouth, scipy, soundfile) with Kokoro ONNX
model-files-v1.0 kokoro-v1.0.onnx and voices-v1.0.bin under Saved/DialogueTools.
"""
from pathlib import Path
import re, sys, hashlib, json
root=Path(__file__).resolve().parents[1]
src=root/'Unreal/Source/Witness'
tools=root/'Unreal/Saved/DialogueTools'
out=root/'ArtSource/FisherVoice'
cast={
 'Hanan':('bm_george',.97),'Eleazar':('bm_fable',1.06),
 'Miriam':('bf_emma',1.01),'Tamar':('af_sky',1.01),
 'Wounded':('am_echo',.87),'Captain':('bm_lewis',.93),
 'Widow':('bf_alice',.97),'Salter':('am_michael',1.10),
 'Cook':('am_eric',1.07),'Clerk':('am_fenrir',1.07),
 'Baker':('af_heart',1.13),'Boy':('af_bella',1.12),
 'Simon':('am_onyx',1.03),'Menahem':('bm_daniel',.92),
 'Road':('am_adam',.82),'Guard':('am_liam',1.02),
 'Trader':('am_puck',.99),'Caller':('af_nova',1.1),
 'Avtalion':('am_michael',.90)}
def source(name):
    return (src/(name+'.inl')).read_text(encoding='utf-8-sig')
def lines():
    clips={}
    def add(key,actor,line):
        clips.setdefault(key,[]).append((actor,line))
    for name in ['FisherInput','FisherRuntime','MarketInput']:
        for row in source(name).splitlines():
            words=re.findall(r'TEXT\("([^"]+)"\)',row)
            if 'Walk.Say(' in row:
                words=re.findall(r'TEXT\("([^"]+)"\)',row.split('Walk.Say(',1)[1])
            if 'StepNight(FNet::' in row and 'THE SQUALL' not in words:
                key=re.search('StepNight\\(FNet::(\\w+)',row)[1]
                if len(words)==2:
                    add(key if key!='CastNet' or words[0]=='HANAN' else 'SecondCast',words[0].title(),words[1])
                elif key=='Land':
                    add('Spotted','Hanan',words[1])
                    add('Clear','Hanan',words[2])
                elif key=='Patrol':
                    add('Elders','Hanan',words[2])
                    add('Brother','Eleazar',words[3])
            if len(words)>1:
                for part,key,actor in [('The edge folded','Folded','Hanan'),('DAWN   /   MIRIAM','Dawn','Miriam'),
                    ('They took her','BoatLost','Hanan'),("I'll take her",'Smoke','Eleazar'),
                    ('Look behind','View','Eleazar'),('Walk with her','Lead','Eleazar'),
                    ('Wait here for','Wait','Eleazar'),('Up the track','Track','Eleazar')]:
                    if part in row:add(key,actor,words[1])
                if "The timber's loose" in row:add('Arm','Hanan',words[1]);add('Three','Hanan',words[2])
                if "I've got him." in row:add('Together','Eleazar',words[0]);add('Steps','Wounded',words[1])
    sale=source('MarketHUD').split('switch(I)')[1]
    prompts=[]
    for section in re.split(r'case \d+:',sale)[1:]:
        for match in re.findall(r'Speech=(.*?);',section,re.S):
            prompts.extend(s.split('   /   ')[-1] for s in re.findall(r'TEXT\("([^"]+)"\)',match))
    for key,actor,text in zip(
        'Sort0 Sort1 Sort2 SortError Price Weight WeightError Widow0 Widow1 Widow2 Salt1 Salt2 Salt3 Catfish Mullet Toll Clerk Compare Oven Bread Moon'.split(),
        'Tamar Tamar Tamar Tamar Miriam Miriam Miriam Widow Widow Widow Salter Salter Salter Cook Cook Clerk Clerk Clerk Baker Miriam Menahem'.split(),prompts,strict=True):
        add(key,actor,text)
    scenes=re.split(r'\{\s+// \d+\n',source('TallyScenes'))[1:]
    assert len(scenes)==29
    for i,section in enumerate(scenes):
        body,options,results=re.split(r'\n        \{\n',section)[:3]
        for n,row in enumerate([body]+[r for r in results.splitlines() if 'TEXT(' in r]):
            bits=re.findall(r'\\"(.*?)\\"',row)
            if not bits or (not n and (i<=6 or i in (13,14,16))):continue
            key='Reply%d_%d'%(i,n) if n else 'Scene%d'%i
            actors={0:'Hanan',1:'Miriam',2:'Widow',3:'Salter',4:'Cook',5:'Clerk',
                7:'Tamar' if n else 'Captain Miriam',8:'Boy' if n==3 else 'Eleazar',
                9:'Simon',10:'Wounded',12:'Hanan' if n else 'Captain',15:'Menahem',
                16:'Clerk',17:'Road',18:'Guard',19:'Trader',20:'Caller',21:'Miriam',
                22:'Avtalion' if n else 'Hanan Avtalion Avtalion',24:'Hanan',
                25:'Hanan' if n else 'Hanan Eleazar Miriam Tamar',27:'Eleazar'}[i].split()
            if len(actors)==1:actors*=len(bits)
            for actor,part in zip(actors,bits,strict=True):
                text=part.rstrip(',')+('.' if part.endswith(',') else '')
                if key in clips and clips[key][-1][0]==actor:
                    prev=clips[key].pop()[1]
                    text=prev.rstrip('.')+(', ' if part[0].islower() else '. ')+text
                add(key,actor,text)
    return clips

def bake(clips):
    import numpy as np, soundfile as sf, onnxruntime as ort
    from kokoro_onnx import Kokoro
    from scipy.signal import butter,sosfilt,resample_poly
    opts=ort.SessionOptions()
    opts.intra_op_num_threads=4
    opts.inter_op_num_threads=1
    session=ort.InferenceSession(str(tools/'kokoro-v1.0.onnx'),sess_options=opts,providers=['CPUExecutionProvider'])
    model=Kokoro.from_session(session,str(tools/'voices-v1.0.bin'))
    assert set(v[0] for v in cast.values())<=set(model.voices.files), model.voices.files
    out.mkdir(exist_ok=True)
    rate=24000
    manifest={}
    for key,parts in clips.items():
        audio=[]
        for who,line in parts:
            v,speed=cast[who]
            digest=hashlib.sha256(repr((who,v,speed,line,1)).encode()).hexdigest()
            cache=tools/(digest+'.wav')
            if not cache.exists():
                raw,sr=model.create(line,voice=v,speed=speed,lang='en-gb' if v.startswith('b') else 'en-us')
                assert sr==rate
                a=sosfilt(butter(2,78,fs=rate,btype='highpass',output='sos'),raw)
                if who in ('Tamar','Boy'):a=resample_poly(a,100,107)
                if who in ('Avtalion','Widow'):a=resample_poly(a,104,100)
                a=np.tanh(a*.145/max(.001,np.mean(a**2)**.5))*.88
                a[:240]*=np.linspace(0,1,240)
                a[-720:]*=np.linspace(1,0,720)
                assert .25<len(a)/sr<20 and np.isfinite(a).all() and max(abs(a))>.15
                sf.write(cache,a,sr,subtype='PCM_16')
            if audio:audio.append(np.zeros(int(rate*(.64 if who=='Tamar' else .36))))
            audio.append(sf.read(cache)[0])
        track=np.concatenate([np.zeros(720),*audio,np.zeros(1800)])
        sf.write(out/(key+'.wav'),track,rate,subtype='PCM_16')
        manifest[key]=dict(parts=parts,seconds=round(len(track)/rate,3))
        print(key,manifest[key]['seconds'],flush=True)
    (out/'cast.json').write_text(json.dumps(dict(voices=cast,cues=manifest),indent=2)+'\n')
if __name__=='__main__':
    cues=lines()
    if '--list' in sys.argv:print(cues)
    else:
        import directed_cast, voice_curves
        directed_cast.bake()
        voice_curves.main()
