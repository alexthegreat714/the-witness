#pragma once

#include "StreetClips.h"
#include <cmath>
#include <initializer_list>
#if defined(WITNESS_POSE_SEARCH)
#include "PoseSearch/PoseSearchIndex.h"
#endif

namespace StreetClips
{
// One per performer. RootX/Y/Yaw indicate integrated motion since Reset.
// World placement and collision remain under the caller's control.
struct FMatcher
{
    int ClipIndex=-1;
    double Seconds=0.;

    void Reset(int StartIndex=-1,double StartAt=0.)
    {
        *this=FMatcher{};
        if(StartIndex<0 || StartIndex>=ClipCount)return;
        ClipIndex=StartIndex;
        Seconds=Clamp(StartAt,0.,(Clips[ClipIndex].Count-1.)/Rate);
        Output=Sample(ClipIndex,Seconds);
        Output.RootX=Output.RootY=Output.Yaw=0.f;
        const FPose Prev=Sample(ClipIndex,Seconds-1./Rate);
        for(int J=0;J<JointCount;++J)
            Velocity[J]=Delta(Output.J[J],Prev.J[J],float(Rate));
        QuerySpeed=Output.Speed;
        QueryTurn=Output.TurnRate;
    }

    FPose Tick(double DeltaSeconds,EKind Desired,float ForwardCmPerSec,
               float TurnRadiansPerSec,int PreferredClip=-1)
    {
        const float V=Desired==Walk?Clamp(ForwardCmPerSec,0.f,225.f):0.f;
        const float W=Desired==Turn?Clamp(TurnRadiansPerSec,-3.f,3.f):0.f;
        const int Preferred=PreferredClip>=0 && PreferredClip<ClipCount &&
            Clips[PreferredClip].Kind==Desired?PreferredClip:-1;
        const bool New=ClipIndex<0;
        const bool Changed=New || Clips[ClipIndex].Kind!=Desired ||
            (Preferred>=0 && ClipIndex!=Preferred);
        const bool Moving=Desired==Walk || Desired==Turn;
        // Follow complete actions. Re-query during locomotion only when the
        // request diverges from the motion we previously matched.
        const bool Redirect=Moving && Age>.4 &&
            (std::abs(V-QuerySpeed)>35.f || std::abs(W-QueryTurn)>.75f);
        const bool Ending=!New && Seconds*Rate>=ActiveEnd(ClipIndex)-(Moving?6:2);
        if(New || Changed || Redirect || Ending)
        {
            const FHit Hit=Find(Desired,V,W,Preferred,Ending);
            if(New)
            {
                Reset(Hit.Index,Hit.Time);
                PlayRate=Hit.RateScale;
            }
            else Transition(Hit,Moving);
            QuerySpeed=V;
            QueryTurn=W;
        }
        const float Dt=float(Clamp(DeltaSeconds,0.,.25));
        if(Dt<=0.f)return Output;
        if(Moving)
        {
            // Adjust cadence over a whole stride. Instantaneous foot and hip
            // speeds fluctuate within the stride and would cause pulsing.
            const float Future=HorizonRate(ClipIndex,Seconds,ActiveEnd(ClipIndex));
            const float Target=Desired==Walk?V:W;
            if(std::abs(Future)>(Desired==Walk?45.f:.3f))
                PlayRate+=(Clamp(Target/Future,.52f,1.4f)-PlayRate)*(1.f-std::exp(-4.f*Dt));
        }
        Age+=Dt;
        Seconds+=Dt*PlayRate;
        FPose Result=Sample(ClipIndex,Seconds);
        const float U=Blend>0.f?Clamp(Age/Blend,0.f,1.f):1.f;
        const float Decay=(1.f-U)*(1.f-U);
        const float Weight=(1.f+2.f*U)*Decay;
        // A cubic residual carries the outgoing pose and its first derivative
        // into the new take. At blend end the residual and velocity are zero.
        for(int J=0;J<JointCount;++J)
        {
            FPoint& P=Result.J[J];
            if(U<1.f)
            {
                Add(P,Offset[J],Weight);
                Add(P,Impulse[J],Age*Decay);
            }
            Velocity[J]=Delta(P,Output.J[J],1.f/Dt);
        }
        Result.Speed=Weight*FromSpeed+(1.f-Weight)*Result.Speed*PlayRate;
        Result.TurnRate=Weight*FromTurn+(1.f-Weight)*Result.TurnRate*PlayRate;
        const float Heading=Output.Yaw+.5f*(Result.TurnRate+Output.TurnRate)*Dt;
        // Preserve lateral travel in captured pivots and integrate across
        // clip boundaries. Never teleport back to the origin of the next BVH.
        const FPose Prev=Sample(ClipIndex,Seconds-Dt*PlayRate);
        const float DX=Result.RootX-Prev.RootX, DY=Result.RootY-Prev.RootY;
        const float A=.5f*(Heading+Output.Yaw-Prev.Yaw-Result.Yaw);
        const float F=Weight*FromSpeed*Dt;
        Result.RootX=Output.RootX+(1.f-Weight)*(DX*std::cos(A)-DY*std::sin(A))+F*std::cos(Output.Yaw);
        Result.RootY=Output.RootY+(1.f-Weight)*(DX*std::sin(A)+DY*std::cos(A))+F*std::sin(Output.Yaw);
        Result.Yaw=Heading;
        Output=Result;
        return Output;
    }

private:
    struct FHit { int Index; double Time; float RateScale; };
    FPose Output{};
    FPoint Velocity[JointCount]{},Offset[JointCount]{},Impulse[JointCount]{};
    float Age=0.f,Blend=0.f,PlayRate=1.f,QuerySpeed=0.f,QueryTurn=0.f;
    float FromSpeed=0.f,FromTurn=0.f;

