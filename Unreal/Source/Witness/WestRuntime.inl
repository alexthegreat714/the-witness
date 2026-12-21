Shore::FStop WestMark{};
    int Trade=-1,Trail=-1;
    int SurveyLeg=-1;
    float ArrivalCover=0.f;
    // Exercise the four public roads with the movement component, including
    // the two bends in each. This runs only inside the save-isolated test.
    void WalkCircuit(APlayerController* PC)
    {
        const FVector P=Walk.Location;
        const int Leg=SurveyLeg;
        const int Axis=Leg==1||Leg==3?1:0;
        const double Length=Axis?19000.:19500.;
        const double Step=Leg==0?P.X:Leg==1?P.Y-West::South:Leg==2?-P.X:Leg==3?West::South+19000.-P.Y:P.X+19500.;
        const double Distance=Leg==0?0:Length;
        if(Step>=Distance-32)
        {
            ++SurveyLeg;
            UE_LOG(LogTemp,Display,TEXT("WEST walked leg %d at %.0f %.0f"),Leg,P.X,P.Y-West::South);
            if(SurveyLeg>4){SurveyLeg=-1;UE_LOG(LogTemp,Display,TEXT("WEST loop complete"));}
            return;
        }
        const double T=FMath::Min(Step+135.,Distance);
        auto Smooth=[](double F){F=FMath::Clamp(F,0.,1.);return F*F*(3-2*F);};
        const double D=Leg==3 || Leg==4?Length-T:T;
        const double Curve=FMath::Sin(2.*UE_DOUBLE_PI*D/Length)*Smooth((D-3700.)/1700.)*Smooth((Length-3700.-D)/1700.);
        const double X=Leg==0?T:Leg==1?425*Curve:Leg==2?-T:Leg==3?-19500-680*Curve:T-19500;
        const double Y=Leg==0?0:Leg==1?T:Leg==2?19000+810*Curve:Leg==3?19000-T:-475*Curve;
        const FVector Delta(X-P.X,Y+West::South-P.Y,0);
        PC->SetControlRotation(Delta.Rotation());PC->GetPawn()->AddMovementInput(Delta.GetSafeNormal(),1);
    }
    bool Receipt=false,Travelling=false;
    EPanel BeforeMap=EPanel::Outside;
    TArray<TWeakObjectPtr<AStaticMeshActor>> TownParts[UE_ARRAY_COUNT(West::Actors)];
    void FillValley(UWorld* World)
    {
        for(int I=0;I<UE_ARRAY_COUNT(West::Actors);I++)
        {
            TownParts[I].Reset();
            for(auto& Part:Cast[West::Faces[I]])
            {
                if(!Part.IsValid())continue;
                auto* Source=CastChecked<AStaticMeshActor>(Part.Get())->GetStaticMeshComponent();
                auto* Townsperson=World->SpawnActor<AStaticMeshActor>();
                if(!Townsperson)continue;
                auto* C=Townsperson->GetStaticMeshComponent();
                C->SetMobility(EComponentMobility::Movable);
                C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                C->SetStaticMesh(Source->GetStaticMesh());
                for(int J=0;J<Source->GetNumMaterials();J++)C->SetMaterial(J,Source->GetMaterial(J));
                C->SetBoundsScale(1.42f);
                Townsperson->SetActorScale3D(FVector(.89+.026*((I*7)%6)));
                Townsperson->SetActorHiddenInGame(true);
                TownParts[I].Add(Townsperson);
            }
            FitSteps(TownParts[I]);
        }
    }
    void WestGoal()
    {
        Trail=Valley.Next(Valley.Area);
        if(Trail>=0)
        {
            WestMark={West::Feet(Trail)+FVector(0,0,175),Banks::Work[Trail].Prompt,TEXT("Speak"),381};
            return;
        }
        // Signpost the next unfinished stop in an easy circuit.
        constexpr int Circuit[]={1,4,2,6,7,3,5};
        int Start=0;while(Start<7&&Circuit[Start]!=Valley.Area)Start++;
        for(int J=1;J<=7;J++)
        {
            int A=Circuit[(Start+J)%7];
            if(Valley.Next(A)<0)continue;
            auto P=West::Centers[A];
            WestMark={{P.X,P.Y+West::South,P.Z+155},West::Names[A],TEXT("Road map"),323};
            return;
        }
        const auto& P=West::Centers[Valley.Area];
        WestMark={{P.X,P.Y+West::South,P.Z+158},TEXT("All 13 stops complete"),TEXT("Road map"),355};
    }
    void VisitWest(APlayerController* PC,int I,bool PassTime=true)
    {
        Trade=-1;Trail=-1;Travelling=false;Driving=false;
        Walk.Journal=false;Walk.Remaining=0;Walk.Hide=false;
        ArrivalCover=I&&!Valley.Area?1.37f:0.f;
        Valley.Area=I;
        if(!I)
        {
            ReturnToLand(PC,true);
            if(Test)UE_LOG(LogTemp,Display,TEXT("WEST returned to campaign stage=%d"),Tale.Stage);
            if(Tale.Stage==Banks::Road)
            {
                LogTime(TEXT("return"));
            }
            Panel=Tale.Scene()>=0?EPanel::Chronicle:Tale.Stage==Banks::End?EPanel::Finish:Tale.Stage==Banks::Crossing?EPanel::Choice:EPanel::Outside;
            if(PassTime)SaveCamp();
            return;
        }
        Panel=EPanel::Outside;
        Valley.Visited|=1<<(I-1);
        const auto& L=West::Landings[I];
        Travel(PC,{L.X,West::South+L.Y,L.Z+161},L.Angle);
        WestGoal();
        if(PassTime)
        {
            Tale.Advance(Tale.Practice.TripMinutes());
            Walk.Say(West::Names[I],I==1?TEXT("A line has formed outside the weigh-house. The salt dealer is looking for a second pair of hands."):
                I==2?TEXT("Listen for the men in the scaffold yard. The last carrier has not been paid."):
                I==3?TEXT("At the top of the road you can smell the grapes on the stones."):
                I==4?TEXT("A driver rolls a loose wheel into the shade. He can smell the fish warming in the jars."):
                I==5?TEXT("The well rope creaks. Two families have arrived with empty skins."):
                I==6?TEXT("Someone has stacked a day's work beside the road. Two men wait to be paid."):
                TEXT("A pilgrim is eating alone beside the grove. There is room for two on the bench."),I<4?3.7f:1.68f);
            SaveCamp();
        }
        if(Test)UE_LOG(LogTemp,Display,TEXT("WEST travel area=%d"),I);
    }
    void ValleyTick(UWorld* World,float Dt)
    {
        const double Now=World->GetTimeSeconds();
        ArrivalCover=FMath::Max(ArrivalCover-Dt,0.f);
        const bool ActiveWest=Valley.Area!=0 || Fisher.InCity();
        for(int I=0;I<UE_ARRAY_COUNT(West::Actors);I++)
        {
            const auto& A=West::Actors[I];
            FVector Feet=West::Feet(I);
            const auto Distance=FVector::Dist2D(Feet,Walk.Location);
            // Town trades close with their appointment. Keep road travelers
            // and the story's city actors for their own scenes.
            const bool Present=I<9?(Fisher.InCity() || Tale.Open()):I<13 || Tale.Open() || I%3==0;
            const bool Show=ActiveWest && Distance<9100 && Present;
            for(auto& Part:TownParts[I])if(Part.IsValid() && Part->IsHidden()==Show)Part->SetActorHiddenInGame(!Show);
            if(!Show)continue;
            const auto& Body=Shore::Bodies[West::Faces[I]];
            double Heading=FMath::DegreesToRadians(A.Angle);
            if(Distance>30 && StreetAddressed(Feet))Heading=FMath::Atan2(Walk.Location.Y-Feet.Y,Walk.Location.X-Feet.X);
            WatchStreet(Feet,LaneCount+I,Heading);
            FQuat Leaning=FQuat::Identity;
            TownErrand(I,Dt,Feet,Heading);
            MerchantStride(LaneCount+I,Now,Dt,Feet,Heading,Leaning,WestWalk[I].Started?&WestWalk[I].Pivot:nullptr);
            if(!WestWalk[I].Started)WestWalk[I].Pivot=FacingTurns[PierCount+LaneCount+I];
            Footfall(TownParts[I],WestWalk[I],West::Faces[I]);
            Feet+=PlantOffset(WestWalk[I],Heading);
            PerformResident(TownParts[I],PierCount+LaneCount+I,West::Faces[I],Now,Dt,WestWalk[I].Blend,
                Distance<370 && InConversation());
            const FQuat Spin(FVector::UpVector,Heading-Body.Heading);
            const FQuat Q=Leaning*Spin;
            const FVector Base=Feet-Q.RotateVector(Body.Feet*(.89+.026*((I*7)%6)));
            for(auto& Part:TownParts[I])if(Part.IsValid())Part->SetActorLocationAndRotation(Base,Q,false,nullptr,ETeleportType::TeleportPhysics);
        }
    }
    int RevisitWest()const
    {
        int Found=-1;double D=338.;
        for(int I=0;I<13;I++)
        {
            if(!Valley.Done[I] || (I<9 && !Tale.Open()))continue;
            double Candidate=FVector::Dist2D(Walk.Location,West::Feet(I));
            if(Candidate<D){D=Candidate;Found=I;}
        }
        return Found;
    }
    const TCHAR* PriorWord(int K)const
    {
        if(K==1&&Valley.Done[0]==2)return TEXT("Ezra has heard what happened at the scale. He measures twice while you watch.");
        if(K==2&&Valley.Done[1]==1)return TEXT("The sound jar you found is already loaded.");
        if(K==3&&Valley.Done[2]==1)return TEXT("The column seal reaches the yard before you. An extra copper is waiting.");
        if(K==4)return Valley.Done[3]==3?TEXT("The seventh worker has been left off the board."):TEXT("The extra name on the board has changed the total.");
        if(K==5&&Valley.Done[4]==3)return TEXT("The cook has already told Dinah about the missing stores.");
        if(K==6&&Valley.Done[2]==2)return TEXT("The potter's seal earns you an extra copper at the press.");
        if(K==6&&Valley.Done[5]==1)return TEXT("The blue cord on your basket is recognized at once.");
        if(K==7&&Valley.Done[6]==3)return TEXT("The neighbors who paid for the feast make room for you.");
        if(K==8&&Valley.Done[7]==1)return Valley.Learned?TEXT("You remember the servant's hands on the ladle."):TEXT("A servant waves to you from the well. The water jars are full.");
        if(K==10&&Valley.Done[2]==3)return TEXT("The second driver has kept his word. The two half loads are here.");
        return TEXT("");
    }
    void WestInput(APlayerController* PC,int N,bool Confirm,bool Cancel,bool Talk,bool AdvanceKey)
    {
        using namespace Banks;
        if(Panel==EPanel::Map)
        {
            if(!CanTravelHere())return;
            if(N>=1 && N<=8)MapFromJournal=false;
            if(N>=1&&N<=7)VisitWest(PC,N);
            else if(N==8)VisitWest(PC,0);
            return;
        }
        if(Panel==EPanel::Trade)
        {
            if(Cancel || (Receipt && Confirm)){Panel=EPanel::Outside;Trade=-1;return;}
            if(!Receipt && Valley.Decide(Tale,Trade,N))
            {
                Receipt=true; WestGoal();SaveCamp();
                if(Test)UE_LOG(LogTemp,Display,TEXT("WEST complete job=%d answer=%d count=%d"),Trade,N,Valley.Count());
            }
            return;
        }
        if(Panel!=EPanel::Outside)return;
        if(Survey && PC->WasInputKeyJustPressed(EKeys::F9))SurveyLeg=0;
        if(Survey && SurveyLeg>=0)WalkCircuit(PC);
        const FVector P=Walk.Location;
        if(P.X< -25100 || P.X>4850 || P.Y-West::South< -5320 || P.Y-West::South>24320 || P.Z< -56)
        {
            VisitWest(PC,Valley.Area,false);Walk.Say(TEXT("THE ROAD"),TEXT("The marked road ends here. You turn back to the last settlement."));return;
        }
        const int Place=West::Nearest(P);
        if(Place && Place!=Valley.Area)
        {
            Valley.Area=Place;Valley.Visited|=1<<(Place-1);WestGoal();
            Walk.Say(West::Names[Place],TEXT("You recognize the landmark from your map."),2.3f);
            SaveCamp();
            if(Test)UE_LOG(LogTemp,Display,TEXT("WEST walked into %d"),Place);
        }
        if(Talk && RevisitWest()>=0)
        {
            Trade=RevisitWest();InkMission(56+Trade);Receipt=true;Panel=EPanel::Trade;return;
        }
        if(Survey && AdvanceKey){Travelling=Trail>=0;Signal=0;}
        if(Survey && Travelling && Trail>=0)
        {
            const FVector Z=West::Feet(Trail);
            const auto& L=West::Centers[Valley.Area];
            const bool AlongX=Trail==0||Trail==1||Trail==4||Trail==5||Trail==6||Trail==7||Trail==8||Trail==10||Trail==11;
            const FVector Aim(AlongX?Z.X:L.X,AlongX?West::South+L.Y:Z.Y,P.Z);
            const bool Here=FVector::Dist2D(P,Aim)<100;
            const bool Turn=!Here && ((AlongX && FMath::Abs(P.Y-West::South-L.Y)>120)||(!AlongX&&FMath::Abs(P.X-L.X)>120));
            const FVector To=(Turn?FVector(L.X,West::South+L.Y,P.Z):Aim)-P;
            const FRotator Look(-6,(Here?Z-P:To).Rotation().Yaw,0);
            PC->SetControlRotation(FMath::RInterpTo(PC->GetControlRotation(),Look,.04166f,9.f));
            if(!Here)PC->GetPawn()->AddMovementInput(To.GetSafeNormal(),1);
            else if(++Signal>=8)
            {
                Travelling=false;Signal=0;
                UE_LOG(LogTemp,Display,TEXT("WEST arrived job=%d pos=%.0f %.0f %.0f"),Trail,P.X,P.Y-West::South,P.Z);
            }
        }
        if(!Confirm||!CloseTo(WestMark))return;
        Travelling=false;
        if(Trail<0){OpenChart();ShowRoads=true;BeforeMap=EPanel::Outside;Panel=EPanel::Map;return;}
        InkMission(56+Trail);
        if(!CheckAppointment())return;
        Trade=Trail;Receipt=false;Panel=EPanel::Trade;
    }
