#include "MarketMotion.inl"
#include "Donkey.inl"
    Banks::FCounter Counter;
    TWeakObjectPtr<ACameraActor> TableCam;
    bool CounterFocused=false;
    // Only tasks that require inspecting an object borrow the lens. The
    // portrait reel is explicitly requested and runs in a save-isolated world.
    bool InspectingCounter()const
    {
        if(!Counter.Working)return false;
        const int I=Fisher.Scene;
        static const bool PortraitReel=FParse::Param(FCommandLine::Get(),TEXT("PortraitPreview"));
        return I==0 || (I==1 && !Counter.Phase) || (I==5 && Counter.Phase==1) || I==6 ||
            (Survey && PortraitReel);
    }
    TWeakObjectPtr<APlayerController> CounterViewer;
    TWeakObjectPtr<APawn> CounterBody;
    void ShowFirstPersonBody()
    {
        if(CounterViewer.IsValid() && CounterBody.IsValid())CounterViewer->HiddenActors.Remove(CounterBody.Get());
        CounterBody.Reset();
        CounterViewer.Reset();
    }
    enum EStock { Mat, Silver, Cat, Tub, ScaleProp, Beam, Money, Loaf, Jar, Tablet, Tent, PropCount };
    TArray<TWeakObjectPtr<AActor>> Stock[PropCount];
    double Pan=0,Shake=0,DonkeyHeading=180;
    float AnswerTime=0;
    int LastSale=-1,Ascent=0,TravelLog=0;
    FVector PackPlace=FVector::ZeroVector;
    bool Leading=false;
    static FVector BeachMat(){return {1390,5,1};}
    static FVector Canopy(){return {-2950,-124,1};}
    // Front of the 71 cm customs bench. The near pan hangs at y=253
    // and obscures the tally if the camera looks through it.
    static FVector LedgerPlace(){return {-1459,235.5,83.82};}
    bool AtArbel()const{return Fisher.Mode==2 && Fisher.Scene>=14 && Fisher.Scene<=16;}
    bool Dealing()const{return Fisher.Mode==2 && (Fisher.Scene<=6 || Fisher.Scene==16);}
    static FVector PathPoint(int Index)
    {
        const FVector Trail[]={{-950,298700,145},{-2100,299100,500},{-3150,297900,940},
            {-4200,299100,1390},{-4780,298590,1655},{-5040,298500,1700}};
        return Trail[FMath::Clamp(Index,0,5)];
    }
    Shore::FStop ShopGoal(int I,Shore::FStop Here,bool Follow)const
    {
        const TCHAR* Names[]={TEXT("Sort the morning catch"),TEXT("Bring the catch to Miriam"),TEXT("Serve the widow"),TEXT("Find Magdala's buyer"),TEXT("Meet the centurion's cook"),TEXT("Pay Avtalion's son"),TEXT("Collect bread and oil")};
        if(I<=6)
        {
            const FVector Points[]={BeachMat(),Canopy(),{-2950,-200,0},{-2680,-181,0},{-3195,-174,0},{-1450,182,0},{-476,-228,0}};
            return {Points[I]+FVector(0,0,I==0?111.:146.),Names[I],I==0?TEXT("Sort the fish"):I==1?TEXT("Set down the basket"):I==5?TEXT("Look at the ledger"):I==6?TEXT("Get supplies"):TEXT("Trade"),I==0?248.f:290.f};
        }
        // The objective can move during a journey. Keep the journal entry
        // anchored where the player first picked up the halter or left it.
        if(I==13 && Follow && Leading)return {{-5360,0,155},TEXT("Lead the donkey west"),TEXT("Set out for Arbel"),245};
        if(I==13)return {{-1550,-95,125},TEXT("Take the donkey to the gate"),TEXT("Take the halter"),244};
        if(I==14)
        {
            const int Step=Follow?Ascent:0;
            return {PathPoint(Step)+FVector(0,0,128),Step==0?TEXT("Leave the donkey at the foot"):TEXT("Climb to Menahem's cave"),Step==0?TEXT("Leave the halter"):TEXT("Enter the cave"),229};
        }
        if(I==15||I==16)return {{-5320,298500,1905},I==15?TEXT("Face Menahem"):TEXT("Find the right consignment"),I==15?TEXT("Speak to Menahem"):TEXT("Compare the seals"),379};
        return Here;
    }
    void FindMarket(UWorld* World)
    {
        FindMerchants(World);FindDonkey(World);
        TableCam=World->SpawnActor<ACameraActor>();
        if(TableCam.IsValid())
        {
            // A strip of indirect sky light from the water, fixed in the scene.
            auto* Bounce=NewObject<UPointLightComponent>(TableCam.Get());
            Bounce->SetMobility(EComponentMobility::Movable);
            Bounce->SetCastShadows(false);
            Bounce->SetIntensityUnits(ELightUnits::Candelas);
            Bounce->SetIntensity(4.25f);
            Bounce->SetLightColor(FLinearColor(.90f,.95f,1.f));
            Bounce->SetSourceRadius(29.f);
            Bounce->SetAttenuationRadius(235.f);
            Bounce->SetWorldLocation(FVector(-3276,-78,200));
            Bounce->RegisterComponent();
        }
        const FName Tags[]={TEXT("MarketSort"),TEXT("MarketFish"),TEXT("MarketCatfish"),TEXT("MarketCarry"),TEXT("MarketScale"),TEXT("MarketBeam"),TEXT("MarketCoin"),TEXT("MarketBread"),TEXT("MarketOil"),TEXT("MarketLedger"),TEXT("MarketStall")};
        for(auto& Group:Stock)Group.Reset();
        int Count=0;
        for(TActorIterator<AActor> It(World);It;++It)
            for(int I=0;I<PropCount;I++)if(It->ActorHasTag(Tags[I])){Stock[I].Add(*It);Count++;}
        if(Test)UE_LOG(LogTemp,Display,TEXT("STALL %d mesh sections"),Count);
    }
    void LowerCounterCamera(APlayerController* PC)
    {
        if(!CounterFocused)return;
        ShowFirstPersonBody();
        PC->SetViewTargetWithBlend(PC->GetPawn(),.27f,VTBlend_Cubic);
        CounterFocused=false;
    }
    void EndCounter(APlayerController* PC)
    {
        LowerCounterCamera(PC);
        Counter={};Pan=0;
    }
    void ResetMarket()
    {
        ShowFirstPersonBody();
        CounterFocused=false;
        Counter={};LastSale=-1;AnswerTime=0;Pan=Shake=0;Ascent=0;Leading=false;PackPlace={-1540,-124,0};
    }
    void CameraAtCounter(APlayerController* PC)
    {
        if(!InspectingCounter() || !TableCam.IsValid()){LowerCounterCamera(PC);return;}
        if(CounterBody.Get()!=PC->GetPawn())
        {
            ShowFirstPersonBody();
            if(PC->GetPawn() && !PC->HiddenActors.Contains(PC->GetPawn()))
            {
                PC->HiddenActors.Add(PC->GetPawn());
                CounterBody=PC->GetPawn();
                CounterViewer=PC;
            }
        }
        FVector Eye,Look;float Field=62.f;
        double T=Counter.Clock;
        switch(Fisher.Scene)
        {
        case 0: Eye={1260,6,205};Look={1390,5,85};Field=68;break;
        case 1: Eye={-2952,57,160};Look={-2908,-132,118};Field=65;break;
        case 2: Eye={-2949,-91,150};Look={-2924,-204,137};Field=44;break;
        case 3: Eye={-2720,-44,161};Look={-2686,-166,151};Field=44;break;
        case 4: Eye={-3230,-37,157};Look={-3206,-167,149};Field=44;break;
        case 5:
            if(Counter.Phase==1)
            {
                Eye=LedgerPlace()+FVector(0,-34,47);
                Look=LedgerPlace()+FVector(0,-5,2.4);
                Field=57;
            }
            else{Eye={-1487,40,158};Look={-1456,157,146};Field=45;}break;
        case 6: Eye={-505,-99,167};Look={-516,-253,110};Field=62;break;
        default:Eye={-5040,298500,1850};Look={-5320,298500,1814};Field=48;break;
        }
        const bool Portrait=Fisher.Scene>=2 && Fisher.Scene<=5 && !(Fisher.Scene==5 && Counter.Phase==1);
        const double Ease=FMath::SmoothStep(0.,3.7,T);
        const FVector Offset=Portrait ?
            FVector(1.45*Ease,.0,.28*FMath::Sin(T*1.57))+(Look-Eye).GetSafeNormal()*(2.7*Ease):
            FVector(FMath::Sin(T*.8)*2.6,FMath::Cos(T*.84)*1.8,FMath::Sin(T*1.9)*.62);
        Eye+=Offset;
        TableCam->SetActorLocationAndRotation(Eye,(Look-Eye).Rotation());
        auto* Lens=TableCam->GetCameraComponent();
        Lens->SetFieldOfView(Field);Lens->bConstrainAspectRatio=false;
        auto& Depth=Lens->PostProcessSettings;
        Depth.bOverride_DepthOfFieldFocalDistance=Portrait;
        Depth.bOverride_DepthOfFieldFstop=Portrait;
        Depth.bOverride_DepthOfFieldSensorWidth=Portrait;
        Depth.DepthOfFieldFocalDistance=FVector::Distance(Eye,Look);
        Depth.DepthOfFieldSensorWidth=32.f;
        Depth.DepthOfFieldFstop=5.0f;
        if(!CounterFocused)
        {
            PC->SetViewTargetWithBlend(TableCam.Get(),.36f,VTBlend_Cubic);
            CounterFocused=true;
        }
    }
    void DashMarket(UWorld* World,APlayerController* PC,float Dt)
    {
        const bool ActiveHere=Fisher.Mode==2 && !Valley.Area;
        const int I=ActiveHere?Fisher.Scene:-1;
        const bool Market=ActiveHere && I<=12 && Banks::EarlyMarket.Open(Tale);
        const bool Work=Counter.Working;
        // The market remains a source of meals after Miriam's story closes.
        const bool PublicStall=!Market && Tale.Open() && !Valley.Area && HereChart()==0;
        const bool WesternTable=Valley.Area && Tale.Open() && !Tale.Traits.InCourt;
        const FVector StandPlace=WesternTable?MealSpot(134+Valley.Area)-FVector(0,0,96):Canopy();
        const FRotator StandTurn(0,WesternTable?West::Landings[Valley.Area].Angle-90.:-90.,0);
        const double Sec=World->GetTimeSeconds();
        if(Work)CameraAtCounter(PC);
        if(AnswerTime>0 && !Walk.Journal)AnswerTime-=Dt;
        const bool Reply=!Work && (AnswerTime>0 || (LastSale>=0 && CurrentCue.StartsWith(FString::Printf(TEXT("Reply%d_"),LastSale)) &&
            FisherSpeech.IsValid() && FisherSpeech->IsPlaying()));
        const int Speaker=Reply?LastSale:I;
        auto Move=[&](int K,bool Show,FVector P,FRotator R=FRotator::ZeroRotator)
        {
            for(auto& Part:Stock[K])if(Part.IsValid())
            {
                if(Part->IsHidden()==Show)Part->SetActorHiddenInGame(!Show);
                if(Show)Part->SetActorLocationAndRotation(P,R,false,nullptr,ETeleportType::TeleportPhysics);
            }
        };
        FVector View=Walk.Location+FVector(0,0,63);
        if(CounterFocused && TableCam.IsValid())View=TableCam->GetActorLocation();
        // The widow is already bargaining. The salter waits one step back,
        // the cook watches from the far end and the clerk faces his books.
        FVector Feet[]={{-2790,-197,0},{-2922,-217,0},{-2708,-165,0},{-3178,-160,0},{-1453,175,0}};
        static constexpr double QueueYaw[]={164.,30.,-171.,21.,103.};
        const int Talker=Speaker==2?1:Speaker==3?2:Speaker==4?3:Speaker==5?4:
            (Speaker==1 || Speaker==6)?0:-1;
        for(int M=0;M<5;M++)
        {
            const bool Watch=M==Talker && (Work || Reply);
            const bool Clerk=M==4;
            double Yaw=QueueYaw[M];
            if(Market && M<4)
            {
                // The shopper might still be facing the clerk or the boy.
                // Start the first departing stride in the visible pose.
                auto& Route=Shopping[M];
                if(Route.Leg==-1 && Route.Started && CounterTurns[M].Ready)
                {
                    Route.Pivot=CounterTurns[M];
                    Route.Heading=Route.Pivot.Yaw;
                }
                AfterSale(M,I,Dt,Feet[M],Yaw);
            }
            // Give the player some room to step back without constantly
            // retriggering the opening wave at the edge of the stall.
            const double GreetingRange=Merchants[M].Action==1?403.:315.;
            int Gesture=Watch?Reply?(Fisher.Record[LastSale]==3?6:5):
                I==1?5:I==2?(Counter.Units>1?6:4):I==3?(Counter.Units==3?6:2):I==4?4:I==5?(Counter.Phase==2?6:3):1:
                FVector::Dist2D(Feet[M],View)<GreetingRange && Talker==M?1:0;
            const bool Passing=M<4 && Shopping[M].Leg>=0 && !Shopping[M].Finished;
            if(Passing)Gesture=0;
            if(Gesture && (Clerk || Shopping[M].Leg==-1))Yaw=Clerk?-90.:M==0?124.:90.;
            if(Clerk && I==5 && FVector::Dist2D(Feet[M],Walk.Location)<625.)Yaw=-90.;
            if(PublicStall && M==0){Feet[M]={-2900,-228,0};Yaw=100.;}
            if(Market || (PublicStall && M==0))Feet[M].Z=LaneFloor(Feet[M].X,Feet[M].Y);
            if(WesternTable && M==0)
            {
                Feet[M]=StandPlace+StandTurn.RotateVector(FVector(96,0,0));Yaw=StandTurn.Yaw+180.;
            }
            MerchantPose(M,Market || ((PublicStall||WesternTable) && M==0),Feet[M],Yaw,View,Gesture,Sec,Dt);
        }
        Move(Mat,Market && I==0,BeachMat());
        double Slide=Counter.Slide>0?1.-Counter.Slide/.45:0;
        FVector OnBoard=BeachMat()+FVector(0,Counter.Side*58.*Slide,83.+4.*Slide+105.*Slide*(1.-Slide));
        const bool Fish=Market && I==0 && Counter.Sorted<2;
        for(auto& A:Stock[Silver])if(A.IsValid())A->SetActorScale3D(FVector(Fish && !Counter.Sorted?.69:1.));
        const FRotator FishRot(FMath::Sin(8.*Sec)*1.1,Counter.Sorted==1?178.:0.,FMath::Sin(Sec*4.)*4.);
        const FVector Palm=MerchantHand(3,1)+FVector(0,0,2.2);
        Move(Cat,(Market && I==0 && Counter.Sorted>=2) || (I==4 && Fisher.Record[0]==2 && Work),I==0?OnBoard:Palm,I==0?FishRot:FRotator(0,75,0));
        const FRotator Booth(0,-90,0);
        Move(Tent,Market||PublicStall||WesternTable,StandPlace,StandTurn);
        const FVector Foot=Canopy()+FVector(-51,0,75.);
        Move(ScaleProp,Market,Foot,Booth);
        const int Weights=Work && I==1 && !Counter.Phase?Counter.Units:3;
        const double Want=(I==1 && Work)?(Weights-3)*.082:0.;
        Shake+=((Want-Pan)*97.-Shake*12.)*FMath::Min(double(Dt),.05);
        Pan+=Shake*FMath::Min(double(Dt),.05);
        const FRotator Balance(0,-90,FMath::RadiansToDegrees(Pan));
        const FVector Pivot=Foot+FVector(0,0,58);
        Move(Beam,Market,Pivot,Balance);
        const bool Weighing=I==1 && Work;
        const FVector PanLoad=Pivot+Balance.RotateVector(FVector(0,-32,-29.8));
        for(auto& A:Stock[Silver])if(A.IsValid() && Weighing)A->SetActorScale3D(FVector(.52));
        Move(Silver,Fish || Weighing || (I==4 && Fisher.Record[0]==1 && Work),
             Fish?OnBoard:Weighing?PanLoad:Palm,Fish?FishRot:FRotator(0,80,0));
        FVector Cash=Pivot+Balance.RotateVector(FVector(0,32,-30.5));
        if(Work && (I==2 || I==3))Cash=MerchantHand(I-1,1);
        if(Work && I==5)Cash=Counter.Phase?LedgerPlace()+FVector(29,-4,0):MerchantHand(4,0);
        Move(Money,Market && Weights>0,Cash,Booth);
        for(auto& Part:Stock[Money])if(Part.IsValid())Part->SetActorScale3D(FVector(1,1,I==1?.4+Weights*.54:1.));
        Move(Tablet,Market,LedgerPlace(),FRotator(0,90,0));
        Move(Loaf,PublicStall || WesternTable || (Market && I<=6 && !(I==6 && ((Counter.Units&1)||Fisher.Record[4]==2))),
             WesternTable?StandPlace+StandTurn.RotateVector(FVector(0,-51,75)):FVector(-452,-269,65),WesternTable?StandTurn:FRotator::ZeroRotator);
        Move(Jar,PublicStall || WesternTable || (Market && I<=6 && !(I==6 && (Counter.Units&2))),
             WesternTable?StandPlace+StandTurn.RotateVector(FVector(0,-18,75)):FVector(-413,-275,64));
        FVector Basket=Canopy()+FVector(47,0,75);
        if(I==1 && !Work)
        {
            const auto Aim=PC->GetControlRotation();
            Basket=View+Aim.RotateVector(FVector(65,22,-49.+1.1*FMath::Sin(Sec*8.)));
        }
        if(PublicStall || WesternTable)Basket=StandPlace+StandTurn.RotateVector(FVector(0,47,75));
        if(Delivery)
        {
            const auto Aim=PC->GetControlRotation();
            const float Moving=FMath::Clamp(PC->GetPawn()->GetVelocity().Size2D()/260.,0.,1.);
            Basket=View+Aim.RotateVector(FVector(69,24,-51.+Moving*1.4*FMath::Sin(Sec*8.)));
        }
        const bool InHands=Delivery || (I==1 && !Work);
        const FRotator Facing=WalkingDirection(PC);
        if(InHands && Hero.Mode!=2)
            Basket=HeroFeet()+FRotator(0,Facing.Yaw,0).RotateVector(FVector(39,0,82.-39.*Hero.Crouch+1.3*FMath::Sin(Sec*8.)));
        Move(Tub,Delivery || WesternTable || PublicStall || (Market && I>=1),Basket,InHands?FRotator(0,Facing.Yaw,0):StandTurn);
        const bool Pack=I==13 || I==14 || (I==17 || I==18);
        if(Pack)
        {
            const bool Climbing=I==14;
            const bool StopHere=Climbing && Ascent>0;
            const FVector To=StopHere?FVector(-755,298734,113):Walk.Location+FVector(0,-80,0);
            FVector D=To-PackPlace;D.Z=0;
            if(D.Size()>223 && (Leading||Climbing||Fisher.InCity()))
            {
                DonkeyHeading+=FMath::Clamp(FMath::UnwindDegrees(D.Rotation().Yaw-DonkeyHeading),-105.*Dt,105.*Dt);
                PackPlace+=D.GetSafeNormal()*FMath::Min(D.Size()-223.,Dt*(D.Size()>480?340.:172.));
            }
            else if(!Leading && !Climbing)DonkeyHeading=I>=17?90.:180.;
            if(StopHere)PackPlace=To;
            else PackPlace.Z=Climbing?FMath::Clamp((-PackPlace.X-50)*.16,0.,147.):FMath::Max(0.,-PackPlace.X-3100.)*.018;
        }
        if(Pack)PoseDonkey(true,PackPlace,DonkeyHeading,Sec,Dt);
        else ShowMount(Sec,Dt);
    }
#include "MarketInput.inl"
