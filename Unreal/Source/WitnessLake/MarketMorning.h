#pragma once
#include "CoreMinimal.h"
#include "LakeMission.h"
#include "MarketMorning.generated.h"

/** A horse in moving parts, with its rider. */
struct FLakeHorse
{
    TWeakObjectPtr<USceneComponent> Root;
    TWeakObjectPtr<UStaticMeshComponent> Neck,Tail,Upper[4],Lower[4];
    TArray<FVector2D> Way;
    FVector2D Bound=FVector2D(1e9,1e9);
    float Stride=0,Pace=0;
    // Individual timing stays with the animal, even when the route changes.
    float Rhythm=0,Activity=0,HeadDown=0;
    /** Moves legs, neck and tail for the pace it is going. Size is beside a horse. Gives how far its back rises. */
    float Gait(float Dt,float Clock,float Size=1);
};
/** One of Dositheos's men: where he goes, and what he sees. */
struct FLakeGuard
{
    FLakePerson Man;
    FLakeHorse Horse;
    TArray<FVector2D> Beat;
    int32 At=0;
    float Rest=0;
    bool bMounted=false,bHurry=false;
    FVector Feet() const {return bMounted&&Horse.Root.IsValid()?Horse.Root->GetComponentLocation():Man.Feet();}
    float Yaw() const {return bMounted&&Horse.Root.IsValid()?Horse.Root->GetComponentRotation().Yaw:Man.Yaw();}
};
/** A neighbor with eyes. */
struct FLakeNeighbor
{
    FLakePerson Who;
    FString Name;
    FVector2D Looks[2];
    float Seen=0;
    bool bTold=false;
};

/** Mission 2, Nothing to See Here. The words are the storyboard's own, in ArtSource/Story/mission2.ink. */
UCLASS()
class WITNESSLAKE_API AMarketMorning : public ALakeMission
{
    GENERATED_BODY()
public:
    virtual void BeginPlay() override;
    virtual void Tick(float Dt) override;
private:
    enum class EStage:uint8{Wait,Sort,Cook,Well,Riders,Home,Shed,Roof,Move,Divert,Search,Fight,Fail,Night,Morning,Done};
    enum EPlace{InShed,InBoat,OnRoof};
    enum EDraw{Nothing,Tamar,Fish,Spill};

    void Enter(EStage To);
    virtual FHands Auto(float Dt) override;
    void Walk(FVector2D To,bool bWary=false);
    void Play(const FHands& H,float Dt);
    void Sort(const FHands& H,float Dt);
    void Duel(const FHands& H,float Dt);
    void Crowd(float Dt);
    void Dawn();
    void Hold(UStaticMeshComponent* What);
    void LowerBasket(const FTransform& Destination);
    void MoveBasket(float Dt);
    FTransform HidingPose(EPlace To);
    TWeakObjectPtr<UStaticMeshComponent> HandBasket;
    FTransform BasketFrom=FTransform::Identity,BasketRest=FTransform::Identity;
    EPlace LowerTo=InShed;
    float BasketTime=0,FishLift=0,ManLift=0,ManLower=0;
    bool bLowering=false;
    void HideHim(EPlace Where);
    // The search
    void Ride(FLakeGuard& G,FVector2D To,float Speed,float Dt,bool& bThere);
    void MakeHorse(FLakeHorse& H);
    bool Move(FLakeGuard& G,FVector2D To,float Dt);
    void Patrol(FLakeGuard& G,float Dt);
    void Post(int32 Who,TArray<FVector2D> Beat,bool bJump=false);
    float Watched(const FVector& Man,bool bNeighbors) const;
    bool Under(const FVector& Man) const;

    FLakePerson Hanan,Eleazar,Ezra,Phoebus,Salome,Miriam,Sister;
    FLakeGuard Guards[3];
    FLakeNeighbor Neighbors[2];
    UPROPERTY() TObjectPtr<USceneComponent> Boat;
    /** The rest of the town, about its own day. */
    UPROPERTY() TObjectPtr<class ATownsfolk> Folk;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> InHand;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Sold;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Cart;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Pots;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Shards;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Tossed;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Unload;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Cover;
    TArray<FVector> TossFrom,TossTo;TArray<float> TossAt;
    EStage Stage=EStage::Wait;
    EPlace Where=InShed;
    EDraw Drawn=Nothing;
    float ShotAt=-1,Late=0,Seen=0,Tip=0,After=0,Turn=0;
    int32 Fishes=0,Wrong=0,Witnesses=0,Caught=0,Scenes=0;
    bool bDone=false,bCarry=false,bLaid=false,bRefused=false,bLate=false,bFailed=false,bCheck=false,bTold=false,bCarriesFish=false,bSold=false,bSet=false;
};
