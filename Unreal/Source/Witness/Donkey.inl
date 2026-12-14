// Included in FWitnessModule. All mesh sections share the standing origin.
// The first seven joints are the barrel, neck, skull, ears, tail and load.
// Each remaining triplet is the upper limb, cannon and hoof in FL FR HL HR order.
TArray<TWeakObjectPtr<AStaticMeshActor>> DonkeyParts[19];
FVector DonkeyLast=FVector::ZeroVector;
double DonkeyPhase=0., DonkeyWeight=0.;
bool DonkeyShown=false;

void FindDonkey(UWorld* World)
{
    for(auto& Group:DonkeyParts)Group.Reset();
    DonkeyShown=false;
    DonkeyPhase=DonkeyWeight=0.;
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

void PoseDonkey(bool Show,FVector Feet,double YawDegrees,double Seconds,float Dt)
{
    const bool Entering=Show&&!DonkeyShown;
    if(Show!=DonkeyShown)
    {
        for(auto& Group:DonkeyParts)
            for(auto& Actor:Group)if(Actor.IsValid())Actor->SetActorHiddenInGame(!Show);
        DonkeyShown=Show;
    }
    if(!Show)return;
    const double HoofTravel=Entering?0.:FVector::Dist2D(Feet,DonkeyLast);
    DonkeyLast=Feet;
    const double StepDuration=FMath::Clamp(double(Dt),.001,.125);
    constexpr double Stride=92.;
    constexpr double Tau=6.283185307179586;
    constexpr double Plant=.575;
    if(Entering||HoofTravel>95.)DonkeyWeight=0.;
    else
    {
        DonkeyPhase=FMath::Fmod(DonkeyPhase+HoofTravel/Stride,1.);
        const double Desire=FMath::Clamp(HoofTravel/(StepDuration*23.),0.,1.);
        DonkeyWeight+=(Desire-DonkeyWeight)*(1.-FMath::Exp(-StepDuration*11.));
    }
    const double Angle=DonkeyPhase*Tau;
    const double W=DonkeyWeight;
    const double Rest=1.-W;
    const FQuat Forward=FRotator(0.,YawDegrees,0.).Quaternion();
    // Anchor is a model-space hinge. Destination is the desired position of
    // that hinge in the animal's frame. No transforms accumulate over time.
    auto Place=[&](int Index,FVector Anchor,FVector Destination,FQuat Rotation)
    {
        const FVector P=Feet+Forward.RotateVector(Destination-Rotation.RotateVector(Anchor));
        const FQuat Q=Forward*Rotation;
        for(auto& Part:DonkeyParts[Index])if(Part.IsValid())
            Part->SetActorLocationAndRotation(P,Q,false,nullptr,ETeleportType::TeleportPhysics);
    };
    const double Breath=FMath::Sin(Seconds*2.04+.21*FMath::Sin(.62*Seconds));
    const FVector Center(0,0,90);
    const FVector Bob(.28*W*FMath::Sin(Angle*2.),.95*W*FMath::Sin(Angle),
                      .27*Breath+.96*W*FMath::Cos(2.*Angle+.35));
    const FQuat Barrel=FRotator(.49*W*FMath::Cos(Angle),.73*W*FMath::Sin(Angle),
                              1.31*W*FMath::Sin(Angle+.31)+.34*Rest*Breath).Quaternion();
    auto OnBody=[&](FVector P){return Center+Bob+Barrel.RotateVector(P-Center);};
    Place(0,Center,Center+Bob,Barrel);
    const FVector Withers(38,0,103);
    const double Graze=Rest*FMath::Pow(.5+.5*FMath::Sin(Seconds*.47),5.);
    const double Nod=W*FMath::Sin(Angle*2.-.6);
    const FQuat Neck=Barrel*FRotator(-9.*Graze+2.6*Nod+.55*Breath,
                                    3.3*FMath::Sin(Seconds*.79),0.).Quaternion();
    Place(1,Withers,OnBody(Withers),Neck);
    const FVector Poll(73,0,133);
    const FVector Skull=OnBody(Withers)+Neck.RotateVector(Poll-Withers);
    const FQuat Face=Neck*FRotator(-5.2*Graze+1.7*Nod,4.5*FMath::Sin(Seconds*.55),
                                 2.2*FMath::Sin(Seconds*1.06)).Quaternion();
    Place(2,Poll,Skull,Face);
    for(int I=0;I<2;++I)
    {
        const double Side=I?1.:-1.;
        const FVector Ear(72,Side*5.,145);
        const double Flick=FMath::Pow(.5+.5*FMath::Sin(Seconds*(2.46+.48*I)+I),19.);
        const auto Turn=FRotator(4.*Breath-13.*Flick,Side*17.*Flick,Side*(4.+9.*Flick)).Quaternion();
        Place(3+I,Ear,Skull+Face.RotateVector(Ear-Poll),Face*Turn);
    }
    const FVector Dock(-61,0,104);
    const double Swish=FMath::Pow(.5+.5*FMath::Cos(Seconds*.93),6.)*FMath::Sin(Seconds*6.);
    Place(5,Dock,OnBody(Dock),Barrel*FRotator(3.*Breath,0.,18.*Swish+6.*W*FMath::Sin(Angle)).Quaternion());
    const FVector Pack(0,0,110);
    Place(6,Pack,OnBody(Pack),Barrel*FRotator(.65*Nod,0.,1.15*W*FMath::Cos(Angle)).Quaternion());

    // Four distinct footfalls. Stance moves backwards at ground speed.
    // Swing brings the hoof forward in a smooth arc. The bent knee/hock
    // solutions preserve bone lengths and point in opposite directions.
    constexpr double Delay[]={.75,.25,0.,.5};
    for(int I=0;I<4;++I)
    {
        const double Sign=I<2?1.:-1.;
        const double Side=I%2==0?-1.:1.;
        const FVector Hip(42.*Sign,Side*13.,86);
        const FVector Knee(59.*Sign,Side*13.,42);
        const FVector Ankle(42.*Sign,Side*13.,8);
        const double Cycle=FMath::Fmod(DonkeyPhase+Delay[I],1.);
        const double U=FMath::Max(0.,(Cycle-Plant)/(1.-Plant));
        const double Swing=FMath::Sin(U*3.141592653589793);
        const double Offset=Stride*(.5*Plant-Cycle+U*U*(3.-2.*U));
        const FVector Hoof=Ankle+W*FVector(Offset,Side*1.7*Swing,12.*Swing*Swing);
        const FVector Top=OnBody(Hip);
        const FVector Axis=(Hoof-Top).GetSafeNormal();
        const double A2=(Hip-Knee).SizeSquared(), B2=(Knee-Ankle).SizeSquared();
        const double D=(Hoof-Top).Size();
        const double Along=(A2-B2+D*D)/(2.*D);
        const FVector Pole=FVector::VectorPlaneProject(FVector(Sign,0,0),Axis).GetSafeNormal();
        const FVector Bend=Top+Axis*Along+Pole*FMath::Sqrt(FMath::Max(0.,A2-Along*Along));
        Place(7+I*3,Hip,Top,FQuat::FindBetweenNormals((Knee-Hip).GetSafeNormal(),(Bend-Top).GetSafeNormal()));
        Place(8+I*3,Knee,Bend,FQuat::FindBetweenNormals((Ankle-Knee).GetSafeNormal(),(Hoof-Bend).GetSafeNormal()));
        Place(9+I*3,Ankle,Hoof,FRotator(-17.*W*FMath::Sin(Tau*U)*Swing,0.,0.).Quaternion());
    }
}
