#pragma once
#include "CoreMinimal.h"
#include "LakeMission.h"
#include "MarketMorning.h"

/** People with pack donkeys on the roads between the towns by day, while he is free. Only the two parties nearest to him are there to be seen. */
class FLakeTravelers
{
public:
    void Tick(UWorld& World,const FVector& Eye,float Dt);
private:
    struct FWay{TArray<FVector2D> At;float Long=0,Aside=0;bool bKeeps=true;};
    struct FParty{int32 Way=0,Kind=0;float From=0,Held=0;};
    struct FSlot{int32 Party=-1;FLakePerson Who[2];FLakeHorse Ass;TWeakObjectPtr<UStaticMeshComponent> Pack[2],Rope;FVector2D Was=FVector2D::ZeroVector;float Yaw=0,Z=0;bool bMade=false,bHalts=false;};
    void Read();
    /** How far along its way a party is, and which way it goes. False while it is in a town. */
    bool Along(const FParty& P,float& S,float& Dir) const;
    FVector2D Point(const FWay& W,float S,float Dir,float* Yaw=nullptr) const;
    void Make(UWorld& World,FSlot& L,int32 I);
    void Drop(FSlot& L);
    void Go(UWorld& World,FSlot& L,const FVector& Eye,float Dt,bool bPlace);
    TArray<FWay> Ways;
    TArray<FParty> Parties;
    FSlot Slots[2];
    TWeakObjectPtr<AActor> Of;
    FVector2D Seen=FVector2D::ZeroVector;
    float Hour=0,Clock=0,Look=0;
    bool bRead=false,bFree=false,bSabbath=false;
};
