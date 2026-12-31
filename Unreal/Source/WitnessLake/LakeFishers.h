#pragma once
#include "CoreMinimal.h"
class UInstancedStaticMeshComponent;class UPointLightComponent;

/** Boats of the other towns, which fish the lake at night with a fire over the bow and lie at anchor off their own shore by day. Capernaum's own are in Townsfolk.cpp. Tools/find_places.py says where. */
class FLakeFishers
{
public:
    void Tick(UWorld& World,const FVector& Eye,float Dt);
private:
    struct FBoat{FVector2D Home,Out;float Late=0,Rhythm=0;bool bKeeps=true;FTransform At;float Away=0;};
    void Read(UWorld& World);
    TArray<FBoat> Boats;
    /** The hull, the pole with its basket, the men and the fire. */
    TWeakObjectPtr<UInstancedStaticMeshComponent> Parts[4];
    TWeakObjectPtr<UPointLightComponent> Lights[3];
    int32 Tries=20;
    float Clock=0,Look=0,Wait=2;
};
