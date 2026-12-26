#pragma once
#include "CoreMinimal.h"
#include "LakeMission.h"
#include "MarketMorning.h"
#include "WorthItsSalt.generated.h"
class UPointLightComponent;

/** Act 1, the outlaw road: Worth Its Salt. The words are the storyboard's own, in ArtSource/Story/worth_its_salt.ink. */
UCLASS()
class WITNESSLAKE_API AWorthItsSalt : public ALakeMission
{
    GENERATED_BODY()
public:
    virtual void BeginPlay() override;
    virtual void Tick(float Dt) override;
    /** Where Eleazar waits for him, west of town, in map metres. */
    static FVector2D Meeting() {return FVector2D(1017.7,595.5);}
private:
    enum class EStage:uint8{Climb,Cave,Magdala,Shed,Knife,Foot,Hill,Gate,Dyers,Chase,Caught,Return,Ledge,Done};
    void Enter(EStage To);
    /** Clears one place away and sets out the next, while the screen is dark. */
    void Arrange();
    void Cliff(bool bEvening);
    void City();
    virtual FHands Auto(float Dt) override;
    void Play(const FHands& H,float Dt);
    void Crowd(float Dt);
    void Watch(float Dt);
    void Lead(float Dt);
    void Shy();
    FLakePerson& Bring(const TCHAR* Name,const TCHAR* Body,const TCHAR* Dress,const FVector& Feet,const FVector& Looks,TArray<const TCHAR*> More={},bool bSoldier=false);
    FLakePerson* Who(const TCHAR* Name) {return People.Find(Name);}
    /** The ground at a place given in map metres. */
    FVector On(FVector2D Map) const {return Ground(Map*100);}
    static FVector2D M(FVector2D Map) {return Metres(FVector(Map*100,0));}
    /** A place in the cave: metres in from its mouth, and to the right. */
    static FVector In3(float Deep,float Right);
    void Put(const FVector& Feet,const FVector& LookAt);
    void March(const TArray<FVector2D>& Way);
    void Walkable(FVector2D Low,FVector2D High);
    void Shows(UStaticMeshComponent* What,float Seconds);
    UStaticMeshComponent* Set(const TCHAR* Name,const FVector& At,float Yaw=0,float Size=1);
    void Light(const FVector& At,float Candelas,float Glow);
    FVector Voice();
    float Gap(FVector2D Map) const;

    TMap<FString,FLakePerson> People;
    /** Those who keep still, or whom something else moves. */
    TSet<FString> Busy;
    FLakeHorse Donkey;
    TArray<FVector2D> Trail;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Props;
    UPROPERTY() TArray<TObjectPtr<UPointLightComponent>> Lamps;
    UPROPERTY() TArray<TObjectPtr<UDynamicMeshComponent>> Flames;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Pack;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Rope;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Blades;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Tablet;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Knife;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Skin;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Coins;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Shown;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Wares;
    EStage Stage=EStage::Climb;
    FString Was;
    TArray<float> Burn;
    float ShotAt=-1,After=0,ShowLeft=0,Seen=0,ShyLeft=0,Left=0,Held=0;
    int32 Reached=0,Falls=0,Step=0,Leg=0;
    bool bSet=false,bDone=false,bWoken=false,bHouse=false,bAsks=false,bPass=false,bAround=false,bLeads=false,bRight=false,bWrong=false,bLoose=false,bLeft=false;
};
