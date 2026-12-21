// Off-duty time runs on the same solar clock as the campaign. Pending
// purchases and uncompleted loads have no reward and are never serialized.
    enum class ELife { None, Food, Pilgrimage, Question };
    ELife LifeMenu=ELife::None;
    int FoodId=-1,Delivery=0,LifeWalk=-1;
    bool Rethink=false;
    FString LifeNote;
#include "TempleCases.inl"
    void ResetLife()
    {
        ClearTemple();LifeMenu=ELife::None;Rethink=false;
        FoodId=LifeWalk=-1;Delivery=0;LifeNote.Reset();
    }
    void LifeLog(const TCHAR* Action)const
    {
        if(!Test)return;
        const auto& T=Tale.Traits;
        UE_LOG(LogTemp,Display,TEXT("LIFE %s day=%d minute=%d hp=%d str=%d intel=%d hcap=%d scap=%d coins=%d lessons=%d step=%d court=%d x=%.0f y=%.0f z=%.0f"),
            Action,Tale.Day,Tale.Minute,T.Health,T.Strength,T.Intelligence,T.MaxHealth,T.MaxStrength,Tale.Coins,T.Lessons,T.StudyStep,T.InCourt,
            Walk.Location.X,Walk.Location.Y,Walk.Location.Z);
    }
    FVector MealSpot(int ID)const
    {
        if(ID==132 || ID==133)return FisherPlace(ID==132?6:1).Where;
        if(ID==134)return BedDoor(2,false).Step;
        if(ID>=135 && ID<=141)
        {
            const auto& A=West::Landings[ID-134];
            return FVector(A.X,A.Y+West::South,A.Z+96.)+
                FRotator(0,A.Angle,0).RotateVector(FVector(74,-162,0));
        }
        return HomeBase()+FVector(37,-192,61);
    }
    int MealHere()const
    {
        if(Tale.Traits.InCourt || Lake.Aboard)return -1;
        if(Tale.BedSite)return FVector::Dist2D(Walk.Location,MealSpot(0))<192.?0:-1;
        const int Zone=HereChart();
        const int Id=Zone==0?(Walk.Location.X< -1700?133:132):Zone==8?134:
                     Zone==11 && Valley.Area?134+Valley.Area:-1;
        return Id>0 && FVector::Dist2D(Walk.Location,MealSpot(Id))<=327.?Id:-1;
    }
    bool MealOffered(int Kind)const
    {
        if(Kind==3)return true;
        if(Kind==0)return FoodId==0 || FoodId==134;
        return Tale.Open() && (FoodId>=135 || (Kind==1 && FoodId==132) || (Kind==2 && FoodId==133));
    }
    const TCHAR* MealName()const
    {
        if(!FoodId)return TEXT("Bread and olives");
        if(FoodId==132)return TEXT("The bakery");
        if(FoodId==133)return TEXT("Miriam's fish stall");
        if(FoodId==134)return TEXT("The camp kettle");
        if(FoodId>=135)return West::Names[FoodId-134];
        return TEXT("In my pack");
    }
    static FString HoursLeft(int Minutes)
    {
        return Minutes<60?FString::Printf(TEXT("%d min"),Minutes):FString::Printf(TEXT("%d h %02d"),Minutes/60,Minutes%60);
    }
    void EndLifeMenu(APlayerController* PC)
    {
        LifeMenu=ELife::None;Rethink=false;LifeNote.Reset();
        RoomLock(PC,Panel!=EPanel::Outside || Walk.Journal);
    }
    void HaveMeal(APlayerController* PC,int Kind)
    {
        if(Tale.Traits.MealWait())
        {
            LifeNote=TEXT("Still full. Next meal in ")+HoursLeft(Tale.Traits.MealWait());
            LifeLog(TEXT("full"));return;
        }
        if(!MealOffered(Kind)){LifeNote=TEXT("That dish isn't on this table.");return;}
        const int HP=Tale.Traits.Health,Power=Tale.Traits.Strength;
        if(!Tale.Eat(Kind))
        {
            LifeNote=Kind==3?TEXT("No spare bread in my pack."):TEXT("I need more copper.");
            LifeLog(TEXT("short"));return;
        }
        EndLifeMenu(PC);
        // One committed meal, one debit and one short sitting.
        Tale.Advance(10);
        Walk.Say(TEXT("AT TABLE"),*FString::Printf(TEXT("Health  +%d     Strength  +%d     /     Fed for nearly eight hours"),
                 Tale.Traits.Health-HP,Tale.Traits.Strength-Power),3.6f);
        LifeLog(TEXT("eat"));SaveCamp();
    }
    bool FromFord()const{return Tale.Bank && !Valley.Area;}
    // The caravan steps into the court facing the teacher. Leave the
    // interaction radius clear in case a second confirmation arrives.
    FVector CourtEntrance()const{return TempleStand(0)+FVector(160,0,0);}
    bool CarryingForMiriam()const{return Fisher.Mode==2 && Fisher.Scene==1;}
    bool GoToCourt(UWorld* World,APlayerController* PC,bool RestoreVisit)
    {
        if(!RestoreVisit && Tale.Day>Banks::FStory::LastDay-(FromFord()?2:6))
        {
            LifeNote=TEXT("There is no time for the return journey.");
            return false;
        }
        if(!BuildTemple(World))
        {
            ClearTemple();LifeLog(TEXT("unbuilt"));
            LifeNote=TEXT("The road is closed. No time has passed.");
            return false;
        }
        if(!RestoreVisit)
        {
            LeaveStreetForHome();StopCast();
            Tale.Journey((FromFord()?1:3)*1440+390-Tale.Minute);
        }
        Tale.Traits.InCourt=1;Panel=EPanel::Outside;MapFromJournal=Walk.Journal=Walk.Hide=false;
        TrackHome=Driving=Travelling=false;WalkRoom=0;LifeWalk=-1;ArrivalCover=0;
        TrackedInk=-1;Clock=0;EndLifeMenu(PC);
        DoorStep(PC,CourtEntrance(),0,-4);
        InkMission(142);WalkChart(0.f);VisibleTime=-1;
        Walk.Say(TEXT("JERUSALEM"),RestoreVisit?TEXT("The scribe kept your place."):TEXT("Across the court, a teacher is taking questions."),3.4f);
        LifeLog(RestoreVisit?TEXT("resume"):TEXT("depart"));
        if(!RestoreVisit)SaveCamp();
        return true;
    }
    void LeaveCourt(APlayerController* PC)
    {
        ClearTemple();Tale.Traits.InCourt=0;LifeWalk=-1;TrackedInk=-1;Clock=0;
        Tale.Journey((FromFord()?1:3)*1440);
        VisitWest(PC,Valley.Area,false);
        if(!Valley.Area && Tale.Stage==Banks::Origin)Panel=EPanel::Chronicle;
        RoomLock(PC,Panel!=EPanel::Outside);
        VisibleTime=-1;Walk.Remaining=0;
        LifeLog(TEXT("return"));SaveCamp();
    }
    bool RevisionWait()const{return Tale.Traits.Lessons==3 && Tale.Traits.StudyWait()>0;}
    void StudyAnswer(APlayerController* PC,int N)
    {
        auto& Skill=Tale.Traits;
        const int I=Skill.Lessons;
        const auto& Case=CourtCase(I);
        if(N!=Case.Step[Skill.StudyStep].Right)
        {
            Rethink=true;LifeLog(TEXT("retry"));return;
        }
        EndLifeMenu(PC);
        const int Prior=Skill.Intelligence;
        if(Skill.StudyStep<2)
        {
            ++Skill.StudyStep;Tale.Advance(15);
            Walk.Say(Case.Passage,*FString::Printf(TEXT("Take your notes to the %s."),StationName(LessonStation())),3.f);
            LifeLog(TEXT("answer"));
        }
        else if(Tale.Study(I))
        {
            Tale.Advance(15);
            const auto* Reward=Prior<Skill.Intelligence?TEXT("INTELLIGENCE   +5"):TEXT("CASE COMPLETED");
            Walk.Say(Reward,Case.Result,5.f);LifeLog(TEXT("learned"));
        }
        SaveCamp();
    }
    FVector LoadTarget()const
    {
        return Delivery>=135?BedDoor(Delivery-130,false).Step:MealSpot(Delivery==132?133:132);
    }
    void LiftSack(int Start)
    {
        InkMission(Start);
        if(!Tale.Open()){Walk.Say(TEXT("CLOSED"),TEXT("The carriers work by day, after the Sabbath."));return;}
        if(!Tale.Traits.Ready()){Walk.Say(TEXT("A HEAVY BASKET"),TEXT("Eat or rest first. I need 25 health and strength."));return;}
        if(Tale.Traits.WorkWait())
        {
            Walk.Say(TEXT("A DAY'S WORK"),*(TEXT("Another load in ")+HoursLeft(Tale.Traits.WorkWait())));return;
        }
        Delivery=Start;TrackHome=Driving=Travelling=false;LifeWalk=-1;
        Walk.Remaining=0;LifeLog(TEXT("pickup"));
    }
    void PutSackDown()
    {
        // A promised delivery can finish after the stalls close. Recheck the
        // carrier's condition after the walk, before touching pay or training.
        if(Delivery==132 || Delivery==133)InkMission(Delivery==132?133:132);
        Delivery=0;LifeWalk=-1;
        if(!Tale.Train()){Walk.Say(TEXT("CARRIER"),TEXT("The basket went back. Eat or rest before picking it up again."));return;}
        const int Pay=Tale.Traits.Learned()?3:2;
        Tale.Coins+=Pay;Tale.Advance(35);
        Walk.Say(TEXT("DELIVERED"),*FString::Printf(TEXT("%d copper   /   Strength capacity %d     Health capacity %d"),
            Pay,Tale.Traits.MaxStrength,Tale.Traits.MaxHealth),4.f);
        LifeLog(TEXT("deliver"));SaveCamp();
    }
    // Only the isolated test drives a pawn. All station range checks, costs,
    // doors, availability and answers are handled by the regular game.
    void SurveyLife(APlayerController* PC)
    {
        if(!Survey || LifeWalk<0)return;
        FVector Dest=Delivery?LoadTarget():TempleStand(LifeWalk);
        if(Delivery<135 && Delivery)Dest.Y=0.;
        const FVector D=Dest-Walk.Location;
        if(D.Size2D()<=24.)
        {
            if(auto* Movement=PC->GetPawn()->GetMovementComponent())Movement->StopMovementImmediately();
            const auto Look=Delivery?LoadTarget():TempleSpot(LifeWalk);
            PC->SetControlRotation(FRotator(Delivery?-13:-23,(Look-Walk.Location).Rotation().Yaw,0));
            LifeWalk=-1;LifeLog(TEXT("arrive"));return;
        }
        PC->SetControlRotation(FRotator(-7,D.Rotation().Yaw,0));
        PC->GetPawn()->AddMovementInput(D.GetSafeNormal2D(),FMath::Clamp(D.Size2D()/75.,.3,1.));
    }
    bool LifeInput(UWorld* World,APlayerController* PC,float Dt)
    {
        // Delivery and meal menus can return before the street director
        // ticks. Resume the same line at its frozen age on closing the book.
        if((Delivery && (Walk.Journal || Panel==EPanel::Map)) || LifeMenu!=ELife::None)PauseStreet();
        auto Key=[&](const FKey& K){return PC->WasInputKeyJustPressed(K);};
        const bool Confirm=Key(EKeys::E)||Key(EKeys::Enter);
        const bool Cancel=Key(EKeys::BackSpace);
        const int Number=Key(EKeys::One)?1:Key(EKeys::Two)?2:Key(EKeys::Three)?3:
                         Key(EKeys::Four)?4:Key(EKeys::Five)?5:Key(EKeys::Six)?6:0;
        auto& T=Tale.Traits;
        if(T.InCourt)
        {
            WeatherTick(Dt,!Tale.Daylight());
            const FVector Local=Walk.Location-TempleBase();
            if(Local.Z< -30 || Local.Z>365 || FMath::Abs(Local.X)>1430. || FMath::Abs(Local.Y)>1120.)
            {
                LifeWalk=-1;EndLifeMenu(PC);DoorStep(PC,CourtEntrance(),0,-4);LifeLog(TEXT("recover"));
            }
            CourtCompany(World,Dt);
        }
        if(LifeMenu!=ELife::None)
        {
            if(Cancel || (LifeMenu==ELife::Food && Key(EKeys::G)))
            {
                EndLifeMenu(PC);LifeLog(TEXT("cancel"));return true;
            }
            if(LifeMenu==ELife::Food && Number>=1 && Number<=4)HaveMeal(PC,Number-1);
            else if(LifeMenu==ELife::Question && Number>=1 && Number<=3)StudyAnswer(PC,Number);
            else if(LifeMenu==ELife::Pilgrimage && Confirm && CanTravelHere())GoToCourt(World,PC,false);
            return true;
        }
        if(!T.InCourt && Panel==EPanel::Map && Key(EKeys::Nine) && CanTravelHere())
        {
            LifeMenu=ELife::Pilgrimage;RoomLock(PC,true);LifeLog(TEXT("road"));return true;
        }
        // The two instance types don't process outside-world interactions.
        if(T.InCourt || Delivery)
        {
            if(Key(EKeys::H) && !Walk.Journal && Panel==EPanel::Outside)Walk.Hide=!Walk.Hide;
            if(!Walk.Hide)
            {
                if(ChartControls(PC))return true;
                if(Panel==EPanel::Map)
                {
                    if(Key(EKeys::M)||Key(EKeys::J)||Cancel)
                    {
                        Panel=EPanel::Outside;Walk.Journal=MapFromJournal||Key(EKeys::J);MapFromJournal=false;
                        RoomLock(PC,Walk.Journal);LogTime(TEXT("map-close"));
                    }
                    return true;
                }
                if(Key(EKeys::M))
                {
                    LifeWalk=-1;OpenChart(Walk.Journal && Spread==3);
                    MapFromJournal=Walk.Journal;Walk.Journal=false;Panel=EPanel::Map;
                    RoomLock(PC,true);LogTime(TEXT("map"));return true;
                }
                if(Key(EKeys::J) || (Walk.Journal && Cancel))
                {
                    LifeWalk=-1;Walk.Journal=!Walk.Journal;Spread=0;
                    RoomLock(PC,Walk.Journal);LogTime(Walk.Journal?TEXT("journal"):TEXT("close"));return true;
                }
                if(Walk.Journal)
                {
                    if(Number){Spread=Number-1;if(Spread==3)OpenChart();LogTime(TEXT("sheet"));}
                    return true;
                }
            }
            LiveClock(Dt);WalkChart(Dt);
            if(Delivery)
            {
                // Both hands are busy, but the street keeps moving. The journal
                // and map return above, so reading never advances a scene.
                StreetTick(World,PC,Dt);
                District(World,Dt);DashMarket(World,PC,Dt);
            }
            if(Walk.Hide)return true;
            if(Survey)
            {
                if(T.InCourt && Key(EKeys::F10))
                {
                    ClearTemple();CheckRoomResume(World,PC);return true;
                }
                if(Key(EKeys::P))LifeWalk=Delivery?0:LessonStation();
                if(T.InCourt && Key(EKeys::U))LifeWalk=0;
                SurveyLife(PC);
            }
            if(Delivery)
            {
                if(Cancel)
                {
                    Delivery=0;LifeWalk=-1;Walk.Say(TEXT("CARRIER"),TEXT("The basket goes back on the cart."));LifeLog(TEXT("drop"));
                }
                else if(Confirm && FVector::Dist2D(LoadTarget(),Walk.Location)<=335.)PutSackDown();
                else if(Confirm)LifeLog(TEXT("miss"));
                return true;
            }
            if(Confirm)
            {
                LifeWalk=-1;
                if(FVector::Dist2D(Walk.Location,TempleSpot(0))<=236.)LeaveCourt(PC);
                else if(FVector::Dist2D(Walk.Location,TempleSpot(LessonStation()))>220.)
                {
                    LifeLog(TEXT("miss"));Walk.Say(TEXT("STUDY"),StationName(LessonStation()),2.f);
                }
                else if(!Tale.Daylight())Walk.Say(TEXT("THE COURT"),TEXT("The teachers return at first light."));
                else if(RevisionWait())Walk.Say(TEXT("RETURN LATER"),*(TEXT("The next exercise opens in ")+HoursLeft(T.StudyWait())));
                else
                {
                    InkMission(143+T.Lessons);
                    LifeMenu=ELife::Question;RoomLock(PC,true);Rethink=false;Walk.Remaining=0;LifeLog(TEXT("ask"));
                }
                return true;
            }
        }
        if(!Walk.Hide && !Walk.Journal && Panel==EPanel::Outside && !AtBed && Doze<=0 &&
           (T.InCourt || Tale.BedSite || CanReachHome()))
        {
            if(Key(EKeys::G))
            {
                FoodId=MealHere();WalkRoom=0;LifeWalk=-1;Travelling=Driving=false;
                if(FoodId>0)InkMission(FoodId);
                LifeMenu=ELife::Food;RoomLock(PC,true);LifeLog(TEXT("table"));return true;
            }
            if(Key(EKeys::N) && !T.InCourt && !Tale.BedSite && !CarryingForMiriam())
            {
                const int Spot=MealHere();
                if(Spot>0 && Spot!=134){LiftSack(Spot);return true;}
            }
        }
        return T.InCourt!=0;
    }
