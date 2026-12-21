// One survey for the journal and the journey planner. Each physically separate
// level has its own sheet. The seven contiguous western stops share one sheet.
    struct FChartBox { double X,Y,Width,Height; };
    static FChartBox ChartBox(int R)
    {
        switch(R)
        {
        case 8:return {-17700,-2500,4500,5000};
        case 9:return {-6000,296000,7000,5000};
        case 10:return {1700,-5300,10000,10600};
        case 11:return {-25100,West::South-5320,29950,29640};
        case 12:return {TempleBase().X-1400,TempleBase().Y-1100,2800,2200};
        default:return {-6400,-3300,9200,6600};
        }
    }
    static const TCHAR* ChartName(int R)
    {
        switch(R)
        {
        case 8:return TEXT("The Jordan");
        case 9:return TEXT("Cliffs of Arbel");
        case 10:return TEXT("Sea of Galilee");
        case 11:return TEXT("Western Galilee");
        case 12:return TEXT("Temple court");
        default:return TEXT("Capernaum");
        }
    }
    static int ChartOf(int Place){return Place>=1 && Place<=7?11:Place;}
    int HereChart()const
    {
        if(Tale.Traits.InCourt)return 12;
        if(Valley.Area)return 11;
        // A conversation can finish a scene before the player walks away.
        // Don't expose the next scene's location while still at this speaker.
        if(Walk.Location.Y>280000.)
            return Walk.Location.Y<303000. && Walk.Location.Y>295000.?9:11;
        if(Lake.Aboard)return 10;
        return Walk.Location.X< -11000.?8:0;
    }
    FVector ChartFeet()const
    {
        return Tale.BedSite?Lodging().Step:Lake.Aboard?Lake.Pos:Walk.Location;
    }
    static FIntPoint ChartCell(int R,const FVector& P)
    {
        const auto B=ChartBox(R);
        return {FMath::Clamp(FMath::FloorToInt32((P.X-B.X)*12./B.Width),0,11),
                FMath::Clamp(FMath::FloorToInt32((P.Y-B.Y)*8./B.Height),0,7)};
    }
    enum EThread { MainThread, FamilyThread, StreetThread, TradeThread, CourtThread, WayThread, GuestThread, HomeThread,
                   FoodThread, StudyThread, ThreadCount };
    static const TCHAR* ThreadName(int K)
    {
        const TCHAR* Branches[]={TEXT("Story"),TEXT("Family"),TEXT("Street"),TEXT("Trade"),TEXT("Court"),TEXT("Road"),TEXT("Pilgrims"),TEXT("Rest"),
                                 TEXT("Food"),TEXT("Study")};
        static_assert(UE_ARRAY_COUNT(Branches)==ThreadCount);
        return Branches[K];
    }
    struct FInkSpot
    {
        int Id,Place,Kind;
        FVector Foot;
        const TCHAR* Name;
        bool Done=false;
        Banks::FAppointment Hours=Banks::AnyHour;
        bool KnownTime=true;
    };
    // Stable IDs, independent of save layout and the list order on the page.
    // The physical anchor is shared with actual interaction and travel code.
    FInkSpot PinAt(int ID)const
    {
        using namespace Banks;
        const auto& K=Fisher.Kin;
        if((ID>=0 && ID<=4) || ID==13)
        {
            const auto Point=NightPlace(ID);
            return {ID,0,MainThread,Point.Where,Point.Goal,Fisher.Mode!=1 || Fisher.Watch>ID,ID==13?BeforeDawn:LastLight};
        }
        if(ID>=16 && ID<=44)
        {
            const int I=ID-16;
            const auto Point=FisherPlace(I);
            FFisher At=Fisher;At.Mode=I>=27?3:2;At.Scene=I;
            return {ID,I>=14&&I<=16?9:I>=17&&I<=20?2:0,MainThread,Point.Where,Point.Goal,
                Fisher.Record[I]!=0 || Fisher.Mode==4 || Fisher.Scene>I,Appointment(Tale,At,0,-1,0)};
        }
        if(ID>=49 && ID<=55)
        {
            const int I=ID-48;
            const auto Point=FamilyPlace(I);
            const int Results[]={0,K.Roof,K.Leper,K.Lamb,K.Ledger,0,K.Boat,0};
            return {ID,0,I==5?TradeThread:FamilyThread,Point.Where,Point.Goal,Results[I]!=0,FamilyHours(I)};
        }
        if(ID>=56 && ID<=68)
        {
            const int I=ID-56,R=I<9?1+I/3:I-5;
            return {ID,R,I<3?TradeThread:I<6?CourtThread:WayThread,West::Feet(I),Work[I].Title,
                    Valley.Done[I]!=0,I<9?Stalls:AnyHour};
        }
        if(ID>=72 && ID<72+StreetCount)
        {
            const int I=ID-72;
            return {ID,StreetSites[I].Region,StreetThread,StreetCenter(I),StreetSites[I].Title,Tale.Street.Done(I),
                    {StreetHours[I],false},StreetScheduled(Tale,Fisher,I)};
        }
        if(ID>=88 && ID<96)
        {
            const int I=ID-88;
            const auto& Guest=People[Pilgrim[I]];
            return {ID,8,GuestThread,{Guest.X,Guest.Y,0},Origins[I],Tale.Friends[I]!=0};
        }
        if(ID>=96 && ID<100)
        {
            const int I=ID-96;
            const auto P=I==Haul?FVector(Tale.Atlas.HaulX,Tale.Atlas.HaulY,0.):I==Repair?Shore::Stops[1].Where:Lane[I==Banks::Scales?3:4].Where;
            return {ID,I==Haul?10:0,TradeThread,P,Jobs[I],(Tale.Worked&(1<<I))!=0,I==Banks::Scales||I==Letters?Stalls:AnyHour};
        }
        if((ID>=100 && ID<=114) || ID==118 || ID==119)
        {
            const int StageID=ID>=118?After:ID-100;
            const auto* Point=LanePlace(StageID,ID==118);
            const bool River=StageID==After?ID==118:StageID>=Jordan;
            const auto GateHours=StageID==Customs||StageID==Market?Stalls:StageID==Water||StageID==Jordan||StageID==Copyist?InDaylight:AnyHour;
            if(Point)return {ID,River?8:0,MainThread,Point->Where,Point->Goal,Tale.Stage!=StageID,GateHours};
        }
        if(ID>=120 && ID<=130)
        {
            const int Site=ID-119;
            const auto Door=BedDoor(Site,false);
            const int R=Site==1?0:Site==2?8:Site==3?9:Site==4?2:Site-4;
            return {ID,R,HomeThread,Door.Mark,Door.Title};
        }
        if(ID==131)
        {
            const auto Door=BedDoor(3,true);
            return {ID,9,HomeThread,Door.Mark,Door.Title};
        }
        if(ID>=132 && ID<=141)
        {
            // Carrying bread never reveals a vendor. Use the real counter's
            // coordinates, even for the seven towns on the same western sheet.
            const int R=ID==134?8:ID>=135?ID-134:0;
            const TCHAR* FoodName=ID==132?TEXT("The bakery"):ID==133?TEXT("Fish stall"):
                ID==134?TEXT("Stew at the Jordan"):West::Names[R];
            return {ID,R,FoodThread,MealSpot(ID),FoodName,false,ID==134?AnyHour:Stalls};
        }
        if(ID==142)return {ID,12,StudyThread,TempleSpot(0),TEXT("Gate to the road")};
        if(ID>=143 && ID<=146)
        {
            // The first encounter goes in the atlas. Later stages of this
            // lesson change the notes, without moving the original ink.
            const int LessonIndex=ID-143;
            return {ID,12,StudyThread,TempleSpot(1+LessonIndex%3),LessonTitle(LessonIndex),
                    LessonIndex<Tale.Traits.Lessons,InDaylight};
        }
        return {-1,-1,-1,FVector::ZeroVector,TEXT("")};
    }
    static int DoorID(int Site,bool Summit)
    {
        // The Tiberias mission and free exploration share a physical doorway.
        return Site==3 && Summit?131:Site==6?123:119+Site;
    }
    bool SurveyInk=false;
    float SurveyDelay=0;
    int Chart=-1,Selection=0,ChartFilter=-1,TrackedInk=-1;
    bool Magnified=false,ShowRoads=false;
    void ResetChart()
    {
        Chart=-1;Selection=0;ChartFilter=-1;TrackedInk=-1;Magnified=ShowRoads=false;
        SurveyInk=false;SurveyDelay=0;
    }
    bool AddGround(int R,const FVector& P,bool Around)
    {
        auto& A=Tale.Atlas;
        const FIntPoint At=ChartCell(R,P);
        bool Changed=A.Reveal(R,At.X,At.Y);
        if(Around)
        {
            for(int DY=-1;DY<=1;++DY)for(int DX=-1;DX<=1;++DX)
                if(A.Reveal(R,At.X+DX,At.Y+DY))Changed=true;
        }
        return Changed;
    }
    bool InkMission(int ID)
    {
        auto& A=Tale.Atlas;
        if(ID==99)
        {
            if(!A.RecordHaul(FMath::RoundToInt(Lake.Pos.X),FMath::RoundToInt(Lake.Pos.Y)))return false;
        }
        else if(!A.Discover(ID))return false;
        const auto Spot=PinAt(ID);
        if(Spot.Id<0)return false;
        A.Visit(Spot.Place);AddGround(ChartOf(Spot.Place),Spot.Foot,false);
        SurveyInk=true;SurveyDelay=0;
        if(Test)UE_LOG(LogTemp,Display,TEXT("ATLAS ink id=%d sheet=%d branch=%s x=%.0f y=%.0f"),ID,ChartOf(Spot.Place),ThreadName(Spot.Kind),Spot.Foot.X,Spot.Foot.Y);
        return true;
    }
    void LoadOldChart()
    {
        ResetChart();
        if(Tale.Atlas.Started())return;
        // Reconstruct only visits backed by the old save. Hearing a conversation
        // or selecting a lead was never proof of interacting with it.
        for(int I=1;I<=7;I++)if(Valley.Visited&(1<<(I-1)))
        {
            const auto& L=West::Landings[I];
            Tale.Atlas.Visit(I);AddGround(11,FVector(L.X,L.Y+West::South,0),true);
        }
        for(int I=0;I<13;I++)if(Valley.Done[I])InkMission(56+I);
        for(int I=0;I<Banks::StreetCount;I++)if(Tale.Street.Result[I]>=Banks::FStreetMemory::Left)InkMission(72+I);
        for(int I=0;I<8;I++)if(Tale.Friends[I])InkMission(88+I);
        for(int I=0;I<3;I++)if(Tale.Worked&(1<<I))InkMission(96+I);
        if(Fisher.Mode)
        {
            for(int I=0;I<=4;++I)if(Fisher.Mode>1 || Fisher.Watch>I)InkMission(I);
            if(Fisher.Mode>1)InkMission(13);
            for(int I=0;I<29;I++)if(Fisher.Record[I])InkMission(16+I);
            const auto& K=Fisher.Kin;
            if(K.Roof || K.Beam)InkMission(49);
            if(K.Leper)InkMission(50);
            if(K.Lamb || K.Search)InkMission(51);
            if(K.Ledger || K.Visits)InkMission(52);
            if(K.JobsDone)InkMission(53);
        }
        if(!Fisher.Mode && !Tale.Route)
            for(int I=0;I<Banks::Jordan && I<Tale.Stage;++I)InkMission(100+I);
        if(Tale.Testimony || (Tale.Stage>=Banks::Jordan && Tale.Stage<=Banks::Report))
            for(int I=Banks::Jordan;I<=Banks::Report && I<Tale.Stage;++I)InkMission(100+I);
        if(Tale.BedSite)InkMission(DoorID(Tale.BedSite,Fisher.Scene!=14));
    }
    void WalkChart(float Dt)
    {
        if(Panel!=EPanel::Outside || Walk.Journal || Tale.BedSite)return;
        const int R=HereChart();
        const FVector P=ChartFeet();
        const bool New=AddGround(R,P,true);
        if(R==11)
        {
            const int Site=West::Nearest(P);
            if(Site && Tale.Atlas.Visit(Site))SurveyInk=true;
        }
        if(New)
        {
            if(!SurveyInk)SurveyDelay=.9f;
            SurveyInk=true;
        }
        if(SurveyInk)SurveyDelay-=Dt;
        if(TrackedInk>=0 && ChartOf(PinAt(TrackedInk).Place)!=R)TrackedInk=-1;
    }
    void FlushChart()
    {
        if(SurveyInk && (SurveyDelay<=0 || Walk.Journal || Panel==EPanel::Map))SaveCamp();
    }
#include "AtlasControl.inl"
