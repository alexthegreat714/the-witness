        if(Panel==EPanel::Visitor)
        {
            const auto& Stranger=Travelers[Visitor];
            const FString Who=FString(Origins[Visitor])+TEXT("   /   ")+Towns[Visitor];
            if(!ChatRead)
            {
                const float RowsY=StreetCaption(Who,Stranger.Title,Stranger.Body,3);
                for(int I=0;I<3;I++)StreetOption(RowsY,I,Stranger.Options[I].Label);
            }
            else
            {
                const auto& Reply=Stranger.Options[Tale.Friends[Visitor]-1];
                StreetCaption(Who,Stranger.Title,FString(Reply.Label)+TEXT("   ")+Reply.Result,0,
                    FString::Printf(TEXT("%s   %+d      /      Honor   %+d"),Factions[Reply.Group],Reply.Delta,Reply.Honor),true);
            }
            return;
        }
        if(Panel==EPanel::Chronicle || Panel==EPanel::Receipts)
        {
            const bool Result=Panel==EPanel::Receipts;
            const int K=Result?LastScene:Tale.Scene();
            const auto& Chapter=Book[K];
            const bool Cut=Tale.Young && (K==CrossIndex || K==Commitment-1 || K==3 || K==5);
            FString Tag=FString(Acts[Chapter.Act])+TEXT("     /     ")+Chapter.Place+TEXT("     /     ")+Dates[Chapter.Act];
            if(!Result && Tale.Stage==Road)
            {
                if(Tale.PassionWeek())Tag+=FString(TEXT("   /   Final week   /   "))+Days[Tale.Weekday()];
                else if(K==19)Tag+=TEXT("   /   Seven weeks later");
                else Tag+=FString::Printf(TEXT("   /   Week %d   /   %s"),Tale.Week(),Days[Tale.Weekday()]);
            }
            const FString Footer=Result?FString(TEXT("E   Continue      J   Journal")):
                K==9?FString(TEXT("1 - 3   Enter the final week      M   Travel first      J   Journal")):
                FString::Printf(TEXT("1 - 3   Choose      J   Journal       /       %s       %d of %d"),K>=20?TEXT("Origin"):TEXT("Road"),K>=20?(K-20)%4+1:K+1,K>=20?4:20);
            PaperPage(Tag,Chapter.Title,Footer);
            if(Result)
            {
                const auto& A=Chapter.Options[LastDecision-1];
                Lines(Signed(),155,19,Amber);
                Lines(Cut?TEXT("You leave the hardest part of that day outside the telling."):A.Label,198,21);
                Lines(Cut?(K==CrossIndex && LastDecision==2?TEXT("Mattan's family asks you to sit with them. He will not be coming home."):TEXT("You hear what happened later, in a quiet room. The city remembers your decision.")):A.Result,262,24,Paper,62);
                Lines(FString::Printf(TEXT("%s   %+d      /      Honor   %+d"),Factions[A.Group],A.Delta,A.Honor),409,20,Amber);
                if(K==Commitment)Lines(TEXT("Your place in Jerusalem is settled."),460,18,Mist);
                if(K==CrossIndex)Lines(TEXT("The sun goes down. The city rests through the Sabbath."),460,18,Mist);
                return;
            }
            const TCHAR* StoryText=Chapter.Body;
            if(Cut)
            {
                if(K==CrossIndex)StoryText=TEXT("The camera stays by the city wall. Mattan is struggling on the road. You can still ask for help.");
                else if(K==3)StoryText=TEXT("Word reaches the courtyard that John has died. Some want to hurry the news to the villages. Others want witnesses.");
                else if(K==5)StoryText=TEXT("You hear two terrible reports from Jerusalem. People want to know whose families are missing.");
                else StoryText=TEXT("A clerk asks you to keep a list of visitors. A family asks you to keep their guest's whereabouts private.");
            }
            Lines(StoryText,147,21,Paper,71);
            const TCHAR* Trace=Tale.Echo(K);
            if(K==0)Trace=Truth[Tale.Testimony-1];
            if(K==19)Trace=Tale.Side==0?TEXT("You stand among the prisoners' families."):Tale.Side==1?TEXT("A temple clerk lets you through to the steps."):TEXT("Your place is by the traders' baskets.");
            if(Fisher.Mode && *Fisher.Kin.Echo(K))Trace=Fisher.Kin.Echo(K);
            if(Fisher.Mode && K==15)
                Trace=Fisher.Record[27]==2?TEXT("Eleazar joined Barabbas in Jerusalem. He still won't tell you who shared his cell."):
                    Fisher.Record[27]==1?TEXT("A message from Eleazar in the lockup. 'I told Barabbas my brother would come.'"):
                    Fisher.Record[27]==4?TEXT("Eleazar is with Barabbas now. He asks if you can bring everyone home alive a second time."):
                    TEXT("The fish seller says Eleazar joined Barabbas. You have to ask him to repeat it.");
            Lines(Trace,269,17,Mist,87);
            for(int I=0;I<3;I++)
            {
                const TCHAR* Caption=Chapter.Options[I].Label;
                if(Cut && K==Commitment-1 && I==0)Caption=TEXT("Leave the visitor list with the clerk.");
                Pick(I+1,Caption,335+59*I);
            }
            return;
        }
        if(Panel==EPanel::Finish)
        {
            PaperPage(TEXT("PENTECOST     /     JERUSALEM     /     AD 33"),Signed(),TEXT("1   Return to Capernaum     2   Return to the Jordan     J   Journal"));
            int Choice=Tale.Route?Tale.Picked[19+4*Tale.Route]:Tale.Allegiance;
            Lines(Fisher.Mode?Fisher.Company():Payoff[Tale.Route][FMath::Clamp(Choice-1,0,2)],151,22);
            Lines(Tale.Picked[CrossIndex]==2?TEXT("Mattan never made it home. His sister keeps his place by the door."):TEXT("Mattan is here. He leans on your shoulder to see over the crowd."),232,21);
            if(!Tale.Route)Lines(Fisher.Mode && Fisher.Captured?TEXT("We never heard what became of the man Dositheos took."):Tale.Alive()?TEXT("The wounded man lived to tell his own story."):TEXT("The man from the shelter died before the cart could leave."),304,19,Mist);
            Lines(FString(TEXT("You stood with "))+Factions[Tale.Best()]+TEXT("."),352,19,Amber);
            Lines(Book[19].Options[FMath::Clamp(Tale.Picked[19]-1,0,2)].Result,402,22);
            return;
        }
        if(Panel==EPanel::Choice)
        {
            const TCHAR *Title=TEXT(""),*Body=TEXT(""),*A=TEXT(""),*B=TEXT(""),*D=TEXT("");
            switch(Tale.Stage)
            {
            case Customs:
                Title=TEXT("A boat for four coppers");
                Body=TEXT("The boy at the booth is your age. He runs his finger down the tally. His father will take the boat unless you pay or give the court a day of work.");
                A=Tale.Coins<4?TEXT("Pay in full    /    Need four coppers"):TEXT("Pay the four coppers.");
                B=TEXT("Sign on for a day's work. Halve the debt.");D=TEXT("Refuse to sign. Let the collector come.");break;
            case Refuge:
                Title=TEXT("Someone under the cloth");
                Body=Tale.Young?TEXT("Your brother asks you to hide a stranger who needs help. You hear people asking questions in the lane."):TEXT("The man on the cot was hurt in a raid. Your brother has brought him here, and Antipas's men are asking who took him in.");
                A=TEXT("Hide him and leave the last loaf.");B=TEXT("Bring a neighbor in to help.");D=TEXT("Take a reward for giving the clerk his name.");break;
            case Caravan:
                Title=TEXT("Room in the cart");
                Body=Tale.Aid==3?TEXT("The man on the cot is getting weaker. The driver says he can still get both men out, for a price. The clerk offers to cancel your debt for your brother."):TEXT("The rebels will take your brother. The clerk wants him in custody. A driver offers a way out for both men if you can meet his price.");
                A=TEXT("Send your brother to the rebels.");B=TEXT("Hand him over to the court. Clear the debt.");
                D=Tale.Trust[6]>=2?TEXT("Call in a favor from the traders. Send both."):TEXT("Pay the driver two coppers to take both.");break;
            case Gate:
                Title=TEXT("The road south");
                Body=Tale.Wanted>=2?TEXT("They have your description. A delay and a toll await you at the gate. Your brother's friends want a report on John."):TEXT("The caravan waits for your answer. Bring back word of the man who has drawn these people into the wilderness.");
                A=TEXT("Leave for the Jordan.");B=TEXT("Stay a little longer.");break;
            case Report:
                Title=TEXT("Whose account?");
                Body=TEXT("The courier has heard talk of a king. He asks what you saw when the stranger came out of the water. He wants the names of the others there.");
                A=TEXT("Describe only what I witnessed.");B=TEXT("Say a king was proclaimed. Take the payment.");D=TEXT("Protect the people in the crowd.");break;
            case Crossing:
                Title=TEXT("The report goes north");
                Body=Answers[Tale.Testimony-1];
                A=TEXT("Continue through Pentecost in the story journal.");B=TEXT("Stay and explore the river.");D=TEXT("Return to Capernaum.");break;
            case After:
                Title=TEXT("A familiar road");
                Body=TEXT("You can cross between the lake and the Jordan. Your journal travels with you.");
                A=Tale.Page==20?TEXT("Read my ending."):TEXT("Open the road to Pentecost.");B=Tale.Bank?TEXT("Travel to the lake."):TEXT("Travel to the Jordan.");break;
            default:return;
            }
            const TCHAR* Region=Tale.Bank?TEXT("THE JORDAN     /     THE WILDERNESS"):TEXT("CAPERNAUM     /     THE WEST LANE");
            if(Tale.Stage!=Crossing)
            {
                const float RowsY=StreetCaption(Region,Title,Body,*D?3:2,Walk.Remaining>0?Walk.Quote:DateLine());
                StreetOption(RowsY,0,A,Tale.Available(1));StreetOption(RowsY,1,B,Tale.Available(2));
                if(*D)StreetOption(RowsY,2,D,Tale.Available(3));
                return;
            }
            PaperPage(Region,Title,TEXT("Choose a road.      J   Journal"));
            Lines(Body,154,22,Paper,68);
            Lines(Truth[Tale.Testimony-1],269,18,Amber,85);
            Pick(1,A,333,Tale.Available(1));Pick(2,B,392,Tale.Available(2));
            if(*D)Pick(3,D,451,Tale.Available(3));
            return;
        }
