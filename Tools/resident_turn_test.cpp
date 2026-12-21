// Standalone tests of the actual runtime pivot, in radians and centimetres.
#include "ResidentTurn.h"
#include <cassert>
#include <cstdio>

static double Turn(int Id,int Hz,int Sign,bool Walking)
{
    const double Dt=1./Hz;
    const double Target=Sign*3.12;
    FResidentTurn P; P.Reset(0.);
    bool Lead=false, Shoulders=false, Left=false, Right=false, Capture=false;
    double Peak=0., Time=0.;
    int Count=0, FirstFoot=0;
    for(int Frame=0;Frame<3*Hz;++Frame)
    {
        const double Before=P.Yaw;
        P.Advance(Id,Target,Dt,Walking);
        const double Speed=(P.Yaw-Before)*Hz*Sign;
        assert(Speed>=-1.e-6 && Speed<7.7);
        assert(P.Left>=0. && P.Right>=0. && P.Left*P.Right==0.);
        assert(std::abs(P.PlantY)<9. && std::abs(P.PlantX)<5.);
        if(std::abs(P.Yaw)<.01 && P.Head*Sign>.16)Lead=true;
        if(std::abs(P.Yaw)<.01 && P.Ribs*Sign>.07)Shoulders=true;
        if(P.Left>1.)Left=true;
        if(P.Right>1.)Right=true;
        if(P.ClipRate*Sign>.7)Capture=true;
        Peak=std::max(Peak,Speed);
        if(P.Count!=Count)
        {
            assert(P.Foot==(FirstFoot?-FirstFoot:-Sign));
            Count=P.Count;FirstFoot=P.Foot;
        }
        if(std::abs(P.Yaw-Target)>.002)Time=(Frame+1)*Dt;
    }
    assert(Lead && Shoulders && Left && Right && Capture);
    assert(Count>=2 && Count<=4 && Peak>2.7 && Time>.65 && Time<2.3);
    assert(std::abs(P.Yaw-Target)<1.e-6 && std::abs(P.Head)<1.e-4);
    assert(!P.ClipRate && !P.Left && !P.Right && !P.Shift && !P.PlantX && !P.PlantY);
    return Time;
}
int main()
{
    for(int Hz:{24,30,60,120})
    {
        const double Dt=1./Hz;
        double Early=10.,Late=0.;
        for(int Id=0;Id<64;Id++)
        {
            for(int Sign:{-1,1})
            {
                double Time=Turn(Id,Hz,Sign,true);
                Early=std::min(Early,Time);Late=std::max(Late,Time);
                Turn(Id,Hz,Sign,false);
            }
            FResidentTurn P;P.Reset(3.10);
            for(int I=0;I<Hz;++I)P.Advance(Id,-3.05,Dt,false);
            assert(!P.Count && P.Yaw==3.10 && P.Head>.08 && P.Head<.16);
            for(int I=0;I<Hz;++I)P.Advance(Id,-2.50,Dt,true);
            assert(P.Yaw>3.1 && std::abs(FResidentTurn::Wrap(P.Yaw+2.50))<.001);
            P.Reset(0.);
            P.Advance(Id,-2.,Dt,false);
            for(int I=0;I<Hz;++I)P.Advance(Id,0.,Dt,false);
            assert(!P.Yaw && !P.Length && !P.Shift && !P.Left && !P.Right);
            for(int I=0;I<Hz/4;++I)P.Advance(Id,2.2,Dt,true);
            auto Frozen=P;
            P.Advance(Id,-1.,0.,true);
            assert(P.Elapsed==Frozen.Elapsed && P.Yaw==Frozen.Yaw && P.Shift==Frozen.Shift);
            for(int I=0;I<3*Hz;++I)
            {
                const auto Prev=P.Yaw;
                P.Advance(Id,-.9,Dt,true);
                assert(std::abs(P.Yaw-Prev)<7.7*Dt);
            }
            assert(std::abs(FResidentTurn::Wrap(P.Yaw+.9))<.034);
        }
        assert(Late-Early>.09);
        std::printf("%d Hz: 64 people, both directions, weight transfer, redirection, wrap and pause passed (travel %.2f to %.2f s)\n",Hz,Early,Late);
    }
}
