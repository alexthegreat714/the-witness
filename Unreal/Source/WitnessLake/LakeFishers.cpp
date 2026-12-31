#include "LakeFishers.h"
#include "LakeMission.h"
#include "Townsfolk.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Dom/JsonObject.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

namespace
{
    const TCHAR* const Names[]={TEXT("BoatMoored"),TEXT("BoatFire"),TEXT("BoatMen"),TEXT("BoatFlame")};
    enum{Hull,Pole,Men,Flame,Each};
    const FVector Basket(402,0,222);           // where the fire is in the boat, as in Tools/fire_kit.py
    constexpr float Goes=18.7f,Back=4.2f,Near=50000;
}
void FLakeFishers::Read(UWorld& World)
{
    Tries=0;FString Text;TSharedPtr<FJsonValue> All;
    if(!FFileHelper::LoadFileToString(Text,*(FPaths::ProjectContentDir()/TEXT("Town/fishers.json")))||!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text),All)){UE_LOG(LogTemp,Error,TEXT("TOWN the night boats are not in this build"));return;}
    FRandomStream R(611);
    for(const auto& V:All->AsArray())
    {
        const auto& P=V->AsArray();FBoat& B=Boats.AddDefaulted_GetRef();B.Home=FVector2D(P[0]->AsNumber(),P[1]->AsNumber());B.Out=FVector2D(P[2]->AsNumber(),P[3]->AsNumber());B.bKeeps=P[4]->AsNumber()>.5;B.Late=R.FRandRange(0,.5f);B.Rhythm=R.FRandRange(0,2*PI);
    }
    AActor* Of=World.SpawnActor<AActor>();USceneComponent* Root=NewObject<USceneComponent>(Of);Root->SetMobility(EComponentMobility::Movable);Of->SetRootComponent(Root);Root->RegisterComponent();
    for(int32 K=0;K<Each;++K)
    {
        UInstancedStaticMeshComponent* C=NewObject<UInstancedStaticMeshComponent>(Of);C->SetMobility(EComponentMobility::Movable);C->SetStaticMesh(LakeKit(Names[K]));C->SetCollisionEnabled(ECollisionEnabled::NoCollision);C->SetCastShadow(K<2);C->bAffectDistanceFieldLighting=false;C->bAffectDynamicIndirectLighting=false;
        C->SetCanEverAffectNavigation(false);C->SetVisibility(K!=Men&&K!=Flame);
        C->SetupAttachment(Root);C->RegisterComponent();TArray<FTransform> T;T.Init(FTransform(FQuat::Identity,FVector(0,0,-100000)),Boats.Num());C->AddInstances(T,false,true);Parts[K]=C;
    }
    for(auto& L:Lights)
    {
        UPointLightComponent* C=NewObject<UPointLightComponent>(Of);C->SetMobility(EComponentMobility::Movable);C->SetupAttachment(Root);C->SetCastShadows(false);C->SetIntensityUnits(ELightUnits::Candelas);C->SetIntensity(0);C->SetAttenuationRadius(2200);C->SetSourceRadius(10);C->SetLightColor(FLinearColor(1,.50f,.17f));C->SetVisibility(false);C->RegisterComponent();L=C;
    }
    UE_LOG(LogTemp,Display,TEXT("TOWN %d boats fish the lake at night"),Boats.Num());
}
void FLakeFishers::Tick(UWorld& World,const FVector& Eye,float Dt)
{
    if(!Boats.Num()){if(Tries<=0||(Wait-=Dt)>0)return;Wait=1;--Tries;for(TActorIterator<ALakeMission> It(&World);It;++It){Read(World);break;}return;}
    Clock+=Dt;double Gap=1e9;for(const FBoat& B:Boats)Gap=FMath::Min(Gap,FVector2D::Distance(FVector2D(B.At.GetLocation()),FVector2D(Eye)));
    if((Look-=Dt)>0&&Gap>Near)return;
    Look=.25f;float Hour=12;int32 Date=1;for(TActorIterator<ATownsfolk> It(&World);It;++It){Hour=It->Hour;Date=It->Date;break;}
    TArray<TPair<double,int32>,TInlineAllocator<16>> Lit;
    TArray<FTransform,TInlineAllocator<16>> Hulls;
    bool bCrew=false;
    const bool bNight=Hour>18.9f||Hour<5.6f;
    for(int32 I=0;I<Boats.Num();++I)
    {
        // Out when it is dark, home before it is light; on the eve of the Sabbath those who keep it stay in. She lies with her bow to the side she went out on, and swings a little.
        FBoat& B=Boats[I];const bool bLate=Hour>12,bStays=B.bKeeps&&(bLate?Date%7==6:Date%7==0);const float Go=Goes+B.Late,Come=Back+.6f*B.Late;
        B.Away=bStays?0:bLate?FMath::SmoothStep(Go,Go+1.5f,Hour):1-FMath::SmoothStep(Come,Come+1.2f,Hour);const float Turned=bStays?0:bLate?0:FMath::SmoothStep(Come-.12f,Come+.02f,Hour)*(1-FMath::SmoothStep(Come+1.2f,Come+1.6f,Hour));
        const float S=Hour*1.9f+B.Rhythm;const FVector2D P=FMath::Lerp(B.Home,B.Out,B.Away)+FVector2D(FMath::Cos(S),FMath::Sin(S*.8f))*700*B.Away*B.Away;const FVector2D W=B.Out-B.Home;
        B.At=FTransform(FRotator(1.3f*FMath::Sin(Clock*1.02f+B.Rhythm),FMath::RadiansToDegrees(FMath::Atan2(W.Y,W.X))+180*Turned+16*FMath::Sin(Clock*.045f+B.Rhythm),2.1f*FMath::Sin(Clock*1.27f+B.Rhythm*2)),FVector(P,2+3.5f*FMath::Sin(Clock*.93f+B.Rhythm)));
        Hulls.Add(B.At);
        if(B.Away>.002f)
        {
            bCrew=true;
            if(bNight)
            {
                const double Off=FVector::Dist(B.At.GetLocation(),Eye);
                if(Off<45000)Lit.Add({Off,I});
            }
        }
    }
    // The hull and basket move together. Submit their common transform
    // array as two instance updates, keeping hidden crews and fires dormant.
    // Preserve individual slots through staggered departures and landings.
    TArray<FTransform,TInlineAllocator<16>> Optional;
    for(int32 K=0;K<Each;++K)if(auto* C=Parts[K].Get())
    {
        if((K==Men&&!bCrew)||(K==Flame&&(!bCrew||!bNight)))
        {
            if(C->IsVisible())C->SetVisibility(false);
            continue;
        }
        const auto& Batch=(K==Hull||K==Pole)?Hulls:Optional;
        if(K==Men||K==Flame)
        {
            Optional.Reset();
            for(const FBoat& B:Boats)
            {
                FTransform T=B.At;
                if(B.Away<=.002f)T.SetScale3D(FVector::ZeroVector);
                else if(K==Flame)
                {
                    const float Big=FMath::Max(1.f,float(FVector::Dist(B.At.GetLocation(),Eye))*.00012f);
                    T=FTransform(FQuat::Identity,Basket*(1-Big),FVector(Big))*T;
                }
                Optional.Add(T);
            }
        }
        const TArrayView<const FTransform> View(Batch.GetData(),Batch.Num());
        if(!C->BatchUpdateInstancesTransforms(0,View,true,false,true))continue;
        if(!C->IsVisible())C->SetVisibility(true);
        else C->MarkRenderInstancesDirty();
    }
    Lit.Sort([](const auto& A,const auto& B){return A.Key<B.Key;});
    for(int32 K=0;K<UE_ARRAY_COUNT(Lights);++K)if(auto* C=Lights[K].Get())
    {
        const bool bOn=K<Lit.Num();if(C->IsVisible()!=bOn)C->SetVisibility(bOn);if(!bOn)continue;
        const FBoat& B=Boats[Lit[K].Value];C->SetWorldLocation(B.At.TransformPosition(Basket+FVector(0,0,18)));C->SetIntensity(34*(1-FMath::SmoothStep(34000.,45000.,Lit[K].Key))*(1+.13f*FMath::Sin(Clock*11.3f+B.Rhythm)+.09f*FMath::Sin(Clock*23.1f+B.Rhythm*2)));
    }
}
