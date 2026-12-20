if(Walk.Journal && Spread==5)
        {
            PaperPage(TEXT("THE WITNESS     /     NOTES"),TEXT("Along the road"),TEXT("1 Journey    2 Reports    3 Standing    4 Places    5 Skills    6 Street    J Close"));
            int Rows=0;
            for(int I=0;I<StreetCount;++I)
            {
                const int Result=Tale.Street.Result[I];
                if(!Result)continue;
                const auto& Site=StreetSites[I];
                const float X=L+42+378*(Rows/8),Y=Y0+144+46*(Rows%8);
                Text(Site.Title,X,Y,20,Paper,false,355);
                const FString Note=Result==FStreetMemory::Helped?FString(Site.Help)+TEXT("   /   +1 ")+FExperience::Name(Site.Skill):
                    Result==FStreetMemory::Asked?FString(Site.Question)+TEXT("   /   +1 Insight"):
                    Result==FStreetMemory::Left?TEXT("I stepped away."):TEXT("I listened as I passed.");
                Text(Note,X,Y+22,15,Tale.Street.Done(I)?Amber:Mist,false,355);
                ++Rows;
            }
            if(!Rows)
            {
                Lines(TEXT("People go about their day even when you pass them by."),175,22);
                Lines(TEXT("When a conversation catches your ear, move closer. Press Q to join in, or keep walking."),238,21,Mist);
            }
            return;
        }
        if(StreetFree() && (SpokeTo>=0 || ClosestPair>=0 || (HeardPair>=0 && HeardLine>=0 &&
            FVector::Dist2D(StreetCenter(HeardPair),Walk.Location)<685.)))
        {
            const int Id=SpokeTo>=0?SpokeTo:ClosestPair>=0?ClosestPair:HeardPair;
            const auto& Beat=Pairs[Id].Beat;
            const auto& Site=StreetSites[Id];
            const int Line=Beat.Line();
            const int Lift=Streaming?44:0;
            if(Mark)Heading(Valley.Area?West::Names[Valley.Area]:Fisher.Active()?Fisher.Chapter():TEXT("CAPERNAUM"),Mark->Goal);
            if(Mark && CloseTo(*Mark) && !Beat.Joined)
                Text(FString(TEXT("E   "))+Mark->Action,W-169,43,18,Paper,true,283);
            if(Line>=0 && Beat.Age<StreetDuration(Id,Line)+.29f)
            {
                Wash(C-453,H-187-Lift,906,73,.81f,109);
                Text(FString(StreetActor(Id,Line)).ToUpper(),C,H-178-Lift,16,Amber,true);
                Text(StreetWords(Id,Line),C,H-153-Lift,25,Paper,true,734);
            }
            if(Beat.Answer && Beat.Phase==FBeat::Ending)
            {
                Wash(C-273,H-90-Lift,546,43,.69f,73);
                Text(FString::Printf(TEXT("+1 %s    /    J   6   Street"),FExperience::Name(Beat.Answer==1?Site.Skill:FExperience::Insight)),C,H-79-Lift,18,Amber,true,440);
            }
            else if(Beat.Joined && Beat.CanJoin())
            {
                Wash(C-500,H-105-Lift,1000,65,.83f,69);
                Text(FString(TEXT("1   "))+Site.Help,C-197,H-93-Lift,21,Id==6 && !Tale.Coins?Mist:Paper,true,350);
                Text(FString(TEXT("2   "))+Site.Question,C+197,H-93-Lift,21,Paper,true,384);
                Text(HintId==Id && StreetHint>0?TEXT("You have no copper to spare."):TEXT("Q   Step away"),C,H-65-Lift,16,Amber,true);
            }
            else if(Beat.CanJoin() && ClosestPair==Id)
            {
                Wash(C-236,H-97-Lift,472,48,.77f,60);
                Text(TEXT("Q    Join the conversation"),C,H-85-Lift,21,Amber,true);
            }
            return;
        }
