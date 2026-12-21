// One physical animal per connected district. The Arbel freight journey
// temporarily owns the same rig. Never summon a mount from the notebook.
    bool Riding=false;
    double RideYaw=180.,RideSpeed=0.;
    int RideRegion=-1;
    FVector Hitch=FVector::ZeroVector;
    bool RideCanJump=false,RideLedges=false;
    float RideHint=0.f;
    int SaddleDistrict()const
    {
        if(Tale.BedSite || Tale.Traits.InCourt || Lake.Aboard || AtArbel() || Fisher.InCity() ||
           (Fisher.Mode==2 && Fisher.Scene>=13 && Fisher.Scene<=20 && !Valley.Area))return -1;
        return Valley.Area?11:Tale.Bank?8:0;
    }
    bool RideAllowed()const
    {
        return !Riding && CanReachHome() && !Walk.Hide && !Tale.BedSite && !AtBed && !Doze &&
            LifeMenu==ELife::None && !CarryingForMiriam() && !Leading && ArrivalCover<=0 &&
            SaddleDistrict()>=0 && DonkeyParts[0].Num()>0;
    }
    bool BySaddle()const
    {
        const FVector Gap=Hitch-HeroFeet();
        return RideAllowed() && RideRegion==SaddleDistrict() && !LowProfile() &&
            !Hero.Braced && Gap.Size2D()<194. && FMath::Abs(Gap.Z)<53.;
    }
    void Stable()
    {
        const int Region=SaddleDistrict();
        if(Region<0 || RideRegion==Region)return;
        RideRegion=Region;
        if(Region==11)
        {
            const auto& Landing=West::Landings[Valley.Area];
            RideYaw=Landing.Angle;
            Hitch=FVector(Landing.X,West::South+Landing.Y,Landing.Z)+
                  FRotator(0,RideYaw,0).RotateVector(FVector(141,105,0));
        }
        else
        {
            RideYaw=180.;
            Hitch=Region==8?FVector(-14425,116,127):FVector(771,50,0);
        }
        FHitResult Floor;
        if(Active->LineTraceSingleByChannel(Floor,Hitch+FVector(0,0,60),Hitch-FVector(0,0,95),
            ECC_Pawn,FCollisionQueryParams(SCENE_QUERY_STAT(WitnessHitch),false,Hero.Pawn.Get())))
            Hitch.Z=Floor.ImpactPoint.Z;
    }
    void ShowMount(double Sec,float Dt)
    {
        Stable();
        if(Riding)Hitch=HeroFeet()-FVector(0,0,2);
        const bool Visible=RideRegion>=0 && SaddleDistrict()==RideRegion &&
            Panel!=EPanel::Select && Panel!=EPanel::Byname && Panel!=EPanel::Given;
        PoseDonkey(Visible,Hitch,RideYaw,Sec,Dt,true);
    }
    void RideLog(const TCHAR* Event)const
    {
        if(Test)UE_LOG(LogTemp,Display,TEXT("HITCH %s x=%.1f y=%.1f z=%.1f yaw=%.1f speed=%.1f on=%d region=%d"),
            Event,Walk.Location.X,Walk.Location.Y,Walk.Location.Z,RideYaw,RideSpeed,int(Riding),RideRegion);
    }
    // Check both the foot placement and the entire path there. A nearby
    // hitch behind a wall cannot be used as a shortcut through the masonry.
    bool ChangeSeat(ACharacter* P,FVector Ground)
    {
        auto* Capsule=P->GetCapsuleComponent();
        const double Height=Capsule->GetScaledCapsuleHalfHeight();
        FCollisionQueryParams Q(SCENE_QUERY_STAT(WitnessDismount),false,P);
        FHitResult Floor;
        if(!Active->LineTraceSingleByChannel(Floor,Ground+FVector(0,0,58),Ground-FVector(0,0,59),ECC_Pawn,Q)
           || !P->GetCharacterMovement()->IsWalkable(Floor))return false;
        const FVector NewPos=Floor.ImpactPoint+FVector(0,0,Height+2.);
        // Lift the sweep above the rough stones underfoot, then check the
        // full-size capsule on landing. Never commit a partial move on failure.
        const auto Hull=FCollisionShape::MakeCapsule(Capsule->GetScaledCapsuleRadius(),Height);
        const double Step=FMath::Max(P->GetActorLocation().Z,NewPos.Z)+MoveStepClearance;
        const FVector A(P->GetActorLocation().X,P->GetActorLocation().Y,Step),B(NewPos.X,NewPos.Y,Step);
        if(Active->SweepTestByChannel(A,B,FQuat::Identity,ECC_Pawn,Hull,Q)
            || Active->OverlapBlockingTestByChannel(NewPos,FQuat::Identity,ECC_Pawn,Hull,Q))return false;
        P->GetCharacterMovement()->StopMovementImmediately();
        if(!P->SetActorLocation(NewPos,false,nullptr,ETeleportType::TeleportPhysics))return false;
        Walk.Location=P->GetActorLocation();
        return FVector::DistSquared(NewPos,Walk.Location)<25.;
    }
    bool SaddleKey(APlayerController* PC)
    {
        auto* P=Hero.Pawn.Get();
        if(!P || !PC->WasInputKeyJustPressed(EKeys::Y) || Walk.Journal || Panel!=EPanel::Outside ||
           !P->GetCharacterMovement()->IsMovingOnGround())return false;
        auto* Move=P->GetCharacterMovement();
        if(!Riding)
        {
            if(!BySaddle())return false;
            if(!ChangeSeat(P,Hitch))
            {
                Walk.Say(TEXT("DONKEY"),TEXT("Come closer along the open side."),1.7f);
                RideLog(TEXT("blocked"));return true;
            }
            P->StopJumping();
            RideCanJump=Move->GetNavAgentPropertiesRef().bCanJump;
            Move->GetNavAgentPropertiesRef().bCanJump=false;
            RideLedges=Move->bCanWalkOffLedges;Move->bCanWalkOffLedges=false;
            PC->SetIgnoreMoveInput(true);
            P->ConsumeMovementInputVector();
            Riding=true;RideSpeed=0;RideHint=6;Hero.Hint=0;Hero.NearWall=false;
            Driving=Travelling=false;WalkRoom=0;Walk.Remaining=0;
            PC->SetControlRotation(FRotator(-12,RideYaw,0));
            RideLog(TEXT("mount"));
        }
        else
        {
            // Stop before placing either foot. Prefer the side facing the door.
            RideSpeed=0;Move->StopMovementImmediately();P->ConsumeMovementInputVector();
            const FRotator Facing(0,RideYaw,0);
            const FVector Origin=HeroFeet();
            const double Sign=(Lodging().Mark-Origin).Dot(Facing.RotateVector(FVector::RightVector))>=0?1.:-1.;
            for(const FVector& Offset:{FVector(0,110*Sign,0),FVector(0,-110*Sign,0),
                                        FVector(-102,100*Sign,0),FVector(-102,-100*Sign,0),FVector(-163,0,0)})
            {
                if(!ChangeSeat(P,Origin+Facing.RotateVector(Offset)))continue;
                Hitch=Origin-FVector(0,0,2);
                PC->SetIgnoreMoveInput(false);
                Move->MaxWalkSpeed=Hero.OriginalSpeed;
                Move->GetNavAgentPropertiesRef().bCanJump=RideCanJump;
                Move->bCanWalkOffLedges=RideLedges;
                Riding=false;Walk.Remaining=0;RideLog(TEXT("dismount"));return true;
            }
            Walk.Say(TEXT("DONKEY"),TEXT("Find open ground to get down."),1.8f);
            RideLog(TEXT("no-room"));
        }
        return true;
    }
    void Steer(APlayerController* PC,float Dt)
    {
        if(!Riding || !Hero.Pawn.IsValid())return;
        auto* P=Hero.Pawn.Get();auto* Move=P->GetCharacterMovement();
        const auto Key=[&](FKey K){return PC->IsInputKeyDown(K);};
        if(Panel!=EPanel::Outside || Walk.Journal || PC->WasInputKeyJustPressed(EKeys::J) ||
           PC->WasInputKeyJustPressed(EKeys::M) || PC->WasInputKeyJustPressed(EKeys::Y))
        {
            RideSpeed=0.;Move->StopMovementImmediately();P->ConsumeMovementInputVector();return;
        }
        const double Step=FMath::Clamp(double(Dt),0.,.1);
        RideHint=FMath::Max(0.f,RideHint-Dt);
        const double Turn=(double(Key(EKeys::D))-double(Key(EKeys::A)))*(114.-RideSpeed*.096)*Step;
        RideYaw=FMath::UnwindDegrees(RideYaw+Turn);
        if(Turn)PC->SetControlRotation(PC->GetControlRotation()+FRotator(0,Turn,0));
        const bool Brake=Key(EKeys::S);
        double TargetSpeed=!Brake && Key(EKeys::W)?(Key(EKeys::LeftShift)||Key(EKeys::RightShift)?510.:380.):0.;
        const FVector Forward=FRotator(0,RideYaw,0).Vector(),Feet=HeroFeet();
        const FVector Ahead=Feet+Forward*(108.+RideSpeed*Step);
        FCollisionQueryParams Q(SCENE_QUERY_STAT(WitnessRide),false,P);
        const bool Boundary=RideRegion==0?(Ahead.X>1840 || Ahead.X< -5990 || FMath::Abs(Ahead.Y)>2940):
            RideRegion==8?(Ahead.X< -16390 || Ahead.X> -13560 || FMath::Abs(Ahead.Y)>2400):
            (Ahead.X< -24980 || Ahead.X>4700 || Ahead.Y<284800 || Ahead.Y>314100);
        if(Boundary || Active->SweepTestByChannel(Feet+FVector(0,0,113),Ahead+FVector(0,0,113),
                FQuat::Identity,ECC_Pawn,FCollisionShape::MakeSphere(23.f),Q) ||
            !Active->LineTraceTestByChannel(Ahead+FVector(0,0,45),Ahead-FVector(0,0,56),ECC_Pawn,Q))
        {
            RideSpeed=TargetSpeed=0;Move->StopMovementImmediately();
        }
        RideSpeed=FMath::FInterpConstantTo(RideSpeed,TargetSpeed,Step,Brake?980.:TargetSpeed<RideSpeed?620.:320.);
        Move->MaxWalkSpeed=float(RideSpeed);
        if(Test && RideSpeed>0 && ++RideTicks%18==0)RideLog(TEXT("trot"));
        if(RideSpeed>0)P->AddMovementInput(Forward,1.f,true);
    }
    int RideTicks=0;
    static constexpr double MoveStepClearance=23.;
