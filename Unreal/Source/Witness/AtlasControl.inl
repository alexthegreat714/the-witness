using FInkList=TArray<FInkSpot,TInlineAllocator<64>>;
    FInkList IndexFor(int R,int Filter)const
    {
        FInkList Found;
        for(int ID=0;ID<Banks::FAtlasMemory::MarkerCount;ID++)if(Tale.Atlas.Known(ID))
        {
            const auto P=PinAt(ID);
            if(P.Id<0 || ChartOf(P.Place)!=R || (Filter!=-1 && P.Kind!=Filter))continue;
            const auto Cell=ChartCell(R,P.Foot);
            if(!Tale.Atlas.Seen(R,Cell.X,Cell.Y))continue;
            Found.Add(P);
        }
        Found.Sort([](const FInkSpot& A,const FInkSpot& B){
            if(A.Done!=B.Done)return !A.Done;
            if(A.Kind!=B.Kind)return A.Kind<B.Kind;
            return A.Id>B.Id;
        });
        return Found;
    }
    void AtlasReport()const
    {
        if(!Test)return;
        const auto List=IndexFor(Chart,ChartFilter);
        int KnownCells=0;
        for(int Y=0;Y<8;++Y)for(int X=0;X<12;++X)KnownCells+=int(Tale.Atlas.Seen(Chart,X,Y));
        UE_LOG(LogTemp,Display,TEXT("ATLAS view sheet=%d tiles=%d entries=%d pick=%d category=%d zoom=%d marker=%d day=%d time=%d"),
               Chart,KnownCells,List.Num(),List.IsValidIndex(Selection)?List[Selection].Id:-1,ChartFilter,int(Magnified),TrackedInk,Tale.Day,Tale.Minute);
    }
    void OpenChart(bool ContinueReading=false)
    {
        ShowRoads=false;
        if(!ContinueReading || Chart<0)
        {
            Chart=HereChart();Selection=0;ChartFilter=-1;Magnified=false;
            if(TrackedInk>=0)
            {
                const auto List=IndexFor(Chart,-1);
                for(int I=0;I<List.Num();I++)if(List[I].Id==TrackedInk)Selection=I;
            }
        }
        AtlasReport();
    }
    bool ChartControls(APlayerController* PC)
    {
        const bool Map=Panel==EPanel::Map;
        if(!Map && !(Walk.Journal && Spread==3))return false;
        auto Tap=[&](const FKey& Key){return PC->WasInputKeyJustPressed(Key);};
        if(Map && CanTravelHere() && Tap(EKeys::R))
        {
            ShowRoads=!ShowRoads;AtlasReport();return true;
        }
        if(ShowRoads && Map)return false;
        if(Tap(EKeys::Left)||Tap(EKeys::Right))
        {
            constexpr int Sheets[]={0,10,9,11,8,12};
            constexpr int SheetCount=UE_ARRAY_COUNT(Sheets);
            const int Step=Tap(EKeys::Right)?1:SheetCount-1;
            int I=0;while(I<SheetCount && Sheets[I]!=Chart)++I;
            for(int K=0;K<SheetCount;K++)
            {
                I=(I+Step)%SheetCount;
                if(!Tale.Atlas.Visited(Sheets[I]))continue;
                Chart=Sheets[I];ChartFilter=-1;Selection=0;Magnified=false;break;
            }
        }
        else if(Tap(EKeys::F))
        {
            for(int I=0;I<=ThreadCount;++I)
            {
                ChartFilter=ChartFilter+1<ThreadCount?ChartFilter+1:-1;
                if(ChartFilter<0 || !IndexFor(Chart,ChartFilter).IsEmpty())break;
            }
            Selection=0;
        }
        else if(Tap(EKeys::V))Magnified=!Magnified;
        else if(Tap(EKeys::Up)||Tap(EKeys::Down)||Tap(EKeys::E)||Tap(EKeys::Enter))
        {
            const auto List=IndexFor(Chart,ChartFilter);
            if(List.Num() && (Tap(EKeys::Up)||Tap(EKeys::Down)))
                Selection=(Selection+List.Num()+(Tap(EKeys::Down)?1:-1))%List.Num();
            else if(List.IsValidIndex(Selection) && Chart==HereChart())
            {
                const int ID=List[Selection].Id;
                TrackedInk=ID==TrackedInk?-1:ID;
                TrackHome=false;
            }
        }
        else return false;
        AtlasReport();return true;
    }
    void DrawBearing(AHUD* HUD,APlayerController* PC,float Scale,float Mid,float Height)
    {
        if(TrackedInk<0 || TrackHome || Walk.Journal || Panel!=EPanel::Outside || Tale.BedSite || Walk.Hide ||
           Counter.Working || FishPanel || Job>=0 || Walk.Weaving || SpokeTo>=0 || Walk.Remaining>0 || ArrivalCover>0)return;
        const auto Pin=PinAt(TrackedInk);
        if(Pin.Id<0 || ChartOf(Pin.Place)!=HereChart())return;
        const FVector To=Pin.Foot-ChartFeet();
        const double Angle=FMath::FindDeltaAngleDegrees(PC->GetControlRotation().Yaw,To.Rotation().Yaw);
        const float U=FMath::Sin(FMath::DegreesToRadians(float(Angle))),V=-FMath::Cos(FMath::DegreesToRadians(float(Angle)));
        const float X=Mid-147.f,Y=Height-166.f;
        const auto Color=ChartInk(Pin.Kind);
        HUD->DrawRect(FLinearColor(.034f,.023f,.012f,.88f),(X-24)*Scale,(Y-19)*Scale,342*Scale,38*Scale);
        for(float Sign:{-1.f,1.f})
            HUD->DrawLine((X+U*10)*Scale,(Y+V*10)*Scale,(X-U*8+V*7*Sign)*Scale,(Y-V*8-U*7*Sign)*Scale,
                Color*1.7f+FLinearColor(.21f,.17f,.09f,0.f),2.3f*Scale);
        const int Meters=FMath::CeilToInt(To.Size2D()/100.);
        const FString Label=FString::Printf(TEXT("%s   /   %d m"),Pin.Name,Meters);
        UFont* Face=JournalFont();float WW=0,HH=0;HUD->GetTextSize(Label,WW,HH,Face,1.f);
        const float Size=FMath::Min(26.f/FMath::Max(HH,1.f),284.f/FMath::Max(WW,1.f));
        HUD->DrawText(Label,FLinearColor(.98f,.9f,.71f),(X+19)*Scale,(Y-.5f*HH*Size)*Scale,Face,Scale*Size);
    }
    static FLinearColor ChartInk(int Thread)
    {
        static const FLinearColor Dyes[]={
            {.86f,.075f,.228f},{.014f,.204f,.425f},{.295f,.048f,.43f},{.026f,.241f,.071f},
            {.55f,.111f,.016f},{.244f,.092f,.024f},{.08f,.06f,.215f},{.009f,.243f,.227f},
            {.438f,.178f,.003f},{.011f,.09f,.189f}};
        static_assert(UE_ARRAY_COUNT(Dyes)==ThreadCount);
        return Dyes[FMath::Clamp(Thread,0,int(ThreadCount)-1)];
    }
