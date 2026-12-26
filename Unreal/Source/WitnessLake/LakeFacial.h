#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimInstanceProxy.h"
#include "LakeFacial.generated.h"

class ALakeMission;
class USkeletalMeshComponent;

// Mirror the matching body joints, then supply raw controls to MetaHuman's
// existing post process. Only the snapshot crosses onto the animation worker.
struct FLakeFaceProxy : FAnimInstanceProxy
{
    explicit FLakeFaceProxy(UAnimInstance* Owner) : FAnimInstanceProxy(Owner) {}
    virtual void PreUpdate(UAnimInstance* Owner,float Dt) override;
    virtual bool Evaluate(FPoseContext& Output) override;
    TArray<int32> BodyIndex;
    TArray<FTransform> BodyPose;
    TArray<TPair<FName,float>> Controls;
};

UCLASS(Transient,NotBlueprintable)
class ULakeFacial : public UAnimInstance
{
    GENERATED_BODY()
public:
    TWeakObjectPtr<USkeletalMeshComponent> Body;
    TWeakObjectPtr<ALakeMission> Mission;
    FName Role;
    float Seed=0,Look=0,LastLook=-1;
    void StartBlink(){BlinkDue=.38f+2.9f*Seed;}
    TArray<TPair<FName,float>> Controls;
    virtual void NativeUpdateAnimation(float Dt) override;
protected:
    virtual FAnimInstanceProxy* CreateAnimInstanceProxy() override {return new FLakeFaceProxy(this);}
private:
    int32 LastLine=-1;
    float Since=0,BlinkDue=.5f,BlinkAge=1,GlanceDue=0;
    float Side=0,Up=0,Jaw=0,Round=0,Brow=0;
    int32 BlinkCount=0,GlanceCount=0;
};
