void ArbelStart(APlayerController* PC)
    {
        Ascent=0;Leading=false;Driving=false;PackPlace={157,298462,5};
        Travel(PC,{0,298600,164},180);SetGoal();
        SpeakCue(TEXT("Smoke"));
        Walk.Say(TEXT("ELEAZAR"),TEXT("I'll take her from here. Look for the smoke above the first bend."),4.3f);
    }
    void SetActorMarket(APlayerController* PC,int N)
    {
        int I=Fisher.Scene;
        if(!Fisher.Choose(Tale,N))return;
        if(Test)UE_LOG(LogTemp,Display,TEXT("STALL closed scene=%d answer=%d coins=%d debt=%d"),I,N,Tale.Coins,Tale.Debt);
        EndCounter(PC);Driving=false;LastSale=I;AnswerTime=3.9f;
        SpeakCue(ReplyCue(I,N));
        Walk.Say(Banks::Tally[I].Speaker,Banks::Tally[I].Result[N-1],3.9f);
        if(I==13)ArbelStart(PC);
        if(I==16)
        {
            PackPlace={-160,West::South+16150,0};
            Travel(PC,{0,West::South+16350,155},90);ArrivalCover=1.25f;
        }
        SetGoal();SaveCamp();
    }
    void CounterInput(APlayerController* PC,float Dt,bool Confirm,bool Cancel)
    {
        auto Key=[&](const FKey& K){return PC->WasInputKeyJustPressed(K);};
        if(Cancel){ResetCast();EndCounter(PC);return;}
        Counter.Tick(Dt);
        using CounterType=Banks::FCounter;
        // While walking, the stick and WASD must never alter an offer.
        // Q/F remain available next to E on touch as well as keyboard.
        const bool Haggle=Fisher.Scene==2 || Fisher.Scene==3 || Fisher.Scene==16 ||
            (Fisher.Scene==1 && Counter.Phase==1);
        const bool Inspect=InspectingCounter();
        const int OldPhase=Counter.Phase;
        int Answer=0;
        if(Confirm)Answer=Counter.Act(Fisher,CounterType::Take);
        else if(Haggle?Key(EKeys::Q):Inspect && (Key(EKeys::A)||Key(EKeys::Left)))Answer=Counter.Act(Fisher,CounterType::Left);
        else if(Haggle?Key(EKeys::F):Inspect && (Key(EKeys::D)||Key(EKeys::Right)))Answer=Counter.Act(Fisher,CounterType::Right);
        else if(Key(EKeys::Q))Answer=Counter.Act(Fisher,CounterType::Swap);
        else if(Key(EKeys::F))Answer=Counter.Act(Fisher,CounterType::Offer);
        if(Answer)SetActorMarket(PC,Answer);
        else if(OldPhase!=Counter.Phase)CameraAtCounter(PC);
    }
    bool UpHill(APlayerController* PC)
    {
        if(!AtArbel() || FishPanel || Counter.Working)return false;
        if(Walk.Location.X>650 || Walk.Location.X< -5980 || Walk.Location.Z< -95 || FMath::Abs(Walk.Location.Y-298500)>1420 ||
           (Ascent>=1 && Walk.Location.Z<PathPoint(Ascent-1).Z-185))
        {
            const FVector Foot=Ascent?PathPoint(Ascent-1):FVector(0,298600,0);
            Travel(PC,Foot+FVector(0,0,134),180);
        }
        if(Fisher.Scene==14 && Ascent>0 &&
           (FVector::Dist2D(Walk.Location,NetMark.Where)<(Ascent==5?89.:206.) || Walk.Location.X<NetMark.Where.X))
        {
            if(Test)UE_LOG(LogTemp,Display,TEXT("ARBEL bend=%d xyz=%.0f %.0f %.0f"),Ascent,Walk.Location.X,Walk.Location.Y,Walk.Location.Z);
            if(Ascent<5)
            {
                ++Ascent;SetGoal();
                if(Ascent==3)SpeakCue(TEXT("View"));
                if(Ascent==3)Walk.Say(TEXT("ELEAZAR"),TEXT("Look behind you. Magdala, and all the way to the far shore."),4);
            }
            else SetActorMarket(PC,1);
        }
        return true;
    }
    bool StreetAction(APlayerController* PC)
    {
        if(Fisher.Mode!=2)return false;
        if(Dealing())
        {
            Counter.Begin(Fisher.Scene);
            if(Fisher.Scene==6 && Fisher.Record[4]==2)Counter.Units=1;
            CameraAtCounter(PC);return true;
        }
        if(Fisher.Scene==13)
        {
            if(!Leading)SpeakCue(TEXT("Lead"));
            else if(FVector::Dist2D(PackPlace,Walk.Location)>=360)SpeakCue(TEXT("Wait"));
            if(!Leading){Leading=true;SetGoal();Walk.Say(TEXT("ELEAZAR"),TEXT("Walk with her to the west gate. Give her a moment to catch up."));}
            else if(FVector::Dist2D(PackPlace,Walk.Location)<360)SetActorMarket(PC,1);
            else Walk.Say(TEXT("ELEAZAR"),TEXT("Wait here for the donkey."));
            return true;
        }
        if(Fisher.Scene==14)
        {
            if(!Ascent)SpeakCue(TEXT("Track"));
            if(!Ascent){Ascent=1;SetGoal();Walk.Say(TEXT("ELEAZAR"),TEXT("Up the track. Follow the turns to the cave."));}
            return true;
        }
        return false;
    }
