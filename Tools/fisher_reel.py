"""Five-mission cast reel and an editorial mix for the existing UE market take."""
import numpy as np, soundfile as sf
from scipy.signal import resample_poly
from pathlib import Path
import sys
import subprocess as sp
root=Path(__file__).resolve().parents[1]
dest=root/'Captures/Fisher-Voices'
dest.mkdir(exist_ok=True)
sr=24000
def read(p):
    a,r=sf.read(p)
    return a if r==sr else resample_poly(a,sr,r)
bank=root/'ArtSource/FisherVoice'
def cue(key,source=bank):
    return read(source/(key+'.wav'))
def mix(duration,lines,settings,source=bank):
    size=round(sr*duration)
    t=np.arange(size)/sr
    stereo=np.zeros((size,2))
    for kind,points in settings.items():
        wave=read(root/'ArtSource/LandingAudio'/('Cove'+kind+'.wav'))
        bed=np.resize(wave,size)*np.interp(t,*zip(*points))
        stereo[:,0]+=bed
        stereo[:,1]+=np.roll(bed,round(.07*sr))
    last=0
    for sec,key,*trim in lines:
        a=cue(key,source)
        if trim:
            lo,hi=trim
            a=a[round(lo*sr):round(hi*sr)].copy()
            a[:240]*=np.linspace(0,1,240)
            a[-240:]*=np.linspace(1,0,240)
        start=round(sec*sr)
        assert start>=last and start+len(a)<size,(key,last/sr,sec+len(a)/sr)
        last=start+len(a)
        gain=.86 if key in ['Scene10','Scene17','Secret'] else 1
        for ch in range(2):
            for delay,vol in [(0,1),(.024+.006*ch,.06),(.052-.012*ch,.04),(.088+.01*ch,.021)]:
                x=start+round(delay*sr)
                stereo[x:x+len(a),ch]+=a[:size-x]*(gain*vol)
    stereo*=np.minimum(1,np.minimum(t/.65,(duration-t)/.6))[:,None]
    stereo*=.85/max(.85,np.max(abs(stereo)))
    return stereo
def encode(name,track,video=None):
    args=['ffmpeg','-v','error','-y']
    if video:args+=['-i',str(video)]
    args+=['-f','f32le','-ar',str(sr),'-ac','2','-i','pipe:0']
    if video:args+=['-map','0:v:0','-map','1:a:0','-map_chapters','0','-c:v','copy','-c:a','aac','-ar','48000','-b:a','192k','-movflags','+faststart']
    else:args+=['-c:a','libmp3lame','-b:a','160k']
    sp.run(args+['-metadata','title=The Witness | '+name.split('.')[0],str(dest/name)],input=track.astype('<f4').tobytes(),check=True)
    print(name,round(len(track)/sr,2))
samples=[
    ('Night Catch',['Gale','Rescue','Secret','Brother']),
    ('The Booth',['Sort0','Widow1','Clerk']),
    ('Hide Him',['Scene8','Scene10','Scene12','Reply12_1']),
    ('Fish Baskets',['Scene15','Reply15_2']),
    ('Seizure',['Scene22','Reply24_1','Scene25'])]
timeline=[]
sec=.95
for title,keys in samples:
    print(title,round(sec,2))
    for key in keys:
        timeline.append((sec,key))
        sec+=len(cue(key))/sr+.34
    sec+=1
if __name__=='__main__':encode('Five-missions.mp3',mix(sec,timeline,{
    'Hullwash':[(0,.35),(9,.24),(15,0)],
    'Foreshore':[(0,.07),(12,.15),(19,.04),(26,0),(46,0),(50,.13),(59,.1),(62,0)],
    'Olive':[(0,0),(13,0),(16,.09),(32,.05),(39,.01),(51,.065),(59,0)],
    'Reeds':[(0,0),(31,0),(38,.08),(49,.06),(59,.015)]}))
take=root/'Captures/20261213-212528/Capernaum-to-Arbel.mp4'
if __name__=='__main__' and take.exists() and '--legacy' in sys.argv:
    originals=root/'Unreal/Saved/DialogueTools/OriginalCast'
    assert originals.is_dir(), 'Original recordings needed for the earlier edit'
    # Short exchanges use complete clauses from the clips where the picture cuts early.
    film=[(3.96,'Sort0'),(7.39,'Sort2'),(15.06,'Weight'),(19.39,'Price'),
        (22.10,'Widow1',0,1.77),(24.15,'Widow2'),(28.14,'Salt1'),
        (32.03,'Catfish'),(35.33,'Toll'),(38.98,'Clerk'),(44.29,'Oven'),
        (47.56,'Scene8'),(50.15,'Reply8_3'),(52.71,'Scene10'),(57.92,'Together'),
        (62.72,'Scene12'),(70.65,'Lead'),(74.62,'Smoke'),(82.96,'View'),
        (90.25,'Scene15',5.92,8.19),(93.32,'Moon',0,1.65)]
    encode('Capernaum-to-Arbel-VO.mp4',mix(96.375,film,{
        'Foreshore':[(0,.23),(9,.17),(14,.045),(34,.02),(44,0),(68,0),(74,.1),(88,0)],
        'Olive':[(0,.02),(8,.04),(14,.11),(38,.09),(47,.025),(56,.04),(61,.09),(79,.04),(89,0)],
        'Reeds':[(0,.07),(17,.01),(40,.035),(52,.02),(72,.06),(87,.12),(91,.025)]},originals),take)
