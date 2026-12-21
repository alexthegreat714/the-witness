// Uses the same solar clock as the notebook and the street director.
namespace Banks
{
// Wake at the *beginning* of the named hour or watch. At the modern
// stroke of midnight the Midnight watch has already turned to Cockcrow.
constexpr int WakePeriods[]={0,2,5,8,12,13,15};

// Preview only. Selection, cancellation and reading the book must leave
// the clock, wages, patrols and conversations untouched.
inline int SleepMinutes(const FStory& S,FAppointment Meeting,int Choice)
{
    if(Choice<1 || Choice>8 || S.Sleeps>=FStory::MaxSleeps)return 0;
    int Minutes=0;
    if(Choice==8)
    {
        if(Meeting.Open(S))return 0;
        // The Sabbath and appointments only change on period boundaries.
        // Even a short market window can miss one entire day of trade.
        FStory Later=S;
        for(int Step=0;Step<2*PeriodCount && !Meeting.Open(Later);++Step)
            Later.AdvanceTo(Periods[(Later.Period()+1)%PeriodCount].Start);
        if(!Meeting.Open(Later))return 0;
        Minutes=(Later.Day-S.Day)*MinutesPerDay+Later.Minute-S.Minute;
    }
    else
    {
        const int Target=Periods[WakePeriods[Choice-1]].Start;
        Minutes=Target-S.Minute+(Target<=S.Minute?MinutesPerDay:0);
    }
    // A wake beyond the campaign's save range must never be offered.
    return S.Day+(S.Minute+Minutes)/MinutesPerDay<=FStory::LastDay?Minutes:0;
}

inline bool Sleep(FStory& S,FAppointment Meeting,int Choice)
{
    if(S.BedSite<1 || S.BedSite>FStory::LastBedSite)return false;
    const int Minutes=SleepMinutes(S,Meeting,Choice);
    if(!Minutes)return false;
    // Count one Sabbath rest if any minute asleep falls on that day.
    // Waking at Preparation sunset has not spent a Sabbath minute yet.
    const int LastAsleep=S.Day+(S.Minute+Minutes-1+MinutesPerDay-SunsetMinute)/MinutesPerDay;
    for(int Day=S.DayAtSunset();Day<=LastAsleep;++Day)
        if(Day%7==6){++S.Rested;break;}
    S.Advance(Minutes,true);
    ++S.Sleeps;
    // LiveClock uses three real seconds per solar minute. A resolved
    // conversation stays resolved, even after its cooldown would expire.
    const int Seconds=Minutes*3;
    for(int& Wait:S.Street.Wait)Wait=Wait>Seconds?Wait-Seconds:0;
    return true;
}
}
