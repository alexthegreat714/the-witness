// The pawn's eye remains the origin for every mission and line-of-sight test.
// Only the rendered camera retreats. No mission ever receives a through-wall view.
void ALakeWalker::EndPlay(const EEndPlayReason::Type Reason)
{
    if(Traveller && Traveller->Actor.IsValid())Traveller->Actor->Destroy();
    Traveller.Reset();
    Super::EndPlay(Reason);
}
namespace LakeTether { bool Read(const ULakeStory*,FVector&,float&); }
void ALakeWalker::Ride(float Dt)
{
    const bool RideNotice=NoticeLeft>0&&(Notice==TEXT("R   Ride")||Notice==TEXT("R   Dismount"));
    ATownDay* Day=nullptr;
    for(TActorIterator<ATownDay> It(GetWorld());It;++It)if(It->bAfter&&!It->IsActorBeingDestroyed()){Day=*It;break;}
    auto* PC=Cast<APlayerController>(GetController());
    const bool Busy=Day&&Day->Occupied();
    if(!Day||!PC||bSeated||bSwims)
    {
        if(Mount&&Mount->Root.IsValid())Mount->Root->SetVisibility(false,true);
        CallPath.Reset();
        SaddleTime=SaddleMix=StepDown=0;
        if(RideNotice)NoticeLeft=0;
        bRiding=false;return;
    }
    if(!Mount||!Mount->Root.IsValid())
    {
        Mount=MakeShared<FLakeHorse>();
        LakeSteed(*Mount,Day,true);
        if(!Mount->Root.IsValid())return;
        FVector Start=Day->Spot({-24,22}),Saved;
        float Heading=145.f,Angle=0;
        if(LakeTether::Read(Day->Story.Get(),Saved,Angle))
        {
            // Reload on foot. If he was in the saddle, leave the animal
            // alongside him on a clear flank. Never straddle a wall or ledge.
            const FVector Feet=GetActorLocation()-FVector(0,0,88);
            const FVector Side=FRotator(0,Angle+90,0).Vector();
            const bool Together=FVector::DistSquared2D(Feet,Saved)<FMath::Square(82.);
            const FCollisionQueryParams Skip(SCENE_QUERY_STAT(LakeTetherFloor),false,this);
            for(float Offset:{0.f,135.f,-135.f,97.f,-97.f})
            {
                const FVector Trial=Saved+Side*Offset;
                if(FVector::DistSquared2D(Trial,Feet)<FMath::Square(82.))continue;
                FHitResult Ground;
                if(!GetWorld()->LineTraceSingleByChannel(Ground,Trial+FVector(0,0,46),Trial-FVector(0,0,56),ECC_Pawn,Skip)
                   ||Ground.ImpactNormal.Z<.78||Ground.ImpactPoint.Z< -18)continue;
                const FVector Candidate=Ground.ImpactPoint;
                if(!LakeCall::Free(this,Candidate,Candidate)||
                   ((Together||Offset!=0)&&!LakeCall::Free(this,Saved,Candidate)))continue;
                Start=Candidate;Heading=Angle;
                UE_LOG(LogTemp,Display,TEXT("LAKE tether restored offset=%.1f range=%.1f"),Offset,FVector::Dist2D(Start,Feet));
                break;
            }
        }
        Mount->Root->SetWorldLocationAndRotation(Start,FRotator(0,Heading,0));
    }
    auto* R=Mount->Root.Get();
    if(!R)return;
    R->SetVisibility(true,true);
    FVector Here=GetActorLocation();
    // A greeting can begin on the first frame off the animal. Block inputs
    // during dialogue, but never invalidate the mount or its landing motion.
    CallSteed(Day,Dt,!Busy&&StepDown<=0&&(bCallFromKit||PC->WasInputKeyJustPressed(EKeys::T))); bCallFromKit=false;
    const bool Near=FVector::DistSquared(Here,R->GetComponentLocation())<FMath::Square(242.)&&
        !GetWorld()->LineTraceTestByChannel(Here,R->GetComponentLocation()+FVector(0,0,88),ECC_Pawn,FCollisionQueryParams(NAME_None,false,this));
    const bool Test=FParse::Param(FCommandLine::Get(),TEXT("LakeRide"))&&FApp::CanEverRender();
    const bool WasRiding=bRiding;
    const bool Planted=!bIsCrouched&&GetCharacterMovement()->IsMovingOnGround();
    if((PC->WasInputKeyJustPressed(EKeys::R)||(Test&&!bRiding&&GetWorld()->TimeSeconds>1))&&
        !Busy&&StepDown<=0&&(bRiding||Near||Test)&&Planted)
    {
        if(bRiding)
        {
            for(float Side:{1.f,-1.f})
            {
                const FVector Other=Here+R->GetRightVector()*Side*99;
                FHitResult Hit;
                if(!GetWorld()->LineTraceSingleByChannel(Hit,Other,Other-FVector(0,0,128),ECC_Pawn,FCollisionQueryParams(NAME_None,false,this))||
                    Hit.ImpactNormal.Z<.75||Hit.ImpactPoint.Z<-20)continue;
                if(!LakeCall::Free(this,Here-FVector(0,0,88),Hit.ImpactPoint))continue;
                if(TeleportTo(Hit.ImpactPoint+FVector(0,0,90),GetActorRotation()))
                {
                    // The capsule has already cleared the steed. Ease only the
                    // rendered view across the actual successful landing delta.
                    StepOffset=Here-GetActorLocation()+StepOffset*FMath::SmoothStep(0.f,1.f,StepDown);
                    StepDown=1.f;
                    bRiding=false;
                    Day->SaveAfterLanding();
                    break;
                }
            }
            if(bRiding){Notice=TEXT("Find room to step down.");NoticeLeft=1.35f;}
        }
        else
        {
            // Approach the animal at its actual location and heading. Keep
            // the rendered traveller at the old footfall until he takes weight.
            const FVector Feet=R->GetComponentLocation();
            const FVector Centre=Feet+FVector(0,0,GetCapsuleComponent()->GetScaledCapsuleHalfHeight()+2.);
            if(LakeCall::Free(this,Here-FVector(0,0,88),Feet)&&TeleportTo(Centre,GetActorRotation()))
            {
                GetCharacterMovement()->StopMovementImmediately();
                bRiding=true;CallPath.Reset();
                StepOffset=Here-GetActorLocation();StepDown=1.f;
                // Don't reuse the pre-teleport capsule for the animal's first frame.
                Here=GetActorLocation();
                MountOffset=Feet-Here+FVector(0,0,88);
                const float StartYaw=BodyYaw;
                BodyYaw=float(R->GetComponentRotation().Yaw);
                MountYawDelta=FMath::FindDeltaAngleDegrees(BodyYaw,StartYaw);
                // Coming nose to nose, step around the neck before pushing up.
                // Try both flanks. In a tight alley never arc the body into a wall.
                MountFlank=FVector::ZeroVector;
                const FVector Along=R->GetForwardVector().GetSafeNormal2D();
                const FVector Across=R->GetRightVector().GetSafeNormal2D();
                const float Side=FVector::DotProduct(Across,StepOffset)<0?-1.f:1.f;
                if(FVector::DotProduct(StepOffset,Along)>55.)
                    for(float Sign:{Side,-Side})
                    {
                        const FVector Offset=Across*(Sign*76.)+Along*12.;
                        if(LakeCall::Free(this,Feet+StepOffset,Feet+Offset)&&LakeCall::Free(this,Feet+Offset,Feet))
                        {MountFlank=Offset;break;}
                    }
            }
            else {Notice=TEXT("Move alongside him.");NoticeLeft=1.4f;}
        }
        UE_LOG(LogTemp,Display,TEXT("LAKE mounted %d"),int(bRiding));
    }
    const float Travel=Dt/(bRiding?(MountFlank.IsNearlyZero()?.94f:1.24f):1.04f);
    StepDown=FMath::Max(0.f,StepDown-Travel);
    SaddleTime=FMath::Clamp(SaddleTime+(bRiding?Travel:-Travel),0.f,1.f);
    const bool Around=bRiding&&!MountFlank.IsNearlyZero();
    const float RawMix=FMath::Clamp((SaddleTime-(Around?.42f:0.f))/(1.f-(Around?.42f:0.f)),0.f,1.f);
    // Cubic ease reduces the middle-of-arc rush, especially stepping down.
    SaddleMix=RawMix*RawMix*(3.f-2.f*RawMix);
    if(bRiding)Mount->Pace=GetVelocity().Size2D();
    else if(!Calling())Mount->Pace=0;
    if(bRiding)
    {
        const FVector Forward=FRotator(0,BodyYaw,0).Vector();
        auto Height=[&](double Offset)
        {
            FHitResult Ground;
            const FVector P=Here+Forward*Offset;
            return GetWorld()->LineTraceSingleByChannel(Ground,P-FVector(0,0,38),P-FVector(0,0,145),
                ECC_Pawn,FCollisionQueryParams(NAME_None,false,this))&&Ground.ImpactNormal.Z>.78?Ground.ImpactPoint.Z:Here.Z-88;
        };
        const float Grade=FMath::Clamp(float(FMath::RadiansToDegrees(FMath::Atan2(Height(44)-Height(-44),88.))),-18.f,18.f);
        R->SetWorldLocationAndRotation(Here-FVector(0,0,88)+MountOffset*(1.f-SaddleMix),
            FRotator(FMath::FInterpTo(float(R->GetComponentRotation().Pitch),Grade,Dt,8.f),BodyYaw,0));
    }
    if(FVector::DistSquared(Here,R->GetComponentLocation())<FMath::Square(6000.))
    {
        const double Before=(Mount->Stride+Mount->Rhythm)/(2*PI);
        BackRise=Mount->Gait(Dt,GetWorld()->GetTimeSeconds(),.80f);
        if((Calling()||bRiding)&&FApp::CanEverRender()&&LakeCraft::Quality()&&LakeLife::Street.Owner.IsValid()
           &&LakeLife::Street.Owner->GetWorld()==GetWorld()&&Mount->Pace>12)
        {
            // Match hoof strikes to the same phase used by FLakeHorse::Gait.
            // Only mark soft ground. Hooves and sandals share the print pool.
            const double Cycle=(Mount->Stride+Mount->Rhythm)/(2*PI);
            const float Trot=FMath::SmoothStep(175.f,310.f,Mount->Pace/.8f);
            const float When[]={.25f*(1-Trot),.5f+.25f*(1-Trot),.5f,0.f};
            for(int32 Foot=0;Foot<4;++Foot)
            {
                if(FMath::FloorToInt(Cycle+When[Foot])==FMath::FloorToInt(Before+When[Foot]))continue;
                const int32 Side=(Foot&1)?1:-1;
                const FVector Forward=R->GetForwardVector().GetSafeNormal2D();
                const FVector Sole=R->GetComponentLocation()+Forward*(Foot<2?54.:-22.)+R->GetRightVector()*(Side*13.);
                FHitResult Hit;
                if(!GetWorld()->LineTraceSingleByChannel(Hit,Sole+FVector(0,0,48),Sole-FVector(0,0,68),ECC_WorldStatic,
                   FCollisionQueryParams(SCENE_QUERY_STAT(LakeHoof),false,this))||Hit.ImpactNormal.Z<.81||!Cast<ALandscapeProxy>(Hit.GetActor()))continue;
                const float Wet=LakeCraft::Wetness();
                LakeLife::Mark(Hit.ImpactPoint,Forward,Hit.ImpactNormal,true,Side,Wet);
                if(Wet<.58f&&LakeCraft::Climate.Rain<.35f&&Foot>=2)
                {
                    auto& Tracks=LakeLife::Street;
                    auto& Dust=Tracks.Puffs[Tracks.Puff++%UE_ARRAY_COUNT(Tracks.Puffs)];
                    Dust.Foot=Hit.ImpactPoint;Dust.Age=0;Dust.Opacity=(.11f+Trot*.31f)*(1.f-Wet*1.5f);
                }
            }
        }
    }
    if(Busy||StepDown>0||!Planted||(!Near&&!bRiding))
    {
        if(Notice==TEXT("R   Ride")||Notice==TEXT("R   Dismount")||WasRiding!=bRiding)NoticeLeft=0;
    }
    else if(NoticeLeft<=0||Notice==TEXT("R   Ride")||Notice==TEXT("R   Dismount"))
    {
        Notice=bRiding?TEXT("R   Dismount"):TEXT("R   Ride");NoticeLeft=.42f;
    }
}
bool ALakeWalker::Pour(UStaticMeshComponent* Jar,float Progress,float Dt,float Side)
{
    if(!IsValid(Jar)||Progress<=0||Progress>=1||bRiding||bSwims)
    {
        if(Vessel.IsValid())Vessel->SetWorldTransform(Below);
        Vessel.Reset();Grasp=JarLift=0;
        return true;
    }
    if(Vessel.Get()!=Jar)
    {
        Below=Jar->GetComponentTransform();
        Vessel=Jar;
    }
    // Step into reach before the timed lift. Use character movement so a
    // blocked approach cannot pull the vessel through intervening scenery.
    const FVector Delta=Below.GetLocation()-GetActorLocation();
    if(Delta.Size2D()>61.)
    {
        if(Grasp>0){Jar->SetWorldTransform(Below);Grasp=JarLift=0;}
        AddMovementInput(Delta.GetSafeNormal2D(),.31f);
        return false;
    }
    BodyYaw=FMath::FixedTurn(BodyYaw,Delta.Rotation().Yaw,Dt*285.f);
    if(FMath::Abs(FMath::FindDeltaAngleDegrees(BodyYaw,float(Delta.Rotation().Yaw)))>15.f)return false;
    Grasp=FMath::SmoothStep(0.f,.19f,Progress)*(1-FMath::SmoothStep(.89f,1.f,Progress));
    JarLift=FMath::SmoothStep(.19f,.43f,Progress)*(1-FMath::SmoothStep(.72f,.89f,Progress));
    const float Tip=FMath::SmoothStep(.42f,.58f,Progress)*(1-FMath::SmoothStep(.66f,.76f,Progress));
    const FVector Centre=Below.TransformPosition(FVector(0,0,45));
    const FQuat Tilt=FRotator(-106*Tip,BodyYaw+Side*16*Tip,0).Quaternion();
    const FQuat Rot=FQuat::Slerp(Below.GetRotation(),Tilt,double(JarLift));
    const FVector Shift=FVector(0,0,58*JarLift)+Delta.GetSafeNormal2D()*(7*Tip);
    Jar->SetWorldLocationAndRotation(Centre+Shift-Rot.RotateVector(FVector(0,0,45)*Below.GetScale3D()),Rot);
    return true;
}
bool ALakeWalker::Sheltered() const
{
    if(!bIsCrouched)return false;
    const FVector P=GetActorLocation();
    FCollisionQueryParams Params(SCENE_QUERY_STAT(WitnessWall),false,this);
    for(int32 I=0;I<8;++I)
        if(GetWorld()->LineTraceTestByChannel(P,P+FRotator(0,I*45,0).Vector()*80,ECC_Visibility,Params))return true;
    return false;
}
float ALakeWalker::StepLength(float Speed) const
{
    // Distance per contact, in cm. Shared by the pose, the sound and the prints.
    const float Walk=FMath::Lerp(50.f,87.f,FMath::SmoothStep(15.f,176.f,Speed));
    const float Run=FMath::Lerp(112.f,154.f,FMath::SmoothStep(245.f,530.f,Speed));
    return FMath::Lerp(FMath::Lerp(Walk,Run,FMath::SmoothStep(176.f,370.f,Speed)),51.f,LowPose);
}
void ALakeWalker::GroundPose(float Dt,const FVector& V,FLakeContact& Target)
{
    const float Speed=V.Size2D();
    const float Step=FMath::Min(.1f,Dt);
    const auto Damp=[Step](float A,float B,float Rate){return FMath::Lerp(A,B,1.f-FMath::Exp(-Step*Rate));};
    const bool Ground=GetCharacterMovement()->IsMovingOnGround();
    const float Effort=FMath::Clamp((Speed-LastPace)/FMath::Max(1.f,Dt*680.f),-1.f,1.f);
    const float Forward=FMath::SmoothStep(2.f,72.f,Speed);
    Push=Damp(Push,Ground?Effort:0.f,9.f);
    HeelSet=Damp(HeelSet,FMath::Max(0.f,-Effort)*Forward,10.f);
    LastPace=Speed;
    const float Weight=FMath::Min(1.f,Speed/117.f);
    WalkWeight=FMath::FInterpConstantTo(WalkWeight,Weight,Step,Weight>WalkWeight?3.7f:3.95f);
    RunWeight=Damp(RunWeight,Traveller->bLaden?0.f:FMath::SmoothStep(188.f,386.f,Speed),12.f);
    // Keep the same stance foot through a speed change. The two source recordings
    // both contain four complete left-right cycles in different durations.
    if(WalkWeight>0.f)
    {
        if(bStrideStart){FootCycle=.097f;bStrideStart=false;}
        FootCycle=FMath::Fmod(FootCycle+Step*Speed/(2.f*StepLength(Speed)),4.f);
    }
    else if(Speed<1.f)bStrideStart=true;
    FLakeStridePose& Out=Target.Stride;
    Out.Grounded=true;Out.Cycle=FootCycle;
    Out.Move=FMath::SmoothStep(0.f,1.f,WalkWeight);
    Out.Run=FMath::SmoothStep(0.f,1.f,RunWeight);
    Out.Low=LowPose;Out.Drive=Push;Out.Bank=SideLean;Out.Settle=HeelSet;
}
void ALakeWalker::GuideHands(const FVector& LeftPad,const FVector& RightPad,float Weight)
{
    HeldPad[0]=LeftPad;HeldPad[1]=RightPad;
    HeldWeight=FMath::Clamp(Weight,0.f,1.f);HoldAge=0;
}
void ALakeWalker::SettleSceneHeading()
{
    BodyYaw=GetControlRotation().Yaw;
    TurnPace=SideLean=HeldWeight=LoadBend=0.f;
    HoldAge=LoadAge=10.f;
    BoomLag=FVector::ZeroVector;Resting.Leave();
}
void ALakeWalker::BearLoad(float Facing,float Knees)
{
    LoadAngle=Facing;LoadBend=Knees;LoadAge=0;
}
void ALakeWalker::Follow(float Dt)
{
    LoadAge=FMath::Min(10.f,LoadAge+Dt);
    HoldAge=FMath::Min(10.f,HoldAge+Dt);
    if(!bShoulder||bSeated||bSwims||Standing||!GetActorEnableCollision())
    {
        Resting.Leave();WalkWeight=RunWeight=LastPace=TurnPace=0;bStrideStart=true;
        if(Traveller)Traveller->Hide(true);
        return;
    }
    if(!bMade)
    {
        bMade=true; BodyYaw=GetControlRotation().Yaw;
        Traveller=MakeShared<FLakePerson>();
        Traveller->bPlayer=true;
        if(!Traveller->Make(GetWorld(),TEXT("Clerk"),TEXT("Eliab"),false,
            {TEXT("Kneel"),TEXT("Run"),TEXT("Carry"),TEXT("Hold"),TEXT("Ride")}))
        {
            if(Traveller->Actor.IsValid())Traveller->Actor->Destroy();
            Traveller.Reset();return;
        }
        Traveller->Actor->Tags.AddUnique(TEXT("LakePlayer"));
        // The visual mesh belongs to a separate actor. Never evaluate the
        // previous frame's contact targets before this walker has moved.
        if(Traveller->Body.IsValid())Traveller->Body->AddTickPrerequisiteActor(this);
        UE_LOG(LogTemp,Display,TEXT("LAKE shoulder traveller ready"));
    }
    if(!Traveller||!Traveller->Body.IsValid())return;
    bool Switched=false;
    auto Contact=[this,&Switched](bool Seat,bool AtRest=false)->FLakeContact*
    {
        const FName Key=Seat?TEXT("Ride"):TEXT("Idle");
        const auto* Clip=Traveller->Moves.Find(Key);
        if(!Clip)return nullptr;
        auto* Body=Traveller->Body.Get();
        if(!Cast<ULakeContact>(Body->GetAnimInstance()))
        {
            Body->SetAnimInstanceClass(ULakeContact::StaticClass());
            Switched=true;
        }
        auto* Instance=Cast<ULakeContact>(Body->GetAnimInstance());
        if(!Instance)return nullptr;
        const auto PriorRest=Instance->Target.Rest;
        Instance->Target=FLakeContact();
        if(AtRest)Instance->Target.Rest=PriorRest;
#if !UE_BUILD_SHIPPING
        static const bool Audit=FParse::Param(FCommandLine::Get(),TEXT("LakeContactAudit"));
        Instance->Target.bAudit=Audit;
#endif
        Traveller->Doing=Seat?TEXT("Ride"):AtRest?TEXT("Rest"):TEXT("Pour");
        Instance->Clip=Clip->Get();
        const auto* Upright=Seat&&SaddleMix<1.f?Traveller->Moves.Find(TEXT("Idle")):nullptr;
        Instance->Upright=Upright?Upright->Get():nullptr;
        Instance->Target.SeatBlend=SaddleMix;
        Instance->Target.bSeat=Seat;
        Instance->Target.bRest=AtRest;
        return &Instance->Target;
    };
    // Class changes after the skeletal tick would otherwise render one
    // bind pose. Evaluate only after the new target has been populated.
    const auto RefreshContact=[&]()
    {
        if(!Switched)return;
        Traveller->Body->TickAnimation(0.f,false);
        Traveller->Body->RefreshBoneTransforms();
    };
    if((bRiding||SaddleMix>0)&&Mount&&Mount->Root.IsValid())
    {
        WalkWeight=RunWeight=LastPace=TurnPace=0;bStrideStart=true;
        Resting.Leave();
        Traveller->bLaden=false;
        const FTransform& Base=Mount->Root->GetComponentTransform();
        const float Phase=Mount->Stride+Mount->Rhythm;
        SeatWeight=FMath::FInterpTo(SeatWeight,Mount->Activity,Dt,8.f);
        const float Roll=SeatWeight*FMath::Sin(Phase);
        const FVector Ground=GetActorLocation()-FVector(0,0,GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
        const FVector SeatPos=Base.TransformPositionNoScale(FVector(-4,-1.6f*Roll,18+BackRise));
        // Lift the hips before crossing the saddle, then settle into the gait.
        const bool Around=bRiding&&!MountFlank.IsNearlyZero();
        const float Step=FMath::SmoothStep(0.f,.46f,SaddleTime);
        const FVector From=Ground+(bRiding?(Around?StepOffset+(MountFlank-StepOffset)*Step:StepOffset):FVector::ZeroVector);
        const float Turn=Around?FMath::SmoothStep(.05f,.57f,SaddleTime):FMath::SmoothStep(.02f,.84f,SaddleTime);
        const float RiderYaw=BodyYaw+(bRiding?MountYawDelta*(1.f-Turn):0.f);
        // Rise alongside the animal and only then cross its back. On the way
        // down let the outside foot take weight before stepping clear.
        // Keep the pelvis over the back until the swinging leg is high
        // enough. The whole arc runs in reverse on dismount. Passing the
        // nose is a separate, grounded step before the lift begins.
        const float Arc=FMath::SmoothStep(.21f,.59f,SaddleMix)*(1.f-FMath::SmoothStep(.73f,.985f,SaddleMix));
        const float Across=FMath::SmoothStep(.07f,.80f,SaddleMix);
        const float Side=FVector::DotProduct(From-SeatPos,Base.GetRotation().GetRightVector())<0.?-1.f:1.f;
        const float Footwork=Around?FMath::Sin(PI*Step):0.f;
        const float Dip=4.f*Footwork*Footwork+3.1f*FMath::SmoothStep(.01f,.12f,SaddleMix)*(1.f-FMath::SmoothStep(.12f,.32f,SaddleMix));
        FVector Root=FMath::Lerp(From,SeatPos,double(Across));
        Root.Z=FMath::Lerp(From.Z,SeatPos.Z,double(FMath::SmoothStep(.07f,.54f,SaddleMix)))+18.f*Arc-Dip;
        Traveller->Stand(Root,RiderYaw);
        if(auto* T=Contact(true))
        {
            T->Phase=Phase;T->Travel=SeatWeight;T->Slope=FMath::DegreesToRadians(float(Base.Rotator().Pitch));
            T->Flank=Side;
            T->Approach=Around?Step:1.f;
            static const bool MeasureSeat=FParse::Param(FCommandLine::Get(),TEXT("LakeMotionTest"));
            T->bMeasureSeat=MeasureSeat;
            const FTransform Space=Traveller->Body->GetComponentTransform();
            // The animated head can turn away from the shoulder. At the
            // withers the flesh lies over both meshes. Follow the higher
            // surface to avoid pushing through the stationary shoulder.
            const FTransform Neck=Mount->Neck.IsValid()?Mount->Neck->GetComponentTransform():
                FTransform(Base.GetRotation(),Base.TransformPositionNoScale(FVector(41.6,0.,94.4)));
            const float Rate=FMath::FindDeltaAngleDegrees(float(Base.Rotator().Yaw),BodyYaw)/FMath::Max(.01f,Dt);
            const float Bank=FMath::Clamp(Rate/145.f,-1.f,1.f)*FMath::SmoothStep(.67f,1.f,SaddleMix);
            T->Turn+=(Bank-T->Turn)*(1.f-FMath::Exp(-Dt*7.f));
            for(int32 I=0;I<2;++I)
            {
                const double Sign=I?1.:-1.;
                const FVector Site=I?FVector(-1.,6.7,12.1):FVector(-3.,-6.6,11.4);
                const FVector Outward=FVector(-.26,Sign*.83,.46).GetSafeNormal();
                const FVector Normal=Neck.TransformVectorNoScale(Outward);
                const FVector Coat=Neck.TransformPositionNoScale(Site);
                const FVector Shoulder=Base.TransformPositionNoScale(Site+FVector(41.6,0.,94.4));
                const double Backing=FMath::Max(0.,FVector::DotProduct(Shoulder-Coat,Normal)-.48);
                T->Palm[I]=Space.InverseTransformPosition(Coat+Normal*(Backing+.32));
                T->PadNormal[I]=Space.InverseTransformVectorNoScale(-Normal);
                T->FingerWay[I]=Space.InverseTransformVectorNoScale(
                    Neck.TransformVectorNoScale(FVector(1.,Sign*.46,-.27))).GetSafeNormal();
            }
            RefreshContact();
        }
        else Traveller->Act(TEXT("Ride"));
        return;
    }
    // An idle palm may be touching a sleeve when the action starts. Carry
    // that exact pose into the approach instead of resetting to a bare idle.
    const auto Relax=[](FLakeRestPose& Rest,float Amount)
    {
        Rest.Shift*=Amount;Rest.Chest*=Amount;Rest.Gaze*=Amount;Rest.Pitch*=Amount;
        Rest.Lean*=Amount;Rest.Roll*=Amount;Rest.Lift*=Amount;Rest.Reach*=Amount;
        Rest.Rate=FMath::Lerp(1.f,Rest.Rate,Amount);
    };
    if(Vessel.IsValid()&&Grasp>0)
    {
        WalkWeight=RunWeight=LastPace=TurnPace=0;bStrideStart=true;
        Resting.Leave();
        Traveller->bLaden=false;
        Traveller->Stand(GetActorLocation()-FVector(0,0,GetCapsuleComponent()->GetScaledCapsuleHalfHeight()),BodyYaw);
        if(auto* T=Contact(false))
        {
            T->Grip=Grasp;T->Lift=JarLift;
            const FVector Centre=Vessel->GetComponentTransform().TransformPosition(FVector(0,0,45));
            const FVector P=Traveller->Body->GetComponentTransform().InverseTransformPosition(Centre);
            for(int32 Side=0;Side<2;++Side)
            {
                const double Out=Side?-1.:1.;
                T->Palm[Side]=P+FVector(Out*19,0,0);
                T->PadNormal[Side]=FVector(-Out,0.,0.);
                T->FingerWay[Side]=FVector(0.,1.,.20*JarLift-.11).GetSafeNormal();
                T->HandWeight[Side]=Grasp;
            }
            RefreshContact();
        }
        return;
    }
    const FVector V=GetVelocity();
    const float Speed=V.Size2D();
    // Follow the action clock, independent of subtitle duration. A short
    // transfer onto the front foot precedes finger contact and recovers last.
    const float Guided=HeldWeight*(1.f-FMath::SmoothStep(.08f,.27f,HoldAge));
    if(LowPose<.35f&&Guided<.01f&&Burden>=.89f)
    for(TActorIterator<ATownDay> It(GetWorld());It;++It)
    {
        if(It->ShowerTime>=0||!It->Story||It->Story->MarketShower!=ULakeStory::EShower::Helped)continue;
        const bool Caught=It->Story->bCaughtFish;
        const auto* Goods=Caught?It->ShFishA.Get():It->ShBasket.Get();
        if(!Goods)break;
        // The town moves the goods after physics, later in this frame.
        // Sample that same action time and route now, before skinning.
        const float T=LakeRescue::RecoverySeconds+FMath::Min(0.f,It->ShowerTime+FMath::Min(Dt,.1f));
        const auto& Board=It->FishStall;
        const float Return=LakeRescue::ReturnAt(T);
        const FTransform Local=Caught?
            LakeSpill::Fish(FMath::Lerp(LakeSpill::Slide(It->ShowerWarm),.28f,Return)):
            LakeSpill::Basket(FMath::Lerp(LakeSpill::Drift(It->ShowerWarm),.25f,Return));
        const FVector Edge=Board.TransformPosition(Local.GetLocation()+(Caught?FVector(0,2,5.2):FVector(0,15,22.6)));
        const FVector Delta=Edge-GetActorLocation();
        const float Range=Delta.Size2D();
        const float Weight=(1.f-FMath::SmoothStep(12.f,155.f,Speed))*(1.f-FMath::SmoothStep(128.f,157.f,Range));
        // The timed approach already eases in. A second ramp delayed the
        // hands, then accelerated them just before the rim was reached.
        MarketGrip=T<=Dt+.005f?Weight:FMath::FInterpConstantTo(MarketGrip,Weight,Dt,5.f);
        const float Mix=MarketGrip*FMath::SmoothStep(.005f,.54f,T)*(1.f-FMath::SmoothStep(1.19f,1.98f,T));
        if(Mix<.0001f)break;
        const float YawGap=FMath::FindDeltaAngleDegrees(BodyYaw,float(Delta.Rotation().Yaw));
        BodyYaw+=FMath::Clamp(YawGap,-65.f,65.f)*(1.f-FMath::Exp(-9.f*Dt))*Mix;
        Resting.Leave();
        Traveller->bLaden=false;
        Traveller->Stand(GetActorLocation()-FVector(0,0,GetCapsuleComponent()->GetScaledCapsuleHalfHeight()),BodyYaw);
        if(auto* Target=Contact(false,true))
        {
            const auto Space=Traveller->Body->GetComponentTransform();
            const auto Centre=Space.InverseTransformPosition(Edge);
            Target->bCounter=true;
            Target->CounterItem=(Local*Board).GetRelativeTransform(Space);
            Target->bLooseFish=Caught;
            Target->Stride.Grounded=true;
            // Contact preserves the previous rest, so only apply the change
            // since last frame. Reapplying the full fade varied with frame rate.
            const float Previous=1.f-FMath::SmoothStep(.03f,.42f,T-Dt);
            Relax(Target->Rest,FMath::Clamp((1.f-FMath::SmoothStep(.03f,.42f,T))/FMath::Max(1.e-4f,Previous),0.f,1.f));
            Target->Grip=Mix;
            Target->Lift=FMath::Clamp(1.f-(117.f-float(Centre.Z))/85.f,.06f,.88f);
            Target->StepIn=MarketGrip*FMath::SmoothStep(.01f,.365f,T)*(1.f-FMath::SmoothStep(1.38f,1.95f,T));
            for(int32 Side=0;Side<2;++Side)
            {
                // Use the outside near rim. Fingers follow the curvature
                // and palms face inward, with the thumb clear of the load.
                const double Out=Side?-1.:1.;
                const FVector Across=Board.GetUnitAxis(EAxis::X);
                const double Sign=(Space.GetUnitAxis(EAxis::X)|Across)>0.?Out:-Out;
                Target->Palm[Side]=Space.InverseTransformPosition(Edge+Across*(Sign*(Caught?8.:10.5))-Board.GetUnitAxis(EAxis::Z)*(Caught?.6*Sign:0.));
                Target->FingerWay[Side]=FVector(-Out*(Caught?.12:.26),1.,Caught?-.26:-.13).GetSafeNormal();
                Target->PadNormal[Side]=FVector(-Out*(Caught?.02:0.),Caught?.06:.10,-.98).GetSafeNormal();
                // Give the trailing hand, which starts behind the hip,
                // the full approach and recovery. Both meet before the lift.
                Target->HandWeight[Side]=MarketGrip*FMath::SmoothStep(Side?0.f:.055f,Side?.58f:.54f,T)*
                    (1.f-FMath::SmoothStep(Side?1.04f:1.10f,Side?1.94f:1.81f,T));
            }
            if(FParse::Param(FCommandLine::Get(),TEXT("LakeMotionTest")))
                UE_LOG(LogTemp,Display,TEXT("SHOWER reach time=%.2f grip=%.2f range=%.1f target=%s"),T,Mix,Range,*Centre.ToString());
            RefreshContact();
        }
        return;
    }
    MarketGrip=0.f;
    // A free look after a strafe is not another request to turn in place.
    const bool TeamLift=LoadAge<.15f;
    const float Turn=TeamLift?LoadAngle:Speed>8?V.Rotation().Yaw:BodyYaw;
    const float Left=FMath::FindDeltaAngleDegrees(BodyYaw,Turn);
    const float Want=(Speed>8||TeamLift)?FMath::Clamp(Left*10.f,-360.f,360.f)*(1.f-.27f*LowPose):0.f;
    TurnPace=FMath::FInterpConstantTo(TurnPace,Want,Dt,1760.f);
    if(TurnPace*Left>0.f)
        BodyYaw=FMath::FixedTurn(BodyYaw,Turn,Dt*FMath::Abs(TurnPace));
    SideLean=FMath::Lerp(SideLean,TurnPace/360.f*FMath::SmoothStep(18.f,150.f,Speed),1.f-FMath::Exp(-8.f*Dt));
    Traveller->bLaden=!TeamLift&&Burden<.89f&&Guided<=.0001f;
    FLakeContact* Idle=Contact(false,true);
    if(!Idle)return;
    auto* Instance=CastChecked<ULakeContact>(Traveller->Body->GetAnimInstance());
    const auto FindMove=[&](FName Key)->UAnimSequence*
    {
        const auto* Sequence=Traveller->Moves.Find(Key);
        return Sequence?Sequence->Get():nullptr;
    };
    Instance->Walking=FindMove(Traveller->bLaden?TEXT("Carry"):TEXT("Walk"));
    Instance->Running=FindMove(TEXT("Run"));
    if(Traveller->bLaden)if(auto* Hold=FindMove(TEXT("Hold")))Instance->Clip=Hold;
    GroundPose(Dt,V,*Idle);
    if(TeamLift)Idle->Stride.Low=FMath::Max(Idle->Stride.Low,LoadBend);
    if(Speed<2.f&&WalkWeight<.01f&&LowPose<.01f&&!Traveller->bLaden&&Guided<=.0001f&&GetCharacterMovement()->IsMovingOnGround())
    {
        // Repeatable in development captures. A new live game gets its own
        // sequence rather than the same first action every time it starts.
        const int32 Seed=Resting.Count||Resting.Active?0:
            (FParse::Param(FCommandLine::Get(),TEXT("LakeMotionTest"))?11738:int32(FPlatformTime::Cycles()));
        const bool NewBeat=Resting.Advance(Dt,FMath::FindDeltaAngleDegrees(BodyYaw,GetControlRotation().Yaw),Seed);
        Idle->Rest=Resting.Pose;
        if(Calling()&&Mount&&Mount->Root.IsValid())
        {
            const float Fade=FMath::SmoothStep(0.f,.45f,float(GetWorld()->GetTimeSeconds()-LastCall));
            const FVector Toward=Mount->Root->GetComponentLocation()-GetActorLocation();
            const float TurnTo=FMath::FindDeltaAngleDegrees(BodyYaw,float(Toward.Rotation().Yaw));
            Idle->Rest.Gaze=FMath::Lerp(Idle->Rest.Gaze,FMath::Clamp(FMath::DegreesToRadians(TurnTo),-.8f,.8f),Fade);
            Idle->Rest.Reach*=1-Fade;
        }
#if !UE_BUILD_SHIPPING
        if(NewBeat&&FParse::Param(FCommandLine::Get(),TEXT("LakeMotionTest")))
            UE_LOG(LogTemp,Display,TEXT("LAKE rest %.3f beat=%d side=%d seconds=%.2f shift=%.2f rate=%.2f"),
                GetWorld()->GetTimeSeconds(),Resting.Last,Resting.Pose.Side,Resting.Duration,Resting.Pose.Shift,Resting.Pose.Rate);
#else
        (void)NewBeat;
#endif
    }
    else
    {
        Resting.Leave();
        if(WalkWeight>=.995f||LowPose>.1f||Traveller->bLaden)Idle->Rest=FLakeRestPose();
        Traveller->Doing=LowPose>.1f?TEXT("Crouch"):Traveller->bLaden?TEXT("Carry"):
            RunWeight>.5f?TEXT("Run"):TEXT("Walk");
    }
    Traveller->Stand(GetActorLocation()-FVector(0,0,GetCapsuleComponent()->GetScaledCapsuleHalfHeight()),BodyYaw);
    if(Guided>.0001f)
    {
        const auto Space=Traveller->Body->GetComponentTransform();
        Idle->bGuided=true;
        Relax(Idle->Rest,1.f-Guided);
        Idle->Grip=Guided;
        for(int32 Side=0;Side<2;++Side)
        {
            const double Out=Side?-1.:1.;
            Idle->Palm[Side]=Space.InverseTransformPosition(HeldPad[Side]);
            Idle->HandWeight[Side]=Guided;
            Idle->PadNormal[Side]=TeamLift?FVector(-Out,0.,.30).GetSafeNormal():FVector(-Out*.85,0.,1.).GetSafeNormal();
            Idle->FingerWay[Side]=TeamLift?FVector(-Out*.14,1.,-.18-1.65*LoadBend).GetSafeNormal():FVector(-Out*.31,1.,.1).GetSafeNormal();
        }
    }
    RefreshContact();
}
void ALakeWalker::CalcCamera(float Dt,FMinimalViewInfo& View)
{
    Eye->GetCameraView(Dt,View);
    // The capsule changes height immediately. Ease the camera independently of
    // collision and keep the normal line-of-sight origin for interaction tests.
    if(!bSwims&&!bSeated&&!bRiding&&(LowPose>0.f||bIsCrouched))
    {
        FVector Camera=GetActorLocation();
        Camera.Z+=160.-62.*LowPose-GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
        FHitResult Roof;
        FCollisionQueryParams Safe(SCENE_QUERY_STAT(LakeLowCamera),false,this);
        if(Traveller&&Traveller->Actor.IsValid())Safe.AddIgnoredActor(Traveller->Actor.Get());
        if(Camera.Z<=View.Location.Z||!GetWorld()->SweepSingleByChannel(Roof,View.Location,Camera,FQuat::Identity,
            ECC_Camera,FCollisionShape::MakeSphere(8),Safe))View.Location=Camera;
        else View.Location=Roof.Location;
    }
    if(bNatural)
    {
        auto& PP=View.PostProcessSettings;
        View.PostProcessBlendWeight=1;
        PP.bOverride_ColorSaturation=true; PP.ColorSaturation=FVector4(1,1,1,.93);
        PP.bOverride_AmbientOcclusionIntensity=true; PP.AmbientOcclusionIntensity=.82f;
        PP.bOverride_AmbientOcclusionRadius=true; PP.AmbientOcclusionRadius=64;
        PP.bOverride_BloomIntensity=true;PP.BloomIntensity=.23f;
        PP.bOverride_MotionBlurAmount=true;PP.MotionBlurAmount=.13f;
        PP.bOverride_VignetteIntensity=true;PP.VignetteIntensity=.22f;
        PP.bOverride_FilmShoulder=true;PP.FilmShoulder=.31f;
        if(LakeCraft::Quality())
        {
            PP.FilmShoulder=.24f;PP.VignetteIntensity=.165f;PP.BloomIntensity=.14f;
            PP.bOverride_LumenReflectionQuality=true;
            PP.LumenReflectionQuality=LakeCraft::Climate.Hardware?2.f:1.35f;
            PP.bOverride_LumenFinalGatherQuality=true;
            PP.LumenFinalGatherQuality=LakeCraft::Climate.Hardware?1.65f:1.23f;
            PP.bOverride_ColorGainHighlights=true;PP.ColorGainHighlights=FVector4(.996,.986,.96,.94);
            PP.bOverride_ColorContrast=true;PP.ColorContrast=FVector4(1,1,1,1.035);
            PP.ColorSaturation=FVector4(1.02,1.015,.965,1.01-.14*LakeCraft::Rain(GetWorld()));
        }
    }
    if(!Traveller)return;
    // Constrained views (rowing, swimming, bed and dialogue close-ups) use eye level.
    const bool Behind=bShoulder&&!bSeated&&!bSwims&&!Standing&&GetActorEnableCollision();
    // Let the shoulder absorb footfalls. Keep rotation and aiming responsive
    // and sweep the lagged arm as a whole so it cannot drift through a wall.
    const float Speed=GetVelocity().Size2D();
    const bool Striding=Behind&&GetCharacterMovement()->IsMovingOnGround();
    const float Step=FMath::Min(Dt,.1f);
    const float Weight=Striding?FMath::SmoothStep(25.f,235.f,Speed):0.f;
    const FVector TargetLag=Behind?-GetVelocity().GetClampedToMaxSize2D(500.)*.028:FVector::ZeroVector;
    BoomLag=Behind?FMath::VInterpTo(BoomLag,TargetLag,Step,7.f):FVector::ZeroVector;
    BoomLag.Z=0;
    if(Striding)GaitClock=FootCycle*2.f*PI;
    ShoulderLift=FMath::FInterpTo(ShoulderLift,bRiding?BackRise*.28f:Weight*1.36f*FMath::Sin(2*GaitClock),Step,10.f);
    const FVector Start=View.Location;
    // Leave space to read a foot plant. Ease the wider view away while mounting,
    // and keep the collision sweep from the actual eye to the desired lens.
    // Bring the lens inside the line of foot traffic near the stall.
    // Keep the player's own look direction, including when turning away.
    float Counter=0.f;
    if(Behind&&!bRiding)for(TActorIterator<ATownDay> Day(GetWorld());Day;++Day)
    {
        if(!Day->ShBasket.IsValid()&&!Day->ShAwning.IsValid())continue;
        const FVector To=Day->FishStall.GetLocation()-Start;
        const float Facing=To.GetSafeNormal2D()|View.Rotation.Vector().GetSafeNormal2D();
        Counter=FMath::SmoothStep(.28f,.90f,Facing)*(1.f-FMath::SmoothStep(165.f,341.f,float(To.Size2D())));
        break;
    }
    OcclusionIn=FMath::Lerp(OcclusionIn,Counter,1.f-FMath::Exp(-3.1f*Step));
    const FVector Arm=View.Rotation.RotateVector(FVector(-290,49,29)+FVector(112.,11.,15.)*OcclusionIn+FVector(-191,-5,-64)*SaddleMix+
        FVector(-70,0,-64+33*LowPose)*(1.f-SaddleMix));
    FHitResult Hit;
    FCollisionQueryParams Q(SCENE_QUERY_STAT(WitnessShoulder),false,this);
    if(Traveller->Actor.IsValid())Q.AddIgnoredActor(Traveller->Actor.Get());
    float Clear=Behind?1.f:0.f;
    // Sweep the entire interpolated boom, including vertical and landing offsets.
    const FVector Spring=Arm+BoomLag+FVector(0,0,ShoulderLift+39*SaddleMix)
        +StepOffset*FMath::SmoothStep(0.f,1.f,StepDown);
    if(Behind&&GetWorld()->SweepSingleByChannel(Hit,Start,Start+Spring,FQuat::Identity,ECC_Camera,FCollisionShape::MakeSphere(13),Q))
        Clear=FMath::Max(0.f,Hit.Time-.015f);
    Reach=Clear<Reach?Clear:FMath::FInterpTo(Reach,Clear,Dt,8.f);
    Traveller->Hide(Reach<.31f||!Behind);
    View.Location=Start+Spring*Reach;
    PaceLens=FMath::FInterpTo(PaceLens,Behind&&!bRiding?FMath::SmoothStep(230.f,520.f,Speed):0.f,Step,3.3f);
    View.FOV=FMath::Lerp(View.FOV,72.f+3.8f*PaceLens-2.6f*FocusMix*(1.f-Weight),Reach);
#if !UE_BUILD_SHIPPING
    static const bool CheckSide=FParse::Param(FCommandLine::Get(),TEXT("LakeCounterSide"));
    static const bool CheckClose=FParse::Param(FCommandLine::Get(),TEXT("LakeCounterClose"));
    if((CheckSide||CheckClose)&&FParse::Param(FCommandLine::Get(),TEXT("LakeMotionTest"))&&
        FParse::Param(FCommandLine::Get(),TEXT("unattended"))&&FString(FCommandLine::Get()).Contains(TEXT("-UserDir=")))
    {
        for(TActorIterator<ATownDay> It(GetWorld());It;++It)if(It->FishSeller!=INDEX_NONE)
        {
            const auto& Stall=It->FishStall;
            const bool Loose=CheckClose&&FParse::Param(FCommandLine::Get(),TEXT("LakeLateSpill"));
            View.Location=Stall.TransformPosition(Loose?FVector(167,88,107):CheckClose?FVector(170,80,82):FVector(334,28,97));
            View.Rotation=(Stall.TransformPosition(Loose?FVector(53,38,5):CheckClose?FVector(25,39,27):FVector(18,4,27))-View.Location).Rotation();
            View.FOV=CheckClose?46.f:61.f;
            break;
        }
    }
#endif
    FString PortraitWho;
    if(FParse::Value(FCommandLine::Get(),TEXT("LakePortraitCam="),PortraitWho)&&!PortraitWho.IsEmpty())
    {
        if(PortraitWho.Equals(TEXT("Player"),ESearchCase::IgnoreCase)&&Traveller&&Traveller->Body.IsValid())
        {
            Traveller->Hide(false);
            const USkeletalMeshComponent* B=Traveller->Body.Get();
            const FVector Head=B->DoesSocketExist(TEXT("head"))?B->GetSocketLocation(TEXT("head")):Traveller->Feet()+FVector(0,0,158.f);
            const FVector Fwd=B->GetComponentTransform().TransformVectorNoScale(FVector(0,1,0)).GetSafeNormal2D();
            View.Location=Head+Fwd*82.f+FVector(0,0,3.f);
            View.Rotation=(Head+FVector(0,0,2.f)-View.Location).Rotation();
            View.FOV=38.f;
        }
        else
        {
            for(TActorIterator<ATownsfolk> It(GetWorld());It;++It)
            {
                for(const FDweller& D:It->People)
                {
                    if(!D.Name.Equals(PortraitWho,ESearchCase::IgnoreCase))continue;
                    if(Traveller)Traveller->Hide(true);
                    const USkeletalMeshComponent* B=D.CounterBody.IsValid()?D.CounterBody.Get():nullptr;
                    const FVector Head=(B&&B->DoesSocketExist(TEXT("head")))?B->GetSocketLocation(TEXT("head")):D.Now.GetLocation()+FVector(0,0,(D.Doing==1?118.f:156.f)*D.Size);
                    const FRotator Rot=B?B->GetComponentRotation():D.Now.Rotator();
                    const FVector Fwd=Rot.RotateVector(FVector(0,1,0)).GetSafeNormal2D();
                    View.Location=Head+Fwd*88.f+FVector(0,0,3.f);
                    View.Rotation=(Head+FVector(0,0,2.f)-View.Location).Rotation();
                    View.FOV=38.f;
                    break;
                }
            }
        }
    }
}

// Use the authored trees, stones and reed beds as seed points. Draw only where
// the collision surface is below the anchor and the slope can support roots.
void ALakeWalker::DressShore()
{
    if(!TActorIterator<AExponentialHeightFog>(GetWorld()))
    {
        auto* Fog=GetWorld()->SpawnActor<AExponentialHeightFog>()->GetComponent();
        Fog->SetMobility(EComponentMobility::Movable);
        Fog->SetFogDensity(.0095f);Fog->SetFogHeightFalloff(.17f);
        Fog->SetStartDistance(1900);Fog->SetFogMaxOpacity(.40f);
        Fog->SetFogInscatteringColor(FLinearColor(.31f,.41f,.51f));
        Fog->SetDirectionalInscatteringColor(FLinearColor(.49f,.38f,.23f));
    }
    if(!TActorIterator<AVolumetricCloud>(GetWorld()))
    if(auto* Material=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/FirstCatch/Sky/Surfaces/M_Cumulus.M_Cumulus")))
    {
        auto* Cloud=GetWorld()->SpawnActor<AVolumetricCloud>()->FindComponentByClass<UVolumetricCloudComponent>();
        Cloud->SetMobility(EComponentMobility::Movable);
        Cloud->SetMaterial(UMaterialInstanceDynamic::Create(Material,Cloud));
        Cloud->SetLayerBottomAltitude(.66f);Cloud->SetLayerHeight(2.5f);
        Cloud->SetTracingStartMaxDistance(48);Cloud->SetTracingMaxDistance(16);
        Cloud->SetViewSampleCountScale(1.5f);Cloud->SetShadowViewSampleCountScale(.75f);
    }
    FRandomStream Seed(27733);
    TMap<FString,TArray<FTransform>> Beds;
    const FVector2D Centre=ALakeMission::Town(0,0);
    int32 Count=0;
    for(TActorIterator<ALakeTown> It(GetWorld());It;++It)
    {
        TInlineComponentArray<UInstancedStaticMeshComponent*> Parts(*It);
        for(auto* Part:Parts)
        {
            if(!Part->GetStaticMesh())continue;
            const FString Kind=Part->GetStaticMesh()->GetName();
            const bool Wet=Kind.StartsWith(TEXT("SM_Reeds"));
            const bool Stall=Kind==TEXT("SM_Stall");
            const bool Masonry=Kind.StartsWith(TEXT("SM_WallCourt"))||Kind.StartsWith(TEXT("SM_FieldWall"));
            if(Stall||Masonry)
            {
                for(int32 I=0;I<Part->GetInstanceCount();++I)
                {
                    FTransform Site;if(!Part->GetInstanceTransform(I,Site,true))continue;
                    if(FVector2D::DistSquared(Centre,FVector2D(Site.GetLocation()))>FMath::Square(18000.))continue;
                    if(!Stall&&Seed.FRand()>.32f)continue;
                    const float Side=Seed.FRand()>.5f?1.f:-1.f;
                    const FVector Edge=Site.TransformPosition(Stall?FVector(Side*158,26,0):FVector(34,Side*56,0));
                    for(int32 N=0;N<(Stall?10:4);++N)
                    {
                        const FVector Foot=N==0?Edge:Edge+FVector(Seed.FRandRange(-65,65),Seed.FRandRange(-55,55),0);
                        FHitResult Soil;
                        if(!GetWorld()->LineTraceSingleByChannel(Soil,Foot+FVector(0,0,71),Foot-FVector(0,0,110),ECC_Pawn)||
                            Soil.ImpactNormal.Z<.81||Soil.ImpactPoint.Z>Foot.Z+27)continue;
                        const float Size=N==0?.91f:Seed.FRandRange(.30f,.66f);
                        const TCHAR* Piece=N==0&&Stall?(I%3==0?TEXT("Sacks"):I%3==1?TEXT("JarDark"):TEXT("BasketEmpty")):
                            N==1?TEXT("Shrub"):N%3==0?TEXT("Gravel2"):N%2==0?TEXT("GrassDry1"):TEXT("GrassMixed0");
                        Beds.FindOrAdd(Piece).Emplace(FRotator(0,Seed.FRandRange(0,360),0),Soil.ImpactPoint-FVector(0,0,2),FVector(Size));
                        ++Count;
                    }
                }
            }
            const bool TallPlant=Kind.StartsWith(TEXT("SM_Olive"))||Kind.StartsWith(TEXT("SM_Fig"))||Kind.StartsWith(TEXT("SM_Palm"));
            if(!Wet&&!TallPlant&&!Kind.StartsWith(TEXT("SM_BigRock"))&&!Kind.StartsWith(TEXT("SM_FieldStone")))continue;
            for(int32 I=0;I<Part->GetInstanceCount()&&Count<1800;++I)
            {
                FTransform Anchor;if(!Part->GetInstanceTransform(I,Anchor,true))continue;
                const FVector A=Anchor.GetLocation();
                if(FVector2D::DistSquared(Centre,FVector2D(A))>FMath::Square(30000.))continue;
                const float Angle=Seed.FRandRange(0,360);
                const int32 Clump=Seed.RandRange(3,8);
                for(int32 J=0;J<Clump;++J)
                {
                    FVector P=A+FRotator(0,Angle+Seed.FRandRange(-75,75),0).Vector()*Seed.FRandRange(37,TallPlant?195:116);
                    FHitResult Hit;
                    if(!GetWorld()->LineTraceSingleByChannel(Hit,P+FVector(0,0,110),P-FVector(0,0,175),ECC_WorldStatic) ||
                        Hit.ImpactNormal.Z<.76||Hit.ImpactPoint.Z>A.Z+26||Hit.ImpactPoint.Z< -8)continue;
                    const bool Stone=J%4==0;
                    const TCHAR* Name=Stone?(J?TEXT("Gravel1"):TEXT("Gravel0")):
                        Wet?TEXT("GrassGreen0"):J==1?TEXT("Weeds"):TallPlant?TEXT("GrassMixed1"):TEXT("GrassDry0");
                    const float Scale=Seed.FRandRange(.36f,.82f);
                    Beds.FindOrAdd(Name).Emplace(FRotator(0,Seed.FRandRange(0,360),0),Hit.ImpactPoint-FVector(0,0,Stone?0:2),FVector(Scale,Scale,Scale*Seed.FRandRange(.72f,1.27f)));
                    ++Count;
                }
            }
        }
    }
    // The upper, landward lip of the fish market. Keep the trade fronts and
    // gangways clear. Bark and foliage must receive exactly the same transform.
    const auto Plant=[&](double X,double Y,const FString& Variety,float Yaw,float Size)
    {
        FHitResult Hit;
        if(!GetWorld()->LineTraceSingleByChannel(Hit,FVector(X,Y,1800),FVector(X,Y,0),ECC_Pawn)||
            Hit.ImpactPoint.Z>900||Hit.ImpactNormal.Z<.8f)return;
        const FTransform Tr(FRotator(0,Yaw,0),Hit.ImpactPoint-FVector(0,0,7),FVector(Size));
        for(const auto* Suffix:{TEXT("Bark"),TEXT("Leaf")})Beds.FindOrAdd(TEXT("Tree/")+Variety+Suffix).Add(Tr);
        for(int32 I=0;I<17;++I)
        {
            const FVector P=Tr.TransformPosition(FVector(Seed.FRandRange(-159,181),Seed.FRandRange(-114,96),0));
            FHitResult Soil;
            if(!GetWorld()->LineTraceSingleByChannel(Soil,P+FVector(0,0,112),P-FVector(0,0,120),ECC_Pawn))continue;
            Beds.FindOrAdd(I<3?TEXT("Shrub"):I%2?TEXT("GrassMixed1"):TEXT("GrassGreen1")).Emplace(
                FRotator(0,Seed.FRandRange(0,360),0),Soil.ImpactPoint-FVector(0,0,3),FVector(Seed.FRandRange(.51f,.89f)));
        }
    };
    Plant(102425,59788,TEXT("Quay"),119,.50f);
    Plant(103343,59393,TEXT("Netshade"),238,.96f);
    Plant(104450,58506,TEXT("Courtyard"),17,.90f);
    Plant(103034,59156,TEXT("Rosemary"),63,.87f);
    if(!Beds.Num())return;
    auto* Ground=GetWorld()->SpawnActor<ALakeTown>();
    for(auto& Bed:Beds)
    {
        const bool Tree=Bed.Key.StartsWith(TEXT("Tree/"));
        const FString Model=Tree?Bed.Key.Mid(5):Bed.Key;
        const FString Path=FString::Printf(TEXT("/Game/%s/SM_%s.SM_%s"),Tree?TEXT("FirstCatch/TreeGen/Meshes"):TEXT("LakeRegion/Capernaum"),*Model,*Model);
        if(auto* Foliage=LoadObject<UStaticMesh>(nullptr,*Path))
        {
            // The four TreeGen specimens have ordinary static mesh shaders in
            // the cooked library. Instancing them drops both bark and alpha.
            if(Tree)
            {
                const FString Mat=FString::Printf(TEXT("/Game/FirstCatch/TreeGen/Surfaces/M_%s.M_%s"),*Model,*Model);
                auto* Surface=LoadObject<UMaterialInterface>(nullptr,*Mat);
                for(const FTransform& At:Bed.Value)
                {
                    auto* Limb=NewObject<UStaticMeshComponent>(Ground);
                    Limb->SetStaticMesh(Foliage);
                    if(Surface)Limb->SetMaterial(0,Surface);
                    Limb->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                    Limb->SetCanEverAffectNavigation(false);
                    Limb->SetupAttachment(Ground->GetRootComponent());
                    Limb->SetWorldTransform(At);
                    Limb->SetCullDistance(22500);
                    Ground->AddInstanceComponent(Limb);
                    Limb->RegisterComponent();
                }
                continue;
            }
            const bool Bendable=Model.StartsWith(TEXT("Grass"))||Model==TEXT("Weeds");
            UInstancedStaticMeshComponent* Part=Bendable?NewObject<UInstancedStaticMeshComponent>(Ground)
                :NewObject<UHierarchicalInstancedStaticMeshComponent>(Ground);
            if(Bendable){Part->SetMobility(EComponentMobility::Movable);Part->ComponentTags.Add(TEXT("LakeSoftGrass"));}
            Part->SetStaticMesh(Foliage);Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Part->SetCanEverAffectNavigation(false);Part->SetCullDistances(4000,6000);
            Part->SetCastShadow(Model==TEXT("Sacks")||Model==TEXT("JarDark"));Part->SetupAttachment(Ground->GetRootComponent());
            Ground->AddInstanceComponent(Part);Part->RegisterComponent();Part->AddInstances(Bed.Value,false,true,false);
        }
    }
    if(Ground&&LakeCraft::Quality())
    {
        LakeMarketArt::Build(GetWorld(),Ground);
        LakeRoad::Build(GetWorld(),Ground);
        LakeHomeArt::Build(GetWorld(),Ground);
        LakeRoofline::Build(GetWorld(),Ground);
        LakeCraft::PlantBanks(GetWorld(),Ground);
        LakeLife::Build(GetWorld(),Ground);
    }
    UE_LOG(LogTemp,Display,TEXT("LAKE %d contacts around vegetation and rocks"),Count);
}
