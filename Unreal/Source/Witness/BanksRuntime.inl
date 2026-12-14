// Kinneret campaign. Art-test routes and the legacy Landing keep their original files.
    Banks::FStory Tale;
    Banks::FFisher Fisher;
    bool NewFisher=false;
    enum class EPanel { Outside,Select,Given,Byname,Visitor,Choice,Receipts,Chronicle,Finish,Again,Map,Trade };
    Banks::FValley Valley;
    int Visitor=-1;
    bool ChatRead=false;
    int Listener() const
    {
        if(Valley.Area || !Tale.Bank || Tale.Stage==Banks::Water || Baptism>0)return -1;
        int Found=-1; double Score=290.;
        for(int I=0;I<8;I++)if(Tale.Route!=I)
        {
            const auto& V=Banks::People[Banks::Pilgrim[I]];
            const FVector Delta(V.X-Walk.Location.X,V.Y-Walk.Location.Y,0.);
            const double D=Delta.Size();
            if(D<Score && FVector::DotProduct(Delta.GetSafeNormal(),Active->GetFirstPlayerController()->GetControlRotation().Vector())>.35)
            {Score=D;Found=I;}
        }
        return Found;
    }
    EPanel Panel=EPanel::Outside;
    bool Campaign=false,Lock=false,Survey=false,SaveError=false,Driving=false;
    int Spread=0,Job=-1,JobMark=0,LastScene=-1,LastDecision=0,ChosenRoute=0,ChosenName=0;
    bool YoungMode=false;
    float Clock=0,Baptism=0;
    int Signal=0;
    FVector Doorway=FVector::ZeroVector;
    TArray<TWeakObjectPtr<AStaticMeshActor>> Extras[UE_ARRAY_COUNT(Banks::People)];
    TWeakObjectPtr<ADirectionalLight> Sun;
    FRotator Morning=FRotator::ZeroRotator;
    int VisibleTime=-1;
