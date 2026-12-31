#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Character.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "LakeRest.h"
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
    virtual void BeginPlay() override;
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
    bool bHandLight=false,bCallFromKit=false;
    TWeakObjectPtr<class UPointLightComponent> TravelLight;
    TWeakObjectPtr<class UStaticMeshComponent> TravelLamp;
    void LampTick(float Dt);
    float PocketBlend=0;
    float FocusMix=0, PaceLens=0;
    // A short-lived acoustic event. The birds listen at their own positions.
    double LastCall=-100.;
    FVector CallOrigin=FVector::ZeroVector;
    bool Calling() const {return CallPath.Num()>0;}
    float FootCycle=0.f;
    float StepLength(float Speed) const;
    TSharedPtr<struct FLakeHorse> Mount;
    void Ride(float Dt);
    bool Pour(class UStaticMeshComponent* Jar,float Progress,float Dt,float Side);
    bool Sheltered() const;
    // World-space contacts. Refresh each tick only while holding or guiding a prop.
    void GuideHands(const FVector& LeftPad,const FVector& RightPad,float Weight);
    void SettleSceneHeading();
    void BearLoad(float Facing,float Knees);
    float CarryYaw() const {return bShoulder&&Traveller.IsValid()?BodyYaw:float(GetControlRotation().Yaw);}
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
    friend class ALakeHUD;
    TSharedPtr<struct FLakePerson> Traveller;
    FLakeRest Resting;
    FVector HeldPad[2]={FVector::ZeroVector,FVector::ZeroVector};
    float HeldWeight=0,HoldAge=10,MarketGrip=0,OcclusionIn=0;
    float BodyYaw=0,Reach=0,LoadBend=0,LoadAngle=0,LoadAge=10;
    float WalkWeight=0,RunWeight=0,LastPace=0,Push=0,HeelSet=0,SideLean=0;
    float LowTime=0,LowPose=0,TurnPace=0,TurnStep=0;
    bool bStrideStart=true;
    void PaceOnFoot(float Dt,bool bFast,bool bSlow,bool bPress);
    void GroundPose(float Dt,const FVector& V,struct FLakeContact& Target);
    float BackRise=0,SeatWeight=0,Grasp=0,JarLift=0;
    float SaddleTime=0,SaddleMix=0,StepDown=0;
    FVector StepOffset=FVector::ZeroVector;
    FVector MountOffset=FVector::ZeroVector;
    FVector MountFlank=FVector::ZeroVector;
    float MountYawDelta=0;
    TArray<FVector> CallPath;
    double StartTrotting=0;
    float WaitingForRoom=0;
    bool bAnswer=false;
    void CallSteed(class ATownDay* Day,float Dt,bool Whistle);
    FVector BoomLag=FVector::ZeroVector;
    float GaitClock=0,ShoulderLift=0;
    TWeakObjectPtr<class UStaticMeshComponent> Vessel;
    FTransform Below=FTransform::Identity;
    bool bMade=false;
    void Follow(float Dt);
    void DressShore();
    void Look(class APlayerController* PC,float Dt);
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
    double BestRemaining=1.e12;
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
    void ScreenPanel(float Width,float Opacity);
    bool Settings(APlayerController* PC);
    void Front(class ALakeTitle& T,APlayerController* PC);
    void PauseScreen(const class ALakeMission& M,APlayerController* PC);
    void Context(const class ALakeMission& M,APlayerController* PC);
    void Kit(const class ATownDay* Day,APlayerController* PC);
    bool bPause=false,bFromPause=false,bPicking=false;
    int32 PausePage=0,Focus=0,SetFocus=0,PickTool=0,Leaf=0;
    FString LastPrice;
    double TradeAt=-20;
    bool bSawOptions=false;
    void Resume();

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
