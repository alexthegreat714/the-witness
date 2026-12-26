#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Character.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "LakeRegion.generated.h"

/** One road from the terrain data, kept in the map so people and tests can follow it. */
UCLASS()
class WITNESSLAKE_API ALakeRoad : public AActor
{
    GENERATED_BODY()
public:
    ALakeRoad();
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Road") FString RoadName;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Road") float Width=600;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Road") TArray<FVector> Points;
};

/** The edge of the walkable land, and what each side says when the player reaches it. */
UCLASS()
class WITNESSLAKE_API ALakeBounds : public AActor
{
    GENERATED_BODY()
public:
    ALakeBounds();
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Edge") FVector2D Low=FVector2D::ZeroVector;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Edge") FVector2D High=FVector2D::ZeroVector;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Edge") FString North;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Edge") FString East;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Edge") FString South;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Edge") FString West;
};

/** The stones, roofs and goods of one town: each piece is a mesh drawn at many places. */
UCLASS()
class WITNESSLAKE_API ALakeTown : public AActor
{
    GENERATED_BODY()
public:
    ALakeTown();
#if WITH_EDITOR
    UFUNCTION(BlueprintCallable,Category="Town")
    int32 Add(class UStaticMesh* Mesh,const TArray<FTransform>& Places,bool bSolid,float FarthestCm);
#endif
};

UCLASS()
class WITNESSLAKE_API ALakeWalker : public ACharacter
{
    GENERATED_BODY()
public:
    ALakeWalker();
    virtual void BeginPlay() override;
    virtual void Tick(float Dt) override;
    virtual void CalcCamera(float Dt,FMinimalViewInfo& View) override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    bool bShoulder=true,bNatural=true;
    bool bRiding=false;
    TSharedPtr<struct FLakeHorse> Mount;
    void Ride(float Dt);
    bool Sheltered() const;
    FString Notice;
    float NoticeLeft=0;
    /** Sitting in the boat, which moves him instead. */
    bool bSeated=false;
    /** Out of his depth, and let be. */
    bool bSwims=false;
    /** How fast he goes with what he carries, 1 for nothing. */
    float Burden=1;
    class UCameraComponent* GetEye() const {return Eye;}
private:
    TSharedPtr<struct FLakePerson> Traveller;
    float BodyYaw=0,Reach=0;
    bool bMade=false;
    void Follow(float Dt);
    void DressShore();
    void Look(class APlayerController* PC);
    void KeepInside();
    void Trial(float Dt);
    void Spots(float Dt);
    UPROPERTY() TObjectPtr<class UCameraComponent> Eye;
    UPROPERTY() TObjectPtr<ALakeBounds> Bounds;
    FVector Dry=FVector::ZeroVector;
    // The timed walk, from -LakeTrial
    TArray<FVector> Route;
    int32 Next=0,Leg=0,Frames=0,Shots=0;
    double Sum=0,Worst=0,Game=0,Render=0,Card=0,Wait=0,Stuck=0;
    double AllTime=0;int32 AllFrames=0;
    bool Trying=false,Pictures=false,Standing=false;
};

UCLASS()
class WITNESSLAKE_API ALakeHUD : public AHUD
{
    GENERATED_BODY()
public:
    virtual void DrawHUD() override;
private:
    void Record();
    int32 Reel=-1;
    FString Film;
    bool bJournal=false;
    bool bLocal=true;
    UPROPERTY(Transient) TObjectPtr<class UFont> Hand;
    float Write(const FString& Text,float X,float Y,float Size,const FLinearColor& Ink,bool bMiddle,float Widest=0,bool bUp=false);
    /** The game stood still: what is left to do, what he has heard of, his journal and the keys. */
    void Rest(const class ALakeMission& M,class APlayerController* PC);
    /** The map he carries, with himself on it. */
    void Chart(const class ALakeMission& M,class APlayerController* PC);
    void Bearing(const class ALakeMission& M,float Yaw);
    /** How much is on the screen: 0 almost nothing, 1 a compass, 2 the way to the story as well. */
    static int32 Shows(int32 Set=-1);
    int32 Page=0;double Opened=0,GoalAt=0;bool bMap=false;float Pan=-1;FString GoalWas;
    UPROPERTY(Transient) TObjectPtr<class UFont> Face;
    UPROPERTY(Transient) TObjectPtr<class UTexture2D> Sheet;
};

UCLASS()
class WITNESSLAKE_API ALakeGame : public AGameModeBase
{
    GENERATED_BODY()
public:
    ALakeGame();
    virtual void StartPlay() override;
};