#include "LakeWeather.inl"
    FString Signature(int N,int R,int Style) const
    {
        const FString Suffix=Style==0?(R==0 && NewFisher?TEXT("bar Hanan"):TEXT("bar Yosef")):Style==1?FString(TEXT("of "))+Banks::Towns[R]:FString(Banks::Trades[R]);
        return FString(Banks::Names[N])+TEXT(" ")+Suffix;
    }
    FString Signed()const{return Signature(Tale.Name,Tale.Route,Tale.Style);}
    void CallByName()
    {
        constexpr int PlaceId[]={1,2,1,3,4,5,2,6};
        const int Suffix=Tale.Style==0?(Fisher.Mode?15:0):Tale.Style==1?PlaceId[Tale.Route]:7+Tale.Route;
        const FString Key=FString::Printf(TEXT("Caller_%d_%d"),Tale.Name,Suffix);
        const FString SoundPath=TEXT("/Game/FirstCatch/Banks/Voice/")+Key+TEXT(".")+Key;
        if(auto* Wave=LoadObject<USoundWave>(nullptr,*SoundPath))
        {
            UGameplayStatics::PlaySound2D(Active.Get(),Wave,.74f);
            if(Test)UE_LOG(LogTemp,Display,TEXT("BANKS caller %s"),*Key);
        }
    }
    FString JournalPath()const
    {
        if(!Streaming)return FPaths::ProjectSavedDir()/TEXT("Jordan-v1.txt");
        // Public sessions receive a SHA-256 save slot, never a client-provided path.
        // A missing slot gets a fresh journal and cannot access the former shared save.
        static const FString Slot=[](){
            FString Value;
            FParse::Value(FCommandLine::Get(),TEXT("WitnessSlot="),Value);
            bool ValidSlot=Value.Len()==64;
            for(TCHAR C:Value)if(!FChar::IsHexDigit(C))ValidSlot=false;
            if(!ValidSlot)
                return FGuid::NewGuid().ToString(EGuidFormats::Digits);
            return Value;
        }();
        return FPaths::ProjectSavedDir()/TEXT("SkyPlay")/(TEXT("Guest-")+Slot+TEXT(".txt"));
    }
    bool Restore(const FString& Path,Banks::FStory& S,Banks::FValley* Destination=nullptr,Banks::FFisher* Origin=nullptr)
    {
        FString Raw,Body,Seal;
        if(!FFileHelper::LoadFileToString(Raw,*Path)|| !Raw.Split(TEXT("#"),&Body,&Seal) ||
           Seal!=FString::Printf(TEXT("%08x"),FCrc::StrCrc32(*Body)))return false;
        TArray<FString> Fields;
        Body.ParseIntoArrayWS(Fields);
        int I=0;
        Banks::FStory Read;
        Read.Values([&](int& V){if(Fields.IsValidIndex(I))V=FCString::Atoi(*Fields[I]); ++I;});
        Banks::FValley Region;
        if(I<Fields.Num())Region.Values([&](int& V){if(Fields.IsValidIndex(I))V=FCString::Atoi(*Fields[I]); ++I;});
        Banks::FFisher Family;
        if(I<Fields.Num())Family.Values([&](int& V){if(Fields.IsValidIndex(I))V=FCString::Atoi(*Fields[I]); ++I;});
        if(I!=Fields.Num() || !Read.Valid() || !Region.Valid() || !Family.Valid() ||
            (Family.Mode && Read.Route) || (Region.Area && (Family.Mode==1 || Family.Mode==2)))return false;
        if(Origin)*Origin=Family;
        if(Destination)*Destination=Region;
        S=Read;return true;
    }
    void SaveCamp()
    {
        Walk.Stage=Fisher.Mode?Shore::Finish:Tale.Route?0:FMath::Min(Tale.Stage,Shore::Finish);
        Walk.Knots=Tale.Knots;
        Refresh();
        FString Body;
        Tale.Values([&](int& V){Body+=FString::FromInt(V)+TEXT(" ");});
        Valley.Values([&](int& V){Body+=FString::FromInt(V)+TEXT(" ");});
        Fisher.Values([&](int& V){Body+=FString::FromInt(V)+TEXT(" ");});
        Body+=FString::Printf(TEXT("#%08x"),FCrc::StrCrc32(*Body));
        const FString Path=JournalPath(),Temp=Path+(Test?FString::Printf(TEXT(".qa-%u.tmp"),FPlatformProcess::GetCurrentProcessId()):FString(TEXT(".tmp"))),Prev=Path+TEXT(".bak");
        Banks::FStory Check;
        bool OK=Tale.Valid()&&Valley.Valid()&&FFileHelper::SaveStringToFile(Body,*Temp)&&Restore(Temp,Check);
        if(OK && !Test)
        {
            auto& Files=IFileManager::Get();
            if(Restore(Path,Check))Files.Copy(*Prev,*Path,true);
            OK=Files.Move(*Path,*Temp,true);
        }
        else if(Test)IFileManager::Get().Delete(*Temp);
        SaveError=!OK;
        if(Test && Fisher.Mode)UE_LOG(LogTemp,Display,TEXT("FISHER mode=%d scene=%d watch=%d catch=%d pull=%d kin=%d route=%d save=%d"),Fisher.Mode,Fisher.Scene,Fisher.Watch,Fisher.Catch,Fisher.Pull,KinPage,Fisher.Record[27],int(OK));
        if(Test || SaveError)
            UE_LOG(LogTemp,Display,TEXT("BANKS stage=%d origin=%d page=%d knots=%d debt=%d report=%d save=%d"),Tale.Stage,Tale.Route,Tale.Page,Tale.Knots,Tale.Debt,Tale.Testimony,int(OK));
    }
    const Shore::FStop* Target() const
    {
        if(Valley.Area)return &WestMark;
        if(Fisher.Active())return &NetMark;
        if(Tale.Stage<Banks::Neighbor)return &Shore::Stops[Tale.Stage];
        if(Tale.Stage==Banks::Neighbor)return Banks::Docks;
        if(Tale.Stage<=Banks::Report)return &Banks::Lane[Tale.Stage-Banks::Home];
        if(Tale.Stage==Banks::After)return &Banks::Lane[Tale.Bank?7:6];
        return nullptr;
    }
    bool CloseTo(const Shore::FStop& Point)const{return FVector::Dist2D(Walk.Location,Point.Where)<Point.Reach;}
    void Travel(APlayerController* PC,FVector Where,double Heading)
    {
        PC->GetPawn()->SetActorLocation(Where,false,nullptr,ETeleportType::TeleportPhysics);
        PC->SetControlRotation(FRotator(-4,Heading,0));
        Walk.Location=Where;
    }
