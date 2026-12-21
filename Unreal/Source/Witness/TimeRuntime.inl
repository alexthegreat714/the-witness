TStrongObjectPtr<UFont> Pen;
    bool MapFromJournal=false;
    UFont* JournalFont()const
    {
        return Pen.IsValid()?Pen.Get():BookFace.IsValid()?BookFace.Get():GEngine->GetMediumFont();
    }
    void LoadNotebook()
    {
        MapFromJournal=false;
        const FString File=FPaths::ProjectContentDir()/TEXT("Lettering/Kalam-Regular.ttf");
        if(!Pen.IsValid() && FPaths::FileExists(File))
        {
            Pen.Reset(NewObject<UFont>());
            Pen->FontCacheType=EFontCacheType::Runtime;
            Pen->LegacyFontSize=38;
            Pen->GetMutableInternalCompositeFont()=FCompositeFont(TEXT("Regular"),File,EFontHinting::AutoLight,EFontLoadingPolicy::LazyLoad);
        }
        if(Test)UE_LOG(LogTemp,Display,TEXT("HOURS handwriting=%d"),int(Pen.IsValid()));
    }
    Banks::FAppointment AppointmentNow()const
    {
        if(Fisher.Mode==2 && Fisher.Scene==13 && Leading)return Banks::AnyHour;
        return Banks::Appointment(Tale,Fisher,Valley.Area,Trail,Errand);
    }
    const TCHAR* MissionTimeNote()const{return AppointmentNow().Note(Tale);}
    bool InTime()const{return AppointmentNow().Open(Tale);}
    bool TimedAction()const
    {
        return Fisher.Mode==2 && (Fisher.Scene==8 || Fisher.Scene==20 || (Fisher.Scene==14 && Ascent) ||
                                  (Fisher.Scene==13 && Leading));
    }
    bool CanReachHome()const
    {
        if(Tale.Traits.InCourt || Delivery || Walk.Journal || Panel!=EPanel::Outside || Lake.Aboard || Walk.Weaving || Job>=0 || FishPanel ||
           Counter.Working || Supporting() || Fisher.Offshore() || Baptism>0 || SpokeTo>=0)return false;
        return !TimedAction() && !(Fisher.Mode==1 && Fisher.Watch==FNet::Carry);
    }
    bool CanTravelHere()const
    {
        // Once the procession arrives, keep the linked Jerusalem scenes on
        // one calendar. Old saves away from the city can still travel back.
        if(Riding || (Tale.PassionWeek() && !Valley.Area))return false;
        return !Tale.Traits.InCourt && !Delivery && !Tale.BedSite && !Walk.Journal && !MapFromJournal && (!Fisher.Active() || Fisher.Mode==3) && !Lake.Aboard && !Walk.Weaving && Job<0 && !FishPanel &&
            (Panel!=EPanel::Map || BeforeMap==EPanel::Outside || BeforeMap==EPanel::Chronicle ||
             BeforeMap==EPanel::Finish || (BeforeMap==EPanel::Choice && Tale.Stage==Banks::Crossing));
    }
    const TCHAR* TimeVerse()const
    {
        if(!Valley.Area && !Tale.Traits.InCourt && Tale.Stage==Banks::Road)
        {
            if(Tale.Page==0 && Tale.Period()==5)return TEXT("Jn 4:6");
            if(Tale.Page==Banks::CrossIndex && Tale.Period()==2)return TEXT("Mk 15:25");
            if(Tale.Page==Banks::TombIndex && Tale.Period()==0)return TEXT("Mk 16:2");
            if(Tale.Page==19 && Tale.Period()==2)return TEXT("Acts 2:15");
        }
        return Banks::Periods[Tale.Period()].Verse;
    }
    void LogTime(const TCHAR* Action)const
    {
        if(Test)UE_LOG(LogTemp,Display,TEXT("HOURS %s day=%d minute=%d period=%d verse=%s open=%d mission=%d page=%d"),
            Action,Tale.DayAtSunset(),Tale.Minute,Tale.Period(),TimeVerse(),
            int(InTime()),Fisher.Mode?Fisher.Scene:Tale.Stage,Spread);
        if(Test && Tale.Stage==Banks::Road)UE_LOG(LogTemp,Display,TEXT("CALENDAR %s stop=%d day=%d minute=%d week=%d weekday=%d final=%d"),
            Action,Tale.Page,Tale.Day,Tale.Minute,Tale.Week(),Tale.Weekday(),int(Tale.PassionWeek()));
    }
    bool CheckAppointment()
    {
        if(InTime())return true;
        LogTime(TEXT("closed"));
        Walk.Say(TEXT("NOT YET"),*FString::Printf(TEXT("%s.   T   Find a bed"),MissionTimeNote()),3.4f);
        return false;
    }
    void LeaveStreetForHome()
    {
        // Leave the crowd's invitations outdoors. Preserve all earned outcomes.
        for(int I=0;I<Banks::StreetCount;++I)
        {
            const auto& Beat=Pairs[I].Beat;
            if(Beat.Seen && !Beat.Answer && Beat.Phase<FBeat::Departure)
                Tale.Street.Pass(I,true,Beat.Interrupted);
        }
        const float TownAge=StreetTime;
        ResetStreet();
        StreetTime=TownAge;
        Walk.Remaining=0;
    }
    void LiveClock(float Dt)
    {
        if(Panel!=EPanel::Outside || Walk.Journal || Walk.Weaving || Job>=0 || Counter.Working ||
           FishPanel || Fisher.Offshore() || Supporting() || Baptism>0)return;
        // The lake challenges and the pursuit are continuous story sequences.
        if(TimedAction() || (Fisher.Mode==1 && Fisher.Watch==FNet::Carry))return;
        Clock+=Dt;
        if(Clock<3.f)return;
        const int Was=Tale.Period();
        const int Minutes=FMath::FloorToInt(Clock/3.f);
        Clock-=3.f*Minutes;Tale.Advance(Minutes);
        if(Tale.Period()!=Was){LogTime(TEXT("turn"));SaveCamp();}
    }
