#pragma once
#include "CoreMinimal.h"
#include "LakeScene.h"
#include "HeavyLifting.generated.h"

/** A year on. He carries stone with his father at the synagogue; a rope goes, and he takes him home on a board. */
UCLASS()
class AHeavyLifting : public ALakeScene
{
    GENERATED_BODY()
protected:
    virtual const TCHAR* Title() const override {return TEXT("Heavy Lifting");}
    virtual TArray<const TCHAR*> Names() const override {return {TEXT("Site"),TEXT("Rope"),TEXT("Street"),TEXT("Healer"),TEXT("Night")};}
    virtual void Begins() override;
    virtual void Arrange() override;
    virtual void Play(const FHands& H,float Dt) override;
    virtual void Plays(FHands& H,float Dt) override;
    virtual FString Outcome() const override;
private:
    void Bears(const FHands& H,float Dt);
    void Hoist(float Dt);
    void ShareLoad(FLakePerson& Father,const FTransform& BlockAt,float Effort,float Bend,float Dt);
    enum class ELoad : uint8 { Free, Approach, Lift, Walk, Lower };
    ELoad LiftPhase=ELoad::Free;
    FTransform ExchangeStart=FTransform::Identity,Destination=FTransform::Identity;
    float TransferTime=0,WalkCycle=0,Moving=0;
    FVector OtherStart=FVector::ZeroVector;
    float OtherYaw=0;
    void Falls(const FHands& H,float Dt);
    void Street0(const FHands& H,float Dt);
    /** The block on its rope, and the board he is carried on. */
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Block;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Rope;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Stone;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Board;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Splint;
    UPROPERTY() TObjectPtr<UDynamicMeshComponent> Dust;
    TArray<FVector> Line;
    FVector Knot=FVector::ZeroVector;
    float High=0,Speed=0,Bear=0,S=0,Pace=0,Call=0,Off=0,Struck=-1;
    int32 Loads=0,Barks=0;
    bool bBears=false,bPulled=false,bHeaves=false;
};
