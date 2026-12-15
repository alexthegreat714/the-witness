// Run with python Tools/test_banks.py --origins. No renderer or real saves.
#include <cstdio>
#include <cstdlib>
#include <cwchar>
#include <iterator>
#include <vector>
using TCHAR = wchar_t;
#define TEXT(s) L##s
#include "Banks.inl"

using namespace Banks;
#define CHECK(x) do { if (!(x)) { std::fprintf(stderr,"Origin check failed at %d  %s\n",__LINE__,#x); std::exit(1); } } while (false)

void reachJordan(FStory& s) {
    if(s.Route==0) {
        FFisher son;
        son.Begin(s);
        CHECK(son.Active() && son.Watch==FFisher::Family);
        son.Catch=2;
        son.NextWatch(s,FFisher::Carry);
        son.FinishNight(s);
        for(int steps=0;steps<29 && son.Active();++steps) {
            const int answer=son.Scene==18 || son.Scene==19 ? 2 : 1;
            CHECK(son.Choose(s,answer) && son.Valid() && s.Valid());
        }
        CHECK(!son.Active() && son.Mode==4);
    } else {
        const int first=s.Route==6?40:28;
        for(int i=0;i<4;i++) {
            CHECK(s.Scene()==first+i && !s.AtWorksite());
            CHECK(s.Choose(1+i%3) && s.Valid());
        }
        CHECK(*s.Echo(-1));
    }
    CHECK(s.Stage==Jordan && s.Bank && s.Departed && !s.AtWorksite());
}

int main() {
    static_assert(BeginningCount==3);
    static_assert(StartingRoute(1)==0 && StartingRoute(2)==6 && StartingRoute(3)==3);
    for(int digit=-1;digit<=9;digit++)if(digit<1 || digit>3)CHECK(StartingRoute(digit)==-1);
    const TCHAR* expected[]={TEXT("Fisherman's son"),TEXT("Pharisee's student"),TEXT("Roman auxiliary recruit")};
    for(int digit=1;digit<=3;digit++) {
        int route=StartingRoute(digit);
        CHECK(std::wcscmp(expected[digit-1],Origins[route])==0 && *Beginnings[digit-1].Hook);
        for(int given=0;given<6;given++)for(int style=0;style<3;style++)for(bool young:{false,true}) {
            FStory s;
            s.Begin(route,given,style,young);
            CHECK(s.Route==route && s.Name==given && s.Style==style && s.Young==int(young));
            CHECK(s.Valid() && !s.AtWorksite() && s.Side==-1);
            for(int trust:s.Trust)CHECK(trust==0);
            for(int value:s.Practice.XP)CHECK(value==0);
            reachJordan(s);
            int travelers=0;
            for(int other=0;other<8;other++)travelers+=int(s.Meet(other,1));
            CHECK(travelers==7 && !s.Friends[route]);
            CHECK(s.Choose(1) && s.Choose(1) && s.Choose(1) && s.Stage==Crossing);
            CHECK(s.Choose(3) && s.Stage==After && !s.Bank);
            for(int waits=0;waits<7 && !s.Open();waits++)s.Wait();
            for(int job=0;job<4;job++) {
                CHECK(s.CanWork(job));
                s.Work(job);
                CHECK(!s.CanWork(job));
            }
            CHECK(s.Jobs==4 && s.Valid());
            CHECK(s.Choose(1) && s.Choose(1) && s.Stage==Road);
            for(int page=0;page<20;page++)CHECK(s.Scene()==page && s.Choose(1+page%3));
            CHECK(s.Stage==End && s.Valid() && s.Route==route);
        }
    }
    // Pre-change IDs still describe the same people in the journal and at the ford.
    for(int route=0;route<8;route++) {
        FStory original,restored;
        original.Begin(route,5,1,false);
        std::vector<int> fields;
        original.Values([&](int& value){fields.push_back(value);});
        FValley valley;
        FFisher family;
        CHECK(fields.size()==89);
        CHECK(ReadCampaign(restored,valley,family,int(fields.size()),[&](int i){return fields.at(i);}));
        CHECK(restored.Valid() && restored.Route==route);
        CHECK(restored.Scene()==(route==0?-1:20+4*(route-1)));
    }
    std::puts("Origins passed. 108 starts through Pentecost, 4 jobs each, all 8 legacy route IDs.");
}
