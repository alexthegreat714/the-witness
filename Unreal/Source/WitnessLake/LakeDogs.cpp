#include "LakeDogs.h"
#include "LakeScene.h"
#include "LakeSound.h"
#include "Townsfolk.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Dom/JsonObject.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

namespace
{
    // The jackal's joints, as in LakeErrandPlay.cpp and Tools/dog_kit.py.
    constexpr float Tall=.335f,Arm=19,Thigh=-25,Side=5.5f,Near=5500,Drawn=9000;const FVector Neck(25,0,40),Tail(-33,0,39);
    const TCHAR* const Coats[]={TEXT("Dog"),TEXT("DogPied"),TEXT("DogDark")};
    const TCHAR* const Names[]={TEXT("Body"),TEXT("Neck"),TEXT("Tail"),TEXT("Arm"),TEXT("Shin"),TEXT("Thigh"),TEXT("Hock")};
    constexpr int32 Each=UE_ARRAY_COUNT(Names);
    /** How it holds itself. The second of a pair is the leg on the side it lies on. */
    struct FHold{float Pitch,Roll,Up,Across,Neck,Tail,Arm[2],Shin[2],Thigh[2],Hock[2];};
    const FHold Stands={0,0,0,0,0,0,{0,0},{0,0},{0,0},{0,0}},Lies={0,0,-25,0,6,-95,{80,84},{4,-2},{80,80},{8,8}},Sleeps={0,-84,1.8f,30,-24,-60,{12,35},{-25,-12},{-8,20},{-14,-25}},Sits={38,0,-5,0,-34,-120,{-38,-38},{2,2},{46,46},{8,8}};
    FHold Between(const FHold& A,const FHold& B,float T)
    {
        FHold R;const float *P=&A.Pitch,*Q=&B.Pitch;float* O=&R.Pitch;static_assert(sizeof(FHold)==14*sizeof(float));for(int32 I=0;I<14;++I)O[I]=FMath::Lerp(P[I],Q[I],T);return R;
    }
}
void FLakeDogs::Read(UWorld& World)
{
    bRead=true;FString Text;TSharedPtr<FJsonValue> All;
    if(!FFileHelper::LoadFileToString(Text,*(FPaths::ProjectContentDir()/TEXT("Town/dogs.json")))||!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text),All)){UE_LOG(LogTemp,Error,TEXT("TOWN the dogs are not in this build"));return;}
    AActor* Of=World.SpawnActor<AActor>();USceneComponent* Root=NewObject<USceneComponent>(Of);Root->SetMobility(EComponentMobility::Movable);Of->SetRootComponent(Root);Root->RegisterComponent();
    for(const TCHAR* Coat:Coats)for(const TCHAR* Part:Names)
    {
        UInstancedStaticMeshComponent* C=NewObject<UInstancedStaticMeshComponent>(Of);C->SetMobility(EComponentMobility::Movable);C->SetStaticMesh(LakeKit(*(FString(Coat)+Part)));C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        C->bAffectDistanceFieldLighting=false;C->bAffectDynamicIndirectLighting=false;C->SetCullDistances(Drawn-1500,Drawn);C->SetNumCustomDataFloats(1);C->SetupAttachment(Root);C->RegisterComponent();C->CheckPSOPrecachingAndBoostPriority(EPSOPrecachePriority::Highest);C->SetVisibility(false);Parts.Add(C);
    }
    int32 Many[UE_ARRAY_COUNT(Coats)]={};
    for(const auto& V:All->AsArray())
    {
        const auto& O=V->AsObject();FDog& D=Dogs.AddDefaulted_GetRef();D.Coat=O->GetIntegerField(TEXT("coat"));D.Id=Many[D.Coat]++;D.Size=O->GetNumberField(TEXT("size"));D.Rhythm=Chance.FRandRange(0,2*PI);
        for(const auto& Q:O->GetArrayField(TEXT("stops"))){const auto& N=Q->AsArray();D.Stops.Add({FVector(N[0]->AsNumber(),N[1]->AsNumber(),N[2]->AsNumber()),float(N[3]->AsNumber())});}
        for(const auto& Q:O->GetArrayField(TEXT("ways"))){auto& W=D.Ways.AddDefaulted_GetRef();for(const auto& P:Q->AsArray())W.Add(FVector2D(P->AsArray()[0]->AsNumber(),P->AsArray()[1]->AsNumber()));}
        D.Stop=Chance.RandHelper(D.Stops.Num());Settle(D,true);D.Rest*=Chance.FRand();
    }
    for(int32 K=0;K<UE_ARRAY_COUNT(Coats);++K)for(int32 P=0;P<Each;++P){const int32 N=Many[K]*(P<3?1:2);TArray<FTransform> T;T.Init(FTransform(FQuat::Identity,FVector(0,0,-100000)),N);Parts[K*Each+P]->AddInstances(T,false,true);for(int32 I=0;I<N;++I)Parts[K*Each+P]->SetCustomDataValue(I,0,.1f);}
    UE_LOG(LogTemp,Display,TEXT("TOWN %d dogs in the lanes"),Dogs.Num());
}
void FLakeDogs::Ground(UWorld& World,FDog& D) const
{
    const FRotator Way(0,D.Yaw,0);float Z[4];const FVector2D Off[]={{24,0},{-28,0},{0,24},{0,-24}};
    for(int32 I=0;I<4;++I){const FVector P=D.At+Way.RotateVector(FVector(Off[I]*D.Size,0));FHitResult Hit;Z[I]=World.LineTraceSingleByChannel(Hit,P+FVector(0,0,70),P-FVector(0,0,170),ECC_Visibility)&&!Hit.bStartPenetrating?Hit.ImpactPoint.Z:D.At.Z;}
    D.At.Z=(Z[0]*28+Z[1]*24)/52;D.Pitch=FMath::Clamp(FMath::RadiansToDegrees(FMath::Atan2(Z[0]-Z[1],52*D.Size)),-32.f,32.f);D.Roll=FMath::Clamp(FMath::RadiansToDegrees(FMath::Atan2(Z[3]-Z[2],48*D.Size)),-32.f,32.f);
}
void FLakeDogs::Settle(FDog& D,bool bAtOnce)
{
    // By day it mostly sleeps, at night it is more often up.
    const bool bNight=Hour<5||Hour>20;const float What=Chance.FRand();D.bGoes=D.bHurries=false;D.ToSits=D.ToDown=D.ToLow=0;
    if(What<(bNight?.18f:.42f))D.ToDown=2;else if(What<.70f)D.ToDown=1;else if(What<.88f)D.ToSits=1;else D.ToLow=1;
    D.Rest=D.ToDown>0?Chance.FRandRange(60,170):Chance.FRandRange(12,38);
    if(bAtOnce){const FStop& S=D.Stops[D.Stop];D.At=S.At;D.Yaw=S.Yaw;D.Pace=0;D.Down=D.ToDown;D.Sits=D.ToSits;D.Low=D.ToLow;}
}
void FLakeDogs::Live(UWorld& World,FDog& D,const FVector& Eye,float Dt)
{
    const FVector Off=Eye-D.At;const double Close=Off.Size2D();const bool bLevel=FMath::Abs(Off.Z)<400,bHot=bLevel&&Close<(D.bHurries?330:165);
    D.Rest-=Dt;if(bLevel&&Close<330&&D.ToDown>1)D.ToDown=1;
    if(!D.bGoes&&(D.Rest<0||bHot)){D.bGoes=true;D.bHurries=bHot;D.Step=1;D.ToDown=D.ToSits=D.ToLow=0;}
    if(!bHot&&Close>420)D.bHurries=false;
    float Want=0;
    if(D.bGoes&&D.Down<.05f&&D.Sits<.05f)
    {
        const TArray<FVector2D>& W=D.Ways[D.Stop];while(D.Step<W.Num()&&FVector2D::Distance(W[D.Step],FVector2D(D.At))<(D.Step+1<W.Num()?34:9))++D.Step;
        if(D.Step>=W.Num()){D.Stop=(D.Stop+1)%D.Stops.Num();Settle(D,false);D.Turns=D.Stops[D.Stop].Yaw;}
        else
        {
            const FVector2D Gap=W[D.Step]-FVector2D(D.At);const float Turn=FMath::FindDeltaAngleDegrees(D.Yaw,FMath::RadiansToDegrees(FMath::Atan2(Gap.Y,Gap.X))),Quick=D.bHurries?250.f:105+22*FMath::Sin(D.Rhythm*5);
            D.Yaw+=FMath::Clamp(Turn,-Quick*1.9f*Dt,Quick*1.9f*Dt);Want=Quick*FMath::Clamp(1.2f-FMath::Abs(Turn)/75,0.f,1.f);
            // Not through him.
            const FVector H=FRotator(0,D.Yaw,0).Vector();if(bLevel&&Close<130&&(Off.GetSafeNormal2D()|H)>.5)Want=0;
        }
    }
    else if(!D.bGoes&&D.Down<.05f&&D.Sits<.05f&&D.ToDown+D.ToSits>0){const float Turn=FMath::FindDeltaAngleDegrees(D.Yaw,D.Turns),By=FMath::Clamp(Turn,-120*Dt,120*Dt);D.Yaw+=By;Ground(World,D);D.Stride+=FMath::Abs(By)*.05f;if(FMath::Abs(Turn)>4)Want=.1f;}
    D.Pace=FMath::FInterpTo(D.Pace,Want,Dt,6);
    if(D.Pace>2){D.At+=FRotator(0,D.Yaw,0).Vector()*D.Pace*Dt;D.Stride+=D.Pace*Dt/((D.Pace>170?92:58)*D.Size)*2*PI;Ground(World,D);}
    if(Want<=0)
    {
        D.Down=FMath::FInterpConstantTo(D.Down,D.ToDown,Dt,D.bHurries?3.f:.9f);D.Sits=FMath::FInterpConstantTo(D.Sits,D.ToSits,Dt,D.bHurries?3.f:1.2f);
    }
    D.Low=FMath::FInterpTo(D.Low,D.Pace>20?.15f*D.ToLow:D.ToLow,Dt,2);
    // It looks up at him who comes near, unless it is asleep.
    float Aim=18*FMath::Sin(Clock*.31f+D.Rhythm)+9*FMath::Sin(Clock*.83f+2*D.Rhythm);if(bLevel&&Close<650&&!D.bGoes)Aim=FMath::Clamp(FMath::FindDeltaAngleDegrees(D.Yaw,FMath::RadiansToDegrees(FMath::Atan2(Off.Y,Off.X))),-62.f,62.f);
    D.Turns=D.bGoes?FMath::FInterpTo(FMath::Abs(D.Turns)>70?0:D.Turns,0.f,Dt,4):D.Down<.05f&&D.Sits<.05f&&D.ToDown+D.ToSits>0?D.Turns:FMath::FInterpTo(FMath::Clamp(D.Turns,-70.f,70.f),Aim,Dt,2.6f);
}
void FLakeDogs::Pose(FDog& D)
{
    const float R=D.Rhythm,Ease=FMath::Min(D.Down,1.f);FHold H=D.Down>1?Between(Lies,Sleeps,FMath::SmoothStep(0.f,1.f,D.Down-1)):Between(Stands,Lies,FMath::SmoothStep(0.f,1.f,Ease));if(D.Sits>0)H=Between(H,Sits,FMath::SmoothStep(0.f,1.f,D.Sits));
    const float Breath=1+.012f*FMath::Sin(Clock*(D.Down>1.5f?1.7f:2.6f)+R),Swing=(D.Pace>170?31:21)*FMath::Min(1.f,D.Pace/45),Asleep=FMath::Clamp(D.Down-1,0.f,1.f);
    const FQuat Ground_=FQuat(FRotator(D.Pitch*(1-D.Sits),D.Yaw,D.Roll*Ease)),Turn=Ground_*FQuat(FRotator(H.Pitch,0,0))*FQuat(FRotator(0,0,H.Roll));const FTransform Body(Turn,D.At+Ground_.RotateVector(FVector(0,H.Across,H.Up)*D.Size),FVector(D.Size)*FVector(1,Breath,Breath));
    const auto Put=[&](int32 Part,int32 Id,const FTransform& T){Parts[D.Coat*Each+Part]->UpdateInstanceTransform(Id,T,true,false,true);Moved.Add(D.Coat*Each+Part);};
    const float Aim=D.bGoes||D.Down<.05f&&D.Sits<.05f&&D.ToDown+D.ToSits>0?0:D.Turns*(1-Asleep),Nose=FMath::Sin(Clock*5.1f+R);
    Put(0,D.Id,Body);
    Put(1,D.Id,FTransform(FQuat(FRotator(H.Neck+(-58+4*Nose)*D.Low+(1-Asleep)*(2.5f*FMath::Sin(Clock*.7f+R)+(D.Pace>20?2.5f*FMath::Sin(2*D.Stride):0)),0,0))*FQuat(FRotator(0,Aim,0)),Neck)*Body);
    // The tail wags when it is up and looks at him, and as it goes.
    const float Wag=(1-Asleep)*(FMath::Abs(Aim)>25||D.Pace>20?14:3)*FMath::Sin(Clock*(D.Pace>20?7.f:4.3f)+R);Put(2,D.Id,FTransform(FQuat(FRotator(H.Tail,0,0))*FQuat(FRotator(0,0,Wag)),Tail)*Body);
    for(int32 S=0;S<2;++S)
    {
        const float Y=(S?1:-1)*Side,F=D.Stride+S*PI+(D.Pace>170?PI:.5f*PI),B=D.Stride+S*PI;const int32 Q=S?0:1;const float Droop=(S?13:-7)*Asleep;const auto Fold=[&](float A){return Swing*1.7f*FMath::Max(0.f,FMath::Cos(A));};
        const FTransform Fore(FRotator(H.Arm[Q]+Swing*FMath::Sin(F),0,Droop),FVector(Arm,Y,87*Tall)),Hind(FRotator(H.Thigh[Q]+Swing*.9f*FMath::Sin(B),0,Droop),FVector(Thigh,Y,98*Tall));
        Put(3,D.Id*2+S,Fore*Body);Put(4,D.Id*2+S,FTransform(FRotator(H.Shin[Q]-Fold(F),0,0),FVector(1.4f,0,-42)*Tall)*Fore*Body);
        Put(5,D.Id*2+S,Hind*Body);Put(6,D.Id*2+S,FTransform(FRotator(H.Hock[Q]+Fold(B)*.7f,0,0),FVector(-10.5f,0,-45.5f)*Tall)*Hind*Body);
    }
}
void FLakeDogs::Tick(UWorld& World,const FVector& Eye,float Dt)
{
    Clock+=Dt;const ATownDay* Day=nullptr;for(TActorIterator<ATownDay> It(&World);It;++It){Day=*It;break;}
    if(!Day){if(bHere){bHere=false;for(auto& C:Parts)if(C.IsValid())C->SetVisibility(false);}return;}
    Hour=Day->TimeOfDay();if(!bRead)Read(World);if(!Dogs.Num())return;
    if(!bHere){bHere=true;for(auto& C:Parts)if(C.IsValid())C->SetVisibility(true);}
    const bool bLook=(Look-=Dt)<=0;if(bLook)Look=.5f;
    for(FDog& D:Dogs)
    {
        const double Far=FVector::Dist2D(D.At,Eye);
        if(Far>Near+(D.bNear?600:0))
        {
            // Out of sight it is at one of its places, and every so often at the next.
            if(D.bNear&&Far>Near+600){D.bNear=false;}
            if(bLook&&(D.Rest-=.5f)<0&&Far>Drawn){D.Stop=(D.Stop+1)%D.Stops.Num();Settle(D,true);}
            continue;
        }
        if(!D.bNear){D.bNear=true;if(!D.bGoes)Ground(World,D);Pose(D);}
        Live(World,D,Eye,Dt);Pose(D);
    }
    if((Bark-=Dt)<0)
    {
        const bool bNight=Hour<5||Hour>19.5f;const FDog* By=nullptr;double Best=12000;for(const FDog& D:Dogs)if(D.Down<1.5f){const double Far=FVector::Dist(D.At,Eye)*Chance.FRandRange(.6f,1.4f);if(Far<Best&&Far>200){Best=Far;By=&D;}}
        if(By)LakeHear(&World,TEXT("Dog"),By->At+FVector(0,0,50),bNight?.8f:.6f);
        if(Answers>0){--Answers;Bark=Chance.FRandRange(1.1f,4.5f);}else{Answers=bNight?Chance.RandRange(0,3):Chance.RandRange(0,1);Bark=bNight?Chance.FRandRange(25,80):Chance.FRandRange(70,200);}
    }
    for(const int32 I:Moved)if(Parts[I].IsValid())Parts[I]->MarkRenderInstancesDirty();Moved.Reset();
}
