// The family recognises a short rising note followed by a longer falling one.
// Local, transient audio. Two early wall returns are measured in the current lane.
#include "Sound/SoundWaveProcedural.h"
#include "Components/AudioComponent.h"

namespace LakeCall
{
    static void Sound(ALakeWalker* Caller)
    {
        UWorld* World=Caller->GetWorld();
        if(!World->GetAudioDeviceRaw())return;
        constexpr int32 Rate=24000,Count=Rate*9/10;
        TArray<int16> PCM;PCM.SetNumZeroed(Count);
        FRandomStream Breath(381);
        double Phase=0;
        float Previous=0;
        for(int32 I=0;I<Rate*72/100;++I)
        {
            const float T=float(I)/Rate;
            const bool Second=T>.252f;
            const float Local=Second?T-.276f:T,Duration=Second?.422f:.214f;
            const float U=FMath::Clamp(Local/Duration,0.f,1.f);
            const float Envelope=FMath::SmoothStep(0.f,.04f,Local)*FMath::SmoothStep(0.f,.080f,Duration-Local);
            const float Pitch=Second?1725.f+190.f*FMath::Sin(PI*U)-430.f*U*U:1260.f+506.f*FMath::SmoothStep(0.f,.81f,U);
            const float Air=Breath.FRandRange(-1.f,1.f);
            Phase+=2.*PI/Rate*(Pitch+13*Air+14*FMath::Sin(36*T));
            PCM[I]=int16(3880.f*Envelope*(.9f+.10f*FMath::Sin(24*T))*(FMath::Sin(Phase)+.065*FMath::Sin(2.*Phase)+.035*(Air-Previous)));
            Previous=Air;
        }
        const FVector Ear=Caller->GetActorLocation()+FVector(0,0,48);
        for(float Turn:{-79.f,86.f})
        {
            const FVector Ray=FRotator(0,Caller->GetControlRotation().Yaw+Turn,0).Vector();
            FHitResult Wall;
            if(!World->LineTraceSingleByChannel(Wall,Ear,Ear+Ray*1650,ECC_Visibility,
                FCollisionQueryParams(SCENE_QUERY_STAT(LakeReturns),false,Caller))||Wall.Distance<110)continue;
            const int32 Delay=FMath::RoundToInt(2.f*Wall.Distance*Rate/34300.f);
            const float Gain=.22f*FMath::Abs(FVector::DotProduct(Wall.ImpactNormal,Ray))/(1+Wall.Distance/500);
            for(int32 I=Count-1;I>Delay;--I)PCM[I]+=int16(Gain*.5f*(PCM[I-Delay]+PCM[I-Delay-1]));
        }
        auto* Wave=NewObject<USoundWaveProcedural>(Caller);
        Wave->SetSampleRate(Rate);
        Wave->NumChannels=1;
        Wave->Duration=float(Count)/Rate;
        Wave->bLooping=false;
        Wave->QueueAudio(reinterpret_cast<const uint8*>(PCM.GetData()),Count*sizeof(int16));
        if(auto* Voice=UGameplayStatics::SpawnSound2D(Caller,Wave,.82f))Voice->StopDelayed(.94f);
    }

    // Human routes are a useful starting point. Reject furniture, narrow gaps,
    // walls and abrupt drops before moving the actual animal.
    static bool Free(ALakeWalker* Owner,const FVector& A,const FVector& B)
    {
        const FVector Lift(0,0,81);
        return !Owner->GetWorld()->SweepTestByChannel(A+Lift,B+Lift,FQuat::Identity,ECC_Pawn,
            FCollisionShape::MakeCapsule(33.f,60.f),FCollisionQueryParams(SCENE_QUERY_STAT(LakeCall),false,Owner));
    }
}