#include "Errands.inl"
#include "WestRuntime.inl"
#include "MarketRuntime.inl"
#include "FisherRuntime.inl"
    void ReturnToLand(APlayerController* PC,bool Resume=false)
    {
        if(Fisher.Active()){PlaceFamily(PC,Resume);return;}
        if(Tale.Bank)Travel(PC,{-14300,0,245},180);
        else if(!Tale.Route && Tale.Stage>=Banks::Home && Tale.Stage<=Banks::Gate && Resume)
            Travel(PC,{Target()->Where.X+435,0,148},180);
        else if(Tale.Departed)Travel(PC,{-5260,0,140},0);
        else Travel(PC,Doorway,0);
    }
    void Populate(UWorld* World)
    {
        ResetErrands();
        FillValley(World);
        FindNightProps(World);
        FindMarket(World);
        Sun.Reset();VisibleTime=-1;
        for(TActorIterator<ADirectionalLight> It(World);It;++It)
        {
            Sun=*It;Morning=It->GetActorRotation(); break;
        }
        FindWeather(World);
        for(int I=0;I<UE_ARRAY_COUNT(Banks::People);++I)
        {
            Extras[I].Reset();
            for(const auto& Item:Cast[Banks::People[I].Model])
            {
                if(!Item.IsValid())continue;
                auto* Src=CastChecked<AStaticMeshActor>(Item.Get())->GetStaticMeshComponent();
                auto* Other=World->SpawnActor<AStaticMeshActor>();
                if(!Other)continue;
                UStaticMeshComponent* C=Other->GetStaticMeshComponent();
                C->SetMobility(EComponentMobility::Movable);
                C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                C->SetStaticMesh(Src->GetStaticMesh());
                for(int Slot=0;Slot<Src->GetNumMaterials();++Slot)C->SetMaterial(Slot,Src->GetMaterial(Slot));
                Other->SetActorScale3D(FVector(Banks::People[I].Scale));
                Other->SetActorHiddenInGame(true);
                Extras[I].Add(Other);
            }
            if(I==8||I==12||I==13)FitSteps(Extras[I]);
        }
        FitSteps(Cast[5]);
        FitSteps(Cast[1]);
        for(int M=0;M<4;++M)FitSteps(Merchants[M].Parts[0]);
    }
    void District(UWorld* World,float Dt)
    {
        ValleyTick(World,Dt);
        const double Sec=World->GetTimeSeconds();
        const bool Night=Tale.Minute<360||Tale.Minute>=1080;
        WeatherTick(Dt,Night);
        if(Baptism>0)Baptism=FMath::Max(0.f,Baptism-Dt);
        for(int I=0;I<UE_ARRAY_COUNT(Banks::People);++I)
        {
            const auto& V=Banks::People[I];
            const bool River=V.Duty>=6;
            bool Show=!Valley.Area && River==bool(Tale.Bank) && !Fisher.InCity();
            if(I==Banks::Pilgrim[Tale.Route])Show=false;
            switch(V.Duty)
            {
            case 1: Show&=Tale.Open();break;
            case 2: Show&=!Tale.Allegiance;break;
            case 3: Show&=Fisher.Mode?(!Fisher.Captured && Fisher.Mode==2 && Fisher.Scene<=12):Tale.Stage>=Banks::Home && !Tale.Allegiance;break;
            case 4: Show&=!Night && (I!=10 || Tale.News);break;
            case 5: Show&=(I==9?Tale.Wanted>0:Night || Tale.Minute>=900);break;
            case 7: Show&=Tale.Stage==Banks::Water || Baptism>0;break;
            default:break;
            }
            double X=V.X,Y=V.Y;
            if(Fisher.Mode==2 && Fisher.Scene<=12 && (I==0||I==1||I==11))Show=false;
            if(AtArbel() && I==6){Show=true;X=-5320;Y=298500;}
            const bool Mate=Fisher.Offshore() && (I==2 || I==6);
            if(Fisher.Mode==2 && (Fisher.Scene==8||Fisher.Scene==11) && I==9)
            {
                Show=true;X=PatrolX();Y=135;
            }
            if(Fisher.Mode==2 && Fisher.Scene==20 && I==9)
            {
                Show=true;X=FMath::Min(940.,Attempt*250.-1160.);Y=West::South+19128;
            }
            if(Fisher.Mode==2 && I==3 && Fisher.Scene>=11)
            {
                if(!Supporting())Show=false;
                if(Fisher.Record[8]==2){X=1410;Y=-177;}
            }
            if(V.Duty==7)X-=70.*(1.-Baptism/6.);
            if(V.Duty==4 && I!=8 && I!=12 && Tale.Minute>=900)X-=128.;
            double Z=River?20.+.06*(X+16200.):FMath::Max(0.,-X-3100.)*.018;
            if(AtArbel() && I==6)Z=1700;
            if(V.Duty==7)Z=-34.-132.*FMath::Sin(UE_DOUBLE_PI*Baptism/6.);
            if(Fisher.Mode==4 && Tale.Stage==Banks::Jordan && I==18 && (Fisher.Record[27]==1 || Fisher.Record[27]==2))
            {
                Show=true;
                X=FMath::Clamp(Walk.Location.X+100.,-15440.,-14100.);
                Y=Fisher.Record[27]==1?158.:-158.;Z=20.+.06*(X+16200.);
            }
            const auto& Source=Shore::Bodies[V.Model];
            double Facing=V.Heading;
            if((!River && FVector::Dist2D(Walk.Location,FVector(X,Y,Z))<360. && V.Duty!=3) ||
               (Panel==EPanel::Visitor && I==Banks::Pilgrim[Visitor]))
                Facing=FMath::Atan2(Walk.Location.Y-Y,Walk.Location.X-X);
            FVector Loc(X,Y,Z);
            if(Show && (I==8||I==12||I==13))
            {
                LocalErrand(I,Dt,Loc,Facing);
                Footfall(Extras[I],LaneWalk[I],V.Model);
            }
            FQuat Sway(FVector::RightVector,.013*FMath::Sin(Sec*(1.1+I*.01)+I*1.7));
            if(Show && V.Duty!=3 && !Mate)MerchantStride(I,Sec,Dt,Loc,Facing,Sway);
            const FQuat Turn(FVector::UpVector,Facing-Source.Heading+.034*FMath::Sin(Sec*.72+I));
            FQuat Q=V.Duty==3?FQuat(FVector::RightVector,-1.57)*Turn:Sway*Turn;
            FVector Base=Loc+FVector(0,0,V.Duty==3?58.:0.)-Q.RotateVector(Source.Feet*V.Scale);
            if(Supporting() && (I==3 || (I==2 && Fisher.Record[10]==1)))
            {
                FRotator Ahead=World->GetFirstPlayerController()->GetControlRotation();
                Ahead.Roll=Ahead.Pitch=0;
                const double SwaySide=FMath::Sin(StrideClock*.5);
                const double Load=I==3?1.-Grip:0.;
                const FVector Offset=I==3?FVector(38.+2.*SwaySide,53.+3.*SwaySide,0):FVector(41.,104.+2.*SwaySide,0);
                const FVector Sole=Walk.Location+Ahead.RotateVector(Offset)+FVector(0,0,-96.+1.7*FMath::Abs(SwaySide)-Load*9.);
                const FQuat Bow(FVector::RightVector,I==3?.23+Load*.15+.025*SwaySide:.05);
                Q=Ahead.Quaternion()*Bow*FQuat(FVector::UpVector,-Source.Heading);
                Base=Sole-Q.RotateVector(Source.Feet*V.Scale);
            }
            if(Mate)
            {
                const auto Body=FQuat(FVector::UpVector,Lake.Bearing)*FQuat(FVector::RightVector,-Lake.Pitch.X)*FQuat(FVector::ForwardVector,Lake.Roll.X);
                const FVector Place=I==2?FVector(-136,-17,9):FVector(102,25,8);
                const double LookAt=I==2?-.37:Fisher.Watch==Banks::FFisher::Rescue?-1.86:3.25;
                Q=Body*FQuat(FVector::UpVector,LookAt-Source.Heading+.09*FMath::Sin(Sec*.9+I))*Sway;
                Base=Lake.Pos+Body.RotateVector(Place)-Q.RotateVector(Source.Feet*V.Scale);
            }
            if(Show && (FVector::DistSquared(Loc,Walk.Location)<1600.*1600. || Mate || Supporting()))
                DriveFace(Villagers[I],I,ResidentRole(I),Sec,Dt,false);
            for(auto& P:Extras[I])if(P.IsValid())
            {
                if(P->IsHidden()==Show)P->SetActorHiddenInGame(!Show);
                if(Show)P->SetActorLocationAndRotation(Base,Q,false,nullptr,ETeleportType::TeleportPhysics);
            }
        }
    }
    void BeginBanks(UWorld* World,APlayerController* PC)
    {
        Survey=Test && FParse::Param(FCommandLine::Get(),TEXT("BanksPreview"));
#if WITH_EDITOR
        // Standalone uncooked game sessions can reach the coast during
        // shader compilation. Wait at the initial menu, never during travel.
        if(FApp::CanEverRender() && World->WorldType==EWorldType::Game)
            FAssetCompilingManager::Get().FinishAllCompilation();
#endif
        // The template pawn includes shiny mechanical arms. Suppress the
        // first-person mesh while keeping the character, movement and shadows.
        TInlineComponentArray<USkeletalMeshComponent*> PlayerMeshes;
        PC->GetPawn()->GetComponents(PlayerMeshes);
        for(auto* Mesh:PlayerMeshes)Mesh->SetOwnerNoSee(true);
        ArrivalCover=0.f;SurveyLeg=-1;
        Doorway=PC->GetPawn()->GetActorLocation();
        Valley={};Trade=-1;Travelling=false;
        Fisher={};ResetWatch();NewFisher=false;
        Tale={};Job=-1;Lock=false;SaveError=false;Clock=0;Baptism=0;YoungMode=false;
        Populate(World);
        PreparePerformances();
        Panel=EPanel::Select;
        // A save-isolated film take can start on the morning after the rescue.
        // No gifts or overrides for the negotiations or trail that follow.
        if(Survey && FParse::Param(FCommandLine::Get(),TEXT("MarketPreview")))
        {
            NewFisher=true;Tale.Begin(0,2,0,false);Fisher.Begin(Tale);
            Fisher.Catch=2;Fisher.Side=2;Fisher.Eleazar=1;Fisher.Hanan=-1;
            Fisher.NextWatch(Tale,Banks::FFisher::Carry);Fisher.FinishNight(Tale);
            Travel(PC,{624,0,156},0);SetGoal();Panel=EPanel::Outside;SaveCamp();return;
        }
        if(!Test && (Restore(JournalPath(),Tale,&Valley,&Fisher) || Restore(JournalPath()+TEXT(".bak"),Tale,&Valley,&Fisher)))
        {
            NewFisher=Fisher.Mode!=0;
            if(Valley.Area)VisitWest(PC,Valley.Area,false);
            else ReturnToLand(PC,true);
            Walk.Stage=Fisher.Mode?Shore::Finish:Tale.Route?0:FMath::Min(Tale.Stage,Shore::Finish); Walk.Knots=Tale.Knots;
            Panel=EPanel::Outside;
            if(Tale.Scene()>=0)Panel=EPanel::Chronicle;
            if(Tale.Stage==Banks::Crossing)Panel=EPanel::Choice;
            if(Tale.Stage==Banks::End)Panel=EPanel::Finish;
            if(Valley.Area)Panel=EPanel::Outside;
            Walk.Say(TEXT("JOURNAL"),*FString::Printf(TEXT("Welcome back, %s."),*Signed()));
        }
        Refresh();
    }
#include "BanksActions.inl"
