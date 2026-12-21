// The campaign journal and the travel sheet share one pen and one binding.
// Page coordinates are in the 1280 x 720 reference frame of LandingOverlay.
const bool FamilyNotes=FishPanel && KinPage==-1 && !Walk.Journal && Panel==EPanel::Outside;
if(Walk.Journal || Panel==EPanel::Map || FamilyNotes)
{
    const float LeftEdge=C-480.f,TopEdge=(H-560.f)*.5f;
    const FLinearColor Sepia(.078f,.042f,.022f),RedOchre(.277f,.047f,.022f),
        Faded(.161f,.099f,.046f),BlueInk(.017f,.123f,.143f),
        Vellum(.844f,.706f,.476f),Pencil(.19f,.10f,.05f,.48f);
    const int Slot=Tale.Period();
    const auto& Hour=Periods[Slot];
    const bool Atlas=Panel==EPanel::Map;
    const bool SkyDay=Tale.Daylight();
    const FString Calendar=FString::Printf(TEXT("Week %d   /   %s"),Tale.Week(),Days[Tale.Weekday()]);
    auto Sheet=[&](float X,float Y,float Width,float Height,FLinearColor Tone)
    {
        Rect(LeftEdge+X,TopEdge+Y,Width,Height,Tone);
    };
    auto Quill=[&](float X,float Y,float U,float V,FLinearColor Tone,float Weight=1.4f)
    {
        Stroke(LeftEdge+X,TopEdge+Y,LeftEdge+U,TopEdge+V,Tone,Weight);
    };
    // Unlike the field labels, ink has no black drop shadow. Align small and
    // large lettering by the centre of the line, even if it must fit a column.
    UFont* Hand=JournalFont();
    if(!Hand)Hand=GEngine->GetMediumFont();
    auto Write=[&](const FString& Words,float X,float Y,float Height,FLinearColor Tone,float Limit=400.f,int Align=0)
    {
        if(Words.IsEmpty())return;
        float TW=0,TH=0;
        HUD->GetTextSize(Words,TW,TH,Hand,1.f);
        const float Scale=FMath::Min(Height/FMath::Max(1.f,TH),Limit/FMath::Max(1.f,TW));
        const float Pad=Align==1?.5f:Align==2?1.f:0.f;
        HUD->DrawText(Words,Tone,(LeftEdge+X-TW*Scale*Pad)*S,(TopEdge+Y-TH*Scale*.5f)*S,Hand,Scale*S);
    };
    auto Loop=[&](float X,float Y,float R,FLinearColor Tone,float Weight=1.5f)
    {
        float U=X+R,V=Y;
        for(int K=1;K<=19;++K)
        {
            const float A=2.f*UE_PI*K/19.f;
            const float B=R*(1.f+.024f*FMath::Sin(A*3.f));
            const float PX=X+B*FMath::Cos(A),PY=Y+.96f*B*FMath::Sin(A);
            Quill(U,V,PX,PY,Tone,Weight);U=PX;V=PY;
        }
    };
    auto Celestial=[&](float X,float Y,float R)
    {
        if(SkyDay)
        {
            Loop(X,Y,R,RedOchre,1.9f);
            for(int I=0;I<12;++I)
            {
                const float A=UE_PI*I/6.f;
                const float U=R*FMath::Cos(A),V=R*FMath::Sin(A),Far=I%2?1.8f:2.14f;
                Quill(X+U*1.31f,Y+V*1.31f,X+U*Far,Y+V*Far,RedOchre);
            }
        }
        else
        {
            for(int I=0;I<15;++I)
            {
                const float A=I/15.f,B=(I+1)/15.f;
                auto Ray=[&](float T){return UE_PI*(.11f+1.48f*T);};
                Quill(X+R*FMath::Cos(Ray(A)),Y+R*FMath::Sin(Ray(A)),X+R*FMath::Cos(Ray(B)),Y+R*FMath::Sin(Ray(B)),BlueInk,1.9f);
            }
            Quill(X+.28f*R,Y-.96f*R,X+.09f*R,Y-.33f*R,BlueInk,1.8f);
            Quill(X+.09f*R,Y-.33f*R,X+.41f*R,Y+.16f*R,BlueInk,1.8f);
            Quill(X+.41f*R,Y+.16f*R,X+.94f*R,Y+.34f*R,BlueInk,1.8f);
            Quill(X+R,Y-R,X+R,Y-.38f*R,BlueInk);
            Quill(X+.69f*R,Y-.69f*R,X+1.31f*R,Y-.69f*R,BlueInk);
        }
    };
    auto DrawSkiff=[&](float X,float Y)
    {
        Quill(X-39,Y-5,X-29,Y+4,BlueInk,2);
        Quill(X-29,Y+4,X+20,Y+6,BlueInk,2);
        Quill(X+20,Y+6,X+37,Y-5,BlueInk,2);
        Quill(X-39,Y-4,X+37,Y-5,BlueInk,1.8f);
        Quill(X-32,Y,X+28,Y+1,BlueInk);
        Quill(X+3,Y-47,X+2,Y-3,BlueInk,1.6f);
        Quill(X+1,Y-43,X-22,Y-12,BlueInk);
        Quill(X-22,Y-12,X+1,Y-11,BlueInk);
        Quill(X+6,Y-41,X+20,Y-15,Pencil);
        Quill(X+20,Y-15,X+6,Y-12,Pencil);
        for(int I=0;I<4;++I)Quill(X-16+I*4,Y-15,X-1,Y-15-I*6,Pencil,1);
        Quill(X-45,Y+10,X+39,Y+11,BlueInk);
        Quill(X-29,Y+16,X+1,Y+16,Pencil);
        Quill(X+7,Y+17,X+26,Y+18,Pencil);
    };

    Rect(0,0,W,H,FLinearColor(.012f,.007f,.004f,.57f));
    if(SaveError)Text(TEXT("Checkpoint failed. This session is still playable."),C,4,18,Amber,true);
    Sheet(-12,-5,992,586,FLinearColor(0,0,0,.29f));
    Sheet(-11,-10,982,581,FLinearColor(.076f,.029f,.011f));
    Sheet(-5,-3,970,568,FLinearColor(.47f,.32f,.151f));
    Sheet(-3,-1,966,564,FLinearColor(.67f,.51f,.30f));
    Sheet(0,0,960,560,Vellum);
    // Soft inner fold and narrow outer edge darkening. Strokes are fixed in
    // page space so the paper remains still when the sky moves behind it.
    for(int I=0;I<16;++I)
    {
        const float N=1.f-I/16.f;
        const FLinearColor Shade(.145f,.065f,.022f,.47f*N*N);
        Sheet(480-2*(I+1),0,2,560,Shade);Sheet(480+2*I,0,2,560,Shade);
        const FLinearColor Rim(.29f,.137f,.048f,.17f*N*N);
        Sheet(I*2,0,2,560,Rim);Sheet(958-I*2,0,2,560,Rim);
        Sheet(0,I,960,1,Rim);Sheet(0,559-I,960,1,Rim);
    }
    Quill(480,1,480,559,Faded,1.3f);
    for(int I=0;I<5;++I)
    {
        const float Y=35+I*121;
        Quill(476,Y+4,484,Y-4,Faded,3.8f);
        Quill(476,Y+3,484,Y-5,Vellum,1.5f);
    }
    for(int Page=0;Page<2;++Page)
    {
        const float X=Page*480.f+32.f;
        Quill(X,106,X+415,104,Pencil);
        Quill(X+1,496,X+415,497,Pencil);
    }
    const TCHAR* Titles[]={TEXT("My journey"),TEXT("Word of John"),TEXT("Where I stand"),
                           TEXT("My bearings"),TEXT("Body and mind"),TEXT("Along the road")};
    const bool ChartOpen=Atlas || (!FamilyNotes && Spread==3);
    const int Region=Atlas && ShowRoads && CanTravelHere()?11:ChartOpen && Chart>=0?Chart:HereChart();
    const auto AreaName=Tale.Traits.InCourt?TEXT("Jerusalem  /  Temple court"):Tale.BedSite?LodgingName():Valley.Area?West::Names[Valley.Area]:AtArbel()?TEXT("Arbel"):Fisher.InCity()?TEXT("Tiberias"):Lake.Aboard?TEXT("Sea of Galilee"):
        Tale.Scene()>=0?Book[Tale.Scene()].Place:Tale.Stage==Banks::End?TEXT("Jerusalem"):Tale.Bank?TEXT("The Jordan"):TEXT("Capernaum");
    Write(ChartOpen?TEXT("Field atlas"):AreaName,35,30,25,Faded,310);
    Write(FamilyNotes?FString(TEXT("Family and work")):ChartOpen?FString(ChartName(Region)):Spread==0?Signed():FString(Titles[FMath::Clamp(Spread,0,5)]),34,71,43,Sepia,310);
    if(Region==12 || (Spread==4 && !ChartOpen && !FamilyNotes))
    {
        // A small sketch of the study portico in the margin.
        Quill(353,44,434,43,BlueInk,2);Quill(357,49,430,48,BlueInk);
        for(int X:{364,384,404,424})
        {
            Quill(X-5,51,X+5,51,BlueInk,2);
            Quill(X-3,53,X-3,79,BlueInk);Quill(X+3,53,X+3,79,BlueInk);
            Quill(X-5,80,X+5,80,BlueInk,2);
        }
        Quill(353,83,434,83,BlueInk,2);Quill(349,88,438,88,Pencil);
    }
    else DrawSkiff(395,68);
    Celestial(553,54,17.f);
    Write(Calendar,924,30,25,Faded,SkyDay?304:175,2);
    Write(Hour.Title,606,71,39,SkyDay?RedOchre:BlueInk,202);
    Write(TimeVerse(),924,71,27,Sepia,110,2);
    if(!SkyDay)
    {
        const TCHAR* Watches[]={TEXT("First watch"),TEXT("Second watch"),TEXT("Third watch"),TEXT("Fourth watch")};
        Write(Watches[Slot-12],606,30,24,BlueInk,133);
    }
    if(FamilyNotes)
    {
        Write(Fisher.Kin.Boat?TEXT("The boat is home"):TEXT("Get the boat back"),36,153,32,RedOchre);
        Write(TEXT("Work and the road"),516,153,32,RedOchre);
        const TCHAR* Leads[]={TEXT("The roof"),TEXT("The Bethsaida road"),TEXT("Tamar's lamb"),TEXT("The ledger"),
            TEXT("Paid work"),TEXT("The boat fund"),TEXT("Purification"),Fisher.Record[27]?TEXT("South to the Jordan"):TEXT("The convoy")};
        for(int I=0;I<8;++I)
            Write(FString::Printf(TEXT("%d    %s"),I+1,Leads[I]),36+(I/4)*480,219+68*(I%4),32,Errand==(I+1)%8?BlueInk:Sepia);
        Write(TEXT("1 - 8   Mark a lead"),36,525,26,RedOchre);
        Write(TEXT("Backspace   Close"),924,525,26,Faded,235,2);
        return;
    }
    if(Atlas)
    {
        if(CanTravelHere())
        {
            Write(ShowRoads?TEXT("R   Index"):TEXT("R   Roads"),36,525,26,RedOchre,125);
            Write(TEXT("1 - 7   Set out      8   Return"),176,525,25,Sepia,268);
            Write(TEXT("9   Temple"),516,525,26,RedOchre,152);
        }
        else Write(Tale.Traits.InCourt?TEXT("Return by the gate"):MapFromJournal?TEXT("Reading the map"):Tale.PassionWeek()?TEXT("In Jerusalem this week"):TEXT("On foot to travel"),36,525,26,Faded);
        Write(MapFromJournal?TEXT("M   Journal"):TEXT("M   Close"),921,525,26,RedOchre,195,2);
    }
    else
    {
        const TCHAR* Tabs[]={TEXT("1  Notes"),TEXT("2  News"),TEXT("3  People"),TEXT("4  Places"),TEXT("5  Traits"),TEXT("6  Street")};
        const float Spacing[]={35,177,312,514,629,729};
        for(int I=0;I<6;++I)
        {
            const float X=Spacing[I];
            Write(Tabs[I],X,525,25,Spread==I?RedOchre:Sepia,106);
            if(Spread==I)Quill(X,542,X+81,541,RedOchre,2.f);
        }
        Write(TEXT("J  Close"),926,525,25,Faded,95,2);
    }
    if(ChartOpen)
    {
#include "NotebookMap.inl"
        return;
    }
#include "NotebookEntries.inl"
    return;
}
