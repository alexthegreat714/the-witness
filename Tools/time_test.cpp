// Standalone native test of the same clock, gates and journal values as UE.
#include <cstdio>
#include <cstdlib>
#include <cwchar>
#include <iterator>
#include <vector>
using TCHAR=wchar_t;
#define TEXT(t) L##t
#include "Banks.inl"
#include "MissionHours.inl"
using namespace Banks;
#define CHECK(x) do { if(!(x)){std::fprintf(stderr,"Clock check %d: %s\n",__LINE__,#x);std::exit(1);} }while(false)

static void CheckClock()
{
    static_assert(PeriodCount==16);
    for(int P=0;P<PeriodCount;P++)
    {
        const auto& Mark=Periods[P];
        CHECK(*Mark.Title && *Mark.Verse && std::wcschr(Mark.Verse,L':'));
        CHECK(std::wcslen(Mark.Title)<=14 && std::wcslen(Mark.Verse)<=12);
        CHECK((Mark.Start+Mark.Length)%1440==Periods[(P+1)%PeriodCount].Start);
        CHECK(PeriodAt(Mark.Start)==P && PeriodAt(Mark.Start+Mark.Length-1)==P);
    }
    CHECK(PeriodAt(360)==0 && PeriodAt(540)==2 && PeriodAt(720)==5);
    CHECK(PeriodAt(900)==8 && PeriodAt(1020)==10 && PeriodAt(1079)==11);
    CHECK(PeriodAt(1080)==12 && PeriodAt(1260)==13 && PeriodAt(0)==14 && PeriodAt(180)==15);
    CHECK(!std::wcscmp(Periods[2].Verse,L"Mt 20:3") && !std::wcscmp(Periods[5].Verse,L"Acts 10:9"));
    CHECK(!std::wcscmp(Periods[8].Verse,L"Mt 20:5") && !std::wcscmp(Periods[10].Verse,L"Mt 20:6"));
    for(int Day=0;Day<7;Day++)for(int M=0;M<1440;M++)
    {
        FStory S;
        S.Minute=M; S.Day=Day; S.Worked=7;
        const int P=S.Period();
        const int Today=Day+(M>=1080);
        CHECK(S.DayAtSunset()==Today && S.Sabbath()==(Today%7==6));
        CHECK(S.Daylight()==(P<12) && S.Daylight()==(M>=360 && M<1080));
        const auto& Mark=Periods[P];
        CHECK(M>=Mark.Start && M<Mark.Start+Mark.Length);
        S.NextPeriod();
        CHECK(S.Period()==(P+1)%16 && S.Minute==Periods[S.Period()].Start);
        CHECK(S.Day*1440+S.Minute==Day*1440+Mark.Start+Mark.Length);
        CHECK(S.Worked==(P==11?0:7) && S.Rested==int(Today%7==6));
    }
}

