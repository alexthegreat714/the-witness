#pragma once
#include "CoreMinimal.h"
class UInstancedStaticMeshComponent;class UPointLightComponent;class USkyAtmosphereComponent;class UExponentialHeightFogComponent;

/** Night in the towns: windows with a lamp behind them, lamps by the gates, fire baskets in the two cities, fires in the open country, kilns that burn all night, and a sky as dark as night. Tools/lamp_places.py and find_places.py say where. */
class FLakeLamps
{
public:
    void Tick(UWorld& World,const FVector& Eye,float Dt);
private:
    struct FFlame{int32 Kind=0,Id=0;FVector At=FVector::ZeroVector,From=FVector::ZeroVector;float Yaw=0,Even=0,Late=0,Early=0,Burns=0,Size=-1;bool bKeeps=true;};
    /** One real light, which goes from flame to flame as the player walks, and is dark while it does. */
    struct FLight{TWeakObjectPtr<UPointLightComponent> Is;int32 Of=-1,Next=-1;float Share=0;};
    void Read(UWorld& World);
    /** From 0 to 1, how brightly it burns. */
    float Burning(const FFlame& F,float Hour,int32 Date) const;
    /** The sky, the clouds and the mist, by how far the sun is down, in degrees. */
    void Sky(UWorld& World,float Down);
    TArray<FFlame> All;
    TArray<FLight> Lights;
    TArray<TWeakObjectPtr<UInstancedStaticMeshComponent>> Parts;
    TWeakObjectPtr<USkyAtmosphereComponent> Air;
    TWeakObjectPtr<UExponentialHeightFogComponent> Mist;
    TWeakObjectPtr<class UPostProcessComponent> Shade;
    FLinearColor Haze,Glare;
    int32 Tries=20;
    float Clock=0,Look=0,Wait=2,Dark=-100;
};
