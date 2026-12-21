// Save-isolated replay. Use the live settings and doorway handlers throughout.
    FDelegateHandle LightCheckHandle;
    int LightCheckFrame=0,LightCheckMinute=-1;
    float LightCheckClock=0;
    FMinimalViewInfo LightCheckView;
    FString LightCheckErrors,LightCheckTrace;
    void CheckCookedLight(UWorld* World,ELevelTick,float)
    {
        constexpr int EndFrame=430;
        if(!Test || !Survey || Streaming || World!=Active.Get() || !Campaign || LightCheckFrame>=EndFrame)return;
        APlayerController* PC=World->GetFirstPlayerController();
        if(!PC || !PC->GetPawn() || !PC->IsLocalController() || !PC->PlayerCameraManager)return;
        const int Frame=++LightCheckFrame;
        const uint32 PID=FPlatformProcess::GetCurrentProcessId();
        const FString Fixture=FPaths::ProjectSavedDir()/FString::Printf(TEXT("WitnessLightTest-%u.cfg"),PID);
        auto Inspect=[&](const TCHAR* Name,bool OK){
            if(!OK){LightCheckErrors+=Name;LightCheckErrors+=TEXT(" ");}
            LightCheckTrace+=FString::Printf(TEXT("\n%d %s %s menu=%d realistic=%d site=%d minute=%d writeError=%d"),
                Frame,Name,OK?TEXT("ok"):TEXT("FAIL"),int(LightMenu),int(Realistic),Tale.BedSite,Tale.Minute,int(LightSaveFailed));
        };
        auto Reload=[&](bool Expected){
            FString Data;
            if(LightSaveFailed || !FFileHelper::LoadFileToString(Data,*Fixture) ||
               Data.TrimStartAndEnd()!=(Expected?TEXT("1"):TEXT("0")))return false;
            Realistic=!Expected;
            LoadLighting();
            return Realistic==Expected;
        };
        auto Lit=[](const ULightComponent* Light){return Light && Light->IsVisible() && Light->Intensity>0.f;};
        auto RealRoom=[&](){
            return Realistic && Lit(HomeWick.Get()) && HomeWick->CastShadows && Lit(HomePortal.Get()) &&
                HomeShaft.IsValid() && HomeShaft->CastShadows;
        };
        struct FTap {int At; FKey Key;};
        static const FTap Keys[]={{7,EKeys::V},{14,EKeys::V},{20,EKeys::F7},{31,EKeys::E},{43,EKeys::F7},
            {49,EKeys::T},{59,EKeys::P},{240,EKeys::E},{288,EKeys::F7},{302,EKeys::E},{321,EKeys::E},
            {389,EKeys::BackSpace},{399,EKeys::J},{417,EKeys::J}};
        for(const auto& Tap:Keys)
        {
            if(Frame!=Tap.At && Frame!=Tap.At+1)continue;
            const bool Down=Frame==Tap.At;
            PC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),
                Tap.Key,Down?IE_Pressed:IE_Released,Down?1.f:0.f,false,FPlatformTime::Cycles64()));
        }
        if(Frame==26)Inspect(TEXT("open-outside"),LightMenu && !Realistic && !Tale.BedSite);
        if(Frame==39)Inspect(TEXT("enable-reload"),LightMenu && Realistic && Reload(true));
        if(Frame==234)Inspect(TEXT("walk-to-house"),!LightMenu && TrackHome && AtDoor());
        if(Frame==286)
        {
            Inspect(TEXT("enter-realistic"),Tale.BedSite==1 && RealRoom() && !Walk.Journal && !AtBed);
            LightCheckView=PC->PlayerCameraManager->GetCameraCacheView();
        }
        if(Frame==294)
        {
            Inspect(TEXT("open-inside"),LightMenu && !Walk.Journal);
            LightCheckMinute=Tale.Minute;LightCheckClock=Clock;
        }
        if(Frame==313)Inspect(TEXT("standard-reload"),LightMenu && !Realistic && Reload(false) &&
            Lit(HomeSky.Get()) && Lit(HomeWick.Get()) && !HomeWick->CastShadows &&
            !Lit(HomePortal.Get()) && !Lit(HomeShaft.Get()));
        if(Frame==382)
        {
            const auto& Now=PC->PlayerCameraManager->GetCameraCacheView();
            Inspect(TEXT("restore-realistic"),LightMenu && !LightSaveFailed && RealRoom());
            Inspect(TEXT("same-camera"),Now.Location.Equals(LightCheckView.Location,.2) &&
                Now.Rotation.Equals(LightCheckView.Rotation,.02) && FMath::IsNearlyEqual(Now.FOV,LightCheckView.FOV,.02f));
            Inspect(TEXT("clock-held"),Tale.Minute==LightCheckMinute && FMath::IsNearlyEqual(Clock,LightCheckClock,.0001f));
        }
        if(Frame==406)Inspect(TEXT("journal"),!LightMenu && Walk.Journal && RealRoom());
        if(Frame==EndFrame)
        {
            Inspect(TEXT("resume"),!Walk.Journal && !LightMenu && !AtBed && !Tale.Sleeps && !SaveError && RealRoom());
            Inspect(TEXT("fixture-removed"),IFileManager::Get().Delete(*Fixture,true));
            const FString Result=FString::Printf(TEXT("%s failures=%s%s"),LightCheckErrors.IsEmpty()?TEXT("PASS"):TEXT("FAIL"),
                LightCheckErrors.IsEmpty()?TEXT("none"):*LightCheckErrors,*LightCheckTrace);
            FFileHelper::SaveStringToFile(Result,*(FPaths::ProjectSavedDir()/FString::Printf(TEXT("WitnessLight-%u.qa"),PID)));
            FPlatformMisc::RequestExit(false);
        }
    }
