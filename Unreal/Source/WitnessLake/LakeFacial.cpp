#include "LakeFacial.h"
#include "LakeVoices.h"
#include "LakeContact.h"
#include "LakeMission.h"
#include "LakeStory.h"
#include "Components/SkeletalMeshComponent.h"
#include "EngineUtils.h"
#include "AnimationRuntime.h"
#include "Animation/AttributesRuntime.h"
#include "Animation/AnimationPoseData.h"
#include "Animation/AnimSequence.h"
#include "Engine/SkeletalMesh.h"
#include "Misc/CommandLine.h"
#include "TwoBoneIK.h"
#include "LakeGripAims.inl"
#include "LakeHandOff.inl"
#include "LakeSpeech.inl"
#include "LakePerformance.h"
#include "LakeExchange.inl"
namespace
{
    // The promoted elder uses Cook's seated clip. Read only the immutable
    // clip identity in Evaluate, never the town actor or its components.
    bool LakeSeatedIdle(const UAnimSequence* Sequence)
    {
        static const FName Sitting(TEXT("A_Cook_Sit"));
        return Sequence&&Sequence->GetFName()==Sitting;
    }

    LakeExchange::FReply SellerReply(const ULakeStory* Story,int32 Person,float Reach)
    {
        using namespace LakeExchange;
        const auto* Tone=Story->Voices.Find(TEXT("counter_tone"));
        const EMood Mood=Tone&&*Tone==TEXT("firm")?EMood::Firm:
            Tone&&*Tone==TEXT("warm")?EMood::Gratitude:
            Tone&&*Tone==TEXT("concern")?EMood::Concern:
            Story->Words.Contains(TEXT("?"))?EMood::Question:
            Story->Words.Contains(TEXT("!"))?EMood::Open:EMood::Neutral;
        return Sample(Mood,Story->SpeechSeconds(),1.1f+.052f*Story->Words.Len(),
            float(FResidentTurn::Vary(Person,Story->Lines+532)),Reach);
    }
}

