// python Tools/test_banks.py --experience. The same save visitors run in the game.
#include <cstdio>
#include <cstdlib>
#include <iterator>
#include <vector>
using TCHAR=wchar_t;
#define TEXT(t) L##t
#include "Banks.inl"

using namespace Banks;
using XP=FExperience;
using Fields=std::vector<int>;
#define CHECK(expr) do {if(!(expr)){std::fprintf(stderr,"Skills check failed, line %d: %s\n",__LINE__,#expr);std::exit(1);}}while(false)
int Total(const FStory& Story)
{
    int Sum=0;
    for(int Value:Story.Practice.XP)Sum+=Value;
    return Sum;
}
struct Session
{
    FStory Story;
    FValley Valley;
    FFisher Family;
    Fields Write()
    {
        Fields Data;
        WriteCampaign(Story,Valley,Family,[&](int V){Data.push_back(V);});
        return Data;
    }
    bool Read(const Fields& Data)
    {
        return ReadCampaign(Story,Valley,Family,int(Data.size()),[&](int I){return Data.at(I);});
    }
    void Resume()
    {
        auto Data=Write();
        Session Copy;
        CHECK(Copy.Read(Data) && Copy.Write()==Data);
        *this=Copy;
    }
};
void CheckStorage()
{
    Session Current;
    Current.Story.Begin(3,4,2,true);
    CHECK(Current.Story.Choose(2));
    Current.Valley.Area=2;
    CHECK(Current.Valley.Decide(Current.Story,3,1));
    CHECK(Current.Story.Practice.XP[XP::Trade]==1 && Current.Story.Practice.XP[XP::Insight]==2);
    Current.Resume();
    Fields Data=Current.Write();
    CHECK(Data.size()==173 && Data[168]==ExperienceV1);
    for(int N=0;N<173;++N)
    {
        Session Copy=Current;
        const bool Legacy=N==89 || N==105 || N==168;
        CHECK(Copy.Read(Fields(Data.begin(),Data.begin()+N))==Legacy);
        if(Legacy)
        {
            CHECK(Total(Copy.Story)==0 && Copy.Story.Route==3 && Copy.Story.Page==1);
            CHECK(Copy.Valley.Area==(N==89?0:2));
            Copy.Resume();
        }
        else CHECK(Copy.Write()==Data);
    }
    for(int I=168;I<173;++I)for(int Value:{-1,XP::Limit+1})
    {
        auto Bad=Data;
        Bad[I]=Value;
        CHECK(!Current.Read(Bad) && Current.Write()==Data);
    }
    Data.push_back(0);
    CHECK(!Current.Read(Data));
    Current.Story.Begin(6,2,1,false);
    CHECK(!Total(Current.Story));
}
void CheckChoices()
{
    for(int Route:{0,6,3})
    {
        for(int I=0;I<13;++I)for(int N=1;N<=3;++N)
        {
            Session Game;
            auto& S=Game.Story;
            S.Begin(Route,1,1,false);
            CHECK(!Total(S));
            auto& V=Game.Valley;
            V.Area=I<9?1+I/3:I-5;
            while(V.Next(V.Area)!=I)CHECK(V.Decide(S,V.Next(V.Area),1));
            const auto Before=S.Practice;
            CHECK(!V.Decide(S,I,4) && Before.Same(S.Practice));
            CHECK(V.Decide(S,I,N));
            const auto Skill=XP::Western(I,N,true);
            CHECK(S.Practice.XP[Skill]==Before.XP[Skill]+2);
            auto Committed=Game.Write();
            CHECK(!V.Decide(S,I,N) && Committed==Game.Write());
            Game.Resume();
        }
        for(int Other=0;Other<8;Other++)if(Other!=Route)
        {
            FStory S;
            S.Begin(Route,4,1,false);
            S.Bank=S.Departed=1;S.Stage=Jordan;
            CHECK(!S.Meet(Other,0) && !Total(S));
            CHECK(S.Meet(Other,1) && Total(S)==1);
            CHECK(!S.Meet(Other,2) && Total(S)==1);
        }
        FStory S;
        S.Begin(Route,0,0,false);
        S.Stage=Crossing;S.Bank=S.Departed=S.Testimony=1;
        CHECK(S.Choose(3) && S.AtWorksite() && !Total(S));
        for(int I=0;I<12;I++)CHECK(S.Choose(2));
        CHECK(!Total(S));
        S.Work(Scales);
        CHECK(S.Practice.XP[XP::Trade]==2);
        S.Work(Scales);
        CHECK(S.Practice.XP[XP::Trade]==2);
        S.Work(Letters);S.Work(Haul);S.Work(Repair);
        CHECK(S.Practice.Rank(XP::Craft)==1 && S.Practice.XP[XP::Insight]==2);
        int Old=Total(S);
        S.Wait();
        CHECK(Total(S)==Old);
    }
    for(int Route=0;Route<8;Route++)for(int N=1;N<=3;N++)
    {
        Session Game;
        FStory& S=Game.Story;
        S.Begin(Route,2,0,false);
        if(Route)for(int I=1;I<=4;I++)
        {
            CHECK(!S.Choose(4) && S.Choose(N) && Total(S)==I);
            Game.Resume();
        }
        S.Stage=Road;S.Bank=S.Departed=S.Testimony=1;
        for(int I=0;I<20;I++)
        {
            const auto K=XP::Dialogue(I,N);
            int Was=S.Practice.XP[K];
            CHECK(S.Choose(N) && S.Practice.XP[K]==Was+1);
            Game.Resume();
        }
        CHECK(S.Stage==End);
    }
    FStory Learner;
    Learner.Begin(6,0,1,false);
    auto Teacher=Learner,Merchant=Learner;
    CHECK(Learner.Choose(1) && Teacher.Choose(2) && Merchant.Choose(3));
    CHECK(Learner.Practice.XP[XP::Insight]==1 && Teacher.Practice.XP[XP::Fellowship]==1 && Merchant.Practice.XP[XP::Trade]==1);
}
void CheckFamily()
{
    Session Game;
    auto& S=Game.Story;
    auto& F=Game.Family;
    F.Begin(S);
    CHECK(!Total(S));
    F.NextWatch(S,FFisher::Haul);F.Pull=2;Game.Resume();
    CHECK(!Total(S));
    F.Pull=4;F.Catch=1;F.NextWatch(S,FFisher::CastNet);
    F.NextWatch(S,FFisher::Haul);
    F.Pull=4;F.Catch=2;F.NextWatch(S,FFisher::Gale);
    F.NextWatch(S,FFisher::Gale);
    CHECK(Total(S)==2 && S.Practice.XP[XP::Craft]==2);
    F.NextWatch(S,FFisher::Rescue);F.NextWatch(S,FFisher::Secret);
    CHECK(Total(S)==4 && S.Practice.XP[XP::Fellowship]==1);
    F.FinishNight(S);
    F.Scene=8;
    for(int I=0;I<6;I++)
    {
        CHECK(F.Choose(S,3) && F.Choose(S,3));
        Game.Resume();
    }
    CHECK(Total(S)==4);
    CHECK(F.Choose(S,1) && Total(S)==5);
    auto& K=F.Kin;
    CHECK(K.Resolve(S,1,2)==1);
    CHECK(K.Resolve(S,1,2)==1 && Total(S)==5);
    for(int Step:{1,2,1})CHECK(K.Resolve(S,1,Step)==1);
    CHECK(S.Practice.XP[XP::Craft]==7);
    Game.Resume();
    CHECK(K.Resolve(S,2,3)==2 && S.Practice.XP[XP::Fellowship]==2);
    CHECK(K.Resolve(S,2,1)==2 && S.Practice.XP[XP::Insight]==1);
    CHECK(K.Resolve(S,2,1)==0 && S.Practice.XP[XP::Insight]==1);
    CHECK(K.Resolve(S,53,2)==0);
    const int Before=Total(S);
    CHECK(K.Resolve(S,53,1)==53 && Total(S)==Before+2);
    Game.Resume();
    CHECK(K.Resolve(S,53,1)==0 && Total(S)==Before+2);
}
void CheckBenefits()
{
    for(int Rank=0;Rank<=XP::Top+1;Rank++)
    {
        FStory S;
        S.Stage=After; S.Testimony=1;
        int Active=Rank>XP::Top?XP::Top:Rank;
        for(int& Value:S.Practice.XP)Value=Rank*4;
        CHECK(S.Practice.TripMinutes()==30-5*Active);
        for(int J=0;J<4;J++)
        {
            auto Run=S;
            Run.Work(J);
            CHECK(Run.Coins-S.Coins==(J==Scales?2+Active:J==Haul?3:2));
            CHECK(Run.Minute-S.Minute==60-(J==Scales?0:5*Active));
        }
    }
    FExperience Max;
    Max.Gain(XP::Trade,XP::Limit-1);
    Max.Gain(XP::Trade,2);
    CHECK(Max.Valid() && Max.XP[XP::Trade]==XP::Limit);
}
int main()
{
    CheckStorage();CheckChoices();CheckFamily();CheckBenefits();
    std::puts("Experience passed. All origins, choices, work, one-time rewards, no retry XP, rank effects, old and new saves.");
}
