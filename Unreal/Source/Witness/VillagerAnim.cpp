#include "VillagerAnim.h"
#include "AnimationRuntime.h"
#include "Animation/AttributesRuntime.h"
#include "Animation/AnimationPoseData.h"
#include "TwoBoneIK.h"

void UVillagerAnim::NativeUpdateAnimation(float Dt)
{
    // Slower walking takes shorter steps as well as fewer. Blending toward the
    // standing pose shortens the stride, and the clock makes up the rest, so a
    // planted foot moves back exactly as fast as the ground.
    const double Rate=FMath::Clamp(Speed/Recorded,0.,1.4);
    const float Goal=float(FMath::Min(1.,FMath::Pow(Rate,.6)));
    Mix+=(Goal-Mix)*(1.f-FMath::Exp(-7.f*Dt));
    if(Idle)IdleAt=FMath::Fmod(IdleAt+Dt,double(Idle->GetPlayLength()));
    Pace=FMath::Min(1.5,Rate/FMath::Max(.2,double(Mix)));
    if(Walk)WalkAt=FMath::Fmod(WalkAt+Dt*Pace,double(Walk->GetPlayLength()));
}

void FVillagerProxy::PreUpdate(UAnimInstance* Owner,float Dt)
{
    FAnimInstanceProxy::PreUpdate(Owner,Dt);
    const auto* A=CastChecked<UVillagerAnim>(Owner);
    Idle=A->Idle;Walk=A->Walk;IdleAt=A->IdleAt;WalkAt=A->WalkAt;Mix=A->Mix;Act=A->Act;
}

// Mixing standing with walking straightens the legs, which would push the feet
// into the ground. Each leg bends just enough to keep its own foot on top of it.
static void PlantFeet(FCompactPose& Pose,const FCompactPose& Standing)
{
    const FBoneContainer& Bones=Pose.GetBoneContainer();
    FCSPose<FCompactPose> Now,Stand;
    Now.InitPose(Pose);Stand.InitPose(Standing);
    const TCHAR* Names[2][4]={{TEXT("thigh_l"),TEXT("calf_l"),TEXT("foot_l"),TEXT("ball_l")},{TEXT("thigh_r"),TEXT("calf_r"),TEXT("foot_r"),TEXT("ball_r")}};
    FCompactPoseBoneIndex B[2][4]={{FCompactPoseBoneIndex(INDEX_NONE),FCompactPoseBoneIndex(INDEX_NONE),FCompactPoseBoneIndex(INDEX_NONE),FCompactPoseBoneIndex(INDEX_NONE)},
        {FCompactPoseBoneIndex(INDEX_NONE),FCompactPoseBoneIndex(INDEX_NONE),FCompactPoseBoneIndex(INDEX_NONE),FCompactPoseBoneIndex(INDEX_NONE)}};
    double Low[2]={1e9,1e9};
    for(int S=0;S<2;++S)
    {
        for(int I=0;I<4;++I)
        {
            const int32 At=Bones.GetPoseBoneIndexForBoneName(Names[S][I]);
            if(At==INDEX_NONE)return;
            B[S][I]=Bones.MakeCompactPoseIndex(FMeshPoseBoneIndex(At));
            if(!Pose.IsValidIndex(B[S][I]))return;
        }
        // Heel, ball and toe tip, where they touch the ground when he stands.
        const TPair<int,double> Touch[]={{2,-5.},{3,0.},{3,7.}};
        for(const auto& T:Touch)
        {
            const FTransform Rest=Stand.GetComponentSpaceTransform(B[S][T.Key]);
            FVector P=Rest.GetLocation();
            P.Y+=T.Value;P.Z=0.;
            Low[S]=FMath::Min(Low[S],Now.GetComponentSpaceTransform(B[S][T.Key]).TransformPosition(Rest.InverseTransformPosition(P)).Z);
        }
    }
    const double Rise=(Low[0]>0. && Low[1]>0.)?-FMath::Min(Low[0],Low[1]):-FMath::Max(FMath::Min(Low[0],0.),FMath::Min(Low[1],0.));
    for(int S=0;S<2;++S)
    {
        const double Lift=-Low[S]-Rise;
        if(Lift<.05)continue;
        FTransform Hip=Now.GetComponentSpaceTransform(B[S][0]),Knee=Now.GetComponentSpaceTransform(B[S][1]),Foot=Now.GetComponentSpaceTransform(B[S][2]);
        const FTransform Pelvis=Now.GetComponentSpaceTransform(Pose.GetParentBoneIndex(B[S][0]));
        AnimationCore::SolveTwoBoneIK(Hip,Knee,Foot,Knee.GetLocation()+FVector(0,30,0),Foot.GetLocation()+FVector(0,0,Lift),false,1.,1.);
        Pose[B[S][0]]=Hip.GetRelativeTransform(Pelvis);
        Pose[B[S][1]]=Knee.GetRelativeTransform(Hip);
        Pose[B[S][2]]=Foot.GetRelativeTransform(Knee);
    }
    Pose[FCompactPoseBoneIndex(0)].AddToTranslation(FVector(0,0,Rise));
}

