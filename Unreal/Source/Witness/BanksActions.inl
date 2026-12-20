int AvailableJob()const
    {
        using namespace Banks;
        if(Fisher.Active() || Valley.Area || !Tale.AtWorksite())return -1;
        if(Lake.Aboard)return Lake.Pos.X>2700.?Haul:-1;
        if(CloseTo(Shore::Stops[1]))return Repair;
        if(CloseTo(Lane[3]))return Scales;
        if(CloseTo(Lane[4]))return Letters;
        return -1;
    }
    int Nearby()const
    {
        using namespace Banks;
        if(Fisher.Active() || Lake.Aboard || Tale.Bank || Tale.Route || Tale.Stage<Home)return -1;
        for(int I=0;I<6;I++)if(CloseTo(Lane[I]) && I+Home<Tale.Stage)return I;
        return -1;
    }
    void Revisit(int I)
    {
        switch(I)
        {
        case 0:
            Walk.Say(TEXT("MOTHER"),Tale.Allegiance==2?TEXT("Your brother's place is empty. I still set out his bowl."):
                Tale.Debt?TEXT("The clerk came back today. I kept the door shut."):TEXT("The mark on our door is gone. We get to keep the boat."));break;
        case 1:Walk.Say(TEXT("THE COLLECTOR'S SON"),Tale.Wanted?TEXT("Stay out of sight. I saw a messenger ask for you."):Banks::DebtResult[Tale.DebtChoice]);break;
        case 2:Walk.Say(TEXT("THE SHELTER"),Tale.Allegiance?(Tale.Alive()?TEXT("The mat is rolled. Someone left a note promising to come back."):TEXT("A neighbor has washed the mat and folded his cloak. He died here.")):Banks::AidResult[Tale.Aid]);break;
        case 3:Walk.Say(TEXT("SALTMONGER"),Tale.Testimony==2?TEXT("They have your report in three towns. Is that really what happened?"):Tale.News&2?TEXT("No soldiers? Then how did that story get here?"):TEXT("I heard John was raising men. Ask the man with the letter."));break;
        case 4:Walk.Say(TEXT("COPYIST"),Tale.Testimony?Banks::Truth[Tale.Testimony-1]:TEXT("The letter speaks of washing and a change of heart. It says nothing about an army."));break;
        case 5:Walk.Say(TEXT("DRIVER"),Banks::CartResult[Tale.Allegiance]);break;
        default:break;
        }
    }
    void Resolve(APlayerController* PC,int N)
    {
        using namespace Banks;
        const int Was=Tale.Stage,OldBank=Tale.Bank;
        if(!Tale.Choose(N))
        {
            Walk.Say(TEXT("THE TALLY"),TEXT("You need more coins. Work at the net rack, market or copyist."));return;
        }
        Panel=EPanel::Outside; Walk.Remaining=0;
        switch(Was)
        {
        case Uncle: Walk.Say(TEXT("UNCLE"),*FString::Printf(TEXT("%s, take this twine. Mend that net before the collector sees what we brought in."),Names[Tale.Name]));break;
        case Fish:Walk.Say(TEXT("AT THE LANDING"),TEXT("Only six fish. Hannah promised two loaves if we brought them before noon."));break;
        case Hannah:Walk.Say(TEXT("HANNAH"),TEXT("Here. Hide the bread in your shirt. A man in blue has been asking for your brother."));break;
        case Neighbor:Walk.Say(TEXT("NEIGHBOR"),TEXT("Your brother came back with a wounded man. They say a man down by the river is gathering an army."),7);break;
        case Home:Walk.Say(TEXT("MOTHER"),TEXT("Keep the other loaf. Four coins by tonight, or they take our boat. Talk to the collector's boy."),7);break;
        case Customs:Walk.Say(TEXT("THE COLLECTOR'S SON"),DebtResult[N]);break;
        case Refuge:Walk.Say(TEXT("YOUR BROTHER"),AidResult[N]);break;
        case Market:Walk.Say(TEXT("SALTMONGER"),TEXT("A copper for the weighing. My cousin says the river man is called John. The copyist has a letter."),7);break;
        case Copyist:Walk.Say(TEXT("COPYIST"),TEXT("I know this hand. He writes that John is baptizing people. Not one word about an army."),7);break;
        case Caravan:Walk.Say(TEXT("THE CART"),CartResult[N]);break;
        case Gate:Walk.Say(TEXT("THREE DAYS LATER    /    THE JORDAN"),Tale.Wanted>=2?TEXT("They searched your bag at the gate. You catch up with the caravan at the river."):TEXT("The road disappears into reeds. You hear voices over the running water."),6);break;
        case Jordan:Walk.Say(TEXT("A TRAVELER"),TEXT("I was here yesterday. John told the man beside me to share his second tunic. Look down there."),7);break;
        case Water:
            Baptism=6;
            if(Survey)PC->SetControlRotation((FVector(-16600,-178,80)-Walk.Location).Rotation());
            Walk.Say(TEXT("THE WILDERNESS    /    AD 28"),TEXT("A stranger goes down into the water. For once the crowd is quiet."),6);break;
        case Report:Panel=EPanel::Choice;break;
        case Crossing:case After:case End:
            if(Tale.Stage==Banks::End)Panel=EPanel::Finish;
            else if(Tale.Stage==Crossing)Panel=EPanel::Choice;
            else if(Tale.Stage==Road)Panel=EPanel::Chronicle;
            break;
        default:break;
        }
        if(OldBank!=Tale.Bank)
        {
            ReturnToLand(PC);
            if(Tale.Bank && Tale.Stage==Jordan)CallByName();
        }
        SaveCamp();
    }
    void Interact(APlayerController* PC)
    {
        using namespace Banks;
        if(!Target() || !CloseTo(*Target()))return;
        if((Tale.Stage==Market || Tale.Stage==Customs) && !Tale.Open())
        {
            Walk.Say(TEXT("SHUTTERS CLOSED"),Tale.Sabbath()?TEXT("It is the Sabbath. Press T to rest until the next watch."):TEXT("Come back in daylight. Press T to wait."));return;
        }
        if(Tale.Stage==Net){Walk.Weaving=true;Walk.Remaining=0;return;}
        if(Tale.Stage==Customs||Tale.Stage==Refuge||Tale.Stage==Caravan||Tale.Stage==Gate||Tale.Stage==Report||Tale.Stage==After)
        {
            Panel=EPanel::Choice; Walk.Remaining=0;return;
        }
        Resolve(PC,1);
    }
    // Walk off without answering. Use an outer radius so a step away from
    // a stall doesn't cancel a negotiation, or looking away end a visit.
    bool LeftConversation(APlayerController* PC)
    {
        if(Walk.Journal || Lake.Aboard)return false;
        const auto Away=[&](const FVector& Where,double Reach)
        {
            return FVector::Dist2D(Walk.Location,Where)>Reach+150.;
        };
        if(Counter.Working && !InspectingCounter() && Away(NetMark.Where,NetMark.Reach))
        {
            if(Test)UE_LOG(LogTemp,Display,TEXT("WALKAWAY stall=%d coins=%d debt=%d distance=%.0f pawn=%d move=%d look=%d"),
                Fisher.Scene,Tale.Coins,Tale.Debt,FVector::Dist2D(Walk.Location,NetMark.Where),
                int(PC->GetViewTarget()==PC->GetPawn()),int(!PC->IsMoveInputIgnored()),int(!PC->IsLookInputIgnored()));
            EndCounter(PC);
            return true;
        }
        if(Panel==EPanel::Outside && FishPanel && KinPage>=0 && Away(FisherTalkAt.Where,FisherTalkAt.Reach))
        {
            if(ReadBeat>=0)CloseFisherReply(PC,false,true);
            else{FishPanel=false;KinPage=0;Grace=0;}
            return true;
        }
        if(Panel==EPanel::Visitor)
        {
            const auto& V=Banks::People[Banks::Pilgrim[Visitor]];
            if(!Away(FVector(V.X,V.Y,0),290))return false;
            Visitor=-1;
        }
        else if(Panel==EPanel::Trade)
        {
            if(!Away(West::Feet(Trade),381))return false;
            Trade=-1;
        }
        else if(Panel==EPanel::Choice && Tale.Stage!=Banks::Crossing)
        {
            const auto* Here=Target();
            if(!Here || !Away(Here->Where,Here->Reach))return false;
        }
        else return false;
        Panel=EPanel::Outside;
        return true;
    }
    void RunBanks(UWorld* World,APlayerController* PC,float Dt)
    {
        using namespace Banks;
        auto Key=[&](const FKey& K){return PC->WasInputKeyJustPressed(K);};
        int N=0;
        const FKey Keys[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,EKeys::Six,EKeys::Seven,EKeys::Eight};
        for(int I=0;I<8;I++)if(Key(Keys[I]))N=I+1;
        const bool Confirm=Key(EKeys::E)||Key(EKeys::Enter);
        const bool Cancel=Key(EKeys::BackSpace);
        const bool WalkedAway=LeftConversation(PC);
        if(!Walk.Journal && Panel==EPanel::Outside)CarryStep(PC,Dt);
        const bool Speaking=Panel==EPanel::Visitor || Panel==EPanel::Trade ||
            (Panel==EPanel::Choice && Tale.Stage!=Crossing);
        const bool Freeze=(Panel!=EPanel::Outside && !Speaking) || Walk.Journal || Walk.Weaving || Job>=0 ||
            (FishPanel && KinPage<0) || InspectingCounter();
        const bool HoldStill=Freeze || (Supporting() && Grip<=0);
        if(HoldStill!=Lock){PC->SetIgnoreMoveInput(HoldStill);PC->SetIgnoreLookInput(HoldStill);Lock=HoldStill;}
        District(World,Dt);Lake.Tick(PC,Dt);NightSet(World,PC,Dt);
        DashMarket(World,PC,Dt);
        CastTick(PC,Dt);
        // Consume a tap on the exit frame rather than immediately starting a
        // different interaction on the far side of a crowded street.
        if(WalkedAway)return;
        if(Counter.Working){CounterInput(PC,Dt,Confirm,Cancel);return;}
        if(!Freeze)
        {
            if(Fisher.Mode!=1 && Fisher.Mode!=2)Clock+=Dt;
            if(Clock>=3.f){Tale.Advance(1); Clock-=3.f;}
            if(!Valley.Area && Tale.Bank && (Walk.Location.X< -16452. || Walk.Location.X> -13500. || FMath::Abs(Walk.Location.Y)>2450. || Walk.Location.Z< -150.))
                ReturnToLand(PC);
            else if(!Valley.Area && !Tale.Bank && (Walk.Location.X< -6060. || Walk.Location.Z< -275.))
                Travel(PC,{-5420,0,147},0);
            if(Key(EKeys::H) && !Speaking && !FishPanel)Walk.Hide=!Walk.Hide;
            if(Walk.Hide)return;
        }
        if(Key(EKeys::M) && !Lake.Aboard && !Walk.Weaving && Job<0 && !FishPanel && (!Fisher.Active()||Fisher.Mode==3))
        {
            if(Panel==EPanel::Map){Panel=BeforeMap;return;}
            if(Panel==EPanel::Outside||Panel==EPanel::Chronicle||Panel==EPanel::Finish||
               (Panel==EPanel::Choice && Tale.Stage==Crossing))
            {
                BeforeMap=Panel;Panel=EPanel::Map;Walk.Journal=false;Travelling=false;Driving=false;return;
            }
        }
        if(Key(EKeys::J) && !Lake.Aboard && !Walk.Weaving && Job<0 && Panel!=EPanel::Select && Panel!=EPanel::Map && Panel!=EPanel::Trade &&
           Panel!=EPanel::Given && Panel!=EPanel::Byname && Panel!=EPanel::Again)
        {
            Walk.Journal=!Walk.Journal;Spread=0;return;
        }
        if(Walk.Journal)
        {
            if(Key(EKeys::R) && (PC->IsInputKeyDown(EKeys::LeftShift)||PC->IsInputKeyDown(EKeys::RightShift)))
            {Walk.Journal=false;BeforeMap=Panel;Panel=EPanel::Again;}
            else if(N>=1 && N<=6)
            {
                Spread=N-1;
                if(Test && Spread==4)UE_LOG(LogTemp,Display,TEXT("PRACTICE journal open"));
                if(Test && Spread==5)UE_LOG(LogTemp,Display,TEXT("STREET_JOURNAL net=%d"),Tale.Street.Result[0]);
            }
            else if(Cancel)Walk.Journal=false;
            return;
        }
        if(StreetInput(PC))return;
        if(Panel==EPanel::Map||Panel==EPanel::Trade||(Valley.Area&&Panel==EPanel::Outside))
        {
            WestInput(PC,N,Confirm,Cancel,Key(EKeys::Q),Key(EKeys::T),Key(EKeys::P));return;
        }
        if(Fisher.Active() && Panel==EPanel::Outside)
        {
            FishInput(PC,Dt,N,Confirm,Cancel);return;
        }
        switch(Panel)
        {
        case EPanel::Again:
            if(N==1){Panel=EPanel::Select;YoungMode=false;}
            else if(N==2 || Cancel)Panel=BeforeMap;
            return;
        case EPanel::Select:
        {
            if(Key(EKeys::Y))YoungMode=!YoungMode;
            // The retired tutorial is only used by isolated regression captures.
            const bool Tutorial=Survey && !N && Key(EKeys::L);
            const int RouteId=Tutorial?0:StartingRoute(N);
            if(RouteId>=0)
            {
                ChosenRoute=RouteId;
                NewFisher=RouteId==0 && !Tutorial;
                Panel=EPanel::Given;
            }
            return;
        }
        case EPanel::Given:
            if(Cancel)Panel=EPanel::Select;
            else if(N && N<=6){ChosenName=N-1;Panel=EPanel::Byname;}
            return;
        case EPanel::Byname:
            if(Cancel)Panel=EPanel::Given;
            else if(N && N<=3)
            {
                Tale.Begin(ChosenRoute,ChosenName,N-1,YoungMode); Walk={};Baptism=0;Valley={};Trade=-1;
                Clock=0;Visitor=-1;ChatRead=false;LastScene=-1;LastDecision=0;Travelling=false;ArrivalCover=0;
                Fisher={};ResetWatch();ResetErrands();if(NewFisher)Fisher.Begin(Tale);
                ReturnToLand(PC);Panel=Tale.Route?EPanel::Chronicle:EPanel::Outside;
                if(NewFisher){CallByName();Walk.Say(TEXT("MIRIAM"),*FString::Printf(TEXT("%s! Your father and Eleazar are waiting. Take the lamp. I filled it."),Names[Tale.Name]),6);}
                else if(!Tale.Route){CallByName();Walk.Say(TEXT("MOTHER"),TEXT("Down to the boats with you. Your uncle needs a second pair of hands."));}
                SaveCamp();
            }
            return;
        case EPanel::Chronicle:
            if(N && N<=3)
            {
                LastScene=Tale.Scene();LastDecision=N;
                Tale.Choose(N);Panel=EPanel::Receipts;SaveCamp();
            }
            return;
        case EPanel::Visitor:
            if(Cancel || (ChatRead && Confirm)){Panel=EPanel::Outside;Visitor=-1;}
            else if(!ChatRead && Tale.Meet(Visitor,N)){ChatRead=true;SaveCamp();}
            return;
        case EPanel::Receipts:
            if(Confirm)
            {
                if(Tale.Stage==Jordan){Panel=EPanel::Outside;ReturnToLand(PC);CallByName();Walk.Say(TEXT("ON THE ROAD"),Tale.Echo(-1));}
                else Panel=Tale.Stage==Banks::End?EPanel::Finish:EPanel::Chronicle;
            }
            return;
        case EPanel::Finish:
            if(N==1||N==2)Resolve(PC,N);
            return;
        case EPanel::Choice:
            if(Cancel && Tale.Stage!=Crossing)Panel=EPanel::Outside;
            else if(N && N<=3)
            {
                if(Tale.Stage==Gate && N!=1)Panel=EPanel::Outside;
                else if(Tale.Stage!=After || N<=2)Resolve(PC,N);
            }
            return;
        default:break;
        }
        if(Walk.Weaving)
        {
            if(Cancel){Walk.Weaving=false;return;}
            if(!N)return;
            if(Tale.Knot(N))
            {
                Walk.Remaining=0;
                if(Tale.Stage==Fish){Walk.Weaving=false;Walk.Say(TEXT("UNCLE"),TEXT("Give it a pull. Good. Fetch the catch by the boat."));}
                SaveCamp();
            }
            else Walk.Say(TEXT("UNCLE"),TEXT("The strand slipped loose. Follow the gold thread."),2);
            return;
        }
        if(Job>=0)
        {
            if(Cancel){Job=-1;return;}
            if(!N)return;
            if(N!=Tale.Pattern(Job,JobMark)){JobMark=0;return;}
            if(++JobMark==3)
            {
                const int Pay=Tale.Practice.Wage(Job),Minutes=Tale.Practice.WorkMinutes(Job);
                Tale.Work(Job);
                Walk.Say(TEXT("A DAY'S WORK"),*FString::Printf(TEXT("%d coppers in %d minutes.   +2 %s XP"),Pay,Minutes,FExperience::Name(FExperience::Job(Job))));
                Job=-1;SaveCamp();
            }
            return;
        }
        if(Key(EKeys::F) && AvailableJob()>=0)
        {
            int J=AvailableJob();
            if(Tale.CanWork(J)){Job=J;JobMark=0;Walk.Remaining=0;}
            else Walk.Say(TEXT("NO WORK"),Tale.Worked&(1<<J)?TEXT("You have done this job today."):TEXT("The stall is closed. Press T to wait."));
            return;
        }
        if(Key(EKeys::B))
        {
            if(Lake.Aboard)Lake.Leave();
            else if(!Tale.Bank && !BoatGone && Lake.AtBeach(Walk.Location))Lake.Board(PC);
        }
        if(Lake.Aboard){if(Key(EKeys::V))Lake.Mode=(Lake.Mode+1)%(Lake.Pos.X>=3080.?3:2);return;}
        if(Key(EKeys::T)){Tale.Wait();SaveCamp();Walk.Say(TEXT("TIME PASSES"),Tale.Sabbath()?TEXT("The shutters are down. The market will reopen after the Sabbath."):Tale.Open()?TEXT("The traders are at their stalls."):TEXT("The last carts have gone. The watch is out."));return;}
        if(Key(EKeys::Q) && Listener()>=0)
        {
            Visitor=Listener();ChatRead=Tale.Friends[Visitor]>0;Panel=EPanel::Visitor;Walk.Remaining=0;
            return;
        }
        if(Key(EKeys::Q) && Nearby()>=0){Revisit(Nearby());return;}
        // QA sends forward input down the clear lane and turns to face the next speaker.
        if(Survey && Key(EKeys::P)){Driving=Target()!=nullptr;Signal=0;}
        if(Survey && Driving && Target())
        {
            const auto& P=Target()->Where;
            const FVector Dest(P.X,0.,Walk.Location.Z);
            const FVector Dir=(Dest-Walk.Location).GetSafeNormal();
            const bool Here=CloseTo(*Target()) && FVector::Dist2D(Dest,Walk.Location)<(Tale.Stage==Caravan?155.:115.);
            const FRotator Look=Here?FRotator(-5,(P-Walk.Location).Rotation().Yaw,0):FRotator(-4,Dir.Rotation().Yaw,0);
            PC->SetControlRotation(FMath::RInterpTo(PC->GetControlRotation(),Look,Dt,10.f));
            if(!Here)PC->GetPawn()->AddMovementInput(Dir,1.f);
            else if(++Signal>=7)
            {
                Driving=false;Signal=0;
                UE_LOG(LogTemp,Display,TEXT("BANKS arrived %d at %.1f %.1f %.1f"),Tale.Stage,Walk.Location.X,Walk.Location.Y,Walk.Location.Z);
            }
        }
        if(Confirm){Driving=false;Interact(PC);}
    }