static void CheckEncounters()
{
    // Inclusive endpoints in civil minutes. The overnight traveler's
    // thread crosses midnight, the pilgrim's thread crosses dawn.
    const int Start[]={360,541,1080,421,541,360,421,721,721,901,1260,180,360,481,781};
    const int End[]={540,720,1439,600,720,1079,540,900,960,1079,179,420,720,900,1020};
    static_assert(std::size(Start)==StreetCount && std::size(End)==StreetCount);
    int Hits[StreetCount]={};
    FFisher Family;
    for(int Day=0;Day<7;++Day)for(int M=0;M<1440;++M)
    {
        FStory S;
        S.Day=Day; S.Minute=M;
        bool Busy[7]={};
        for(int I=0;I<StreetCount;++I)
        {
            const bool Allowed=Start[I]<=End[I]?(M>=Start[I] && M<=End[I]):(M>=Start[I] || M<=End[I]);
            const bool DayAllowed=I==5?S.Sabbath():(I==2 || I==10 || I==11 || !S.Sabbath());
            CHECK(*StreetHours[I].Note && StreetHours[I].Allows(M)==Allowed);
            const bool Open=Allowed && DayAllowed;
            CHECK(StreetScheduled(S,Family,I)==Open && StreetOpen(S,Family,I)==Open);
            if(Open)
            {
                int Group=StreetSites[I].Group;
                CHECK(Group>=0 && Group<7 && !Busy[Group]);
                Busy[Group]=true;
                ++Hits[I];
            }
            for(int Reply:{1,2})
            {
                auto Copy=S;
                CHECK(StreetAnswer(Copy,Family,I,Reply)==Open);
                if(Open)CHECK(Copy.Street.Done(I) && !StreetOpen(Copy,Family,I));
                else CHECK(!Copy.Street.Started() && Copy.Coins==S.Coins);
            }
        }
    }
    for(int Hit:Hits)CHECK(Hit>0);
    FStory S;
    S.Minute=500;
    Family.Kin.Search=1;CHECK(!StreetOpen(S,Family,3));
    Family.Mode=1;Family.Watch=FFisher::Nets;
    CHECK(!StreetScheduled(S,Family,0));
    Family.Watch=FFisher::Family;CHECK(StreetScheduled(S,Family,0));
    for(int I:{1,6,8})
    {
        S.Minute=Start[I];Family.Mode=2;Family.Scene=12;
        CHECK(!StreetScheduled(S,Family,I));
        Family.Scene=13;CHECK(StreetScheduled(S,Family,I));
    }
    S.Minute=1200;S.Allegiance=2;CHECK(!StreetOpen(S,Family,2));
    CHECK(!StreetOpen(S,Family,-1) && !StreetOpen(S,Family,StreetCount));
}

static void CheckSunsetAndSave()
{
    FStory S; FFisher F; FValley V;
    S.Stage=Neighbor; S.Day=2; S.Minute=1079;
    S.Worked=8; F.Kin.WorkedDay=2; F.Kin.JobsDone=1;
    CHECK(F.Kin.DoneToday(S,51) && !S.CanWork(Haul));
    S.Advance(1);
    CHECK(!F.Kin.DoneToday(S,51) && S.CanWork(Haul));
    S.Work(Haul);
    CHECK(F.Kin.Resolve(S,51,1)==51);
    CHECK(!S.CanWork(Haul) && F.Kin.DoneToday(S,51));
    auto Persist=[&]()
    {
        const int Period=S.Period(), Day=S.DayAtSunset();
        std::vector<int> Data;
        WriteCampaign(S,V,F,[&](int Field){Data.push_back(Field);});
        const auto Traits=S.Traits;
        CHECK(Data.size()==173+13 && Data[173]==TraitsV1);
        S={};F={};V={};
        CHECK(ReadCampaign(S,V,F,int(Data.size()),[&](int I){return Data.at(I);}));
        CHECK(S.Period()==Period && S.DayAtSunset()==Day && S.Traits.Same(Traits));
    };
    Persist();
    S.AdvanceTo(0); Persist();
    CHECK(S.Day==3 && S.DayAtSunset()==3 && F.Kin.DoneToday(S,51) && !S.CanWork(Haul));
    S.AdvanceTo(1079); Persist();
    CHECK(F.Kin.DoneToday(S,51) && !S.CanWork(Haul));
    S.Advance(1); Persist();
    CHECK(!F.Kin.DoneToday(S,51) && S.CanWork(Haul));
    S.Advance(1440*2); CHECK(S.Sabbath());
    S.AdvanceTo(DawnMinute);
    CHECK(S.Sabbath() && !S.Open());
    S.AdvanceTo(SunsetMinute); CHECK(!S.Sabbath() && !S.Open());
    S.AdvanceTo(DawnMinute); CHECK(S.Open());
    S.Minute=349; F.Kin.Search=1;
    CHECK(F.Kin.Resolve(S,3,3)==3 && F.Kin.Lamb==3 && S.Period()==12);
    CHECK(F.Kin.Resolve(S,1,1)==0 && !F.Kin.Beam);
    S.AdvanceTo(DawnMinute);
    CHECK(F.Kin.Resolve(S,1,1)==1 && F.Kin.Beam==1);
    F.Kin.Visits=3;
    S.AdvanceTo(1250);
    for(int Correction=0;Correction<3;++Correction)
    {
        int Yesterday=S.DayAtSunset();
        CHECK(F.Kin.Resolve(S,4,Correction?1:3)==4);
        CHECK(S.DayAtSunset()==Yesterday+1 && S.Period()==12);
    }
    CHECK(F.Kin.Friend());
}

