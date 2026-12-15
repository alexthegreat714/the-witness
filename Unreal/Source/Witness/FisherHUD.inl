if(Fisher.Active() && Panel==EPanel::Outside && !Walk.Journal && !Valley.Area)
        {
            if(FishPanel)
            {
                if(KinPage==-1)
                {
                    PaperPage(TEXT("CAPERNAUM    /    FAMILY AND WORK"),Fisher.Kin.Boat?TEXT("The boat is home"):TEXT("Get the boat back"),TEXT("Choose a lead to mark it on the road.   K   Change lead   /   Backspace   Return"));
                    Lines(DateLine(),152,20,Amber);
                    Lines(Fisher.Record[27]?TEXT("The convoy has passed. Make your last visits before the walk south."):TEXT("Find paid work, speak to the clerk or go to Eleazar. The convoy can wait."),194,19,Mist);
                    const TCHAR* Leads[]={TEXT("The roof"),TEXT("The Bethsaida road"),TEXT("Tamar's lamb"),TEXT("The ledger"),TEXT("Paid work"),TEXT("The boat fund"),TEXT("Purification"),Fisher.Record[27]?TEXT("South to the Jordan"):TEXT("The convoy")};
                    for(int I=0;I<8;I++)Pick(I+1,Leads[I],267+61*(I/2),true,42+378*(I%2),362);
                }
                else if(KinPage)
                {
                    const auto Page=Fisher.Kin.Page(Tale,KinPage);
                    PaperPage(Page.Speaker,Page.Title,Grace>0?TEXT("You cannot pay that price. Choose another offer."):DateLine());
                    Lines(Page.Body,151,21,Paper,70);
                    for(int I=0;I<Page.Count;I++)Pick(I+1,Page.Pick[I],477-57*(Page.Count-1-I));
                }
                else
                {
                    const bool AfterBeat=ReadBeat>=0;
                    const int Id=AfterBeat?ReadBeat:Fisher.Scene;
                    const auto& Beat=Tally[Id];
                    const bool Gentle=Tale.Young && Id==17;
                    // Keep the lane, the family and the shore in view. Only the
                    // journal, lead picker and the long side stories use paper.
                    const float BaseY=AfterBeat?H-163.f:H-128.f-32.f*Fisher.Count();
                    Rect(32,30,408,63,Ink);Rect(32,30,3,63,Amber);
                    Text(Beat.Speaker,51,38,16,Amber,false,370);
                    Text(Beat.Title,51,62,21,Paper,false,370);
                    if(AfterBeat)
                    {
                        const int Skill=FExperience::FisherChoice(Id,Fisher.Record[Id]);
                        if(Skill!=FExperience::SkillCount)
                            Text(FString::Printf(TEXT("+1 %s XP"),FExperience::Name(Skill)),W-128,42,18,Amber,true,214);
                    }
                    Rect(C-494,BaseY,988,H-BaseY-22,Ink);
                    Rect(C-494,BaseY,988,2,Amber);
                    auto Subtitle=[&](FString Message)
                    {
                        int Split=Message.Len();
                        if(Split>96)
                        {
                            Split=Message.Len()/2;
                            while(Split<Message.Len() && Message[Split]!=' ')++Split;
                        }
                        Text(Message.Left(Split),C,BaseY+(Split<Message.Len()?12:23),21,Paper,true,951);
                        if(Split<Message.Len())Text(Message.Mid(Split+1),C,BaseY+37,21,Paper,true,951);
                    };
                    if(AfterBeat)
                    {
                        const int A=Fisher.Record[Id]-1;
                        const TCHAR* Result=Beat.Result[A];
                        if(Tale.Young && Id==22 && A==2)Result=TEXT("Miriam comes running to take you home. The watch takes your name.");
                        if(Tale.Young && Id==23 && A>0)Result=TEXT("Mother takes Tamar inside. When you return, there is a price on Eleazar's head.");
                        Subtitle(Result);
                        const TCHAR* Extra=TEXT("");
                        if(Id==12)Extra=Fisher.Captured?(Tale.Young?TEXT("They take him. Father comes home late. Eleazar will not speak to you."):TEXT("They find him. The soldiers beat Hanan in the street. Eleazar looks straight at you.")):TEXT("A bolt slides home. The stranger is still breathing, still here.");
                        if(Id==14 && Fisher.Captured)Extra=TEXT("A man beside the fire says, 'That's the boy who lost our man.' No one offers you bread.");
                        if(Id==20)Extra=Fisher.Lost?TEXT("The donkey and the load are gone. Dositheos saw your face. Menahem will hear of this."):TEXT("Your brother is already at the turn in the road. He has the donkey.");
                        if(Id==27)Extra=TEXT("Dositheos has learned Eleazar's name.");
                        Text(Extra,C,BaseY+69,19,Mist,true,936);
                        Text(!MutedCast && !PanelCue().IsEmpty()?TEXT("E   Continue       V   Replay       Backspace   Return to the road"):TEXT("E   Continue            Backspace   Return to the road"),C,BaseY+103,18,Amber,true);
                    }
                    else
                    {
                        Subtitle(Gentle?TEXT("The road is quiet. A voice calls from beyond the rise. 'Water.' Eleazar slows down."):Beat.Body);
                        for(int I=0;I<Fisher.Count();I++)
                        {
                            bool Enabled=Tale.Coins || !((Id==9 && I==1)||(Id==18 && I==0));
                            const float Row=BaseY+72+I*32;
                            Text(FString::FromInt(I+1),C-435,Row,20,Amber,true);
                            Text(Beat.Pick[I],C-403,Row,20,Enabled?Paper:Mist,false,844);
                        }
                        Text(Grace>0?TEXT("The purse is empty. Choose another offer."):!MutedCast && !PanelCue().IsEmpty()?TEXT("V  Replay    Backspace  Leave"):TEXT("Backspace   Step away"),W-147,40,16,Paper,true,246);
                    }
                }
                return;
            }
            if(Fisher.Offshore())
            {
                const int Step=Fisher.Watch;
                if(RainFront>.15f)
                {
                    // Canvas lines force opaque white even when alpha is low. Draw one
                    // translucent batch with feathered ends and aperiodic depth bands.
                    const float Seconds=Active->GetTimeSeconds();
                    const FCanvasTileItem White(FVector2D::ZeroVector,FVector2D(1,1),FLinearColor::White);
                    FCanvasTriangleItem Rain(FCanvasUVTri{},White.Texture);
                    Rain.BlendMode=SE_BLEND_Translucent;
                    Rain.TriangleList.Reset(896);
                    const float Gust=.17f+.053f*FMath::Sin(Seconds*1.46f);
                    FRandomStream Stream(13291);
                    for(int I=0;I<448;I++)
                    {
                        const float D=FMath::Square(Stream.FRand()),Speed=310.f+810.f*D;
                        const float X=FMath::Fmod(Stream.FRand()*W+Seconds*Speed*.17f+14*FMath::Sin(Seconds*1.46f+I*.07f),W);
                        const float Y=FMath::Fmod(Stream.FRand()*(H+46)+Seconds*Speed,H+46)-23;
                        const float Len=(4+16*D)*(.71f+.45f*Stream.FRand());
                        const FVector2D Mid(X*S,Y*S), Dir(Gust*S*Len,S*Len), Edge(S*(.54f+.60f*D),0);
                        FLinearColor Light(.44f,.52f,.64f,(.041f+.158f*D)*RainFront);
                        for(int Sign : {-1,1})
                        {
                            FCanvasUVTri& T=Rain.TriangleList.AddDefaulted_GetRef();
                            T.V0_Pos=Mid-Edge*Sign; T.V1_Pos=Mid+Edge*Sign;
                            T.V2_Pos=Mid+Dir*(Sign>0?.23:-.77);
                            T.V0_UV=T.V1_UV=T.V2_UV=FVector2D::ZeroVector;
                            T.V0_Color=T.V1_Color=T.V2_Color=Light;
                            T.V2_Color.A=0;
                        }
                    }
                    Canvas->DrawItem(Rain);
                }
                const TCHAR* NamesAtSea[]={TEXT("Beyond the breakwater"),TEXT("The warm springs"),TEXT("Hand over hand"),TEXT("The squall"),TEXT("In the wreckage"),TEXT("A familiar face"),TEXT("The watch"),TEXT("Before dawn")};
                Heading(TEXT("I    /    NIGHT CATCH"),NamesAtSea[Step-FNet::Row]);
                if(Step<=FNet::Haul)
                {
                    Wash(W-274,29,260,42,.62f,34);
                    Text(FString::Printf(TEXT("%d / 2   good casts     V   View"),Fisher.Catch),W-144,41,18,Paper,true,191);
                }
                Wash(C-430,H-123,860,89,.79f,142);
                auto Meter=[&](float Value,float Y,FLinearColor Tone)
                {
                    Rect(C-200,H-Y,400,5,Pine);Rect(C-200,H-Y,400*FMath::Clamp(Value,0.f,1.f),5,Tone);
                };
                if(Step==FNet::Row)
                {
                    Text(TEXT("W    Row      A / D    Steer      S    Brake"),C,H-105,21,Paper,true);
                    Text(FString::Printf(TEXT("Row toward open water    /    %.0f m"),FMath::Max(0.,4300.-Lake.Pos.X)*.01),C,H-70,18,Amber,true);
                }
                if(Step==FNet::CastNet)
                {
                    Text(TEXT("Press E when the diamond crosses the gold band"),C,H-107,21,Paper,true);
                    Meter(1,62,Mist);Rect(C-200+(TargetCast()-.17f)*400,H-66,136,13,Amber);
                    Gem(C-200+400*CastMeter(),H-60,12,Paper);
                }
                if(Step==FNet::Haul)
                {
                    Text(FString::Printf(TEXT("%s    Pull      /      %d of 4      /      Alternate hands"),Fisher.Pull%2?TEXT("D"):TEXT("A"),Fisher.Pull+1),C,H-103,22,Paper,true);
                    Meter(Stamina,63,Amber);
                }
                if(Step==FNet::Gale)
                {
                    Text(FString::Printf(TEXT("%s     F   Bail     %s     %.0f / 8 s"),SailDown?TEXT("Sail down"):TEXT("E   Drop sail"),Lake.Bearing>.48?TEXT("A   Turn left"):Lake.Bearing<-.48?TEXT("D   Turn right"):TEXT("Hold this heading"),FMath::Min(8.f,Brace)),C,H-106,20,Paper,true);
                    Text(TEXT("WATER"),C-250,H-73,15,Mist,true);Meter(Flood,65,Amber);Meter(Brace/8,49,Mist);
                }
                if(Step==FNet::Rescue)
                {
                    Text(Fisher.Pull==0?TEXT("E   Free the net from the timber"):Fisher.Pull==1?TEXT("E   Take his arm"):TEXT("E   Pull him aboard"),C,H-92,23,Paper,true);
                }
                if(Step==FNet::Secret)
                {
                    Text(TEXT("1    Father, we'll take him to the elders."),C,H-105,21,Paper,true);
                    Text(TEXT("2    Eleazar, I won't say a word."),C,H-68,21,Amber,true);
                }
                if(Step==FNet::Patrol)
                {
                    Text(Dark?TEXT("Drift in the dark"):TEXT("L    Put out the lamp"),C,H-104,21,Paper,true);
                    Meter(Attempt/6.8f,62,Fisher.Spotted?Amber:Mist);
                }
                if(Step==FNet::Land)Text(TEXT("B    Return to the landing with the wounded man"),C,H-90,22,Paper,true);
                if(Walk.Remaining>0)
                {
                    Wash(C-475,H-208,950,67,.72f,117);
                    Text(Walk.Speaker,C,H-201,15,Amber,true);
                    Text(Walk.Quote,C,H-177,21,Paper,true,760);
                }
                return;
            }
        }
