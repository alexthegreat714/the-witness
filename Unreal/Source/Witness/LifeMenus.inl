if(LifeMenu==ELife::Pilgrimage)
        {
            PaperPage(TEXT("PILGRIM ROAD    /    JERUSALEM"),TEXT("The Temple court"),
                TEXT("E   Join the caravan                 Backspace   Stay here"));
            Lines(FromFord()?TEXT("One day from the Jordan. Arrive in the first hour."):
                  TEXT("Three days on the road from Galilee. Arrive in the first hour."),155,25);
            Lines(TEXT("A teacher takes questions in the portico. Bring the case from desk to bench, then put your judgment in writing."),235);
            Lines(TEXT("The caravan shares food. The journey advances the calendar. Training waits until you arrive."),337,21,Mist);
            const auto Wait=Tale.Traits.StudyWait();
            const FString TripNote=RevisionWait()?TEXT("Rest before leaving. Practice opens in ")+HoursLeft(Wait)+TEXT(" of play or sleep."):
                Wait?TEXT("New cases are open. Next Intelligence gain in ")+HoursLeft(Wait)+TEXT(" of play or sleep."):
                FString(TEXT("Return through the gate. Your current task will be waiting."));
            Lines(LifeNote.IsEmpty()?TripNote:LifeNote,450,20,Amber);
            return;
        }
        if(LifeMenu==ELife::Food)
        {
            const auto& BodyNow=Tale.Traits;
            PaperPage(TEXT("FOOD    /    TEN MINUTES"),MealName(),TEXT("Choose a serving by number                  Backspace   Leave"));
            Lines(FString::Printf(TEXT("Health %d / %d   |   Strength %d / %d   |   %d copper   |   %d bread"),
                BodyNow.Health,BodyNow.MaxHealth,BodyNow.Strength,BodyNow.MaxStrength,Tale.Coins,Tale.Bread),151,21,Paper);
            const TCHAR* Menus[]={FoodId==134?TEXT("Share camp stew     /     Free"):TEXT("Eat at the family table     /     Free"),
                TEXT("Warm bread     /     1 copper"),TEXT("Fish with lentils     /     2 copper"),TEXT("Eat a loaf from my pack")};
            float LineY=218.f;
            for(int I=0;I<4;++I)if(MealOffered(I))
            {
                Pick(I+1,Menus[I],LineY,Tale.CanEat(I));
                LineY+=58;
            }
            const FString Note=!LifeNote.IsEmpty()?LifeNote:
                BodyNow.MealWait()?TEXT("Next meal in ")+HoursLeft(BodyNow.MealWait()):
                FoodId<0?Tale.BedSite?TEXT("Move closer to the bread, beside the lamp."):TEXT("Find a stall or eat free at your lodging."):
                FoodId!=0 && FoodId!=134 && !Tale.Open()?Tale.Sabbath()?TEXT("The stalls are closed for the Sabbath."):TEXT("The stalls open at dawn."):
                TEXT("A meal helps you recover. Work or sleep while fed to build health.");
            Lines(Note,453,20,Amber);
            return;
        }
        if(LifeMenu==ELife::Question)
        {
            const auto& Course=CourtCase(Tale.Traits.Lessons);
            const int I=Tale.Traits.StudyStep;
            const auto& Prompt=Course.Step[I];
            const auto Tag=FString::Printf(TEXT("%s   /   %s   /   %d of 3"),Course.Passage,StationName(LessonStation()),I+1);
            const auto Rows=StreetCaption(Tag,Course.Title,Prompt.Story,3,
                Rethink?FString(Prompt.Clue):TEXT("1 - 3   Answer       Backspace   Step away"));
            StreetOption(Rows,0,Prompt.First);
            StreetOption(Rows,1,Prompt.Second);
            StreetOption(Rows,2,Prompt.Third);
            return;
        }