void FLakeIdleProxy::PreUpdate(UAnimInstance* Owner,float Dt)
{
    FAnimInstanceProxy::PreUpdate(Owner,Dt);
    auto* Idle=CastChecked<ULakeIdle>(Owner);
    Clip=Idle->Clip;
    if(!Clip||Dt<=0)return;
    const auto Rand=[Idle](int K){return float(FResidentTurn::Vary(Idle->Person,K));};
    const float Now=Owner->GetWorld()->GetTimeSeconds();
    const int Epoch=FMath::FloorToInt(Now/3.7f);
    Idle->Time=Time=FMath::Fmod(Idle->Time+Dt*(.81+.36*Rand(Epoch+48)),double(Clip->GetPlayLength()));
    StrideClip=Idle->TradeWalk;
    StrideAt=Idle->ClothPhase;
    StrideMix=Idle->ClothStride;
    if(Idle->TradeContact)Idle->TradeContact(*Idle,Dt);
    GripPose=Idle->GripPose;
    Brace=Idle->Brace;
    Brace.Support=FMath::SmoothStep(0.f,1.f,Brace.Support);
    Brace.Extend=FMath::SmoothStep(0.f,1.f,Brace.Extend);
    Brace.Attend=FMath::SmoothStep(0.f,1.f,Brace.Attend);
    auto* Face=Idle->Face.Get();
    const auto* Story=Face&&Face->Mission.IsValid()?Face->Mission->Story.Get():nullptr;
    const bool Talking=Story&&!Story->Words.IsEmpty()&&Story->Choices.IsEmpty()&&Face&&!Face->Role.IsNone()&&Face->Role==FName(*Story->Speaker);
    const bool Tracking=Now-Idle->Mark<.15f;
    const bool Addressing=StrideClip&&Tracking&&Now-Idle->MeetAt<.15f&&!Idle->Work&&GripPose.Reach<.01f;
    const float Since=Now-Idle->MeetSince;
    // Catch the buyer's eye first. Unwind the head after them, letting
    // the underlying clip keep the small tilt and weight of the body.
    const float Settle=Addressing?FMath::SmoothStep(.05f,.24f,Since):0.f;
    Meet+=(Settle-Meet)*(1.f-FMath::Exp(-Dt*(Addressing?17.f:11.f)));
    if(Addressing)
    {
        if(const USkeletalMeshComponent* Body=Idle->GetSkelMeshComponent())
        {
            static const FName HeadJoint(TEXT("head"));
            const auto& Space=Body->GetComponentTransform();
            const FVector Eye=Body->GetSocketLocation(HeadJoint)+FVector(0,0,7.);
            const FVector Sight=Space.InverseTransformVectorNoScale(Idle->EyeTarget-Eye);
            const float Pitch=FMath::Clamp(float(FMath::Atan2(Sight.Z,FMath::Max(25.,Sight.Size2D()))),-.40f,.34f);
            const float Yaw=FMath::Clamp(float(FMath::Atan2(-Sight.X,Sight.Y)),-1.07f,1.07f);
            const float Ease=Since<=Dt?1.f:1.f-FMath::Exp(-Dt*12.f);
            MeetPitch+=(Pitch-MeetPitch)*Ease;
            MeetYaw+=(Yaw-MeetYaw)*Ease;
        }
    }
    // A quest giver can face a passerby for minutes. Reserve uninterrupted
    // attention for dialogue or a pivot still in progress.
    const bool Speaking=Talking||(Tracking&&Story&&(!Story->Words.IsEmpty()||Story->Choices.Num()));
    const bool Turning=Tracking&&(FMath::Abs(Idle->Head)>.32f||Idle->Load[0]+Idle->Load[1]>.01f);
    const float Phase=Now*(.134f+.041f*Rand(22))+Rand(3)+.13f*FMath::Sin(Now*.37f+Rand(7)*6.f);
    const int Action=FMath::FloorToInt(Phase);
    const float Each=FMath::Frac(Phase);
    const auto Hold=[Each](float A,float B,float C,float D)
    {
        return FMath::SmoothStep(A,B,Each)*(1.f-FMath::SmoothStep(C,D,Each));
    };
    // Alternate active and quiet beats. One hand can settle at the sash,
    // brush a sleeve, or inspect the palm over the underlying idle clip.
    const int Motif=(Action%2==0?0:3)+FMath::Min(2,int(3*Rand(Action+200)));
    const float Side=Rand(Action+100)<.5f?-1.f:1.f;
    const bool Busy=Speaking||Turning||(StrideClip&&(!Idle->bFree||Idle->Work||GripPose.Reach>0||StrideMix>.015f||Tracking||Brace.Support>0));
    const bool Seated=LakeSeatedIdle(Clip);
    const float Shift=(Busy||Seated)?0.f:Hold(.03f,.18f,.58f+Rand(Action+72)*.21f,.95f);
    const float LookAway=Busy?0.f:Hold(.10f,.17f,.29f+Rand(Action+36)*.23f,.61f);
    const float Engage=Idle->bFree&&!Busy&&!Seated?Hold(.16f,.28f,.46f,.63f):0.f;
    const float BrushStroke=Hold(.32f,.39f,.41f,.49f);
    const float Scan=Motif==1?-.19f:Motif==2?.21f:Motif==5?.71f:.35f+.2f*Rand(Action+39);
    const float Dip=Motif==2?-.41f:Motif==1?-.31f:Motif==3?-.18f:.09f*(Rand(Action+52)-.5f);
    const float Watch=LookAway*Scan*Side;
    if(Face)
    {
        Face->IdleLook=!Busy?.14f*(Watch-Head)+.083f*Watch:0.f;
        Face->IdleDown=-Dip*LookAway*.44f;
        if(StrideClip&&Tracking&&!Idle->Work)
        {
            // Look toward the person before the neck finishes turning.
            Face->IdleLook=FMath::Clamp((Idle->Head-Head)*.44f+.09f*Idle->Head,-.27f,.27f);
            Face->IdleDown=0.f;
        }
    }
    auto Move=[Dt](float& V,float Target,float Rate){V+=(Target-V)*(1.f-FMath::Exp(-Dt*Rate));};
    const int Line=Story?Story->Lines:0;
    if(SpeechLine!=Line){SpeechAge=0;SpeechLine=Line;}
    SpeechAge+=Dt;
    // One accent per short line, a separate reply beat on longer phrases.
    // Start closing the gesture before the next speaker takes the floor.
    const float Duration=Talking?(1.1f+.052f*Story->Words.Len())/FMath::Max(.1f,Story->Pace):1.f;
    const float Part=Talking?Story->SpeechSeconds()/(1.1f+.052f*Story->Words.Len()):SpeechAge/Duration;
    const bool AtCounter=Talking&&StrideClip&&!Turning&&StrideMix<.015f;
    const auto Reply=AtCounter?SellerReply(Story,Idle->Person,GripPose.Reach):LakeExchange::FReply{};
    const float Accent=.18f+.26f*Rand(Line+19);
    const float Stress=1.f-FMath::SmoothStep(.025f,.22f,FMath::Abs(Part-Accent));
    const float ReturnBeat=Duration>2.8f?(1.f-FMath::SmoothStep(.02f,.16f,FMath::Abs(Part-.73f)))*Rand(Line+33):0.f;
    // A thought gathers before the arm lifts. Drop the arm between
    // clauses instead of holding the same semi-raised silhouette.
    const float Beat=Talking?(.13f+.79f*Stress+.55f*ReturnBeat)*FMath::SmoothStep(0.f,.13f,Part)*(1.f-FMath::SmoothStep(.79f,.98f,Part))*
        (Story->bWhisper?.41f:1.f):0.f;
    // Let recorded weight, ribcage and head rhythms fill quiet pauses.
    // Hands on a prop, a planted step and directed gaze retain authority.
    const auto RestPose=LakePerformance::Sample(Idle->Person,Now);
    // Keep a trace of the captured breathing and weight changes during long menu pauses.
    const float RestMix=!Busy?.83f:(Addressing||Speaking)&&!Turning&&StrideMix<.015f&&
        !Idle->Work&&GripPose.Reach<.001f&&Brace.Support<.001f?(Talking?.24f:.34f):0.f;
    const float PivotMix=Tracking?1.f-StrideMix:0.f;
    const float Support=Brace.Support,Stretch=Brace.Extend*(1.f-.34f*Brace.Retract);
    const int Strong=Rand(Line+15)<.52f?1:0;
    const float Emphasis=AtCounter?Reply.Hand*2.6f:Idle->bFree?Beat:0.f;
    const float LeadSide=AtCounter||Strong==1?1.f:-1.f;
    Move(Weight,Seated?0.f:Side*Shift*(1.03f+Rand(Action+14)*.78f)+RestPose.Lateral*RestMix-2.1f*Support+1.25f*Stretch,Turning?14.f:6.f);
    TurnLoad=PivotMix*Idle->Support;
    Drop=PivotMix*Idle->Drop;
    Move(Roll,Side*Shift*(Motif==4?.061f:.025f)+RestPose.Roll*RestMix+.046f*Support,7.f);
    Move(Ribs,(Tracking?Idle->Ribs:0.f)+.32f*Watch-.039f*Side*Shift+RestPose.Chest*RestMix-.31f*Stretch-.085f*Emphasis*LeadSide,8.f);
    Move(Head,(Tracking?Idle->Head*(Addressing?FMath::SmoothStep(.03f,.17f,Since):1.f):Brace.Look*Brace.Attend)+Watch+RestPose.Head*RestMix,14.f);
    Move(Lean,(AtCounter?-Reply.Chest:-.07f*Beat)+.29f*Dip*LookAway+.023f*Shift+RestPose.Lean*RestMix-.19f*Support-.25f*Stretch,7.f);
    const float Reaction=AtCounter?Reply.Nod-.052f*Reply.Check:Talking?Beat*(Rand(Line+14)<.5f?-.108f:.082f):-.056f*Stress;
    // One small acknowledgement rather than a looping nod.
    const float DipTime=.33f+.13f*Rand(94);
    const float Acknowledge=Addressing&&!Speaking?(.042f+.039f*Rand(72))*
        FMath::SmoothStep(DipTime,DipTime+.17f,Since)*(1.f-FMath::SmoothStep(DipTime+.17f,DipTime+.46f,Since)):0.f;
    Move(Nod,(Speaking?-.025f+Reaction:0.f)-Acknowledge+Dip*LookAway+RestPose.Nod*RestMix-
        Brace.Attend*(Addressing?.055f:.44f),10.f);
    // A spoken counter reply unfolds one hand toward the customer. Only
    // start once the goods are down, and release after the line changes.
    const bool Free=AtCounter&&GripPose.Reach<.01f&&Brace.Support<.01f&&!Idle->Work;
    const FString* Tone=Free?Story->Voices.Find(TEXT("counter_tone")):nullptr;
    const bool Thanks=Tone&&*Tone==TEXT("warm");
    // Acknowledge with the hand near the sternum, then open toward
    // the buyer. A routine offer stays low and indicates the goods.
    Move(ExplainWarm,Thanks?1.f:0.f,Thanks?14.f:5.f);
    Move(Explain,Free?FMath::Clamp(Reply.Hand*(Thanks?4.28f:3.35f),0.f,1.f):0.f,Free?9.f:5.8f);
    Move(ExplainPalm,Explain,7.f);
    for(int I=0;I<2;++I)
    {
        const bool Active=(I==1)==(Side>0);
        const float Rest=Active&&Motif==4?.19f*Shift:0.f;
        const float Reach=Active?Engage:0.f;
        Move(Belt[I],Motif==0&&Active&&Idle->bFree?Shift:0.f,8.f);
        Move(Brush[I],Motif==1?Reach:0.f,10.f);
        Move(Check[I],Motif==2?Reach:0.f,9.f);
        Move(Wrist[I],BrushStroke*Reach,10.f);
        const float Gesture=(AtCounter?Reply.Hand:Beat)*(Strong==I?1.f:Rand(Line+8)*.57f);
        // Keep the elbow soft on the return. The idle channels decay into
        // the same pose used to acknowledge the next customer, so the last
        // IK frame and the first free frame have a common animation base.
        const bool Returning=GripPose.Reach>0&&(!Idle->Work||Idle->Completion>.79f);
        const float Follow=Returning?LakeHandOff::Sample(GripPose.Kind,GripPose.Stock,I,GripPose.Reach,GripPose.Close).Follow:0.f;
        const float FreeArm=AtCounter?Gesture:Idle->bFree?Gesture*(.8f+.18f*Rand(Line+25))+Rest:0.f;
        Move(Arm[I],FMath::Max(FreeArm,Follow),Returning?10.f:Talking?9.f:5.f);
        Move(Spread[I],Gesture*(.20f+.23f*Rand(Line+18))+.38f*Rest,6.f);
        // Shoulder leads the elbow. The palm finishes its rotation
        // after the elbow opens, then uncurls on the return.
        Move(ElbowBeat[I],Arm[I],Arm[I]>ElbowBeat[I]?14.f:9.f);
        Move(HandBeat[I],ElbowBeat[I],11.f);
        Lift[I]=PivotMix*Idle->Load[I];
        Plant[I]=Idle->Plant[I]*PivotMix;
    }
    if(StrideClip)
    {
        // Begin looking at the job before lifting either hand, then look
        // back at the customer before both hands have settled.
        const int Job=Idle->Work;
        const float P=Idle->Completion;
        const float S=Idle->WorkSide;
        const auto Window=[P](float A,float B,float C,float D)
        {
            return FMath::SmoothStep(A,B,P)*(1.f-FMath::SmoothStep(C,D,P));
        };
        const float Bow=Job?Window(.01f,.16f,.64f,.91f):0.f;
        const float Offer=Job==3?Window(.23f,.48f,.61f,.77f):0.f;
        const float ShiftGoods=FMath::SmoothStep(.28f,.69f,P);
        if(Face&&Job)
        {
            // The gaze leads the lift. When offering a sample, check the
            // customer's reaction before bringing the hands back down.
            const float CheckBuyer=Job==3?Window(.18f,.36f,.59f,.75f):0.f;
            const float Inspect=Job==2?Window(.22f,.42f,.62f,.80f):0.f;
            const float Attend=Window(0.f,.08f,.73f,.91f)*(1.f-CheckBuyer);
            const float GoodsSide=Job==1?.10f-.2f*FMath::SmoothStep(.24f,.56f,P):.047f;
            Face->IdleDown=Attend*(.33f-.13f*Inspect)-.085f*CheckBuyer;
            Face->IdleLook=Attend*S*GoodsSide;
        }
        const float Stroke=FMath::Sin(PI*6.f*(P-.2f))*Window(.2f,.32f,.65f,.79f);
        const bool Holding=GripPose.Reach>0;
        if(Holding)
        {
            // Bring both shoulders to the work board, and straighten a little
            // on the lift. The underlying idle can have a shoulder well back.
            const float Load=GripPose.Reach;
            Move(Weight,S*ShiftGoods*Load*.75f,18.f);
            Move(Lean,-Load*(.34f-.18f*Window(.30f,.51f,.60f,.77f)),30.f);
            Move(Head,S*(Job==1?.13f-.24f*ShiftGoods:.06f)*(Bow-Offer),28.f);
            Move(Nod,-.60f*Bow+.49f*Offer,28.f);
            Move(Ribs,.055f*S*Load,24.f);
        }
        else if(Job)
        {
            Move(Weight,S*Bow*(Job==1?1.9f-3.6f*ShiftGoods:1.6f),18.f);
            Move(Lean,-Bow*(Job==1?.25f:Job==3?.14f:.092f),30.f);
            Move(Head,S*(Job==1?.28f-.54f*ShiftGoods:.17f)*(Bow-Offer),40.f);
            Move(Nod,-(Job==3?.29f:.47f)*Bow+.34f*Offer,38.f);
            Move(Ribs,S*(Job==1?.15f-.26f*ShiftGoods:.10f)*Bow,24.f);
        }
        for(int I=0;I<2;++I)
        {
            const float Out=I?-1.f:1.f;
            const bool Lead=Out*S<0;
            const float A=Lead?Window(.085f,.31f,.7f,.96f):Window(.03f,.235f,.74f,.98f);
            FVector Aim(Out*16,22,-37);
            float Twist=.11f,Grip=.06f,Reach=Job?A:0.f;
            // Wrist targets relative to the midpoint of the shoulders.
            // Use different paths for the support hand and working hand.
            switch(Job)
            {
            case 1: // Separate and gather with a low reach across the body.
                Aim=Lead?FVector(Out*(19-18*ShiftGoods),38+4*Bow,-36+9*Window(.31f,.48f,.53f,.68f)):
                    FVector(Out*19,31,-34+6*ShiftGoods);
                Grip=.24f*Window(.26f,.37f,.52f,.66f); Twist=-.34f;break;
            case 2: // Inspect the fingertips, rotating the palm closer to the face.
            {
                const float Raise=Window(.23f,.46f,.63f,.8f);
                Aim=Lead?FVector(Out*(13-5*Raise),34,-34+26*Raise):FVector(Out*13,24,-31);
                Twist=Lead?.48f+.66f*Raise:.24f;Grip=Lead?.16f:.04f;break;
            }
            case 3: // Present the goods, elbow leading, hand opening last.
                Aim=Lead?FVector(Out*(9+12*Offer),30+14*Offer,-36+17*Offer):FVector(Out*17,16,-36);
                Twist=Lead?.46f+.67f*Offer:.04f;Grip=Lead?.12f*(1.f-Offer):.05f;break;
            case 4: // Count against the other palm.
                Aim=Lead?FVector(Out*(13-6*ShiftGoods),34,-19+3*Stroke):FVector(Out*10,32,-27);
                Twist=Lead?-.43f:1.05f;Grip=Lead?.42f:.105f;break;
            case 5: // Draw the free hand along the opposite wrist to dry it.
                Aim=Lead?FVector(Out*(-2+4*Stroke),28+4*Stroke,-22+1.5f*Stroke):FVector(Out*14,31,-26);
                Twist=Lead?-.45f:.61f;Grip=.14f;break;
            }
            if(Job)ReachAt[I]=FMath::Lerp(ReachAt[I],Aim,1.-FMath::Exp(-Dt*31.));
            Move(Touch[I],Holding?0.f:Reach,Job?24.f:13.f);
            Move(PalmTurn[I],Twist,19.f);
            Move(Curl[I],Grip,20.f);
        }
    }
}

