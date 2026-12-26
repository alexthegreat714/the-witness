// Included in FWitnessModule. All mesh sections share the standing origin.
// The first seven joints are the barrel, neck, skull, ears, tail and load.
// Each remaining triplet is the upper limb, cannon and hoof in FL FR HL HR order.
TArray<TWeakObjectPtr<AStaticMeshActor>> DonkeyParts[19];
FVector DonkeyLast=FVector::ZeroVector;
double DonkeyPhase=0., DonkeyWeight=0.;
bool DonkeyShown=false;
double DonkeyTrot=0.,DonkeyPace=0.,DonkeyPreviousYaw=0.,DonkeyTurn=0.;
FVector DonkeyTrack=FVector::ForwardVector;
bool DonkeySaddled=false;
#include "DonkeyRidePose.inl"
#include "DonkeyTail.inl"

void FindDonkey(UWorld* World)
{
    if(DonkeyBlanket.IsValid())DonkeyBlanket->DestroyComponent();
    if(DonkeyLines.IsValid())DonkeyLines->DestroyComponent();
    DonkeyBlanket.Reset();DonkeyLines.Reset();
    if(DonkeyCoat.IsValid())
    {
        for(auto& Body:DonkeyParts[0])if(Body.IsValid())
            Body->GetStaticMeshComponent()->SetVisibility(true,false);
        DonkeyCoat->DestroyComponent();
    }
    DonkeyCoat.Reset();
    for(auto& Group:DonkeyParts)Group.Reset();
    DonkeyShown=DonkeySaddled=false;
    DonkeyPhase=DonkeyWeight=DonkeyTrot=DonkeyPace=DonkeyTurn=0.;
    TArray<FName> Labels;
    for(int I=0;I<19;++I)
        Labels.Emplace(*FString::Printf(TEXT("ArbelDonkey%02d"),I));
    for(TActorIterator<AStaticMeshActor> It(World);It;++It)
    {
        for(int I=0;I<19;++I)
        {
            if(!It->ActorHasTag(Labels[I]))continue;
            It->SetActorHiddenInGame(true);
            It->SetActorEnableCollision(false);
            DonkeyParts[I].Add(*It);
            break;
        }
    }
}

