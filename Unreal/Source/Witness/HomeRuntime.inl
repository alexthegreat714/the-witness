// A doorway leads to one furnished room, on the same map and the same clock.
// A bed is a physical interaction. No field, map or notebook input can skip time.
    bool TrackHome=false,AtBed=false;
    int WakeChoice=0,WalkRoom=0;
    float Doze=0;
    TWeakObjectPtr<ACameraActor> PillowCam,BedsideCam;
    enum ETouchSpot { OutsideDoor=0,RoomDoor,Mattress,ClayLamp,SeaChest,Shutter };
    struct FThreshold {FVector Mark,Step; double Yaw; const TCHAR* Title;};
    int LocalBed()const
    {
        if(Valley.Area)return 4+Valley.Area;
        if(AtArbel())return 3;
        if(Fisher.InCity())return 4;
        return Tale.Bank?2:1;
    }
    FThreshold BedDoor(int Site,bool Summit)const
    {
        switch(Site)
        {
        case 1:return {{-613,-421,99},{-610,-132,148},-90,Tale.Route?TEXT("The guest room"):TEXT("Hanan's house")};
        case 2:return {{-15067,795,185},{-15130,575,230},74,TEXT("Jordan camp")};
        case 3:
            if(!Summit)return {{255,299500,87},{0,299500,150},0,TEXT("Arbel foot camp")};
            return {{-5125,298381,1780},{-5125,298500,1844},-90,TEXT("The cliff shelter")};
        case 4:case 6:return {{-500,307530,101},{-200,307530,150},180,TEXT("Tiberias lodging")};
        case 5:return {{-959,290464,95},{-959,290150,150},90,TEXT("Magdala lodging")};
        case 7:return {{-21648,289617,778},{-21648,289890,830},-90,TEXT("Cana guest room")};
        case 8:return {{255,299500,87},{0,299500,150},0,TEXT("Coast road shelter")};
        case 9:return {{-9750,290255,416},{-9750,290000,490},90,TEXT("Spring shelter")};
        case 10:return {{-9750,308745,424},{-9750,309000,490},-90,TEXT("Ridge shelter")};
        default:return {{-19245,299500,770},{-19500,299500,830},0,TEXT("Orchard shelter")};
        }
    }
    FThreshold Lodging()const{return BedDoor(LocalBed(),Fisher.Scene!=14);}
    const TCHAR* LodgingName()const{return Lodging().Title;}
    FVector HomeBase()const
    {
        // Keep local XY so the journal still locates the reader on the right street.
        const FVector P=Lodging().Step;
        return FVector(P.X,P.Y,20000.);
    }
    bool AtDoor()const
    {
        const auto Door=Lodging();
        return FVector::Dist2D(Walk.Location,Door.Mark)<369. && FMath::Abs(Walk.Location.Z-Door.Step.Z)<130.;
    }
    void ResetHome()
    {
        ClearHome();
        if(PillowCam.IsValid())PillowCam->Destroy();
        if(BedsideCam.IsValid())BedsideCam->Destroy();
        PillowCam.Reset();BedsideCam.Reset();
        TrackHome=AtBed=false;Doze=0;WalkRoom=WakeChoice=0;
    }
    void RoomLock(APlayerController* PC,bool Hold)
    {
        if(Hold==Lock)return;
        PC->SetIgnoreMoveInput(Hold);PC->SetIgnoreLookInput(Hold);Lock=Hold;
        if(Hold && PC->GetPawn()->GetMovementComponent())PC->GetPawn()->GetMovementComponent()->StopMovementImmediately();
    }
    void DoorStep(APlayerController* PC,FVector Point,double Yaw,double Pitch)
    {
        if(auto* Motion=PC->GetPawn()->GetMovementComponent())Motion->StopMovementImmediately();
        Travel(PC,Point,Yaw);PC->SetControlRotation(FRotator(Pitch,Yaw,0));
    }
    void BesideBed(APlayerController* PC)
    {
        DoorStep(PC,HomeBase()+FVector(160,63,107),90,-38);
    }
    void HomeLog(const TCHAR* Event)const
    {
        if(Test)UE_LOG(LogTemp,Display,TEXT("HOME %s site=%d day=%d minute=%d sleeps=%d lamp=%d x=%.0f y=%.0f z=%.0f"),
            Event,Tale.BedSite,Tale.Day,Tale.Minute,Tale.Sleeps,int(HomeLampOn),Walk.Location.X,Walk.Location.Y,Walk.Location.Z);
    }
    // The isolated runner reloads only its own freshly serialized campaign.
    void CheckRoomResume(UWorld* World,APlayerController* PC)
    {
        if(!Survey)return;
        TArray<int> Snap;
        Banks::WriteCampaign(Tale,Valley,Fisher,[&](int V){Snap.Add(V);});
        ClearHome();Tale={};Valley={};Fisher={};ResetWatch();Clock=0;
        if(Banks::ReadCampaign(Tale,Valley,Fisher,Snap.Num(),[&](int I){return Snap[I];}))
            ResumeCamp(World,PC);
        if(Test)UE_LOG(LogTemp,Display,TEXT("HOME loaded site=%d shutters=%d lamp=%d lead=%d"),Tale.BedSite,int(Airing),int(HomeLampOn),Errand);
    }
    bool EnterHome(UWorld* World,APlayerController* PC,bool Resume=false)
    {
        if(Riding || Walk.Journal || Panel!=EPanel::Outside || (!Resume && !AtDoor()))return false;
        const int Site=LocalBed();
        BuildHome(World,HomeBase(),Site);
        if(!HomeBuilt()){Walk.Say(TEXT("SHELTER"),TEXT("The door won't open."));HomeLog(TEXT("failed"));return false;}
        if(!Resume){LeaveStreetForHome();StopCast();}
        TrackHome=AtBed=Driving=Travelling=false;Walk.Hide=false;WalkRoom=WakeChoice=0;Doze=0;
        AnswerTime=0;ArrivalCover=0;Tale.BedSite=Site;
        if(Resume)BesideBed(PC);
        else DoorStep(PC,HomeBase()+FVector(-213,0,107),8,-9);
        SetHomeLamp(!(Tale.Snuffed&(1<<(Site-1))));
        HomeLog(Resume?TEXT("resume"):TEXT("enter"));
        if(!Resume){InkMission(DoorID(Site,Fisher.Scene!=14));SaveCamp();}
        Walk.Say(LodgingName(),Resume?TEXT("Your things are where you left them."):TEXT("The bed is on the right, by the window."),2.35f);
        return true;
    }
    void LeaveHome(APlayerController* PC)
    {
        const auto Door=Lodging();
        HomeLog(TEXT("exit"));
        Tale.BedSite=0;RoomLock(PC,false);
        DoorStep(PC,Door.Step,Door.Yaw+180.,-4);
        ResetHome();Walk.Remaining=0;SaveCamp();
        if(Tale.Sabbath() || !InTime())
            Walk.Say(Banks::Periods[Tale.Period()].Title,Tale.Sabbath()?TEXT("The stalls are quiet."):MissionTimeNote(),2.2f);
    }
    static FVector RoomPoint(int Spot)
    {
        switch(Spot)
        {
        case RoomDoor:return {-310,0,95};
        case Mattress:return {160,179,48};
        case ClayLamp:return {72,-188,65};
        case SeaChest:return {-150,202,56};
        default:return {310,-40,170};
        }
    }
    int LookingAt(APlayerController* PC)const
    {
        const FVector Forward=PC->GetControlRotation().Vector().GetSafeNormal2D();
        const FVector P=Walk.Location-HomeBase();
        double Best=.46;
        int Found=0;
        for(int I=RoomDoor;I<=Shutter;++I)
        {
            const FVector D=RoomPoint(I)-P;
            const double Limit=I==Mattress?175.:I==RoomDoor?173.:180.;
            if(D.Size2D()>Limit)continue;
            const double Score=FVector::DotProduct(D.GetSafeNormal2D(),Forward)-.13*D.Size2D()/Limit;
            if(Score>Best){Best=Score;Found=I;}
        }
        return Found;
    }
    bool WithinBedReach(APlayerController* PC)const
    {
        if(!Tale.BedSite || Tale.BedSite!=LocalBed() || !HomeBuilt() || Riding || Lake.Aboard ||
           Walk.Journal || Panel!=EPanel::Outside || Walk.Hide || !PC)return false;
        const APawn* Pawn=PC->GetPawn();
        if(!Pawn || !Pawn->GetMovementComponent() || !Pawn->GetMovementComponent()->IsMovingOnGround())return false;
        const auto Delta=Pawn->GetActorLocation()-HomeBase()-RoomPoint(Mattress);
        return Delta.Size2D()<=175. && FMath::Abs(Delta.Z)<105.;
    }
    // Only future wakes that the campaign can actually save may be chosen.
    int NextWake(int From,int Step)const
    {
        const auto Meeting=AppointmentNow();
        int Choice=From?From:(Step>0?8:1);
        for(int I=0;I<8;++I)
        {
            Choice=(Choice-1+Step+8)%8+1;
            if(Banks::SleepMinutes(Tale,Meeting,Choice)>0)return Choice;
        }
        return 0;
    }
    void OpenBed(UWorld* World,APlayerController* PC)
    {
        if(!WithinBedReach(PC) || LookingAt(PC)!=Mattress || Doze>0)return;
        WakeChoice=0;
        int Soonest=Banks::MinutesPerDay+1;
        for(int I=1;I<=7;++I)
        {
            const int Minutes=Banks::SleepMinutes(Tale,AppointmentNow(),I);
            if(Minutes>0 && Minutes<Soonest){Soonest=Minutes;WakeChoice=I;}
        }
        if(!WakeChoice)
        {
            WakeChoice=NextWake(0,1);
            if(!WakeChoice){Walk.Say(LodgingName(),TEXT("No later watch is available."));return;}
        }
        AtBed=true;WalkRoom=0;Walk.Remaining=0;RoomLock(PC,true);HomeLog(TEXT("bed"));
        // Above the floor mat, looking across the bolster. Do not move
        // the pawn or rotate the player's aim to stage this shot.
        const FVector Eye(32,-14,177),Focus(155,183,31);
        BedsideCam=World->SpawnActor<ACameraActor>(HomeBase()+Eye,(Focus-Eye).Rotation());
        if(auto* Camera=BedsideCam.Get())
        {
            Camera->GetCameraComponent()->SetFieldOfView(69.f);
            PC->SetViewTargetWithBlend(Camera,.34f,VTBlend_Cubic);
        }
    }
    void CloseBed(APlayerController* PC)
    {
        AtBed=false;WakeChoice=0;
        if(BedsideCam.IsValid())
        {
            PC->SetViewTarget(PC->GetPawn());
            BedsideCam->Destroy();BedsideCam.Reset();
        }
        RoomLock(PC,Walk.Journal || Panel==EPanel::Map);
        HomeLog(TEXT("cancel"));
    }
    // Isolated film takes only. Walk the actual collision path and use the same
    // focus, confirm and saving code as a player. No teleport to a hotspot.
    void SurveyRoom(APlayerController* PC)
    {
        if(!Survey || !WalkRoom)return;
        FVector Stand,Look;
        switch(WalkRoom)
        {
        case RoomDoor:Stand={-207,0,0};break;
        case Mattress:Stand={160,60,0};break;
        case ClayLamp:Stand={72,-81,0};break;
        case SeaChest:Stand={-150,85,0};break;
        case Shutter:Stand={219,-40,0};break;
        default:Stand=Lodging().Step;break;
        }
        if(Tale.BedSite){Stand+=HomeBase();Look=HomeBase()+RoomPoint(WalkRoom);}
        else Look=Lodging().Mark;
        const FVector D=Stand-Walk.Location;
        if(D.Size2D()<=36.)
        {
            if(auto* Motion=PC->GetPawn()->GetMovementComponent())Motion->StopMovementImmediately();
            PC->SetControlRotation((Look-Walk.Location-FVector(0,0,59)).Rotation());
            WalkRoom=0;HomeLog(TEXT("approach"));
        }
        else
        {
            PC->SetControlRotation(FRotator(-9,D.Rotation().Yaw,0));
            PC->GetPawn()->AddMovementInput(D.GetSafeNormal2D(),FMath::Clamp(D.Size2D()/87.,.25,1.));
        }
    }
    bool HomeApproach(UWorld* World,APlayerController* PC,bool Track,bool Confirm,bool FilmWalk)
    {
        if(Riding || !CanReachHome())
        {
            WalkRoom=0;
            if(Track && Panel==EPanel::Outside && !FishPanel)Walk.Say(TEXT("SHELTER"),TEXT("Finish what you're doing first."));
            return false;
        }
        if(AtDoor() && TrackHome && Confirm && !Track)
        {
            EnterHome(World,PC);return true;
        }
        if(Track)
        {
            TrackHome=!TrackHome;WalkRoom=0;TrackedInk=-1;
            Walk.Say(LodgingName(),TrackHome?TEXT("Follow the arrow to the door."):TEXT("Back to the road."),1.9f);
            HomeLog(TEXT("track"));return true;
        }
        if(Survey && TrackHome && FilmWalk){Driving=Travelling=false;WalkRoom=-1;}
        if(WalkRoom){SurveyRoom(PC);return true;}
        return false;
    }
    void StartSleep(UWorld* World,APlayerController* PC)
    {
        if(!AtBed || !WithinBedReach(PC) || Banks::SleepMinutes(Tale,AppointmentNow(),WakeChoice)<=0)return;
        AtBed=false;Doze=.001f;Walk.Remaining=0;
        RoomLock(PC,true);
        PillowCam=World->SpawnActor<ACameraActor>(HomeBase()+FVector(231,185,73),FRotator(3,205,-12));
        if(PillowCam.IsValid())
        {
            PillowCam->GetCameraComponent()->SetFieldOfView(76.f);
            PC->SetViewTargetWithBlend(PillowCam.Get(),.88f,VTBlend_Cubic);
        }
    }
    void DreamStep(APlayerController* PC,float Dt)
    {
        const float Was=Doze;
        Doze+=FMath::Min(Dt,.1f);
        if(Was<1.f && Doze>=1.f)
        {
            const int Minutes=Banks::SleepMinutes(Tale,AppointmentNow(),WakeChoice);
            if(WithinBedReach(PC) && Minutes>0 && Banks::Sleep(Tale,AppointmentNow(),WakeChoice))
            {
                Clock=0;StreetTime+=Minutes*3;
                SetHomeLamp(false);
                BesideBed(PC);
                LogTime(TEXT("sleep"));SaveCamp();
            }
            else
            {
                Doze=0;
                PC->SetViewTarget(PC->GetPawn());
                if(PillowCam.IsValid())PillowCam->Destroy();
                PillowCam.Reset();CloseBed(PC);return;
            }
            WakeChoice=0;
        }
        if(Was<2.34f && Doze>=2.34f)PC->SetViewTargetWithBlend(PC->GetPawn(),.95f,VTBlend_Cubic);
        if(Doze>=3.55f)
        {
            PC->SetViewTarget(PC->GetPawn());
            if(PillowCam.IsValid())PillowCam->Destroy();
            if(BedsideCam.IsValid())BedsideCam->Destroy();
            PillowCam.Reset();BedsideCam.Reset();Doze=0;
            RoomLock(PC,false);HomeLog(TEXT("wake"));
            const TCHAR* Waking=WakeThought();
            Walk.Say(Banks::Periods[Tale.Period()].Title,Waking,2.6f);
        }
    }
    const TCHAR* WakeThought()const
    {
        if(Tale.Sabbath())return TEXT("The stalls are shuttered for the Sabbath.");
        if(!InTime())return MissionTimeNote();
        if(LocalBed()==2)return Tale.Daylight()?TEXT("Pilgrims are already crossing the ford."):TEXT("Water laps at the reeds.");
        if(LocalBed()==3)return TEXT("Loose stones rattle down the cliff.");
        if(LocalBed()==1 && Fisher.Mode)
        {
            if(Fisher.Mode==1)return TEXT("Father is waiting by the boat.");
            if(Fisher.Scene==0)return TEXT("Tamar is down on the shore with the catch.");
            if(Fisher.Scene==13)return TEXT("Eleazar has the donkey. Leave before dawn.");
            if(Fisher.Scene==25)return TEXT("Mother has set out the bread.");
            if(Fisher.Kin.OwnLamb() && Tale.Daylight())return TEXT("Tamar is up already, feeding the lamb.");
            if(Fisher.Record[23] && !Fisher.Kin.Boat)return TEXT("No sound of oars from our landing.");
        }
        if(Tale.Wanted>0)return TEXT("Boots slow by the door, then pass.");
        return Tale.Daylight()?TEXT("Footsteps pass the door."):TEXT("A dog barks across the road.");
    }
    void InsideHome(UWorld* World,APlayerController* PC,float Dt)
    {
        auto Key=[&](const FKey& K){return PC->WasInputKeyJustPressed(K);};
        const bool Confirm=Key(EKeys::E)||Key(EKeys::Enter),Cancel=Key(EKeys::BackSpace);
        int N=0;
        const FKey Keys[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,EKeys::Six,EKeys::Seven,EKeys::Eight};
        for(int I=0;I<8;++I)if(Key(Keys[I]))N=I+1;
        const FVector Pos=Walk.Location-HomeBase();
        if(Pos.Z< -5 || Pos.Z>315 || FMath::Abs(Pos.X)>330 || FMath::Abs(Pos.Y)>270)
        {
            if(AtBed || Doze>0)
            {
                if(PillowCam.IsValid())PillowCam->Destroy();
                PillowCam.Reset();Doze=0;CloseBed(PC);
            }
            HomeLog(TEXT("recover"));BesideBed(PC);
            return;
        }
        WeatherTick(Dt,!Tale.Daylight());HomeLight(Dt,SkyMinute);
        if(Doze>0){DreamStep(PC,Dt);return;}
        if(AtBed)
        {
            // A book request always discards the bedside selection before
            // routing keys to the journal. Never let E leak into sleep.
            const bool Reading=Key(EKeys::J) || Key(EKeys::M);
            if(Reading || Cancel || Key(EKeys::T) || !WithinBedReach(PC))
            {
                CloseBed(PC);
                if(!Reading)return;
            }
            else
            {
                const int Step=(Key(EKeys::Right)||Key(EKeys::Down))?1:(Key(EKeys::Left)||Key(EKeys::Up))?-1:0;
                if(N || Step)
                {
                    WakeChoice=N?(Banks::SleepMinutes(Tale,AppointmentNow(),N)?N:0):NextWake(WakeChoice,Step);
                    HomeLog(TEXT("preview"));
                }
                else if(Confirm)StartSleep(World,PC);
                return;
            }
        }
        if(ChartControls(PC))return;
        if(Panel==EPanel::Map)
        {
            if(Key(EKeys::J)||Key(EKeys::M)||Cancel)
            {
                Panel=EPanel::Outside;Walk.Journal=MapFromJournal||Key(EKeys::J);MapFromJournal=false;
                RoomLock(PC,Walk.Journal);LogTime(TEXT("map-close"));
            }
            return;
        }
        if(Key(EKeys::M))
        {
            OpenChart(Walk.Journal && Spread==3);
            WalkRoom=0;MapFromJournal=Walk.Journal;Walk.Journal=false;Panel=EPanel::Map;
            RoomLock(PC,true);LogTime(TEXT("map"));return;
        }
        if(Key(EKeys::J) || (Walk.Journal && Cancel))
        {
            WalkRoom=0;Walk.Journal=!Walk.Journal;Spread=0;RoomLock(PC,Walk.Journal);
            LogTime(Walk.Journal?TEXT("journal"):TEXT("close"));return;
        }
        if(Walk.Journal){if(N>=1 && N<=6){Spread=N-1;if(Spread==3)OpenChart();LogTime(TEXT("sheet"));}return;}
        if(Survey)
        {
            if(Key(EKeys::F10)){CheckRoomResume(World,PC);return;}
            if(Key(EKeys::P))WalkRoom=Mattress;
            if(Key(EKeys::U))WalkRoom=RoomDoor;
            if(Key(EKeys::O))WalkRoom=SeaChest;
            if(Key(EKeys::I))WalkRoom=ClayLamp;
            if(Key(EKeys::Y))WalkRoom=Shutter;
            SurveyRoom(PC);
        }
        if(Confirm)
        {
            switch(LookingAt(PC))
            {
            case RoomDoor:LeaveHome(PC);return;
            case Mattress:OpenBed(World,PC);return;
            case ClayLamp:
                SetHomeLamp(!HomeLampOn);SaveCamp();HomeLog(TEXT("lamp"));
                Walk.Say(TEXT("OIL LAMP"),HomeLampOn?TEXT("The wick catches."):TEXT("A little smoke curls off the wick."),2.f);break;
            case SeaChest:
                ChestTime=3.6f;SaveCamp();HomeLog(TEXT("chest"));
                Walk.Say(SaveError?TEXT("SAVE FAILED"):TEXT("CHEST   /   SAVED"),
                    *FString::Printf(TEXT("%d copper    /    %d bread    /    %d owed"),Tale.Coins,Tale.Bread,Tale.Debt),3.f);break;
            case Shutter:
                Airing=!Airing;Tale.Shutters^=1<<(Tale.BedSite-1);
                SaveCamp();HomeLog(TEXT("window"));
                Walk.Say(Banks::Periods[Tale.Period()].Title,Tale.Sabbath()?TEXT("The road is still. The stalls are shut."):
                    !Tale.Daylight()?TEXT("A watchman's light moves in the dark."):
                    LocalBed()==1?(Fisher.Mode && Fisher.Record[23] && !Fisher.Kin.Boat?TEXT("Our mooring stands empty."):TEXT("Nets are drying by the water.")):
                    TEXT("On the road, the shadows are turning."),3.f);break;
            default:HomeLog(TEXT("miss"));break;
            }
        }
        LiveClock(Dt);
        StreetTime+=Dt;
        if((SecondLeft-=Dt)<=0){Tale.Street.Second();SecondLeft+=1;}
    }
