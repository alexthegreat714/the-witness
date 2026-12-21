// Three public cases and a later copyist's exercise. Each keeps its own
// place through a saved lesson number and station. All dialogue is original.
    struct FCourtCase
    {
        const TCHAR *Title,*Passage;
        struct FQuestion
        {
            const TCHAR *Story,*First,*Second,*Third;
            int Right;
            const TCHAR *Clue;
        } Step[3];
        const TCHAR *Result;
    };
    static const FCourtCase& CourtCase(int I)
    {
        static const FCourtCase Scrolls[]={
            {TEXT("Two stones"),TEXT("Lev 19:35-36"),
             {{TEXT("A merchant buys grain with one weight and sells it with another. The heavier stone bears the same mark. What do you take to the teacher?"),
               TEXT("His price list"),TEXT("Both stones"),TEXT("The name of his village"),2,TEXT("Compare the measures that carry the same mark.")},
              {TEXT("The merchant puts the heavier stone on the balance when buying. Which way does the extra grain go?"),
               TEXT("Into the merchant's store"),TEXT("Back to the grower"),TEXT("Neither side gains"),1,TEXT("More grain must be added to lift the heavier stone.")},
              {TEXT("The grower is gone. The clerk wants the day's figures. What should you enter?"),
               TEXT("One weight for each village"),TEXT("Tomorrow's price"),TEXT("A single tested measure and the grain owed"),3,TEXT("Write a measure the grower can check on his return.")}},
             TEXT("The clerk sets aside the missing grain for its owner.")},
            {TEXT("Before sunset"),TEXT("Dt 24:10-13"),
             {{TEXT("A man has borrowed seed. His work cloak is the pledge. The lender asks you to go into the house and take it."),
               TEXT("Wait outside for him to bring it"),TEXT("Search the sleeping mat"),TEXT("Take his son's cloak"),1,TEXT("The man who borrowed decides what leaves his house.")},
              {TEXT("He offers his only cloak. He sleeps outside the walls. Which deadline goes on the tablet?"),
               TEXT("After the harvest"),TEXT("Return the cloak by sunset"),TEXT("The next market day"),2,TEXT("Think about what he will sleep in tonight.")},
              {TEXT("A scribe has struck out the loan because the cloak went back. What did the lender actually return?"),
               TEXT("The seed"),TEXT("Both the loan and the pledge"),TEXT("The pledge alone"),3,TEXT("One line records the debt. Another records the cloak.")}},
             TEXT("The man has his cloak for the night. The seed remains on account.")},
            {TEXT("At the gate"),TEXT("Dt 19:15-18"),
             {{TEXT("Two names appear beside a charge of theft. One man says he heard the account from the other. What is missing?"),
               TEXT("A larger fine"),TEXT("Another independent witness"),TEXT("The tax farmer's seal"),2,TEXT("Two copies of the same story have one source.")},
              {TEXT("A second traveler comes forward. He saw a donkey by the gate but did not see its rider. Which words can you copy under his name?"),
               TEXT("The rider stole grain"),TEXT("He knew the rider"),TEXT("He saw a donkey by the gate"),3,TEXT("Record only what his own eyes saw.")},
              {TEXT("The man accused says he was at the well. A guard is already reaching for him. What should the elders do next?"),
               TEXT("Examine the accounts before judgment"),TEXT("Convict on the first account"),TEXT("Ask which family is richer"),1,TEXT("One person's accusation cannot settle the charge.")}},
             TEXT("The elders call the water carrier. The guard steps back.")},
            {TEXT("The last wage"),TEXT("Dt 24:14-15"),
             {{TEXT("A laborer comes for his pay at sundown. He lives across the border. Which entry belongs beside his name?"),
               TEXT("No pay for a stranger"),TEXT("The same daily wage owed"),TEXT("Half the agreed wage"),2,TEXT("Read the line about the stranger in the town.")},
              {TEXT("The foreman promises to settle at the next feast. The worker has no food left. When is his wage due?"),
               TEXT("Today, before sunset"),TEXT("When the vineyard sells"),TEXT("At the next feast"),1,TEXT("The family depends on what he earned today.")},
              {TEXT("Three men earned two copper each. The steward gave you eight. What do the accounts show?"),
               TEXT("All eight paid"),TEXT("Four paid, four left"),TEXT("Six paid, two left"),3,TEXT("Count two copper for each of three workers.")}},
             TEXT("Three day laborers leave the court with their wages.")}
        };
        return Scrolls[I];
    }
    const TCHAR* LessonTitle(int I)const{return CourtCase(I).Title;}
    int LessonStation()const{return 1+(Tale.Traits.Lessons+Tale.Traits.StudyStep)%3;}
    static const TCHAR* StationName(int I)
    {
        const TCHAR* Labels[]={TEXT("Return gate"),TEXT("Reading desk"),TEXT("Lesson bench"),TEXT("Writing desk")};
        return Labels[I];
    }
    void CourtCompany(UWorld* World,float Dt)
    {
        // Bring three members of the existing animated cast into the portico.
        // District restores each to their usual place on return.
        const FVector Feet[]={{138,-839,0},{921,-175,45},{-138,839,0}};
        const double Yaws[]={122,135,-60};
        constexpr int PeopleHere[]={6,1,11};
        for(int I=0;I<3;++I)
        {
            const int J=PeopleHere[I];
            const auto& V=Banks::People[J];
            const auto& B=Shore::Bodies[V.Model];
            const FVector Foot=TempleBase()+Feet[I];
            const FVector To=Walk.Location-Foot;
            const double Sec=World->GetTimeSeconds();
            const double Yaw=FMath::DegreesToRadians(Yaws[I]);
            const double Aim=FMath::Atan2(To.Y,To.X);
            const double Follow=FMath::Clamp((500.-To.Size2D())/260.,0.,.83);
            auto& Pivot=FacingTurns[PierCount+J];
            auto& Stance=StreetStep[J];
            if(Stance.Last<0. || Sec-Stance.Last>.3 || Sec<Stance.Last || FVector::DistSquared(Foot,Stance.Prev)>250000.)
                Pivot.Reset(Yaw);
            Stance.Prev=Foot;Stance.Last=Sec;
            const double Delta=FMath::UnwindRadians(Aim-Yaw);
            const double Request=Yaw+Follow*FMath::Clamp(Delta,-1.92,1.92)*(1.-FMath::SmoothStep(2.28,3.09,FMath::Abs(Delta)));
            Pivot.Advance(PierCount+J,Request,Walk.Journal?0.:Dt,false);
            FVisit Steps;
            Steps.Pivot=Pivot;
            Footfall(Extras[J],Steps,V.Model);
            const FQuat Rot(FVector::UpVector,Pivot.Yaw-B.Heading);
            const FVector Place=Foot+PlantOffset(Steps,Pivot.Yaw)*V.Scale-Rot.RotateVector(B.Feet*V.Scale);
            const bool Talks=LifeMenu==ELife::Question && LessonStation()==I+1;
            if(Tale.Daylight())
            {
                DriveFace(Villagers[J],J,ResidentRole(J),Sec,Dt,false);
                PerformResident(Extras[J],PierCount+J,V.Model,Sec,Dt,0,Talks,Villagers[J].Accent,false);
            }
            for(auto& Part:Extras[J])if(Part.IsValid())
            {
                Part->SetActorHiddenInGame(!Tale.Daylight());
                Part->SetActorLocationAndRotation(Place,Rot,false,nullptr,ETeleportType::TeleportPhysics);
            }
        }
    }
