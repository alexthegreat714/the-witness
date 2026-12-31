#pragma once
#include "CoreMinimal.h"
#include "LakeMission.h"
class UInstancedStaticMeshComponent;class UStaticMeshComponent;

/** Sheep and goats on the hills by day, each flock on its own round of the grass, and the shepherd of the nearest. They give way to him who walks among them. Some lie out at night round the shepherds' fire. */
class FLakeFlocks
{
public:
    void Tick(UWorld& World,const FVector& Eye,float Dt);
private:
    static constexpr int32 Stops=8;
    struct FOne{int32 Kind=0,Id=0;float Size=1,Rhythm=0,Late=0,Yaw=0,Pitch=0,Pace=0,Stride=0,Down=1,Lies=0;bool bGoes=false,bStood=false;FVector At=FVector::ZeroVector;FVector2D Push=FVector2D::ZeroVector;FVector2D Off[Stops+1];};
    struct FFlock{TArray<FVector2D> Way;int32 First=0,Many=0;float Side=0;FVector2D Fire=FVector2D::ZeroVector;bool bFire=false;};
    void Read(UWorld& World);
    /** Where the flock is at this hour, for one so much behind the others. */
    FVector2D Where(const FFlock& F,float Late,const FVector2D* Off) const;
    void Ground(UWorld& World,FOne& One) const;
    /** With its legs, or only its neck and tail. */
    void Pose(FOne& One,bool bLegs);
    void Herd(UWorld& World,const FVector& Eye,float Dt);
    TArray<FFlock> Flocks;
    TArray<FOne> Is;
    TArray<TWeakObjectPtr<UInstancedStaticMeshComponent>> Parts;
    TSet<int32> Moved;
    FLakePerson Man;
    TWeakObjectPtr<UStaticMeshComponent> Staff;
    int32 With=-1,Next=0,Tries=20;
    bool bOut=false,bTold=false,bManGoes=false,bDrawn=false;
    float Hour=0,Clock=0,Look=0,Wait=2,Far=0,Cry=3;
};
