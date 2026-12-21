#pragma once
#include "CoreMinimal.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"

namespace MarketFlora
{
    // XY in mm, Z in .01 cm, grade in thousandths, yaw in tenths of a degree.
    // Short plants follow more of the ground slope than upright seed heads.
    struct FPlant
    {
        int32 X;
        int16 Y, Z, SlopeX, SlopeY;
        uint16 Yaw;
        uint8 Width, Height;

        FTransform Placement() const
        {
            const FVector Up = FVector(-.001*SlopeX, -.001*SlopeY, 1.).GetSafeNormal();
            const FQuat Swing = FQuat::FindBetweenNormals(FVector::UpVector, Up);
            return FTransform(Swing*FQuat(FVector::UpVector, Yaw*UE_DOUBLE_PI/1800.),
                FVector(.1*X, .1*Y, .01*Z), FVector(.01*Width, .01*Width, .01*Height));
        }
    };
    struct FSpecies
    {
        const TCHAR* Name;
        int32 First, Count[3], Height;
    };
#include "MarketThickets.inl"

    inline void Apply(UWorld* World, int32 InTier)
    {
        if (!World || !World->IsGameWorld() || !World->GetOutermost()->GetName().Contains(TEXT("Kinneret"))) return;
        const int32 Tier=FMath::Clamp(InTier,0,2);
        const FName Label(TEXT("Witness.MarketThickets"));
        const FName Quality(*FString::Printf(TEXT("Thickets.Tier%d"),Tier));
        AActor* Previous=nullptr;
        for (TActorIterator<AActor> It(World); It; ++It)
        {
            if (!It->Tags.Contains(Label)) continue;
            if (It->Tags.Contains(Quality)) return;
            Previous=*It;
            break;
        }
        // Keep the four authored beds (or last working tier) on any load failure.
        // The templates are cooked under FirstCatch. One component per species.
        FActorSpawnParameters Options;
        Options.ObjectFlags|=RF_Transient;
        AActor* Owner=World->SpawnActor<AActor>(FVector::ZeroVector,FRotator::ZeroRotator,Options);
        if (!Owner) return;
        Owner->Tags.Add(Label);
        Owner->Tags.Add(Quality);
        Owner->SetActorEnableCollision(false);
        Owner->SetActorHiddenInGame(true);
        auto* Base=NewObject<USceneComponent>(Owner);
        Base->SetMobility(EComponentMobility::Static);
        Owner->SetRootComponent(Base);
        Base->RegisterComponent();
        int32 Total=0;
        TArray<FTransform> Places;
        for (const FSpecies& S:Species)
        {
            const FString Path=FString::Printf(TEXT("/Game/FirstCatch/MarketFlora/Thickets/%s.%s"),S.Name,S.Name);
            UStaticMesh* Mesh=LoadObject<UStaticMesh>(nullptr,*Path);
            if (!Mesh || !Mesh->GetMaterial(0) || Mesh->GetNumLODs()<3)
            {
                UE_LOG(LogTemp, Warning, TEXT("WITNESS retaining previous planting, incomplete %s"), S.Name);
                Owner->Destroy();
                return;
            }
            const int32 Count=S.Count[Tier];
            Places.Reset(Count);
            for (int32 I=0; I<Count; ++I) Places.Add(Roots[S.First+I].Placement());
            auto* Bed=NewObject<UHierarchicalInstancedStaticMeshComponent>(Owner);
            Bed->SetupAttachment(Base);
            Bed->SetMobility(EComponentMobility::Static);
            Bed->SetStaticMesh(Mesh);
            Bed->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Bed->SetGenerateOverlapEvents(false);
            Bed->SetCanEverAffectNavigation(false);
            Bed->SetReceivesDecals(false);
            Bed->SetAffectDistanceFieldLighting(false);
            Bed->SetVisibleInRayTracing(false);
            Bed->SetBoundsScale(1.13f);
            Bed->SetCastShadow(Tier>0 || S.Height>=35);
            // Small deflections should not dirty every shadow page every frame.
            Bed->ShadowCacheInvalidationBehavior=EShadowCacheInvalidationBehavior::Rigid;
            Bed->InstancingRandomSeed=347617+S.First;
            const int32 Far=1250+S.Height*37+Tier*850;
            Bed->SetCullDistances(Far*3/4,Far);
            Bed->SetWorldPositionOffsetDisableDistance(1000+Tier*520);
            Bed->AddInstances(Places,false,false,false);
            Bed->RegisterComponent();
            if (!Bed->IsRegistered() || Bed->GetInstanceCount()!=Count)
            {
                UE_LOG(LogTemp, Warning, TEXT("WITNESS incomplete HISM bed %s"), S.Name);
                Owner->Destroy();
                return;
            }
            Total+=Count;
        }
        for (TActorIterator<AStaticMeshActor> It(World); It; ++It)
        {
            UStaticMeshComponent* Bed=It->GetStaticMeshComponent();
            const UStaticMesh* Mesh=Bed->GetStaticMesh();
            if (Mesh && Mesh->GetPathName().StartsWith(TEXT("/Game/FirstCatch/MarketFlora/Meshes/SM_")))
            {
                Bed->SetVisibility(false);
                Bed->SetCastShadow(false);
            }
        }
        if (Previous) Previous->Destroy();
        Owner->SetActorHiddenInGame(false);
        UE_LOG(LogTemp,Display,TEXT("WITNESS market plants tier=%d HISM=%d roots=%d"),
               Tier,int32(UE_ARRAY_COUNT(Species)),Total);
    }
}
