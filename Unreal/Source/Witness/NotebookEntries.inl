const TCHAR* SeaTasks[]={TEXT("Row past the breakwater"),TEXT("Cast by the springs"),TEXT("Haul hand over hand"),
    TEXT("Bail and face the waves"),TEXT("Free the man"),TEXT("Listen to Eleazar"),TEXT("Douse the lamp"),TEXT("Row home")};
const FString Goal=Fisher.Offshore()?FString(SeaTasks[Fisher.Watch-FNet::Row]):
    Mark && Mark->Goal?FString(Mark->Goal):Tale.Stage==Banks::End?TEXT("Pentecost"):
    Tale.Scene()>=0?Book[Tale.Scene()].Title:TEXT("At the Jordan");
const auto& LifePage=Tale.Traits;
const auto NextDesk=StationName(LessonStation());
const bool StartedLesson=Tale.Atlas.Known(143+LifePage.Lessons);
const TCHAR* CurrentStudy=StartedLesson?LessonTitle(LifePage.Lessons):
    LifePage.Lessons<3?TEXT("A new lesson"):TEXT("Daily practice");
const bool PracticeLater=LifePage.Lessons==3 && LifePage.StudyWait()>0;
if(Spread==0)
{
    // Morning, dusk and night are measured by the same clock that opens
    // appointments. The tick marks show hours by day and watches by night.
    const auto Arc=[&](float U){return 210.f-57.f*FMath::Sin(UE_PI*U);};
    const int Divisions=SkyDay?12:4;
    for(int I=0;I<36;++I)
        Quill(551.f+10*I,Arc(I/36.f),561.f+10*I,Arc((I+1)/36.f),Pencil);
    for(int I=0;I<=Divisions;++I)
    {
        const float U=float(I)/Divisions,X=551.f+U*360.f,Y=Arc(U);
        const float Tick=SkyDay && I%3?3.f:6.f;
        Quill(X,Y-Tick,X,Y+Tick,Faded);
    }
    const float Span=(Tale.Minute-Hour.Start+.5f)/Hour.Length;
    const float Progress=(Slot-(SkyDay?0:12)+Span)/Divisions;
    const float OrbX=551+Progress*360.f,OrbY=Arc(Progress);
    Sheet(OrbX-11,OrbY-10,22,20,Vellum);
    Celestial(OrbX,OrbY,10);
    Write(SkyDay?TEXT("Dawn"):TEXT("Dusk"),550,251,23,Faded,74,1);
    Write(SkyDay?TEXT("Noon"):TEXT("Midnight"),731,251,23,Faded,140,1);
    Write(SkyDay?TEXT("Dusk"):TEXT("Dawn"),907,251,23,Faded,72,1);
    // A single row of seven pen marks. Days turn at sunset, including the
    // first evening of the next week. No controls here can spend time.
    for(int I=0;I<7;++I)
    {
        const float X=550.f+60.f*I;
        const bool Today=I==Tale.Weekday();
        const auto Tone=Today?RedOchre:Faded;
        if(Today)Loop(X,301,18,Tone,1.8f);
        Write(FString::FromInt(I+1),X,302,Today?29:23,Tone,32,1);
    }
    Quill(514,337,926,336,Pencil);

    Write(TEXT("To do"),36,143,27,RedOchre);
    Write(LifePage.InCourt?FString(CurrentStudy):Goal,36,186,34,Sepia,403);
    if(LifePage.InCourt)Write(PracticeLater?FString(TEXT("5    Check my study hours")):
        SkyDay?FString(TEXT("E    "))+NextDesk:FString(TEXT("Return at dawn")),36,226,27,SkyDay?BlueInk:RedOchre);
    else Write(MissionTimeNote(),36,226,27,InTime()?BlueInk:RedOchre,403);
    Quill(35,261,440,259,Pencil);

    // Only show an exchange that is open at this moment.
    int NearbyId=-1;
    if(!LifePage.InCourt && !Tale.BedSite && Panel==EPanel::Outside && (Valley.Area || !Tale.Bank) && !AtArbel() && !Fisher.InCity() && !Fisher.Offshore())
    {
        double Nearest=1.e15;
        for(int I=0;I<StreetCount;++I)
        {
            if(StreetSites[I].Region!=Valley.Area || !StreetOpen(Tale,Fisher,I))continue;
            const double Gap=FVector::DistSquared2D(StreetCenter(I),Walk.Location);
            if(Gap<Nearest){Nearest=Gap;NearbyId=I;}
        }
    }
    if(LifePage.InCourt)
    {
        Write(TEXT("The road home"),36,298,27,RedOchre);
        Write(TEXT("E    Leave by the gate"),36,336,31,Sepia);
        Write(Tale.Bank && !Valley.Area?TEXT("One day to the Jordan"):TEXT("Three days to Galilee"),36,374,26,Faded);
    }
    else if(!Valley.Area && Tale.Stage==Banks::Road)
    {
        Write(TEXT("On the road"),36,298,27,RedOchre);
        Write(Book[Tale.Page].Place,36,342,30,Sepia);
        if(Tale.PassionWeek())Write(Tale.Page==TombIndex?TEXT("Dawn after the Sabbath."):
            Tale.Page>=14?TEXT("The day of Preparation."):TEXT("Passover draws near."),36,383,25,Faded);
    }
    else if(NearbyId>=0)
    {
        const TCHAR* Where[]={TEXT("Landing"),TEXT("Lane"),TEXT("Market"),TEXT("West gate")};
        const TCHAR* WhereNow=Valley.Area?West::Names[Valley.Area]:Where[StreetSites[NearbyId].Group];
        Write(WhereNow,36,298,27,RedOchre);
        Write(StreetSites[NearbyId].Title,36,336,31,Sepia);
        Write(StreetHours[NearbyId].Note,36,374,26,Faded);
    }
    else
    {
        Write(Tale.Sabbath()?TEXT("Sabbath"):TEXT("A note to myself"),36,298,27,RedOchre);
        const auto Thought=Tale.Sabbath()?TEXT("The Sabbath ends at sunset."):
            Fisher.Mode==1?TEXT("Two good casts for the family."):
            Fisher.Mode==2?Fisher.Captured?TEXT("The soldiers took him."):Fisher.Scene<13?TEXT("Mother is tending his wounds."):TEXT("I must get home."):
            Fisher.Mode==3?Fisher.Kin.Boat?TEXT("The boat is ours again."):TEXT("K   Family and work"):
            Tale.Bank?TEXT("Listen among the pilgrims."):TEXT("Keep an ear to the road.");
        Write(Thought,36,342,30,Sepia);
    }
    Write(FString::Printf(TEXT("%d copper     %d bread     %d owed"),Tale.Coins,Tale.Bread,Tale.Debt),36,456,25,Faded,395);
    Write(Tale.PassionWeek()?TEXT("Jerusalem   /   Final week"):
        Tale.Stage==Banks::Road?Acts[Book[Tale.Page].Act]:
        Tale.Page==20?TEXT("Pentecost"):Tale.Departed?TEXT("II    /    The wilderness"):TEXT("I    /    Origins"),
        518,383,27,RedOchre,393);
    Write(TEXT("M    Field atlas"),518,422,26,Sepia);
    Write(LifePage.InCourt?TEXT("5    My studies"):Tale.BedSite?TEXT("Travel from outside"):Riding?TEXT("On the road"):TEXT("Shift + R    Begin again"),518,461,23,Faded);
}
if(Spread==1)
{
    if(Tale.Stage==Banks::Road || Tale.Page==20)
    {
        // Only decisions that have been played through can enter the news.
        const int Last=Tale.Page-1;
        Write(TEXT("Word from the road"),36,156,29,RedOchre);
        Write(TEXT("My account"),515,156,29,RedOchre);
        const TCHAR* Account[]={TEXT(""),TEXT("I wrote what I saw."),TEXT("I bent the story."),TEXT("I kept their names private.")};
        Write(Account[Tale.Testimony],515,202,29,Sepia);
        if(Last<0)Write(TEXT("A traveler spoke of sharing."),36,207,28,Sepia);
        for(int I=Last;I>=0 && I>Last-4;--I)
        {
            const float Y=205.f+(Last-I)*73.f;
            Write(Book[I].Title,36,Y,28,Sepia,392);
            Write(Book[I].Place,36,Y+31,22,BlueInk,392);
        }
        if(Last>=0 && Tale.Picked[Last] && !Tale.Young)
        {
            Write(TEXT("My last choice"),515,292,29,RedOchre);
            Write(Book[Last].Options[Tale.Picked[Last]-1].Label,515,338,27,Sepia,397);
        }
        return;
    }
    Write(TEXT("At the market"),37,156,29,RedOchre);
    Write(Tale.News&1?TEXT("They say John gathers an army."):TEXT("No word yet."),37,202,29,Sepia);
    Write(TEXT("The copyist"),37,292,29,RedOchre);
    Write(Tale.News&2?TEXT("His letter speaks of baptism."):TEXT("I have no letter."),37,338,29,Sepia);
    Write(TEXT("By the river"),515,156,29,RedOchre);
    Write(Tale.News&4?TEXT("A traveler spoke of sharing."):TEXT("No witness yet."),515,202,29,Sepia);
    if(Tale.Testimony)
    {
        Write(TEXT("My account"),515,292,29,RedOchre);
        const TCHAR* Account[]={TEXT(""),TEXT("I wrote what I saw."),TEXT("I bent the story."),TEXT("I kept their names private.")};
        Write(Account[Tale.Testimony],515,338,29,Sepia);
    }
    int Met=0;for(int Story:Tale.Friends)if(Story)++Met;
    if(Tale.Bank || Met)Write(FString::Printf(TEXT("Pilgrims met    %d of 7"),Met),515,461,25,BlueInk);
}
if(Spread==2)
{
    for(int I=0;I<8;++I)
    {
        const float Y=139.f+43.f*I;
        Write(Factions[I],35,Y,27,Sepia,308);
        Write(FString::Printf(TEXT("%+d"),Tale.Trust[I]),438,Y,26,Tale.Trust[I]<0?RedOchre:BlueInk,82,2);
    }
    if(Fisher.Mode)
    {
        const TCHAR* FamilyNames[]={TEXT("Hanan"),TEXT("Miriam"),TEXT("Eleazar"),TEXT("Tamar")};
        const int Scores[]={Fisher.Hanan,Fisher.Miriam,Fisher.Eleazar,Fisher.Kin.Tamar};
        for(int I=0;I<4;++I)
        {
            const float Y=139.f+43.f*I;
            Write(FamilyNames[I],516,Y,27,Sepia);
            Write(FString::Printf(TEXT("%+d"),Scores[I]),918,Y,26,Scores[I]<0?RedOchre:BlueInk,86,2);
        }
        Quill(516,295,924,294,Pencil);
        const auto& K=Fisher.Kin;
        if(K.Friend())Write(TEXT("A friend at the booth."),516,327,25,BlueInk);
        if(K.Network())Write(TEXT("Friends on the road."),516,366,25,BlueInk);
        if(K.IsUnclean(Tale))Write(TEXT("I need to wash."),516,405,25,RedOchre);
    }
    else if(Tale.Side>=0)Write(FString(TEXT("I chose "))+Factions[Tale.Side],515,146,27,RedOchre);
    Write(FString::Printf(TEXT("Honor  %+d     Wanted  %d     Jobs  %d"),Tale.Honor,Tale.Wanted,Tale.Jobs),516,459,25,Faded,401);
}
if(Spread==4)
{
    // A pale stroke is capacity. The dark stroke shows what is available
    // now. Rank belongs to the capacity, so a missed meal never changes it.
    auto UntilGain=[](int Minutes)
    {
        return Minutes<60?FString::Printf(TEXT("%d min"),Minutes):
            FString::Printf(TEXT("%dh %02dm"),Minutes/60,Minutes%60);
    };
    auto TraitRow=[&](float Y,const TCHAR* Label,int Available,int Limit,int Level,int WaitMinutes,
                      const TCHAR* Hint,FLinearColor Color)
    {
        Write(Label,36,Y,32,Sepia,202);
        Write(FString::Printf(TEXT("Level %d"),Level),286,Y,25,Color,99,1);
        Write(FString::Printf(TEXT("%d / %d"),Available,Limit),440,Y,26,Sepia,103,2);
        Quill(37,Y+31,437,Y+30,Pencil,1.3f);
        Quill(37,Y+31,37+4.f*Limit,Y+30,FLinearColor(Color.R,Color.G,Color.B,.25f),9.f);
        if(Available>0)Quill(37,Y+31,37+4.f*Available,Y+30,Color,6.f);
        for(int Tick:{55,70,85,100})Quill(37+4.f*Tick,Y+23,37+4.f*Tick,Y+38,Pencil,1.4f);
        Write(Hint,36,Y+64,25,Faded,261);
        if(WaitMinutes)Write(FString(TEXT("In "))+UntilGain(WaitMinutes),440,Y+64,23,Faded,131,2);
        else if(Level==4)Write(TEXT("Full rank"),440,Y+64,23,Color,131,2);
        else Write(TEXT("Once a day"),440,Y+64,23,Color,131,2);
    };
    TraitRow(147,TEXT("Health"),LifePage.Health,LifePage.MaxHealth,LifePage.HealthLevel(),
        LifePage.HealthWait(),LifePage.Fed()?TEXT("Fed    Work or sleep 6h"):TEXT("Eat, then work or sleep"),RedOchre);
    TraitRow(263,TEXT("Strength"),LifePage.Strength,LifePage.MaxStrength,LifePage.StrengthLevel(),
        LifePage.WorkWait(),LifePage.Ready()?TEXT("N    Carry a basket"):TEXT("Eat or sleep before work"),BlueInk);
    TraitRow(379,TEXT("Intelligence"),LifePage.Intelligence,100,LifePage.IntelligenceLevel(),
        LifePage.StudyWait(),TEXT("Study at the Temple"),ChartInk(StudyThread));

    Write(TEXT("At the table"),516,147,32,RedOchre,196);
    Write(LifePage.MealWait()?FString(TEXT("In "))+UntilGain(LifePage.MealWait()):FString(TEXT("Ready")),
          922,147,25,BlueInk,184,2);
    Write(TEXT("G    Eat at a table, stall or on the road"),516,190,27,Sepia,400);
    Write(TEXT("Bread   1 copper     Fish   2"),516,225,25,Faded,400);
    Write(FString::Printf(TEXT("On hand     %d bread     %d copper"),Tale.Bread,Tale.Coins),516,260,25,BlueInk);
    Quill(515,293,923,292,Pencil);
    Write(TEXT("Temple study"),516,326,32,RedOchre,212);
    Write(FString::Printf(TEXT("%d of 3"),LifePage.Lessons),922,326,25,BlueInk,168,2);
    Write(CurrentStudy,516,367,28,Sepia,240);
    if(StartedLesson)Write(CourtCase(LifePage.Lessons).Passage,922,367,24,Faded,151,2);
    Write(FString(NextDesk)+TEXT("    /    By daylight"),516,404,25,Faded,404);
    Write(LifePage.InCourt?(PracticeLater?TEXT("Home by the gate to rest"):SkyDay?TEXT("E    Study"):TEXT("Return at dawn")):
        Fisher.Active() && Fisher.Mode!=3?TEXT("Finish the prologue first"):PracticeLater?TEXT("Work or sleep before returning"):
        TEXT("On foot    M    9    E    Jerusalem"),516,451,26,BlueInk,408);
}
if(Spread==5)
{
    int Rows=0;
    for(int I=0;I<StreetCount;++I)
    {
        const int Result=Tale.Street.Result[I];
        if(!Result)continue;
        const auto& Site=StreetSites[I];
        const float X=35.f+480*(Rows/8),Y=142.f+45*(Rows%8);
        Write(Site.Title,X,Y,25,Sepia,217);
        const FString Note=Result==FStreetMemory::Helped?TEXT("Lent a hand"):
            Result==FStreetMemory::Asked?TEXT("Asked why"):
            Result==FStreetMemory::Left?TEXT("Stepped away"):StreetClues[I];
        Write(Note,X+405,Y,24,Tale.Street.Done(I)?BlueInk:Faded,172,2);
        ++Rows;
    }
    if(!Rows)
    {
        Write(TEXT("No stories yet."),37,164,31,Sepia);
        Write(TEXT("Q   Join a conversation"),514,164,27,RedOchre);
        Write(TEXT("X   Listen by a wall"),514,207,26,Sepia);
        Write(TEXT("Face them. Hear both sides."),514,250,25,Faded);
    }
}
