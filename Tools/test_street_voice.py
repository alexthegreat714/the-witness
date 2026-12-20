"""Exercise actual UE street lip curves without loading the editor or a GPU."""
from array import array
import hashlib
import json
from pathlib import Path
import tempfile
import wave

from test_banks import run_suite


def test_street_voice():
    project = Path(__file__).resolve().parents[1] / 'Unreal'
    source = project / 'Source/Witness'
    waves = project / 'SourceAudio/Street'
    files = project / 'Content/FirstCatch/Banks/Voice/Street'
    cues = json.loads((waves / 'cast.json').read_text())
    data = (source / 'StreetVoice.inl').read_text()
    unique = set()
    for key, info in cues.items():
        expected = f'{{TEXT("{key}"),TEXT("{info["actor"]}"),TEXT({json.dumps(info["text"])}),{info["seconds"]:.5f}f,'
        assert expected in data, key
        asset = (files / (key + '.uasset')).read_bytes()
        assert asset[:4] == bytes.fromhex('c1832a9e'), f'{key} missing, run Git LFS pull'
        normalized = asset.replace(b'\x00', b'').lower().replace(b'\\', b'/')
        assert b':/users/' not in normalized and b'/desktop/' not in normalized
        assert f'../../sourceaudio/street/{key}.wav'.lower().encode() in normalized
        with wave.open(str(waves / (key + '.wav'))) as stream:
            assert (stream.getnchannels(), stream.getsampwidth(), stream.getframerate()) == (1, 2, 24000)
            assert abs(info['seconds'] - stream.getnframes()/24000) < .00001
            raw = stream.readframes(stream.getnframes())
            unique.add(hashlib.sha256(raw).digest())
            samples = array('h', raw)
            assert 4500 < abs(max(samples, key=abs)) < 30000, key
            assert not any(samples[:720]) and not any(samples[-1800:]), key
    assert len(unique) == len(cues) == 75
    print(f"{len(cues)} unique mono WAVs, {sum(c['seconds'] for c in cues.values()):.2f}s, relative UE sources")

    street = (source / 'StreetSpeech.inl').read_text()
    market = (source / 'MarketMotion.inl').read_text()
    header = r'''
#include <algorithm>
#include <array>
#include <cmath>
#include <cassert>
#include <iostream>
#include <string>
using TCHAR=char;
using int8=signed char;
#define TEXT(x) x
#define UE_ARRAY_COUNT(x) (int)std::size(x)
namespace FMath {
using std::clamp;
template<typename T> T Clamp(T a,T b,T c){return std::clamp(a,b,c);}
template<typename T> T Max(T a,T b){return std::max(a,b);}
template<typename T> T Min(T a,T b){return std::min(a,b);}
float Lerp(float a,float b,float c){return std::lerp(a,b,c);}
}
'''
    test = r'''
int main()
{
    int frames=0;
    assert(StreetDuration(-1,0)==0 && StreetDuration(0,5)==0 && StreetDuration(15,0)==0);
    for(int scene=0;scene<15;scene++)
    for(int line=0;line<5;line++)
    {
        assert(*StreetWords(scene,line));
        assert(std::string(StreetActor(scene,line))==StreetActor(scene,line%2));
        assert(std::string(StreetActor(scene,line))!=StreetActor(scene,1-line%2));
        const float duration=StreetDuration(scene,line);
        for(int rate:{24,30,60,120})
        {
            float maxJaw=0, maxBeat=0;
            for(int i=-10;i<=int(rate*duration)+10;i++)
            {
                float out[14]={};
                out[4]=.3f;out[5]=.01f;out[6]=.02f;out[8]=3.14f;
                const float t=float(i)/float(rate);
                const float beat=StreetPose(scene,line,t,out);
                assert(beat>=0 && beat<=1.001f);
                for(float v:out)assert(std::isfinite(v));
                assert(out[0]>=0 && out[0]<1 && out[1]>=-.5f && out[1]<=1.f);
                assert(out[4]==.3f && out[5]==.01f && out[6]==.02f && out[8]==3.14f);
                if(t<0 || t>=duration)assert(out[0]==0 && beat==0);
                maxJaw=std::max(maxJaw,out[0]);
                maxBeat=std::max(maxBeat,beat);
                ++frames;
            }
            assert(maxJaw>.15f && maxBeat>.1f);
        }
    }
    std::cout<<frames<<" street facial samples checked at 24/30/60/120Hz"<<std::endl;
}
'''
    sampler = street[:street.index('    TWeakObjectPtr')]
    ease = market[market.index('    static double MarketEase'):market.index('    // Narrow pulse')]
    with tempfile.TemporaryDirectory(prefix='witness-street-') as folder:
        target = Path(folder)
        (target/'voice.cpp').write_text(header + ease + sampler + test, encoding='utf-8')
        run_suite('voice', source_dir=target)


if __name__ == '__main__':
    test_street_voice()
