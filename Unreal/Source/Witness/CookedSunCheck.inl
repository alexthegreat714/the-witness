// Local, fixed-step fixture. The controller looks at the level's actual light.
// Only the date and starting position are set directly. The game updates the
// cue, journal state, weather and calendar through the normal gameplay tick.
    FDelegateHandle SunCheckHandle;
    int SunCheckFrame=0,SunCheckMinute=-1;
    float SunCheckClock=0;
    FString SunCheckErrors,SunCheckTrace;
    TWeakObjectPtr<UBoxComponent> SunCheckShade;
    void CheckCookedSun(UWorld* World,ELevelTick,float)
    {
        constexpr int EndFrame=820;
        if(!Test || !Survey || Streaming || World!=Active.Get() || !Campaign || SunCheckFrame>=EndFrame)return;
        APlayerController* PC=World->GetFirstPlayerController();
        if(!PC || !PC->GetPawn() || !PC->IsLocalController())return;
        const int Frame=++SunCheckFrame;
        auto Inspect=[&](const TCHAR* Name,bool OK){
            if(!OK){SunCheckErrors+=Name;SunCheckErrors+=TEXT(" ");}
            const FVector ToSun=Daylight.IsValid()?-Daylight->GetForwardVector():FVector::ZeroVector;
            const FRotator Lens=PC->PlayerCameraManager?PC->PlayerCameraManager->GetCameraCacheView().Rotation:FRotator::ZeroRotator;
            SunCheckTrace+=FString::Printf(TEXT("\n%d %s %s day=%d minute=%d week=%d weekday=%d sabbath=%d period=%d verse=%s book=%d ink=%.3f mode=%d light=%d aim=%.4f lens=%.4f sky=%.1f"),
                Frame,Name,OK?TEXT("ok"):TEXT("FAIL"),Tale.Day,Tale.Minute,Tale.Week(),Tale.Weekday(),
                int(Tale.Sabbath()),Tale.Period(),TimeVerse(),int(Walk.Journal),double(SunInk),int(Hero.Mode),
                int(Daylight.IsValid()),double(ToSun.Dot(PC->GetControlRotation().Vector())),double(ToSun.Dot(Lens.Vector())),double(SkyMinute));
        };
        auto AdvanceTo=[&](int Day,int Minute){
            Tale.Advance((Day-Tale.Day)*Banks::MinutesPerDay+Minute-Tale.Minute);
            Clock=0.f;
        };
        if(Frame==4)
        {
            Travel(PC,{1150,0,135},0);
            AdvanceTo(2,700); // 11:40, sixth hour.
        }
        if(SaveError && !SunCheckErrors.Contains(TEXT("save")))Inspect(TEXT("save"),false);
        // Allow the 1.55 s sky interpolation to settle. Keep tracking the
        // light during the journal and after sunset to test those exclusions.
        if(Frame>=5 && Daylight.IsValid())
        {
            const FRotator SunAim=(-Daylight->GetForwardVector()).Rotation();
            const bool Away=Frame<69 || (Frame>=105 && Frame<124);
            PC->SetControlRotation(Away?FRotator(8.,SunAim.Yaw+180.,0.):SunAim);
        }
        struct FTap {int At; FKey Key;};
        static const FTap Keys[]={{156,EKeys::J},{244,EKeys::J},{250,EKeys::V},{282,EKeys::V},
            {539,EKeys::J},{568,EKeys::J},{580,EKeys::V},{738,EKeys::R}};
        for(const auto& Tap:Keys)
        {
            if(Frame!=Tap.At && Frame!=Tap.At+1)continue;
            const bool Down=Frame==Tap.At;
            PC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),
                Tap.Key,Down?IE_Pressed:IE_Released,Down?1.f:0.f,false,FPlatformTime::Cycles64()));
        }
        if(Frame==66)Inspect(TEXT("away"),Daylight.IsValid() && Tale.Minute==700 && Tale.Period()==5 &&
            FCString::Strcmp(TimeVerse(),TEXT("Acts 10:9"))==0 && Tale.Week()==1 && Tale.Weekday()==2 && SunInk<.05f);
        if(Frame==100)Inspect(TEXT("follow"),Hero.Mode==0 && SunInk>.90f);
        if(Frame==121)Inspect(TEXT("fade"),SunInk<.05f);
        if(Frame==155)Inspect(TEXT("return"),SunInk>.90f);
        // Input is queued in PreActorTick. Save the fractional accumulator
        // after the actual J handler first opens the book.
        if(Frame==159)
        {
            Inspect(TEXT("open"),Walk.Journal && SunInk<.05f);
            SunCheckMinute=Tale.Minute;SunCheckClock=Clock;
        }
        // More than one game minute on the wall clock. Also check the
        // fractional counter so a partial tick cannot move the time.
        if(Frame==241)Inspect(TEXT("pause"),Walk.Journal && Tale.Minute==SunCheckMinute &&
            FMath::IsNearlyEqual(Clock,SunCheckClock,.0001f) && SunInk<.05f);
        if(Frame==280)Inspect(TEXT("shoulder"),Hero.Mode==1 && !Walk.Journal && SunInk>.90f);
        if(Frame==312)Inspect(TEXT("first"),Hero.Mode==2 && !Walk.Journal && SunInk>.90f && Tale.Minute>SunCheckMinute);
        if(Frame==313)AdvanceTo(5,Banks::SunsetMinute-1);
        if(Frame==365)Inspect(TEXT("preparation"),Tale.Daylight() && !Tale.Sabbath() &&
            Tale.Weekday()==5 && Tale.Week()==1 && Tale.Period()==11);
        if(Frame==368)Tale.Advance(1);
        if(Frame==378)Inspect(TEXT("sabbath"),!Tale.Daylight() && Tale.Sabbath() && Tale.Weekday()==6 &&
            Tale.Week()==1 && Tale.Period()==12 && SunInk<.05f);
        if(Frame==382)AdvanceTo(6,Banks::SunsetMinute-1);
        if(Frame==435)Inspect(TEXT("before-sunset"),Tale.Daylight() && Tale.Sabbath() &&
            Tale.Weekday()==6 && Tale.Week()==1 && Tale.Period()==11);
        if(Frame==438)Tale.Advance(1);
        if(Frame==446)Inspect(TEXT("new-week"),!Tale.Daylight() && !Tale.Sabbath() && Tale.Week()==2 &&
            Tale.Weekday()==0 && Tale.Period()==12 && FCString::Strcmp(TimeVerse(),TEXT("Mk 13:35"))==0 && SunInk<.05f);
        if(Frame==449)AdvanceTo(6,20*60+30);
        if(Frame==515)Inspect(TEXT("night"),Daylight.IsValid() && !Tale.Daylight() && SunInk<.05f);
        if(Frame==519)AdvanceTo(7,0);
        if(Frame==528)Inspect(TEXT("midnight"),Tale.Week()==2 && Tale.Weekday()==0 && !Tale.Sabbath() &&
            !Tale.Daylight() && Tale.Period()==14 && SunInk<.05f);
        if(Frame==558)Inspect(TEXT("night-book"),Walk.Journal && Tale.Week()==2 && !Tale.Sabbath());
        if(Frame==575)AdvanceTo(7,532);
        if(Frame==646)
        {
            Inspect(TEXT("morning"),Tale.Open() && Tale.Period()==2 && SunInk>.9f && Hero.Mode==0);
            // Simulate a solid roof in the otherwise clear test location.
            auto* Shade=NewObject<UBoxComponent>(World->GetWorldSettings(),NAME_None,RF_Transient);
            Shade->SetBoxExtent(FVector(2400.,2400.,10.));
            Shade->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
            Shade->SetCollisionResponseToAllChannels(ECR_Ignore);
            Shade->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
            Shade->SetWorldLocation(PlayerEar()+FVector(0.,0.,400.));
            Shade->RegisterComponent();
            SunCheckShade=Shade;
        }
        if(Frame==674)
        {
            Inspect(TEXT("obstructed"),SunCheckShade.IsValid() && SunInk<.05f);
            if(SunCheckShade.IsValid())SunCheckShade->DestroyComponent();
        }
        if(Frame==704)Inspect(TEXT("uncovered"),SunInk>.9f);
        if(Frame==710)AdvanceTo(7,962);
        if(Frame==EndFrame)
        {
            Inspect(TEXT("late-day"),Tale.Period()==10 && Hero.Side==-1 && SunInk>.9f &&
                FCString::Strcmp(TimeVerse(),TEXT("Mt 20:6"))==0 && Tale.Daylight());
            const FString Result=FString::Printf(TEXT("%s failures=%s%s"),SunCheckErrors.IsEmpty()?TEXT("PASS"):TEXT("FAIL"),
                SunCheckErrors.IsEmpty()?TEXT("none"):*SunCheckErrors,*SunCheckTrace);
            FFileHelper::SaveStringToFile(Result,*(FPaths::ProjectSavedDir()/
                FString::Printf(TEXT("WitnessSun-%u.qa"),FPlatformProcess::GetCurrentProcessId())));
            FPlatformMisc::RequestExit(false);
        }
    }
