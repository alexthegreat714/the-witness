// Bounded offline smoke test for the cooked game. Requires all three
// existing save-isolation flags. Only the local game controller gets input.
// Do not use console commands, arbitrary paths, or desktop input.
    FDelegateHandle CookedCheckHandle;
    int CookedFrame=0,BookMinute=-1;
    bool CheckError=false;
    void CheckCookedLife(UWorld* World,ELevelTick,float)
    {
        if(!Test || !Survey || Streaming || World!=Active.Get() || !Campaign || CookedFrame>735)return;
        APlayerController* PC=World->GetFirstPlayerController();
        if(!PC || !PC->GetPawn() || !PC->IsLocalController())return;
        const int Frame=++CookedFrame;
        const auto& T=Tale.Traits;
        struct FTap {int At; FKey Key;};
        static const FTap Keys[]={
            {18,EKeys::G},{28,EKeys::Two},{38,EKeys::J},{49,EKeys::Five},{135,EKeys::J},
            {145,EKeys::M},{155,EKeys::Nine},{165,EKeys::E},{172,EKeys::E},
            {185,EKeys::P},{308,EKeys::E},{318,EKeys::Two},
            {330,EKeys::P},{447,EKeys::E},{457,EKeys::One},
            {469,EKeys::P},{581,EKeys::E},{591,EKeys::Three},
            {603,EKeys::U},{724,EKeys::E}
        };
        for(const auto& Tap:Keys)
        {
            if(Frame!=Tap.At && Frame!=Tap.At+1)continue;
            const bool Down=Frame==Tap.At;
            PC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),
                Tap.Key,Down?IE_Pressed:IE_Released,Down?1.f:0.f,false,FPlatformTime::Cycles64()));
        }
        if(Frame==54)BookMinute=Tale.Minute;
        if(Frame==130)CheckError|=!Walk.Journal || Spread!=4 || BookMinute!=Tale.Minute ||
            Tale.Coins!=3 || T.Health!=53 || T.Strength!=55 || !Tale.Atlas.Known(132) || !Pen.IsValid();
        if(Frame==182)CheckError|=!T.InCourt || !TempleBuilt() || !Tale.Atlas.Known(142);
        if(Frame==325)CheckError|=T.StudyStep!=1;
        if(Frame==465)CheckError|=T.StudyStep!=2;
        if(Frame==600)CheckError|=T.Lessons!=1 || T.Intelligence!=60 || !Tale.Atlas.Known(143);
        CheckError|=SaveError;
        if(Frame==735)
        {
            const bool Passed=!CheckError && !T.InCourt && !TempleBuilt() && Tale.Day==8 &&
                T.Lessons==1 && T.Intelligence==60 && Tale.Coins==3;
            const FString Result=FString::Printf(TEXT("%s day=%d coins=%d study=%d intelligence=%d court=%d"),
                Passed?TEXT("PASS"):TEXT("FAIL"),Tale.Day,Tale.Coins,T.Lessons,T.Intelligence,T.InCourt);
            FFileHelper::SaveStringToFile(Result,*(FPaths::ProjectSavedDir()/
                FString::Printf(TEXT("WitnessLife-%u.qa"),FPlatformProcess::GetCurrentProcessId())));
            FPlatformMisc::RequestExit(false);
        }
    }
