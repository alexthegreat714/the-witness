using namespace Banks;
        const float L=C-412, Y0=(H-592)*.5f;
        const FLinearColor Deep(.018f,.019f,.018f,.956f),Pine(.102f,.082f,.057f,.90f),Rule(.57f,.396f,.193f,.58f);
        auto Lines=[&](FString Msg,float Y,float Size=22.f,FLinearColor Color=FLinearColor(.95f,.894f,.77f),int Width=75)
        {
            TArray<FString> Words;
            Msg.ParseIntoArrayWS(Words);
            FString Line;
            for(const auto& Word:Words)
            {
                if(Line.Len()+Word.Len()+1>Width)
                {Text(Line,L+42,Y0+Y,Size,Color,false,740);Y+=Size+7;Line.Reset();}
                if(!Line.IsEmpty())Line+=TEXT(" ");
                Line+=Word;
            }
            if(!Line.IsEmpty())Text(Line,L+42,Y0+Y,Size,Color,false,740);
        };
        auto PaperPage=[&](const FString& Kind,const FString& Title,const FString& Footer)
        {
            Rect(0,0,W,H,FLinearColor(.004f,.009f,.012f,.31f));
            Rect(L+6,Y0+7,824,592,FLinearColor(0,0,0,.23f));
            Rect(L,Y0,824,592,Deep);
            Rect(L+9,Y0,3,592,Rule);
            Rect(L+16,Y0,1,592,Rule);
            for(int I=0;I<6;I++)
            {
                const float Y=Y0+56+I*96;
                Stroke(L+3,Y+4,L+22,Y-4,Rule,2);
                Stroke(L+3,Y+9,L+22,Y+1,Rule,2);
            }
            // Pen strokes of a fishing boat on the lake.
            for(int I=0;I<3;I++)
            {
                float X=L+705+I*13,Y=Y0+89+I*6;
                Stroke(X,Y,X+45,Y,Rule,1);
            }
            Stroke(L+744,Y0+40,L+744,Y0+82,Amber,1.6f);
            Stroke(L+740,Y0+50,L+721,Y0+71,Amber,1);
            Stroke(L+721,Y0+71,L+740,Y0+71,Amber,1);
            Stroke(L+740,Y0+71,L+740,Y0+50,Amber,1);
            Stroke(L+716,Y0+76,L+726,Y0+83,Amber,2);
            Stroke(L+726,Y0+83,L+759,Y0+83,Amber,2);
            Stroke(L+759,Y0+83,L+773,Y0+74,Amber,2);
            Stroke(L+716,Y0+76,L+771,Y0+76,Amber,1);
            Text(Kind,L+43,Y0+31,17,Amber,false,638);
            Text(Title,L+42,Y0+62,45,Paper,false,647);
            Rect(L+42,Y0+129,740,1,Rule);
            Rect(L+42,Y0+524,740,1,Rule);
            Text(Footer,L+42,Y0+546,18,Mist,false,743);
        };
        auto Pick=[&](int Digit,const FString& Caption,float Y,bool Enabled=true,float X=42,float Width=740)
        {
            Rect(L+X,Y0+Y+46,Width-9,1,Rule);
            Gem(L+X+17,Y0+Y+22,15,Rule);
            Text(FString::FromInt(Digit),L+X+17,Y0+Y+12,17,Amber,true);
            Text(Caption,L+X+46,Y0+Y+7,25,Enabled?Paper:Mist,false,Width-61);
        };
        auto DateLine=[&](){return FString::Printf(TEXT("%s     %02d:%02d     /     %d copper     %d bread     %d owed"),Days[(Tale.Day+(Tale.Minute>=1080))%7],Tale.Minute/60,Tale.Minute%60,Tale.Coins,Tale.Bread,Tale.Debt);};
        // Keep live exchanges down by the subtitles, leaving the street and
        // the speaker visible. Only the map, journal and chapter pages use paper.
        auto StreetCaption=[&](FString Speaker,FString Title,FString Speech,int Choices,
                               FString Note=FString(),bool Answered=false)
        {
            Heading(Speaker,Title);
            Wash(W-330,27,316,44,.69f,30);
            Text(Answered?TEXT("E   Continue    /    Walk away"):TEXT("Answer by number or walk away"),W-174,39,17,Paper,true,262);
            TArray<FString> Rows;
            while(Speech.Len()>89)
            {
                int Split=89;
                while(Split>0 && Speech[Split]!=' ')--Split;
                if(!Split)Split=89;
                Rows.Add(Speech.Left(Split));
                Speech=Speech.Mid(Split).TrimStart();
            }
            Rows.Add(Speech);
            const float Height=31+Rows.Num()*26+Choices*30+(Note.IsEmpty()?0:25);
            float Y=H-Height-26;
            Wash(C-551,Y,1102,Height,.82f,94);
            Y+=11;
            for(const auto& Line:Rows){Text(Line,C,Y,21,Paper,true,908);Y+=26;}
            if(!Note.IsEmpty()){Text(Note,C,Y+1,17,Amber,true,902);Y+=25;}
            if(Choices)Rect(C-430,Y+3,860,1,Rule);
            return Y+9;
        };
        auto StreetOption=[&](float Y,int I,const FString& Label,bool Enabled=true)
        {
            Text(FString::FromInt(I+1),C-418,Y+I*30,20,Amber,true);
            Text(Label,C-386,Y+I*30,21,Enabled?Paper:Mist,false,810);
        };
        const auto* Mark=Target();
