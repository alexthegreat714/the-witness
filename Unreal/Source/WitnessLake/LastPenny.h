#pragma once
#include "CoreMinimal.h"
#include "LakeMission.h"
#include "LastPenny.generated.h"
class UPointLightComponent;

/** Mission 3, To the Last Penny. The words are the storyboard's own, in ArtSource/Story/mission3.ink. */
UCLASS()
class WITNESSLAKE_API ALastPenny : public ALakeMission
{
    GENERATED_BODY()
public:
    virtual void BeginPlay() override;
    virtual void Tick(float Dt) override;
private:
    enum class EStage:uint8{Wait,Harbor,Beaten,Knife,Cut,Brawl,Skiff,Row,Save,Shore,Led,Meal,Done};

    void Enter(EStage To);
    virtual FHands Auto(float Dt) override;
    void Play(const FHands& H,float Dt);
    void Crowd(float Dt);
    void Sail(const FHands& H,float Dt);
    /** Moves the rowboat that tows, and the family's boat behind it. */
    void Haul(float Pace,float Dt);
    void Seat(float Dt);
    void Supper();
    void Give(const FString& Which);
    void Shows(UStaticMeshComponent* What,float Seconds);
    /** Where the one who speaks stands, or the player. */
    FVector Voice() const;
    void Listen(FLakePerson& P,float Dt);
    void Sit(FLakePerson& P,FVector2D At,FVector2D Looks);
    FVector Reach(int32 What) const;
    bool Marked() const;

    FLakePerson Hanan,Eleazar,Pedaiah,Miriam,Sister,Rower,Guards[2];
    FLakeHull Skiff,Ours,Tow;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Oars;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Rope;
    /** The rest of the town, about its own day. */
    UPROPERTY() TObjectPtr<class ATownsfolk> Folk;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Nets;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Armful;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Board;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Purse;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Record;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Coins;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Shown;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Rolled;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Sheath;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Blade;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> HerBowl;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Table;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> House;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Laps;
    UPROPERTY() TObjectPtr<UPointLightComponent> Lamp;
    UPROPERTY() TObjectPtr<UDynamicMeshComponent> Flame;
    EStage Stage=EStage::Wait;
    FString Was,Saved;
    float ShotAt=-1,After=0,Fallen=0,Falls=0,ShowLeft=0,Stroke=0,Pull=0,TowStroke=0,LastHead=0,Side=1,Got[2]={0,0},Bowl=0,BowlTo=0,Tussle=0,Left=0;
    int32 Leg=0,Lunge=0;
    bool bDone=false,bSet=false,bAboard=false,bHeld=false,bFlees=false,bFloored=false,bRush=false,bLeaves=false;
};