// Lean and turn the chest, aim the head, then take each palm to where the work is.
static void Perform(FCompactPose& Pose,const FVillagerAct& Act)
{
    const FBoneContainer& Bones=Pose.GetBoneContainer();
    auto Find=[&](const TCHAR* Name)
    {
        const int32 At=Bones.GetPoseBoneIndexForBoneName(Name);
        return At==INDEX_NONE?FCompactPoseBoneIndex(INDEX_NONE):Bones.MakeCompactPoseIndex(FMeshPoseBoneIndex(At));
    };
    // Turn one joint in the villager's own space. Everything above it follows.
    auto Turn=[&](const TCHAR* Name,const FQuat& Q)
    {
        const FCompactPoseBoneIndex B=Find(Name);
        if(!Pose.IsValidIndex(B))return;
        FQuat Above=FQuat::Identity;
        for(auto P=Pose.GetParentBoneIndex(B);Pose.IsValidIndex(P);P=Pose.GetParentBoneIndex(P))
            Above=Pose[P].GetRotation()*Above;
        Pose[B].SetRotation((Above.Inverse()*Q*Above*Pose[B].GetRotation()).GetNormalized());
    };
    auto Part=[](const FQuat& Q,double Share){return FQuat::Slerp(FQuat::Identity,Q,Share);};
    for(const TCHAR* Name:{TEXT("spine_01"),TEXT("spine_02"),TEXT("spine_04")})Turn(Name,Part(Act.Chest,1./3.));
    const FQuat Neck=(Act.Skull*Act.Chest.Inverse()).GetNormalized();
    Turn(TEXT("neck_01"),Part(Neck,.3));
    Turn(TEXT("neck_02"),Part(Neck,.3));
    Turn(TEXT("head"),Part(Neck,.4));
    if(Act.Reach[0]<.01f && Act.Reach[1]<.01f)return;
    FCSPose<FCompactPose> Now;
    Now.InitPose(Pose);
    const TCHAR* Names[2][4]={{TEXT("upperarm_l"),TEXT("lowerarm_l"),TEXT("hand_l"),TEXT("middle_01_l")},
        {TEXT("upperarm_r"),TEXT("lowerarm_r"),TEXT("hand_r"),TEXT("middle_01_r")}};
    for(int S=0;S<2;++S)
    {
        if(Act.Reach[S]<.01f)continue;
        const FCompactPoseBoneIndex A=Find(Names[S][0]),B=Find(Names[S][1]),C=Find(Names[S][2]),D=Find(Names[S][3]);
        if(!Pose.IsValidIndex(A) || !Pose.IsValidIndex(B) || !Pose.IsValidIndex(C) || !Pose.IsValidIndex(D))continue;
        const FTransform Above=Now.GetComponentSpaceTransform(Pose.GetParentBoneIndex(A));
        const FTransform Upper=Now.GetComponentSpaceTransform(A),Lower=Now.GetComponentSpaceTransform(B),Hand=Now.GetComponentSpaceTransform(C);
        const FVector Palm=Hand.InverseTransformPosition(FMath::Lerp(Hand.GetLocation(),Now.GetComponentSpaceTransform(D).GetLocation(),.8));
        const FTransform Grip=Hand.GetRelativeTransform(Lower);
        const FVector Goal=FMath::Lerp(Hand.TransformPosition(Palm),Act.Palm[S],double(Act.Reach[S]));
        // The elbow hangs below the line of the arm, a little out from the ribs.
        const double Out=S?-1.:1.;
        const FVector Hang=(Upper.GetLocation()+Goal)*.5+FVector(Out*16.,-14.,-34.);
        const FVector Elbow=FMath::Lerp(Lower.GetLocation(),Hang,double(Act.Reach[S]));
        FTransform U=Upper,L=Lower,H=Hand;
        // The palm rides ahead of the wrist, so aim again once the hand has turned.
        for(int Pass=0;Pass<3;++Pass)
        {
            const FVector Wrist=Goal-H.TransformVector(Palm);
            U=Upper;L=Lower;FTransform W=Hand;
            AnimationCore::SolveTwoBoneIK(U,L,W,Elbow,Wrist,false,1.,1.);
            H=Grip*L;
            const FVector Along=(H.GetLocation()-L.GetLocation()).GetSafeNormal();
            H.SetRotation(FQuat(Along,Act.Twist[S]*Act.Reach[S])*H.GetRotation());
        }
        Pose[A]=U.GetRelativeTransform(Above);
        Pose[B]=L.GetRelativeTransform(U);
        Pose[C]=H.GetRelativeTransform(L);
    }
}