    template<class T> static T Clamp(T X,T Lo,T Hi){return X<Lo?Lo:X>Hi?Hi:X;}
    static float Sq(float X){return X*X;}
    static FPoint Delta(FPoint A,FPoint B,float Scale)
    {
        return {(A.X-B.X)*Scale,(A.Y-B.Y)*Scale,(A.Z-B.Z)*Scale};
    }
    static float Norm2(FPoint A){return Sq(A.X)+Sq(A.Y)+Sq(A.Z);}
    static void Add(FPoint& A,FPoint B,float Weight)
    {
        A.X+=B.X*Weight;
        A.Y+=B.Y*Weight;
        A.Z+=B.Z*Weight;
    }

    static int ActiveEnd(int Index)
    {
        const FClip& C=Clips[Index];
        int End=C.Count;
        // The capture includes the actor waiting for the session to finish.
        // Preserve that data for manual sampling but leave it out of turns.
        if(C.Kind==Turn)
            while(End>Rate && std::abs(int(Frames[C.First+End-1].TurnRate))<400)--End;
        return End;
    }

    static float HorizonRate(int C,double Time,int End)
    {
        const int Window=Clips[C].Kind==Walk?Rate:Rate*3/2;
        const int N=Clamp(int(Time*Rate)-Window/3,0,End-1-Window);
        const FEncoded& A=Frames[Clips[C].First+N];
        const FEncoded& B=Frames[Clips[C].First+N+Window];
        return (Clips[C].Kind==Walk?.1f*(B.RootX-A.RootX):.001f*(B.Yaw-A.Yaw))*Rate/float(Window);
    }

