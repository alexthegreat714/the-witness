// python Tools/test_banks.py --atlas
#include <cstdio>
#include <cstdlib>
#include <iterator>
#include <type_traits>
#include <vector>
using TCHAR=wchar_t;
#define TEXT(t) L##t
#include "Banks.inl"
#include "MissionHours.inl"
#include "Sleep.inl"
using namespace Banks;
#define CHECK(x) do{if(!(x)){std::fprintf(stderr,"Atlas check %d: %s\n",__LINE__,#x);std::exit(1);}}while(false)
static_assert(std::is_trivially_copyable_v<FAtlasMemory>);

using Fields=std::vector<int>;
struct Campaign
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
        Campaign Other;
        const auto Before=Save();
        CHECK(Other.Load(Before) && Other.S.Atlas.Same(S.Atlas) && Other.Save()==Before);
        *this=Other;
    }
};

static void CheckBounds()
{
    FAtlasMemory A;
    for(int R:{-1,16,4096})
    {
        CHECK(!A.Visit(R) && !A.Visited(R));
        CHECK(!A.Reveal(R,0,0) && !A.Seen(R,0,0));
    }
    for(int I:{-1,192,4096})CHECK(!A.Discover(I) && !A.Known(I));
    for(int X:{-1,12,4096})CHECK(!A.Reveal(2,X,0) && !A.Seen(2,X,0));
    for(int Y:{-1,8,4096})CHECK(!A.Reveal(2,0,Y) && !A.Seen(2,0,Y));
    CHECK(!A.Started() && A.Valid());
    CHECK(A.Visit(0) && !A.Visit(0) && A.Visited(0) && !A.Seen(0,0,0));
    for(int Id=0;Id<192;Id++)
    {
        CHECK(!A.Known(Id) && A.Discover(Id) && A.Known(Id) && !A.Discover(Id));
        CHECK(!A.Visited(15));
    }
    for(int R=0;R<16;R++)for(int Y=0;Y<8;Y++)for(int X=0;X<12;X++)
    {
        CHECK(!A.Seen(R,X,Y) && A.Reveal(R,X,Y) && A.Seen(R,X,Y));
        CHECK(A.Visited(R) && !A.Reveal(R,X,Y));
    }
    CHECK(A.Valid());
    Campaign C;
    C.S.Atlas=A;
    C.Resume();
    CHECK(C.Save().size()==173+74+2);
    for(int Id=0;Id<192;Id++)CHECK(C.S.Atlas.Known(Id));
    for(int R=0;R<16;R++)for(int Y=0;Y<8;Y++)for(int X=0;X<12;X++)CHECK(C.S.Atlas.Seen(R,X,Y));
}

static void CheckHaul()
{
    for(int X:{2700,7146,11200})for(int Y:{-5250,0,5250})
    {
        Campaign C;
        auto& A=C.S.Atlas;
        CHECK(!A.RecordHaul(2699,Y) && !A.RecordHaul(11201,Y));
        CHECK(!A.RecordHaul(X,-5251) && !A.RecordHaul(X,5251) && !A.Started());
        if(X==7146)
        {
            // A recovered legacy record can remember the trade but not
            // the original fishing grounds. Keep that spot blank until used.
            CHECK(A.Discover(99));
            C.Resume();
            CHECK(A.Known(99) && A.HaulX==0 && A.HaulY==0);
        }
        CHECK(A.RecordHaul(X,Y) && A.Known(99));
        CHECK(!A.RecordHaul(4444,123) && A.HaulX==X && A.HaulY==Y);
        A.Reveal(3,9,4);
        C.Resume();
        CHECK(A.HaulX==X && A.HaulY==Y && A.Seen(3,9,4));
        auto Saved=C.Save();
        CHECK(Saved[Saved.size()-2]==X && Saved.back()==Y);
        for(int I:{1,2})CHECK(!C.Load(Fields(Saved.begin(),Saved.end()-I)));
        for(int Bad:{-5251,5251})
        {
            auto Data=Saved;Data.back()=Bad;
            CHECK(!C.Load(Data) && C.Save()==Saved);
        }
        for(int Bad:{-1,2699,11201})
        {
            auto Data=Saved;Data[Data.size()-2]=Bad;
            CHECK(!C.Load(Data) && C.Save()==Saved);
        }
        C.S.Begin(0,1,0,false);
        CHECK(!A.HaulX && !A.HaulY && !A.Known(99));
    }
}

static void CheckSaves()
{
    for(bool Street:{false,true})for(bool Bed:{false,true})
    {
        Campaign C;
        C.S.Begin(0,2,1,false);
        if(Street)C.S.Street.Pass(2,true,true);
        if(Bed)C.S.BedSite=1;
        const auto Old=C.Save();
        const int Base=int(Old.size());
        CHECK(Base==173+31*Street+6*Bed);
        C.S.Atlas.Discover(191);
        C.Resume();
        CHECK(!C.S.Atlas.Visited(0) && C.S.Atlas.Known(191));
        C.S.Atlas.Reveal(1,0,1);
        C.S.Atlas.Reveal(15,11,7);
        C.S.Atlas.Visit(8);
        C.S.Atlas.Discover(0);
        C.S.Atlas.Discover(37);
        C.S.Atlas.Discover(68);
        C.Resume();
        CHECK(!C.S.Atlas.Seen(1,1,0) && C.S.Atlas.Seen(1,0,1));
        CHECK(!C.S.Atlas.Visited(7) && C.S.Atlas.Visited(8) && !C.S.Atlas.Seen(8,0,0));
        const auto Data=C.Save();
        CHECK(Data[Base]==AtlasV1 && Data.size()==Old.size()+10+12);
        // Reject every partial extension and invalid word. Failed attempts
        // must never replace the current player or erase previous progress.
        for(int I=Base;I<int(Data.size());I++)
        {
            if(I>Base)CHECK(!C.Load(Fields(Data.begin(),Data.begin()+I)) && C.Save()==Data);
            for(int Bad:{-1,I==Base+1?(1<<16):(1<<24)})
            {
                Fields Corrupt=Data;
                Corrupt[I]=Bad;
                CHECK(!C.Load(Corrupt) && C.Save()==Data);
            }
        }
        auto Bad=Data;Bad.push_back(0);
        CHECK(!C.Load(Bad) && C.Save()==Data);
        if(Bed)
        {
            const auto Before=C.S.Atlas;
            CHECK(Sleep(C.S,AnyHour,6));
            C.Resume();
            CHECK(C.S.Atlas.Same(Before));
        }
        CHECK(C.Load(Old) && !C.S.Atlas.Started() && C.Save()==Old);
        CHECK(C.Load(Data));
        C.S.Begin(3,4,2,true);
        CHECK(!C.S.Atlas.Started() && !C.S.Atlas.Known(37) && !C.S.Atlas.Seen(15,11,7));
    }
}

int main()
{
    CheckBounds();
    CheckHaul();
    CheckSaves();
    std::puts("Atlas passed: 192 encounters, 1536 cells, first fishing spot, optional extensions, legacy reset, sleep, corruption and reload.");
}
