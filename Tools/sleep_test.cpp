// python Tools/test_banks.py --sleep
#include <cstdio>
#include <cstdlib>
#include <iterator>
#include <vector>
using TCHAR=wchar_t;
#define TEXT(t) L##t
#include "Banks.inl"
#include "MissionHours.inl"
#include "Sleep.inl"
using namespace Banks;
#define CHECK(x) do { if(!(x)){std::fprintf(stderr,"Sleep check %d: %s\n",__LINE__,#x);std::exit(1);} }while(false)

using Fields=std::vector<int>;
struct Camp
{
    FStory S;
    FValley V;
    FFisher F;
    Fields Save()
    {
        Fields Out;
        WriteCampaign(S,V,F,[&](int Value){Out.push_back(Value);});
        return Out;
    }
    bool Read(const Fields& Data)
    {
        return ReadCampaign(S,V,F,int(Data.size()),[&](int I){return Data.at(I);});
    }
};

static void CheckPreview()
{
    Camp C;
    auto& S=C.S;
    C.F.Begin(S);
    S.Street.Pass(8,true,true);
    S.Worked=7;S.Wanted=3;
    auto Before=C.Save();
    for(int K=1;K<=8;++K)CHECK(!Sleep(S,BeforeDawn,K) && C.Save()==Before);
    S.BedSite=1;
    Before=C.Save();
    for(int N=0;N<100;++N)
    {
        for(int K=1;K<=8;++K)CHECK(SleepMinutes(S,BeforeDawn,K)>0);
        CHECK(C.Save()==Before);
    }
    for(int K:{-1,0,9,10})CHECK(!SleepMinutes(S,BeforeDawn,K) && !Sleep(S,BeforeDawn,K));
    CHECK(!Sleep(S,AnyHour,8) && !Sleep(S,LastLight,8) && C.Save()==Before);
    S.Day=FStory::LastDay;S.Minute=1439;
    Before=C.Save();
    for(int K=1;K<=8;++K)CHECK(!SleepMinutes(S,Stalls,K) && !Sleep(S,Stalls,K));
    CHECK(C.Save()==Before);
}

static void CheckEveryMinute()
{
    // Independently check the next named occurrence at every minute of
    // a full week, including selecting the very hour that just began.
    constexpr int Marks[]={360,481,661,841,1080,1260,180};
    constexpr int Labels[]={0,2,5,8,12,13,15};
    for(int D=0;D<7;++D)for(int M=0;M<1440;++M)for(int K=1;K<=7;++K)
    {
        FStory S;
        S.BedSite=1;S.Day=D;S.Minute=M;S.Worked=15;S.Wanted=3;
        S.Coins=13;S.Debt=8;S.Street.Wait[2]=501;
        S.Street.Result[1]=FStreetMemory::Asked;
        const int Wake=Marks[K-1],Next=D+(Wake<=M);
        const int Lapse=1440*(Next-D)+Wake-M;
        const int Start=D+(M>=1080),End=Next+(Wake>=1080);
        CHECK(SleepMinutes(S,Stalls,K)==Lapse && Sleep(S,Stalls,K));
        CHECK(S.Day==Next && S.Minute==Wake && S.Period()==Labels[K-1]);
        CHECK(S.DayAtSunset()==End && S.Sabbath()==(End%7==6));
        CHECK(S.Sleeps==1 && S.BedSite==1);
        CHECK(S.Rested==int(Start==6 || (End==6 && Wake!=1080)));
        CHECK(S.Worked==(Start==End?15:0) && S.Wanted==3-(Next-D));
        CHECK(S.Street.Wait[2]==(Lapse>=167?0:501-Lapse*3));
        CHECK(S.Street.Result[1]==FStreetMemory::Asked);
        CHECK(S.Coins==13 && S.Debt==8 && S.Valid());
    }
}