    // Both the engine and the offline harness use the same 54 dimensions.
    // Foot contacts carry greater cost than wrists or shoulder movement.
    struct FDescriptor
    {
        float Data[54];
        FDescriptor(const FPose& Body,const FPoint* Momentum,const FPose* Next,float Scale)
        {
            constexpr int Features[]={Pelvis,Chest,Head,LWrist,RWrist,LAnkle,RAnkle,LToe,RToe};
            static_assert(sizeof(Features)/sizeof(int)*6==54);
            int I=0;
            for(int J:Features)
            {
                const float K=J==LAnkle || J==RAnkle || J==LToe || J==RToe?1.f:.63245553f;
                const FPoint P=Body.J[J];
                const FPoint D=Momentum?Momentum[J]:Delta(Next->J[J],P,Rate*Scale);
                for(float Axis:{P.X,P.Y,P.Z})Data[I++]=Axis*(K/20.f);
                for(float Axis:{D.X,D.Y,D.Z})Data[I++]=Axis*(K/134.16408f);
            }
        }
        float Cost(const FDescriptor& Other) const
        {
#if defined(WITNESS_POSE_SEARCH)
            return UE::PoseSearch::CompareFeatureVectors(MakeArrayView(Data),MakeArrayView(Other.Data));
#else
            float Result=0.f;
            for(int I=0;I<54;++I)Result+=Sq(Data[I]-Other.Data[I]);
            return Result;
#endif
        }
    };

    FHit Find(EKind Kind,float V,float W,int Preferred,bool Ending) const
    {
        FHit Best{0,0.,1.f};
        float Score=1.e30f;
        const FDescriptor Query(Output,Velocity,nullptr,1.f);
        const bool Travel=Kind==Walk || Kind==Turn;
        for(int C=0;C<ClipCount;++C)
        {
            if(Clips[C].Kind!=Kind || (Preferred>=0 && Preferred!=C))continue;
            // Only enter work and paired speech at their natural onset. Start
            // idle takes early enough to retain complete weight shifts.
            if(Kind==Turn && Preferred<0 && Frames[Clips[C].First+Clips[C].Count-1].Yaw*W<0.f)
                continue;
            const int End=Travel?ActiveEnd(C)-Rate:Kind==Idle?Clips[C].Count/3:1;
            for(int N=0;N<End;N+=Travel?1:4)
            {
                const FPose Pose=Frame(C,N), Next=Frame(C,N+1);
                float Cost=Ending && C==ClipIndex && Preferred<0?1.7f:0.f;
                float Scale=1.f;
                if(Travel)
                {
                    // Search two future horizons, with the shorter interval
                    // favoring a plausible first step when leaving stillness.
                    const FPose Near=Frame(C,N+6),Far=Frame(C,N+18);
                    const float FutureSpeed=(Far.RootX-Pose.RootX)/.75f;
                    const float FutureTurn=(Far.Yaw-Pose.Yaw)/.75f;
                    if(Kind==Walk)
                    {
                        Cost+=Sq((V-FutureSpeed)/25.f)+Sq((V-Near.Speed)/46.f);
                        if(FutureSpeed>35.f)Scale=Clamp(V/FutureSpeed,.55f,1.3f);
                    }
                    else
                    {
                        Cost+=Sq((W-FutureTurn)/.42f)+Sq((W-Near.TurnRate)/.95f);
                        if(std::abs(FutureTurn)>.25f)Scale=Clamp(W/FutureTurn,.65f,1.28f);
                    }
                }
                if(ClipIndex>=0)
                {
                    Cost+=Query.Cost(FDescriptor(Pose,nullptr,&Next,Scale));
                }
                if(Cost<Score)
                {
                    Score=Cost;
                    Best={C,double(N)/Rate,Scale};
                }
            }
        }
        return Best;
    }

    void Transition(const FHit& Hit,bool Moving)
    {
        const EKind Previous=Clips[ClipIndex].Kind;
        Blend=Moving && (Previous==Walk || Previous==Turn)?.22f:.46f;
        Age=0.f;
        FromSpeed=Output.Speed;
        FromTurn=Output.TurnRate;
        ClipIndex=Hit.Index;
        Seconds=Hit.Time;
        PlayRate=Hit.RateScale;
        const FPose Start=Sample(ClipIndex,Seconds), Next=Sample(ClipIndex,Seconds+1./Rate);
        for(int J=0;J<JointCount;++J)
        {
            Offset[J]=Delta(Output.J[J],Start.J[J],1.f);
            Impulse[J]=Delta(Velocity[J],Delta(Next.J[J],Start.J[J],Rate*PlayRate),1.f);
        }
    }
};
}
