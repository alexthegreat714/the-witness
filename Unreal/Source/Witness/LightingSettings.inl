// A visual preference. Never serialize it as story progress or share it between guests.
    bool Realistic=false,LightMenu=false,LightSaveFailed=false,HouseLens=false;
    FMinimalViewInfo LightView;
    TWeakObjectPtr<APlayerController> LightOwner;

    FString LightPath()const
    {
        if(Test)
        {
            if(!Streaming && FParse::Param(FCommandLine::Get(),TEXT("CheckCookedLight")))
                return FPaths::ProjectSavedDir()/FString::Printf(TEXT("WitnessLightTest-%u.cfg"),FPlatformProcess::GetCurrentProcessId());
            return FString();
        }
        return Streaming?FPaths::ChangeExtension(JournalPath(),TEXT("lighting")):
            FPaths::ProjectSavedDir()/TEXT("Lighting.cfg");
    }
    void LoadLighting()
    {
        FString Setting;
        const FString Path=LightPath();
        Realistic=!Path.IsEmpty() && FFileHelper::LoadFileToString(Setting,*Path) && Setting.TrimStartAndEnd()==TEXT("1");
        LightSaveFailed=false;
    }
    void StoreLighting()
    {
        const FString Path=LightPath();
        if(Path.IsEmpty())return;
        IFileManager::Get().MakeDirectory(*FPaths::GetPath(Path),true);
        LightSaveFailed=!FFileHelper::SaveStringToFile(Realistic?TEXT("1"):TEXT("0"),*Path);
    }
    void ReleaseLightMenu()
    {
        if(auto* PC=LightOwner.Get())
        {
            PC->SetIgnoreMoveInput(false);PC->SetIgnoreLookInput(false);
        }
        LightOwner.Reset();
        LightMenu=false;
    }
    void LightTrace(const TCHAR* Event)const
    {
        if(Test)UE_LOG(LogTemp,Display,TEXT("LIGHTS %s realistic=%d minute=%d eye=%.2f,%.2f,%.2f pitch=%.2f yaw=%.2f fov=%.1f"),
            Event,int(Realistic),Tale.Minute,LightView.Location.X,LightView.Location.Y,LightView.Location.Z,
            LightView.Rotation.Pitch,LightView.Rotation.Yaw,double(LightView.FOV));
    }
    bool SettingsInput(APlayerController* PC)
    {
        const auto Hit=[&](FKey K){return PC->WasInputKeyJustPressed(K);};
        const bool Open=Hit(EKeys::F7) || (!Survey && Hit(EKeys::P));
        auto* Camera=PC->PlayerCameraManager.Get();
        if(LightMenu && (LightOwner.Get()!=PC || !Camera)){ReleaseLightMenu();return true;}
        if(!LightMenu)
        {
            if(!Open || !Camera || Doze>0 || AtBed)return false;
            LightMenu=true;LightOwner=PC;
            // The character camera is composed in PostActorTick. Retain the
            // previous composed view instead of the pawn's unmodified eyes.
            LightView=Camera->GetLastFrameCameraCacheTime()>0.f?
                Camera->GetLastFrameCameraCacheView():Camera->GetCameraCacheView();
            PC->SetIgnoreMoveInput(true);PC->SetIgnoreLookInput(true);
            PC->GetPawn()->ConsumeMovementInputVector();
            if(auto* Move=PC->GetPawn()->GetMovementComponent())Move->StopMovementImmediately();
            LightTrace(TEXT("open"));
        }
        else if(Open || Hit(EKeys::BackSpace) || Hit(EKeys::Escape))
        {
            ReleaseLightMenu();LightTrace(TEXT("close"));
        }
        else if(Hit(EKeys::Left) || Hit(EKeys::Right) || Hit(EKeys::A) || Hit(EKeys::D)
                || Hit(EKeys::One) || Hit(EKeys::Two) || Hit(EKeys::Three))
        {
            const int32 Pick=Hit(EKeys::One)?0:Hit(EKeys::Two)?1:Hit(EKeys::Three)?2:
                (GraphicsTier+((Hit(EKeys::Left)||Hit(EKeys::A))?2:1))%3;
            if(Pick!=GraphicsTier)
            {
                SetQuality(PC->GetWorld(),Pick);
                SaveQuality();
            }
        }
        else if(Hit(EKeys::E) || Hit(EKeys::Enter))
        {
            Realistic=!Realistic;StoreLighting();
            WeatherDelta=.067f;WeatherTick(0,!Tale.Daylight());
            if(HomeBuilt())HomeLight(0,SkyMinute);
            LightTrace(TEXT("toggle"));
        }
        Camera->SetCameraCachePOV(LightView);
        return true;
    }
