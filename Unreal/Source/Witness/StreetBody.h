#pragma once
// Capernaum. The route owns the capsule, the recording supplies pose and
// momentum, and the solver projects the reach onto the actual resident limbs.
struct FStreetBody
{
    StreetClips::FMatcher Motion;
    FStreetCloth Linen;
    float Pose[10]={};
    double Reach=0., Hold=0., Rest=0., Age=0., Turn=0.;
    int Pieces=0, Activity=0;
    bool Report=false;
    void Sample(int Id,int Model,double Step,double Pace,bool Speaking,bool Quiet,double Inspect,float* SpineOut,int32 ClothTier,double TurnRate)
    {
        namespace MC=StreetClips;
        const bool Stall=(Id==2 || Id==7);
        if(Motion.ClipIndex<0)
        {
            Motion.Reset((Id*3+2*Model+1)%4,FMath::Fmod(2.373*Id+.4,5.));
            Rest=Stall?(Id==2?1.4:5.5):10.;
        }
        Hold=FMath::Max(0.,Hold-Step);
        Rest=FMath::Max(0.,Rest-Step);
        if(Speaking || Quiet || Pace>.08 || TurnRate!=0.)Hold=0.;
        else if(Stall && Hold<=0. && Rest<=0. && Inspect>.12)
        {
            Activity=Id==2?7:6;
            Hold=(MC::Clips[Activity].Count-3.)/MC::Rate;
            Rest=Hold+12.+FMath::Fmod(Age*2.3,14.);
        }
        const auto Kind=Pace>.15?MC::Walk:TurnRate!=0.?MC::Turn:Speaking?MC::Talk:Hold>0.?MC::Task:MC::Idle;
        const int Clip=Kind==MC::Talk?((Model==0 || Model==4)?5:4):Kind==MC::Task?Activity:-1;
        const int Old=Motion.ClipIndex;
        const auto Take=Motion.Tick(Step,Kind,float(Pace*125.),float(TurnRate),Clip);
        Report=Old!=Motion.ClipIndex || int(Age*0.5)!=int((Age+Step)*0.5);
        Age+=Step;
        const auto Point=[&](MC::EJoint I)
        {
            const auto& P=Take.J[I];
            return FVector(P.X,P.Y,P.Z);
        };
        const FVector Across=Point(MC::RShoulder)-Point(MC::LShoulder);
        const FVector Centre=(Point(MC::RShoulder)+Point(MC::LShoulder))*.5;
        const double Twist=FMath::Clamp(FMath::Atan2(-Across.X,Across.Y),-.45,.45);
        const double Roll=FMath::Clamp(FMath::Atan2(Across.Z,Across.Size2D()),-.14,.14);
        const double Forward=FMath::Clamp((Centre.X-Point(MC::Pelvis).X)*.39,-3.,5.2);
        const double Side=FMath::Clamp(Centre.Y*.55,-3.2,3.2);
        SpineOut[15]=float(SpineOut[15]*.52+Forward);
        SpineOut[16]=float(SpineOut[16]*.55+Side);
        SpineOut[17]=float(SpineOut[17]*.55+Twist*.68);
        SpineOut[18]=float(SpineOut[18]*.53+Roll*.78);
        // Keep the original gaze target while the rib cage turns underneath.
        SpineOut[10]-=float(Twist*.48);
        const auto Drag=Linen.Tick(Step,FVector2D(Forward*.51,Side*.6),Pace*125.,(Twist-Turn)/FMath::Max(.016,Step),ClothTier);
        Turn=Twist;
        Pose[8]=float(16.+Drag.X);
        Pose[9]=float(16.+Drag.Y);
        for(int Hand=0;Hand<2;++Hand)
        {
            const double Sign=Hand?1.:-1.;
            const auto Shoulder=Point(Hand?MC::RShoulder:MC::LShoulder);
            const FQuat Untwist(FVector::UpVector,-.6*Twist);
            const FVector Humerus=Untwist.RotateVector(Point(Hand?MC::RElbow:MC::LElbow)-Shoulder).GetSafeNormal();
            const FVector Radius=Untwist.RotateVector(Point(Hand?MC::RWrist:MC::LWrist)-Point(Hand?MC::RElbow:MC::LElbow)).GetSafeNormal();
            FVector Target=Humerus*29.4+Radius*25.25;
            // Preserve clearance around the spun wool on either hip. Only
            // allow a reach across the centreline well in front of the apron.
            const double Clear=FMath::SmoothStep(18.,32.,Target.X);
            const double Outer=Model==2?11.8:9.4;
            Target.Y=Sign*FMath::Clamp(Sign*Target.Y,FMath::Lerp(Outer,-15.,Clear),27.);
            Target.X=FMath::Max(-14.,Target.X);
            Target.Z=FMath::Clamp(Target.Z,-51.5,-7.);
            if(Kind==MC::Task)
            {
                // Keep the closed palm above the produce when it approaches the counter.
                const double Touch=FMath::SmoothStep(23.,38.,Target.X);
                Target.Z=FMath::Lerp(Target.Z,-39.+FMath::Clamp((Target.Z+30.)*.31,-3.,5.),.88*Touch);
            }
            Target=Target.GetClampedToSize(18.,54.);
            FVector Pole=Humerus*29.4;
            Pole.Y=Sign*FMath::Max(Outer,Sign*Pole.Y);
            Pole.X-=2.4;
            Pole.Z=FMath::Min(-17.,Pole.Z);
            FTransform A=FTransform::Identity,B(Pole),Effector(Target);
            FControlRigMathLibrary::SolveBasicTwoBoneIK(A,B,Effector,Pole,FVector::ForwardVector,
                FVector::UpVector,0.f,29.4f,25.25f,false,1.f,1.f);
            // Encode two unit vectors without a yaw seam at the hanging arm.
            FVector Upper=B.GetTranslation().GetSafeNormal();
            Upper.Y=Sign*FMath::Max(Sign*Upper.Y,Model==2?.316:.255);
            Upper.Z=FMath::Min(Upper.Z,-.47);
            Upper.Normalize();
            const FVector Lower=(Target-Upper*29.4).GetSafeNormal();
            Reach=Target.Size();
            Pose[4*Hand]=float(Upper.X);
            Pose[4*Hand+1]=float(Upper.Y);
            Pose[4*Hand+2]=float(FMath::Atan2(Lower.Y,Lower.X));
            Pose[4*Hand+3]=float(FMath::Clamp(Lower.Z,-.999,.84));
        }
    }
};
