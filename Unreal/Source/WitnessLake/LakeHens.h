#pragma once
#include "CoreMinimal.h"
class UInstancedStaticMeshComponent;

/** Hens in the yards and lanes by day, with a cock among some and chicks behind others. They peck, scratch, look about, and run from him who comes too near. */
class FLakeHens
{
public:
    void Tick(UWorld& World,const FVector& Eye,float Dt);
private:
    enum class EDo:uint8{Looks,Goes,Pecks,Scratches,Flees,Crows,Rests};
    struct FBird{int32 Kind=0,Id=0,At=0,To=0,Lead=-1;float Size=1,Yaw=0,Pace=0,Step=0,Tilt=0,Nod=0,Turn=0,TurnTo=0,Down=0,Wait=0,Rhythm=0,Bend=0;EDo Does=EDo::Looks;bool bStood=false;FVector Pos=FVector::ZeroVector;};
    /** The squares they may stand on, and which of them can be reached from which. */
    struct FYard{TArray<FVector> At;TArray<TArray<int32>> Next;int32 First=0,Many=0;FVector Middle=FVector::ZeroVector;bool bNear=false;float Voice=2;};
    void Read(UWorld& World);
    void Think(UWorld& World,const FYard& Y,FBird& B,const FVector& Eye);
    void Move(UWorld& World,const FYard& Y,FBird& B,const FVector& Eye,float Dt);
    void Pose(FBird& B);
    TArray<FYard> Yards;
    TArray<FBird> Is;
    TArray<TWeakObjectPtr<UInstancedStaticMeshComponent>> Parts;
    TSet<int32> Moved;
    int32 Tries=20;
    bool bOut=false;
    float Hour=0,Clock=0,Look=0,Wait=2;
};