void PoseDonkey(bool Show,FVector Feet,double YawDegrees,double Seconds,float Dt,bool RidingRig=false)
{
    const bool Entering=Show && (!DonkeyShown || RidingRig!=DonkeySaddled);
    if(Entering || Show!=DonkeyShown)
    {
        if(Show && RidingRig)FitDonkeyPad();
        if(Show && !DonkeyCoat.IsValid() && !DonkeyParts[0].IsEmpty())
            if(auto* Body=DonkeyParts[0][0].Get())
            {
                DonkeyCoat=Needle(Body,Body->GetRootComponent());
                DonkeyCoat->SetMaterial(0,Body->GetStaticMeshComponent()->GetMaterial(0));
                // Hide only the old barrel geometry. The animated saddle,
                // reins and skin are children of this same transform.
                Body->GetStaticMeshComponent()->SetVisibility(false,false);
            }
        for(int I=0;I<19;++I)
            for(auto& Actor:DonkeyParts[I])if(Actor.IsValid())
                Actor->SetActorHiddenInGame(!Show || (I==6 && RidingRig) ||
                    (DonkeyCoat.IsValid() && (I==1 || I==5 || (I>=7 && (I-7)%3==0))));
        DonkeySaddled=Show && RidingRig;
        if(DonkeyBlanket.IsValid())DonkeyBlanket->SetVisibility(DonkeySaddled);
        if(!DonkeySaddled && DonkeyLines.IsValid())DonkeyLines->SetVisibility(false);
        DonkeyShown=Show;
    }
    if(!Show)return;
    const FQuat Forward=FRotator(0.,YawDegrees,0.).Quaternion();
    const FVector Delta=Forward.UnrotateVector(Feet-DonkeyLast);
    const double TurnStep=RidingRig?FMath::DegreesToRadians(FMath::UnwindDegrees(YawDegrees-DonkeyPreviousYaw)):0.;
    const double HoofTravel=FMath::Sqrt(Delta.SizeSquared2D()+FMath::Square(44.*TurnStep));
    DonkeyLast=Feet;DonkeyPreviousYaw=YawDegrees;
    const double StepDuration=FMath::Clamp(double(Dt),.001,.125);
    constexpr double Tau=6.283185307179586;
    const bool ResetStride=Entering || HoofTravel>95.;
    if(ResetStride)
    {
        DonkeyWeight=DonkeyPace=DonkeyTrot=DonkeyTurn=0.;
        DonkeyTrack=FVector::ForwardVector;
    }
    else if(RidingRig && Dt>0.f)
    {
        // Integrate actual movement, including short steps when turning in
        // place. Input against an obstacle must not produce a stationary trot.
        const double Response=1.-FMath::Exp(-StepDuration*13.);
        DonkeyPace+=Response*(HoofTravel/StepDuration-DonkeyPace);
        DonkeyTrot=FMath::SmoothStep(155.,285.,DonkeyPace);
        if(HoofTravel>.001)
        {
            const FVector Track(Delta.X/HoofTravel,Delta.Y/HoofTravel,0.);
            const double Ease=DonkeyWeight<.02?1.:Response;
            DonkeyTrack+=Ease*(Track-DonkeyTrack);
            DonkeyTurn+=Ease*(TurnStep/HoofTravel-DonkeyTurn);
        }
    }
    // As a trot lengthens, less of the cycle is spent on the ground. Keep a
    // 53 cm contact path and preserve the original pack animal's walking pace.
    const double Stride=RidingRig?FMath::Clamp(89.+.245*DonkeyPace,89.,216.):92.;
    const double Plant=RidingRig?FMath::Min(.60,53./Stride):.575;
    if(!ResetStride && (Dt>0.f || !RidingRig))
    {
        DonkeyPhase=FMath::Fmod(DonkeyPhase+HoofTravel/Stride,1.);
        const double Desire=FMath::Clamp(HoofTravel/(StepDuration*23.),0.,1.);
        DonkeyWeight+=(Desire-DonkeyWeight)*(1.-FMath::Exp(-StepDuration*11.));
    }
    if(RidingRig && Riding && Test && StreetPreview)
        UE_LOG(LogTemp,Display,TEXT("RIDE_GAIT phase=%.5f pace=%.2f trot=%.3f plant=%.4f"),
            DonkeyPhase,DonkeyPace,DonkeyTrot,Plant);
    const double Angle=DonkeyPhase*Tau;
    const double W=DonkeyWeight;
    const double Rest=1.-W;
    // Anchor is a model-space hinge. Destination is the desired position of
    // that hinge in the animal's frame. No transforms accumulate over time.
    auto Place=[&](int Index,FVector Anchor,FVector Destination,FQuat Rotation)
    {
        const FVector P=Feet+Forward.RotateVector(Destination-Rotation.RotateVector(Anchor));
        const FQuat Q=Forward*Rotation;
        for(auto& Part:DonkeyParts[Index])if(Part.IsValid())
            Part->SetActorLocationAndRotation(P,Q,false,nullptr,Leap(Part.Get(),P));
    };
    const double Breath=FMath::Sin(Seconds*2.04+.21*FMath::Sin(.62*Seconds));
    const FVector Center(0,0,90);
    const double Trot=DonkeyTrot;
    const double Lean=FMath::Clamp(DonkeyTurn*DonkeyPace,-1.5,1.5)*W;
    const FVector Bob((.28+.32*Trot)*W*FMath::Sin(Angle*2.),(.95-.55*Trot)*W*FMath::Sin(Angle),
                      .27*Breath+(.96+1.75*Trot)*W*FMath::Cos(2.*Angle+(RidingRig?-.56:.35)));
    const FQuat Barrel=FRotator(.49*W*FMath::Cos(Angle),.73*W*FMath::Sin(Angle),
                              1.31*W*FMath::Sin(Angle+.31)+.34*Rest*Breath+Lean*1.65).Quaternion();
    auto OnBody=[&](FVector P){return Center+Bob+Barrel.RotateVector(P-Center);};
    Place(0,Center,Center+Bob,Barrel);
    const FVector Withers(38,0,103);
    const double Attend=Seconds*.58+.67*FMath::Sin(.36*Seconds);
    const double Graze=Rest*FMath::Pow(.5+.5*FMath::Sin(Seconds*.47+.56*FMath::Sin(Seconds*.24)),5.)*
        (RidingRig && Riding?.29:1.);
    const double Nod=W*(1.-Trot*.47)*FMath::Sin(Angle*2.-.6);
    const double Glance=(1.-.74*W)*FMath::Sin(Attend)*FMath::Pow(.5+.5*FMath::Cos(Seconds*.83),3.);
    const FQuat Neck=Barrel*FRotator(-9.*Graze+2.6*Nod+.55*Breath,
                                    5.4*Glance+.87*W*FMath::Sin(Angle-.25)+Lean*4.1,0.).Quaternion();
    if(!DonkeyCoat.IsValid())Place(1,Withers,OnBody(Withers),Neck);
    const FVector Poll(73,0,133);
    const FVector Skull=OnBody(Withers)+Neck.RotateVector(Poll-Withers);
    const FQuat Face=Neck*FRotator(-5.2*Graze+1.7*Nod,6.8*Glance+1.2*FMath::Sin(Attend),
                                 2.2*FMath::Sin(Attend*1.67)).Quaternion();
    Place(2,Poll,Skull,Face);
    for(int I=0;I<2;++I)
    {
        const double Side=I?1.:-1.;
        const FVector Ear(72,Side*5.,145);
        const double Pulse=Seconds*(2.46+.48*I)+I+1.22*FMath::Sin(Attend*1.35+I);
        const double Flick=FMath::Pow(.5+.5*FMath::Sin(Pulse),19.);
        const double Prick=FMath::Max(0.,Side*Glance);
        const auto Turn=FRotator(2.*Breath-16.*Flick+5.*Prick+1.5*Nod,
            Side*(19.*Flick+22.*Prick),Side*(4.+9.*Flick-7.*Prick)).Quaternion();
        Place(3+I,Ear,Skull+Face.RotateVector(Ear-Poll),Face*Turn);
    }
    if(!DonkeyCoat.IsValid())Place(5,Center,Center+Bob,Barrel);
    const FVector Pack(0,0,110);
    if(RidingRig)FitDonkeyReins(Feet,Forward,OnBody(FVector::ZeroVector),Barrel,Skull,Face,Angle);
    else Place(6,Pack,OnBody(Pack),Barrel*FRotator(.65*Nod,0.,1.15*W*FMath::Cos(Angle)).Quaternion());

    // Four distinct footfalls. Stance moves backwards at ground speed.
    // Swing brings the hoof forward in a smooth arc. A foreleg bears weight
    // nearly straight, then folds forward at the carpus as it lifts.
    constexpr double Delay[]={.75,.25,0.,.5};
    FVector Bends[4];
    for(int I=0;I<4;++I)
    {
        const double Sign=I<2?1.:-1.;
        const double Side=I%2==0?-1.:1.;
        const FVector Hip(42.*Sign,Side*13.,86);
        const FVector Knee(59.*Sign,Side*13.,42);
        const FVector Ankle(42.*Sign,Side*13.,8);
        // Diagonals land together in the trot. Centre each stance on a
        // downward beat, while retaining four distinct footfalls at a walk.
        const double Diagonal=(I==0 || I==3?.705:.205)+.5*Plant;
        const double Lag=FMath::Lerp(Delay[I],Diagonal,Trot);
        const double Cycle=FMath::Fmod(DonkeyPhase+Lag,1.);
        const double U=FMath::Max(0.,(Cycle-Plant)/(1.-Plant));
        const double Swing=FMath::Sin(U*3.141592653589793);
        // Match ground speed on both ends of the swing. A brief follow-
        // through at heel lift avoids clipping the stride into a flat spot.
        const double Lobe=U*(1.-U);
        const double Offset=U>0.?Stride*(Plant*(U*U*(3.-2.*U)-.5)
            -(1.-Plant)*Lobe*(1.-2.*U)*FMath::Exp(-8.*Lobe)):Stride*(.5*Plant-Cycle);
        FVector Hoof=Ankle+W*FVector(Offset,Side*1.7*Swing,12.*Swing*Swing);
        const FVector Top=OnBody(Hip);
        if(RidingRig)
        {
            const FVector Path=DonkeyTrack+DonkeyTurn*FVector(-Ankle.Y,Ankle.X,0.);
            const FVector Step=Path*Offset;
            // When pivoting, shorten the inside step before the hooves cross
            // the midline. Leave space for the two knees on each side, too.
            const double Across=FMath::Clamp(Side*Step.Y,-6.,11.);
            constexpr double Stand[]={2.,-3.,-3.5,5.};
            const double Lift=(10.+4.7*Trot+.9*Sign)*(1.+.2*Sign*FMath::Sin(Tau*U));
            Hoof=Ankle+W*FVector(FMath::Clamp(Step.X,-31.,31.),
                Side*(Across+(1.3+.7*Trot)*Swing*Swing),Lift*Swing*Swing)+
                Rest*FVector(Stand[I],Side*(I<2?-.54:.75),0.);
            // Limit horizontal reach rather than stretching a bone or lifting
            // the planted foot, especially on an outside leg during a turn.
            const FVector Reach=Hoof-Top;
            const double Limit=FMath::Sqrt(FMath::Max(0.,84.7*84.7-Reach.Z*Reach.Z));
            if(Reach.Size2D()>Limit)
            {
                const FVector AtLimit=Top+Reach.GetSafeNormal2D()*Limit;
                Hoof.X=AtLimit.X;Hoof.Y=AtLimit.Y;
            }
        }
        const FVector Axis=(Hoof-Top).GetSafeNormal();
        const double A2=(Hip-Knee).SizeSquared(), B2=(Knee-Ankle).SizeSquared();
        const double D=(Hoof-Top).Size();
        const double Along=(A2-B2+D*D)/(2.*D);
        const FVector Pole=FVector::VectorPlaneProject(FVector(Sign,0,0),Axis).GetSafeNormal();
        FVector Bend=Top+Axis*Along+Pole*FMath::Sqrt(FMath::Max(0.,A2-Along*Along));
        if(I<2 && DonkeyCoat.IsValid())
        {
            // Let the shoulder slide under the skin. The cannon keeps its
            // exact length from hoof to wrist even through the weight shift.
            const double Flexion=3.+W*(.8+17.*Swing*Swing);
            Bend=Hoof-Axis*FMath::Sqrt(B2-Flexion*Flexion)+Pole*Flexion;
        }
        Bends[I]=Center+Barrel.UnrotateVector(Bend-Center-Bob);
        if(!DonkeyCoat.IsValid())
            Place(7+I*3,Hip,Top,FQuat::FindBetweenNormals((Knee-Hip).GetSafeNormal(),(Bend-Top).GetSafeNormal()));
        Place(8+I*3,Knee,Bend,FQuat::FindBetweenNormals((Ankle-Knee).GetSafeNormal(),(Hoof-Bend).GetSafeNormal()));
        Place(9+I*3,Ankle,Hoof,FRotator(-17.*W*FMath::Sin(Tau*U)*Swing,0.,0.).Quaternion());
    }
    if(!DonkeyCoat.IsValid())return;
    // Rebuilding the coat costs milliseconds. Standing at a distance, it only
    // breathes and flicks its tail, so a few poses a second look the same.
    double Wait=0.;
    const auto* Viewer=Active->GetFirstPlayerController();
    if(DonkeyWeight<.02 && !Riding && Viewer && Viewer->PlayerCameraManager)
    {
        const double Range=FVector::Dist(Viewer->PlayerCameraManager->GetCameraLocation(),Feet);
        Wait=Range>1200.?1./12.:Range>600.?1./24.:0.;
    }
    if(Entering || !DonkeyCoat->GetNumSections() ||
        (DonkeyCoat->WasRecentlyRendered() && FMath::Abs(Seconds-DonkeyCoatAt)>=Wait))
    {
        DonkeyCoatAt=Seconds;
        PoseDonkeyCoat(Bends,Barrel.Inverse()*Neck,Seconds,Angle,Lean);
    }
}
