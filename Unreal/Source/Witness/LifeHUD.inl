if(Tale.Traits.InCourt || Delivery)
        {
            const bool Student=Tale.Traits.InCourt!=0;
            const auto& SkillsNow=Tale.Traits;
            const bool Gate=Student && FVector::Dist2D(Walk.Location,TempleSpot(0))<=236.;
            const bool CanLearn=Tale.Daylight() && !RevisionWait();
            const int Station=Student && CanLearn?LessonStation():0;
            const FVector Goal=Student?TempleSpot(Station):LoadTarget();
            const FVector Direction=Goal-Walk.Location;
            const bool NearEnough=Direction.Size2D()<=(Student?220.:335.);
            const TCHAR* Dest=Student?StationName(Station):Delivery==132?TEXT("Fish stall"):Delivery==133?TEXT("Bakery"):LodgingName();
            Heading(Student?TEXT("JERUSALEM     /     TEMPLE COURT"):TEXT("DAY WORK     /     CARRIER"),
                Student?CanLearn?LessonTitle(SkillsNow.Lessons):TEXT("The road home"):Dest);
            Wash(W-410,28,392,43,.78f,55);
            Text(Student?TEXT("J   Journal      M   Map      E   At the gate to leave"):TEXT("Backspace    Set the basket down"),W-211,41,16,Paper,true,324);
            const double Angle=FMath::DegreesToRadians(FMath::FindDeltaAngleDegrees(PC->GetControlRotation().Yaw,Direction.Rotation().Yaw));
            const float A=FMath::Sin(Angle),B=-FMath::Cos(Angle);
            const float Base=C-182;
            Wash(C-259,103,518,51,.78f,55);
            for(float Sign:{-1.f,1.f})Stroke(Base+9*A,127+9*B,Base-7*A+Sign*B*7,127-7*B-Sign*A*7,Amber,2);
            Text(FString::Printf(TEXT("%s    /    %d m"),Dest,FMath::CeilToInt32(Direction.Size2D()/100.)),C+8,114,23,Paper,true,320);
            FVector2D Point;
            if(!NearEnough && PC->ProjectWorldLocationToScreen(Goal,Point,true) && Point.Y/S>177 && Point.Y/S<H-145)
            {
                Gem(Point.X/S,Point.Y/S,10,Ink);Gem(Point.X/S,Point.Y/S,8,Amber);
            }
            if(Walk.Remaining>0)
            {
                Wash(C-475,H-245,950,76,.8f,90);
                Text(Walk.Speaker,C,H-235,16,Amber,true,723);
                Text(Walk.Quote,C,H-211,21,Paper,true,796);
            }
            else if(Delivery && HeardPair>=0 && HeardLine>=0 && StreetEar.Clear)
            {
                const auto& Conversation=Pairs[HeardPair].Beat;
                if(Conversation.Age<StreetDuration(HeardPair,HeardLine)+.29f)
                {
                    Wash(C-453,H-242,906,73,.81f,109);
                    Text(FString(StreetActor(HeardPair,HeardLine)).ToUpper(),C,H-233,16,Amber,true);
                    Text(StreetWords(HeardPair,HeardLine),C,H-208,25,Paper,true,734);
                }
            }
            if(Student && TrackedInk>=0 && TrackedInk!=143+SkillsNow.Lessons && Walk.Remaining<=0)
                DrawBearing(HUD,PC,S,C,H);
            if(Gate || NearEnough || !CanLearn || Delivery)
            {
                FString Line;
                if(Gate)Line=FromFord()?TEXT("E   Back to the Jordan   /   One day"):TEXT("E   Back to Galilee   /   Three days");
                else if(!Student)Line=NearEnough?TEXT("E    Hand over the basket"):TEXT("Carry the basket to the marked place");
                else if(!Tale.Daylight())Line=TEXT("Study resumes at first light.");
                else if(RevisionWait())Line=TEXT("Next exercise in ")+HoursLeft(SkillsNow.StudyWait());
                else Line=FString(TEXT("E    Study    /    "))+CourtCase(SkillsNow.Lessons).Passage;
                Wash(C-333,H-112,666,54,.82f,73);
                Text(Line,C,H-98,22,Paper,true,525);
            }
            if(SaveError)Text(TEXT("Checkpoint failed"),C,24,19,Amber,true);
            return;
        }
        if(!Riding && !AtBed && !Doze && !Walk.Hide && (Tale.BedSite || CanReachHome()))
        {
            const int Stall=MealHere();
            if(Stall>=0 || !Tale.Traits.Ready())
            {
                const TCHAR* Label=Stall==0?TEXT("G   Eat at the table"):Stall==134?TEXT("G   Camp kettle"):
                    Stall<0?TEXT("G   Eat     /     T   Find a bed"):
                    !Tale.Open()?TEXT("G   Food    /    Stalls closed"):
                    Tale.Traits.WorkWait() || CarryingForMiriam()?TEXT("G   Food"):TEXT("G   Food     N   Carry a load");
                Wash(W-332,81,326,38,.75f,48);
                Text(Label,W-169,91,17,Amber,true,242);
            }
        }
