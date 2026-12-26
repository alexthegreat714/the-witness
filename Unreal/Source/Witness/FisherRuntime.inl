using FNet=Banks::FFisher;
    Shore::FStop NetMark{};
    TArray<TWeakObjectPtr<AActor>> NightParts[7];
    bool FishPanel=false,SailDown=false,Dark=false,Coat=false,Noticed=false;
    int KinPage=0,ReadBeat=-1,Errand=0;
    bool BoatGone=false;
    float Attempt=0,Flood=0,Stamina=1,Brace=0,Grace=0;
    float Grip=1,StrideClock=0;
    bool SpokenSupport=false;
    FVector LastCarry=FVector::ZeroVector;
    bool Supporting()const{return Fisher.Mode==2 && Fisher.Scene==11 && !FishPanel && !Valley.Area;}
    void CarryStep(APlayerController* PC,float Dt)
    {
        if(!Supporting())
        {
            LastCarry=Walk.Location;Grip=1.f;StrideClock=0;SpokenSupport=false;
            return;
        }
        const bool Shared=Fisher.Record[10]==1;
        const double Step=FVector::Dist2D(LastCarry,Walk.Location);
        LastCarry=Walk.Location;
        if(Step<100.)
        {
            StrideClock+=float(Step)*.061f;
            const float Endurance=.70f+.004f*Tale.Traits.Strength+.002f*Tale.Traits.Health;
            Grip=FMath::Max(0.f,Grip-float(Step)/((Shared?1170.f:810.f)*Endurance));
        }
        if(PC->WasInputKeyJustPressed(EKeys::F) && Grip<.77f)
        {
            Grip=1;
            if(!SpokenSupport)SpeakCue(Shared?TEXT("Together"):TEXT("Steps"));
            SpokenSupport=true;
            Walk.Say(Shared?TEXT("ELEAZAR"):TEXT("THE WOUNDED MAN"),
                Shared?TEXT("I've got him. Together now."):TEXT("Just a few more steps."),1.45f);
            if(Test)UE_LOG(LogTemp,Display,TEXT("SUPPORT steadied at %.0f"),Walk.Location.X);
        }
    }
    void ResetWatch()
    {
        ResetCast();
        Attempt=Flood=Brace=Grace=0;Stamina=1;SailDown=Dark=Noticed=Coat=false;
        ResetMarket();
        FishPanel=Driving=false;KinPage=Errand=0;ReadBeat=-1;
        Lake.NightRun=Lake.Storm=Lake.HoldStation=Lake.CloseRescue=false;
    }
    void FindNightProps(UWorld* World)
    {
        BoatGone=false;
        const FName Tags[]={TEXT("NightNet"),TEXT("NightOars"),TEXT("NightLamp"),TEXT("NightPatrol"),TEXT("NightWreck"),TEXT("NightSail"),TEXT("NightCast")};
        for(auto& Parts:NightParts)Parts.Reset();
        for(TActorIterator<AActor> It(World);It;++It)
            for(int I=0;I<7;I++)if(It->ActorHasTag(Tags[I]))NightParts[I].Add(*It);
        if(Test)UE_LOG(LogTemp,Display,TEXT("NIGHT actors net=%d oars=%d lamp=%d patrol=%d wreck=%d sail=%d"),
            NightParts[0].Num(),NightParts[1].Num(),NightParts[2].Num(),NightParts[3].Num(),NightParts[4].Num(),NightParts[5].Num());
    }
    static FVector Kit(int I)
    {
        const FVector Stops[]={{626,-166,0},{950,210,0},{1100,-118,0},{1320,65,0},{1640,0,0}};
        return Stops[I];
    }
    Shore::FStop NightPlace(int I)const
    {
        if(I>=0 && I<=FNet::Launch)
        {
            const TCHAR* Tasks[]={TEXT("Meet Hanan and Eleazar"),TEXT("Lift the weighted net"),TEXT("Gather the oars"),TEXT("Bring Mother's lamp"),TEXT("Launch the boat")};
            const TCHAR* Verbs[]={TEXT("Speak to Father"),TEXT("Take the net"),TEXT("Pick up the oars"),TEXT("Light the lamp"),TEXT("Board with your family")};
            return {Kit(I)+FVector(0,0,I==0?164:63),Tasks[I],Verbs[I],I==0?322.f:255.f};
        }
        return {{-2180,-225,166},TEXT("Carry him to the salting shed"),TEXT("Lay him down"),359};
    }
    static Shore::FStop FamilyPlace(int Lead)
    {
        const int Stops[]={0,4,6,0,1,3,1,2};
        const TCHAR* Names[]={TEXT(""),TEXT("Natan and the leaking roof"),TEXT("The Bethsaida road"),TEXT("Tamar's lamb"),TEXT("The clerk's supper"),TEXT("Find paid work"),TEXT("Redeem the family boat"),TEXT("Wash and wait")};
        if(Lead<1 || Lead>=UE_ARRAY_COUNT(Stops))return {};
        Shore::FStop Here=Banks::Lane[Stops[Lead]];
        Here.Goal=Names[Lead];Here.Action=TEXT("Begin");
        return Here;
    }
    Shore::FStop FisherPlace(int I,bool Follow=false)const
    {
        const int At[]={-1,3,3,3,3,1,0,0,2,-2,2,0,0,6,6,6,6,0,0,0,0,0,-1,-1,6,0,0,5,6};
        if(I<0 || I>=UE_ARRAY_COUNT(At))return {};
        int Spot=At[I];
        if(I==11)Spot=Fisher.Record[8]==3?-2:Fisher.Record[8]==2?-1:2;
        Shore::FStop Here=Spot<0?Shore::Stops[Spot==-1?2:0]:Banks::Lane[Spot];
        if(I>=17 && I<=20)
        {
            const int Places[]={19,3,4,5};
            Here.Where=West::Feet(Places[I-17])+FVector(0,0,162);Here.Reach=390;
        }
        Here.Goal=I==27?TEXT("Meet Eleazar at the caravan"):I==1?TEXT("Bring fish to the market"):
            I==8?TEXT("Reach the shed before the patrol"):I==11?TEXT("Carry the man to cover"):
            I==13?TEXT("Take the road to Arbel"):I==19?TEXT("Find the man in the market"):I==20?TEXT("Cross the market before the guards"):
            Banks::Tally[I].Title;
        Here.Action=I==27?TEXT("Discuss the convoy"):I==28?TEXT("Leave for the Jordan"):I==13?TEXT("Lead the donkey out"):TEXT("Continue");
        if(I>=7 && I<=12)
        {
            const TCHAR* Actions[]={TEXT("Listen to Mother"),TEXT("Choose a shelter"),TEXT("Ask Simon"),TEXT("Help him stand"),TEXT("Set him down"),TEXT("Answer the captain")};
            Here.Action=Actions[I-7];
            if(I==11)Here.Goal=Fisher.Record[8]==3?TEXT("Help him to Simon's stairs"):Fisher.Record[8]==2?TEXT("Help him to the boat"):TEXT("Lower him by the barrels");
        }
        return ShopGoal(I,Here,Follow);
    }
    void SetGoal()
    {
        if(Fisher.Mode==1)NetMark=NightPlace(Fisher.Watch);
        else if(Errand)NetMark=FamilyPlace(Errand);
        else NetMark=FisherPlace(Fisher.Scene,true);
    }
    void PlaceFamily(APlayerController* PC,bool Resume)
    {
        SetGoal();
        if(AtArbel())
        {
            if(Fisher.Scene==14)ArbelStart(PC);
            else {Ascent=5;Travel(PC,{-5040,298500,1844},180);}
            return;
        }
        if(Fisher.InCity()){Travel(PC,{0,West::South+16350,155},90);return;}
        if(Fisher.Offshore())
        {
            Travel(PC,{1580,0,150},0);Lake.Board(PC);
            if(Fisher.Watch>FNet::Row)Lake.Pos.X=4500;
        }
        else if(Fisher.Mode==1 && Fisher.Watch==FNet::Carry)Travel(PC,{1420,0,150},180);
        else if(!Resume || Fisher.Mode==3)Travel(PC,Doorway,0);
        else Travel(PC,{NetMark.Where.X+(NetMark.Where.X<0?355:-350),0,145},NetMark.Where.X<0?180:0);
    }
    void NightSet(UWorld* World,APlayerController* PC,float Dt)
    {
        const bool Seized=Fisher.Mode && Fisher.Record[23] && !Fisher.Kin.Boat;
        if(Seized!=BoatGone)
        {
            BoatGone=Seized;
            auto HideBoat=[&](const TWeakObjectPtr<AActor>& A){if(A.IsValid())A->SetActorHiddenInGame(BoatGone);};
            for(const auto& A:Lake.Hull)HideBoat(A);
            for(int I=0;I<2;I++){HideBoat(Lake.Oar[I]);HideBoat(Lake.Upper[I]);HideBoat(Lake.Lower[I]);}
            if(Test)UE_LOG(LogTemp,Display,TEXT("NIGHT family skiff seized=%d"),int(Seized));
        }
        const auto W=Fisher.Watch;
        const bool Night=Fisher.Mode==1,Sea=Night && Lake.Aboard;
        Lake.NightRun=Sea;
        Lake.Storm=Sea && W==FNet::Gale;
        Lake.CloseRescue=Sea && (W==FNet::Rescue || W==FNet::Haul);
        Lake.HoldStation=Sea && W!=FNet::Row && W!=FNet::Gale;
        const FQuat Hull=FQuat(FVector::UpVector,Lake.Bearing)*FQuat(FVector::RightVector,-Lake.Pitch.X)*FQuat(FVector::ForwardVector,Lake.Roll.X);
        auto Move=[&](int I,bool Show,FVector Base,const FQuat& Q)
        {
            for(auto& Part:NightParts[I])if(Part.IsValid())
            {
                if(Part->IsHidden()==Show)Part->SetActorHiddenInGame(!Show);
                if(!Show)continue;
                double Z=Part->ActorHasTag(TEXT("NightPatrolFlame"))?110.:Part->ActorHasTag(TEXT("NightLampFlame"))?23.:0.;
                Part->SetActorLocationAndRotation(Base+FVector(0,0,Z),Q,false,nullptr,Leap(Part.Get(),Base+FVector(0,0,Z)));
            }
        };
        const FQuat Flat=FQuat::Identity;
        Move(0,Night && (W<=FNet::Nets || (Sea && W!=FNet::Haul)),Sea?Lake.Pos+Hull.RotateVector({77,-33,15}):Kit(1),Sea?Hull:Flat);
        Move(1,Night && W<=FNet::Oars,Kit(2),Flat);
        Move(2,Night && W<FNet::Land && !Dark,Sea?Lake.Pos+Hull.RotateVector({150,14,30}):W==FNet::Launch?Lake.Pos+FVector(150,14,30):Kit(3),Sea?Hull:Flat);
        auto Floats=[&](double X,double Y)
        {
            FVector P=Lake.Pos+FQuat(FVector::UpVector,Lake.Bearing).RotateVector({X,Y,0});
            P.Z=Kinneret::Elevation(P,Lake.T);return P;
        };
        Move(3,Sea && W==FNet::Patrol,Floats(1050,-1030+Attempt*305),FQuat(FVector::UpVector,Lake.Bearing+UE_DOUBLE_PI*.5));
        Move(4,Sea && W==FNet::Rescue,Floats(165-Fisher.Pull*28,-237+Fisher.Pull*25),Hull);
        Move(5,Sea && W==FNet::Gale && !SailDown,Lake.Pos,Hull);
        const bool Casting=Sea && W==FNet::Haul;
        if(Casting)
        {
            const double U=FMath::Clamp(double(Attempt)*1.4,0.,1.);
            const double Scale=.12+(.88-Fisher.Pull*.16)*U;
            const FVector At=Floats(78,-39-U*(228-Fisher.Pull*33));
            Move(6,true,At+FVector(0,0,72*(1-U)+364*U*(1-U)),Hull);
            for(auto& Part:NightParts[6])if(Part.IsValid())Part->SetActorScale3D(FVector(Scale));
        }
        else Move(6,false,Lake.Pos,Flat);
    }
    float CastMeter()const{return .5f+.5f*FMath::Sin(Attempt*3.2f);}
    float TargetCast()const{return Fisher.Catch?.32f:.68f;}
    void StepNight(int To,const TCHAR* Who,const TCHAR* Words)
    {
        Fisher.NextWatch(Tale,To);
        NightVoice(To,Who);
        Attempt=Flood=Brace=0;Driving=false;
        Walk.Say(Who,Words,To==FNet::Nets?5.4f:4.7f);SetGoal();SaveCamp();
    }
    void Skiff(APlayerController* PC,float Dt,int N,bool Confirm)
    {
        auto Key=[&](const FKey& K){return PC->WasInputKeyJustPressed(K);};
        if(Key(EKeys::V))Lake.Mode=1-Lake.Mode;
        const float Recovery=.32f+.002f*Tale.Traits.Health+.003f*Tale.Traits.Strength;
        Attempt+=Dt;Stamina=FMath::Min(1.f,Stamina+Recovery*Dt);
        switch(Fisher.Watch)
        {
        case FNet::Row:
            if(Lake.Pos.X>=4300)
            {
                Lake.Speed=Lake.Turn=0;
                StepNight(FNet::CastNet,TEXT("HANAN"),TEXT("See the rings by the springs? Wait for them to close."));
            }
            break;
        case FNet::CastNet:
            if(Confirm)
            {
                if(FMath::Abs(CastMeter()-TargetCast())<=.17f)
                {
                    Lake.Impacts[(Lake.Strike++)%4]=Kinneret::FLake::Point(Lake.Pos+FQuat(FVector::UpVector,Lake.Bearing).RotateVector({78,-265,0}),Lake.T);
                    StepNight(FNet::Haul,TEXT("ELEAZAR"),TEXT("You've got them. Left hand first. Now pull!"));
                }
                else {SpeakCue(TEXT("Folded"));Walk.Say(TEXT("HANAN"),TEXT("The edge folded. Gather it and try again."),3.25f);}
            }
            break;
        case FNet::Haul:
            if(Key(Fisher.Pull%2?EKeys::D:EKeys::A) && Stamina>.21f)
            {
                Stamina-=.21f;
                if(++Fisher.Pull==4)
                {
                    if(++Fisher.Catch==2)StepNight(FNet::Gale,TEXT("HANAN"),TEXT("Down with the sail! Get that water out!"));
                    else StepNight(FNet::CastNet,TEXT("ELEAZAR"),TEXT("One more. Before the wind turns."));
                }
                else SaveCamp();
            }
            break;
        case FNet::Gale:
        {
            if(Confirm)SailDown=true;
            if(Key(EKeys::F))Flood=FMath::Max(0.f,Flood-.29f);
            const bool Aligned=FMath::Abs(Lake.Bearing)<.48;
            Flood+=Dt*(SailDown?.135f:.37f)+Dt*(Aligned?0.f:.25f);
            if(SailDown && Aligned)Brace+=Dt;
            if(Flood>=1)
            {
                Lake.Bearing=Lake.Turn=Lake.Speed=0;Lake.Pos={4500,0,-32};SailDown=false;
                StepNight(FNet::Gale,TEXT("THE SQUALL"),TEXT("The boat rolls. Back to the first gust. Both catches are safe."));
            }
            else if(Brace>=8 && Flood<.56f)StepNight(FNet::Rescue,TEXT("ELEAZAR"),TEXT("Father! On the other side of that timber. There's a hand."));
            break;
        }
        case FNet::Rescue:
            if(Confirm)
            {
                if(++Fisher.Pull==3)StepNight(FNet::Secret,TEXT("ELEAZAR"),TEXT("I know him. Promise me you won't tell."));
                else {SpeakCue(Fisher.Pull==1?TEXT("Arm"):TEXT("Three"));Walk.Say(TEXT("HANAN"),Fisher.Pull==1?TEXT("The timber's loose. Get his arm."):TEXT("On three. One, two..."));SaveCamp();}
            }
            break;
        case FNet::Secret:
            if(N==1 || N==2)
            {
                Fisher.Side=N; Fisher.Hanan+=N==1?1:-1;Fisher.Eleazar+=N==2?1:-1;
                StepNight(FNet::Patrol,N==1?TEXT("HANAN"):TEXT("ELEAZAR"),N==1?TEXT("At first light, then. Wait. That's a court boat."):TEXT("I owe you. Put that light out!"));
            }
            break;
        case FNet::Patrol:
            if(Key(EKeys::L))Dark=true;
            if(Attempt>=3 && !Dark && !Fisher.Spotted){Fisher.Spotted=1;Tale.Wanted++;SaveCamp();}
            if(Attempt>=6.8f)StepNight(FNet::Land,TEXT("HANAN"),Fisher.Spotted?TEXT("They turned toward us. They'll be looking for this boat."):TEXT("They've gone. Keep him warm. I'll take the oars."));
            break;
        case FNet::Land:
            if(Confirm || Key(EKeys::B))
            {
                Lake.Leave();Travel(PC,{1490,0,149},180);
                StepNight(FNet::Carry,TEXT("ELEAZAR"),TEXT("The salting shed. Put your shoulder here. I'll take his feet."));
            }
            break;
        default:break;
        }
    }
#include "FisherInput.inl"
