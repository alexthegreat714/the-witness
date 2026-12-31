// Small, line-specific motion while a customer stands at the counter.
// Independent of renderer and frame rate. Clip and speaker IDs choose the
// timing once per utterance. Caption time keeps a late-loaded face in sync.
#pragma once
#include <algorithm>
namespace LakeExchange
{
    enum class EMood { Neutral, Open, Firm, Question, Gratitude, Concern };
    struct FReply {float Hand=0,Chest=0,Nod=0,Check=0,Cheek=0,Furrow=0,Brow=0;};
    inline FReply Sample(EMood Mood,float Seconds,float Duration,float Variety,float Hold=0.f)
    {
        FReply Out;
        if(Duration<=0.f||Seconds<=0.f||Seconds>=Duration)return Out;
        const auto Ramp=[](float At,float A,float B){
            const float X=std::clamp((At-A)/(B-A),0.f,1.f);
            return X*X*(3.f-2.f*X);
        };
        const float T=Seconds/Duration;
        const auto Pulse=[&](float A,float B,float C,float D){
            return Ramp(T,A,B)*(1.f-Ramp(T,C,D));
        };
        const float Offset=(Variety-.5f)*.095f;
        const bool Firm=Mood==EMood::Firm||Mood==EMood::Concern;
        const bool Pleased=Mood==EMood::Gratitude||Mood==EMood::Open;
        const float Breath=Pulse(.015f,.14f,.50f,.89f);
        const float First=Pulse(.10f+Offset,.245f+Offset,.29f+Offset,.46f+Offset);
        const float Last=Duration>2.6f?Pulse(.58f-Offset,.71f-Offset,.75f-Offset,.925f-Offset):0.f;
        const float Free=1.f-Ramp(Hold,0.f,.015f);
        // The eyes check the goods before the chin follows. Questions
        // keep eyes on the listener and lift the brow into the last beat.
        Out.Check=Mood==EMood::Question?0.f:(.4f+.6f*Variety)*Pulse(.035f,.095f,.16f+Offset,.32f+Offset)*Free;
        Out.Chest=(Firm?-.022f:.034f)*Breath*Free;
        Out.Nod=((Firm?.022f:-.047f)*First+(Mood==EMood::Question?.036f:-.029f)*Last)*Free;
        Out.Hand=(Firm?.105f:.28f)*(.68f+.32f*Variety)*(First+.62f*Last)*Free;
        if(Mood==EMood::Gratitude)
        {
            // One acknowledgment. Leave the second beat to his eyes and chin.
            Out.Hand=.23f*(.74f+.26f*Variety)*First*Free;
            Out.Check=.69f*Pulse(.59f,.75f,.86f,.985f)*Free;
        }
        Out.Furrow=Firm?.22f*Breath:0.f;
        Out.Cheek=Pleased?.64f*Pulse(.055f,.30f,.65f,.975f):0.f;
        Out.Brow=(Mood==EMood::Question?.135f*Last:.056f*First)*(Firm?.16f:1.f);
        return Out;
    }
}
