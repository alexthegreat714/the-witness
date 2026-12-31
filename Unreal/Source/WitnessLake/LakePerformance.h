#pragma once
#include "../Witness/ResidentTurn.h"

// No UE objects in the performance sampler. Captures are centimetres / radians
// in the actor frame. Frame 120 is a lookahead sample for interpolation.
namespace LakePerformance
{
#include "LakeStandingData.inl"
    struct FRest
    {
        float Lateral, Chest, Lean, Roll, Head, Nod;
    };

    // Switch to another recording every ten seconds, with a two-second crossfade.
    // A person keeps a preferred group of takes. Shuffle within each group on
    // every pass. The alternating disjoint sets prevent immediate repeats.
    inline int Take(int Person,int Epoch)
    {
        const int Offset=int(FResidentTurn::Vary(Person,971)*5.999);
        const int Choice=int(FResidentTurn::Vary(Person,784+Epoch)*2.999);
        return (Offset+Choice*2+(Epoch&1))%6;
    }
    inline FRest Sample(int Person,double Time)
    {
        const double T=std::max(Time,0.)*(.90+.17*FResidentTurn::Vary(Person,773))
                      +10.*FResidentTurn::Vary(Person,774);
        const int Era=int(T/10.);
        const double Local=T-Era*10.;
        const double Blend=FResidentTurn::Ramp(Local*.5);
        const auto& Old=Captures[Take(Person,Era-1)];
        const auto& Now=Captures[Take(Person,Era)];
        const int I=std::min(99,int(Local*10.));
        const double A=Local*10.-I;
        auto Read=[&](int K,double Scale)
        {
            const double Current=Now[I][K]+A*(Now[I+1][K]-Now[I][K]);
            if(Blend>=1.)return float(Scale*Current);
            const double Previous=Old[I+100][K]+A*(Old[I+101][K]-Old[I+100][K]);
            return float(Scale*(Previous+Blend*(Current-Previous)));
        };
        return {Read(0,.01),Read(1,.001),Read(2,.001),Read(3,.001),Read(4,.001),Read(5,.001)};
    }
    // A passerby gets a single acknowledgment after a readable approach.
    // Walking past the corner of the counter or circling a few cm across
    // the threshold mustn't restart it. A conversation takes priority.
    struct FVisitor
    {
        double Dwell=0,Remaining=0,Away=0;
        int Visits=0;
        bool Seen=false;
        bool Advance(int Person,double Dt,bool InView,bool Far,bool CanAttend)
        {
            Dt=std::clamp(Dt,0.,.15);
            Away=Far?Away+Dt:0.;
            if(Away>1.65){Seen=false;Dwell=0;Remaining=0;}
            if(!InView){Dwell=0;Remaining=0;return false;}
            Dwell+=Dt;
            Remaining=std::max(0.,Remaining-Dt);
            if(!Seen&&CanAttend&&Dwell>.18+.36*FResidentTurn::Vary(Person,Visits+420))
            {
                Seen=true;
                Remaining=.87+1.77*FResidentTurn::Vary(Person,Visits+573);
                ++Visits;
            }
            return CanAttend&&Remaining>0.;
        }
    };
}
