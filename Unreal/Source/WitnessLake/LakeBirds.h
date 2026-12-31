#pragma once
#include "CoreMinimal.h"
class UInstancedStaticMeshComponent;

/** The birds round the lake: gulls off the shore, storks turning over the hills, swallows over the towns, egrets in the shallows and doves in the streets. The last two fly off when somebody comes too near. They are only to be seen and heard. */
class FLakeBirds
{
public:
    void Tick(UWorld& World,const FVector& Eye,float Dt);
private:
    enum EKind{Gull,Stork,Egret,Dove,Swallow,Kinds};
    /** A bird in the air: how far its wings are up at the shoulder and at the wrist, in radians. */
    struct FFlier{FVector At=FVector::ZeroVector;FRotator Turn=FRotator::ZeroRotator;float Arm=0,Hand=0,Size=0;};
    /** From one perch to another. */
    struct FTrip{FVector P[4];float Late=0,Long=1,Beat=0;};
    /** Doves that keep together. Up is 0 on the ground and 1 on the roof, and Slot the place they have among those in the air. */
    struct FFlock{TArray<FVector> Down,Roof;TArray<FTrip> Trips;TArray<float> Yaws;FVector Mid=FVector::ZeroVector;int32 First=0,Up=0,Slot=-1;float Clock=0,Alone=0;bool bFound=false;};
    struct FWader{FVector At=FVector::ZeroVector;float Yaw=0;int32 Slot=-1;FTrip Trip;float Clock=0;};
    /** The middle of a flock in the sky, which drifts from one of its places to the next. */
    struct FHaunt{TArray<FVector> Places;FVector At=FVector::ZeroVector,Drift=FVector::ZeroVector;bool bOut=false;};
    void Open(UWorld& World);
    void Wheel(EKind K,float Dt);
    void Doves(UWorld& World,const FVector& Eye,const FVector& Me,float Speed,float Dt);
    void Waders(UWorld& World,const FVector& Eye,const FVector& Me,float Dt);
    FTrip Way(const FVector& From,const FVector& To,const FVector& Off,float Rise,float Pace);
    /** Where it is along the way, and false once it is there. */
    bool Fly(const FTrip& T,float Clock,EKind K,FFlier& Is) const;
    void Show(EKind K);
    TArray<FFlier> Air[Kinds];
    FHaunt Haunts[Kinds];
    TArray<UInstancedStaticMeshComponent*> Wings[Kinds];
    UInstancedStaticMeshComponent* Stands[Kinds]={};
    TArray<FFlock> Flocks;
    TArray<FWader> Egrets;
    TArray<int32> DoveSlots,EgretSlots;
    TArray<FVector> Near;
    FRandomStream R{77};
    float Clock=0,Out=0,Look=0,Cry=8,Flush=-1;
    bool bOpen=false,bDay=true;
};