#include "StreetHUD.inl"
#include "WestOverlay.inl"
#include "MarketHUD.inl"
#include "FisherHUD.inl"
        if(SaveError){Rect(0,0,W,28,Ink);Text(TEXT("Checkpoint failed. This session is still playable."),C,4,18,Amber,true);}
        if(Walk.Journal)
        {
            PaperPage(FString(TEXT("THE WITNESS     /     "))+Origins[Tale.Route],Signed(),TEXT("1 Journey   2 Reports   3 Standing   4 Places   5 Skills   6 Street   J Close   Shift + R Restart"));
            if(Spread==4)
            {
                const auto& Skills=Tale.Practice;
                Text(TEXT("SKILLS     /     Every four XP earns a rank, up to rank three."),L+42,Y0+150,18,Amber,false,730);
                const FString Notes[]={
                    FString::Printf(TEXT("Mend or haul nets at the landing in %d minutes."),Skills.WorkMinutes(Repair)),
                    FString::Printf(TEXT("Earn %d coppers for sorting market weights."),Skills.Wage(Scales)),
                    FString::Printf(TEXT("Copy marks for the scribe in %d minutes."),Skills.WorkMinutes(Letters)),
                    FString::Printf(TEXT("Reach a western stop by map in %d minutes."),Skills.TripMinutes())
                };
                for(int I=0;I<FExperience::SkillCount;++I)
                {
                    const float Y=Y0+193+70*I;
                    Text(FExperience::Name(I),L+42,Y,23,Paper,false,165);
                    Text(FString::Printf(TEXT("Rank %d    /    %d XP"),Skills.Rank(I),Skills.XP[I]),L+218,Y+2,18,Amber,false,236);
                    for(int B=0;B<FExperience::Top*FExperience::Step;++B)
                        Rect(L+474+24*B+(B/FExperience::Step)*6,Y+10,20,6,B<Skills.XP[I]?Amber:Pine);
                    Text(Notes[I],L+42,Y+29,18,Mist,false,730);
                }
                Text(TEXT("Make things, bargain, check accounts or help others. Every origin can learn all four."),L+42,Y0+484,17,Amber,false,738);
                return;
            }
            if(Spread==0)
            {
                Lines(DateLine(),153,20,Amber);
                Lines(Mark?FString(Mark->Goal):Tale.Stage==Banks::End?TEXT("Pentecost"):Tale.Scene()>=0?Book[Tale.Scene()].Title:TEXT("At the Jordan"),192,26);
                if(Fisher.Mode)
                {
                    const auto& K=Fisher.Kin;
                    Lines(FString::Printf(TEXT("Hanan   %+d      Miriam   %+d      Eleazar   %+d      Tamar   %+d"),Fisher.Hanan,Fisher.Miriam,Fisher.Eleazar,K.Tamar),244,20,Amber);
                    Lines(Fisher.Mode==1?TEXT("I am seventeen. Father owns a boat. The clerk owns most of what we bring ashore."):
                        Fisher.Captured?TEXT("They took the man we pulled from the water. Eleazar can't look at me."):Fisher.Record[12]?TEXT("The search is over. They left without him."):TEXT("Mother is tending to the man in the shed."),288,19);
                    Lines(Fisher.Mode==1?TEXT("Two good casts will feed the household."):Fisher.Record[27]?Fisher.Company():Fisher.Mode==3?K.Boat?TEXT("Our boat is back at the landing."):TEXT("A place on Simon's boat. The clerk's ledger. A message from Arbel."):Fisher.Chapter(),354,19,Mist);
                    if(Fisher.Mode==3)Lines(FString::Printf(TEXT("Clerk   %s      /      Road friends   %s      /      %s"),K.Friend()?TEXT("friend"):TEXT("acquaintance"),K.Network()?TEXT("yes"):TEXT("no"),K.IsUnclean(Tale)?TEXT("unclean"):TEXT("clean")),411,17,Amber);
                }
                else if(!Tale.Route)
                {
                    Lines(Tale.Debt?DebtResult[Tale.DebtChoice]:TEXT("Our boat is safe. The debt is paid."),250,20);
                    Lines(AidResult[Tale.Aid],307,20);
                    Lines(CartResult[Tale.Allegiance],366,20);
                }
                else Lines(FString(TEXT("I came from "))+Towns[Tale.Route]+TEXT(". ")+Tale.Echo(-1),254);
                if(Tale.Testimony)Lines(Truth[Tale.Testimony-1],438,20,Mist);
                else Lines(Fisher.Active()?Fisher.Mode==3?TEXT("K   Family and work      T   Wait      M   Travel"):TEXT("Follow the gold marker. Press E to interact."):TEXT("T   Wait for the next watch.   Q   Speak to someone you visited."),461,18,Mist);
            }
            if(Spread==1)
            {
                Lines(TEXT("THE STORY THAT TRAVELED NORTH"),156,17,Amber);
                Lines(Tale.News&1?TEXT("Heard at the docks and market. They say John is raising an army."):TEXT("Nobody has brought me news from the river."),191,21);
                Lines(Tale.News&2?TEXT("A letter at the copyist's shop describes crowds coming to be baptized. Nothing about soldiers."):TEXT("No letter in my hand."),273,21);
                Lines(Tale.News&4?TEXT("At the river I heard a traveler describe John's teaching about sharing clothes."):TEXT("I have not heard a witness at the Jordan."),353,21);
                if(Tale.Testimony)Lines(Truth[Tale.Testimony-1],428,19,Amber);
                if(Tale.Bank)
                {
                    int Met=0; for(int V:Tale.Friends)if(V)Met++;
                    Lines(FString::Printf(TEXT("Travelers met   %d of 7   /   Face a pilgrim and press Q."),Met),483,18,Mist);
                }
            }
            if(Spread==2)
            {
                Lines(FString::Printf(TEXT("Honor   %+d      /      Wanted   %d      /      Paid jobs   %d"),Tale.Honor,Tale.Wanted,Tale.Jobs),151,21,Amber);
                for(int I=0;I<8;I++)
                {
                    float X=L+42+380*(I%2),Y=Y0+211+(I/2)*63;
                    Text(Factions[I],X,Y,21,Paper,false,275);
                    Text(FString::Printf(TEXT("%+d"),Tale.Trust[I]),X+310,Y,20,Amber,true);
                    Rect(X,Y+32,328,2,Pine);Rect(X+164,Y+30,1,6,Paper);
                    const float D=FMath::Clamp(Tale.Trust[I]*13.f,-164.f,164.f);
                    Rect(X+164+FMath::Min(0.f,D),Y+31,FMath::Abs(D),4,D<0?Mist:Amber);
                }
                Lines(Tale.Side<0?TEXT("A public favor can cost you standing with a rival."):FString(TEXT("At Passover I stood with "))+Factions[Tale.Side],468,18,Mist);
            }
            if(Spread==3)
            {
                if(Fisher.Active())
                {
                    Lines(TEXT("CAPERNAUM    /    FROM THE LAKE TO THE WEST GATE"),154,18,Amber);
                    Lines(TEXT("Landing, olive tree, home, customs booth, salting shed, market, copyist and the road south."),202);
                    Lines(TEXT("On the water, W rows and A or D steers. V changes the view. Use E to cast and alternate A and D to haul. When the wind hits, lower the sail with E and bail with F."),284,20);
                    Lines(TEXT("After the family meal, press K to follow a lead or M to visit western Galilee. Speak to Eleazar at the caravan when you are ready to decide."),415,19,Mist);
                    return;
                }
                Lines(TEXT("M   WESTERN GALILEE     /     MAGDALA, TIBERIAS AND CANA"),154,18,Amber);
                const TCHAR* Places[]={TEXT("Boat and rack     F   Fish offshore or mend nets by the landing"),TEXT("Olive tree and bread table     Uncle, Hannah, neighbor"),TEXT("Home     Customs booth     Shelter"),TEXT("Market     F   Weigh salt       Copyist     F   Copy marks"),TEXT("Caravan     West gate     Three days to the Jordan"),TEXT("Jordan camp     Travelers     Baptism     Courier")};
                for(int I=0;I<6;I++){Gem(L+53,Y0+208+43*I,5,Amber);Text(Places[I],L+77,Y0+196+43*I,20,Paper,false,694);}
                Lines(Tale.Route || Fisher.Mode?TEXT("After your report at the Jordan, return to Capernaum for work. Stalls open from 06:00 to 18:00 except on the Sabbath."):TEXT("Stalls open from 06:00 to 18:00 except on the Sabbath. The net rack and skiff are available after you speak to the neighbor."),464,17,Mist,85);
            }
            return;
        }
        if(Panel==EPanel::Select)
        {
            PaperPage(TEXT("THE WITNESS     /     I     /     AD 27"),TEXT("Where do you begin?"),YoungMode?TEXT("1 - 3   Choose a beginning       Y   Younger audience on     /     gentler scenes"):TEXT("1 - 3   Choose a beginning       Y   Younger audience off     /     full story"));
            Text(TEXT("Choose where you start. You gain experience through what you do."),L+42,Y0+152,22,Mist,false,740);
            for(int I=0;I<BeginningCount;I++)
            {
                const auto& Opening=Beginnings[I];
                const float Y=Y0+209+103*I;
                if(I)Rect(L+42,Y-16,740,1,Rule);
                Gem(L+61,Y+25,18,Rule);
                Text(FString::FromInt(I+1),L+61,Y+14,20,Amber,true);
                Text(Origins[Opening.Route],L+103,Y,29,Paper,false,425);
                Text(Towns[Opening.Route],L+563,Y+5,19,Amber,false,216);
                Text(Opening.Hook,L+103,Y+39,19,Mist,false,677);
            }
            return;
        }
        if(Panel==EPanel::Given || Panel==EPanel::Byname)
        {
            PaperPage(FString(Origins[ChosenRoute])+TEXT("     /     ")+Towns[ChosenRoute],Panel==EPanel::Given?TEXT("Your given name"):TEXT("How do they know you?"),TEXT("Press the number beside your choice.      Backspace   Go back"));
            Lines(TEXT("Your name travels ahead of you. A father, a town or a trade will tell people where to place you."),157);
            if(Panel==EPanel::Given)for(int I=0;I<6;I++)Pick(I+1,Names[I],255+69*(I/2),true,42+378*(I%2),362);
            else for(int I=0;I<3;I++)Pick(I+1,Signature(ChosenName,ChosenRoute,I),255+69*I);
            return;
        }
        if(Panel==EPanel::Again)
        {
            PaperPage(TEXT("THE WITNESS"),TEXT("Begin another life?"),TEXT("Backspace   Keep this journey"));
            Lines(TEXT("Confirming a new byname will replace your current checkpoint. Your new character starts with no experience."),168);
            Pick(1,TEXT("Choose another origin"),327);Pick(2,TEXT("Stay with this journey"),388);return;
        }
#include "BanksBook.inl"
#include "BanksField.inl"
