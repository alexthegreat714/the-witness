#pragma once
#include "CoreMinimal.h"

// Only these scalars cross from the walker to the animation worker.
struct FLakeRestPose
{
    float Rate=1,Shift=0,Chest=0,Gaze=0,Pitch=0,Lean=0,Roll=0;
    float Lift=0,Reach=0,Stroke=0;
    int32 Side=1,Gesture=0;
};

// Lives on the walker instead of the transient anim instance. Brief changes
// of view and stop/start input must not replay the same opening gesture.
struct FLakeRest
{
    FRandomStream Stream;
    FRandomStream Balance;
    FLakeRestPose Pose;
    enum EBeat { Listen, Sleeve, Weight, Belt, LookDown, Palm, Shoulder, Total };
    int32 Last=-1,Older=-1,Count=0;
    float Age=0,Duration=0,Quiet=0,Level=0,StartShift=0,EndShift=0,Clock=0,Tempo=1;
    float ShiftTime=0,Transfer=0,Stance=0;
    bool Active=false;

    static float Ease(float T)
    {
        T=FMath::Clamp(T,0.f,1.f);
        return T*T*(3-2*T);
    }
    void Leave()
    {
        Active=false;
    }
    bool Advance(float Dt,float YawDelta,int32 Seed)
    {
        if(!Active)
        {
            if(!Count){Stream.Initialize(Seed);Balance.Initialize(Seed+481);}
            Active=true;
            Pose=FLakeRestPose();
            Clock=Stream.FRandRange(0,9);
            Quiet=Stream.FRandRange(.85f,2.3f);
            Age=Duration=EndShift=StartShift=0;
            Transfer=Stance=ShiftTime=0;
            Tempo=Stream.FRandRange(.75f,1.06f);
        }
        Clock+=Dt;
        Age+=Dt;
        bool Started=false;
        if(Age>=Duration+Quiet)
        {
            int32 Beat;
            do Beat=Stream.RandRange(0,Total-1);
            while(Beat==Last||Beat==Older||
                ((Last==Sleeve||Last==Belt||Last==Palm)&&(Beat==Sleeve||Beat==Belt||Beat==Palm)));
            Older=Last;Last=Beat;++Count;Started=true;
            Age-=Duration+Quiet;
            Duration=Stream.FRandRange(2.2f,4.15f)+(Beat==Weight?.9f:0.f);
            Quiet=Stream.FRandRange(1.2f,4.6f);
            Level=Stream.FRandRange(.80f,1.f);
            Tempo=Stream.FRandRange(.67f,1.09f);
            Pose.Side=Stream.FRand()<.5f?-1:1;
            Pose.Gesture=Beat;
        }
        // An arm action need not change the supporting leg. Rest on a hip,
        // return towards centre or transfer weight independently of the arms.
        ShiftTime+=Dt;
        if(ShiftTime>=Stance)
        {
            ShiftTime-=Stance;
            StartShift=EndShift;
            const float Other=StartShift>0?-1.f:1.f;
            EndShift=FMath::Abs(StartShift)>1.8f&&Balance.FRand()<.57f?
                Balance.FRandRange(-.68f,.68f):Other*Balance.FRandRange(1.48f,3.12f);
            Transfer=Balance.FRandRange(.96f,2.25f);
            Stance=Transfer+Balance.FRandRange(1.45f,6.7f);
        }
        const float P=Duration>0 ? Age/Duration : 1.f;
        auto Envelope=[P](float Begin,float At,float Until,float End)
        {
            return Ease((P-Begin)/(At-Begin))*Ease((End-P)/(End-Until));
        };
        const float A=Level*Envelope(.01f,.23f,.59f,.95f);
        const float B=Level*Envelope(.07f,.36f,.67f,1.f);
        const float S=float(Pose.Side);
        const float H=Last==Listen?.68f:Last==Weight?.30f:Last==Sleeve?-.24f:.19f;
        const float Down=Last==LookDown?.43f:Last==Palm?.31f:Last==Belt?.20f:Last==Sleeve?.14f:.035f;
        const float Breath=FMath::Sin(1.47f*Clock+.32f*FMath::Sin(.78f*Clock));
        Pose.Rate=FMath::Lerp(Pose.Rate,Tempo,1.f-FMath::Exp(-1.2f*Dt));
        Pose.Shift=FMath::Lerp(StartShift,EndShift,Ease(ShiftTime/Transfer));
        Pose.Chest=S*B*(Last==Listen?.235f:Last==Sleeve?-.10f:.083f);
        Pose.Gaze=S*H*A+.035f*FMath::Sin(Clock*.85f)
            -FMath::Clamp(YawDelta*.008f,-.30f,.30f);
        Pose.Pitch=-Down*A+.013f*Breath;
        Pose.Lean=.014f*Breath-.22f*Down*B;
        Pose.Roll=.011f*Pose.Shift+S*(Last==Shoulder?.065f:.017f)*B;
        Pose.Lift=Last==Shoulder?.18f*A:.022f*B;
        Pose.Reach=(Last==Sleeve||Last==Palm||Last==Belt)?Envelope(.05f,.32f,.64f,.98f):0;
        Pose.Stroke=Ease((P-.34f)/.25f);
        return Started;
    }
};
