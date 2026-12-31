#pragma once
#include "CoreMinimal.h"
#include "UObject/StrongObjectPtr.h"
class UInstancedStaticMeshComponent;class UMaterialInstanceDynamic;

/** The smoke of the ovens, at dawn and toward evening. No oven is lit on the Sabbath, but in Hippos and half of Tiberias they do not keep it. */
class FLakeSmoke
{
public:
    void Tick(UWorld& World,const FVector& Eye,float Dt);
private:
    struct FHearth{FVector At;float Size=1,Early=0,Late=0,Turn=1e9f,Lean=0,Burns=0,Told=-1;int32 Id=0;bool bAllDay=false,bKeeps=true;};
    void Find(UWorld& World);
    /** From 0 to 1, how much smoke it gives. */
    float Burning(const FHearth& H,float Hour,int32 Date,bool bSabbath) const;
    TArray<FHearth> All;
    TWeakObjectPtr<UInstancedStaticMeshComponent> Sheets;
    TWeakObjectPtr<UMaterialInstanceDynamic> Skin;
    float Look=0,Wait=2;
    int32 Tries=20;
};
