if(Panel==EPanel::Map)
        {
            PaperPage(FString::Printf(TEXT("THE WITNESS     /     %d OF 13 STOPS"),Valley.Count()),TEXT("Western Galilee"),TEXT("1 - 7   Travel to a stop     8   Resume campaign     M   Close map"));
            const FLinearColor WaterInk(.024f,.102f,.136f,.86f);
            Rect(L+42,Y0+151,409,348,FLinearColor(.125f,.091f,.052f,.91f));
            // An engraved shore and nested hachures, registered to the seven routes.
            for(int I=0;I<116;I++)
            {
                float Edge=L+375+10*FMath::Sin(.105f*I)+6*FMath::Sin(.232f*I)+2*FMath::Cos(.69f*I);
                Rect(Edge,Y0+151+I*3,L+451-Edge,3,WaterInk);
                Rect(Edge-2,Y0+151+I*3,2,3,Rule);
                if(I%5==0)Stroke(Edge+9,Y0+151+I*3,Edge+25,Y0+154+I*3,Rule,1);
            }
            const FLinearColor Etch(.68f,.51f,.27f,.37f);
            for(int B=0;B<4;B++)for(int I=0;I<19;I++)
            {
                const float X=L+115+127*(B%2)+I*4;
                const float Y=Y0+246+(B/2)*112+10*FMath::Cos(.34f*I+B);
                Stroke(X,Y,X-11,Y+9+4*FMath::Sin(I*.7f),Etch,1);
                Stroke(X,Y,X+5,Y+5,Etch,1);
            }
            Text(TEXT("N"),L+66,Y0+159,16,Amber,true);
            Stroke(L+66,Y0+182,L+66,Y0+207,Amber,1);
            Gem(L+66,Y0+188,4,Amber);
            const auto Plot=[&](float X,float Y){ return FVector2D(L+335+X*.0126,Y0+207+Y*.0121); };
            auto RouteLine=[&](int A,int B)
            {
                auto From=Plot(West::Centers[A].X,West::Centers[A].Y);
                auto To=Plot(West::Centers[B].X,West::Centers[B].Y);
                Stroke(From.X,From.Y,To.X,To.Y,Rule,3);
            };
            RouteLine(1,3);RouteLine(3,7);RouteLine(6,2);RouteLine(2,1);
            auto Bend=Plot(-19500,19000),Orchard=Plot(-19500,9500),Ridge=Plot(-9750,19000);
            Stroke(Orchard.X,Orchard.Y,Bend.X,Bend.Y,Rule,3);
            Stroke(Bend.X,Bend.Y,Ridge.X,Ridge.Y,Rule,3);
            for(int I=1;I<=7;I++)
            {
                const auto& P=West::Centers[I];auto At=Plot(P.X,P.Y);
                const FLinearColor Tone=Valley.Next(I)<0?Mist:Amber;
                Rect(At.X-15,At.Y-15,30,30,Deep);Gem(At.X,At.Y,18,Tone);
                Text(FString::FromInt(I),At.X,At.Y-11,19,Tone,true);
                if(I<=3)Text(West::Names[I],At.X,At.Y+23,17,Paper,true);
                const float Y=Y0+153+(I-1)*46;
                const int Total=I<=3?3:1;int Done=0;
                for(int K=0;K<Total;K++)if(Valley.Done[I<=3?(I-1)*3+K:I+5])Done++;
                if(Valley.Area==I)Rect(L+464,Y-3,318,38,Pine);
                Text(FString::FromInt(I),L+474,Y+3,20,Amber);
                Text(West::Names[I],L+503,Y+3,20,Paper);
                Text(FString::Printf(TEXT("%d / %d"),Done,Total),L+728,Y+4,18,Tone,true);
            }
            if(Valley.Area)
            {
                auto Here=Plot(Walk.Location.X,Walk.Location.Y-West::South);
                Rect(Here.X-4,Here.Y-4,8,8,Paper);
            }
            Text(FString::Printf(TEXT("%d copper%s   /   %02d:%02d   /   %d min trip"),Tale.Coins,Tale.Coins==1?TEXT(""):TEXT("s"),Tale.Minute/60,Tale.Minute%60,Tale.Practice.TripMinutes()),L+475,Y0+482,17,Mist,false,307);
            return;
        }
        if(ArrivalCover>0.f&&(Valley.Area||Fisher.InCity())&&Panel==EPanel::Outside&&!Walk.Journal)
        {
            // Cover the initial distant material streaming after the long trip.
            float Opacity=FMath::Min(1.f,ArrivalCover*3.f);
            Rect(0,0,W,H,FLinearColor(.006f,.015f,.017f,Opacity));
            Text(TEXT("W E S T E R N    G A L I L E E"),C,H*.5f-55,17,FLinearColor(Amber.R,Amber.G,Amber.B,Opacity),true);
            Text(West::Names[Fisher.InCity()?2:Valley.Area],C,H*.5f-17,44,FLinearColor(Paper.R,Paper.G,Paper.B,Opacity),true);
            return;
        }
        if(Panel==EPanel::Trade)
        {
            const auto& JobInfo=Work[Trade];
            PaperPage(JobInfo.Speaker,JobInfo.Title,Receipt?TEXT("E   Back to the road"):TEXT("1 - 3   Answer      Backspace   Step away"));
            const bool Early=Trade==7&&(Receipt?!Valley.Learned:!Tale.Testimony);
            const bool Harvest=Trade==8&&!Valley.Learned;
            const TCHAR* Preparation[]={TEXT("Help the servants draw water."),TEXT("Set the tables by the awning."),TEXT("Ask the steward for a fee.")};
            const TCHAR* Picking[]={TEXT("Carry the invitation back to the shore."),TEXT("Stay and help the family gather grapes."),TEXT("Sell the family's guest list to the trader.")};
            const TCHAR* Prepared[]={TEXT("You lift the last bucket. A servant offers you a seat when the guests arrive."),TEXT("The steward draws a line across the dust to mark the place for the musicians."),TEXT("He pays you two coppers and sets aside a shorter table for the household.")};
            const TCHAR* Picked[]={TEXT("A child runs up the lane to show you the house. You leave with a date and a copper."),TEXT("Tirzah wraps a warm loaf in a vine leaf for the road."),TEXT("Three coppers change hands. By nightfall a stranger knows which houses will stand empty.")};
            auto ChoiceText=[&](int I){return Early?Preparation[I]:Harvest?Picking[I]:JobInfo.Reply[I].Label;};
            if(Receipt)
            {
                const int K=Valley.Done[Trade]-1;
                const auto& Answer=JobInfo.Reply[K];
                Lines(ChoiceText(K),165,22,Amber);
                Lines(Early?Prepared[K]:Harvest?Picked[K]:Answer.Result,234,23,Paper,63);
                Lines(FString::Printf(TEXT("%s   %+d       /       Honor   %+d       /       Purse   %d"),Factions[Answer.Group],Answer.Delta,Answer.Honor,Tale.Coins),357,20,Amber);
                const int Skill=FExperience::Western(Trade,K+1,Early||Harvest);
                Lines(FString::Printf(TEXT("%d of 13 stops complete     /     %s   %d XP     /     M   Map after this visit"),Valley.Count(),FExperience::Name(Skill),Tale.Practice.XP[Skill]),444,18,Mist,85);
            }
            else
            {
                Lines(Early?TEXT("Six jars stand empty beside the courtyard. A household is preparing for a wedding. You have time to help before the guests arrive."):Harvest?TEXT("Tirzah asks you to carry a wedding invitation down to the lake. A trader on the path wants to know which families will be away from home."):JobInfo.Body,152,21,Paper,72);
                Lines(PriorWord(Trade),273,17,Amber,84);
                for(int I=0;I<3;I++)Pick(I+1,ChoiceText(I),331+59*I);
            }
            return;
        }