bool FLakeIdleProxy::Evaluate(FPoseContext& Output)
{
    if(!Clip){Output.ResetToRefPose();return true;}
    FAnimationPoseData Data(Output);
    Clip->GetAnimationPose(Data,FAnimExtractContext(Time,false));
    FCompactPose& Pose=Output.Pose;
    if(StrideClip&&StrideMix>.001f)
    {
        FPoseContext Step(Output);
        FAnimationPoseData Walking(Step);
        StrideClip->GetAnimationPose(Walking,FAnimExtractContext(double(StrideAt)*StrideClip->GetPlayLength(),false));
        for(FCompactPoseBoneIndex Joint:Pose.ForEachBoneIndex())
            Pose[Joint].BlendWith(Step.Pose[Joint],StrideMix);
    }
    auto Find=[&](const TCHAR* Name)
    {
        const FBoneContainer& Bones=Pose.GetBoneContainer();
        const int32 K=Bones.GetPoseBoneIndexForBoneName(Name);
        return K<0?FCompactPoseBoneIndex(INDEX_NONE):Bones.MakeCompactPoseIndex(FMeshPoseBoneIndex(K));
    };
    // Local component axes are +Y forward, -X right, +Z up. Resolve rotations in
    // that frame so the mirrored bones use the same shoulder and elbow convention.
    auto Turn=[&](const TCHAR* Name,const FQuat& Q)
    {
        const auto B=Find(Name);
        if(!Pose.IsValidIndex(B))return;
        FQuat Parent=FQuat::Identity;
        for(auto P=Pose.GetParentBoneIndex(B);Pose.IsValidIndex(P);P=Pose.GetParentBoneIndex(P))
            Parent=Pose[P].GetRotation()*Parent;
        Pose[B].SetRotation((Parent.Inverse()*Q*Parent*Pose[B].GetRotation()).GetNormalized());
    };
    const FVector X(1,0,0),Y(0,1,0),Z(0,0,1);
    const bool Seated=LakeSeatedIdle(Clip);
    // Transfer weight across the sandals, countering the shift at each ankle.
    const FVector Sway(-Weight-TurnLoad,0,-.24*FMath::Abs(Weight)-Drop);
    if(!Sway.IsNearlyZero())Pose[FCompactPoseBoneIndex(0)].AddToTranslation(Sway);
    for(auto N:{TEXT("spine_01"),TEXT("spine_02"),TEXT("spine_04")})
        Turn(N,FQuat(Z,Ribs/3.f)*FQuat(X,Lean/3.f)*FQuat(Y,Roll/3.f));
    float YawOffset=Head-Ribs,PitchOffset=Nod-Lean;
    if(Meet>.001f)
    {
        // Correct the *present* clip orientation. Absolute offsets alone
        // leave bowed idle poses staring at the table. Keep some eye travel.
        const auto Skull=Find(TEXT("head"));
        if(Pose.IsValidIndex(Skull))
        {
            FQuat Live=FQuat::Identity,Rest=FQuat::Identity;
            for(auto P=Skull;Pose.IsValidIndex(P);P=Pose.GetParentBoneIndex(P))
            {
                Live=Pose[P].GetRotation()*Live;
                Rest=Pose.GetBoneContainer().GetRefPoseTransform(P).GetRotation()*Rest;
            }
            const FVector Front=(Live*Rest.Inverse()).RotateVector(Y);
            const float BaseYaw=float(FMath::Atan2(-Front.X,Front.Y));
            const float BasePitch=float(FMath::Atan2(Front.Z,Front.Size2D()));
            YawOffset=FMath::Lerp(YawOffset,FMath::Clamp(.87f*MeetYaw-BaseYaw,-.73f,.73f),Meet);
            PitchOffset=FMath::Lerp(PitchOffset,FMath::Clamp(.84f*MeetPitch+Nod-BasePitch,-.43f,.52f),Meet);
        }
    }
    const FVector TiltAxis=FQuat(Z,Meet*.87f*MeetYaw).RotateVector(X);
    for(auto N:{TEXT("neck_01"),TEXT("neck_02"),TEXT("head")})
        Turn(N,FQuat(Z,YawOffset/3.f)*FQuat(TiltAxis,PitchOffset/3.f));
    for(int I=0;I<2;++I)
    {
        const double Out=I?-1.:1.;
        if(Arm[I]>.001f||HandBeat[I]>.001f)
        {
            Turn(I?TEXT("upperarm_r"):TEXT("upperarm_l"),FQuat(Y,-Out*Spread[I]*.56)*FQuat(X,.44*Arm[I]));
            Turn(I?TEXT("lowerarm_r"):TEXT("lowerarm_l"),FQuat(Z,-Out*Spread[I]) * FQuat(X,.94*ElbowBeat[I]));
            Turn(I?TEXT("hand_r"):TEXT("hand_l"),FQuat(Y,Out*.36*HandBeat[I]));
        }
        const double Amount=FMath::Max3(Belt[I],Brush[I],Check[I]);
        if(Amount>.005)
        {
            const auto Shoulder=Find(I?TEXT("upperarm_r"):TEXT("upperarm_l"));
            const auto Elbow=Find(I?TEXT("lowerarm_r"):TEXT("lowerarm_l"));
            const auto Palm=Find(I?TEXT("hand_r"):TEXT("hand_l"));
            const auto Opposite=Find(I?TEXT("upperarm_l"):TEXT("upperarm_r"));
            const auto Waist=Find(TEXT("pelvis"));
            if(Pose.IsValidIndex(Shoulder)&&Pose.IsValidIndex(Elbow)&&Pose.IsValidIndex(Palm)&&
                Pose.IsValidIndex(Opposite)&&Pose.IsValidIndex(Waist))
            {
                FCSPose<FCompactPose> Bones;
                Bones.InitPose(Pose);
                const FTransform Base=Bones.GetComponentSpaceTransform(Pose.GetParentBoneIndex(Shoulder));
                FTransform U=Bones.GetComponentSpaceTransform(Shoulder),L=Bones.GetComponentSpaceTransform(Elbow);
                FTransform Hand=Bones.GetComponentSpaceTransform(Palm);
                const FTransform Local=Hand.GetRelativeTransform(L);
                FVector Aim=Bones.GetComponentSpaceTransform(Waist).GetLocation()+FVector(Out*15.,14.,6.);
                const bool Across=Brush[I]>=Amount;
                if(Across)
                    Aim=Bones.GetComponentSpaceTransform(Opposite).GetLocation()+FVector(Out*13.,25.,-18.-7.*Wrist[I]);
                if(Check[I]>=Amount)Aim=U.GetLocation()+FVector(-Out*7.,38.,-20.+5.*Wrist[I]);
                // Lead with the elbow in front of the ribs. Using the same
                // rear pole as a palm check drove the arm through the chest.
                const FVector Arc=Across?FVector(0,34.*Amount*(1.-Amount),0):FVector::ZeroVector;
                const FVector Goal=FMath::Lerp(Hand.GetLocation(),Aim,Amount)+Arc;
                const FVector Guide=Across?U.GetLocation()+FVector(Out*6.,29.,-34.):
                    (U.GetLocation()+Goal)*.5+FVector(Out*23.,-20.,-32.);
                const FVector Pole=FMath::Lerp(L.GetLocation(),Guide,Amount);
                AnimationCore::SolveTwoBoneIK(U,L,Hand,Pole,Goal,false,1.,1.);
                Pose[Shoulder]=U.GetRelativeTransform(Base);
                Pose[Elbow]=L.GetRelativeTransform(U);
                Pose[Palm]=Local;
                const FVector Axis=(Hand.GetLocation()-L.GetLocation()).GetSafeNormal();
                Turn(I?TEXT("hand_r"):TEXT("hand_l"),FQuat(Axis,Out*(.76*Check[I]+.17*Wrist[I])));
            }
        }
        if(Touch[I]>.003f)
        {
            const auto Upper=Find(I?TEXT("upperarm_r"):TEXT("upperarm_l"));
            const auto Other=Find(I?TEXT("upperarm_l"):TEXT("upperarm_r"));
            const auto Fore=Find(I?TEXT("lowerarm_r"):TEXT("lowerarm_l"));
            const auto WristBone=Find(I?TEXT("hand_r"):TEXT("hand_l"));
            if(Pose.IsValidIndex(Upper)&&Pose.IsValidIndex(Other)&&Pose.IsValidIndex(Fore)&&Pose.IsValidIndex(WristBone))
            {
                FCSPose<FCompactPose> Bones;Bones.InitPose(Pose);
                const FTransform Base=Bones.GetComponentSpaceTransform(Pose.GetParentBoneIndex(Upper));
                FTransform U=Bones.GetComponentSpaceTransform(Upper),L=Bones.GetComponentSpaceTransform(Fore);
                FTransform Hand=Bones.GetComponentSpaceTransform(WristBone);
                const FTransform Local=Hand.GetRelativeTransform(L);
                const FVector Center=(U.GetLocation()+Bones.GetComponentSpaceTransform(Other).GetLocation())*.5;
                const double Alpha=Touch[I];
                const FVector Off=FVector(Out*7.,25.,0.)*(Alpha*(1.-Alpha));
                const FVector Aim=FMath::Lerp(Hand.GetLocation(),Center+ReachAt[I],Alpha)+Off;
                const FVector Guide=U.GetLocation()+FVector(Out*14.,2.,-41.);
                AnimationCore::SolveTwoBoneIK(U,L,Hand,FMath::Lerp(L.GetLocation(),Guide,Alpha),Aim,false,1.,1.);
                Pose[Upper]=U.GetRelativeTransform(Base);Pose[Fore]=L.GetRelativeTransform(U);Pose[WristBone]=Local;
                const FVector Axis=(Hand.GetLocation()-L.GetLocation()).GetSafeNormal();
                Turn(I?TEXT("hand_r"):TEXT("hand_l"),FQuat(Axis,Out*PalmTurn[I]*Alpha));
                // Bend towards the thumb, leaving the index less curled.
                const FVector Across=FVector::CrossProduct(Axis,Z).GetSafeNormal();
                if(!Across.IsNearlyZero())
                {
                    for(const TCHAR* N:{I?TEXT("middle_01_r"):TEXT("middle_01_l"),I?TEXT("ring_01_r"):TEXT("ring_01_l"),I?TEXT("pinky_01_r"):TEXT("pinky_01_l")})
                        Turn(N,FQuat(Across,Curl[I]*Alpha));
                }
            }
        }
        const double BoardHand=I?0.:Brace.Support;
        const double FreeHand=I?FMath::Max(Brace.Extend,Explain):0.;
        if(GripPose.Reach>0||Seated||BoardHand>.001||FreeHand>.001)
        {
            const auto Upper=Find(I?TEXT("upperarm_r"):TEXT("upperarm_l"));
            const auto Fore=Find(I?TEXT("lowerarm_r"):TEXT("lowerarm_l"));
            const auto Hand=Find(I?TEXT("hand_r"):TEXT("hand_l"));
            const auto Index=Find(I?TEXT("index_01_r"):TEXT("index_01_l"));
            const auto Mid=Find(I?TEXT("middle_01_r"):TEXT("middle_01_l"));
            const auto Pinky=Find(I?TEXT("pinky_01_r"):TEXT("pinky_01_l"));
            if(Pose.IsValidIndex(Upper)&&Pose.IsValidIndex(Fore)&&Pose.IsValidIndex(Hand)&&
               Pose.IsValidIndex(Index)&&Pose.IsValidIndex(Mid)&&Pose.IsValidIndex(Pinky))
            {
                FCSPose<FCompactPose> Bones; Bones.InitPose(Pose);
                const auto At=[&](FCompactPoseBoneIndex N){return Bones.GetComponentSpaceTransform(N);};
                FTransform Base=At(Pose.GetParentBoneIndex(Upper));
                FTransform U=At(Upper),L=At(Fore),H=At(Hand);
                const FVector Finger=At(Mid).GetLocation()-H.GetLocation();
                const FVector Span=At(Pinky).GetLocation()-At(Index).GetLocation();
                const FVector Normal=(FVector::CrossProduct(Finger,Span)*Out).GetSafeNormal();
                const FQuat Palm=FRotationMatrix::MakeFromXZ(Finger,Normal).ToQuat();
                if(Seated)
                {
                    // Place each relaxed palm on its own thigh. Let the elbows
                    // absorb the motion of breathing and turning to a visitor.
                    const auto Thigh=Find(I?TEXT("thigh_r"):TEXT("thigh_l"));
                    const auto Knee=Find(I?TEXT("calf_r"):TEXT("calf_l"));
                    if(!Pose.IsValidIndex(Thigh)||!Pose.IsValidIndex(Knee))continue;
                    const FVector Start=At(Thigh).GetLocation(),End=At(Knee).GetLocation();
                    const FVector Along=(End-Start).GetSafeNormal();
                    const FVector Top=(Z-Along*Along.Z).GetSafeNormal();
                    if(Top.IsNearlyZero()||Normal.IsNearlyZero())continue;
                    const double T=I?.78:.72;
                    const FVector Lap=FMath::Lerp(Start,End,T)+Top*(12.4-2.6*T);
                    const FQuat Frame=FRotationMatrix::MakeFromXZ(Along-X*(Out*.19)-Top*.10,-Top).ToQuat();
                    const FQuat Align=(Frame*Palm.Inverse()).GetNormalized();
                    const FVector Aim=Lap-Align.RotateVector(Finger*.70+Normal*1.65);
                    const FVector Pole=Aim-Along*27.+FVector(Out*12.,0.,-9.);
                    const FQuat Settled=(Align*H.GetRotation()).GetNormalized();
                    const FQuat Local=H.GetRelativeTransform(L).GetRotation();
                    AnimationCore::SolveTwoBoneIK(U,L,H,Pole,Aim,false,1.,1.);
                    // Share forearm pronation with the wrist around the
                    // solved elbow-to-hand axis, preserving the pad location.
                    const FVector Axis=(H.GetLocation()-L.GetLocation()).GetSafeNormal();
                    FQuat TurnToLap=(Settled*(L.GetRotation()*Local).Inverse()).GetNormalized();
                    if(TurnToLap.W<0.)TurnToLap=TurnToLap*(-1.);
                    const double Twist=2.*FMath::Atan2(FVector(TurnToLap.X,TurnToLap.Y,TurnToLap.Z)|Axis,TurnToLap.W);
                    L.SetRotation((FQuat(Axis,FMath::Clamp(Twist*.72,-1.42,1.42))*L.GetRotation()).GetNormalized());
                    H.SetRotation(Settled);
                    Pose[Upper]=U.GetRelativeTransform(Base);
                    Pose[Fore]=L.GetRelativeTransform(U);
                    Pose[Hand]=H.GetRelativeTransform(L);
                    continue;
                }
                static const TCHAR* const Digit[2][5][3]={
                    {{TEXT("index_01_l"),TEXT("index_02_l"),TEXT("index_03_l")},
                     {TEXT("middle_01_l"),TEXT("middle_02_l"),TEXT("middle_03_l")},
                     {TEXT("ring_01_l"),TEXT("ring_02_l"),TEXT("ring_03_l")},
                     {TEXT("pinky_01_l"),TEXT("pinky_02_l"),TEXT("pinky_03_l")},
                     {TEXT("thumb_01_l"),TEXT("thumb_02_l"),TEXT("thumb_03_l")}},
                    {{TEXT("index_01_r"),TEXT("index_02_r"),TEXT("index_03_r")},
                     {TEXT("middle_01_r"),TEXT("middle_02_r"),TEXT("middle_03_r")},
                     {TEXT("ring_01_r"),TEXT("ring_02_r"),TEXT("ring_03_r")},
                     {TEXT("pinky_01_r"),TEXT("pinky_02_r"),TEXT("pinky_03_r")},
                     {TEXT("thumb_01_r"),TEXT("thumb_02_r"),TEXT("thumb_03_r")}}};
                if(GripPose.Reach<=0.&&!Normal.IsNearlyZero())
                {
                    // The sample is down. Brace the left palm on the actual
                    // bench top and let the right hand follow the slipping
                    // basket. Reach toward the customer with an open palm
                    // on a later reply, without changing the actor's feet.
                    const double A=I?FreeHand:BoardHand;
                    const double Open=I?Explain/FMath::Max(.001,double(Brace.Extend+Explain)):0.;
                    const FVector Say=FVector(-28,45,120)+
                        FVector(18.,-22.,14.)*(ExplainWarm*(1.f-.73f*ExplainPalm))+
                        FVector(-5.,5.,4.)*ExplainPalm;
                    const FVector Seat=I?FMath::Lerp(Brace.Offer,Say,Open):Brace.Board;
                    const double Invite=Brace.Appeal*(1.-Open);
                    const FVector Along=I?FVector(.24+.35*Invite,1.,.03+.29*Open+.18*Invite):FVector(-.41,1.,0.);
                    const FVector Down=I?FVector(.82,0.,-.55+(.89+.63*ExplainPalm)*Open+.67*Invite):FVector(0,0,-1);
                    const FQuat Frame=FRotationMatrix::MakeFromXZ(Along,Down).ToQuat();
                    const FQuat Align=(Frame*Palm.Inverse()).GetNormalized();
                    const FVector Final=Seat-Align.RotateVector(Finger*.91+Normal*(I?1.65:2.0));
                    const double Reach=FVector::Dist(U.GetLocation(),L.GetLocation())+
                        FVector::Dist(L.GetLocation(),H.GetLocation())-1.75*A;
                    const FVector FreeAim=FMath::Lerp(H.GetLocation(),Final,A)+FVector(Out*32.,6.,47.)*(A*(1.-A));
                    const FVector Aim=U.GetLocation()+(FreeAim-U.GetLocation()).GetClampedToMaxSize(Reach);
                    const FVector Guide=I?U.GetLocation()+FVector(-18.,2.,-32.):FVector(37.,0.,89.);
                    const FVector Pole=FMath::Lerp(L.GetLocation(),Guide,A);
                    const FQuat Local=H.GetRelativeTransform(L).GetRotation();
                    const FQuat Goal=(Align*H.GetRotation()).GetNormalized();
                    const FVector Knuckles=H.GetRotation().UnrotateVector(Finger.GetSafeNormal());
                    AnimationCore::SolveTwoBoneIK(U,L,H,Pole,Aim,false,1.,1.);
                    const FVector Axis=(H.GetLocation()-L.GetLocation()).GetSafeNormal();
                    const FQuat Rest=(L.GetRotation()*Local).GetNormalized();
                    FQuat Rot=FQuat::Slerp(Rest,Goal,A).GetNormalized();
                    // Keep the wrist near the forearm's axis throughout the
                    // lift, including partial gestures and clipped reaches.
                    const FVector Direction=Rot.RotateVector(Knuckles);
                    const double Angle=FMath::Acos(FMath::Clamp(Axis|Direction,-1.,1.));
                    const double Limit=I?.40:.53;
                    if(Angle>Limit)
                    {
                        const FQuat Straight=FQuat::FindBetweenNormals(Direction,Axis);
                        Rot=(FQuat::Slerp(FQuat::Identity,Straight,1.-Limit/Angle)*Rot).GetNormalized();
                    }
                    FQuat Delta=(Rot*Rest.Inverse()).GetNormalized();
                    if(Delta.W<0)Delta=Delta*(-1.);
                    const double Twist=2.*FMath::Atan2(FVector(Delta.X,Delta.Y,Delta.Z)|Axis,Delta.W);
                    L.SetRotation((FQuat(Axis,FMath::Clamp(.77*Twist,-1.45,1.45))*L.GetRotation()).GetNormalized());
                    H.SetRotation(Rot);
                    Pose[Upper]=U.GetRelativeTransform(Base);Pose[Fore]=L.GetRelativeTransform(U);
                    Pose[Hand]=H.GetRelativeTransform(L);
                    // The idle fingers curl into the plank. Flatten the four
                    // pads and oppose the thumb as the palm takes weight.
                    const FVector Across=Rot.RotateVector(Goal.UnrotateVector(Frame.RotateVector(Y)));
                    for(int D=0;D<5;++D)
                    {
                        const auto First=Find(Digit[I][D][0]);
                        if(!Pose.IsValidIndex(First))continue;
                        const FQuat Parent=At(Pose.GetParentBoneIndex(First)).GetRotation();
                        const FQuat Held=(Rot*Goal.Inverse()*Align*Parent).GetNormalized();
                        const double Uncurl=I?(.54+.19*Invite+.13*ExplainPalm*Open-.15*Brace.Retract*(1.-Open))*
                            FMath::SmoothStep(.12+.035*D,1.,A):FMath::SmoothStep(.04,.93,A);
                        const double Flat[5][3]={{.32,.41,.22},{.27,.52,.20},{.23,.56,.26},{.36,.48,.22},{.49,.21,.11}};
                        FQuat Joint=Held;
                        for(int J=0;J<3;++J)
                        {
                            const auto Bone=Find(Digit[I][D][J]);
                            if(!Pose.IsValidIndex(Bone))break;
                            const FQuat Flex(Across,Flat[D][J]*Uncurl);
                            const FQuat NewLocal=(Joint.Inverse()*Flex*Joint*Pose[Bone].GetRotation()).GetNormalized();
                            Pose[Bone].SetRotation(NewLocal);
                            Joint=Joint*NewLocal;
                        }
                    }
                }
                else
                {
                    FTransform Target=GripPose.Hand[I];
                    // Swivel around the existing palm pad, before solving the
                    // elbow. The narrow fish needs support further across the
                    // fingers, and the bowl needs the index below its rim.
                    // These hand orientations and the individual joint aims
                    // are fitted together in Captures/Refinement/grip/refit.py.
                    const FQuat Swivel=GripPose.Stock==0?
                        FQuat(Z,.61*Out)*FQuat(Y,.23)*FQuat(X,-.18*Out):
                        GripPose.Stock==2?FQuat(Z,.33*Out)*FQuat(Y,.16)*FQuat(X,-.14*Out):FQuat::Identity;
                    Target.SetRotation((Target.GetRotation()*Swivel).GetNormalized());
                    // Contact is a point on the palm pad, not the wrist pivot.
                    // Compensate the grip frame before solving the arm so the pad
                    // remains planted when the carried sample tilts or turns.
                    const FQuat To=(Target.GetRotation()*Palm.Inverse()).GetNormalized();
                    const FVector Pad=Finger*.91+Normal*1.65;
                    const auto Path=LakeHandOff::Sample(GripPose.Kind,GripPose.Stock,I,GripPose.Reach,GripPose.Close);
                    const double A=Path.Reach;
                    const FVector Aim=FMath::Lerp(H.GetLocation(),Target.GetLocation()-To.RotateVector(Pad),A)
                        +FVector(Out*Path.Outward,Path.Forward,Path.Up);
                    // Bias the pole towards the continuation of the grip axis.
                    // A shoulder-relative pole forced an almost 90-degree kink.
                    const double Length=FVector::Dist(L.GetLocation(),H.GetLocation());
                    const bool Fish=GripPose.Stock==0;
                    const FVector Ahead=Target.GetRotation().RotateVector(X);
                    const FVector Guide=Aim-Ahead*Length+FVector(Out*6.,0.,-8.)*(Fish?.5:1.);
                    const FVector Pole=FMath::Lerp(L.GetLocation(),Guide,A);
                    const FTransform Local=H.GetRelativeTransform(L);
                    const FQuat Goal=(To*H.GetRotation()).GetNormalized();
                    // While inspecting a fish, let the shoulder roll around
                    // the collar before asking the wrist to take the load.
                    // Solve towards the elbow that would put the forearm in
                    // line with the grip. Keep the calibrated contact frame
                    // and every finger target in place on the moving fish.
                    const auto Collar=Pose.GetParentBoneIndex(Upper);
                    if(Fish&&A>.001&&Collar==Find(I?TEXT("clavicle_r"):TEXT("clavicle_l")))
                    {
                        const FVector Pivot=Base.GetLocation(),Clavicle=U.GetLocation()-Pivot;
                        const FVector Line=Target.GetLocation()-To.RotateVector(Pad)-Ahead*Length-Pivot;
                        const double Radius=Clavicle.Size(),Distance=Line.Size();
                        const double ArmLength=FVector::Dist(U.GetLocation(),L.GetLocation());
                        const FVector AxisOfRoll=FVector::CrossProduct(Clavicle,Line).GetSafeNormal();
                        if(Radius>1.&&Distance>1.&&!AxisOfRoll.IsNearlyZero())
                        {
                            const double Denom=2.*Radius*Distance;
                            const double Actual=FMath::Acos(FMath::Clamp(2.*(Clavicle|Line)/Denom,-1.,1.));
                            const double Wanted=FMath::Acos(FMath::Clamp((Radius*Radius+Distance*Distance-ArmLength*ArmLength)/Denom,-1.,1.));
                            const double Change=Actual-Wanted;
                            // Allow a relaxed bend rather than locking straight.
                            const double Arc=FMath::Sign(Change)*FMath::Clamp(FMath::Abs(Change)-.115,0.,.495);
                            const FQuat Adjust(AxisOfRoll,Arc*FMath::SmoothStep(.04,.95,A));
                            for(FTransform* Segment:{&Base,&U,&L,&H})
                            {
                                Segment->SetLocation(Pivot+Adjust.RotateVector(Segment->GetLocation()-Pivot));
                                Segment->SetRotation((Adjust*Segment->GetRotation()).GetNormalized());
                            }
                            Pose[Collar]=Base.GetRelativeTransform(At(Pose.GetParentBoneIndex(Collar)));
                        }
                    }
                    AnimationCore::SolveTwoBoneIK(U,L,H,Pole,Aim,false,1.,1.);
                    const FQuat Rest=(L.GetRotation()*Local.GetRotation()).GetNormalized();
                    const FQuat Rot=FQuat::Slerp(Rest,Goal,A).GetNormalized();
                    // Spread pronation over the forearm instead of twisting the
                    // skin at the wrist seam. Axial twist preserves wrist position.
                    const FVector Axis=(H.GetLocation()-L.GetLocation()).GetSafeNormal();
                    FQuat Delta=(Rot*Rest.Inverse()).GetNormalized();
                    if(Delta.W<0)Delta=Delta*(-1.);
                    const double Twist=2.*FMath::Atan2(FVector(Delta.X,Delta.Y,Delta.Z)|Axis,Delta.W);
                    L.SetRotation((FQuat(Axis,FMath::Clamp(Twist*.72,-1.42,1.42))*L.GetRotation()).GetNormalized());
                    H.SetRotation(Rot);
                    Pose[Upper]=U.GetRelativeTransform(Base);Pose[Fore]=L.GetRelativeTransform(U);
                    Pose[Hand]=H.GetRelativeTransform(L);
                    // Fit each phalanx in palm space. Preserve segment lengths and
                    // axial twist, and let the thumb oppose the fingers last.
                    FCSPose<FCompactPose> Grasp;Grasp.InitPose(Pose);
                    const auto& Directions=LakeGripLibrary::Aims[GripPose.Kind][GripPose.Stock][I];
                    for(int D=0;D<5;++D)
                    {
                        const auto First=Find(Digit[I][D][0]);
                        if(!Pose.IsValidIndex(First))continue;
                        FQuat ParentQ=Grasp.GetComponentSpaceTransform(Pose.GetParentBoneIndex(First)).GetRotation();
                        for(int J=0;J<3;++J)
                        {
                            const auto Bone=Find(Digit[I][D][J]);
                            if(!Pose.IsValidIndex(Bone))break;
                            FVector Along=Out*X;
                            if(J<2)
                            {
                                const auto Child=Find(Digit[I][D][J+1]);
                                if(!Pose.IsValidIndex(Child))break;
                                Along=Pose[Child].GetTranslation().GetSafeNormal();
                            }
                            const FQuat Original=(ParentQ*Pose[Bone].GetRotation()).GetNormalized();
                            const FVector AimAxis=Target.GetRotation().RotateVector(Directions[D][J].Vector()).GetSafeNormal();
                            const FQuat Align=FQuat::FindBetweenNormals(Original.RotateVector(Along),AimAxis);
                            const double Hold=FMath::SmoothStep(D==4?.24:.08,.99,Path.Close)*A;
                            const FQuat Next=(FQuat::Slerp(FQuat::Identity,Align,Hold)*Original).GetNormalized();
                            Pose[Bone].SetRotation((ParentQ.Inverse()*Next).GetNormalized());
                            ParentQ=Next;
                        }
                    }
                }
            }
        }
        if(Lift[I]<.01f&&Plant[I].IsNearlyZero()&&Sway.IsNearlyZero())continue;
        const auto A=Find(I?TEXT("thigh_r"):TEXT("thigh_l"));
        const auto B=Find(I?TEXT("calf_r"):TEXT("calf_l"));
        const auto C=Find(I?TEXT("foot_r"):TEXT("foot_l"));
        if(!Pose.IsValidIndex(A)||!Pose.IsValidIndex(B)||!Pose.IsValidIndex(C))continue;
        FCSPose<FCompactPose> Current;
        Current.InitPose(Pose);
        const FTransform Pelvis=Current.GetComponentSpaceTransform(Pose.GetParentBoneIndex(A));
        FTransform Hip=Current.GetComponentSpaceTransform(A),Knee=Current.GetComponentSpaceTransform(B),Foot=Current.GetComponentSpaceTransform(C);
        const FVector Target=Foot.GetLocation()-Sway+Plant[I]+Z*Lift[I];
        AnimationCore::SolveTwoBoneIK(Hip,Knee,Foot,Knee.GetLocation()+Y*30.,Target,false,1.,1.);
        Pose[A]=Hip.GetRelativeTransform(Pelvis);
        Pose[B]=Knee.GetRelativeTransform(Hip);
        Pose[C]=Foot.GetRelativeTransform(Knee);
    }
    return true;
}

