#pragma once
#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimInstanceProxy.h"
#include "Animation/AnimSequence.h"
#include "Components/SkeletalMeshComponent.h"
#include "VillagerAnim.generated.h"

// What a villager is doing on top of standing or walking. All in his own space, facing +Y.
struct FVillagerAct
{
    FQuat Chest=FQuat::Identity,Skull=FQuat::Identity;
    FVector Palm[2]={FVector::ZeroVector,FVector::ZeroVector};
    float Reach[2]={0.f,0.f},Twist[2]={0.f,0.f};
    bool On=false;
};

// Recorded standing and walking, mixed by the speed the street gives a villager.
struct FVillagerProxy : public FAnimInstanceProxy
{
    TObjectPtr<UAnimSequence> Idle,Walk;
    double IdleAt=0.,WalkAt=0.;
    float Mix=0.f;
    FVillagerAct Act;
    FVillagerProxy()=default;
    explicit FVillagerProxy(UAnimInstance* Owner):FAnimInstanceProxy(Owner){}
    virtual void PreUpdate(UAnimInstance* Owner,float Dt) override;
    virtual bool Evaluate(FPoseContext& Output) override;
};

UCLASS(Transient,NotBlueprintable)
class UVillagerAnim : public UAnimInstance
{
    GENERATED_BODY()
public:
    UPROPERTY(Transient) TObjectPtr<UAnimSequence> Idle;
    UPROPERTY(Transient) TObjectPtr<UAnimSequence> Walk;
    // Ground speed in cm/s, and the speed the walk was recorded at.
    double Speed=0.,Recorded=200.,Pace=0.;
    double IdleAt=0.,WalkAt=0.;
    float Mix=0.f;
    FVillagerAct Act;
    virtual void NativeUpdateAnimation(float Dt) override;
protected:
    virtual FAnimInstanceProxy* CreateAnimInstanceProxy() override{return new FVillagerProxy(this);}
};

// The face takes its neck from the body, and its expression from the game.
struct FVillagerFaceProxy : public FAnimInstanceProxy
{
    TArray<FTransform> Body;
    TArray<int32> From;
    TArray<TPair<FName,float>> Curves;
    FVillagerFaceProxy()=default;
    explicit FVillagerFaceProxy(UAnimInstance* Owner):FAnimInstanceProxy(Owner){}
    virtual void PreUpdate(UAnimInstance* Owner,float Dt) override;
    virtual bool Evaluate(FPoseContext& Output) override;
};

UCLASS(Transient,NotBlueprintable)
class UVillagerFace : public UAnimInstance
{
    GENERATED_BODY()
public:
    TWeakObjectPtr<USkeletalMeshComponent> Body;
    TArray<TPair<FName,float>> Curves;
protected:
    virtual FAnimInstanceProxy* CreateAnimInstanceProxy() override{return new FVillagerFaceProxy(this);}
};