static void CheckAppointments()
{
    // Walk the week backwards, remembering the closest open minute in
    // the future. This oracle never consults the sleep planner's loop.
    for(auto Meeting:{AnyHour,LastLight,BeforeDawn,Supper,InDaylight,Stalls,
                      EarlyMarket,FAppointment{{15,3,TEXT("First light")},false},
                      FAppointment{{12,1,TEXT("Night stalls")},true}})
    {
        int Next=-1;
        for(int Time=9*1440-1;Time>=0;--Time)
        {
            FStory S;
            S.BedSite=1;S.Day=Time/1440;S.Minute=Time%1440;
            if(Meeting.Open(S))Next=Time;
            if(Time>=7*1440)continue;
            CHECK(Next>=Time && SleepMinutes(S,Meeting,8)==Next-Time);
            CHECK(Sleep(S,Meeting,8)==(Next!=Time));
            CHECK(S.Day*1440+S.Minute==Next && Meeting.Open(S));
            CHECK(S.Sleeps==int(Next!=Time));
        }
    }
    // Miss the last sale on Preparation. Two midnight patrol changes,
    // two sunsets and a full Sabbath pass before trade resumes.
    Camp C;
    auto& S=C.S;
    S.BedSite=1;S.Day=5;S.Minute=721;S.Wanted=3;S.Worked=8;
    C.F.Mode=2;C.F.Scene=1;
    C.F.Kin.WorkedDay=5;C.F.Kin.JobsDone=1;
    CHECK(C.F.Kin.DoneToday(S,51));
    auto Sale=Appointment(S,C.F,0,-1,0);
    CHECK(SleepMinutes(S,Sale,8)==2519 && Sleep(S,Sale,8));
    CHECK(S.Day==7 && S.Minute==360 && S.Wanted==1 && S.Rested==1);
    CHECK(S.Worked==0 && !C.F.Kin.DoneToday(S,51) && C.F.Scene==1 && Sale.Open(S));
    CHECK(!Sleep(S,Sale,8) && S.Sleeps==1);

    // The quay has both night crews and daylight-only trades. After the
    // Sabbath, the first shift starts at sunset, not the following dawn.
    C.F.Mode=3;C.F.Scene=27;
    S.Day=12;S.Minute=1079;
    const auto Quay=Appointment(S,C.F,0,-1,5);
    CHECK(Quay.Open(S) && !SleepMinutes(S,Quay,8));
    S.Advance(1);
    CHECK(S.Sabbath() && !Quay.Open(S));
    for(int Job=51;Job<=56;++Job)CHECK(C.F.Kin.Page(S,Job).Count==1);
    CHECK(SleepMinutes(S,Quay,8)==1440 && Sleep(S,Quay,8));
    CHECK(S.Day==13 && S.Minute==1080 && Quay.Open(S) && !S.Open());
    CHECK(!SleepMinutes(S,Quay,8) && C.F.Kin.Page(S,53).Count==1);
    S.BedSite=0;
    const int Purse=S.Coins;
    CHECK(C.F.Kin.Resolve(S,5,1)==51 && C.F.Kin.Resolve(S,51,1)==51);
    CHECK(S.Coins==Purse+3 && C.F.Kin.DoneToday(S,51));
}

