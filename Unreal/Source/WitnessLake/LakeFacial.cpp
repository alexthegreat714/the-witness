#include "LakeFacial.h"
#include "LakeMission.h"
#include "LakeStory.h"
#include "Components/SkeletalMeshComponent.h"
#include "EngineUtils.h"

// The neck is copied in local space as in Witness/VillagerAnim. Making the
// face a leader-pose follower instead suppresses the separate facial rig.
void FLakeFaceProxy::PreUpdate(UAnimInstance* Owner,float Dt)
{
    FAnimInstanceProxy::PreUpdate(Owner,Dt);
    const auto* Rig=CastChecked<ULakeFacial>(Owner);
    Controls=Rig->Controls;
    USkeletalMeshComponent* Parent=Rig->Body.Get();
    USkeletalMeshComponent* Mesh=Owner->GetSkelMeshComponent();
    if(!Parent||!Mesh)return;
    if(BodyIndex.Num()!=Mesh->GetNumBones())
    {
        BodyIndex.SetNum(Mesh->GetNumBones());
        for(int32 I=0;I<BodyIndex.Num();++I)
        {
            const FName Joint=Mesh->GetBoneName(I);
            const int32 Source=Parent->GetBoneIndex(Joint);
            BodyIndex[I]=Source>=0&&Mesh->GetParentBone(Joint)==Parent->GetParentBone(Joint)?Source:INDEX_NONE;
        }
    }
    const TArrayView<const FTransform> From=Parent->GetBoneSpaceTransformsView();
    BodyPose.Reset(From.Num());
    BodyPose.Append(From.GetData(),From.Num());
}

bool FLakeFaceProxy::Evaluate(FPoseContext& Output)
{
    Output.ResetToRefPose();
    const FBoneContainer& Bones=Output.Pose.GetBoneContainer();
    for(const FCompactPoseBoneIndex B:Output.Pose.ForEachBoneIndex())
    {
        const int32 I=Bones.MakeMeshPoseIndex(B).GetInt();
        if(BodyIndex.IsValidIndex(I)&&BodyPose.IsValidIndex(BodyIndex[I]))Output.Pose[B]=BodyPose[BodyIndex[I]];
    }
    for(const auto& Pair:Controls)Output.Curve.Set(Pair.Key,Pair.Value);
    return true;
}

void ULakeFacial::NativeUpdateAnimation(float Dt)
{
    Super::NativeUpdateAnimation(Dt);
    AActor* Person=GetOwningActor();
    if(!Person||!Body.IsValid()||Person->IsHidden()||Dt<=0)return;
    Dt=FMath::Min(Dt,.1f);
    if(!Mission.IsValid()||Mission->IsActorBeingDestroyed())
    {
        Mission.Reset();
        for(TActorIterator<ALakeMission> It(GetWorld());It;++It)
            if(It->Story&&!It->IsActorBeingDestroyed()){Mission=*It;break;}
    }
    const ULakeStory* Record=Mission.IsValid()?Mission->Story.Get():nullptr;
    const FName ActiveRole=Person->ActorHasTag(TEXT("LakePlayer"))?FName(TEXT("player")):Role;
    const bool Talking=Record&&!Record->Words.IsEmpty()&&Record->Choices.IsEmpty()&&
        !ActiveRole.IsNone()&&ActiveRole==FName(*Record->Speaker);
    // A caption is our only timing source. Consonant closures, pauses and
    // rounded vowels follow the line; a skipped line immediately releases.
    if(Talking&&LastLine!=Record->Lines){Since=0;LastLine=Record->Lines;}
    Since+=Dt;
    float Open=0,Purse=0,Lift=0;
    if(Talking)
    {
        const FString& S=Record->Words;
        const float T=Since*Record->Pace/(1.1f+.052f*S.Len());
        const int32 Index=FMath::FloorToInt(T*S.Len());
        if(S.IsValidIndex(Index))
        {
            const TCHAR C=FChar::ToLower(S[Index]);
            const bool Closed=!FChar::IsAlpha(C)||C=='b'||C=='p'||C=='m';
            const bool Wide=C=='a'||C=='e'||C=='i'||C=='y';
            Open=Closed?0.f:(Wide?.26f:.123f)*(Record->bWhisper?.56f:1.f);
            Purse=C=='o'||C=='u'||C=='w'?.225f:0.f;
            Lift=(S.Contains(TEXT("?"))?.22f:.09f)*FMath::Sin(PI*T);
        }
    }
    auto Follow=[Dt](float& Value,float Goal,float Speed){Value+=(Goal-Value)*(1.f-FMath::Exp(-Speed*Dt));};
    Follow(Jaw,Open,Open>Jaw?16.f:25.f);Follow(Round,Purse,15.f);Follow(Brow,Lift,7.f);
    // Each person has their own intervals. Both eyes track the same target.
    const auto Scatter=[this](int N){return FMath::Frac(Seed*9.37f+N*.61803399f);};
    if((BlinkDue-=Dt)<=0)
    {
        BlinkAge=0;
        BlinkDue=2.4f+3.2f*Scatter(++BlinkCount);
    }
    BlinkAge+=Dt;
    const float Shut=FMath::SmoothStep(0.f,.069f,BlinkAge)*(1.f-FMath::SmoothStep(.088f,.218f,BlinkAge));
    if((GlanceDue-=Dt)<=0)
    {
        GlanceDue=.65f+1.6f*Scatter(++GlanceCount);
        Up=.065f*(Scatter(GlanceCount*3)-.5f);
    }
    const float Lead=GetWorld()->GetTimeSeconds()-LastLook<.12f?Look:0.f;
    Follow(Side,Lead+.078f*(Scatter(GlanceCount*5)-.5f),29.f);
    Controls.Reset(23);
    Controls.Emplace(TEXT("CTRL_expressions_jawOpen"),Jaw);
    const auto Pair=[this](FName L,FName R,float V)
    {
        V=FMath::Clamp(V,0.f,1.f);
        Controls.Emplace(L,V);Controls.Emplace(R,V);
    };
    Pair(TEXT("CTRL_expressions_eyeBlinkL"),TEXT("CTRL_expressions_eyeBlinkR"),Shut);
    Pair(TEXT("CTRL_expressions_eyeLookLeftL"),TEXT("CTRL_expressions_eyeLookLeftR"),-Side);
    Pair(TEXT("CTRL_expressions_eyeLookRightL"),TEXT("CTRL_expressions_eyeLookRightR"),Side);
    Pair(TEXT("CTRL_expressions_eyeLookUpL"),TEXT("CTRL_expressions_eyeLookUpR"),Up);
    Pair(TEXT("CTRL_expressions_eyeLookDownL"),TEXT("CTRL_expressions_eyeLookDownR"),-Up+.07f*Shut);
    Pair(TEXT("CTRL_expressions_browRaiseInL"),TEXT("CTRL_expressions_browRaiseInR"),Brow);
    Pair(TEXT("CTRL_expressions_browRaiseOuterL"),TEXT("CTRL_expressions_browRaiseOuterR"),.6f*Brow);
    Pair(TEXT("CTRL_expressions_mouthLipsPurseUL"),TEXT("CTRL_expressions_mouthLipsPurseUR"),Round);
    Pair(TEXT("CTRL_expressions_mouthLipsPurseDL"),TEXT("CTRL_expressions_mouthLipsPurseDR"),Round*.87f);
}
