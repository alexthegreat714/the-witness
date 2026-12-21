// Offline mixer only. The route, savedir and recording are all preview-local.
    FDelegateHandle ShoreCheckHandle;
    int ShoreCheckFrame=0;
    bool ShoreRecording=false;
    FString ShoreCheckErrors,ShoreCheckTrace;
    void CheckCookedShore(UWorld* World,ELevelTick,float)
    {
        constexpr int StartFrame=30,EndFrame=642;
        if(!Test || !Survey || Streaming || World!=Active.Get() || !Campaign || ShoreCheckFrame>=EndFrame)return;
        APlayerController* PC=World->GetFirstPlayerController();
        if(!PC || !PC->GetPawn() || !PC->IsLocalController() || !PC->PlayerCameraManager)return;
        const int Frame=++ShoreCheckFrame;
        if(Frame==4)Travel(PC,{1660,0,148},180);
        FAudioDevice* Device=World->GetAudioDeviceRaw();
        // A NullRHI session has no viewport draw to submit the real camera
        // listener. Follow the controller exactly as GameViewportClient does.
        if(Device && Device->IsNonRealtime() && FParse::Param(FCommandLine::Get(),TEXT("nullrhi")))
        {
            FVector Position,Forward,Right,OverridePosition;
            PC->GetAudioListenerPosition(Position,Forward,Right);
            FTransform Listener(FRotationMatrix::MakeFromXY(Forward,Right));
            Listener.SetTranslation(Position);
            Listener.NormalizeRotation();
            Device->SetListener(World,0,Listener,World->GetDeltaSeconds());
            if(PC->GetAudioListenerAttenuationOverridePosition(OverridePosition))
                Device->SetListenerAttenuationOverride(0,OverridePosition);
            else Device->ClearListenerAttenuationOverride(0);
        }
        if(Frame==StartFrame)
        {
            if(Device && Device->IsNonRealtime() && MutedCast && FParse::Param(FCommandLine::Get(),TEXT("DeterministicAudio")))
            {
                Device->StartRecording(nullptr,28.f);
                ShoreRecording=true;
            }
        }
        // Use normal pawn motion along both stretches of road. Never teleport to
        // hide a missed waypoint. Only reset for the separate doorway exercise.
        auto WalkTo=[&](double Goal){
            const double Left=Walk.Location.X-Goal;
            if(Left>4.)PC->GetPawn()->AddMovementInput(FVector(-1,0,0),float(FMath::Clamp(Left/100.,.15,1.)));
            else if(auto* Motion=PC->GetPawn()->GetMovementComponent())Motion->StopMovementImmediately();
        };
        if(Frame>=98 && Frame<182)WalkTo(624.);
        if(Frame>=236 && Frame<451)WalkTo(-2876.);
        if(Frame==506)Travel(PC,{-245,0,146},180);
        struct FTap {int At; FKey Key;};
        static const FTap Keys[]={{7,EKeys::V},{14,EKeys::V},{516,EKeys::T},{525,EKeys::P},{558,EKeys::E}};
        for(const auto& Tap:Keys)
        {
            if(Frame!=Tap.At && Frame!=Tap.At+1)continue;
            const bool Down=Frame==Tap.At;
            PC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),
                Tap.Key,Down?IE_Pressed:IE_Released,Down?1.f:0.f,false,FPlatformTime::Cycles64()));
        }
        auto Measure=[&](const TCHAR* Name,bool OK){
            const FVector Ear=PlayerEar();
            if(!OK){ShoreCheckErrors+=Name;ShoreCheckErrors+=TEXT(" ");}
            ShoreCheckTrace+=FString::Printf(TEXT("\n%s start=%d end=%d xyz=%.1f,%.1f,%.1f water=%.8f total=%.8f site=%d"),
                Name,Frame-50-StartFrame,Frame-StartFrame,Ear.X,Ear.Y,Ear.Z,
                double(ShoreLevel(Ear,true)),double(ShoreLevel(Ear,false)),Tale.BedSite);
        };
        if(Frame==92)Measure(TEXT("shore"),FMath::Abs(Walk.Location.X-1660.)<75. && !Tale.BedSite);
        if(Frame==232)Measure(TEXT("lane"),FMath::Abs(Walk.Location.X-624.)<75. && !Tale.BedSite);
        if(Frame==501)Measure(TEXT("market"),FMath::Abs(Walk.Location.X+2876.)<75. && !Tale.BedSite);
        if(Frame==630)Measure(TEXT("home"),Tale.BedSite==1 && !AtBed && !SaveError);
        if(Frame!=EndFrame)return;
        const FString Base=FPaths::ProjectSavedDir()/FString::Printf(TEXT("WitnessShore-%u"),FPlatformProcess::GetCurrentProcessId());
        bool Saved=false;
        if(ShoreRecording && Device)
        {
            float Channels=0,Rate=0;
            const auto& PCM=Device->StopRecording(nullptr,Channels,Rate);
            ShoreRecording=false;
            ShoreCheckTrace+=FString::Printf(TEXT("\nrate=%d channels=%d samples=%d frames=%d"),
                int(Rate),int(Channels),int(PCM.Num()),EndFrame-StartFrame);
            if(Channels>0 && Rate>0 && PCM.Num()>0)
                Saved=FFileHelper::SaveArrayToFile(TArrayView64<const uint8>(reinterpret_cast<const uint8*>(PCM.GetData()),
                    int64(PCM.Num())*sizeof(float)),*(Base+TEXT(".f32")));
        }
        if(!Saved)ShoreCheckErrors+=TEXT("offline-mix ");
        const FString Result=FString::Printf(TEXT("%s failures=%s%s"),ShoreCheckErrors.IsEmpty()?TEXT("PASS"):TEXT("FAIL"),
            ShoreCheckErrors.IsEmpty()?TEXT("none"):*ShoreCheckErrors,*ShoreCheckTrace);
        FFileHelper::SaveStringToFile(Result,*(Base+TEXT(".qa")));
        FPlatformMisc::RequestExit(false);
    }
