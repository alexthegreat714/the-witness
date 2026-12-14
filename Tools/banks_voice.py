"""Offline placeholder performances for the name picker, recorded by Windows SAPI."""
from pathlib import Path
import wave,sys
from itertools import product
root=Path(__file__).resolve().parents[1]/'ArtSource/Banks/Voice'
given=['Simon','Eleazar','Yohanan','Matthias','Judah','Yosef']
suffix=['bar Yosef','of Capernaum','of Jerusalem','of Sebaste','of Tiberias','of Magdala','of Sychar',
        'the net mender','the runner','the tally keeper','the recruit',"the steward's boy",'the salter','the student','the guide','bar Hanan']
def run():
    import win32com.client
    root.mkdir(exist_ok=True,parents=True)
    v=win32com.client.Dispatch('SAPI.SpVoice')
    for voice in v.GetVoices():
        if 'David' in voice.GetDescription():v.Voice=voice
    v.Rate=-1
    for n,k in product(range(6),range(len(suffix))):
        path=root/f'Caller_{n}_{k}.wav'
        if not path.exists() or path.stat().st_size<4000:
            stream=win32com.client.Dispatch('SAPI.SpFileStream')
            stream.Format.Type=22
            stream.Open(str(path),3,False)
            v.AudioOutputStream=stream
            try:v.Speak(given[n]+' '+suffix[k]+'. Over here!',0)
            finally:stream.Close()
        with wave.open(str(path)) as w:
            assert w.getnchannels()==1 and w.getsampwidth()==2
            assert 1<w.getnframes()/w.getframerate()<7
    print(len(list(root.glob('*.wav'))),'full-name calls verified',flush=True)
if __name__=='__main__':run()
