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
        auto DateLine=[&](){return FString::Printf(TEXT("%s    %s    /    %d copper    %d bread    %d owed"),Days[Tale.Weekday()],Periods[Tale.Period()].Title,Tale.Coins,Tale.Bread,Tale.Debt);};
        // Keep live exchanges down by the subtitles, leaving the street and
        // the speaker visible. Only the map, journal and chapter pages use paper.
        auto StreetCaption=[&](FString Speaker,FString Title,FString Speech,int Choices,
                               FString Note=FString(),bool Answered=false)
        {
            Heading(Speaker,Title);
            Wash(W-330,27,316,44,.69f,30);
            Text(LifeMenu==ELife::Question?TEXT("Backspace   Step away"):Answered?TEXT("E   Continue    /    Walk away"):TEXT("Answer by number or walk away"),W-174,39,17,Paper,true,262);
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
#include "LifeMenus.inl"
#include "Notebook.inl"
#include "LifeHUD.inl"
#include "HomeHUD.inl"
#include "HitchHUD.inl"
#include "StreetHUD.inl"
#include "WestOverlay.inl"
#include "MarketHUD.inl"
#include "FisherHUD.inl"
        if(SaveError){Rect(0,0,W,28,Ink);Text(TEXT("Checkpoint failed. This session is still playable."),C,4,18,Amber,true);}
        if(Panel==EPanel::Select)
        {
            PaperPage(TEXT("THE WITNESS     /     I     /     AD 27"),TEXT("Where do you begin?"),YoungMode?TEXT("1 - 3   Choose a beginning       Y   Younger audience on     /     gentler scenes"):TEXT("1 - 3   Choose a beginning       Y   Younger audience off     /     full story"));
            Text(TEXT("You gain experience through what you do."),L+42,Y0+152,22,Mist,false,570);
            Text(TEXT("P    Settings"),L+671,Y0+156,18,Amber,false,110);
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
        DrawBearing(HUD,PC,S,C,H);