static void CheckAppointments()
{
    // Check the gate against civil minutes, independently of period labels.
    struct FSlot { int Start,End; bool Trade=false; };
    constexpr FSlot Always{0,1439},Sun{360,1079},Shops{360,1079,true},DawnSale{360,720,true};
    constexpr FSlot Launch{961,1259},Morning{180,359},Climb{180,600},Meal{1080,1259};
    FStory S;
    FFisher F;
    auto Check=[&](FSlot Slot,int Area=0,int Trail=-1,int Errand=0)
    {
        const auto A=Appointment(S,F,Area,Trail,Errand);
        for(int D:{4,5,6})for(int M=0;M<1440;++M)
        {
            S.Day=D;S.Minute=M;
            const bool Closed=Slot.Trade && S.Sabbath();
            const bool Open=!Closed && M>=Slot.Start && M<=Slot.End;
            CHECK(A.Open(S)==Open);
            if(!Open)CHECK(*A.Note(S));
            CHECK((std::wcscmp(A.Note(S),L"After the Sabbath")==0)==Closed);
            if(Open || Periods[S.Period()].Start!=M)continue;
            // Same two-day budget as the outside wait key. No closed
            // appointment should strand a player, even on Preparation.
            auto Later=S;
            for(int N=0;N<2*PeriodCount && !A.Open(Later);++N)Later.NextPeriod();
            // A night crew returns at the end of Sabbath, before the stalls reopen.
            const int FirstOpen=Closed && Slot.End==1439?SunsetMinute:Slot.Start;
            CHECK(A.Open(Later) && Later.Minute==FirstOpen);
        }
    };
    for(int Stage=Uncle;Stage<=After;++Stage)
    {
        S.Stage=Stage;
        Check(Stage==Customs || Stage==Market?Shops:
              Stage==Jordan || Stage==Water || Stage==Copyist?Sun:Always);
    }
    F.Begin(S);
    for(F.Watch=FFisher::Family;F.Watch<=FFisher::Carry;++F.Watch)
        Check(F.Watch<=FFisher::Launch?Launch:F.Watch==FFisher::Carry?Morning:Always);
    F.Mode=2;F.Watch=FFisher::Carry;
    constexpr FSlot Scenes[]={
        DawnSale,DawnSale,DawnSale,DawnSale,DawnSale,DawnSale,DawnSale, // Booth
        Sun,Always,Sun,Sun,Always,Sun,                                   // Patrol
        Morning,Climb,Always,Always,Sun,Sun,Sun,Always,                 // Arbel and Tiberias
        Sun,Sun,Sun,Sun,Meal,Sun                                         // Seizure
    };
    for(int Scene=0;Scene<int(std::size(Scenes));++Scene){F.Scene=Scene;Check(Scenes[Scene]);}
    F.Mode=3; F.Scene=27; Check(Always);
    F.Scene=28;Check(Sun);
    constexpr FSlot Quay{0,1439,true};
    for(int E=1;E<=7;++E)Check(E==1 || E==6?Shops:E==5?Quay:Always,0,-1,E);
    for(int Trail=-1;Trail<12;++Trail)Check(Trail>=0 && Trail<9?Shops:Always,1,Trail);
    F.Mode=4;S.Stage=Jordan;Check(Sun);
}

