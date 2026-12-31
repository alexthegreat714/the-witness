// A tapered vessel leaves fingers curled around empty air. A shallow woven
// carrier lets the vessel rest on its foot while both hands take its weight.
// Close walkers use the displayed hand pose. The distant crowd shares curves.
namespace LakeJar
{
    // BasketEmpty.bin has an 18 cm foot, 25 cm lip and opposing ears.
    // The shallow lower wall contacts the upturned fingers. At the top
    // of the basket the inside diameter clears the clay by over 3 cm.
    static const FVector Size(.76,.76,.57);
    static const FVector TraySize(.69,.64,.285);
    static constexpr double Mat=0.34;

    // The curled fingers bear the foot and the flaring sides. Positions
    // are the actual MCP, PIP and DIP centres in the body's local space.
    static bool Fit(const FVector (&Pad)[2][3],FVector& Seat,double& Gap)
    {
        const FVector Mid=(Pad[0][1]+Pad[1][1])*.5;
        if(Mid.ContainsNaN()||FMath::Abs(Mid.X)>12.||Mid.Y<16.||Mid.Y>52.||Mid.Z<60.||Mid.Z>119.)return false;
        Seat=FVector(Mid.X,FMath::Clamp(Mid.Y-1.2,30.,41.),0.);
        double Support[2]={0.,0.};
        for(int32 S=0;S<2;++S)
            for(int32 P=0;P<3;++P)
            {
                const FVector Offset=Pad[S][P]-Seat;
                const double X=Offset.X/TraySize.X,Y=Offset.Y/TraySize.Y;
                const double Radius=FMath::Sqrt(X*X+Y*Y);
                if(Radius>26.)continue;
                const double Wall=TraySize.Z*FMath::Clamp((Radius-18.6)*4.15,0.,27.);
                // Finger skin sits above each joint. Use the proximal and
                // middle joints to bear the base, not the curled fingertips.
                if(P==0&&Radius<19.)continue;
                Support[S]=FMath::Max(Support[S],Pad[S][P].Z+.78-Wall);
            }
        if(Support[0]<=0.||Support[1]<=0.)return false;
        Seat.Z=(Support[0]+Support[1])*.5;
        Gap=FMath::Abs(Support[0]-Support[1])*.5;
        return true;
    }

    static bool Displayed(const USkeletalMeshComponent& Body,FVector& Seat)
    {
        static const FName Joints[2][3]={
            {TEXT("middle_03_l"),TEXT("middle_02_l"),TEXT("middle_01_l")},
            {TEXT("middle_03_r"),TEXT("middle_02_r"),TEXT("middle_01_r")}};
        const auto& Bones=Body.GetComponentSpaceTransforms();
        FVector Pad[2][3];
        for(int32 S=0;S<2;++S)
            for(int32 J=0;J<3;++J)
            {
                const int32 Index=Body.GetBoneIndex(Joints[S][J]);
                if(!Bones.IsValidIndex(Index))return false;
                Pad[S][J]=Bones[Index].GetTranslation();
            }
        double Gap=0.;
        return Fit(Pad,Seat,Gap);
    }

    // Sample ancestor chains once per body and sequence at load.
    static void Sample(const UAnimSequence& Clip,TArray<FVector>& Curve)
    {
        Curve.Reset();
        const USkeleton* Skeleton=Clip.GetSkeleton();
        if(!Skeleton||Clip.GetPlayLength()<=0)return;
        const FReferenceSkeleton& Ref=Skeleton->GetReferenceSkeleton();
        const int32 Tips[]={Ref.FindBoneIndex(TEXT("middle_03_l")),Ref.FindBoneIndex(TEXT("middle_03_r"))};
        if(Tips[0]==INDEX_NONE||Tips[1]==INDEX_NONE)return;
        constexpr int32 Count=16;
        Curve.Reserve(Count);
        double WorstGap=0.;
        for(int32 Frame=0;Frame<Count;++Frame)
        {
            const FAnimExtractContext Time(double(Frame)*Clip.GetPlayLength()/Count,false);
            FVector Pad[2][3];
            for(int32 S=0;S<2;++S)
            {
                int32 Depth=0;
                for(int32 I=Tips[S];I!=INDEX_NONE;I=Ref.GetParentIndex(I),++Depth)
                {
                    FTransform Joint=Ref.GetRefBonePose()[I];
                    Clip.GetBoneTransform(Joint,FSkeletonPoseBoneIndex(I),Time,false);
                    if(Depth<3)Pad[S][Depth]=FVector::ZeroVector;
                    for(int32 P=0;P<3&&P<=Depth;++P)Pad[S][P]=Joint.TransformPosition(Pad[S][P]);
                }
                if(Depth<3){Curve.Reset();return;}
            }
            FVector Seat;
            double Gap=0.;
            if(!Fit(Pad,Seat,Gap)){Curve.Reset();return;}
            WorstGap=FMath::Max(WorstGap,Gap);
            Curve.Add(Seat);
        }
        if(FParse::Param(FCommandLine::Get(),TEXT("LakeMotionTest")))
            UE_LOG(LogTemp,Display,TEXT("TOWN JAR %s tray %s rimZ %.2f support height asymmetry %.2f cm"),
                *Clip.GetName(),*Curve[0].ToString(),Curve[0].Z+Mat+71.5*Size.Z,WorstGap);
    }

    static FVector Support(FDweller& D,const UAnimSequenceTransformProviderDataInstance& Tracks,
        const TMap<int32,TArray<FVector>>& Curves,float Dt,const FVector& Fallback,float Hip)
    {
        if(!D.Way.Num())
        {
            D.JarSeat=FVector::ZeroVector;
            return FVector(30,34,-1.3);
        }
        FVector Seat=Fallback+FVector(0,0,Hip-84.);
        // UpdateStrideLinen has already finalized the displayed pose.
        if(const auto* Body=D.StrideBody.Get();Body&&Displayed(*Body,Seat))
        {
            D.JarSeat=Seat;
            return Seat;
        }
        Seat=Fallback+FVector(0,0,Hip-84.);
        const TArray<FVector>* Curve=Curves.Find(2*D.Kind+(D.Clip==4?1:0));
        if((D.Clip==3||D.Clip==4)&&Curve&&Curve->Num())
        {
            const float Duration=Tracks.GetSequencePlayLength(D.Clip);
            const float Phase=Tracks.GetPosition(D.Track,0).TargetPosition/FMath::Max(.001f,Duration);
            const float U=FMath::Clamp(Phase,0.f,1.f)*Curve->Num();
            const int32 K=FMath::FloorToInt(U);
            Seat=FMath::Lerp((*Curve)[K%Curve->Num()],(*Curve)[(K+1)%Curve->Num()],U-K);
        }
        // Damp discontinuities between grips without adding independent bob.
        D.JarSeat=D.JarSeat.IsZero()?Seat:FMath::Lerp(D.JarSeat,Seat,1.-FMath::Exp(-42.*Dt));
        return D.JarSeat;
    }
}
