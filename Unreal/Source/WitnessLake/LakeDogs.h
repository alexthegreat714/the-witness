#pragma once
#include "CoreMinimal.h"
class UInstancedStaticMeshComponent;

/** The dogs of the towns. They sleep by the walls, sit up, go on to the next place, and get out of his way. At night one barks and others answer. While a mission runs they are not there. */
class FLakeDogs
{
public:
    void Tick(UWorld& World,const FVector& Eye,float Dt);
private:
    struct FStop{FVector At=FVector::ZeroVector;float Yaw=0;};
    struct FDog
    {
        int32 Coat=0,Id=0,Stop=0,Step=0;float Size=1,Rhythm=0;TArray<FStop> Stops;TArray<TArray<FVector2D>> Ways;
        /** Down is nought on its feet, one on its belly, two asleep on its side. */
        FVector At=FVector::ZeroVector;float Yaw=0,Pitch=0,Roll=0,Pace=0,Stride=0,Rest=0,Down=0,Sits=0,Low=0,Turns=0;
        float ToDown=0,ToSits=0,ToLow=0;bool bGoes=false,bHurries=false,bNear=false;
    };
    void Read(UWorld& World);
    void Ground(UWorld& World,FDog& D) const;
    void Settle(FDog& D,bool bAtOnce);
    void Live(UWorld& World,FDog& D,const FVector& Eye,float Dt);
    void Pose(FDog& D);
    TArray<FDog> Dogs;
    TArray<TWeakObjectPtr<UInstancedStaticMeshComponent>> Parts;
    TSet<int32> Moved;
    FRandomStream Chance=FRandomStream(4417);
    float Hour=12,Clock=0,Look=0,Bark=20;
    int32 Answers=0;
    bool bRead=false,bHere=false;
};
