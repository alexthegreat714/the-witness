// python Tools/test_banks.py --traits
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
#define CHECK(x) do{if(!(x)){std::fprintf(stderr,"Traits check %d: %s\n",__LINE__,#x);std::exit(1);}}while(false)

using Fields=std::vector<int>;
struct Camp
{
    FStory S;
    FValley V;
    FFisher F;
    Fields Save()
    {
        Fields Data;
        WriteCampaign(S,V,F,[&](int Field){Data.push_back(Field);});
        return Data;
    }
    bool Load(const Fields& Data)
    {
        return ReadCampaign(S,V,F,int(Data.size()),[&](int I){return Data.at(I);});
    }
    void Resume()
    {
        Camp Test;
        auto Before=Save();
        CHECK(Test.Load(Before) && Test.S.Traits.Same(S.Traits) && Test.Save()==Before);
        *this=Test;
    }
};

void Meals()
{
    for(int Kind=0;Kind<=3;++Kind)
    {
        Camp C;
        FStory& S=C.S;
        auto& T=S.Traits;
        S.Coins=0;
        T.Exert(100,100);
        CHECK(T.Health==15 && T.Strength==15 && !T.Ready() && !S.Train());
        auto Before=C.Save();
        CHECK(!S.Eat(-1) && !S.Eat(4) && !S.Eat(1) && !S.Eat(2) && !S.Eat(3) && C.Save()==Before);
        S.Coins=2;S.Bread=1;
        CHECK(S.CanEat(Kind) && S.Eat(Kind) && !S.Eat(Kind));
        CHECK(S.Bread==(Kind==3?0:1) && S.Coins==2-(Kind==3?0:Kind));
        CHECK(T.Health==(Kind==0?25:Kind==2?31:23));
        CHECK(T.Strength==(Kind==0?27:Kind==2?35:25));
        CHECK(T.Ready()==(Kind==0 || Kind==2));
        CHECK(T.MealWait()==240 && T.Fed());
        C.Resume();
        S.Advance(239);
        CHECK(!S.Eat(0) && T.MealWait()==1 && T.Fed());
        S.Advance(1);
        CHECK(T.Fed() && !T.MealWait() && S.CanEat(0));
        S.Advance(239);
        CHECK(T.Fed());
        S.Advance(1);
        CHECK(!T.Fed() && S.Eat(0) && T.Ready());
        C.Resume();
    }
    FStory S;
    S.Stage=Neighbor;S.Bread=1;
    CHECK(!S.Eat(3));
    S.Bread=2;
    CHECK(S.Eat(3) && S.Bread==1 && S.Choose(1) && S.Choose(1) && S.Bread==0);
}

