// Native rules used by the same director as the Unreal game.
#include <cstdio>
#include <cstdlib>
#include <iterator>
#include <vector>
using TCHAR=wchar_t;
#define TEXT(t) L##t
#include "Banks.inl"
using namespace Banks;
#define CHECK(x) do {if(!(x)){std::fprintf(stderr,"Street check failed at %d: %s\n",__LINE__,#x);std::exit(1);}}while(false)
using Fields=std::vector<int>;
struct Game
{
    FStory S;
    FFisher F;
    FValley V;
    Fields Save()
    {
        Fields D;
        WriteCampaign(S,V,F,[&](int Value){D.push_back(Value);});
        return D;
    }
    bool Load(const Fields& D){return ReadCampaign(S,V,F,int(D.size()),[&](int I){return D.at(I);});}
};
static void TestListening()
{
    auto Ear=FStreetEar::Listen;
    CHECK(Ear(680.,-1.,false,false,true,false).Clear);
    CHECK(!Ear(690.,1.,false,false,true,false).Clear);
    CHECK(Ear(790.,.8,false,true,true,false).Focus);
    CHECK(!Ear(820.,.8,false,true,true,false).Clear);
    CHECK(Ear(930.,.8,true,false,true,false).Focus);
    CHECK(!Ear(950.,1.,true,true,true,false).Clear);
    CHECK(!Ear(870.,-.2,true,true,true,true).Clear);
    CHECK(!Ear(870.,.53,true,true,true,false).Clear);
    CHECK(Ear(870.,.53,true,true,true,true).Clear);
    auto Blocked=Ear(150.,1.,true,true,false,false);
    CHECK(!Blocked.Clear && !Blocked.Focus && Blocked.Muffled);
    CHECK(Ear(780.,1.,true,true,true,false).Rank<Blocked.Rank);
    CHECK(Ear(780.,1.,true,true,true,false).Rank<Ear(515.,-1.,true,true,true,false).Rank);
    CHECK(Ear(1000.,1.,true,true,true,false).Rank==FStreetEar::Voices);

    for(int Rate:{24,30,60,120})for(int Id=0;Id<StreetCount;++Id)
    {
        CHECK(*StreetClues[Id]);
        for(int Skip:{-1,0,1})
        {
            Game G;
            G.S.Begin(0,3,1,false);
            G.F.Begin(G.S);
            G.S.Minute=Periods[StreetHours[Id].First].Start;
            G.S.Day=Id==5?6:1;
            const auto Before=G.S.Practice;
            FStreetBeat B;
            B.Start();
            int Notes=0,Frames=0;
            const float Dt=1.f/Rate;
            while(B.Phase!=B.Home && ++Frames<Rate*26)
            {
                B.Tick(Dt,true,2.4f);
                if(B.Line()!=Skip && B.Listen(Dt,2.4f))++Notes;
                CHECK(!B.Answer && !B.Joined && !B.Interrupted && !B.Extended);
            }
            CHECK(B.Phase==B.Home && Notes==int(Skip<0) && B.Seen==(Skip<0));
            G.S.Street.Pass(Id,B.Seen,B.Interrupted);
            Game Copy;
            const auto Saved=G.Save();
            CHECK(Copy.Load(Saved) && Copy.Save()==Saved && Saved.size()==204);
            CHECK(Copy.S.Practice.Same(Before) && !Copy.S.Atlas.Known(72+Id));
            CHECK(Copy.S.Street.Result[Id]==(Skip<0?FStreetMemory::Heard:FStreetMemory::Unknown));
            CHECK(!StreetOpen(Copy.S,Copy.F,Id));
            for(int I=0;I<300;++I)Copy.S.Street.Second();
            CHECK(StreetOpen(Copy.S,Copy.F,Id) && StreetAnswer(Copy.S,Copy.F,Id,2));
            CHECK(Copy.S.Street.Result[Id]==FStreetMemory::Asked);
            B.Start();
            CHECK(!B.Seen && !B.Heard[0] && !B.Heard[1]);
        }
    }
    std::puts("Listening passed: direction, range, obstructions, 180 two-voice paths, journal saves, no pins or XP, follow-up answers.");
}
int main()
{
    TestListening();
    for(int Origin:{0,3,6})for(int Answer:{1,2})for(int Id=0;Id<StreetCount;++Id)
    {
        Game Play;
        Play.S.Begin(Origin,3,1,false);
        if(!Origin)Play.F.Begin(Play.S);
        Play.S.Minute=Periods[StreetHours[Id].First].Start;
        Play.S.Day=Id==5?6:1;
        CHECK(StreetOpen(Play.S,Play.F,Id));
        auto Early=Play.Save();CHECK(Early.size()==173);
        CHECK(StreetAnswer(Play.S,Play.F,Id,Answer));
        const auto Skill=Answer==1?StreetSites[Id].Skill:FExperience::Insight;
        CHECK(Play.S.Practice.XP[Skill]==1);
        auto Data=Play.Save();CHECK(Data.size()==204 && Data[173]==StreetV1);
        Game Other;
        CHECK(Other.Load(Data) && Other.Save()==Data);
        CHECK(!StreetOpen(Other.S,Other.F,Id));
        CHECK(!StreetAnswer(Other.S,Other.F,Id,3-Answer) && Other.Save()==Data);
        for(int N=174;N<204;++N)CHECK(!Other.Load(Fields(Data.begin(),Data.begin()+N)));
        CHECK(Other.Save()==Data);
        for(int I=173;I<204;++I){auto Broken=Data;Broken[I]=-1;CHECK(!Other.Load(Broken));}
        CHECK(Other.Load(Early) && !Other.S.Street.Started());
    }
    Game G;
    G.S.Coins=0;
    CHECK(!StreetAnswer(G.S,G.F,6,1) && G.S.Coins==0 && !G.S.Street.Started());
    G.S.Day=6; G.S.Minute=500;
    CHECK(!StreetOpen(G.S,G.F,6) && StreetOpen(G.S,G.F,5));
    G.S.Day=1;
    CHECK(StreetOpen(G.S,G.F,6) && !StreetOpen(G.S,G.F,5));
    G.S.Street.Pass(6,true,true);
    Game Copy;
    CHECK(Copy.Load(G.Save()) && Copy.S.Street.Result[6]==FStreetMemory::Left);
    CHECK(!StreetOpen(Copy.S,Copy.F,6));
    for(int i=0;i<300;++i)Copy.S.Street.Second();
    CHECK(StreetOpen(Copy.S,Copy.F,6));
    for(int Rate:{24,30,60,120})for(int Approach:{0,1,2,3,4,5,6})
    {
        FStreetBeat B;
        B.Start();
        bool Tried=false,Exited=false;
        int Frames=0,Last=-1;
        Fields Lines;
        while(B.Phase!=FStreetBeat::Home && Frames<Rate*28)
        {
            if(B.Line()>=0 && B.Line()!=Last){Last=B.Line();Lines.push_back(Last);}
            if(!Tried && B.CanJoin() && (Approach!=4 || B.Phase==B.Pause))
            {
                if(Approach)B.Join();
                if(Approach==1 || Approach==2)B.Answer=Approach;
                if(Approach==3)B.Leave();
                if(Approach==4)B.Answer=2;
                if(Approach==6)
                {
                    B.Answer=1;B.Leave();
                    CHECK(!B.Joined && !B.Interrupted && B.Answer==1);
                }
                Tried=true;
            }
            if(B.Phase==B.Departure){CHECK(!B.Joined);Exited=true;}
            B.Tick(1.f/Rate,true,2.4f);++Frames;
        }
        CHECK(Tried && Exited && Frames<Rate*28);
        const int End=Approach==1||Approach==6?3:Approach==2||Approach==4?4:2;
        CHECK(Lines==Fields({0,1,End}));
    }
    std::puts("Street passed: 90 outcomes, old saves, malformed input, Sabbath, cooldown, 28 timing paths.");
}
