// A reservation belongs to a place, never to the player's view target.
// Advancing a beat, hearing a line, and accepting a prompt are independent.
    using FBeat=Banks::FStreetBeat;
    struct FStreetPair
    {
        FBeat Beat;
        FVisit Feet[2];
        FVector Mark[2],Home[2];
        double AtWork[2]={};
        float FrameDebt=0;
        bool Visible=false;
    };
    FStreetPair Pairs[Banks::StreetCount];
    TArray<TWeakObjectPtr<AStaticMeshActor>> StreetBodies[Banks::StreetCount*2];
    float StreetTime=0,SecondLeft=1,NextVisit[7]={},StreetHint=0;
    int ClosestPair=-1,HeardPair=-1,HeardLine=-1,SpokeTo=-1,HintId=-1;
    bool StreetPreview=false,TraceTurns=false;
    static FVector StreetCenter(int I)
    {
        const auto& Site=Banks::StreetSites[I];
        return FVector(Site.X,Site.Y+(Site.Region?West::South:0.),Site.Region==3?680.:0.);
    }
    static int PairModel(int I,int Side)
    {
        const auto& Site=Banks::StreetSites[I];
        return Side?Site.ModelB:Site.ModelA;
    }
    static double PairScale(int I,int Side)
    {
        if(I==9 || (I==3 && !Side))return Side?.71:.75;
        return .92+.023*((I*3+Side)%5);
    }
    void StreetShow(int I,bool Show)
    {
        auto& P=Pairs[I];
        if(P.Visible==Show)return;
        for(int Side=0;Side<2;++Side)
        {
            StandDown(StreetBase+2*I+Side,Show);
            for(auto& Part:StreetBodies[2*I+Side])if(Part.IsValid())Part->SetActorHiddenInGame(!Show);
        }
        P.Visible=Show;
    }
    void PauseStreet()
    {
        StopStreet();
        StreetEar={};HeardPair=HeardLine=ClosestPair=-1;
    }
    void ResetStreet()
    {
        PauseStreet();
        for(int I=0;I<Banks::StreetCount;I++){StreetShow(I,false);Pairs[I]=FStreetPair{};}
        for(float& Wait:NextVisit)Wait=0;
        SpokeTo=HintId=-1;
        StreetTime=StreetHint=0;SecondLeft=1;
    }
    void PrepareStreet()
    {
        StreetPreview=Survey && FParse::Param(FCommandLine::Get(),TEXT("StreetPreview"));
        TraceTurns=StreetPreview && FParse::Param(FCommandLine::Get(),TEXT("TurnTrace"));
        for(auto& Parts:StreetBodies)Parts.Reset();
        // The original pier cast already has the fitted heads. Copy the fitted
        // sections lazily, never spawn a second pawn, camera, or input receiver.
    }
    void DressPair(int I)
    {
        for(int Side=0;Side<2;++Side)
        {
            auto& Parts=StreetBodies[2*I+Side];
            if(!Parts.IsEmpty())continue;
            for(auto& Person:Cast[PairModel(I,Side)])if(Person.IsValid())
            {
                auto* Source=CastChecked<AStaticMeshActor>(Person.Get())->GetStaticMeshComponent();
                auto* Other=Active->SpawnActor<AStaticMeshActor>();
                if(!Other)continue;
                Other->SetActorHiddenInGame(true);
                auto* C=Other->GetStaticMeshComponent();
                C->SetMobility(EComponentMobility::Movable);
                C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                C->SetStaticMesh(Source->GetStaticMesh());
                for(int Slot=0;Slot<Source->GetNumMaterials();++Slot)C->SetMaterial(Slot,Source->GetMaterial(Slot));
                C->SetBoundsScale(1.42f);
                TrimDetail(C);
                C->SetAffectDistanceFieldLighting(false);
                Other->SetActorScale3D(FVector(PairScale(I,Side)));
                Parts.Add(Other);
            }
            FitSteps(Parts);
        }
    }
    void OpenStreet(int I)
    {
        const auto& Site=Banks::StreetSites[I];
        FStreetPair& P=Pairs[I];
        P.Beat.Start();
        const FVector Mid=StreetCenter(I);
        const bool Gate=Site.Region==2;
        // In the west gate opening, stand obliquely across the threshold.
        // Both speakers should be visible down the road toward the harbor.
        const FVector Axis=Gate?FVector(0,1,0):I==0?FVector(.80,-.60,0):
            I==11?FVector(.61,-.7924,0):FVector(1,0,0);
        for(int Side=0;Side<2;++Side)
        {
            auto& V=P.Feet[Side];V=FVisit{};
            double Sign=Side?-1.:1.;
            P.Mark[Side]=Mid+Axis*Sign*(I==9?55.:76.);
            P.Home[Side]=P.Mark[Side]+(Gate?FVector(47,Sign*224,0):FVector(Sign*(Side?216:147),Site.Y>0?-67:65,0));
            if(I==0)P.Home[Side]=Side?FVector(778,137,0):FVector(1250,199,0);
            if(I==11 && Side)P.Home[Side]=FVector(-5482,-104,0);
            V.Position=P.Home[Side];
            V.Heading=(P.Mark[Side]-V.Position).Rotation().Yaw*UE_DOUBLE_PI/180.;
            V.Pivot.Reset(V.Heading);
        }
        if(Test)UE_LOG(LogTemp,Display,TEXT("STREET_OPEN id=%d"),I);
    }
    bool StreetFree(bool ListeningOnly=false)const
    {
        return Panel==EPanel::Outside && !FishPanel && !Walk.Journal && !Walk.Weaving && Job<0 &&
            !Counter.Working && !Lake.Aboard && !Supporting() && (ListeningOnly || !Walk.Hide) && (!Tale.Bank || Valley.Area) &&
            !AtArbel() && !Fisher.InCity() && Walk.Remaining<=0 && ArrivalCover<=0;
    }
    bool StreetAddressed(const FVector& Place)const
    {
        if(FVector::DistSquared2D(Place,Walk.Location)>365.*365.)return false;
        const auto* Goal=Target();
        return Panel==EPanel::Trade?Trade>=0 && FVector::DistSquared2D(Place,West::Feet(Trade))<110.*110.:
            Goal && (FishPanel || Panel==EPanel::Choice || Walk.Remaining>0) &&
            FVector::DistSquared2D(Place,Goal->Where)<180.*180.;
    }
    void WatchStreet(const FVector& Place,int Index,double& Facing)const
    {
        // A raised voice catches a few bystanders for a beat. Avoid a chorus
        // of heads all pivoting at once, or tracking the player walking by.
        if(HeardPair<0 || HeardLine<0 || InConversation() || (Index+HeardPair)%3==1)return;
        const auto& P=Pairs[HeardPair];
        const float Delay=.21f+.12f*(Index%5);
        if(P.Beat.Age<Delay || P.Beat.Age>Delay+1.36f)return;
        const FVector Delta=P.Feet[HeardLine%2].Position-Place;
        if(Delta.SizeSquared2D()>530.*530.)return;
        const auto Look=FMath::Atan2(Delta.Y,Delta.X);
        Facing+=FMath::Clamp(FMath::UnwindRadians(Look-Facing),-1.1,1.1);
    }
    void MovePair(int I,int Side,float Dt,double Distance,double Sec)
    {
        auto& P=Pairs[I];auto& V=P.Feet[Side];auto& Beat=P.Beat;
        const int Model=PairModel(I,Side),Member=2*I+Side;
        const bool Returning=Beat.Phase>=FBeat::Departure;
        const bool Walking=Returning || Beat.Phase==FBeat::Approach;
        const FVector Dest=Returning?P.Home[Side]:P.Mark[Side];
        const FVector Delta=Dest-V.Position;
        const double Gap=Delta.Size2D();
        const bool Going=Walking && Gap>1 && Beat.Age>(Returning?.22+Side*.58:Side*.24);
        FVector Toward=P.Feet[1-Side].Position-V.Position;
        const bool WithPlayer=Beat.Joined && !Returning && Distance<430;
        if(WithPlayer)Toward=Walk.Location-V.Position;
        const bool Settling=Returning && Gap<=1.;
        if(Settling)
        {
            P.AtWork[Side]+=Dt;
            Toward=P.Mark[Side]-V.Position;
        }
        if(Going || (Beat.Phase==FBeat::Approach && Beat.Age<0))Toward=Delta;
        double Pace=(89.+(I*11+Side*7)%29)*(I==10?.73:1.);
        FVector Aim=Toward.GetSafeNormal2D();
        // Yield a shoulder of the lane to a passing traveler.
        const FVector Player=Walk.Location-V.Position;
        if(Going && Player.Size2D()<100. && Player.Dot(Aim)>0 && Gap>65 && V.Blocked<1.6)
        {
            const FVector Across(-Aim.Y,Aim.X,0.);
            if(!V.Offset)V.Offset=Player.Dot(Across)>0?-1.:1.;
            V.Blocked+=Dt;
            Aim=(Aim*.55+Across*V.Offset).GetSafeNormal2D();
        }
        // The open stance belongs to the aim. Adding it after locomotion
        // made both speakers snap at the start and end of the exchange.
        const double TurnOut=WithPlayer || Going || Gap>1.?0.:
            (Side?-1.:1.)*(Banks::StreetSites[I].Y>0?.26:-.26);
        const bool PauseAtWork=Settling && P.AtWork[Side]<.78+1.03*FResidentTurn::Vary(Member,66);
        const double GoalYaw=(!Going && Returning && (Gap>1. || PauseAtWork))?V.Heading:
            Aim.IsNearlyZero()?V.Heading:FMath::Atan2(Aim.Y,Aim.X)+TurnOut;
        V.Pivot.Advance(StreetBase+Member,GoalYaw,Dt,Going);
        const double Turned=FMath::UnwindRadians(V.Pivot.Yaw-V.Heading);
        V.Heading=V.Pivot.Yaw;
        const double Turn=FMath::UnwindRadians(GoalYaw-V.Heading);
        const double Desired=Going?FMath::Min(Pace,FMath::Sqrt(420.*Gap))*FMath::Clamp(1.-FMath::Abs(Turn)*.63,0.,1.):0.;
        V.Speed+=FMath::Clamp(Desired-V.Speed,-Dt*330.,Dt*242.);
        const double Stride=Going?FMath::Min(Gap,V.Speed*Dt)*FMath::Clamp((1.33-FMath::Abs(Turn))/.65,0.,1.):0.;
        V.Travel+=Stride;
        V.Position+=Stride*Aim;
        V.Blend+=(V.Speed/Pace-V.Blend)*(1.-FMath::Exp(-9.*Dt));
        V.Size=PairScale(I,Side);
        V.Gait(Stride*FMath::Cos(Turn),Stride*FMath::Sin(Turn),Turned,Dt);
        if(!P.Visible)return;
        const auto& Source=Shore::Bodies[Model];
        FVector Feet=V.Position;
        if(!Banks::StreetSites[I].Region)
            Feet.Z=(Feet.X<1200.?LaneFloor(Feet.X,Feet.Y):StreetHeight(Feet.X,Feet.Y))-BakedGround(Source.Feet)*PairScale(I,Side);
        const int Line=Beat.Line();
        const bool Speaks=Line>=0 && Side==Line%2 && Beat.Age<StreetDuration(I,Line);
        float Pose[14]={};
        float Stress=Speaks?StreetPose(I,Line,Beat.Age,Pose):0;
        double Yaw=V.Heading;
        FQuat Leaning=FQuat::Identity;
        MerchantStride(StreetBase-PierCount+Member,Sec,Dt,Feet,Yaw,Leaning,&V.Pivot);
        if(TraceTurns && I==0 && Returning)
            UE_LOG(LogTemp,Display,TEXT("TURN side=%d sec=%.4f yaw=%.4f head=%.4f ribs=%.4f feet=%.2f,%.2f speed=%.2f"),
                Side,Sec,V.Heading,V.Pivot.Head,V.Pivot.Ribs,V.Pivot.Left,V.Pivot.Right,V.Speed);
        if(!Going && Beat.Phase>=FBeat::Opening && Beat.Phase<=FBeat::Ending)
        {
            // Open the shoulders a little toward the aisle. A listener nods
            // after a line, rather than mimicking each syllable.
            auto& Motion=Moves[StreetBase+Member];
            if(Speaks || WithPlayer)
            {
                Motion.AimYaw=-TurnOut*.6;
                Motion.AimPitch=WithPlayer?.025:-.06;
                Motion.NextLook=Sec+.32;
            }
            const double Nod=(!Speaks && Beat.Phase==FBeat::Pause)?MarketBeat(Beat.Age,.07,.30,.38,.71):0.;
            Leaning=FQuat(FVector(-FMath::Sin(Yaw),FMath::Cos(Yaw),0.),.035*Nod+.023*Stress)*Leaning;
        }
        auto& Parts=StreetBodies[Member];
        Footfall(Parts,V,Model);
        if(Distance<4000.)PerformResident(Parts,StreetBase+Member,Model,Sec,Dt,V.Blend,Speaks,Stress,
            false,Speaks && Distance<1500.?I:-1,Line,Beat.Age);
        const FQuat Q=Leaning*FQuat(FVector::UpVector,Yaw-Source.Heading);
        FVector Base=Feet+PlantOffset(V,Yaw)*PairScale(I,Side)-Q.RotateVector(Source.Feet*PairScale(I,Side));
        FVector Ground=V.Position;
        if(!Banks::StreetSites[I].Region)Ground.Z=Ground.X<1200.?LaneFloor(Ground.X,Ground.Y):StreetHeight(Ground.X,Ground.Y);
        if(StandIn(Parts,StreetBase+Member,Ground,Yaw,Dt))return;
        const bool Seen=Watched(Parts);
        for(auto& Part:Parts)if(Part.IsValid())Settle(Part.Get(),Base,Q,Seen);
    }
    FVector StreetMouth(int I,int Side)const
    {
        FVector Mouth=Pairs[I].Feet[Side].Position;
        if(!Banks::StreetSites[I].Region)Mouth.Z=StreetHeight(Mouth.X,Mouth.Y);
        Mouth.Z+=151.*PairScale(I,Side);
        return Mouth;
    }
    static bool VoicePath(UWorld* World,APawn* Pawn,const FVector& Ear,const FVector& Mouth)
    {
        // Use the listener's ear, never the orbit camera. Sound can bend a
        // short way around a jamb or over low cover. Both legs must be air.
        const FCollisionQueryParams Query(NAME_None,true,Pawn);
        auto Clear=[&](const FVector& From,const FVector& To){
            return !World->LineTraceTestByChannel(From,To,ECC_Visibility,Query);
        };
        if(Clear(Ear,Mouth))return true;
        const FVector Across=(Mouth-Ear).GetSafeNormal2D();
        const FVector Side(-Across.Y*78.,Across.X*78.,0.);
        for(const FVector& Offset:{Side,-Side,FVector(0,0,68.)})
            if(Clear(Ear,Ear+Offset) && Clear(Ear+Offset,Mouth))return true;
        return false;
    }
    void StreetTick(UWorld* World,APlayerController* PC,float Dt)
    {
        const FVector Ear=PlayerEar();
        if(StreetPreview)
        {
            UE_LOG(LogTemp,Display,TEXT("STREET_EAR xyz=%.1f,%.1f,%.1f yaw=%.1f"),Ear.X,Ear.Y,Ear.Z,PC->GetControlRotation().Yaw);
        }
        if(Walk.Journal || Panel==EPanel::Map || Panel==EPanel::Again || Panel==EPanel::Given ||
           Panel==EPanel::Byname || Panel==EPanel::Select || Panel==EPanel::Chronicle || Panel==EPanel::Receipts || Panel==EPanel::Finish)
        {
            PauseStreet();
            return;
        }
        const float Step=FMath::Min(.15f,Dt);
        StreetTime+=Step;StreetHint-=Step;
        if((SecondLeft-=Step)<=0){Tale.Street.Second();SecondLeft+=1;}
        ClosestPair=-1;
        int Audible=-1,Line=-1;
        bool Write=false;
        Banks::FStreetEar Chosen;
        FVector Mouth=FVector::ZeroVector;
        // H only hides the interface. The player can still listen and keep a
        // note, without blind Q or number-key prompts while the HUD is hidden.
        const bool Listening=StreetFree(true),Free=Listening && !Walk.Hide;
        const bool Wall=AtCover(),Low=LowProfile();
        const bool Quiet=Listening && !Delivery && SpokeTo<0 && (Wall || Low);
        const FVector Look=FRotator(0.,PC->GetControlRotation().Yaw,0.).Vector();
        const int Region=AtArbel() || Fisher.InCity() || (!Valley.Area && Tale.Bank) || Fisher.Offshore()?-1:Valley.Area;
        for(int I=0;I<Banks::StreetCount;I++)
        {
            const auto& Site=Banks::StreetSites[I];auto& P=Pairs[I];auto& Beat=P.Beat;
            auto& Next=NextVisit[Site.Group];
            const bool Present=Region==Site.Region;
            // A reservation that crosses its closing hour cannot issue a new
            // invitation. Keep any line already spoken and any earned reward.
            const bool Scheduled=Banks::StreetScheduled(Tale,Fisher,I);
            if(!Scheduled && (Beat.Phase<FBeat::Opening || Beat.Phase==FBeat::Home))
            {
                if(Beat.Phase!=FBeat::Rest)
                {
                    if(SpokeTo==I)SpokeTo=-1;
                    if(!Beat.Answer && Beat.Seen){Tale.Street.Pass(I,true,Beat.Interrupted);Write=true;}
                    if(Beat.Phase!=FBeat::Home)Next=StreetTime;
                    StreetShow(I,false);P=FStreetPair{};
                }
                continue;
            }
            if(Beat.Phase==FBeat::Rest || Beat.Phase==FBeat::Home)
            {
                // The player may already be facing the pier on arrival. Stage the
                // crew at their work positions before their first walk begins.
                const bool AtRack=I==0 && Beat.Phase==FBeat::Rest;
                if(!Present || !Banks::StreetOpen(Tale,Fisher,I) || (!AtRack && StreetTime<Site.First) || StreetTime<Next)
                {
                    if(P.Visible)
                    {
                        const double D=FVector::Dist2D(StreetCenter(I),Walk.Location);
                        if(!Present || D>1300.)StreetShow(I,false);
                        else for(int Side=0;Side<2;++Side)MovePair(I,Side,Step,D,World->GetTimeSeconds());
                    }
                    continue;
                }
                Next=StreetTime+60.f;
                OpenStreet(I);
                if(AtRack)Beat.Age=FMath::Min(0.f,StreetTime-Site.First);
            }
            const FVector Mid=StreetCenter(I);
            const double D=Present?FVector::Dist2D(Mid,Walk.Location):1.e6;
            if(D<5100. && !P.Visible)DressPair(I);
            StreetShow(I,D<5100.);
            if(SpokeTo==I && (!Scheduled || !Free || D>435. || Wall))
            {
                Beat.Leave();SpokeTo=-1;
                if(Test)UE_LOG(LogTemp,Display,TEXT("STREET_LEAVE id=%d distance=%.0f"),I,D);
            }
            P.FrameDebt+=Step;
            const float Period=D<1500.?0.f:D<4000.?.065f:D<10000.?.15f:D<30000.?.45f:1.f;
            if(P.FrameDebt<Period)continue;
            // Distant residents retain the same walk and speech clock, with no
            // mesh writes outside the visible strip. Bound travel integration.
            const float Total=P.FrameDebt;P.FrameDebt=0;
            bool Arrived=true;
            for(int Side=0;Side<2;++Side)
            {
                for(float T=Total;T>0;T-=.1f)
                    MovePair(I,Side,FMath::Min(.1f,T),D,World->GetTimeSeconds());
                const auto Dest=Beat.Phase==FBeat::Departure?P.Home[Side]:P.Mark[Side];
                Arrived&=FVector::Dist2D(P.Feet[Side].Position,Dest)<1.5;
            }
            const int Was=Beat.Phase;
            Beat.Tick(Total,Arrived,Beat.Line()<0?0.f:StreetDuration(I,Beat.Line()));
            if(SpokeTo==I && !Beat.Answer && Beat.Phase==FBeat::Ending)
            {
                // The invitation expired. Let the pair finish without a stale choice prompt.
                SpokeTo=-1;Beat.Joined=false;
            }
            if(Test && Was!=Beat.Phase)UE_LOG(LogTemp,Display,TEXT("STREET_PHASE id=%d phase=%d answer=%d distance=%.0f"),I,Beat.Phase,Beat.Answer,D);
            if(Beat.Phase==FBeat::Departure && Was!=Beat.Phase)
            {
                if(SpokeTo==I)SpokeTo=-1;
                if(!Beat.Answer){Tale.Street.Pass(I,Beat.Seen,Beat.Interrupted);Write|=Beat.Seen;}
            }
            if(Beat.Phase==FBeat::Home)
            {
                Next=StreetTime+7.f+I%6;
                if(D>1200.)StreetShow(I,false);
                continue;
            }
            if(Beat.Phase<FBeat::Opening || Beat.Phase>FBeat::Ending)continue;
            if(D>=Banks::FStreetEar::Voices || Lake.Aboard || (SpokeTo>=0 && I!=SpokeTo))continue;
            const auto Aim=(Mid-Walk.Location).GetSafeNormal2D().Dot(Look);
            const auto Speaker=StreetMouth(I,Beat.Line()>0?Beat.Line()%2:0);
            const bool Open=VoicePath(World,PC->GetPawn(),Ear,Speaker);
            if(Scheduled && Free && D<340. && Beat.CanJoin() && (Beat.Joined || (Open && (Aim>.12 || D<145.))))
                ClosestPair=I;
            if(Beat.Line()<0)continue;
            auto Sound=Banks::FStreetEar::Listen(D,Aim,Quiet && Wall,Quiet && Low,Open,HeardPair==I && StreetEar.Focus);
            if(Sound.Rank<Chosen.Rank)
            {
                Chosen=Sound;Audible=I;Line=Beat.Line();Mouth=Speaker;
            }
        }
        if(Test && Chosen.Focus && (!StreetEar.Focus || HeardPair!=Audible))
            UE_LOG(LogTemp,Display,TEXT("STREET_LISTEN id=%d cover=%d low=%d distance=%.0f"),Audible,int(Wall),int(Low),
                FVector::Dist2D(Walk.Location,StreetCenter(Audible)));
        StreetEar=Chosen;
        if(Audible>=0 && StreetEar.Clear && Listening && Pairs[Audible].Beat.Listen(Step,StreetDuration(Audible,Line)))
        {
            // Record the detail immediately. Opening J before they walk away
            // should show the note without affecting their next invitation.
            auto& Result=Tale.Street.Result[Audible];
            if(Result==Banks::FStreetMemory::Unknown)
            {
                Result=Banks::FStreetMemory::Heard;Write=true;
                if(Test)UE_LOG(LogTemp,Display,TEXT("STREET_CLUE id=%d cover=%d"),Audible,int(Wall));
            }
        }
        if(Audible!=HeardPair || Line!=HeardLine)
        {
            HeardPair=Audible;HeardLine=Line;
            if(Line<0)StopStreet();
            else SpeakStreet(Audible,Line,Mouth,Pairs[Audible].Beat.Age);
        }
        else MixStreet();
        if(Write)SaveCamp();
    }
    bool StreetInput(APlayerController* PC)
    {
        if(!StreetFree())return false;
        auto Hit=[&](const FKey& K){return PC->WasInputKeyJustPressed(K);};
        // In cover Q must not address the pair or a shopkeeper behind them.
        // The journal, map and family dialogue have their own input paths.
        if(AtCover() && Hit(EKeys::Q))return true;
        if(SpokeTo>=0)
        {
            auto& Beat=Pairs[SpokeTo].Beat;
            if(Hit(EKeys::BackSpace) || Hit(EKeys::E) || Hit(EKeys::Q))
            {
                Beat.Leave();SpokeTo=-1;
                return !Hit(EKeys::E);
            }
            const int N=Hit(EKeys::One)?1:Hit(EKeys::Two)?2:0;
            if(!N || !Beat.CanJoin())return false;
            if(!Banks::StreetAnswer(Tale,Fisher,SpokeTo,N)){StreetHint=2.f;HintId=SpokeTo;return true;}
            Beat.Answer=N;StreetHint=0;
            if(Test)UE_LOG(LogTemp,Display,TEXT("STREET_ANSWER id=%d answer=%d pawn=%d move=%d look=%d"),
                SpokeTo,N,int(PC->GetViewTarget()==PC->GetPawn()),int(!PC->IsMoveInputIgnored()),int(!PC->IsLookInputIgnored()));
            SaveCamp();return true;
        }
        if(ClosestPair<0 || !Hit(EKeys::Q))return false;
        SpokeTo=ClosestPair;
        Pairs[SpokeTo].Beat.Join();
        // Hearing a pair in passing belongs to street memory only.
        InkMission(72+SpokeTo);
        if(Test)UE_LOG(LogTemp,Display,TEXT("STREET_JOIN id=%d"),SpokeTo);
        return true;
    }