// The neck is copied in local space as in Witness/VillagerAnim. Making the
// face a leader-pose follower instead suppresses the separate facial rig.
void FLakeFaceProxy::PreUpdate(UAnimInstance* Owner,float Dt)
{
    FAnimInstanceProxy::PreUpdate(Owner,Dt);
    const auto* Rig=CastChecked<ULakeFacial>(Owner);
    Controls=Rig->Controls;
    USkeletalMeshComponent* Parent=Rig->Body.Get();
    USkeletalMeshComponent* Mesh=Owner->GetSkelMeshComponent();
    BodyPose.Reset();
    if(!Parent||!Mesh||!Parent->GetSkeletalMeshAsset()||!Mesh->GetSkeletalMeshAsset())return;
    if(LastBody.Get()!=Parent->GetSkeletalMeshAsset()||LastFace.Get()!=Mesh->GetSkeletalMeshAsset())
    {
        LastBody=Parent->GetSkeletalMeshAsset();
        LastFace=Mesh->GetSkeletalMeshAsset();
        SharedJoints.Reset();
        CompactJoints.Reset();
        for(int32 I=0;I<Mesh->GetNumBones();++I)
        {
            const FName Joint=Mesh->GetBoneName(I);
            const int32 Source=Parent->GetBoneIndex(Joint);
            if(Source>=0&&Mesh->GetParentBone(Joint)==Parent->GetParentBone(Joint))
                SharedJoints.Add(FSharedJoint{Source,I});
        }
        if(FParse::Param(FCommandLine::Get(),TEXT("LakeMotionTest")))
            UE_LOG(LogTemp,Display,TEXT("LAKE facial links shared=%d body=%d face=%d"),
                SharedJoints.Num(),Parent->GetNumBones(),Mesh->GetNumBones());
    }
    const TArrayView<const FTransform> From=Parent->GetBoneSpaceTransformsView();
    BodyPose.Reserve(SharedJoints.Num());
    for(const auto& Link:SharedJoints)
    {
        // A component can lose its transform buffer during a costume change.
        if(!From.IsValidIndex(Link.Body)){BodyPose.Reset();return;}
        BodyPose.Add(From[Link.Body]);
    }
}

