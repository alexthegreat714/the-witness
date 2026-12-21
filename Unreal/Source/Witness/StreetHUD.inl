if(StreetFree() && ((!TrackHome && !AtDoor()) || SpokeTo>=0) &&
            (SpokeTo>=0 || ClosestPair>=0 || (HeardPair>=0 && HeardLine>=0 && StreetEar.Clear)))
        {
            const int Id=SpokeTo>=0?SpokeTo:StreetEar.Clear?HeardPair:ClosestPair;
            const auto& Beat=Pairs[Id].Beat;
            const auto& Site=StreetSites[Id];
            const int Line=Beat.Line();
            const int Lift=Streaming?44:0;
            if(Mark)Heading(Valley.Area?West::Names[Valley.Area]:Fisher.Active()?Fisher.Chapter():TEXT("CAPERNAUM"),Mark->Goal);
            if(Mark && CloseTo(*Mark) && !Beat.Joined)
                Text(FString(TEXT("E   "))+Mark->Action,W-169,43,18,Paper,true,283);
            if(Line>=0 && Id==HeardPair && StreetEar.Clear && Beat.Age<StreetDuration(Id,Line)+.29f)
            {
                Wash(C-453,H-187-Lift,906,73,.81f,109);
                const FString Nameplate=FString(StreetActor(Id,Line)).ToUpper();
                Text(StreetEar.Focus?TEXT("LISTENING     /     ")+Nameplate:Nameplate,C,H-178-Lift,16,Amber,true);
                Text(StreetWords(Id,Line),C,H-153-Lift,25,Paper,true,734);
            }
            if(Beat.Phase==FBeat::Ending && (Beat.Answer ||
                (StreetEar.Focus && Beat.Seen && Tale.Street.Result[Id]==FStreetMemory::Heard)))
            {
                Wash(C-273,H-90-Lift,546,43,.69f,73);
                Text(TEXT("Written down    /    J   6   Street"),C,H-79-Lift,18,Amber,true,440);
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
                Text(AtCover()?TEXT("X    Leave cover to speak"):TEXT("Q    Join the conversation"),C,H-85-Lift,21,Amber,true);
            }
            return;
        }