void WorkAndStudy()
{
    for(int Route:{0,3,6})
    {
        Camp C;
        auto& S=C.S;
        auto& T=S.Traits;
        S.Begin(Route,2,0,false);
        CHECK(T.Health==45 && T.Strength==45 && T.Ready() && !T.Learned());
        CHECK(!S.Study(-1) && !S.Study(1) && !S.Study(3));
        T.InCourt=1;T.StudyStep=2;
        C.Resume();
        CHECK(S.Study(0) && T.Lessons==1 && T.StudyStep==0 && T.Intelligence==60);
        CHECK(!S.Study(0) && S.Study(1) && S.Study(2) && T.Lessons==3);
        CHECK(!S.Study(3) && T.StudyWait()==1440 && T.Intelligence==60);
        T.InCourt=0;
        for(int Day=1;Day<=12;++Day)
        {
            CHECK(S.Eat(0) && S.Train());
            if(Day>1)CHECK(S.Study(3));
            const int Capacity=Day<9?55+Day*5:100;
            const int Level=Day<9?1+Day/3:4;
            CHECK(T.MaxHealth==Capacity && T.MaxStrength==Capacity && T.Intelligence==Capacity);
            CHECK(T.HealthLevel()==Level && T.StrengthLevel()==Level && T.IntelligenceLevel()==Level);
            CHECK(T.Learned()==(Level>=2));
            CHECK(T.WorkWait()==1440 && T.HealthWait()==1440 && T.StudyWait()==1440);
            C.Resume();
            auto Old=T;
            CHECK(!S.Train() && !S.Study(3) && T.Same(Old));
            S.Journey(3*1440);
            CHECK(!T.Fed() && !S.Train() && !S.Study(3) && T.WorkWait()==1440 && T.StudyWait()==1440);
            S.Advance(1439);
            CHECK(T.WorkWait()==1 && T.StudyWait()==1 && !S.Train() && !S.Study(3));
            S.Advance(1);
            CHECK(!T.WorkWait() && !T.StudyWait());
        }
        S.Advance(2*1440);
        CHECK(T.MaxStrength==100 && T.MaxHealth==100);
        S.Advance(719);
        CHECK(T.MaxStrength==100 && T.MaxHealth==100);
        C.Resume();
        S.Advance(1);
        CHECK(T.MaxStrength==99 && T.MaxHealth==99 && T.Intelligence==100);
        S.Advance(14*1440);
        CHECK(T.MaxStrength==71 && T.MaxHealth==71 && T.Intelligence==100);
        S.Advance(100*1440);
        CHECK(T.MaxStrength==55 && T.MaxHealth==55 && T.Intelligence==100);
        CHECK(T.Health==15 && T.Strength==15 && !T.Ready() && !S.Train());
        CHECK(S.Eat(0) && T.Ready() && S.Train());
        C.Resume();
    }
    for(int Job:{Repair,Scales,Letters,Haul})
    {
        FStory S;
        S.Stage=Neighbor;
        CHECK(S.Eat(0));
        S.Work(Job);
        CHECK(S.Traits.MaxStrength==((Job==Repair || Job==Haul)?60:55));
        CHECK(S.Traits.WorkWait()==((Job==Repair || Job==Haul)?1380:0));
        auto Old=S.Traits;
        S.Work(Job);
        CHECK(S.Traits.Same(Old));
    }
}

void BedAndClock()
{
    Camp C;
    auto& S=C.S;
    S.BedSite=1;
    auto& T=S.Traits;
    T.Exert(20,20);
    CHECK(S.Eat(0));
    S.Minute=0;
    auto Before=C.Save();
    for(int I=0;I<90;++I)for(int K=1;K<=8;++K)
        CHECK(SleepMinutes(S,Stalls,K)>=0 && C.Save()==Before);
    CHECK(Sleep(S,AnyHour,1));
    CHECK(T.MaxHealth==60 && T.MaxStrength==55 && T.Health==41 && T.Strength==49);
    CHECK(T.HealthWait()==1440 && S.Minute==360 && T.Fed());
    CHECK(S.Train() && T.MaxHealth==60 && T.MaxStrength==60);
    C.Resume();
    S.Advance(90);
    CHECK(Sleep(S,AnyHour,2));
    CHECK(T.Health==41 && T.Strength==43 && T.HealthWait()==1440-121);
    S.Advance(1440);
    CHECK(Sleep(S,AnyHour,5) && T.MaxHealth==60);
    C.Resume();
    for(int Start=0;Start<1440;Start+=7)
    {
        FStory All;
        All.Minute=Start;
        CHECK(All.Eat(0) && All.Train() && All.Study(0));
        auto Each=All;
        All.Advance(8*1440);
        for(int I=0;I<8*1440;++I)Each.Advance(1);
        CHECK(All.Traits.Same(Each.Traits));
    }
}

