#pragma once
#include "LakeCounterSurface.inl"

namespace LakeDigitContact
{
// Moving upper envelope from the cooked source triangles, sampled at 1 cm
// locally. This is a top-down brace. It is not a general underhand grasp.
template<int Rows,int Columns>
static double Height(const uint16 (&Grid)[Rows][Columns],double X,double Y)
{
    if(X<0.||Y<0.||X>=Columns-1||Y>=Rows-1)return 0.;
    const int I=int(X),J=int(Y);
    auto Line=[&](int K){return double(Grid[K][I])+(X-I)*(double(Grid[K][I+1])-Grid[K][I]);};
    return .1*FMath::Lerp(Line(J),Line(J+1),Y-J);
}

template<typename Lookup,typename Read>
static void Fit(const FLakeContact& Grip,FCompactPose& Pose,Lookup& Bone,Read& At,
    int S,int Side,const FTransform& Wrist,const FTransform& Held,double Load)
{
    static const TCHAR* const Names[2][5][3]={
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
    const double Sign=S?-1.:1.;
    const FTransform& Prop=Grip.CounterItem;
    const double Scale=Prop.GetScale3D().Z;
    if(Scale<.01)return;
    const FVector Up=Prop.GetUnitAxis(EAxis::Z);
    const FVector Fwd=FVector::VectorPlaneProject(Grip.FingerWay[Side],Up).GetSafeNormal();
    if(Fwd.IsNearlyZero())return;
    const FVector Across=FVector::CrossProduct(Fwd,Up)*Sign;
    auto Clearance=[&](const FVector& Point,double Radius)
    {
        const auto P=Prop.InverseTransformPosition(Point);
        const double Z=Grip.bLooseFish?Height(FishBig,P.X+20.,P.Y+12.):Height(BasketFish,P.X+28.,P.Y+26.);
        return (P.Z-Z)*Scale-Radius;
    };
    const FQuat Delta=(Held.GetRotation()*Wrist.GetRotation().Inverse()).GetNormalized();
    double Before[5]={},After[5]={};
    int Count=0;
    for(int D=0;D<5;++D)
    {
        const auto A=Bone(Names[S][D][0]),B=Bone(Names[S][D][1]),C=Bone(Names[S][D][2]);
        if(!Pose.IsValidIndex(A)||!Pose.IsValidIndex(B)||!Pose.IsValidIndex(C))continue;
        if(Pose.GetParentBoneIndex(B)!=A||Pose.GetParentBoneIndex(C)!=B)continue;
        const bool Thumb=D==4;
        const auto Start=At(A);
        const FVector Base=Held.GetLocation()+Delta.RotateVector(Start.GetLocation()-Wrist.GetLocation());
        const FVector Local[3]={Pose[B].GetTranslation().GetSafeNormal(),Pose[C].GetTranslation().GetSafeNormal(),FVector(Sign,0,0)};
        const double Length[3]={FVector::Dist(Start.GetLocation(),At(B).GetLocation()),
            FVector::Dist(At(B).GetLocation(),At(C).GetLocation()),Thumb?1.96:1.42};
        const double Radii[5]={.75,.75,.70,.66,.95};
        const double Spread[5]={-.094,-.02,-.033,.025,Grip.bLooseFish?-.63:-1.33};
        const double Bias[5]={.03,.07,.09,.105,.16};
        const double Pad=Radii[D];
        // The index leads. The little finger relaxes sooner on release.
        const double Mix=FMath::SmoothStep(Bias[D],.97,Load);
        double Opposition=0.;
        if(Thumb&&!Grip.bLooseFish)
        {
            // Find the intersection of the thumb arc and the actual willow
            // rim. A constant thumb angle misses the rim on oblique reaches.
            const FVector Radial=FVector::VectorPlaneProject(Base-Prop.GetLocation(),Up);
            const double R=FMath::Max(1.,Radial.Size()),Lip=23.*Scale;
            const double Arc=Length[0]+.86*Length[1]+.47*Length[2];
            const double CosA=FMath::Clamp((R*R+Arc*Arc-Lip*Lip)/(2.*R*Arc),-1.,1.);
            const FVector AimDir=FVector::CrossProduct(Radial,Up)*(Sign*FMath::Sqrt(1.-CosA*CosA))-Radial*CosA;
            Opposition=FMath::Clamp(FMath::Atan2(AimDir|Across,AimDir|Fwd)+.90,-.42,.42);
        }
        FVector Aim[3];
        double ExtraBend=0.,TipGap=0.;
        auto Sweep=[&](double T)
        {
            // The little finger hooks the outer braid. On the loose fish
            // the index and ring match opposite slopes of the flank.
            const double Bend=!Grip.bLooseFish&&D==3?1.22:
                Grip.bLooseFish&&D==2?.94:Grip.bLooseFish&&D==0?.73:.50+.76*T;
            const double Curl=FMath::Min(1.55,Bend+ExtraBend);
            const double Pitch[3]={-.45+1.0*T,-.45+T+Curl,-.45+T+1.58*Curl};
            FVector P=Base;
            double Least=100.;
            for(int J=0;J<3;++J)
            {
                const double Yaw=Opposition+Spread[D]+(Thumb?(Grip.bLooseFish?.32:.50)*J:0.);
                const double Flex=Thumb?(-.46+.74*T+(Grip.bLooseFish?.26:.43)*J):Pitch[J];
                Aim[J]=(Fwd*FMath::Cos(Yaw)+Across*FMath::Sin(Yaw))*FMath::Cos(Flex)-Up*FMath::Sin(Flex);
                const FVector Link=Aim[J]*Length[J];
                Least=FMath::Min(Least,Clearance(P+.5*Link,Pad));
                P+=Link;
                TipGap=Clearance(P,Pad);
                Least=FMath::Min(Least,TipGap);
            }
            return Least;
        };
        // The first supporting joint limits flexion. Do not drive a tip
        // through the wicker to force contact with the fish below the lip.
        auto Seat=[&](double Extra)
        {
            ExtraBend=Extra;
            double Min=-.33,Max=Thumb?.65:1.;
            for(int Pass=0;Pass<9;++Pass)
            {
                const double Test=.5*(Min+Max);
                if(Sweep(Test)>.025)Min=Test;
                else Max=Test;
            }
            return Sweep(Min);
        };
        const double SeatGap=Seat(0.);
        // On the fish, a middle joint can meet the flank while the pad
        // still hovers above the thinner fin. Flex PIP and DIP together,
        // refitting MCP at each step so the supported link never digs in.
        if(Grip.bLooseFish&&D<2&&Load>.6&&TipGap>.09)
        {
            double Best=0.,Loss=TipGap+8.*FMath::Max(0.,-SeatGap);
            const double Limit=FMath::SmoothStep(.60,.97,Load);
            for(int Step=1;Step<=9;++Step)
            {
                const double TryBend=Limit*.105*Step;
                const double Gap=Seat(TryBend);
                const double Cost=FMath::Abs(TipGap-.025)+8.*FMath::Max(0.,-Gap)+.08*TryBend;
                if(Cost<Loss){Best=TryBend;Loss=Cost;}
                if(TipGap<=.075&&Gap>=0.)break;
            }
            Seat(Best);
        }
        FQuat Parent=(Delta*At(Pose.GetParentBoneIndex(A)).GetRotation()).GetNormalized();
        const FCompactPoseBoneIndex Joint[3]={A,B,C};
        FVector Tip=Base;
        for(int J=0;J<3;++J)
        {
            const FQuat Rot=(Parent*Pose[Joint[J]].GetRotation()).GetNormalized();
            const FQuat Turn=FQuat::FindBetweenNormals(Rot.RotateVector(Local[J]),Aim[J]);
            const FQuat Next=(FQuat::Slerp(FQuat::Identity,Turn,Mix)*Rot).GetNormalized();
            Pose[Joint[J]].SetRotation((Parent.Inverse()*Next).GetNormalized());
            Parent=Next;
            Tip+=Next.RotateVector(Local[J])*Length[J];
        }
        if(Grip.bAudit&&Load>=.999)
        {
            const FVector Old=Held.GetLocation()+Delta.RotateVector(At(C).GetLocation()-Wrist.GetLocation()+At(C).GetRotation().RotateVector(Local[2])*Length[2]);
            Before[D]=Clearance(Old,Pad);
            After[D]=Clearance(Tip,Pad);
            ++Count;
        }
    }
    if(Count==5)
        UE_LOG(LogTemp,Display,TEXT("LAKE digit item=%s side=%d padCm=%.2f,%.2f,%.2f,%.2f,%.2f oldCm=%.2f,%.2f,%.2f,%.2f,%.2f"),
            Grip.bLooseFish?TEXT("fish"):TEXT("basket"),Side,After[0],After[1],After[2],After[3],After[4],
            Before[0],Before[1],Before[2],Before[3],Before[4]);
}
}
