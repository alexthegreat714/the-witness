if(Counter.Working)
        {
            const int I=Fisher.Scene,U=Counter.Units;
            FString Title=Banks::Tally[I].Speaker,Speech,Act;
            switch(I)
            {
            case 0:
                Title=TEXT("FIRST LIGHT    /    THE CATCH");
                Speech=Counter.Sorted==0?TEXT("Tamar   /   The little one goes in Mother's basket."):
                    Counter.Sorted==1?TEXT("Tamar   /   That's the big one. The salter wants it."):
                    TEXT("Tamar   /   Where are its scales? Father says the cook will take it.");
                Act=Counter.Sorted<2?TEXT("A   Small fish           D   Large fish"):TEXT("A   Return the catfish to the lake        D   Keep it apart for the cook");
                if(Counter.Error)Speech=TEXT("Tamar   /   Look again. Compare its length with the mat.");
                break;
            case 1:
                Speech=Counter.Phase?TEXT("Miriam   /   You're selling today. What will you ask for a string?"):TEXT("Miriam   /   Three weights for the morning catch. Get the pans level.");
                if(Counter.Error)Speech=TEXT("Miriam   /   See how it leans? The beam should be level.");
                Act=Counter.Phase?FString::Printf(TEXT("Q   Less       %d copper       F   More              E   Post price"),U):
                      FString::Printf(TEXT("A   Remove       %d weights       D   Add              E   Check weight"),U);
                break;
            case 2:
                Speech=U==0?TEXT("For nothing? At least let me mend your shirt."):
                   U==1?TEXT("I have just the one copper. My pot won't take a bigger fish."):
                   TEXT("Two strings? I can't afford that. I'll go to the barley line.");
                Act=U==0?TEXT("F   Ask for a coin        E   Give her the fish"):U==1?TEXT("Q   Give freely        E   Accept one copper        F   Ask for a double order"):
                    TEXT("Q   Come down        E   End the sale");
                break;
            case 3:
                Speech=U==1?TEXT("A copper now, and a day's work if you ever come to the vats."):
                    U==2?TEXT("Your posted price is fair. Shall we settle?"):TEXT("Four? At that price I can buy the whole basket next door.");
                Act=FString::Printf(TEXT("Q   Lower       %d copper%s       F   Raise         E   %s"),Counter.Amount(Fisher),U==1?TEXT(" and work"):TEXT(""),U==3?TEXT("Let him go"):TEXT("Agree"));
                break;
            case 4:
                Speech=Fisher.Record[0]==2?TEXT("Three for the catfish. I can give you a loaf instead."):
                    TEXT("No catfish? One for the mullet. Or take my bread.");
                Act=TEXT("E   Sell for copper           Q   Trade for bread           F   Refuse");break;
            case 5:
                Speech=Counter.Phase==0?TEXT("One coin for the booth. Then you can go."):
                    Counter.Phase==2?TEXT("Yes, that's your father's name twice. Please keep your voice down."):
                    TEXT("Two lines for one boat. Compare the cuts on both leaves.");
                Act=Counter.Phase==0?(Tale.Coins?TEXT("E   Put down one copper"):TEXT("E   Charge the toll to the boat")):Counter.Phase==2?
                    TEXT("E   Invite him to supper          Q   Leave him to his father's work"):
                    FString::Printf(TEXT("A   Left   %s                  D   Right   %s"),U&1?TEXT("Hanan"):TEXT("Inspect"),U&2?TEXT("Hanan"):TEXT("Inspect"));
                break;
            case 6:
                Speech=U==3?TEXT("A voice at the oven   /   Dositheos himself! They're searching for a man from the wreck."):
                    TEXT("Miriam   /   Bring bread and oil. The baker will put the rest on our account.");
                Act=FString::Printf(TEXT("A   Bread   %s        D   Oil   %s        E   Settle up"),U&1?TEXT("packed"):TEXT("take"),U&2?TEXT("packed"):TEXT("take"));
                break;
            case 16:
                Speech=TEXT("Menahem   /   The rising moon is our mark. Tell the man at the market, 'A day's light.'");
                Act=FString::Printf(TEXT("Q   Previous        %s         F   Next         E   Take basket"),U==0?TEXT("Sheaf"):U==1?TEXT("Crescent"):TEXT("Column"));break;
            default:break;
            }
            Wash(C-560,H-181,1120,142,.81f,135);
            Text(Title,C,H-167,16,Amber,true,595);
            Text(Speech,C,H-141,26,Paper,true,885);
            Rect(C-211,H-101,422,1,Rule);
            Text(Act,C,H-85,20,Amber,true,872);
            Wash(W-304,26,296,64,.61f,36);
            if(I>0 && I!=16)Text(FString::Printf(TEXT("%d copper     /     %d owed"),Tale.Coins,Tale.Debt),W-156,37,17,Paper,true);
            Text(CounterFocused?(MutedCast?TEXT("Backspace    Step away"):TEXT("V  Replay    Backspace  Leave")):
                (MutedCast?TEXT("Walk away to leave"):TEXT("V   Replay     Walk away to leave")),W-156,62,15,Paper,true,251);return;
        }