static void CheckStoryHours()
{
    FStory S;
    FFisher F;
    F.Begin(S);
    auto Open=[&](){return Appointment(S,F,0,-1,0).Open(S);};
    CHECK(Open());
    for(int W=FFisher::Nets;W<=FFisher::Carry;++W)
    {
        F.NextWatch(S,W);
        CHECK(Open());
    }
    CHECK(S.Period()==15);
    F.FinishNight(S);
    CHECK(S.Period()==0);
    // Follow a full fisher route without forced rests. The script itself
    // must land at open gates after the chase, family meal and the walk south.
    for(int Scene=0;Scene<=28;++Scene)
    {
        CHECK(F.Scene==Scene && Open());
        CHECK(F.Choose(S,(Scene==8 || Scene==18)?3:1));
    }
    CHECK(F.Mode==4 && S.Stage==Jordan && Open());
    for(int Stage=Jordan;Stage<=Crossing;++Stage)
    {
        CHECK(S.Stage==Stage && Open());
        CHECK(S.Choose(1));
    }
    constexpr int Moments[]={720,1140,510,600,1020,540,840,1030,1140,540,
                             630,700,690,930,1290,140,400,540,370,540};
    int Entry=0,Previous=-1;
    for(int Page=0;Page<int(std::size(Moments));++Page)
    {
        CHECK(S.Stage==Road && S.Page==Page);
        CHECK(S.Minute==Moments[Page] && S.Day*1440+S.Minute>Previous);
        Previous=S.Day*1440+S.Minute;
        if(Page==10)Entry=S.Day;
        CHECK(S.PassionWeek()==(Page>=10 && Page<=18));
        CHECK(S.Week()==1+S.DayAtSunset()/7);
        if(Page>=10)
        {
            constexpr int Offset[]={0,1,2,3,4,5,5,5,7,56};
            CHECK(S.Day==Entry+Offset[Page-10]);
            CHECK(S.Weekday()==(Page==14?5:Offset[Page-10]%7));
            CHECK(Entry%7==0);
        }
        CHECK(S.Choose(1));
    }
    CHECK(S.Stage==End && S.Valid());
}

static void RollingWeeks()
{
    for(int Route:{0,6,3})for(int Start=0;Start<7;++Start)for(int Time:{0,360,1079,1080,1439})
    {
        FStory S;
        S.Begin(Route,0,0,false);
        S.Stage=Crossing;S.Testimony=1;S.Day=Start;S.Minute=Time;
        S.Advance(3*7*1440);
        CHECK(S.Stage==Crossing && S.Week()==4+(Start==6 && Time>=1080));
        CHECK(S.Choose(1) && S.Stage==Road);
        const int FirstWeek=S.Week();
        FValley V;
        FFisher F;
        int Entry=-1;
        for(int P=0;P<20;P++)
        {
            CHECK(S.Stage==Road && S.Page==P && S.Valid());
            if(P==2)S.Journey(3*1440+45); // a side trip before Jerusalem
            const int Day=S.Day,Minute=S.Minute;
            std::vector<int> Data;
            WriteCampaign(S,V,F,[&](int Field){Data.push_back(Field);});
            CHECK(ReadCampaign(S,V,F,int(Data.size()),[&](int I){return Data.at(I);}));
            CHECK(S.Day==Day && S.Minute==Minute && S.Page==P);
            if(P==10){Entry=S.Day;CHECK(S.Week()>FirstWeek+15 && S.Weekday()==0);}
            if(P==17)CHECK(S.Day==Entry+5 && S.Weekday()==5 && !S.Sabbath());
            if(P==18)CHECK(S.Day==Entry+7 && S.Weekday()==0);
            if(P==19)CHECK(S.Day==Entry+56 && !S.PassionWeek());
            CHECK(S.Choose(1+P%3));
        }
        CHECK(S.Stage==End && S.Choose(1) && S.Stage==After);
        S.Advance(7*1440);
        CHECK(S.Weekday()==0 && S.Page==20 && !S.PassionWeek());
    }
}

int main()
{
    CheckClock();CheckEncounters();CheckSunsetAndSave();
    CheckAppointments();CheckStoryHours();RollingWeeks();
    std::puts("Rolling calendar passed: 105 campaigns, final week, seven weeks to Pentecost and 2,100 road reloads.");
    std::puts("Time passed: 16 periods, 10,080 minute boundaries, 151,200 street windows, sunset wages, Sabbath, night work, saves, appointments, fisher route and 20 road scenes.");
}