static void CheckSaves()
{
    // Old journals can replace an active interior. No prior room, sleep
    // count or street cooldown may leak into a new or legacy game.
    Camp Old,Loaded;
    Old.S.Begin(6,2,1,true);
    Old.S.Street.Pass(2,true,false);
    auto Legacy=Old.Save();
    CHECK(Legacy.size()==204);
    for(int N:{89,105,168,173,204})
    {
        Loaded.S.BedSite=1;Loaded.S.Sleeps=7;
        Loaded.S.Snuffed=17;Loaded.S.Shutters=2;Loaded.S.HomeLead=6;
        CHECK(Loaded.Read(Fields(Legacy.begin(),Legacy.begin()+N)));
        CHECK(!Loaded.S.BedSite && !Loaded.S.Sleeps && Loaded.S.Route==6);
        CHECK(!Loaded.S.Snuffed && !Loaded.S.Shutters && !Loaded.S.HomeLead);
        CHECK(Loaded.S.Street.Started()==(N==204));
    }
    for(int Site=1;Site<=11;++Site)for(bool Street:{false,true})
    {
        Camp Home;
        auto& S=Home.S;
        S.BedSite=Site;
        if(Site==2)S.Bank=1;
        if(Site==3 || Site==4){Home.F.Mode=2;Home.F.Scene=Site==3?15:17;}
        if(Site>4)Home.V.Area=Site-4;
        if(Street)S.Street.Pass(14,true,true);
        for(int Step=0;Step<3;++Step)
        {
            if(Step==1)CHECK(Sleep(S,AnyHour,2));
            if(Step==2)S.BedSite=0;
            auto Data=Home.Save();
            const auto Base=Street?204u:173u;
            CHECK(Data.size()==Base+6 && Data[Base]==BedV2);
            Fields V1(Data.begin(),Data.begin()+Base+3);
            V1[Base]=BedV1;
            Loaded.S.Snuffed=4;Loaded.S.Shutters=8;Loaded.S.HomeLead=3;
            CHECK(Loaded.Read(V1) && Loaded.Save()==Data);
            CHECK(!Loaded.S.Snuffed && !Loaded.S.Shutters && !Loaded.S.HomeLead);
            for(auto N=Base+1;N<V1.size();++N)CHECK(!Loaded.Read(Fields(V1.begin(),V1.begin()+N)));
            CHECK(Loaded.Read(Data) && Loaded.Save()==Data);
            CHECK(Loaded.S.Sleeps==(Step>0) && Loaded.S.BedSite==S.BedSite);
            for(auto N=Base+1;N<Data.size();++N)CHECK(!Loaded.Read(Fields(Data.begin(),Data.begin()+N)));
            constexpr int Invalid[]={BedV2+1,12,FStory::MaxSleeps+1,2048,2048,8};
            for(auto I=Base;I<Data.size();++I)for(int Bad:{-1,Invalid[I-Base]})
            {
                auto Broken=Data;Broken[I]=Bad;
                CHECK(!Loaded.Read(Broken));
            }
            auto Extra=Data;Extra.push_back(0);
            CHECK(!Loaded.Read(Extra) && Loaded.Save()==Data);
        }
        Loaded.S.BedSite=Site;
        Loaded.S.Begin(3,1,2,false);
        CHECK(!Loaded.S.Sleeps && !Loaded.S.BedSite);
    }
}

static void CheckRooms()
{
    Camp C;
    auto& S=C.S;
    auto Resume=[&]()
    {
        auto Data=C.Save();
        Camp Out;
        CHECK(Out.Read(Data) && Out.Save()==Data);
        C=Out;
    };
    CHECK(!S.Snuffed && !S.Shutters && !S.HomeLead);
    // The settings live past the visit even without any recorded sleeps.
    for(int Site=1;Site<=11;++Site)
    {
        const int Bit=1<<(Site-1);
        S.BedSite=Site;
        CHECK(!(S.Snuffed&Bit) && !(S.Shutters&Bit));
        if(Site%2)S.Snuffed|=Bit;
        else S.Shutters|=Bit;
        Resume();
        S.BedSite=0;
        Resume();
    }
    CHECK(S.Snuffed==0x555 && S.Shutters==0x2aa && !S.Sleeps);
    S.BedSite=11;S.HomeLead=7;
    S.Snuffed|=S.Shutters;
    S.Shutters=S.Snuffed;
    CHECK(Sleep(S,AnyHour,1));
    Resume();
    CHECK(S.Snuffed==2047 && S.Shutters==2047 && S.HomeLead==7);
    S.Begin(0,1,0,false);
    CHECK(!S.Snuffed && !S.Shutters && !S.HomeLead);
    for(int Lead=7;Lead>=0;--Lead)
    {
        S.HomeLead=Lead;
        Resume();
        CHECK(S.HomeLead==Lead && C.Save().size()==(Lead?179u:173u));
    }
}

int main()
{
    CheckPreview();CheckEveryMinute();CheckAppointments();CheckSaves();CheckRooms();
    std::puts("Sleep passed: 70,560 wake times, 90,720 mission gates, cancellations, Sabbath, wages, patrols, street memory, 11 beds, lamps, shutters, mission leads, BedV1 and 5 legacy save layouts.");
}
