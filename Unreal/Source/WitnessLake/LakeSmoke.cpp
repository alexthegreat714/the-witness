#include "LakeSmoke.h"
#include "LakeMission.h"
#include "Townsfolk.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "EngineUtils.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/UObjectIterator.h"

namespace
{
    const FVector2D Wind(.82,.57);
    // Hippos is a Greek city, and in Tiberias every other house is.
    const FVector2D Hippos(212200,198700),Tiberias(75200,197000);
    struct FBakes{const TCHAR* Name;float Mouth,Size;bool bAllDay;};
    const FBakes Kinds[]={{TEXT("Oven"),55,1,false},{TEXT("GreatOven"),150,1.5f,true},{TEXT("Kiln"),190,1.6f,true},{TEXT("CoalHeap"),180,1.5f,true},{TEXT("LimeKiln"),262,2.1f,true}};
    constexpr float Wide=1150,High=1650;
}
void FLakeSmoke::Find(UWorld& World)
{
    UStaticMesh* Meshes[UE_ARRAY_COUNT(Kinds)];for(int32 K=0;K<UE_ARRAY_COUNT(Kinds);++K)Meshes[K]=LakeKit(Kinds[K].Name);
    for(TObjectIterator<UInstancedStaticMeshComponent> It;It;++It)if(It->GetWorld()==&World)for(int32 K=0;K<UE_ARRAY_COUNT(Kinds);++K)if(Meshes[K]&&It->GetStaticMesh()==Meshes[K])
        for(int32 I=0;I<It->GetInstanceCount();++I)
        {
            FTransform T;if(!It->GetInstanceTransform(I,T,true))continue;
            const FVector At=T.GetLocation()+FVector(0,0,Kinds[K].Mouth*T.GetScale3D().Z);FHitResult Hit;
            if(World.LineTraceSingleByChannel(Hit,At+FVector(0,0,60),At+FVector(0,0,900),ECC_Visibility))continue;      // under a roof
            FRandomStream R(FMath::FloorToInt32(At.X/10)*7919+FMath::FloorToInt32(At.Y/10)*104729);FHearth& H=All.AddDefaulted_GetRef();
            H.At=At;H.Size=Kinds[K].Size*R.FRandRange(.8f,1.2f);H.Early=R.FRandRange(4.9f,6.5f);H.Late=R.FRandRange(15.9f,17.3f);H.bAllDay=Kinds[K].bAllDay;H.Id=All.Num()-1;
            H.bKeeps=FVector2D::Distance(FVector2D(At),Hippos)>60000&&(FVector2D::Distance(FVector2D(At),Tiberias)>60000||R.FRand()<.5f);
        }
    if(!All.Num())return;
    UStaticMesh* Sheet=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Plane.Plane"));UMaterialInterface* Mat=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Story/M_Hearth.M_Hearth"));
    if(!Sheet||!Mat){UE_LOG(LogTemp,Error,TEXT("TOWN the ovens have no smoke to give"));Tries=0;All.Reset();return;}
    AActor* Of=World.SpawnActor<AActor>();UInstancedStaticMeshComponent* C=NewObject<UInstancedStaticMeshComponent>(Of);C->SetMobility(EComponentMobility::Movable);Of->SetRootComponent(C);
    Skin=UMaterialInstanceDynamic::Create(Mat,Of);C->SetStaticMesh(Sheet);C->SetMaterial(0,Skin.Get());C->SetCollisionEnabled(ECollisionEnabled::NoCollision);C->SetCastShadow(false);
    C->bAffectDistanceFieldLighting=false;C->bAffectDynamicIndirectLighting=false;C->SetNumCustomDataFloats(2);C->RegisterComponent();
    TArray<FTransform> At;for(const FHearth& H:All)At.Add(FTransform(FQuat::Identity,H.At,FVector::ZeroVector));C->AddInstances(At,false,true);Sheets=C;
    UE_LOG(LogTemp,Display,TEXT("TOWN %d hearths under the open sky"),All.Num());
}
float FLakeSmoke::Burning(const FHearth& H,float Hour,int32 Date,bool bSabbath) const
{
    if(bSabbath&&H.bKeeps)return 0;
    const auto For=[Hour](float From,float Long){return FMath::SmoothStep(0.f,.2f,Hour-From)*(1-FMath::SmoothStep(Long-.35f,Long,Hour-From));};
    if(H.bAllDay)return For(H.Early,11);
    // Two in three bake on a morning, and everyone does before the Sabbath.
    const bool bEve=Date%7==6&&H.bKeeps;FRandomStream R(H.Id*7919+Date*104729);
    return FMath::Max(R.FRand()<.67f?For(H.Early,1.7f):0.f,bEve?For(H.Late-1.9f,2.2f):R.FRand()<.6f?For(H.Late,1.6f):0.f);
}
void FLakeSmoke::Tick(UWorld& World,const FVector& Eye,float Dt)
{
    if(!All.Num()){if(Tries<=0||(Wait-=Dt)>0)return;Wait=1;--Tries;for(TActorIterator<ALakeMission> It(&World);It;++It){Find(World);break;}return;}
    UInstancedStaticMeshComponent* C=Sheets.Get();if(!C)return;
    if((Look-=Dt)<=0)
    {
        Look=.5f;float Hour=0;int32 Date=1;bool bSabbath=false,bAny=false;for(TActorIterator<ATownsfolk> It(&World);It;++It){Hour=It->Hour;Date=It->Date;bSabbath=It->Sabbath();bAny=true;break;}
        float Sun=0;for(TActorIterator<ALakeMission> It(&World);It;++It){Sun=FMath::Clamp((2-It->Mood().SunPitch)/26,0.f,1.f);break;}
        const FLinearColor Light=FLinearColor::LerpUsingHSV(FLinearColor(.030f,.033f,.040f),FLinearColor(.27f,.28f,.295f),Sun);
        if(UMaterialInstanceDynamic* M=Skin.Get())M->SetVectorParameterValue(TEXT("Light"),Light);
        int32 Burn=0;for(FHearth& H:All){H.Burns=bAny?Burning(H,Hour,Date,bSabbath):0;Burn+=H.Burns>.02f;}
        if(C->IsVisible()!=(Burn>0)){C->SetVisibility(Burn>0);UE_LOG(LogTemp,Display,TEXT("TOWN %d hearths smoke at %.1f"),Burn,Hour);}
    }
    if(!C->IsVisible())return;
    bool bNew=false;
    for(FHearth& H:All)
    {
        const bool bLit=H.Burns>.02f,bWas=H.Told>.02f;if(!bLit&&!bWas)continue;
        const FVector2D To(H.At-Eye);const float Turn=FMath::RadiansToDegrees(FMath::Atan2(To.Y,To.X));
        if(bLit!=bWas||bLit&&FMath::Abs(FMath::FindDeltaAngleDegrees(H.Turn,Turn))>(To.SizeSquared()<3.6e7f?.1f:2))
        {
            // The sheet stands on the mouth of the oven with its top away from the ground, and its right is the eye's right.
            H.Turn=Turn;const FVector Right=FRotator(0,Turn+90,0).Vector();
            C->UpdateInstanceTransform(H.Id,FTransform(FRotationMatrix::MakeFromXY(Right,-FVector::UpVector).ToQuat(),H.At+FVector(0,0,High*H.Size/2),bLit?FVector(Wide*H.Size/100,High*H.Size/100,1):FVector::ZeroVector),true,false,true);
            H.Lean=Wind|FVector2D(Right);C->SetCustomDataValue(H.Id,1,H.Lean,false);bNew=true;
        }
        if(FMath::Abs(H.Burns-H.Told)>.02f||bLit!=bWas){H.Told=H.Burns;C->SetCustomDataValue(H.Id,0,H.Burns,false);bNew=true;}
    }
    // Update the existing instance stream. Wind and stove activity change
    // transforms and custom floats, never the plane, layout or material.
    if(bNew)C->MarkRenderInstancesDirty();
}
