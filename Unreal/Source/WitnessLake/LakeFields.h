#pragma once
#include "CoreMinimal.h"
#include "LakeMission.h"
#include "MarketMorning.h"

/** Work in the fields by day, while he is free: oxen that plough, oxen that tread out the corn, and people on the stubble, in the beans and among the vines. Only the two places nearest to him are there to be seen. After dark there are men by the fire nearest to him. */
class FLakeFields
{
public:
    void Tick(UWorld& World,const FVector& Eye,float Dt,bool bSummer);
private:
    struct FSpot{FVector2D At=FVector2D::ZeroVector;float Yaw=0,Secs=0;FName Act;bool bTakes=false;};
    struct FSite{int32 Kind=0;bool bKeeps=true,bSpring=false,bNight=false;FVector2D At=FVector2D::ZeroVector;TArray<FVector2D> Way;TArray<FSpot> Folk[2];float Held=0;};
    struct FSlot
    {
        bool Has(int32 I) const {return Site==I;}
        int32 Site=-1;FLakePerson Who[2];FLakeHorse Ox[2];TWeakObjectPtr<UStaticMeshComponent> Yoke,Plough,Stilt,Sledge,Rope[2],Load;
        int32 At[2]={0,0};float Rest[2]={0,0},Lift=0;bool bGoes[2]={false,false},bMade=false;FVector2D Was=FVector2D::ZeroVector;
    };
    void Read();
    bool Open(const FSite& P,bool bSummer) const;
    void Make(UWorld& World,FSlot& L,int32 I);
    void Drop(FSlot& L);
    void Go(UWorld& World,FSlot& L,const FVector& Eye,float Dt,bool bPlace);
    /** Two oxen under the yoke at a place, heading so. Tail is how far behind the ground is felt for the pole's end. Gives where the yoke is. */
    FTransform Team(UWorld& World,FSlot& L,FVector2D At,float Yaw,float Dt,float Pace,bool bPlace);
    void Work(UWorld& World,FSlot& L,const FSite& P,float Dt,bool bPlace);
    static float Floor(UWorld& World,FVector2D At,float Near,bool bFind);
    TArray<FSite> Sites;
    FSlot Slots[3];
    TWeakObjectPtr<AActor> Of;
    FVector2D Seen=FVector2D::ZeroVector;
    float Hour=0,Clock=0,Look=0;
    bool bRead=false,bSabbath=false;
};
