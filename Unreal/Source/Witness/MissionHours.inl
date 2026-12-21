// Appointments use the same inclusive solar periods as the journal and streets.
// Starting an activity is time-limited. An accepted task may finish in safety.
namespace Banks
{
struct FAppointment
{
    FHourWindow Window;
    bool Trade;
    bool Open(const FStory& S)const{return Window.Allows(S.Minute) && (!Trade || !S.Sabbath());}
    const TCHAR* Note(const FStory& S)const
    {
        return Trade && S.Sabbath()?TEXT("After the Sabbath"):Window.Note;
    }
};
constexpr FAppointment AnyHour={{0,15,TEXT("")},false};
constexpr FAppointment InDaylight={{0,11,TEXT("By daylight")},false};
constexpr FAppointment Stalls={{0,11,TEXT("Market hours")},true};
constexpr FAppointment EarlyMarket={{0,5,TEXT("Dawn to sixth")},true};
constexpr FAppointment LastLight={{10,12,TEXT("Late sun or evening")},false};
constexpr FAppointment BeforeDawn={{15,15,TEXT("Morning watch")},false};
constexpr FAppointment Supper={{12,12,TEXT("Evening watch")},false};
// The quay has night crews. Individual daylight trades still check S.Open().
constexpr FAppointment QuayWork={{0,15,TEXT("Day or night")},true};
constexpr FAppointment FamilyHours(int Errand)
{
    if(Errand==1 || Errand==6)return Stalls;
    return Errand==5?QuayWork:AnyHour;
}
inline FAppointment Appointment(const FStory& S,const FFisher& F,int Area,int Trail,int Errand)
{
    if(Area)return Trail>=0 && Trail<9?Stalls:AnyHour;
    if(F.Mode==1)
    {
        if(F.Watch<=FFisher::Launch)return LastLight;
        if(F.Watch==FFisher::Carry)return BeforeDawn;
        return AnyHour;
    }
    if(F.Mode==2)
    {
        if(F.Scene<=6)return EarlyMarket;
        if(F.Scene<=12)return F.Scene==8 || F.Scene==11?AnyHour:InDaylight;
        if(F.Scene==13)return BeforeDawn;
        if(F.Scene==14)return {{15,3,TEXT("First light")},false};
        if(F.Scene==17 || F.Scene==18 || F.Scene==19)return InDaylight;
        if(F.Scene>=21 && F.Scene<=24)return InDaylight;
        if(F.Scene==25)return Supper;
        if(F.Scene==26)return InDaylight;
        return AnyHour;
    }
    if(F.Mode==3)
    {
        if(Errand)return FamilyHours(Errand);
        return F.Scene==28?InDaylight:AnyHour;
    }
    if(S.Stage==Customs || S.Stage==Market)return Stalls;
    if(S.Stage==Water || S.Stage==Jordan || S.Stage==Copyist)return InDaylight;
    return AnyHour;
}
}
