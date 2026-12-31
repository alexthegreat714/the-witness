#include "LakeTravelers.h"
#include "LakeScene.h"
#include "Townsfolk.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Dom/JsonObject.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

namespace
{
    constexpr float Gap=3,Pace=1.05f,Rests=35,Dawn=6.2f,Dusk=18.1f;          // metres between the points of a way, metres a second, and how long a party stays in a town, in metres it would have gone
    const TCHAR* const People[2][2][2]={{{TEXT("Cook"),TEXT("Villager")},{TEXT("Widow"),TEXT("Neighbor")}},{{TEXT("Clerk"),TEXT("Villager")},{TEXT("Salter"),TEXT("Elder")}}};
    UStaticMeshComponent* Hang(AActor* Of,USceneComponent* On,const TCHAR* Piece)
    {
        UStaticMeshComponent* C=NewObject<UStaticMeshComponent>(Of);C->SetMobility(EComponentMobility::Movable);C->SetStaticMesh(LakeKit(Piece));C->SetCollisionEnabled(ECollisionEnabled::NoCollision);C->SetupAttachment(On);C->RegisterComponent();C->SetVisibility(false);return C;
    }
}
void FLakeTravelers::Read()
{
    bRead=true;FString Text;TSharedPtr<FJsonValue> All;
    if(!FFileHelper::LoadFileToString(Text,*(FPaths::ProjectContentDir()/TEXT("Town/travels.json")))||!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text),All)){UE_LOG(LogTemp,Error,TEXT("TOWN the travelers are not in this build"));return;}
    FRandomStream R(6011);
    for(const auto& V:All->AsArray())
    {
        const auto& O=V->AsObject();const int32 I=Ways.Num(),Many=O->GetIntegerField(TEXT("many"));FWay& W=Ways.AddDefaulted_GetRef();
        for(const auto& Q:O->GetArrayField(TEXT("way")))W.At.Add(FVector2D(Q->AsArray()[0]->AsNumber(),Q->AsArray()[1]->AsNumber()));
        W.Long=(W.At.Num()-1)*Gap;W.Aside=O->GetNumberField(TEXT("wide"))*22;W.bKeeps=O->GetBoolField(TEXT("keeps"));
        for(int32 K=0;K<Many;++K){FParty& P=Parties.AddDefaulted_GetRef();P.Way=I;P.Kind=R.RandRange(0,2);P.From=(K+R.FRandRange(-.2f,.2f))*2*(W.Long+Rests)/Many;}
    }
    UE_LOG(LogTemp,Display,TEXT("TOWN %d parties travel on %d stretches of road"),Parties.Num(),Ways.Num());
}
bool FLakeTravelers::Along(const FParty& P,float& S,float& Dir) const
{
    const FWay& W=Ways[P.Way];if(bSabbath&&W.bKeeps||Hour<Dawn||Hour>Dusk)return false;
    const float Leg=W.Long+Rests;float U=FMath::Fmod(P.From+Hour*120*Pace-P.Held,2*Leg);if(U<0)U+=2*Leg;
    Dir=U<Leg?1:-1;U=U<Leg?U:U-Leg;S=Dir>0?U:W.Long-U;return U<W.Long;
}
FVector2D FLakeTravelers::Point(const FWay& W,float S,float Dir,float* Yaw) const
{
    const auto On=[&](float A){A=FMath::Clamp(A/Gap,0.f,W.At.Num()-1.001f);const int32 I=int32(A);return FMath::Lerp(W.At[I],W.At[I+1],A-I);};
    const FVector2D T=((On(S+2.5f)-On(S-2.5f))*Dir).GetSafeNormal();if(Yaw)*Yaw=FMath::RadiansToDegrees(FMath::Atan2(T.Y,T.X));
    return On(S)+FVector2D(-T.Y,T.X)*W.Aside;
}
void FLakeTravelers::Make(UWorld& World,FSlot& L,int32 I)
{
    L.bMade=true;if(!Of.IsValid()){AActor* A=World.SpawnActor<AActor>();USceneComponent* Root=NewObject<USceneComponent>(A);Root->SetMobility(EComponentMobility::Movable);A->SetRootComponent(Root);Root->RegisterComponent();Of=A;}
    for(int32 K=0;K<2;++K)if(L.Who[K].Make(&World,People[I][K][0],People[I][K][1]))L.Who[K].Hide(true);
    LakeSteed(L.Ass,Of.Get(),true);if(!L.Ass.Root.IsValid())return;
    L.Pack[0]=Hang(Of.Get(),L.Ass.Root.Get(),TEXT("DonkeyLoad"));L.Pack[1]=Hang(Of.Get(),L.Ass.Root.Get(),TEXT("DonkeyPots"));L.Rope=Hang(Of.Get(),Of->GetRootComponent(),TEXT("TowLine"));L.Ass.Root->SetVisibility(false,true);
}
void FLakeTravelers::Drop(FSlot& L)
{
    L.Party=-1;for(FLakePerson& P:L.Who)P.Hide(true);if(L.Ass.Root.IsValid())L.Ass.Root->SetVisibility(false,true);if(L.Rope.IsValid())L.Rope->SetVisibility(false);
}
void FLakeTravelers::Go(UWorld& World,FSlot& L,const FVector& Eye,float Dt,bool bPlace)
{
    FParty& P=Parties[L.Party];const FWay& W=Ways[P.Way];float S=0,Dir=1;if(!Along(P,S,Dir)){Drop(L);return;}
    // They do not walk through him, nor out of sight before his eyes where the road comes into a town.
    const float Left=Dir>0?W.Long-S:S;const FVector2D Me(Eye),Lead=Point(W,S,Dir);const bool bBeast=P.Kind<2;const float Back[]={0,bBeast?4.1f:1.3f};
    const FVector2D Ahead=Point(W,S+Dir*1.1f,Dir),Mid=Point(W,S-Dir*1.4f,Dir);
    const bool bStops=FVector2D::Distance(Me,Ahead)<150||bBeast&&FVector2D::Distance(Me,Mid)<120||Left<2.5f&&FVector2D::Distance(Me,Lead)<4500;if(bStops)P.Held+=Dt*Pace;
    const auto Floor=[&](FVector2D At,float Z){FHitResult Hit;return World.LineTraceSingleByChannel(Hit,FVector(At,Z+150),FVector(At,Z-350),ECC_Visibility)&&!Hit.bStartPenetrating?float(Hit.ImpactPoint.Z):Z;};
    if(bPlace){FHitResult Hit;if(!World.LineTraceSingleByChannel(Hit,FVector(Lead,30000),FVector(Lead,-500),ECC_Visibility)){Drop(L);return;}L.Z=Hit.ImpactPoint.Z;}
    for(int32 K=0;K<2;++K)
    {
        FLakePerson& Q=L.Who[K];if(!Q.Actor.IsValid())continue;float Yaw=0;const float At=S-Dir*Back[K];
        if(bPlace){const FVector2D To=Point(W,At,Dir,&Yaw);Q.Hide(false);Q.Doing=NAME_None;Q.Act(TEXT("Idle"));Q.Stand(FVector(To,Floor(To,L.Z)),Yaw);continue;}
        const FVector2D To=Point(W,At+Dir*.8f,Dir);const double Off=FVector2D::Distance(To,FVector2D(Q.Feet()));
        if(bStops&&Off<130){Q.Act(TEXT("Idle"));if(FVector2D::Distance(Me,FVector2D(Q.Feet()))<500)Q.Face(Eye,Dt);}else Q.Go(FVector(To,Q.Feet().Z),FMath::Clamp(float(Off)/80,.2f,1.7f)*Pace*100,Dt,5);
    }
    if(L.Ass.Root.IsValid())
    {
        USceneComponent* R=L.Ass.Root.Get();
        if(bPlace){R->SetVisibility(bBeast,true);for(int32 K=0;K<2;++K)if(L.Pack[K].IsValid())L.Pack[K]->SetVisibility(bBeast&&K==P.Kind);if(L.Rope.IsValid())L.Rope->SetVisibility(bBeast);}
        if(bBeast)
        {
            float Yaw=0;const FVector2D To=Point(W,S-Dir*2.2f,Dir,&Yaw);const FVector F=FRotator(0,Yaw,0).Vector();if(bPlace)L.Yaw=Yaw;else L.Yaw+=FMath::Clamp(FMath::FindDeltaAngleDegrees(L.Yaw,Yaw),-90*Dt,90*Dt);
            const float Now=bPlace?L.Z:R->GetComponentLocation().Z,Fore=Floor(To+FVector2D(F)*35,Now),Hind=Floor(To-FVector2D(F)*46,Now),Z=bPlace?(Fore+Hind)/2:FMath::FInterpTo(Now,(Fore+Hind)/2,Dt,9);
            R->SetWorldLocationAndRotation(FVector(To,Z),FRotator(FMath::Clamp(FMath::RadiansToDegrees(FMath::Atan2(Fore-Hind,81.f)),-20.f,20.f),L.Yaw,0));
            L.Ass.Pace=FMath::FInterpTo(L.Ass.Pace,bStops?0:Pace*100,Dt,4);L.Ass.Gait(Dt,Clock,.80f);
            if(L.Rope.IsValid()&&L.Who[0].Body.IsValid()&&L.Ass.Neck.IsValid())
            {
                const FVector A=L.Ass.Neck->GetComponentTransform().TransformPosition(FVector(56,0,16)),Run=L.Who[0].Body->GetSocketLocation(TEXT("hand_l"))-A;
                L.Rope->SetWorldLocationAndRotation(A,Run.Rotation());L.Rope->SetWorldScale3D(FVector(Run.Size()/100,.42f,.42f));
            }
        }
    }
    L.Was=Lead;L.bHalts=bStops;
}
void FLakeTravelers::Tick(UWorld& World,const FVector& Eye,float Dt)
{
    Clock+=Dt;const ATownDay* Day=nullptr;for(TActorIterator<ATownDay> It(&World);It;++It){Day=*It;break;}
    if(!Day){for(FSlot& L:Slots)if(L.Party>=0)Drop(L);return;}
    if(!bRead)Read();
    Hour=Day->TimeOfDay();if((Look-=Dt)<=0)
    {
        Look=.5f;const bool bCame=FVector2D::Distance(Seen,FVector2D(Eye))>3000;Seen=FVector2D(Eye);for(TActorIterator<ATownsfolk> It(&World);It;++It){bSabbath=It->Sabbath();break;}
        // The nearest that nobody has yet takes the first free place, a little way off so that it is not seen to come from nowhere.
        for(int32 I=0;I<Parties.Num();++I)
        {
            float S=0,Dir=1;if(Slots[0].Party==I||Slots[1].Party==I||!Along(Parties[I],S,Dir))continue;const double D=FVector2D::Distance(Point(Ways[Parties[I].Way],S,Dir),FVector2D(Eye));
            if(D>14000||D<2600&&!bCame)continue;FSlot* L=Slots[0].Party<0?&Slots[0]:Slots[1].Party<0?&Slots[1]:nullptr;if(!L)break;
            if(!L->bMade)Make(World,*L,int32(L-Slots));L->Party=I;Go(World,*L,Eye,Dt,true);if(L->Party==I)UE_LOG(LogTemp,Display,TEXT("TOWN party %d is on the road %.0f m off at %.1f"),I,D/100,Hour);break;
        }
    }
    for(FSlot& L:Slots)if(L.Party>=0)
    {
        float S=0,Dir=1;const FParty& P=Parties[L.Party];if(!Along(P,S,Dir)||FVector2D::Distance(L.Was,FVector2D(Eye))>16500){Drop(L);continue;}
        Go(World,L,Eye,Dt,FVector2D::Distance(Point(Ways[P.Way],S,Dir),L.Was)>900);
    }
}
