#pragma once
#include "CoreMinimal.h"
#include "LakeMission.h"
#include "NightCatch.generated.h"
class UPointLightComponent;class UMaterialInstanceDynamic;

/** Mission 1, A Good Night's Catch. The words are the storyboard's own, in ArtSource/Story/mission1.ink. */
UCLASS()
class WITNESSLAKE_API ANightCatch : public ALakeMission
{
    GENERATED_BODY()
public:
    virtual void BeginPlay() override;
    virtual void Tick(float Dt) override;
private:
    enum class EStage:uint8{Meet,Load,FillLamp,Board,Row,RowOut,Cast,CastAgain,Sail,Squall,LastHaul,Cut,Belt,Talk,LampOut,Drift,Home,Carry,Last,Done};
    enum class ENet:uint8{Ready,Winding,Flying,Hauling};

    void Enter(EStage To);
    virtual FHands Auto(float Dt) override;
    void Play(const FHands& H,float Dt);
    void Fish(const FHands& H,float Dt);
    bool Haul(const FHands& H,float Dt);
    void Sail(const FHands& H,float Dt);
    void Seat(float Dt);
    void ToShed(FLakePerson& P,int32& At,bool bFirst,float Dt);
    void Light(float Dt);
    void Patrol(float Dt);
    void SetLamp(bool bOn);

    UPROPERTY() TObjectPtr<USceneComponent> Hull;
    UPROPERTY() TObjectPtr<USceneComponent> Guard;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Goods;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Rigged;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Bare;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Wreck;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Juglet;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Catch;
    UPROPERTY() TObjectPtr<UDynamicMeshComponent> Rain;
    UPROPERTY() TObjectPtr<UDynamicMeshComponent> Net;
    UPROPERTY() TObjectPtr<UDynamicMeshComponent> Shoal;
    UPROPERTY() TObjectPtr<UDynamicMeshComponent> Flame;
    UPROPERTY() TObjectPtr<UDynamicMeshComponent> GuardFlame;
    UPROPERTY() TObjectPtr<UDynamicMeshComponent> Oars[2];
    UPROPERTY() TObjectPtr<UPointLightComponent> Lamp;
    UPROPERTY() TObjectPtr<UPointLightComponent> GuardLamp;
    UPROPERTY() TObjectPtr<class USpotLightComponent> GuardBeam;
    UPROPERTY() TObjectPtr<class UExponentialHeightFogComponent> Haze;

    FLakePerson Hanan,Eleazar,Ezra;
    FLakeHull Ship;
    EStage Stage=EStage::Meet;
    ENet NetAt=ENet::Ready;
    FVector NetFrom=FVector::ZeroVector,NetTo=FVector::ZeroVector,Wind=FVector::ZeroVector,GuardPos=FVector::ZeroVector;
    float Stroke=0,Pulled=0,Breath=1,Wound=0,Fly=0,Seen=0,LastHead=0,Survived=0,BeamYaw=0,HananYaw=170,EleazarYaw=100,Rise=0,Aft=0;
    int32 Loaded=0,Holding=-1,Hauls=0,Fails=0,Turning=0,Leg=0,HananLeg=0,EleazarLeg=0;
    FTransform LoadFrom=FTransform::Identity,SetDownFrom=FTransform::Identity;
    float LoadTime=0,RescueLift=0;
    bool bStowing=false,bBoarding=false;
    bool bAboard=false,bLamp=false,bSailUp=true,bLastLeft=false,bOpened=false,bDone=false,bCut=false,bSeenOnce=false;
    float ShotAt=-1;FString ShotName;
};