bool FVillagerProxy::Evaluate(FPoseContext& Output)
{
    if(!Idle || !Walk)return false;
    FAnimationPoseData Out(Output);
    if(Mix<.002f)
    {
        Idle->GetAnimationPose(Out,FAnimExtractContext(IdleAt,false));
        if(Act.On)Perform(Output.Pose,Act);
        return true;
    }
    FPoseContext A(Output),B(Output);
    FAnimationPoseData Still(A),Going(B);
    Idle->GetAnimationPose(Still,FAnimExtractContext(IdleAt,false));
    Walk->GetAnimationPose(Going,FAnimExtractContext(WalkAt,false));
    FAnimationRuntime::BlendTwoPosesTogether(Still,Going,1.f-Mix,Out);
    // The street moves the villager. The recording only supplies the steps.
    const FCompactPoseBoneIndex Root(0);
    FVector P=Output.Pose[Root].GetTranslation();
    P.X=P.Y=0.;
    Output.Pose[Root].SetTranslation(P);
    PlantFeet(Output.Pose,A.Pose);
    if(Act.On)Perform(Output.Pose,Act);
    return true;
}

void FVillagerFaceProxy::PreUpdate(UAnimInstance* Owner,float Dt)
{
    FAnimInstanceProxy::PreUpdate(Owner,Dt);
    const auto* A=CastChecked<UVillagerFace>(Owner);
    Curves=A->Curves;
    auto* Source=A->Body.Get();
    const auto* Mine=Owner->GetSkelMeshComponent();
    if(!Source || !Mine)return;
    if(From.Num()!=Mine->GetNumBones())
    {
        From.SetNum(Mine->GetNumBones());
        for(int32 I=0;I<From.Num();++I)
        {
            const FName Name=Mine->GetBoneName(I);
            const int32 At=Source->GetBoneIndex(Name);
            From[I]=At>=0 && Source->GetParentBone(Name)==Mine->GetParentBone(Name)?At:INDEX_NONE;
        }
    }
    const TArrayView<const FTransform> Local=Source->GetBoneSpaceTransformsView();
    Body=TArray<FTransform>(Local.GetData(),Local.Num());
}

bool FVillagerFaceProxy::Evaluate(FPoseContext& Output)
{
    Output.ResetToRefPose();
    const FBoneContainer& Bones=Output.Pose.GetBoneContainer();
    for(const FCompactPoseBoneIndex B:Output.Pose.ForEachBoneIndex())
    {
        const int32 Mesh=Bones.MakeMeshPoseIndex(B).GetInt();
        if(From.IsValidIndex(Mesh) && Body.IsValidIndex(From[Mesh]))Output.Pose[B]=Body[From[Mesh]];
    }
    for(const auto& C:Curves)Output.Curve.Set(C.Key,C.Value);
    return true;
}
