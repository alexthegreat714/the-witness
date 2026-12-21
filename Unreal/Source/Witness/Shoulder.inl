// Player visuals are separate from the template pawn. Keep its input stack,
// collision, look direction, and view target for interactions and camera cuts.
    struct FPlayerRig
    {
        TWeakObjectPtr<ACharacter> Pawn;
        TWeakObjectPtr<AActor> Body;
        TWeakObjectPtr<USceneComponent> Torso,Arms[2],Hands[2],Thighs[2],Shins[2],Feet[2],Pack,CoatPanel;
        TWeakObjectPtr<UProceduralMeshComponent> Skirt;
        TWeakObjectPtr<UStaticMeshComponent> Forearms[2];
        TStrongObjectPtr<UStaticMesh> OpenHands[2],ReinHands[2];
        bool InSaddle=false;
        int Origin=0,Mode=0,Side=1;
        FVector Last=FVector::ZeroVector,Normal=FVector::ZeroVector,Wall=FVector::ZeroVector;
        FVector LastCamera=FVector::ZeroVector;
        double Yaw=0,Phase=0,Stride=0,Turn=0,Speed=0,Crouch=0,Brace=0,Clock=0;
        double Reach=320,Offset=47,Height=136,Fov=72,Length=0,Hint=0,Blocked=0,SpringZ=0;
        double Floor[2]={},Slope[2]={},StepSpan=128,SideStep=0,ProbeDelay=0;
        float OriginalSpeed=0,OriginalCrouchSpeed=0;
        bool Braced=false,NearWall=false,Fresh=true,Override=false;
    } Hero;
    bool AtCover()const{return Hero.Braced;}
    bool LowProfile()const{return Hero.Pawn.IsValid() && Hero.Pawn->IsCrouched();}
    FVector HeroFeet()const
    {
        if(auto* P=Hero.Pawn.Get())
            return P->GetActorLocation()-FVector(0,0,P->GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
        return Walk.Location-FVector(0,0,96);
    }
    FVector PlayerEar()const{return Riding?DonkeySeat()+FVector(0,0,78):HeroFeet()+FVector(0,0,156.-48.*Hero.Crouch);}
    FRotator WalkingDirection(APlayerController* PC)const
    {
        return Hero.Mode==2 || Hero.Fresh?PC->GetControlRotation():FRotator(0,Hero.Yaw,0);
    }
    bool CanWalkFree()const
    {
        return Campaign && Panel==EPanel::Outside && !Walk.Journal && !Walk.Weaving && Job<0 &&
               !Counter.Working && !Lake.Aboard && !FishPanel && SpokeTo<0 && !AtBed && Doze<=0 &&
               LifeMenu==ELife::None && !Fisher.Offshore() && !Baptism;
    }
    bool WallSample(FVector Base,FVector Dir,double Range,FHitResult& Hit)const
    {
        // Read the broad plane above the projecting foundation stones. On
        // lower walls solve for the same plane from three horizontal samples.
        const FVector Start=Base+FVector(0,0,149.);
        FCollisionQueryParams Q(SCENE_QUERY_STAT(WitnessWall),true,Hero.Pawn.Get());
        auto Scan=[&](FVector From,FHitResult& H){
            return Active->LineTraceSingleByChannel(H,From,From+Range*Dir,ECC_Visibility,Q)
                && !H.bStartPenetrating && H.Distance>18;
        };
        if(!Scan(Start,Hit) && !Scan(Start-FVector(0,0,54),Hit))return false;
        const FVector Right(-Dir.Y,Dir.X,0),Center=Hit.ImpactPoint-Dir*Hit.Distance;
        FHitResult A,B,Lower;
        const bool Left=Scan(Center-Right*52.,A) && FMath::Abs(A.Distance-Hit.Distance)<32.;
        const bool Other=Scan(Center+Right*52.,B) && FMath::Abs(B.Distance-Hit.Distance)<32.;
        if(!Left && !Other)return false;
        if(!Scan(Center-FVector(0,0,52.),Lower) || FMath::Abs(Lower.Distance-Hit.Distance)>29.)return false;
        const FVector Line=(Other?B.ImpactPoint:Hit.ImpactPoint)-(Left?A.ImpactPoint:Hit.ImpactPoint);
        FVector N=FVector::UpVector.Cross(Line).GetSafeNormal2D();
        if(N.Dot(Dir)>-.85)return false;
        // Noise from the individual stones must not steer feet into the wall.
        if(N.Dot(Dir)<-.98)N=-Dir;
        Hit.ImpactNormal=N;
        return true;
    }
    bool WallNear(FHitResult& Best)const
    {
        double Score=166.;
        const FVector Base=HeroFeet();
        for(int I=0;I<8;++I)
        {
            FHitResult H;
            const FVector D=FRotator(0,I*45.,0).Vector();
            if(!WallSample(Base,D,149.,H))continue;
            const double Cost=H.Distance+10.*(1.+H.ImpactNormal.Dot(D));
            if(Cost<Score){Score=Cost;Best=H;}
        }
        return Score<166.;
    }
    void ReleaseWall()
    {
        if(!Hero.Braced)return;
        if(auto* P=Hero.Pawn.Get())
        {
            auto* M=P->GetCharacterMovement();
            M->SetPlaneConstraintEnabled(false);
            M->MaxWalkSpeed=Hero.OriginalSpeed;
            M->MaxWalkSpeedCrouched=Hero.OriginalCrouchSpeed;
        }
        Hero.Braced=false;
        Hero.NearWall=false;
        Hero.Hint=0;
    }
    bool PatrolSeesPlayer()const
    {
        const FVector Guard(PatrolX(),135.,156.);
        const FVector P=PlayerEar(),Gap=P-Guard;
        if(FMath::Abs(Gap.X)>240 || FMath::Abs(Gap.Y)>192)return false;
        // A passing guard can still see a crouched person on open ground.
        // Check both head and torso so a low stone barrier can hide a low stance.
        const double Distance=Gap.Size2D();
        if(Distance>112 && LowProfile() && Distance>(AtCover()?139.:188.))return false;
        const FCollisionQueryParams Query(SCENE_QUERY_STAT(WitnessPatrol),true,Hero.Pawn.Get());
        return !Active->LineTraceTestByChannel(Guard,P,ECC_Visibility,Query) ||
               !Active->LineTraceTestByChannel(Guard,P-FVector(0,0,29),ECC_Visibility,Query);
    }
    void FootControls(APlayerController* PC,float Dt)
    {
        auto* P=::Cast<ACharacter>(PC->GetPawn());
        if(!P)return;
        auto* M=P->GetCharacterMovement();
        if(Hero.Pawn.Get()!=P)
        {
            ReleaseWall();
            Hero.Pawn=P;Hero.Fresh=true;
            M->GetNavAgentPropertiesRef().bCanCrouch=true;
            M->SetCrouchedHalfHeight(64.f);
            M->MaxWalkSpeedCrouched=116.f;
            Hero.OriginalCrouchSpeed=M->MaxWalkSpeedCrouched;
            Hero.OriginalSpeed=M->MaxWalkSpeed;
            Hero.Hint=7;
        }
        if(Hero.Braced && (!M->IsMovingOnGround() || FVector::Dist2D(Hero.Last,HeroFeet())>135.))ReleaseWall();
        if(!CanWalkFree())
        {
            if(!Walk.Journal && Panel!=EPanel::Map && LifeMenu==ELife::None)ReleaseWall();
            return;
        }
        const auto Key=[&](FKey K){return PC->WasInputKeyJustPressed(K);};
        Hero.Hint=FMath::Max(0.,Hero.Hint-Dt);
        Hero.Blocked=FMath::Max(0.,Hero.Blocked-Dt);
        if(Key(EKeys::V)){Hero.Mode=(Hero.Mode+1)%3;Hero.Hint=2.3;}
        if(Key(EKeys::R) && Hero.Mode!=2){Hero.Side=-Hero.Side;Hero.Hint=1.6;}
        if(Riding)return;
        // Only isolated room and court QA replays use U for auto-walk.
        const bool GuideKey=Survey && (Tale.BedSite || Tale.Traits.InCourt);
        if(Key(EKeys::LeftControl) || (!GuideKey && Key(EKeys::U)))
        {
            if(M->bWantsToCrouch)P->UnCrouch();
            else if(M->IsMovingOnGround() && !Supporting())P->Crouch();
            Hero.Hint=1.7;
        }
        if(Supporting()){ReleaseWall();P->UnCrouch();return;}
        const bool Take=Key(EKeys::X);
        FHitResult Hit;
        if(Take && Hero.Braced){ReleaseWall();return;}
        if(!Hero.Braced)
        {
            if(!M->IsMovingOnGround())Hero.NearWall=false;
            if(Take || M->IsMovingOnGround())
            {
                // Probe infrequently while crossing open ground. Always check
                // the actual position immediately when the player requests X.
                if(!Take && Hero.ProbeDelay>0){Hero.ProbeDelay-=Dt;return;}
                Hero.ProbeDelay=.14;
                Hero.NearWall=M->IsMovingOnGround() && WallNear(Hit);
                if(Hero.NearWall)Hero.ProbeDelay=.08;
                if(!Take)return;
                if(!Hero.NearWall){Hero.Blocked=1.9;return;}
                Hero.Braced=true;Hero.Blocked=0;
                Hero.Normal=Hit.ImpactNormal.GetSafeNormal2D();
                Hero.Wall=Hit.ImpactPoint;
                M->StopMovementImmediately();
                M->MaxWalkSpeed=102.f;M->MaxWalkSpeedCrouched=70.f;
                M->SetPlaneConstraintNormal(Hero.Normal);
                M->SetPlaneConstraintOrigin(P->GetActorLocation());
                M->SetPlaneConstraintEnabled(true);
            }
        }
        if(!Hero.Braced)return;
        if(!WallSample(HeroFeet(),-Hero.Normal,163.,Hit) || Hero.Normal.Dot(Hit.ImpactNormal)<.9)
        {
            ReleaseWall();return;
        }
        Hero.Wall=Hit.ImpactPoint;
        // Move the constraint towards the masonry with sweep enabled. Never
        // cross an intervening prop or teleport the capsule through a corner.
        const double Desired=P->GetCapsuleComponent()->GetScaledCapsuleRadius()+15.;
        const double Gap=Hit.Distance-Desired;
        if(FMath::Abs(Gap)>1.)
        {
            M->SetPlaneConstraintEnabled(false);
            const FVector Move=-Hero.Normal*FMath::Clamp(Gap,-260.*Dt,260.*Dt);
            P->AddActorWorldOffset(Move,true);
            M->SetPlaneConstraintOrigin(P->GetActorLocation());
            M->SetPlaneConstraintEnabled(true);
            Walk.Location=P->GetActorLocation();
            if(Gap>56. && FMath::Abs((Walk.Location-Hero.Last).Dot(Hero.Normal))<.2)
            {ReleaseWall();Hero.Blocked=1.6;}
        }
    }
    static double EaseView(double A,double B,double Rate,double Delta)
    {return B+(A-B)*FMath::Exp(-Rate*Delta);}
    void FollowOnFoot(UWorld* World,APlayerController* PC,float Dt)
    {
        auto* P=Hero.Pawn.Get();
        APlayerCameraManager* Manager=PC->PlayerCameraManager;
        if(!P || !Manager)return;
        const bool Borrowed=Lake.Aboard || Doze>0 || CounterFocused || InspectingCounter() || PC->GetViewTarget()!=P;
        const bool Selecting=Panel==EPanel::Select || Panel==EPanel::Given || Panel==EPanel::Byname;
        if(Borrowed || Selecting)
        {
            ReleaseWall();
            if(Hero.Body.IsValid())Hero.Body->SetActorHiddenInGame(true);
            if(Hero.Override){PC->ClearAudioListenerOverride();Hero.Override=false;}
            if(Borrowed || Selecting)P->UnCrouch();
            Hero.Fresh=true;
            return;
        }
        const int Outfit=Tale.Route==6?2:Tale.Route==3?3:1;
        if(!Hero.Body.IsValid() || Hero.Origin!=Outfit)DressHero(World,Outfit);
        const FVector Base=HeroFeet();
        const bool Snap=Hero.Fresh || (Base-Hero.Last).Size()>155.;
        if(Snap)
        {
            ReleaseWall();Hero.Yaw=PC->GetControlRotation().Yaw;
            Hero.Last=Base;Hero.SpringZ=Base.Z;
            Hero.Speed=Hero.Stride=Hero.Brace=Hero.Crouch=Hero.Turn=Hero.SideStep=0;
        }
        const double Step=FMath::Clamp(double(Dt),.00001,.10);
        const bool Read=Walk.Journal || Panel==EPanel::Map;
        const double D=Read?0.:Step;
        Hero.Clock+=D;
        Hero.Crouch=EaseView(Hero.Crouch,LowProfile()?1.:0.,11.,D);
        Hero.Brace=EaseView(Hero.Brace,AtCover()?1.:0.,9.,D);
        const FRotator Aim=PC->GetControlRotation().GetNormalized();
        const FVector Ear=PlayerEar();
        // Keep spatial speech tied to the listener even with the boom extended.
        PC->SetAudioListenerOverride(nullptr,Ear,Aim);Hero.Override=true;
        const bool First=Hero.Mode==2;
        const double Close=Hero.Mode==1?1.:0.;
        const double Speed=P->GetVelocity().Size2D();
        const double Run=FMath::Clamp((Speed-165.)/260.,0.,1.);
        // Tilting up brings the boom around the shoulder. A long boom hits
        // the ground on this arc and projects the body over the centre.
        const double Up=FMath::SmoothStep(10.,52.,Aim.Pitch);
        const double Reach=Riding?FMath::Lerp(428.+Run*26.,218.,Close):
            FMath::Lerp(344.-53.*Hero.Crouch+Run*25.,149.-20.*Hero.Crouch,Close)-Hero.Brace*16.;
        const double Length=First?0.:FMath::Lerp(Reach,FMath::Lerp(170.,117.,Close)-40.*Hero.Crouch,Up);
        const double Height=Riding?(First?196.:FMath::Lerp(FMath::Lerp(134.,172.,Close),232.,Up)):
            First?156.-Hero.Crouch*48.:FMath::Lerp(FMath::Lerp(122.,143.,Close),187.,Up)-Hero.Crouch*44.;
        const double Shift=First?0.:Hero.Side*FMath::Lerp(FMath::Lerp(56.,34.,Close),FMath::Lerp(92.,70.,Close),Up)*(1.+.12*Hero.Brace);
        const double Width=First?(HouseLens && Tale.BedSite?76.:90.):FMath::Lerp(72.,60.,Close)+4.*Run-3.*Hero.Brace;
        auto Follow=[&](double& A,double B,double K){A=Snap?B:EaseView(A,B,K,Step);};
        Follow(Hero.Reach,Length,12.);Follow(Hero.Height,Height,13.);
        Follow(Hero.Offset,Shift,10.);Follow(Hero.Fov,Width,10.);
        Follow(Hero.SpringZ,Base.Z,P->GetCharacterMovement()->IsFalling()?28.:16.);
        const double Arm=FMath::Clamp(Hero.Reach/125.,0.,1.);
        // Leave room above the noon sun (~57 degrees) in both chase views.
        const double Pitch=FMath::Lerp(Aim.Pitch,FMath::Clamp(Aim.Pitch-3.,-66.,68.),Arm);
        const FRotator Orbit(Pitch,Aim.Yaw,0);
        const FVector Pivot(Base.X,Base.Y,Hero.SpringZ+Hero.Height);
        // At a wall, track along the available half space. Let the shoulder
        // button change sides without forcing the camera through the stone.
        FVector Vector=Orbit.RotateVector(FVector(-Hero.Reach,Hero.Offset,0));
        if(Hero.Brace>.02 && !First)
            Vector+=Hero.Normal*Hero.Brace*FMath::Max(0.,4.-Vector.Dot(Hero.Normal));
        const double Boom=Vector.Size();
        FCollisionQueryParams Query(SCENE_QUERY_STAT(WitnessBoom),false,P);
        FHitResult Hit;
        const auto Obstacle=FCollisionShape::MakeSphere(14.f);
        double Allowed=Boom;
        if(Boom>1 && World->SweepSingleByChannel(Hit,Pivot,Pivot+Vector,FQuat::Identity,ECC_Camera,Obstacle,Query))
            Allowed=FMath::Max(0.,Hit.Distance-3.);
        // Pull forward on the first hit. Only relaxation away from a wall lags.
        Hero.Length=Snap?Allowed:FMath::Min(Allowed,EaseView(Hero.Length,Allowed,9.,Step));
        const FVector Lens=Pivot+Vector.GetSafeNormal()*Hero.Length;
        FMinimalViewInfo View=Manager->GetCameraCacheView();
        View.Location=Lens;View.Rotation=Orbit;View.FOV=float(Hero.Fov);
        Manager->SetCameraCachePOV(View);
        Hero.LastCamera=Lens;
        const bool Occluded=Hero.Length<62. || (First && Hero.Length<84.);
        if(auto* Model=Hero.Body.Get())
        {
            if(Model->IsHidden()!=Occluded)Model->SetActorHiddenInGame(Occluded);
            if(!Occluded)AnimateHero(PC,Base,Aim,Step,Read,Snap);
            else {Hero.Yaw=Aim.Yaw;Hero.Speed=0;Hero.Stride=0;}
        }
        Hero.Last=Base;Hero.Fresh=false;
    }
