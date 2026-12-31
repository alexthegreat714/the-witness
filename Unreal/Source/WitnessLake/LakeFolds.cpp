#include "LakeFolds.h"
#include "LakeBirds.h"
#include "LakeDogs.h"
#include "LakeFields.h"
#include "LakeFishers.h"
#include "LakeFlocks.h"
#include "LakeHens.h"
#include "LakeLamps.h"
#include "LakeMission.h"
#include "LakeSeason.h"
#include "LakeSmoke.h"
#include "LakeTravelers.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Misc/App.h"
#include "UObject/UObjectIterator.h"

struct FLakeLife
{
    FLakeBirds Birds;FLakeDogs Dogs;FLakeFields Fields;FLakeFishers Fishers;FLakeFlocks Flocks;FLakeHens Hens;FLakeLamps Lamps;FLakeSeason Season;FLakeSmoke Smoke;FLakeTravelers Travelers;
    void Tick(UWorld& World,const FVector& Eye,float Dt){Birds.Tick(World,Eye,Dt);Dogs.Tick(World,Eye,Dt);Flocks.Tick(World,Eye,Dt);Fishers.Tick(World,Eye,Dt);Hens.Tick(World,Eye,Dt);Lamps.Tick(World,Eye,Dt);Season.Tick(World,Dt);Fields.Tick(World,Eye,Dt,Season.Summer());Smoke.Tick(World,Eye,Dt);Travelers.Tick(World,Eye,Dt);}
};
namespace
{
    // How tall its legs are beside a horse's, and where they and its neck and tail are set on. Tools/beast_kit.py has the same numbers.
    struct FKind{const TCHAR* Name;float Tall,Arm,Thigh,Side;FVector Neck,Tail;float Bows;};
    const FKind Kinds[]={{TEXT("Sheep"),.46f,20,-27,10,{30,0,60},{-40,0,58},64},{TEXT("Goat"),.53f,20,-27,8,{30,0,66},{-38,0,66},80},{TEXT("Donkey"),.80f,35.2f,-46.4f,12,{41.6,0,94.4},{-63.2,0,89.6},52}};
    const TCHAR* const Names[]={TEXT("Body"),TEXT("Neck"),TEXT("Tail"),TEXT("Arm"),TEXT("Shin"),TEXT("Thigh"),TEXT("Hock")};
    constexpr int32 Each=UE_ARRAY_COUNT(Names);
    constexpr float Near=4500;
}
TStatId ULakeFolds::GetStatId() const {RETURN_QUICK_DECLARE_CYCLE_STAT(ULakeFolds,STATGROUP_Tickables);}
void ULakeFolds::Fill(UStaticMesh* Pen)
{
    TArray<FTransform> Pens;
    for(TObjectIterator<UInstancedStaticMeshComponent> It;It;++It)if(It->GetWorld()==GetWorld()&&It->GetStaticMesh()==Pen)for(int32 I=0;I<It->GetInstanceCount();++I){FTransform T;if(It->GetInstanceTransform(I,T,true))Pens.Add(T);}
    if(!Pens.Num())return;
    AActor* Of=GetWorld()->SpawnActor<AActor>();USceneComponent* Root=NewObject<USceneComponent>(Of);Root->SetMobility(EComponentMobility::Movable);Of->SetRootComponent(Root);Root->RegisterComponent();
    for(const FKind& K:Kinds)for(const TCHAR* Part:Names)
    {
        UInstancedStaticMeshComponent* C=NewObject<UInstancedStaticMeshComponent>(Of);C->SetMobility(EComponentMobility::Movable);C->SetStaticMesh(LakeKit(*(FString(K.Name)+Part)));C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        C->bAffectDistanceFieldLighting=false;C->bAffectDynamicIndirectLighting=false;C->SetCullDistances(6500,8000);C->SetNumCustomDataFloats(1);C->SetupAttachment(Root);C->RegisterComponent();C->CheckPSOPrecachingAndBoostPriority(EPSOPrecachePriority::Highest);Parts.Add(C);
    }
    TArray<TArray<FTransform>> All;All.SetNum(Parts.Num());
    for(const FTransform& T:Pens)
    {
        const FVector Mid=T.GetLocation();FRandomStream R(FMath::FloorToInt32(Mid.X/10)*7919+FMath::FloorToInt32(Mid.Y/10)*104729);
        const auto Stand=[&](int32 Kind,FVector2D At,float Yaw,float Size)
        {
            const FKind& K=Kinds[Kind];FOne& One=Herd.AddDefaulted_GetRef();One.Kind=Kind;One.Id=All[Kind*Each].Num();One.Rhythm=R.FRandRange(0,2*PI);
            FVector P=T.TransformPosition(FVector(At,0));FHitResult Hit;if(GetWorld()->LineTraceSingleByChannel(Hit,P+FVector(0,0,70),P-FVector(0,0,110),ECC_Visibility)&&!Hit.bStartPenetrating&&FMath::Abs(Hit.ImpactPoint.Z-P.Z)<45)P.Z=Hit.ImpactPoint.Z;
            One.At=FTransform(FRotator(0,T.Rotator().Yaw+Yaw+R.FRandRange(-9,9),0),P,FVector(Size*R.FRandRange(.94f,1.05f)));
            const auto Put=[&](int32 Part,const FTransform& Is){All[Kind*Each+Part].Add(Is*One.At);};
            Put(0,FTransform::Identity);Put(1,FTransform(K.Neck));Put(2,FTransform(K.Tail));
            for(const float S:{-1.f,1.f})
            {
                const FVector Arm(K.Arm,S*K.Side,87*K.Tall),Thigh(K.Thigh,S*K.Side,98*K.Tall);
                Put(3,FTransform(Arm));Put(4,FTransform(Arm+FVector(1.4f,0,-42)*K.Tall));Put(5,FTransform(Thigh));Put(6,FTransform(Thigh+FVector(-10.5f,0,-45.5f)*K.Tall));
            }
        };
        const float What=R.FRand();if(What>.84f){Stand(2,{-8,R.FRandRange(-16,16)},R.FRand()<.5f?180:0,.95f);continue;}
        const int32 Kind=What<.46f?0:1;Stand(Kind,{-40,-48},8,1);Stand(Kind,{44,44},186,.96f);if(R.FRand()<.55f)Stand(Kind,{-78,40},70,.6f);
    }
    for(int32 I=0;I<Parts.Num();++I)Parts[I]->AddInstances(All[I],false,true);
    for(const FOne& One:Herd){const float Coat=One.Kind+FRandomStream(One.Id*104729+7).FRand();for(int32 P=0;P<Each;++P)for(int32 S=0;S<(P<3?1:2);++S)Parts[One.Kind*Each+P]->SetCustomDataValue(P<3?One.Id:One.Id*2+S,0,Coat);}
    UE_LOG(LogTemp,Display,TEXT("TOWN %d animals in %d pens"),Herd.Num(),Pens.Num());
}
void ULakeFolds::Tick(float Dt)
{
    if(!FApp::CanEverRender())return;
    const APlayerController* PC=GetWorld()->GetFirstPlayerController();if(!PC||!PC->PlayerCameraManager)return;
    const FVector Eye=PC->PlayerCameraManager->GetCameraLocation();if(!Life)Life=MakeShared<FLakeLife>();Life->Tick(*GetWorld(),Eye,Dt);
    if(!Herd.Num()){if(Tries<=0||(Wait-=Dt)>0)return;Wait=1;--Tries;if(UStaticMesh* Pen=LakeKit(TEXT("Pen")))Fill(Pen);return;}
    Clock+=Dt;TSet<int32> Moved;
    for(FOne& One:Herd)
    {
        if(FVector::DistSquared(One.At.GetLocation(),Eye)>Near*Near)continue;
        const FKind& K=Kinds[One.Kind];const float R=One.Rhythm,Look=FMath::Sin(Clock*(.43f+.07f*FMath::Cos(R))+R)+.47f*FMath::Sin(Clock*.83f+3*R);
        One.Down=FMath::FInterpTo(One.Down,1-FMath::SmoothStep(.35f,.95f,Look),Dt,2.6f);
        const FRotator Neck(-(K.Bows+2.5f*FMath::Sin(Clock*4.7f+R))*One.Down+3*FMath::Sin(Clock*.7f+R),(4+15*(1-One.Down))*FMath::Sin(Clock*.37f+2*R),0),Tail(-4,10*FMath::Sin(Clock*1.1f+R)*(1+FMath::Max(0.f,FMath::Sin(Clock*.29f+R))),0);
        Parts[One.Kind*Each+1]->UpdateInstanceTransform(One.Id,FTransform(Neck,K.Neck)*One.At,false,false,true);
        Parts[One.Kind*Each+2]->UpdateInstanceTransform(One.Id,FTransform(Tail,K.Tail)*One.At,false,false,true);
        Moved.Add(One.Kind*Each+1);Moved.Add(One.Kind*Each+2);
    }
    for(const int32 I:Moved)Parts[I]->MarkRenderInstancesDirty();
}
