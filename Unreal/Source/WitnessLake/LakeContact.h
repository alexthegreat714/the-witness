#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimInstanceProxy.h"
#include "LakeRest.h"
#include "LakeContact.generated.h"

class UAnimSequence;
// The game thread owns phase and effort. Animation workers only read this snapshot.
struct FLakeStridePose
{
    float Cycle=0,Move=0,Run=0,Low=0,Drive=0,Bank=0,Settle=0;
    bool Grounded=false;
};
struct FLakeContact
{
    FLakeStridePose Stride;
    float Phase=0,Travel=0,Slope=0,Grip=0,Lift=0;
    float SeatBlend=1.f,Flank=1.f,Approach=1.f,Turn=0.f;
    bool bSeat=false,bRest=false,bMeasureSeat=false;
    bool bGuided=false,bCounter=false,bAudit=false;
    bool bLooseFish=false;
    FTransform CounterItem=FTransform::Identity;
    float HandWeight[2]={0.f,0.f},StepIn=0.f;
    FLakeRestPose Rest;
    FVector Palm[2]={FVector::ZeroVector,FVector::ZeroVector};
    // The neck pad, inward normal and finger tangent share a sampled frame.
    FVector PadNormal[2]={FVector::ZeroVector,FVector::ZeroVector};
    FVector FingerWay[2]={FVector::ZeroVector,FVector::ZeroVector};
};

struct FLakeContactProxy final : FAnimInstanceProxy
{
    explicit FLakeContactProxy(UAnimInstance* Instance) : FAnimInstanceProxy(Instance) {}
    virtual void PreUpdate(UAnimInstance* Instance,float Dt) override;
    virtual bool Evaluate(FPoseContext& Output) override;
    FLakeContact Target;
    UAnimSequence* Clip=nullptr;
    UAnimSequence* Upright=nullptr;
    UAnimSequence* Walking=nullptr;
    UAnimSequence* Running=nullptr;
    double Time=0;
};

UCLASS(Transient,NotBlueprintable)
class ULakeContact : public UAnimInstance
{
    GENERATED_BODY()
public:
    UPROPERTY(Transient) TObjectPtr<UAnimSequence> Clip;
    UPROPERTY(Transient) TObjectPtr<UAnimSequence> Upright;
    UPROPERTY(Transient) TObjectPtr<UAnimSequence> Walking;
    UPROPERTY(Transient) TObjectPtr<UAnimSequence> Running;
    FLakeContact Target;
protected:
    virtual FAnimInstanceProxy* CreateAnimInstanceProxy() override {return new FLakeContactProxy(this);}
};
