#pragma once
#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimInstanceProxy.h"
#include "LakeSpeechTrack.h"
#include "LakeFacial.generated.h"

class ALakeMission;
class USkeletalMesh;
class USkeletalMeshComponent;
class UAnimSequence;
class ULakeFacial;
// Thread-safe snapshot. +X points to the middle knuckle, +Z out of the palm.
struct FLakeTradeGrip
{
    FTransform Hand[2]={FTransform::Identity,FTransform::Identity};
    float Reach=0,Close=0;
    int32 Kind=0,Stock=0;
};
// The seller's low bench and the slipping basket are two different objects.
// Snapshot the brace and the reaching gesture in body space on the game thread.
struct FLakeCounterBrace
{
    FVector Board=FVector::ZeroVector,Offer=FVector::ZeroVector;
    float Support=0,Extend=0,Attend=0,Look=0;
    float Appeal=0,Retract=0;
};
// The idle clip stays under these upper body and pivot offsets. Only the
// animation proxy accesses the pose. No actor reads occur on worker threads.
struct FLakeIdleProxy : FAnimInstanceProxy
{
    explicit FLakeIdleProxy(UAnimInstance* Owner) : FAnimInstanceProxy(Owner) {}
    virtual void PreUpdate(UAnimInstance* Owner,float Dt) override;
    virtual bool Evaluate(FPoseContext& Output) override;
    UAnimSequence* Clip=nullptr;
    double Time=0;
    int32 SpeechLine=-1; float SpeechAge=0,Weight=0,Roll=0;
    float TurnLoad=0,Drop=0;
    float Meet=0,MeetPitch=0,MeetYaw=0;
    float Belt[2]={},Brush[2]={},Check[2]={},Wrist[2]={};
    float Ribs=0,Head=0,Lean=0,Nod=0,Arm[2]={},Spread[2]={},Lift[2]={};
    FVector Plant[2]={FVector::ZeroVector,FVector::ZeroVector};
    UAnimSequence* StrideClip=nullptr;
    float StrideMix=0,StrideAt=0;
    FVector ReachAt[2]={FVector::ZeroVector,FVector::ZeroVector};
    float Touch[2]={},PalmTurn[2]={},Curl[2]={};
    FLakeTradeGrip GripPose;
    FLakeCounterBrace Brace;
    float Explain=0,ExplainPalm=0,ExplainWarm=0;
    float ElbowBeat[2]={},HandBeat[2]={};
};

UCLASS(Transient,NotBlueprintable)
class ULakeIdle : public UAnimInstance
{
    GENERATED_BODY()
public:
    UPROPERTY(Transient) TObjectPtr<UAnimSequence> Clip;
    UPROPERTY(Transient) TObjectPtr<UAnimSequence> TradeWalk;
    int32 Work=0;
    float Completion=0,WorkSide=1;
    FLakeTradeGrip GripPose;
    FLakeCounterBrace Brace;
    TFunction<void(ULakeIdle&,float)> TradeContact;
    TWeakObjectPtr<ULakeFacial> Face;
    int32 Person=0;
    double Time=0;
    bool bFree=true; float ClothPhase=0,ClothStride=0; // normalized walk cycle and clip contribution
    float Ribs=0,Head=0,Mark=-1,Load[2]={};
    // A customer or conversation partner is different from a pivot cue.
    float MeetAt=-1,MeetSince=-1;
    FVector EyeTarget=FVector::ZeroVector; // world space, refreshed by the counter
    float Support=0,Drop=0;
    FVector Plant[2]={FVector::ZeroVector,FVector::ZeroVector};
protected:
    virtual FAnimInstanceProxy* CreateAnimInstanceProxy() override {return new FLakeIdleProxy(this);}
};

// Mirror the matching body joints, then supply raw controls to MetaHuman's
// existing post process. Only the snapshot crosses onto the animation worker.
struct FLakeFaceProxy : FAnimInstanceProxy
{
    explicit FLakeFaceProxy(UAnimInstance* Owner) : FAnimInstanceProxy(Owner) {}
    virtual void PreUpdate(UAnimInstance* Owner,float Dt) override;
    virtual bool Evaluate(FPoseContext& Output) override;
    // Only the homologous joints need to cross from the body to RigLogic.
    struct FSharedJoint {int32 Body,Face;};
    TWeakObjectPtr<USkeletalMesh> LastBody,LastFace;
    TArray<FSharedJoint> SharedJoints;
    TArray<FCompactPoseBoneIndex> CompactJoints;
    uint16 LastLayout=0;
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
    float Seed=0,Look=0,LastLook=-1,IdleLook=0,IdleDown=0;
    void StartBlink(){BlinkDue=.38f+2.9f*Seed;}
    TArray<TPair<FName,float>> Controls;
    virtual void NativeUpdateAnimation(float Dt) override;
protected:
    virtual FAnimInstanceProxy* CreateAnimInstanceProxy() override {return new FLakeFaceProxy(this);}
private:
    FLakeSpeechTrack Speech;
    float Press=0,Stretch=0,Bite=0,Exertion=0,Focus=0,SpeechStress=0;
    float BlinkDue=.5f,BlinkAge=1,GlanceDue=0;
    float Side=0,Up=0,Jaw=0,Round=0,Brow=0;
    int32 BlinkCount=0,GlanceCount=0;
};
