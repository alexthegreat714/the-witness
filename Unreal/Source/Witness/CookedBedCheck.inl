// Local isolated preview. Replay the route in Tools/ride_home.py using player
// input and the survey walk keys. No position or clock edits in this check.
    FDelegateHandle BedCheckHandle;
    int BedCheckFrame=0,BedCheckMinute=0;
    bool BedCheckBraked=false;
    FString BedCheckErrors,BedCheckTrace;
    void CheckCookedBed(UWorld* World,ELevelTick,float)
    {
        constexpr int EndFrame=987;
        if(!Test || !Survey || Streaming || World!=Active.Get() || !Campaign || BedCheckFrame>=EndFrame)return;
        APlayerController* PC=World->GetFirstPlayerController();
        if(!PC || !PC->GetPawn() || !PC->IsLocalController())return;
        const int Tick=++BedCheckFrame;
        // Leave ample travel time for the shipping player's shorter ticks.
        // Stop by the house using actual distance, then resume the same inputs.
        const int Frame=Tick>294?Tick-60:FMath::Min(Tick,233);
        auto Inspect=[&](const TCHAR* Name,bool OK){
            if(!OK){BedCheckErrors+=Name;BedCheckErrors+=TEXT(" ");}
            BedCheckTrace+=FString::Printf(TEXT("\n%d %s %s x=%.0f rider=%d room=%d bed=%d choice=%d book=%d minute=%d sleeps=%d"),
                Frame,Name,OK?TEXT("ok"):TEXT("FAIL"),Walk.Location.X,int(Riding),Tale.BedSite,int(AtBed),WakeChoice,
                int(Walk.Journal),Tale.Minute,Tale.Sleeps);
        };
        struct FTap {int At; FKey Key;};
        static const FTap Keys[]={
            {18,EKeys::J},{24,EKeys::Y},{28,EKeys::Six},{38,EKeys::E},{44,EKeys::T},{51,EKeys::J},
            {58,EKeys::T},{70,EKeys::Y},{128,EKeys::J},{137,EKeys::Y},{145,EKeys::Three},
            {149,EKeys::E},{160,EKeys::J},{251,EKeys::E},{262,EKeys::Y},{276,EKeys::P},{331,EKeys::E},
            {360,EKeys::E},{375,EKeys::P},{449,EKeys::E},{462,EKeys::Six},{498,EKeys::J},{511,EKeys::Three},
            {517,EKeys::E},{525,EKeys::J},{537,EKeys::E},{552,EKeys::Six},{571,EKeys::Right},{586,EKeys::Left},
            {613,EKeys::E},{758,EKeys::E},{768,EKeys::Six},{775,EKeys::M},{785,EKeys::E},{797,EKeys::M},
            {809,EKeys::U},{895,EKeys::E}};
        auto Input=[&](FKey Key,bool Down){
            PC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),
                Key,Down?IE_Pressed:IE_Released,Down?1.f:0.f,false,FPlatformTime::Cycles64()));
        };
        if(Tick==92)Input(EKeys::W,true);
        if(Tick>160 && !BedCheckBraked && (Walk.Location.X<=Lodging().Step.X+123. || Tick==294))
        {
            Input(EKeys::W,false);
            BedCheckBraked=true;
        }
        for(const auto& Tap:Keys)
            if(Frame==Tap.At || Frame==Tap.At+1)Input(Tap.Key,Frame==Tap.At);
        if(Frame==48)Inspect(TEXT("book-at-shore"),Walk.Journal && !Riding && !TrackHome && !Tale.Sleeps);
        if(Frame==85)Inspect(TEXT("mount"),Riding && TrackHome && Walk.Location.X>600);
        if(Frame==85 || Frame==112 || Frame==259 || Frame==273)
        {
#include "MarketJoints.inl"
            const bool Mounted=Frame!=273;
            bool Fit=Hero.Body.IsValid() && Hero.InSaddle==Mounted && Riding==Mounted;
            if(Mounted)
            {
                Inspect(TEXT("donkey-coat-and-reins"),DonkeyCoat.IsValid() && DonkeyCoat->GetNumSections()>0 &&
                    DonkeyLines.IsValid() && DonkeyLines->GetNumSections()>0 && DonkeyLines->IsVisible());
                Fit=Fit && FVector::Dist(Hero.Body->GetActorLocation(),DonkeySeat())<1.;
            }
            for(int I=0;I<2;++I)
            {
                auto* Mesh=Mounted?Hero.ReinHands[I].Get():Hero.OpenHands[I].Get();
                Fit=Fit && Hero.Forearms[I].IsValid() && Mesh && Hero.Forearms[I]->GetStaticMesh()==Mesh &&
                    Hero.Thighs[I].IsValid() && Hero.Thighs[I]->IsVisible()!=Mounted;
                if(!Mounted || !Fit)continue;
                if(!Hero.Hands[I].IsValid() || !Hero.Shins[I].IsValid()){Fit=false;continue;}
                const FVector Palm=Hero.Hands[I]->GetComponentTransform().TransformPosition(MarketHands[4][I]);
                const FVector Knee=Hero.Thighs[I]->GetRelativeLocation(),Heel=Hero.Shins[I]->GetRelativeLocation();
                const int Sign=I?1:-1;
                Fit=FVector::Dist(Palm,DonkeyRein(Sign))<1. && FMath::Abs(Knee.Y*Sign-32.25)<1. &&
                    FMath::Abs(Heel.Y*Sign-25.4)<1.5 && Knee.Z-Heel.Z>34. && FMath::Abs(FVector::Dist(Knee,Heel)-41.)<.1;
            }
            Inspect(Mounted?TEXT("saddle-legs-grip"):TEXT("walking-pose-restored"),Fit);
        }
        if(Frame==155)Inspect(TEXT("book-mounted"),Riding && Walk.Journal && !Tale.BedSite && !Tale.Sleeps);
        if(Frame==259)Inspect(TEXT("ride"),Riding && !Tale.BedSite && BedCheckBraked &&
            FMath::Abs(Walk.Location.X-Lodging().Step.X)<90. && RideSpeed==0.);
        if(Frame==273)Inspect(TEXT("dismount"),!Riding && !Tale.BedSite);
        if(Frame==370)Inspect(TEXT("across-room"),Tale.BedSite==1 && !AtBed && !Doze && !Tale.Sleeps);
        if(Frame==480)
        {
            Inspect(TEXT("bedside"),AtBed && BedsideCam.IsValid() && !Walk.Journal && WakeChoice==6);
            BedCheckMinute=Tale.Minute;
        }
        if(Frame==522)Inspect(TEXT("journal-cancel"),!AtBed && !Doze && Walk.Journal && !Tale.Sleeps &&
            !BedsideCam.IsValid() && Tale.Minute==BedCheckMinute);
        if(Frame==581)Inspect(TEXT("arrow"),AtBed && WakeChoice==7);
        if(Frame==599)Inspect(TEXT("selection"),AtBed && WakeChoice==6 && !Walk.Journal && !Tale.Sleeps);
        if(Frame==661)Inspect(TEXT("sleep"),Doze>0 && Tale.Sleeps==1 && Tale.Minute==1260);
        if(Frame==731)Inspect(TEXT("awake"),!AtBed && !Doze && Tale.Sleeps==1 && Tale.BedSite==1);
        if(Frame==772)Inspect(TEXT("reopen"),AtBed && !Doze);
        if(Frame==792)Inspect(TEXT("map-cancel"),Panel==EPanel::Map && !AtBed && !Doze && Tale.Sleeps==1);
        if(Tick==EndFrame)
        {
            Inspect(TEXT("outside"),!SaveError && !Tale.BedSite && !Riding && !AtBed && !Doze && Tale.Sleeps==1);
            const FString Result=FString::Printf(TEXT("%s failures=%s%s"),BedCheckErrors.IsEmpty()?TEXT("PASS"):TEXT("FAIL"),
                BedCheckErrors.IsEmpty()?TEXT("none"):*BedCheckErrors,*BedCheckTrace);
            FFileHelper::SaveStringToFile(Result,*(FPaths::ProjectSavedDir()/
                FString::Printf(TEXT("WitnessBed-%u.qa"),FPlatformProcess::GetCurrentProcessId())));
            FPlatformMisc::RequestExit(false);
        }
    }
