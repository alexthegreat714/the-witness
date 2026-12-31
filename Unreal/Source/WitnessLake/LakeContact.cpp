#include "LakeContact.h"
#include "AnimationRuntime.h"
#include "Animation/AnimSequence.h"
#include "Animation/AnimationPoseData.h"
#include "TwoBoneIK.h"
#include "LakeCounterDigits.inl"

void FLakeContactProxy::PreUpdate(UAnimInstance* Instance,float Dt)
{
    FAnimInstanceProxy::PreUpdate(Instance,Dt);
    const auto* Action=CastChecked<ULakeContact>(Instance);
    Target=Action->Target;
    Clip=Action->Clip;
    Upright=Action->Upright;
    Walking=Action->Walking;
    Running=Action->Running;
    if(Clip)Time=FMath::Fmod(Time+double(Dt)*(Target.bRest?Target.Rest.Rate:1.f),FMath::Max(.01,double(Clip->GetPlayLength())));
}

// All targets below are in the traveller's mesh space. Keep the animated finger
// and toe joints. Rotate the leg segments without changing their lengths.
bool FLakeContactProxy::Evaluate(FPoseContext& Output)
{
    if(!Clip){Output.ResetToRefPose();return true;}
    FAnimationPoseData Data(Output);
    Clip->GetAnimationPose(Data,FAnimExtractContext(Time,false));
    FCompactPose& Pose=Output.Pose;
    auto Bone=[&](const TCHAR* Name)
    {
        const auto& Bones=Pose.GetBoneContainer();
        const int32 I=Bones.GetPoseBoneIndexForBoneName(Name);
        return I<0?FCompactPoseBoneIndex(INDEX_NONE):Bones.MakeCompactPoseIndex(FMeshPoseBoneIndex(I));
    };
    auto Rotate=[&](FCompactPoseBoneIndex I,const FQuat& Q)
    {
        if(!Pose.IsValidIndex(I))return;
        FQuat Parent=FQuat::Identity;
        for(auto B=Pose.GetParentBoneIndex(I);Pose.IsValidIndex(B);B=Pose.GetParentBoneIndex(B))
            Parent=Pose[B].GetRotation()*Parent;
        Pose[I].SetRotation((Parent.Inverse()*Q*Parent*Pose[I].GetRotation()).GetNormalized());
    };
    if(Target.bRest)
    {
        const auto& R=Target.Rest;
        const FVector X(1,0,0),Y(0,1,0),Z(0,0,1);
        const FVector Shift(R.Shift,0,-.22*FMath::Abs(R.Shift));
        Pose[FCompactPoseBoneIndex(0)].AddToTranslation(Shift);
        for(auto N:{TEXT("spine_01"),TEXT("spine_02"),TEXT("spine_04")})
            Rotate(Bone(N),FQuat(Z,R.Chest/3.)*FQuat(X,R.Lean/3.)*FQuat(Y,R.Roll/3.));
        for(auto N:{TEXT("neck_01"),TEXT("neck_02"),TEXT("head")})
            Rotate(Bone(N),FQuat(Z,(R.Gaze-R.Chest)/3.)*FQuat(X,(R.Pitch-R.Lean)/3.));
        const bool Right=R.Side<0;
        const auto Upper=Bone(Right?TEXT("upperarm_r"):TEXT("upperarm_l"));
        const auto Lower=Bone(Right?TEXT("lowerarm_r"):TEXT("lowerarm_l"));
        const auto Hand=Bone(Right?TEXT("hand_r"):TEXT("hand_l"));
        const auto Other=Bone(Right?TEXT("upperarm_l"):TEXT("upperarm_r"));
        const auto Waist=Bone(TEXT("pelvis"));
        Rotate(Upper,FQuat(Y,-R.Side*R.Lift)*FQuat(X,.52*R.Lift));
        Rotate(Lower,FQuat(X,R.Lift));
        if(R.Reach>.001f&&Pose.IsValidIndex(Upper)&&Pose.IsValidIndex(Lower)&&
            Pose.IsValidIndex(Hand)&&Pose.IsValidIndex(Other)&&Pose.IsValidIndex(Waist))
        {
            FCSPose<FCompactPose> Base;
            Base.InitPose(Pose);
            auto Joint=[&](FCompactPoseBoneIndex B){return Base.GetComponentSpaceTransform(B);};
            FTransform A=Joint(Upper),B=Joint(Lower),C=Joint(Hand);
            const double Out=A.GetLocation().X>0?1.:-1.;
            FVector Goal=Joint(Waist).GetLocation()+FVector(Out*(20.-3.*R.Stroke),21.,6.);
            if(R.Gesture==FLakeRest::Sleeve)
            {
                // Approach the lower cuff from the front. The original
                // shoulder-height target folded the upper sleeve into the ribs.
                // The wrist stays in front of the ribs. Only the fingers
                // cross to the other side, at the height of the loose hem.
                Goal=Joint(Other).GetLocation()+FVector(Out*18.,24.,-19.-5.*R.Stroke);
            }
            if(R.Gesture==FLakeRest::Palm)
                Goal=A.GetLocation()+FVector(-Out*8.,38.,-19.+4.*R.Stroke);
            // A straight path from the rear hip to the cuff intersects
            // the belt twice. Sweep out around the hip before crossing.
            const double T=R.Reach;
            const double Sweep=4.*T*(1.-T);
            const FVector Arc=R.Gesture==FLakeRest::Sleeve?FVector(Out*10.,16.,-2.):
                FVector(Out*7.,10.,0.);
            const FVector Aim=FMath::Lerp(C.GetLocation(),Goal,T)+Arc*Sweep;
            // Keep the elbow on its own side. Let the wrist follow the forearm
            // and roll the palm around that axis when inspecting the hand.
            const FVector Elbow=R.Gesture==FLakeRest::Sleeve?A.GetLocation()+FVector(Out*12.,13.,-35.):
                (A.GetLocation()+Aim)*.5+FVector(Out*24.,-22.,-32.);
            const FVector Pole=FMath::Lerp(B.GetLocation(),Elbow,R.Reach);
            AnimationCore::SolveTwoBoneIK(A,B,C,Pole,Aim,false,1.,1.);
            Pose[Upper]=A.GetRelativeTransform(Joint(Pose.GetParentBoneIndex(Upper)));
            Pose[Lower]=B.GetRelativeTransform(A);
            if(R.Gesture==FLakeRest::Palm)
                Rotate(Hand,FQuat((C.GetLocation()-B.GetLocation()).GetSafeNormal(),Out*.82*R.Reach));
        }
        if(!Shift.IsNearlyZero())
        {
            FCSPose<FCompactPose> Legs;
            Legs.InitPose(Pose);
            for(int32 I=0;I<2;++I)
            {
                const auto A=Bone(I?TEXT("thigh_r"):TEXT("thigh_l")),B=Bone(I?TEXT("calf_r"):TEXT("calf_l"));
                const auto C=Bone(I?TEXT("foot_r"):TEXT("foot_l"));
                if(!Pose.IsValidIndex(A)||!Pose.IsValidIndex(B)||!Pose.IsValidIndex(C))continue;
                FTransform Hip=Legs.GetComponentSpaceTransform(A),Knee=Legs.GetComponentSpaceTransform(B),Foot=Legs.GetComponentSpaceTransform(C);
                const FVector Goal=Foot.GetLocation()-Shift;
                const FQuat Angle=Foot.GetRotation();
                const FVector Pole=Knee.GetLocation()+FVector(I?-6.:6.,42.,0.);
                AnimationCore::SolveTwoBoneIK(Hip,Knee,Foot,Pole,Goal,false,1.,1.);
                Foot.SetRotation(Angle);
                Pose[A]=Hip.GetRelativeTransform(Legs.GetComponentSpaceTransform(Pose.GetParentBoneIndex(A)));
                Pose[B]=Knee.GetRelativeTransform(Hip);
                Pose[C]=Foot.GetRelativeTransform(Knee);
            }
        }
        const auto& S=Target.Stride;
        if(!S.Grounded&&!Target.bGuided)return true;
        if(S.Move>.0001f&&Walking)
        {
            FPoseContext Striding(Output);
            FAnimationPoseData WalkData(Striding);
            Walking->GetAnimationPose(WalkData,FAnimExtractContext(S.Cycle*.25*Walking->GetPlayLength(),false));
            if(S.Run>.0001f&&Running)
            {
                // The run recording starts near mid-stance, later than the walk.
                FPoseContext Racing(Output);
                FAnimationPoseData RunData(Racing);
                const double Phase=FMath::Fmod(S.Cycle+3.80,4.);
                Running->GetAnimationPose(RunData,FAnimExtractContext(Phase*.25*Running->GetPlayLength(),false));
                for(auto J:Pose.ForEachBoneIndex())Striding.Pose[J].BlendWith(Racing.Pose[J],S.Run);
            }
            for(auto J:Pose.ForEachBoneIndex())Pose[J].BlendWith(Striding.Pose[J],S.Move);
        }
        const double Squat=Target.bGuided?double(S.Low):0.;
        const double Bend=.31*S.Low+.090*S.Drive+.60*Squat;
        for(const auto* N:{TEXT("spine_01"),TEXT("spine_02"),TEXT("spine_04")})
            Rotate(Bone(N),FQuat(X,-Bend/3.)*FQuat(Y,-.026*S.Bank));
        Rotate(Bone(TEXT("neck_01")),FQuat(X,.57*Bend));
        if(S.Low>.001f)
        {
            // Lead with the forearms for balance instead of letting both hands
            // hang behind the torso when ducking. +Y is forward in this rig.
            for(int32 Arm=0;Arm<2;++Arm)
            {
                Rotate(Bone(Arm?TEXT("upperarm_r"):TEXT("upperarm_l")),
                       FQuat(Y,(Arm?.14:-.14)*S.Low)*FQuat(X,(Arm?.24:.37)*S.Low));
                Rotate(Bone(Arm?TEXT("lowerarm_r"):TEXT("lowerarm_l")),FQuat(X,(Arm?.54:.64)*S.Low));
            }
        }
        const FVector Dip(0.,-8.*S.Low,-27.*S.Low-23.*Squat*Squat-1.32*S.Settle);
        if(!Dip.IsNearlyZero(.01))
        {
            // Lower the pelvis over the feet. Counter the root displacement in
            // both legs, keeping the walking clip's toe roll and heel height.
            Pose[FCompactPoseBoneIndex(0)].AddToTranslation(Dip);
            FCSPose<FCompactPose> Bent;
            Bent.InitPose(Pose);
            for(int32 Leg=0;Leg<2;++Leg)
            {
                const auto A=Bone(Leg?TEXT("thigh_r"):TEXT("thigh_l"));
                const auto B=Bone(Leg?TEXT("calf_r"):TEXT("calf_l"));
                const auto C=Bone(Leg?TEXT("foot_r"):TEXT("foot_l"));
                if(!Pose.IsValidIndex(A)||!Pose.IsValidIndex(B)||!Pose.IsValidIndex(C))continue;
                FTransform Hip=Bent.GetComponentSpaceTransform(A),Knee=Bent.GetComponentSpaceTransform(B),Foot=Bent.GetComponentSpaceTransform(C);
                const FQuat Angle=Foot.GetRotation();
                const double Side=Hip.GetLocation().X>0?1.:-1.;
                FVector Goal=Foot.GetLocation()-Dip;
                Goal.Y=FMath::Lerp(Goal.Y,Goal.Y*.62,double(S.Low));
                const FVector Pole=Knee.GetLocation()+FVector(Side*(4.+7.*S.Low),52.,0.);
                AnimationCore::SolveTwoBoneIK(Hip,Knee,Foot,Pole,Goal,false,1.,1.);
                Foot.SetRotation(Angle);
                Pose[A]=Hip.GetRelativeTransform(Bent.GetComponentSpaceTransform(Pose.GetParentBoneIndex(A)));
                Pose[B]=Knee.GetRelativeTransform(Hip);
                Pose[C]=Foot.GetRelativeTransform(Knee);
            }
        }
        if(!Target.bGuided&&!Target.bCounter)return true;
    }
    const double Sway=Target.Travel*FMath::Sin(Target.Phase-.24f);
    const double Pulse=Target.Travel*FMath::Cos(2*Target.Phase-.42f);
    const double Reach=Target.bGuided?0.:Target.Grip,Low=Reach*(1.-Target.Lift);
    // A reach beyond the near edge needs weight through the leading sandal.
    // The player's collision capsule stays put. No extra shift for the jar.
    const double Brace=Target.bSeat?0.:FMath::SmoothStep(64.,102.,.5*(Target.Palm[0].Y+Target.Palm[1].Y))*Reach;
    // On the far side of the reach, shift the pelvis over the leading
    // foot rather than straightening the elbow past its physical stop.
    const double Extension=FMath::SmoothStep(82.,108.,.5*(Target.Palm[0].Y+Target.Palm[1].Y));
    const double Advance=Target.bCounter?(34.+7.5*Extension)*Brace:20.*Brace;
    const double PlantIn=Target.bCounter?Target.StepIn*FMath::SmoothStep(49.,83.,.5*(Target.Palm[0].Y+Target.Palm[1].Y)):Brace;
    // Let the pelvis follow the animal and absorb the rise through the back.
    // The head begins looking into a turn before the ribcage follows.
    const double Bank=Target.bSeat?Target.Turn:0.;
    const double Lean=Target.bSeat?(.235+.031*Pulse+.40*Target.Slope):(.24*Reach+.70*Low+(Target.bCounter?.245:.11)*Brace);
    for(const auto* Name:{TEXT("spine_01"),TEXT("spine_02"),TEXT("spine_04")})
        Rotate(Bone(Name),FQuat(FVector::XAxisVector,-Lean/3.)*FQuat(FVector::YAxisVector,-.018*Sway-.031*Bank)*
            FQuat(FVector::ZAxisVector,.013*Bank));
    Rotate(Bone(TEXT("neck_01")),FQuat(FVector::XAxisVector,Lean*(Target.bSeat?.61:.34))*
        FQuat(FVector::ZAxisVector,.24*Bank)*FQuat(FVector::YAxisVector,.047*Bank));
    if(!Target.bSeat)
        Pose[FCompactPoseBoneIndex(0)].AddToTranslation(FVector(0,Advance-9*Low,-29*Low));
    FCSPose<FCompactPose> Now;
    Now.InitPose(Pose);
    auto At=[&](FCompactPoseBoneIndex I){return Now.GetComponentSpaceTransform(I);};
    for(int32 S=0;S<2&&!Target.bGuided;++S)
    {
        const auto A=Bone(S?TEXT("thigh_r"):TEXT("thigh_l")),B=Bone(S?TEXT("calf_r"):TEXT("calf_l"));
        const auto C=Bone(S?TEXT("foot_r"):TEXT("foot_l")),D=Bone(S?TEXT("ball_r"):TEXT("ball_l"));
        if(!Pose.IsValidIndex(A)||!Pose.IsValidIndex(B)||!Pose.IsValidIndex(C))continue;
        FTransform Hip=At(A),Knee=At(B),Foot=At(C);
        const double Out=Hip.GetLocation().X>0?1.:-1.;
        if(Target.bSeat)
        {
            auto Aim=[&](FCompactPoseBoneIndex I,FCompactPoseBoneIndex Child,const FVector& Dir)
            {
                FCSPose<FCompactPose> Chain;
                Chain.InitPose(Pose);
                FVector Segment=Chain.GetComponentSpaceTransform(Child).GetLocation()-Chain.GetComponentSpaceTransform(I).GetLocation();
                Rotate(I,FQuat::FindBetweenNormals(Segment.GetSafeNormal(),Dir.GetSafeNormal()));
            };
            Aim(A,B,FVector(Out*.40-.026*Sway,.66+.032*Out*Sway,-.66+.021*Pulse+.023*Out*Bank));
            Aim(B,C,FVector(Out*.035,-.21+.059*Pulse-.036*Out*Sway,-1.));
            if(Pose.IsValidIndex(D))Aim(C,D,FVector(Out*.17,1.,-.30-.041*Pulse));
        }
        else
        {
            const double Step=S==0?PlantIn:0.;
            const FVector Plant=Foot.GetLocation()+FVector(0,9*Low-Advance+Step*(Target.bCounter?32.:19.),29*Low+14.*Step*(1.-Step));
            const FVector Bend=Hip.GetLocation()+FVector(Out*15,50,-30);
            AnimationCore::SolveTwoBoneIK(Hip,Knee,Foot,Bend,Plant,false,1.,1.);
            Foot.SetRotation(At(C).GetRotation());
            Pose[A]=Hip.GetRelativeTransform(At(Pose.GetParentBoneIndex(A)));
            Pose[B]=Knee.GetRelativeTransform(Hip);
            Pose[C]=Foot.GetRelativeTransform(Knee);
        }
    }
    if(Target.bSeat)
    {
        if(Upright&&Target.SeatBlend<1.f)
        {
            FPoseContext Standing(Output);
            FAnimationPoseData Grounded(Standing);
            Upright->GetAnimationPose(Grounded,FAnimExtractContext(FMath::Fmod(Time,FMath::Max(.01,double(Upright->GetPlayLength()))),false));
            // Brace the upper body before the legs take the rider's weight.
            const float Mix=Target.SeatBlend;
            const float SaddleBrace=FMath::Sin(PI*Mix);
            const auto Spine=Bone(TEXT("spine_01"));
            for(FCompactPoseBoneIndex Joint:Pose.ForEachBoneIndex())
            {
                auto Ancestor=Joint;
                while(Pose.IsValidIndex(Ancestor)&&Ancestor!=Spine)Ancestor=Pose.GetParentBoneIndex(Ancestor);
                const float Weight=Pose.IsValidIndex(Spine)&&Ancestor==Spine?FMath::SmoothStep(0.f,.67f,Mix):FMath::SmoothStep(.25f,.98f,Mix);
                Pose[Joint].BlendWith(Standing.Pose[Joint],1.f-Weight);
            }
            const float Swing=FMath::SmoothStep(.22f,.56f,Mix)*(1.f-FMath::SmoothStep(.72f,.982f,Mix));
            Rotate(Spine,FQuat(FVector::XAxisVector,-.20*SaddleBrace-.15*Swing));
            Rotate(Bone(TEXT("spine_02")),FQuat(FVector::XAxisVector,-.12*SaddleBrace));
            Rotate(Bone(TEXT("neck_01")),FQuat(FVector::XAxisVector,.13*SaddleBrace));
            Rotate(Spine,FQuat(FVector::YAxisVector,Target.Flank*.19*SaddleBrace));
            // A pair of alternating steps when passing the nose, followed
            // by an asymmetric push-off. The outer foot stays long while
            // the knee nearer the animal folds up to clear the back.
            FCSPose<FCompactPose> Crossing;
            Crossing.InitPose(Pose);
            for(int32 I=0;I<2;++I)
            {
                const auto A=Bone(I?TEXT("thigh_r"):TEXT("thigh_l")),B=Bone(I?TEXT("calf_r"):TEXT("calf_l")),C=Bone(I?TEXT("foot_r"):TEXT("foot_l"));
                if(!Pose.IsValidIndex(A)||!Pose.IsValidIndex(B)||!Pose.IsValidIndex(C))continue;
                auto Hip=Crossing.GetComponentSpaceTransform(A),Knee=Crossing.GetComponentSpaceTransform(B),Foot=Crossing.GetComponentSpaceTransform(C);
                const double Out=Hip.GetLocation().X>0?1.:-1.;
                const double Wave=Out*Target.Flank*FMath::Sin(2.*PI*Target.Approach);
                const double Up=FMath::Max(0.,Wave);
                const bool Outside=Out*Target.Flank<0.;
                const double Weight=FMath::Square(double(SaddleBrace));
                FVector Goal=Foot.GetLocation()+FVector(Out*5.*Weight,18.*Wave+Weight*(Outside?-5.:7.),11.*Up+(Outside?-10.:12.)*Weight);
                FVector Guide=Knee.GetLocation()+FVector(Out*9,56,0);
                if(!Outside&&Swing>.0001f)
                {
                    // Mesh +X is the rider's left, +Y points toward the
                    // ears. Sweep the free leg back and over the rump.
                    // The opposite leg remains long on the landing side.
                    const double Sweep=FMath::SmoothStep(.38,.83,double(Mix));
                    const FVector Rear=Hip.GetLocation()+FVector(Out*(7.+29.*Sweep),-51.,11.+6.*Sweep);
                    Goal=FMath::Lerp(Goal,Rear,double(Swing));
                    Guide=FMath::Lerp(Guide,Hip.GetLocation()+FVector(Out*55.,16.,2.),double(Swing));
                }
                const FQuat Flat=Foot.GetRotation();
                AnimationCore::SolveTwoBoneIK(Hip,Knee,Foot,Guide,Goal,false,1.,1.);
                Foot.SetRotation(Outside?Flat:(FQuat(FVector::XAxisVector,-.98*Swing)*Flat).GetNormalized());
                Pose[A]=Hip.GetRelativeTransform(Crossing.GetComponentSpaceTransform(Pose.GetParentBoneIndex(A)));
                Pose[B]=Knee.GetRelativeTransform(Hip);
                Pose[C]=Foot.GetRelativeTransform(Knee);
            }
        }
    }
    const double Grip=Target.bSeat?FMath::SmoothStep(.18,.88,double(Target.SeatBlend)):double(Target.Grip);
    if(Grip<.0001)return true;
    if(Target.bSeat||Target.bCounter||Target.bGuided)
    {
        // A tight turn swings the far shoulder away from the withers by
        // several centimetres. Let the clavicle roll toward its contact
        // before solving the elbow. Keep the same bone lengths, and leave
        // a little slack so an extended arm can still soften at the elbow.
        Now.InitPose(Pose);
        for(int32 I=0;I<2;++I)
        {
            const auto Collar=Bone(I?TEXT("clavicle_r"):TEXT("clavicle_l"));
            const auto Upper=Bone(I?TEXT("upperarm_r"):TEXT("upperarm_l"));
            const auto Lower=Bone(I?TEXT("lowerarm_r"):TEXT("lowerarm_l"));
            const auto Hand=Bone(I?TEXT("hand_r"):TEXT("hand_l"));
            const auto Mid=Bone(I?TEXT("middle_01_r"):TEXT("middle_01_l"));
            if(!Pose.IsValidIndex(Collar)||!Pose.IsValidIndex(Upper)||!Pose.IsValidIndex(Lower)||
               !Pose.IsValidIndex(Hand)||!Pose.IsValidIndex(Mid))continue;
            const FVector Pivot=At(Collar).GetLocation(),Start=At(Upper).GetLocation();
            const FVector Elbow=At(Lower).GetLocation(),Wrist=At(Hand).GetLocation();
            const int32 Side=Start.X>0.?0:1;
            const double Length=FVector::Dist(Start,Elbow)+FVector::Dist(Elbow,Wrist);
            const double Pad=FVector::Dist(Wrist,At(Mid).GetLocation())*.79;
            const FVector Goal=Target.Palm[Side]-Target.FingerWay[Side]*Pad-Target.PadNormal[Side]*1.65;
            const FVector Span=Start-Pivot,Line=Goal-Pivot;
            const double Radius=Span.Size(),Distance=Line.Size(),Slack=Length-1.8;
            if(Radius<1.||Distance<1.||FVector::DistSquared(Start,Goal)<Slack*Slack)continue;
            const double Current=FMath::Acos(FMath::Clamp((Span|Line)/(Radius*Distance),-1.,1.));
            const double Desired=FMath::Acos(FMath::Clamp((Radius*Radius+Distance*Distance-Slack*Slack)/(2.*Radius*Distance),-1.,1.));
            const FVector Axis=FVector::CrossProduct(Span,Line).GetSafeNormal();
            const double Roll=FMath::Clamp(Current-Desired,0.,.49)*(Target.bSeat?
                FMath::SmoothStep(.55,.96,double(Target.SeatBlend)):double(Target.HandWeight[Side]));
            if(!Axis.IsNearlyZero())Rotate(Collar,FQuat(Axis,Roll));
        }
        Now.InitPose(Pose);
    }
    for(int32 S=0;S<2;++S)
    {
        const auto A=Bone(S?TEXT("upperarm_r"):TEXT("upperarm_l")),B=Bone(S?TEXT("lowerarm_r"):TEXT("lowerarm_l"));
        const auto C=Bone(S?TEXT("hand_r"):TEXT("hand_l")),D=Bone(S?TEXT("middle_01_r"):TEXT("middle_01_l"));
        if(!Pose.IsValidIndex(A)||!Pose.IsValidIndex(B)||!Pose.IsValidIndex(C)||!Pose.IsValidIndex(D))continue;
        const FTransform Shoulder=At(A),Elbow=At(B),Wrist=At(C);
        const double Out=Shoulder.GetLocation().X>0?1.:-1.;
        if(Target.bSeat||!Target.PadNormal[Out>0?0:1].IsNearlyZero())
        {
            const auto Index=Bone(S?TEXT("index_01_r"):TEXT("index_01_l"));
            const auto Pinky=Bone(S?TEXT("pinky_01_r"):TEXT("pinky_01_l"));
            const int32 Side=Out>0?0:1;
            if(Pose.IsValidIndex(Index)&&Pose.IsValidIndex(Pinky)&&!Target.PadNormal[Side].IsNearlyZero())
            {
                const FVector Fingers=At(D).GetLocation()-Wrist.GetLocation();
                const FVector Across=At(Pinky).GetLocation()-At(Index).GetLocation();
                const FVector Inward=(FVector::CrossProduct(Fingers,Across)*Out).GetSafeNormal();
                if(!Inward.IsNearlyZero())
                {
                    // The hand on the mounting side takes load first, then
                    // releases last. Keep the heel of the palm on the coat
                    // without bending the wrist to follow the idle clip.
                    const double Load=Target.bSeat?(Out*Target.Flank<0.?Grip:FMath::SmoothStep(.37,.96,double(Target.SeatBlend))):
                        double(Target.HandWeight[Side]);
                    if(Load<.0001)continue;
                    const FQuat Source=FRotationMatrix::MakeFromXZ(Fingers,Inward).ToQuat();
                    const FQuat Contact=FRotationMatrix::MakeFromXZ(Target.FingerWay[Side],Target.PadNormal[Side]).ToQuat();
                    FQuat Align=(Contact*Source.Inverse()).GetNormalized();
                    const FVector Pad=Fingers*.79+Inward*1.65;
                    const FVector Goal=Target.Palm[Side]-Align.RotateVector(Pad);
                    const FVector Aim=FMath::Lerp(Wrist.GetLocation(),Goal,Load)+FVector(Out*5.,0.,Target.bCounter?76.:26.)*(Load*(1.-Load));
                    const FVector Guide=Target.bSeat?Aim+FVector(Out*(8.+1.4*Pulse),-29.,-7.):
                        (Shoulder.GetLocation()+Aim)*.5+FVector(Out*(Target.bCounter?15.:12.),-19.,-42.);
                    const FVector Pole=FMath::Lerp(Elbow.GetLocation(),Guide,Load);
                    FTransform U=Shoulder,L=Elbow,H=Wrist;
                    AnimationCore::SolveTwoBoneIK(U,L,H,Pole,Aim,false,1.,1.);
                    // A tangent fit alone over-extends the wrist when the
                    // animal lowers its neck. Rotate around the planted pad
                    // until we have released the excess bend, then refit.
                    const double Limit=Target.bSeat?.43:.36;
                    for(int32 Pass=0;Pass<(Target.bSeat?1:4);++Pass)
                    {
                        const FVector FirstAxis=(H.GetLocation()-L.GetLocation()).GetSafeNormal();
                        const FVector FirstFinger=Align.RotateVector(Fingers).GetSafeNormal();
                        const double Flex=FMath::Acos(FMath::Clamp(FirstFinger|FirstAxis,-1.,1.));
                        if(Flex<=Limit||Load<=.01)break;
                        const auto Correct=FQuat::FindBetweenNormals(FirstFinger,FirstAxis);
                        Align=(FQuat::Slerp(FQuat::Identity,Correct,Load*(1.-Limit/Flex))*Align).GetNormalized();
                        U=Shoulder;L=Elbow;H=Wrist;
                        AnimationCore::SolveTwoBoneIK(U,L,H,Pole,Aim+(Target.Palm[Side]-Align.RotateVector(Pad)-Goal)*Load,false,1.,1.);
                    }
                    const FQuat Rest=(L.GetRotation()*Wrist.GetRelativeTransform(Elbow).GetRotation()).GetNormalized();
                    const FQuat Held=FQuat::Slerp(Rest,Align*Wrist.GetRotation(),Load).GetNormalized();
                    // Axial twist distributed along the forearm keeps the
                    // wrist planted as the shoulder dips through the stride.
                    const FVector Axis=(H.GetLocation()-L.GetLocation()).GetSafeNormal();
                    FQuat Twist=(Held*Rest.Inverse()).GetNormalized();
                    if(Twist.W<0.)Twist=Twist*(-1.);
                    const double Angle=2.*FMath::Atan2(FVector(Twist.X,Twist.Y,Twist.Z)|Axis,Twist.W);
                    L.SetRotation((FQuat(Axis,FMath::Clamp(Angle*.72,-1.32,1.32))*L.GetRotation()).GetNormalized());
                    H.SetRotation(Held);
                    Pose[A]=U.GetRelativeTransform(At(Pose.GetParentBoneIndex(A)));
                    Pose[B]=L.GetRelativeTransform(U);
                    Pose[C]=H.GetRelativeTransform(L);
                    if(Target.bCounter)
                        LakeDigitContact::Fit(Target,Pose,Bone,At,S,Side,Wrist,H,Load);
                    if((Target.bMeasureSeat||Target.bAudit)&&Load>=.999)
                    {
                        const FQuat TransformPad=(Held*Wrist.GetRotation().Inverse()).GetNormalized();
                        const FVector SolvedPad=H.GetLocation()+TransformPad.RotateVector(Pad);
                        const FVector Direction=TransformPad.RotateVector(Fingers).GetSafeNormal();
                        const double BendAngle=FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(Direction|Axis,-1.,1.)));
                        if(!Target.bSeat)
                        {
                            UE_LOG(LogTemp,Display,TEXT("LAKE palm contact=%s side=%d padErrorCm=%.3f wristDeg=%.2f target=%s reached=%s"),
                                Target.bCounter?TEXT("stall"):Target.bGuided?(Target.FingerWay[Side].Z<0&&Target.PadNormal[Side].Z<.5?TEXT("stone"):TEXT("load")):TEXT("jar"),
                                Side,FVector::Dist(SolvedPad,Target.Palm[Side]),BendAngle,*Target.Palm[Side].ToString(),*SolvedPad.ToString());
                        }
                        else UE_LOG(LogTemp,Display,TEXT("LAKE withers side=%d padErrorCm=%.3f wristDeg=%.2f travel=%.3f"),
                            Side,FVector::Dist(SolvedPad,Target.Palm[Side]),BendAngle,Target.Travel);
                    }
                    continue;
                }
            }
        }
        const FVector Palm=Wrist.InverseTransformPosition(At(D).GetLocation())*.85;
        const FTransform Rest=Wrist.GetRelativeTransform(Elbow);
        const FVector Goal=FMath::Lerp(Wrist.TransformPosition(Palm),Target.Palm[Out>0?0:1],Grip);
        const FVector Bend=FMath::Lerp(Elbow.GetLocation(),(Shoulder.GetLocation()+Goal)*.5+FVector(Out*22,-22,-28),Grip);
        FTransform U,L,H=Wrist;
        for(int32 K=0;K<3;++K)
        {
            const FVector To=Goal-H.TransformVector(Palm);
            U=Shoulder;L=Elbow;H=Wrist;
            AnimationCore::SolveTwoBoneIK(U,L,H,Bend,To,false,1.,1.);
            H=Rest*L;
        }
        Pose[A]=U.GetRelativeTransform(At(Pose.GetParentBoneIndex(A)));
        Pose[B]=L.GetRelativeTransform(U);
        Pose[C]=H.GetRelativeTransform(L);
    }
    return true;
}
