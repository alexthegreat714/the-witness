if(Walk.Weaving || Job>=0)
        {
            Rect(C-273,H-273,546,212,Deep);Rect(C-273,H-273,546,2,Amber);
            Text(Walk.Weaving?TEXT("Tie from left to right"):Jobs[Job],C,H-256,25,Paper,true);
            const int Count=Walk.Weaving?Tale.Knots:JobMark;
            for(int I=0;I<3;I++)
            {
                const int Code=Walk.Weaving?NetOrder[I]:Tale.Pattern(Job,I);
                const float X=C+(I-1)*116,Y=C+(Code-2)*116;
                const FLinearColor Tone=I==Count?Amber:I<Count?Paper:Mist;
                Stroke(X,H-200,Y,H-147,Tone,I==Count?3:1);
                Gem(X,H-200,6,Tone);Gem(Y,H-147,6,Tone);
                Text(FString::FromInt(Code),Y,H-137,20,Tone,true);
            }
            Text(TEXT("Follow the gold line     /     1, 2, 3      Backspace   Leave"),C,H-96,17,Mist,true);
        }
        else
        {
            if(Lake.Aboard)
            {
                Rect(C-345,H-114,690,83,Ink);
                Text(TEXT("W   Row     A / D   Steer     S   Brake     V   View     B   Return"),C,H-100,19,Paper,true,640);
                Text(AvailableJob()==Haul?TEXT("F   Haul in a net"):TEXT("Row out past the shallows to fish."),C,H-67,19,Amber,true);
            }
            else if(Mark)
            {
                Heading(Valley.Area?West::Names[Valley.Area]:Fisher.Active()?Fisher.Chapter():Tale.Bank?TEXT("THE JORDAN"):StoryHead[Tale.Stage<5?0:Tale.Stage<8?1:2],Mark->Goal);
                const bool Near=CloseTo(*Mark);
                if(Walk.Remaining<=0.f && !Near)
                {
                    Wash(W-310,29,291,35,.57f,41);
                    Text(Fisher.Active() && !Valley.Area?Fisher.Mode==3?TEXT("K  Leads    J  Journal    M  Map"):TEXT("J   Journal     H   Hide"):TEXT("M  Map   J  Journal   T  Wait   H  Hide"),W-164,37,16,Paper,true,216);
                }
                FVector2D P(0,0);
                const bool On=PC->ProjectWorldLocationToScreen(Mark->Where,P,true);
                const float X=P.X/S,Y=P.Y/S-24.f;
                if(!Near && On && X>45 && X<W-45 && Y>115 && Y<H-135)
                {
                    const float MY=FMath::Max(112.f,Y-58.f);
                    Gem(X,MY,8,Ink);Gem(X,MY,6,Amber);
                    Text(FString::Printf(TEXT("%d m"),int32(FMath::CeilToInt(FVector::Dist2D(Walk.Location,Mark->Where)/100.))),X,MY-31,17,Paper,true);
                }
                else if(!Near)
                {
                    const bool Left=FVector::DotProduct(Mark->Where-Walk.Location,PC->GetControlRotation().RotateVector(FVector::RightVector))<0;
                    Rect(Left?24:W-69,H/2-23,45,46,Ink);
                    Text(Left?TEXT("<"):TEXT(">"),Left?46:W-47,H/2-17,30,Amber,true);
                }
                if(Near && !(AtArbel() && Fisher.Scene==14 && Ascent>0))
                {
                    Wash(C-229,H-110,458,49,.84f,65);
                    Text(FString(TEXT("E     "))+Mark->Action,C,H-99,24,Paper,true,360);
                }
                FString Extra;
                if(Supporting())
                {
                    Rect(C-180,31,360,57,Ink);
                    Text(Grip<=0?TEXT("F    Get him back on his feet"):Grip<.5f?TEXT("F    Steady him"):TEXT("Supporting the wounded man"),C,40,18,Grip<.5f?Amber:Paper,true);
                    Rect(C-155,72,310,4,Rule);Rect(C-155,72,310*Grip,4,Grip<.5f?Amber:Mist);
                }
                if(!Valley.Area && !Tale.Bank && !BoatGone && Lake.AtBeach(Walk.Location) && (!Fisher.Active() || Fisher.Mode==3))Extra=TEXT("B   Row skiff    ");
                if(Fisher.Mode==2 && (Fisher.Scene==8 || Fisher.Scene==11))Extra=Coat?TEXT("C   Take off the porter's coat"):TEXT("C   Wear the court porter's coat");
                if(Fisher.Mode==2 && Fisher.Scene==20)Extra=Noticed?TEXT("A guard has seen you"):FString::Printf(TEXT("Reach the corner   /   %.1f s"),FMath::Max(0.f,8.f-Attempt));
                if(Fisher.Mode==3 && !Valley.Area)Extra=FString::Printf(TEXT("K   Family and work    /    %d copper    %d owed"),Tale.Coins,Tale.Debt);
                if(Valley.Area && RevisitWest()>=0)Extra=TEXT("Q   Revisit conversation");
                if(Nearby()>=0)Extra+=TEXT("Q   Talk    ");
                const int Stranger=Listener();
                if(Stranger>=0)Extra=FString(TEXT("Q   "))+Origins[Stranger]+(Tale.Friends[Stranger]?TEXT("    /    Revisit"):TEXT("    /    Talk"));
                int K=AvailableJob();
                if(K>=0)Extra+=FString(TEXT("F   "))+Jobs[K]+(Tale.Sabbath()?TEXT("  /  Sabbath"):TEXT(""));
                if(!Extra.IsEmpty()){Rect(26,H-53,381,33,Ink);Text(Extra,39,H-47,17,Paper,false,357);}
            }
        }
        if(Walk.Remaining>0)
        {
            const float Y=H-(Walk.Weaving || Job>=0?378:222);
            Wash(C-512,Y,1024,84,.79f,98);
            Text(Walk.Speaker,C,Y+10,16,Amber,true);
            Text(Walk.Quote,C,Y+39,22,Paper,true,848);
        }
