// English subtitle timing for the Lake cast and optional baked Audio2Face takes.
#include "LakeSpeechTrack.h"
#include <algorithm>
#include <string_view>

namespace LakeSpeech
{
struct FWord {const char* Text;const char* Phones;};
struct FBakedFrame {unsigned char Open,Round,Press,Stretch,Bite;};
struct FTake {const char* Role;const char* Caption;float Fps;int Count;const FBakedFrame* Frames;};
#include "LakeSpeechData.inl"

static const char* Lookup(std::string_view Word)
{
    const FWord* Last=Lexicon+sizeof(Lexicon)/sizeof(Lexicon[0]);
    const auto* At=std::lower_bound(Lexicon,Last,Word,
        [](const FWord& A,std::string_view B){return std::string_view(A.Text)<B;});
    return At!=Last&&Word==At->Text?At->Phones:nullptr;
}

static FLakeSpeechPose Blend(FLakeSpeechPose A,FLakeSpeechPose B,float Factor)
{
    const auto Mix=[Factor](float X,float Y){return X+(Y-X)*Factor;};
    return {Mix(A.Open,B.Open),Mix(A.Round,B.Round),Mix(A.Press,B.Press),
            Mix(A.Stretch,B.Stretch),Mix(A.Bite,B.Bite)};
}

// Forward-looking lip rounding and the closed phases of p/b/m need more
// screen time than a stop consonant. Stress lengthens the vowel nucleus.
static void AddPhone(FLakeSpeechTrack& Track,float& Time,char Code)
{
    FLakeSpeechPose Pose;
    float Weight=1.f;
    const bool Stress=Code>='A'&&Code<='Z';
    switch(Stress?Code+32:Code)
    {
    case 'a': Pose.Open=.305f;Weight=1.37f;break;
    case 'e': Pose.Open=.226f;Pose.Stretch=.13f;Weight=1.28f;break;
    case 'i': Pose.Open=.126f;Pose.Stretch=.193f;Weight=1.22f;break;
    case 'o': Pose.Open=.243f;Pose.Round=.213f;Weight=1.36f;break;
    case 'u': Pose.Open=.108f;Pose.Round=.337f;Weight=1.32f;break;
    case 'r': Pose.Open=.157f;Pose.Round=.103f;Weight=1.24f;break;
    case 'p': Pose.Press=.28f;Weight=1.2f;break;
    case 'f': Pose.Open=.037f;Pose.Bite=.30f;Weight=1.13f;break;
    case 'h': Pose.Open=.083f;Pose.Round=.185f;Weight=1.07f;break;
    case 's': Pose.Open=.047f;Pose.Stretch=.113f;break;
    case 'w': Pose.Open=.073f;Pose.Round=.30f;break;
    case 'j': Pose.Open=.109f;Pose.Round=.113f;Weight=.88f;break;
    case 't': Pose.Open=.078f;Pose.Stretch=.066f;break;
    case 'l': Pose.Open=.098f;Weight=.78f;break;
    case 'k': Pose.Open=.083f;Weight=.71f;break;
    default: break;
    }
    if(Stress)Weight*=1.26f;
    else if(Weight>1.2f)Pose=Blend({},Pose,.70f);
    Track.Cues.push_back({Time+.5f*Weight,Pose});
    Time+=Weight;
}

template<class Char>
static bool Exact(const Char* S,const char* Expected,bool Quoted=false)
{
    if(Quoted&&*S=='"')++S;
    while(*Expected)if(*S++!=*Expected++)return false;
    if(Quoted&&*S=='"')++S;
    return !*S;
}

template<class Char>
static void Prepare(FLakeSpeechTrack& Track,const Char* Role,const Char* Text,float Duration)
{
    Track.Cues.clear();
    Track.Take=-1;
    Track.Question=false;
    for(const Char* P=Text;*P;++P)if(*P=='?')Track.Question=true;
    for(int Index=0;Takes[Index].Count;++Index)
    {
        if(Exact(Role,Takes[Index].Role)&&Exact(Text,Takes[Index].Caption,true))
        {
            Track.Take=Index;
            return;
        }
    }
    float Time=0.f,Pause=0.f;
    char Buffer[64];
    int Size=0;
    for(const Char* P=Text;;++P)
    {
        const auto C=*P;
        if((C>='A'&&C<='Z')||(C>='a'&&C<='z')||(Size&&(C=='\''||C==0x2019)))
        {
            if(Size<63)Buffer[Size++]=C=='\''||C==0x2019?'\'':char(C>='A'&&C<='Z'?C+32:C);
            continue;
        }
        if(Size)
        {
            if(Pause>0.f&&!Track.Cues.empty())
            {
                // Preserve a real breath at punctuation. Whitespace alone
                // connects the neighbouring phonemes instead of shutting lips.
                Track.Cues.push_back({Time+.35f,{}});
                Time+=Pause;
                Track.Cues.push_back({Time-.35f,{}});
            }
            Pause=0.f;
            while(Size&&Buffer[Size-1]=='\'')--Size;
            const char* Phones=Lookup({Buffer,static_cast<size_t>(Size)});
            if(Phones)while(*Phones)AddPhone(Track,Time,*Phones++);
            else
            {
                // New authoring or a dynamic name. Use a restrained syllable
                // pulse without attempting to pronounce each written letter.
                for(int K=0;K<Size;K+=5){AddPhone(Track,Time,'k');AddPhone(Track,Time,'e');}
            }
            Size=0;
        }
        if(!C)break;
        if(C=='.'||C=='?'||C=='!'||C==0x2026)Pause=3.3f;
        else if(C==','||C==':'||C==';'||C==0x2014)Pause=1.95f;
    }
    if(Track.Cues.empty())return;
    // Leave the end of the caption readable with the jaw already at rest.
    const float Span=std::min(Duration*.93f,Time*.11f+.11f);
    for(auto& Cue:Track.Cues)Cue.Center*=Span/Time;
    Track.Cues.push_back({Span+.03f,{}});
}

static FLakeSpeechPose Unpack(const FBakedFrame& Frame)
{
    return {Frame.Open/255.f,Frame.Round/255.f,Frame.Press/255.f,Frame.Stretch/255.f,Frame.Bite/255.f};
}

static FLakeSpeechPose Sample(const FLakeSpeechTrack& Track,float Seconds)
{
    if(Track.Take>=0)
    {
        const auto& Take=Takes[Track.Take];
        const float At=Seconds*Take.Fps;
        if(At>=Take.Count)return {};
        const int Index=int(At);
        return Blend(Unpack(Take.Frames[Index]),Index+1<Take.Count?Unpack(Take.Frames[Index+1]):FLakeSpeechPose{},At-Index);
    }
    const auto& Cues=Track.Cues;
    auto Next=std::lower_bound(Cues.begin(),Cues.end(),Seconds,
        [](const FLakeSpeechCue& Key,float T){return Key.Center<T;});
    if(Next==Cues.end())return {};
    const FLakeSpeechCue Rest={0.f,{}};
    const auto& Prev=Next==Cues.begin()?Rest:*(Next-1);
    float T=(Seconds-Prev.Center)/(Next->Center-Prev.Center);
    T=T*T*(3.f-2.f*T);
    auto Pose=Blend(Prev.Pose,Next->Pose,T);
    // Anticipate a rounded vowel independently of the opening jaw. Avoid
    // forcing lips forward through a bilabial stop or a lip-to-teeth contact.
    if(Next->Pose.Round>Prev.Pose.Round&&Next->Center-Seconds<.065f)
        Pose.Round+=(Next->Pose.Round-Pose.Round)*.32f*(1.f-2.f*(Pose.Press+Pose.Bite));
    return Pose;
}

template<class Char>
static FLakeSpeechPose Update(FLakeSpeechTrack& Track,bool Talking,int Line,const Char* Role,
    const Char* Caption,float Seconds,float Duration,bool Whisper)
{
    if(!Talking)
    {
        Track.Line=-1;
        return {};
    }
    if(Track.Line!=Line)
    {
        Prepare(Track,Role,Caption,Duration);
        Track.Line=Line;
    }
    if(Seconds<0.f||Seconds>=Duration)return {};
    // Compensate for the final muscle response filter. Recorded performances
    // already encode the delivery style, so whisper only affects estimates.
    auto Shape=Sample(Track,Seconds+.022f);
    if(Whisper&&Track.Take<0){Shape.Open*=.58f;Shape.Round*=.77f;Shape.Stretch*=.72f;}
    return Shape;
}
}