bool FLakeFaceProxy::Evaluate(FPoseContext& Output)
{
    Output.ResetToRefPose();
    const FBoneContainer& Bones=Output.Pose.GetBoneContainer();
    // Compact indices change on a LOD switch. MakeCompactPoseIndex searches
    // the bone list linearly, so resolve once per layout on the worker.
    if(LastLayout!=Bones.GetSerialNumber()||CompactJoints.Num()!=SharedJoints.Num())
    {
        CompactJoints.Reset(SharedJoints.Num());
        for(const auto& Link:SharedJoints)
            CompactJoints.Add(Bones.MakeCompactPoseIndex(FMeshPoseBoneIndex(Link.Face)));
        LastLayout=Bones.GetSerialNumber();
    }
    for(int32 I=0;I<BodyPose.Num();++I)
    {
        const auto Index=CompactJoints[I];
        if(Output.Pose.IsValidIndex(Index))Output.Pose[Index]=BodyPose[I];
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
    const auto* Seller=Cast<ULakeIdle>(Body->GetAnimInstance());
    const bool IsPlayer=Person->ActorHasTag(TEXT("LakePlayer"));
    const FName ActiveRole=IsPlayer?FName(TEXT("player")):Role;
    const auto* Rider=IsPlayer?Cast<ULakeContact>(Body->GetAnimInstance()):nullptr;
    // A counter worker without a story role cannot deliver a story line.
    // Free exploration has no mission to find, so avoid a scan per face.
    if((!ActiveRole.IsNone()||!Seller||!Seller->TradeWalk)&&(!Mission.IsValid()||Mission->IsActorBeingDestroyed()))
    {
        Mission.Reset();
        for(TActorIterator<ALakeMission> It(GetWorld());It;++It)
            if(It->Story&&!It->IsActorBeingDestroyed()){Mission=*It;break;}
    }
    const ULakeStory* Record=Mission.IsValid()?Mission->Story.Get():nullptr;
    const bool Talking=Record&&!Record->Words.IsEmpty()&&Record->Choices.IsEmpty()&&
        !ActiveRole.IsNone()&&ActiveRole==FName(*Record->Speaker);
    // Keep the same clock as Ink when frames are skipped or a face re-enters view.
    const float Duration=Talking?1.1f+.052f*Record->Words.Len():1.f;
    const float Seconds=Talking?Record->SpeechSeconds():0.f;
    const auto SpeechPose=LakeSpeech::Update(Speech,Talking,Talking?Record->Lines:-1,
        Talking?*Record->Speaker:TEXT(""),Talking?*Record->Words:TEXT(""),
        Seconds,Duration,Talking&&Record->bWhisper);
    const float Lift=Talking?(Speech.Question?.22f:.09f)*FMath::Sin(PI*FMath::Min(1.f,Seconds/Duration)):0.f;
    auto Follow=[Dt](float& Value,float Goal,float Speed){Value+=(Goal-Value)*(1.f-FMath::Exp(-Speed*Dt));};
    const float Recorded=LakeVoices::JawAt(Body.Get());
    const float Aperture=Recorded<0?SpeechPose.Open:Recorded*(.175f+.38f*SpeechPose.Open);
    Follow(Jaw,Aperture,Aperture>Jaw?31.f:46.f);
    Follow(Round,SpeechPose.Round,29.f);
    Follow(Press,SpeechPose.Press,42.f);
    Follow(Stretch,SpeechPose.Stretch,29.f);
    Follow(Bite,SpeechPose.Bite,37.f);
    // Only the lids and cheeks differ between sides. Both eyes receive
    // exactly the same fixation, including when looking across a counter.
    const auto Scatter=[this](int N){return FMath::Frac(Seed*9.37f+N*.61803399f);};
    const float Now=GetWorld()->GetTimeSeconds();
    const bool Counter=Seller&&Seller->TradeWalk;
    const auto Reply=Counter&&Talking?SellerReply(Record,Seller->Person,Seller->GripPose.Reach):LakeExchange::FReply{};
    const bool Working=Counter&&Seller->Work!=0;
    const float P=Working?Seller->Completion:0.f;
    const auto Window=[P](float A,float B,float C,float D)
    {
        return FMath::SmoothStep(A,B,P)*(1.f-FMath::SmoothStep(C,D,P));
    };
    const float Grip=Counter?FMath::Clamp(Seller->GripPose.Close,0.f,1.f):0.f;
    const float Check=Working&&Seller->Work==2?Window(.21f,.41f,.56f,.73f):0.f;
    const float Offer=Working&&Seller->Work==3?Window(.18f,.36f,.60f,.79f):0.f;
    const bool Meeting=Seller&&Seller->TradeWalk&&!Seller->Work&&Seller->GripPose.Reach<.01f&&Now-Seller->MeetAt<.15f;
    const float Listen=Counter&&!Working?1.f-FMath::SmoothStep(.10f,.36f,Now-Seller->MeetAt):0.f;
    const float Attention=FMath::Max(Offer,Listen);
    // Delay a pending blink while securing and seating a vessel. Carry the
    // elapsed time across the transition at low frame rates.
    BlinkDue-=Dt;
    if(BlinkDue<=0)
    {
        if(Grip>.01f&&((P>.13f&&P<.32f)||(P>.66f&&P<.87f)))BlinkDue=.045f;
        else
        {
            BlinkAge=FMath::Min(.075f,-BlinkDue);
            ++BlinkCount;
            BlinkDue=2.25f+2.9f*Scatter(BlinkCount)+.67f*Scatter(17*BlinkCount+9);
        }
    }
    else BlinkAge+=Dt;
    const float Pace=.90f+.19f*Scatter(9*BlinkCount+5);
    const auto Lid=[this,Pace](float Lag)
    {
        const float T=BlinkAge*Pace-Lag;
        return FMath::SmoothStep(0.f,.060f,T)*(1.f-FMath::SmoothStep(.093f,.218f,T));
    };
    const float Bias=2.f*Scatter(35)-1.f;
    const float ShutL=Lid(.0045f*Bias),ShutR=Lid(-.0045f*Bias);
    const float Clear=1.f-FMath::Max(ShutL,ShutR);
    if((GlanceDue-=Dt)<=0)
    {
        ++GlanceCount;
        GlanceDue=.46f+1.39f*Scatter(GlanceCount)+.64f*Grip;
    }
    float Converge=0.f;
    if(!Seller)IdleLook=IdleDown=0.f;
    if(Meeting)
    {
        // Measure the residual against the animated head. This also lets
        // the eyes stay on target through the acknowledgement dip.
        static const FName HeadJoint(TEXT("head"));
        const auto* Mesh=Body->GetSkeletalMeshAsset();
        const int32 Joint=Body->GetBoneIndex(HeadJoint);
        if(Mesh&&Joint>=0)
        {
            const auto& Space=Body->GetComponentTransform();
            const auto Skull=Body->GetSocketTransform(HeadJoint,RTS_Component);
            const auto Ref=FAnimationRuntime::GetComponentSpaceTransformRefPose(Mesh->GetRefSkeleton(),Joint);
            const FVector Target=Space.InverseTransformPosition(Seller->EyeTarget)-Skull.GetLocation()-FVector(0,0,7.);
            const FVector Local=(Skull.GetRotation()*Ref.GetRotation().Inverse()).UnrotateVector(Target);
            IdleLook=FMath::Clamp(1.52f*float(FMath::Atan2(-Local.X,Local.Y)),-.30f,.30f);
            IdleDown=FMath::Clamp(-1.64f*float(FMath::Atan2(Local.Z,FMath::Max(1.,Local.Size2D()))),-.23f,.32f);
            // Phase 3: physically accurate vergence for ~6.3 cm IPD at conversational distance
            Converge=FMath::Clamp(3.15f/float(FMath::Max(65.,Local.Size())),0.f,.052f)*Attention;
            static const bool bMeasure=FParse::Param(FCommandLine::Get(),TEXT("LakeMotionTest"));
            if(bMeasure)
                UE_LOG(LogTemp,Display,TEXT("TOWN EYES %d age=%.3f yaw=%.2f pitch=%.2f gaze=%.3f,%.3f"),
                    Seller->Person,Now-Seller->MeetSince,FMath::RadiansToDegrees(FMath::Atan2(-Local.X,Local.Y)),
                    FMath::RadiansToDegrees(FMath::Atan2(Local.Z,Local.Size2D())),IdleLook,-IdleDown);
        }
    }
    const float Lead=Now-LastLook<.12f?Look:0.f;
    // Look down to place the hand, then up the road. Upper lids stay
    // engaged for a moment after the effort ends, including after a run.
    float LookDown=0.f,LeadTurn=0.f,Drive=0.f;
    if(Rider)
    {
        const auto& Motion=Rider->Target;
        if(Motion.bSeat)
        {
            LookDown=4.f*Motion.SeatBlend*(1.f-Motion.SeatBlend);
            LeadTurn=.14f*Motion.Turn;
            Drive=FMath::Max(LookDown,.24f*Motion.Travel+.27f*FMath::Abs(Motion.Turn));
        }
        else if(Motion.Stride.Grounded)
            Drive=Motion.Stride.Run*Motion.Stride.Move;
        else if(!Motion.bRest)
        {
            LookDown=Motion.Grip*(1.f-.54f*Motion.Lift);
            Drive=.65f*LookDown;
        }
    }
    Follow(Exertion,Drive,Drive>Exertion?9.f:1.55f);
    Follow(Focus,LookDown,12.f);
    const float Wander=(1.f-.88f*Grip)*(1.f-.65f*Attention)*(1.f-.76f*Focus);
    Follow(Side,FMath::Clamp(Lead+LeadTurn+IdleLook+.085f*Wander*(Scatter(GlanceCount*5)-.5f),-.32f,.32f),32.f);
    Follow(Up,FMath::Clamp(.067f*Wander*(Scatter(GlanceCount*3)-.5f)-IdleDown-.115f*Reply.Check-.29f*Focus,-.40f,.23f),26.f);
    // Short lip compression at pickup. A searching look during inspection.
    // Release tension before offering the sample and looking for a response.
    const float LiftBeat=Working?Window(.16f,.26f,.35f,.55f):0.f;
    const float SeatBeat=Working?Window(.58f,.70f,.77f,.91f):0.f;
    const float Effort=Grip*(.62f+.36f*Seed)*(.30f+.63f*LiftBeat+.56f*SeatBeat)*(1.f-.86f*Offer);
    const float Study=FMath::Max(Effort,.83f*Check);
    // Roleless counter actors never drive the dialogue brow curve.
    const bool Trading=Counter&&ActiveRole.IsNone();
    Follow(Brow,Trading?Attention*(.45f+.45f*Scatter(87)):Lift+Reply.Brow,Trading?8.f:7.f);
    const float Warmth=Trading?Brow:Reply.Cheek;
    if(Seller&&Seller->TradeWalk&&Talking)
    {
        static const bool TraceSpeech=FParse::Param(FCommandLine::Get(),TEXT("LakeMotionTest"));
        if(TraceSpeech)
            UE_LOG(LogTemp,Display,TEXT("TOWN speech id=%d role=%s line=%d jaw=%.4f meeting=%d"),
                Seller->Person,*ActiveRole.ToString(),Record->Lines,Jaw,int32(Meeting));
    }
    const float Raise=Trading?.13f*Warmth:Brow;
    // Couple speech effort to emphasized vowels, with a longer release
    // than the jaw. Never use incidental facial motion to open the mouth
    // over a consonant closure.
    const float Accent=Talking?FMath::SmoothStep(.105f,.28f,Jaw)*(Record->bWhisper?.38f:1.f):0.f;
    Follow(SpeechStress,Accent,Accent>SpeechStress?12.f:5.f);
    Controls.Reset(48);
    static const FName JawName(TEXT("CTRL_expressions_jawOpen"));
    Controls.Emplace(JawName,Jaw*(1.f-FMath::SmoothStep(.06f,.21f,Press)));
    const auto Pair=[this](FName L,FName R,float V,float Skew=0.f)
    {
        Controls.Emplace(L,FMath::Clamp(V*(1.f+Skew),0.f,1.f));
        Controls.Emplace(R,FMath::Clamp(V*(1.f-Skew),0.f,1.f));
    };
    // Intern names only once. The rig receives a fresh curve set each frame.
    static const FName LidL(TEXT("CTRL_expressions_eyeBlinkL")),LidR(TEXT("CTRL_expressions_eyeBlinkR"));
    Controls.Emplace(LidL,ShutL);
    Controls.Emplace(LidR,ShutR);
#define LAKE_FACE_PAIR(Name,...) do { \
        static const FName LeftCurve(TEXT("CTRL_expressions_" #Name "L")); \
        static const FName RightCurve(TEXT("CTRL_expressions_" #Name "R")); \
        Pair(LeftCurve,RightCurve,__VA_ARGS__); \
    } while(false)
    {
        static const FName LookLL(TEXT("CTRL_expressions_eyeLookLeftL")),LookLR(TEXT("CTRL_expressions_eyeLookLeftR"));
        static const FName LookRL(TEXT("CTRL_expressions_eyeLookRightL")),LookRR(TEXT("CTRL_expressions_eyeLookRightR"));
        Controls.Emplace(LookLL,FMath::Clamp(-Side-Converge,0.f,1.f));
        Controls.Emplace(LookLR,FMath::Clamp(-Side+Converge,0.f,1.f));
        Controls.Emplace(LookRL,FMath::Clamp(Side+Converge,0.f,1.f));
        Controls.Emplace(LookRR,FMath::Clamp(Side-Converge,0.f,1.f));
    }
    LAKE_FACE_PAIR(eyeLookUp,Up);
    LAKE_FACE_PAIR(eyeLookDown,-Up+.07f*(1.f-Clear));
    LAKE_FACE_PAIR(browRaiseIn,Raise+.045f*SpeechStress,.11f*Bias);
    LAKE_FACE_PAIR(browRaiseOuter,.65f*Raise+.058f*SpeechStress,.24f*Bias);
    if(Counter)
    {
        LAKE_FACE_PAIR(browDown,.21f*Study+Reply.Furrow,-.13f*Bias);
        LAKE_FACE_PAIR(eyeSquintInner,(.135f*Study+.36f*Reply.Furrow)*Clear,.12f*Bias);
        LAKE_FACE_PAIR(eyeCheekRaise,.12f*Warmth*Clear,.11f*Bias);
        LAKE_FACE_PAIR(eyeLowerLidUp,(.033f+.066f*Study)*Clear,.08f*Bias);
        LAKE_FACE_PAIR(mouthCornerPull,.13f*Warmth*(1.f-.8f*Press),.21f*Bias);
        LAKE_FACE_PAIR(mouthDimple,.095f*Warmth*(1.f-.8f*Round),-.20f*Bias);
        LAKE_FACE_PAIR(noseNostrilDilate,.064f*Effort);
    }
    else if(IsPlayer||SpeechStress>.001f)
    {
        LAKE_FACE_PAIR(browDown,.19f*Exertion+.096f*Focus,-.09f*Bias);
        LAKE_FACE_PAIR(eyeSquintInner,(.115f*Exertion+.05f*SpeechStress)*Clear,.12f*Bias);
        LAKE_FACE_PAIR(eyeLowerLidUp,(.073f*Exertion+.036f*SpeechStress)*Clear,.08f*Bias);
        LAKE_FACE_PAIR(eyeCheekRaise,.057f*SpeechStress*Clear,.11f*Bias);
        LAKE_FACE_PAIR(noseNostrilDilate,.12f*Exertion+.03f*SpeechStress);
    }
    const float Closed=Talking?Press:FMath::Max(.11f*Focus,Press);
    if(Counter||Closed>.001f)LAKE_FACE_PAIR(mouthLipsPress,FMath::Max(.125f*Effort,Closed),.10f*Bias);
    if(Stretch>.001f)LAKE_FACE_PAIR(mouthStretch,Stretch);
    if(Bite>.001f)LAKE_FACE_PAIR(mouthLowerLipTowardsTeeth,Bite);
    LAKE_FACE_PAIR(mouthLipsPurseU,Round);
    LAKE_FACE_PAIR(mouthLipsPurseD,Round*.87f);
#undef LAKE_FACE_PAIR
}
