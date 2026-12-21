// Save-isolated, fixed-step input check. No desktop input or live player.
    FDelegateHandle HeroCheckHandle;
    int HeroCheckFrame=0,HeroCheckSide=0,HeroCheckMinute=-1,HeroCheckLines=0,HeroCheckMemory=-1;
    FVector HeroCheckStart=FVector::ZeroVector;
    FString HeroCheckErrors,HeroCheckTrace;
    void CheckCookedHero(UWorld* World,ELevelTick,float)
    {
        if(!Test || !Survey || !StreetPreview || Streaming || World!=Active.Get() || !Campaign || HeroCheckFrame>=788)return;
        APlayerController* PC=World->GetFirstPlayerController();
        if(!PC || !PC->GetPawn() || !PC->IsLocalController())return;
        const int Frame=++HeroCheckFrame;
        if(Frame==4)Travel(PC,{235,357,135},0);
        if(Frame==507)PC->SetControlRotation(FRotator(0,-90,0));
        if(Frame==524)Travel(PC,{310,0,135},0);
        struct FPress {int At; FKey Key; int Frames=1;};
        static const FPress Keys[]={
            {30,EKeys::X},{54,EKeys::U},{78,EKeys::W,24},{130,EKeys::R},
            // Let the dawn crew walk up, exchange three lines and disengage
            // before freezing the clock to read the Street page.
            {432,EKeys::J},{442,EKeys::Six},{479,EKeys::J},
            {489,EKeys::X},{503,EKeys::U},{540,EKeys::X},
            {558,EKeys::V},{588,EKeys::V},{618,EKeys::V},{644,EKeys::W,17},
            // Exercise new starts through the same journal and origin keys as a player.
            {674,EKeys::J},{677,EKeys::LeftShift,5},{679,EKeys::R},{684,EKeys::One},
            {691,EKeys::Two},{697,EKeys::One},{704,EKeys::Two},
            {732,EKeys::J},{735,EKeys::LeftShift,5},{737,EKeys::R},{742,EKeys::One},
            {749,EKeys::Three},{755,EKeys::Two},{762,EKeys::Three}
        };
        for(const auto& Press:Keys)
        {
            if(Frame!=Press.At && Frame!=Press.At+Press.Frames)continue;
            const bool Down=Frame==Press.At;
            PC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),
                Press.Key,Down?IE_Pressed:IE_Released,Down?1.f:0.f,false,FPlatformTime::Cycles64()));
        }
        const bool Visible=Hero.Body.IsValid() && !Hero.Body->IsHidden();
        auto Inspect=[&](const TCHAR* Name,bool OK){
            if(!OK){HeroCheckErrors+=Name;HeroCheckErrors+=TEXT(" ");}
            HeroCheckTrace+=FString::Printf(TEXT("\n%d %s %s xyz=%.1f,%.1f,%.1f mode=%d side=%d arm=%.1f body=%d visible=%d wall=%d low=%d crouch=%.2f beat=%d heard=%d"),
                Frame,Name,OK?TEXT("ok"):TEXT("FAIL"),Walk.Location.X,Walk.Location.Y,Walk.Location.Z,
                int(Hero.Mode),int(Hero.Side),double(Hero.Length),int(Hero.Body.IsValid()),int(Visible),
                int(AtCover()),int(LowProfile()),double(Hero.Crouch),Pairs[0].Beat.Phase,Tale.Street.Result[0]);
        };
        if(SaveError && !HeroCheckErrors.Contains(TEXT("save")))Inspect(TEXT("save"),false);
        if(AtCover() && StreetEar.Focus && HeardPair==0 && HeardLine>=0 && HeardLine<=2)HeroCheckLines|=1<<HeardLine;
        if(Frame==26)Inspect(TEXT("portrait"),PlayerPortrait.Skull.IsValid() && PlayerPortrait.Curls.IsValid() &&
            PlayerPortrait.Face.Parts.Num()==4 && PlayerPortrait.Face.Grooms.Num()==2 && Hero.Skirt.IsValid() &&
            Hero.Skirt->GetNumSections()==1 && Hero.Skirt->GetMaterial(0));
        if(Frame==26)Inspect(TEXT("follow"),Visible && Hero.Mode==0 && Hero.Length>40 && !AtCover());
        if(Frame==50)Inspect(TEXT("brace"),AtCover() && !LowProfile());
        if(Frame==76)
        {
            Inspect(TEXT("crouch"),AtCover() && LowProfile() && Hero.Crouch>.8);
            HeroCheckStart=Walk.Location;
        }
        if(Frame==119)
        {
            Inspect(TEXT("slide"),AtCover() && LowProfile() && Walk.Location.X>HeroCheckStart.X+10 &&
                FMath::Abs(Walk.Location.Y-HeroCheckStart.Y)<35);
            HeroCheckSide=Hero.Side;
        }
        if(Frame==155)Inspect(TEXT("swap"),AtCover() && Hero.Side==-HeroCheckSide && HeroCheckSide!=0);
        if(Frame==430)Inspect(TEXT("listen"),HeroCheckLines==7 && AtCover() && SpokeTo<0 &&
            !Pairs[0].Beat.Answer && Tale.Street.Result[0]==Banks::FStreetMemory::Heard && !Tale.Atlas.Known(72));
        if(Frame==447)HeroCheckMinute=Tale.Minute;
        if(Frame==475)
        {
            Inspect(TEXT("journal"),Walk.Journal && Spread==5 && Tale.Minute==HeroCheckMinute);
            // Test the actual campaign extension on a scratch record only.
            TArray<int> Fields;
            Banks::WriteCampaign(Tale,Valley,Fisher,[&](int V){Fields.Add(V);});
            Banks::FStory Saved;
            Banks::FValley Region;
            Banks::FFisher Family;
            HeroCheckMemory=Tale.Street.Result[0];
            Inspect(TEXT("memory"),Banks::ReadCampaign(Saved,Region,Family,Fields.Num(),[&](int I){return Fields[I];}) &&
                Saved.Street.Result[0]==Banks::FStreetMemory::Heard && Saved.Street.Same(Tale.Street));
        }
        if(Frame==487)Inspect(TEXT("resume"),!Walk.Journal && AtCover() && LowProfile());
        if(Frame==501)Inspect(TEXT("release"),!AtCover() && LowProfile());
        if(Frame==522)Inspect(TEXT("stand"),!AtCover() && !LowProfile() && Hero.Crouch<.2);
        if(Frame==522)Inspect(TEXT("wall-camera"),Hero.Length<82. && Hero.LastCamera.Y<452.);
        if(Frame==555)Inspect(TEXT("open-ground"),!AtCover() && !LowProfile());
        if(Frame==555)Inspect(TEXT("camera-recovery"),Hero.Length>290. && Visible);
        if(Frame==584)Inspect(TEXT("shoulder"),Visible && Hero.Mode==1 && Hero.Length>40);
        if(Frame==614)Inspect(TEXT("first"),Hero.Mode==2 && !Visible);
        if(Frame==642)
        {
            Inspect(TEXT("third"),Visible && Hero.Mode==0 && Hero.Length>40);
            HeroCheckStart=Walk.Location;
        }
        if(Frame==672)Inspect(TEXT("walk"),Visible && Walk.Location.X>HeroCheckStart.X+30 && !AtCover() && !LowProfile());
        if(Frame==727 || Frame==788)
        {
            const int Begin=Frame==727?2:3;
            Inspect(Begin==2?TEXT("student"):TEXT("recruit"),Tale.Route==Banks::StartingRoute(Begin) &&
                Hero.Origin==Begin && PlayerPortrait.Origin==Begin && PlayerPortrait.Curls.IsValid() &&
                Hero.Torso.IsValid() && Hero.Skirt.IsValid() && Hero.Feet[0].IsValid() && Hero.Pack.IsValid() &&
                Tale.Street.Result[0]==Banks::FStreetMemory::Unknown && Visible);
        }
        if(Frame==788)
        {
            const FString Result=FString::Printf(TEXT("%s lines=%d heard=%d mode=%d failures=%s%s"),
                HeroCheckErrors.IsEmpty()?TEXT("PASS"):TEXT("FAIL"),HeroCheckLines,HeroCheckMemory,int(Hero.Mode),
                HeroCheckErrors.IsEmpty()?TEXT("none"):*HeroCheckErrors,*HeroCheckTrace);
            FFileHelper::SaveStringToFile(Result,*(FPaths::ProjectSavedDir()/
                FString::Printf(TEXT("WitnessHero-%u.qa"),FPlatformProcess::GetCurrentProcessId())));
            FPlatformMisc::RequestExit(false);
        }
    }