void ALakeWalker::CallSteed(ATownDay* Day,float Dt,bool Whistle)
{
    if(bRiding)return;
    auto* Root=Mount->Root.Get();
    const FVector From=Root->GetComponentLocation(),Here=GetActorLocation();
    const float Range=FVector::Dist2D(From,Here);
    const double Now=GetWorld()->GetTimeSeconds();
    auto End=[&](const TCHAR* Reason)
    {
        CallPath.Reset(); Mount->Pace=0;
        Notice=Reason;NoticeLeft=1.65f;
        UE_LOG(LogTemp,Display,TEXT("LAKE call end range=%.0f %s"),Range,Reason);
    };
    if(Whistle&&Now-LastCall>2.2&&GetCharacterMovement()->IsMovingOnGround())
    {
        LastCall=Now;CallOrigin=Here;
        LakeCall::Sound(this);
        if(Range<188&&FMath::Abs(Here.Z-From.Z-88)<64&&LakeCall::Free(this,From,Here-FVector(0,0,88))){End(TEXT("R   Ride"));return;}
        if(Range>5400){End(TEXT("Too far to hear."));return;}
        // No off-map snapping. Keep the last turn outside the player's capsule.
        const FVector2D A=Day->Metres(From),B=Day->Metres(Here);
        const FLakePaths* Streets=nullptr;
        for(TActorIterator<ATownsfolk> People(GetWorld());People;++People)
            if(People->Paths.Open(A)&&People->Paths.Open(B)){Streets=&People->Paths;break;}
        if(!Streets){End(TEXT("Call from the street."));return;}
        const FVector2D Toward=(A-B).GetSafeNormal();
        CallPath.Reset();
        for(double Angle:{0.,39.,-39.,85.,-85.})
        {
            const FVector2D Finish=B+Toward.GetRotated(Angle)*1.65;
            if(!Streets->Open(Finish))continue;
            const auto BridlePath=Streets->Find(A,Finish);
            if(BridlePath.IsEmpty())continue;
            FVector Start=From;
            bool Safe=true;
            CallPath.Reset();
            for(const auto& Point:BridlePath)
            {
                const FVector LandingPoint(Day->Town(Point),Streets->Height(Point));
                if(FVector::DistSquared2D(LandingPoint,Start)<144.)continue;
                // A* begins at a cell centre. Ignore that tiny false turn.
                if(CallPath.IsEmpty()&&BridlePath.Num()>1&&FVector::DistSquared2D(LandingPoint,From)<1024.)continue;
                if(!LakeCall::Free(this,Start,LandingPoint)){Safe=false;break;}
                if(CallPath.Num())
                {
                    const FVector Prev=CallPath.Num()>1?CallPath[CallPath.Num()-2]:From;
                    if(FVector::DotProduct((Start-Prev).GetSafeNormal2D(),(LandingPoint-Start).GetSafeNormal2D())>.994&&
                       LakeCall::Free(this,Prev,LandingPoint))CallPath.Pop(EAllowShrinking::No);
                }
                CallPath.Add(LandingPoint);
                Start=LandingPoint;
            }
            if(Safe&&!CallPath.IsEmpty()&&LakeCall::Free(this,Start,Here-FVector(0,0,88)))break;
            CallPath.Reset();
        }
        if(!Calling()){End(TEXT("No clear way. Try the open lane."));return;}
        StartTrotting=Now+.72+Range/34300.;
        Mount->Pace=0;WaitingForRoom=0;bAnswer=true;
        Notice.Reset();NoticeLeft=0;
        UE_LOG(LogTemp,Display,TEXT("LAKE call sent range=%.0f points=%d"),Range,CallPath.Num());
    }
    if(!Calling()||Now<StartTrotting)return;
    if(bAnswer)
    {
        LakeHear(this,TEXT("Donkey"),From+FVector(0,0,112),.82f);
        bAnswer=false;
    }
    if(Now-LastCall>32){End(TEXT("He waits in the lane."));return;}
    if(Range<146&&FMath::Abs(Here.Z-From.Z-88)<64&&LakeCall::Free(this,From,Here-FVector(0,0,88))){End(TEXT("R   Ride"));return;}
    // A stop takes distance. Ease out of a trot into a walk and collect the
    // last few steps, especially before a sharp change of direction.
    const FVector To=CallPath[0],Delta=To-From;
    const float Yaw=Root->GetComponentRotation().Yaw;
    const float Turn=FMath::FindDeltaAngleDegrees(Yaw,float(Delta.Rotation().Yaw));
    const float GroundSpeed=FMath::Min(325.f,FMath::Sqrt(2.f*278.f*float(Delta.Size2D())));
    float Wanted=GroundSpeed*FMath::Clamp(1.13f-FMath::Abs(Turn)/85.f,0.f,1.f);
    if(Day&&Now-Day->ShowerSplashAt<1.05&&FVector::DistSquared2D(From,Day->ShowerSound)<720.*720.)
        Wanted=FMath::Min(Wanted,52.f);
    const FVector Direction=Delta.GetSafeNormal2D();
    // A person can step out after the whistle. Yield without changing the route.
    for(TActorIterator<ATownsfolk> People(GetWorld());People;++People)
        for(const FDweller& Who:People->People)if(Who.Track>=0)
        {
            const FVector Offset=Who.Now.GetLocation()-From;
            if(FMath::Abs(Offset.Z)<95&&FVector::DotProduct(Offset,Direction)>0&&
               FVector::DistSquared2D(Offset,Direction*92)<FMath::Square(72.))Wanted=0;
        }
    WaitingForRoom=Wanted==0&&FMath::Abs(Turn)<55?WaitingForRoom+Dt:0;
    if(WaitingForRoom>3){End(TEXT("He waits for a gap."));return;}
    const float Step=FMath::Min(Dt,.1f);
    Mount->Pace=FMath::FInterpConstantTo(Mount->Pace,Wanted,Step,Wanted>Mount->Pace?176.f:336.f);
    const float Bearing=FMath::FixedTurn(Yaw,float(Delta.Rotation().Yaw),Step*(130.f-.15f*Mount->Pace));
    FVector LandingPoint=From+Direction*FMath::Min(double(Step*Mount->Pace),Delta.Size2D());
    FHitResult Ground;
    if(!GetWorld()->LineTraceSingleByChannel(Ground,LandingPoint+FVector(0,0,43),LandingPoint-FVector(0,0,62),ECC_Pawn,
        FCollisionQueryParams(SCENE_QUERY_STAT(LakeSteedFeet),false,this))||Ground.ImpactNormal.Z<.77||Ground.ImpactPoint.Z< -18)
        {End(TEXT("He checks his step."));return;}
    LandingPoint.Z=Ground.ImpactPoint.Z;
    const float Incline=FMath::RadiansToDegrees(FMath::Asin(FMath::Clamp(float(-FVector::DotProduct(Ground.ImpactNormal,Direction)),-.32f,.32f)));
    Root->SetWorldLocationAndRotation(LandingPoint,FRotator(FMath::FInterpTo(float(Root->GetComponentRotation().Pitch),Incline,Step,6.f),Bearing,0));
    if(FVector::DistSquared2D(To,LandingPoint)<FMath::Square(9.))CallPath.RemoveAt(0,1,EAllowShrinking::No);
    if(!Calling())End(FVector::DistSquared(Here,LandingPoint)<FMath::Square(242.)&&LakeCall::Free(this,LandingPoint,Here-FVector(0,0,88))?TEXT("R   Ride"):TEXT("He waits where you called."));
}
