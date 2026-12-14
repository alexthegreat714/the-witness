"""Bake acted takes with Kokoro's own per-token timings, then animate in UE.
Additional VoiceEnv dependencies: onnx and praat-parselmouth. CPU only.
"""
import sys, hashlib, json, math
import numpy as np, soundfile as sf
from scipy.signal import butter,sosfilt,resample_poly
from scipy.ndimage import gaussian_filter1d
from fisher_voice import lines,cast,tools,out,src
rate=24000
# pace multiplier, pitch arc in semitones, level, smile and brow bias
notes={
 'urgency':(1.09,[1,3,1,2,0],1.17,-.23,.6),
 'hushed':(.96,[-.5,-1,0,-1.2,-2],.78,-.18,.34),
 'tender':(.95,[.3,1,.4,.6,-.7],.85,.22,.14),
 'bargain':(1.03,[0,1.4,-.2,.65,.5],1,.23,.27),
 'protest':(1.01,[.7,2.2,0,1.1,-1.4],1.03,-.29,.66),
 'uneasy':(.97,[.5,1.3,.35,0,-1],.89,-.18,.42),
 'stern':(.96,[-.45,.6,-.3,-.5,-1.5],1,-.23,-.36),
 'dry':(1.02,[.3,.65,-.15,.3,-.55],.98,.025,.06)}
acting={
 'urgency':'Haul Gale Rescue Arm Three Brother Spotted Carry Scene20 Scene21 Oven',
 'hushed':'Secret Steps Scene10 Scene17 Clerk Reply24_1',
 'tender':'Lamp Launch Dawn Together Clear Sort0 Reply2_3 Widow0 Reply25_1 Reply7_1',
 'bargain':'Price Salt2 Salt1 Catfish Mullet Reply3_1 Reply3_2 Reply4_2 View Sort1 Lead',
 'protest':'Widow2 Salt3 WeightError SortError Reply4_3 Scene9 Folded',
 'uneasy':'Widow1 Elders Scene7 Scene8 Scene18 Reply8_2 Compare Sort2',
 'stern':'Nets Scene12 Scene15 Moon Scene27 Reply5_2 Reply22_2 Reply22_1 Toll'}
moods={k:m for m,keys in acting.items() for k in keys.split()}
def mood(key,who):
    if key=='Scene25':return dict(Hanan='hushed',Miriam='stern',Eleazar='protest',Tamar='uneasy')[who]
    if key=='Scene22':return 'stern' if who=='Avtalion' else 'protest'
    return moods.get(key,'dry')

def synth():
    from kokoro_onnx import Kokoro,trim_audio
    import onnx, onnxruntime as ort
    import parselmouth as pm
    from parselmouth.praat import call
    path=tools/'timed.onnx'
    if not path.exists():
        net=onnx.load(str(tools/'kokoro-v1.0.onnx'))
        net.graph.output.append(onnx.helper.make_tensor_value_info('/encoder/Clip_output_0',onnx.TensorProto.FLOAT,[1,None]))
        onnx.save(net,str(path))
        del net
    opts=ort.SessionOptions()
    opts.intra_op_num_threads=5
    opts.inter_op_num_threads=1
    session=ort.InferenceSession(str(path),sess_options=opts,providers=['CPUExecutionProvider'])
    model=Kokoro.from_session(session,str(tools/'voices-v1.0.bin'))
    def take(who,line,note):
        voice,speed=cast[who]
        pace,arc,level,_,_=notes[note]
        phones=model.tokenizer.phonemize(line,'en-gb' if voice.startswith('b') else 'en-us')
        phones=model._split_phonemes(phones)[0]
        tokens=model.tokenizer.tokenize(phones)
        assert len(tokens)==len(phones),(phones,len(tokens))
        raw,d=session.run(None,dict(tokens=np.array([[0,*tokens,0]],np.int64),
                         style=model.voices[voice][len(tokens)],speed=np.array([pace*speed],np.float32)))
        t=np.cumsum(d.ravel())*len(raw)/d.sum()
        a,(start,end)=trim_audio(raw)
        a=sosfilt(butter(2,78,fs=rate,btype='highpass',output='sos'),a)
        # Pitch-synchronous overlap/add preserves duration and vocal tract length.
        sound=pm.Sound(a,rate)
        obj=call(sound,'To Manipulation',.01,65,480)
        tier=call(obj,'Extract pitch tier')
        count=call(tier,'Get number of points')
        if count>4:
            dest=call('Create PitchTier','contour',0.,sound.duration)
            for j in range(1,count+1):
                x=call(tier,'Get time from index',j)
                hz=call(tier,'Get value at index',j)
                change=np.interp(x/sound.duration,np.linspace(0,1,len(arc)),arc)
                call(dest,'Add point',x,hz*2**(change/12))
            call([dest,obj],'Replace pitch tier')
            a=call(obj,'Get resynthesis (overlap-add)').values[0].copy()
        if who in ('Tamar','Boy'):a=resample_poly(a,100,107)
        if who in ('Avtalion','Widow'):a=resample_poly(a,104,100)
        boundaries=(t[:-1]-start)/(end-start)*len(a)/rate
        stamps=[(p,float(x),float(y)) for p,x,y in zip(phones,boundaries,boundaries[1:])]
        a=np.tanh(a*level*.15/max(.001,np.mean(a*a)**.5))*.87
        a[:240]*=np.linspace(0,1,240)
        a[-720:]*=np.linspace(1,0,720)
        assert .25<len(a)/rate<20 and np.isfinite(a).all() and max(abs(a))>.15
        return a,stamps
    return take

folder=tools/'Performances'
def bake():
    folder.mkdir(exist_ok=True)
    engine=None
    manifest={}
    for key,parts in lines().items():
        audio=[np.zeros(720)]
        spans=[]
        for who,text in parts:
            note=mood(key,who)
            stem=hashlib.sha256(repr((who,text,cast[who],note,notes[note],1)).encode()).hexdigest()[:20]
            path=folder/(stem+'.wav')
            if not path.exists():
                if engine is None:engine=synth()
                samples,times=engine(who,text,note)
                path.with_suffix('.json').write_text(json.dumps(times))
                sf.write(path,samples,rate)
            if spans:audio.append(np.zeros(round(rate*(.72 if who=='Tamar' else .39))))
            start=sum(map(len,audio))/rate
            audio.append(sf.read(path)[0])
            spans.append(dict(actor=who,delivery=note,start=start,end=sum(map(len,audio))/rate,
                              phones=json.loads(path.with_suffix('.json').read_text())))
        track=np.concatenate([*audio,np.zeros(1800)])
        sf.write(folder/(key+'.wav'),track,rate,subtype='PCM_16')
        manifest[key]=dict(parts=parts,seconds=round(len(track)/rate,4),spans=spans)
        print(key,len(track)/rate,flush=True)
    (folder/'cast.json').write_text(json.dumps(dict(voices=cast,cues=manifest),indent=1)+'\n')
if __name__=='__main__':bake()