void WorldEffects()
{
    Camp C;
    auto& S=C.S;
    auto& F=C.F;
    F.Begin(S);
    S.Traits.Exert(100,100);
    S.Minute=390;
    const auto Refused=C.Save();
    CHECK(F.Kin.Resolve(S,54,1)==0 && C.Save()==Refused);
    CHECK(S.Eat(0) && S.Traits.Ready() && F.Kin.Resolve(S,54,1)==54);
    CHECK(F.Kin.Hauled && S.Coins==6 && S.Traits.MaxStrength==60 && S.Traits.MaxHealth==60);
    C.Resume();
    auto Before=C.Save();
    CHECK(F.Kin.Resolve(S,54,1)==0 && C.Save()==Before);
    Camp Scholar;
    for(int I=0;I<3;++I)
    {
        Scholar.S.Traits.InCourt=1;
        CHECK(Scholar.S.Study(I));
        Scholar.S.Traits.InCourt=0;
        Scholar.Resume();
        if(I<2)Scholar.S.Advance(1440);
    }
    CHECK(Scholar.S.Traits.Learned());
    Scholar.S.Advance(1440); // Return to a day of trade after the Sabbath.
    Camp Newcomer=Scholar;
    Newcomer.S.Traits=FTraits{};
    for(Camp* Family:{&Newcomer,&Scholar})
    {
        auto& K=Family->F.Kin;
        auto& Player=Family->S;
        CHECK(K.Resolve(Player,53,1)==53);
        CHECK(Player.Coins==(Player.Traits.Learned()?5:4));
        K.Visits=3;
        Player.AdvanceTo(SunsetMinute);
        CHECK(K.Resolve(Player,4,3)==4 && K.Corrections==1);
        CHECK(Player.Minute==SunsetMinute+(Player.Traits.Learned()?15:30));
        Family->Resume();
    }
}

void SaveCoverage()
{
    for(int Mode=0;Mode<8;++Mode)
    {
        Camp C;
        if(Mode&1)C.S.Atlas.Reveal(12,7,4);
        if(Mode&2)C.S.Street.Pass(3,true,false);
        if(Mode&4)C.S.BedSite=1;
        auto Legacy=C.Save();
        const int Base=int(Legacy.size());
        CHECK(C.S.Eat(0) && C.S.Train() && C.S.Study(0));
        auto& T=C.S.Traits;
        T.InCourt=C.S.BedSite?0:1;
        T.StudyStep=1;
        C.Resume();
        auto Data=C.Save();
        CHECK(Data.size()==Legacy.size()+13 && Data[Base]==TraitsV1);
        for(int I=Base;I<int(Data.size());++I)
        {
            if(I>Base)CHECK(!C.Load(Fields(Data.begin(),Data.begin()+I)) && C.Save()==Data);
            for(int Invalid:{-1,99999999})
            {
                auto Bad=Data;
                Bad[I]=Invalid;
                CHECK(!C.Load(Bad) && C.Save()==Data);
            }
        }
        if(Mode&4)
        {
            auto Bad=Data;Bad[Base+8]=1;
            CHECK(!C.Load(Bad) && C.Save()==Data);
        }
        auto Bad=Data;Bad[Base+1]=100;
        CHECK(!C.Load(Bad) && C.Save()==Data);
        Bad=Data;Bad.push_back(TraitsV1);
        CHECK(!C.Load(Bad) && C.Save()==Data);
        CHECK(C.Load(Legacy) && T.Same(FTraits{}) && Legacy==C.Save());
        CHECK(C.Load(Data));
        C.S.Begin(6,2,1,true);
        CHECK(T.Same(FTraits{}));
    }
}

int main()
{
    // The clock can skip days when the story cuts to a new scene. The
    // character cannot use a cut to train, or lose gains from inactivity.
    FStory RoadTest;
    RoadTest.Stage=Crossing; RoadTest.Testimony=1;
    CHECK(RoadTest.Eat(0) && RoadTest.Train() && RoadTest.Study(0));
    auto Expected=RoadTest.Traits;
    Expected.FedMinutes=0;
    for(int I=0;I<20;++I)
    {
        CHECK(RoadTest.Choose(1) && RoadTest.Stage==Road && RoadTest.Page==I);
    }
    CHECK(RoadTest.Day>3 && RoadTest.Traits.Same(Expected));
    Meals();WorkAndStudy();BedAndClock();WorldEffects();SaveCoverage();
    std::puts("Traits passed. Four meals, three origins, physical jobs, court study, sleep, day gates, grace, long travel, save and legacy cases.");
}
