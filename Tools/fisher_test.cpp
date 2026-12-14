// Standalone checks for Night Catch through the handoff to the existing campaign.
#include <algorithm>
#include <array>
#include <cstdio>
#include <cstdlib>
#include <cwchar>
#include <iterator>
#include <vector>

using TCHAR = wchar_t;
#define TEXT(str) L##str
#include "Banks.inl"

using namespace Banks;
#define CHECK(x) do { if (!(x)) { std::fprintf(stderr,"Failed at %s:%d  %s\n",__FILE__,__LINE__,#x); std::exit(1); } } while (false)
#include "kin_test.inl"

namespace {
using Fields = std::vector<int>;
std::array<unsigned,29> choices{};
int roundTrips=0;

struct Game {
    FStory story;
    FValley valley;
    FFisher origin;

    Fields save() {
        Fields data;
        auto write=[&](int& n){data.push_back(n);};
        story.Values(write);
        valley.Values(write);
        origin.Values(write);
        return data;
    }

    // As in BanksRuntime, both the pre-valley and pre-fisher saves are valid.
    bool restore(const Fields& data) {
        Game copy;
        std::size_t i=0;
        auto read=[&](int& n){if(i<data.size())n=data[i]; ++i;};
        copy.story.Values(read);
        if(i<data.size())copy.valley.Values(read);
        if(i<data.size())copy.origin.Values(read);
        if(i!=data.size() || !copy.story.Valid() || !copy.valley.Valid() || !copy.origin.Valid())return false;
        *this=copy;
        return true;
    }

    void checkpoint() {
        auto bytes=save();
        CHECK(restore(bytes));
        CHECK(save()==bytes);
        ++roundTrips;
    }
    void blocked(int n) {
        auto before=save();
        CHECK(!origin.Choose(story,n));
        CHECK(save()==before);
    }
    void answer(int scene,int n=1) {
        CHECK(origin.Scene==scene && *origin.Chapter());
        CHECK(origin.InCity()==(scene>=17 && scene<=20));
        blocked(0);
        blocked(origin.Count()+1);
        CHECK(origin.Choose(story,n));
        CHECK(origin.Record[scene]==n);
        choices[scene]|=1u<<(n-1);
        checkpoint();
    }
};

void layout() {
    Game g;
    g.story.Begin(0,2,1,true);
    g.origin.Begin(g.story);
    g.valley.Visited=3;
    g.origin.NextWatch(g.story,FFisher::Haul);
    g.origin.Catch=1; g.origin.Pull=2;
    g.origin.Hanan=2; g.origin.Miriam=-1; g.origin.Eleazar=-3;
    const Fields data=g.save();
    const Fields prefix={1,FFisher::Haul,1,2,0,0,0,2,-1,-3,0,0,0,0};
    // FStory and FValley have 89 and 16 fields respectively.
    CHECK(data.size()>105+prefix.size()+29 && std::equal(prefix.begin(),prefix.end(),data.begin()+105));
    for(std::size_t n=0;n<data.size();++n) {
        Game read=g;
        const bool legacy=n==89 || n==105;
        CHECK(read.restore(Fields(data.begin(),data.begin()+n))==legacy);
        if(legacy) {
            CHECK(!read.origin.Mode && read.story.Name==2 && read.story.Young);
            CHECK(read.valley.Visited==(n==105?3:0));
        } else CHECK(read.save()==data);
    }
    auto extra=data;
    extra.push_back(0);
    CHECK(!g.restore(extra));
    auto reject=[&](int index,int value){
        auto bad=data;
        bad[105+index]=value;
        CHECK(!g.restore(bad) && g.save()==data);
    };
    reject(0,5); reject(1,FFisher::Carry+1); reject(2,3); reject(3,4); reject(4,3);
    reject(5,2); reject(6,29); reject(10,11); reject(11,2); reject(12,2); reject(13,2);
    for(int k=0;k<29;++k) {
        reject(14+k,-1);
        reject(14+k,Tally[k].Count+1);
    }
    g.checkpoint();
}

Game dawn(bool spotted=false,bool young=false) {
    Game g;
    auto& s=g.story;
    auto& f=g.origin;
    s.Begin(0,2,0,young);
    g.blocked(1);
    f.Begin(s);
    CHECK(f.Active() && !f.Offshore() && s.Minute==1045 && s.Debt==12);
    g.blocked(1);
    for(int w=FFisher::Nets;w<=FFisher::Carry;++w) {
        f.NextWatch(s,w);
        CHECK(!f.Pull && f.Offshore()==(w>=FFisher::Row && w<=FFisher::Land));
        if(w==FFisher::Row)CHECK(s.Minute==1110);
        if(w==FFisher::Haul) {
            for(int cast=0;cast<2;++cast) {
                if(cast){f.NextWatch(s,FFisher::CastNet); f.NextWatch(s,FFisher::Haul);}
                for(int pull=1;pull<=3;++pull){f.Pull=pull;g.checkpoint();}
                ++f.Catch;
            }
        }
        if(w==FFisher::Gale)CHECK(s.Minute==1285 && f.Catch==2);
        if(w==FFisher::Secret)f.Side=spotted?1:2;
        if(w==FFisher::Patrol){CHECK(s.Minute==1390); f.Spotted=spotted;}
        g.checkpoint();
    }
    CHECK(s.Day==2 && s.Minute==245);
    f.FinishNight(s);
    CHECK(f.Mode==2 && f.Scene==0 && f.Seen==int(spotted) && f.Catch==2 && s.Minute==372);
    g.checkpoint();
    return g;
}

void market() {
    auto initial=dawn();
    for(int fish:{1,2})for(int price:{1,2,3})for(int widow:{1,2,3})
    for(int salt:{1,2,3})for(int cook:{1,2,3})for(int clerk:{1,2}) {
        auto g=initial;
        auto& s=g.story;
        g.answer(0,fish); g.answer(1,price); g.answer(2,widow);
        CHECK(s.Trust[2]==(fish==1?1:-1) && s.Honor==(widow==1?1:widow==2?-1:2));
        g.answer(3,salt); g.answer(4,cook);
        const int posted=price==1?2:price==2?3:1;
        const int earnings=int(widow==1)+(salt==1?posted:salt==2?1:0)+(cook==1?(fish==2?3:1):0);
        CHECK(s.Coins==1+earnings && s.Bread==int(cook==2));
        g.answer(5,clerk);
        CHECK(s.Coins==earnings && s.Debt==14 && s.DebtChoice==clerk && g.origin.Kin.Clerk==int(clerk==1));
        g.answer(6);
        const int left=earnings-(cook==2?1:2);
        CHECK(s.Coins==std::max(0,left) && s.Debt==14+std::max(0,-left) && s.Bread==1);
    }
}

Game home(bool spotted,bool young) {
    auto g=dawn(spotted,young);
    g.answer(0,2);g.answer(1,2);g.answer(2);g.answer(3);g.answer(4);g.answer(5);g.answer(6);
    CHECK(g.story.Coins==5);
    return g;
}

void search() {
    for(bool spotted:{false,true}) {
        const auto start=home(spotted,false);
        for(int race:{1,2})for(int place:{1,2,3})for(int carry:{1,2})
        for(int distraction:{1,2,3})for(int reply:{1,2,3}) {
            auto g=start;
            auto& f=g.origin;
            g.answer(7,race);
            g.answer(8,3);g.answer(9,3); // Simon can be asked again after withdrawing.
            g.answer(8,place);
            if(place==3) {
                g.story.Coins=0;
                g.blocked(2);
                g.story.Coins=5;
                g.answer(9,race);
                CHECK(g.story.Coins==5-int(race==2));
            }
            g.answer(10,carry);g.answer(11,distraction);
            const int eleazar=f.Eleazar;
            g.answer(12,reply);
            const int risk=int(spotted)+int(race==2)+int(carry==2)+(place==3?0:place)
                +int(reply==2)-(distraction==3?2:1);
            const bool captured=reply!=3 && risk>=2;
            CHECK(f.Captured==int(captured) && g.story.Aid==(captured?3:1));
            CHECK(f.Eleazar==eleazar+(captured?-2:1) && f.Hanan==-int(captured));
            CHECK(f.Scene==13 && g.story.Day==3 && f.Active());
        }
    }
}

Game arbel(bool fail,bool young) {
    auto g=home(fail,young);
    g.answer(7);g.answer(8,fail?2:1);g.answer(10);g.answer(11,2);g.answer(12);
    CHECK(g.origin.Captured==int(fail));
    g.answer(13);g.answer(14);
    return g;
}

void baskets() {
    const auto start=arbel(false,false);
    for(int reason:{1,2,3})for(int seal:{1,2,3})for(int water:{1,2})for(int gate:{1,2,3,4})
    for(int phrase:{1,2,3})for(int escape:{1,2}) {
        auto g=start;
        auto& s=g.story;
        g.answer(15,reason);g.answer(16,seal);g.answer(17,water);
        const int coins=s.Coins;
        s.Coins=0;g.blocked(1);s.Coins=coins;
        g.answer(18,gate);
        CHECK(s.Coins==coins-int(gate==1));
        g.answer(19,phrase);
        const int wanted=s.Wanted;
        const int rebels=s.Trust[0];
        g.answer(20,escape);
        const bool lost=phrase!=2 || escape==2 || (seal!=2 && gate==2 && wanted>=3);
        CHECK(g.origin.Lost==int(lost) && !g.origin.InCity());
        CHECK(s.Wanted==wanted+2*int(lost) && s.Trust[0]==rebels+(lost?-2:2));
        g.answer(21);
    }
}

Game landing(bool fail,bool young) {
    auto g=arbel(fail,young);
    g.answer(15);g.answer(16,2);g.answer(17);g.answer(18,2);g.answer(19,2);g.answer(20,fail?2:1);g.answer(21);
    CHECK(g.origin.Lost==int(fail));
    return g;
}

void seizure() {
    const auto start=landing(true,false);
    for(int offer:{1,2,3})for(int brother:{1,2,3})for(int meal:{1,2,3,4}) {
        auto g=start;
        auto& f=g.origin;
        g.answer(22,offer);
        CHECK(g.story.Coins==start.story.Coins && !f.Kin.Boat);
        CHECK(g.story.Wanted==start.story.Wanted+2*int(offer==3));
        g.answer(23,brother);
        CHECK(f.Price==int(brother!=1));
        g.answer(24);
        auto before=f;
        g.answer(25,meal);
        CHECK(f.Hanan==before.Hanan+2*int(meal==1) && f.Miriam==before.Miriam+2*int(meal==2));
        CHECK(f.Eleazar==before.Eleazar+2*int(meal==3) && f.Kin.Tamar==before.Kin.Tamar+2*int(meal==4));
        g.answer(26);
        CHECK(f.Mode==3 && f.Scene==27 && f.Count()==3 && g.story.CanWork(Repair));
        g.blocked(4);
    }
}

void river() {
    for(bool young:{false,true})for(bool fail:{false,true})for(int convoy:{1,2,3,4}) {
        auto g=landing(fail,young);
        auto& f=g.origin;
        auto& s=g.story;
        g.answer(22,2);g.answer(23);g.answer(24);g.answer(25,4);g.answer(26);
        s.Work(Repair);
        g.checkpoint();
        CHECK(!f.Kin.Friend() && f.Count()==3);
        g.blocked(4);
        if(convoy==4) {
            const int inflated=s.Debt;
            // With a kind greeting at the booth, two visits and three
            // evenings of corrections unlock the clerk's help.
            for(int n:{1,1,3,1,1}) {
                g.blocked(4);
                CHECK(f.Kin.Resolve(s,4,n)==4);
                g.checkpoint();
            }
            CHECK(f.Kin.Friend() && f.Count()==4 && s.Debt==inflated-inflated/2);
        }
        const int debt=s.Debt;
        g.answer(27,convoy);
        CHECK(s.Allegiance==(convoy==4?3:convoy) && f.Scene==28 && *f.Company());
        if(convoy<=2)CHECK(f.Kin.Boat && !s.Debt);
        if(convoy==3)CHECK(!f.Kin.Boat && s.Debt==debt+2);
        if(convoy==4)CHECK(f.Kin.Friend() && s.Debt==debt);
        const int day=s.Day;
        g.answer(28);
        CHECK(f.Mode==4 && !f.Active() && s.Stage==Jordan && s.Bank && s.Departed);
        CHECK(s.Day==day+3 && s.Minute==460 && s.News==3 && !s.Worked);
        if(convoy==1)CHECK(s.Wanted>=2);
        g.blocked(1);
        for(int testimony:{1,2,3}) {
            auto run=g;
            auto& t=run.story;
            CHECK(t.Choose(1) && t.Choose(1) && t.Stage==Report);
            CHECK(t.Choose(testimony) && t.Testimony==testimony && t.News==7);
            CHECK(t.Choose(1) && t.Stage==Road);
            for(int k=0;k<20;++k) {
                CHECK(t.Scene()==k && t.Choose(1+(k+convoy)%3));
                run.checkpoint();
            }
            CHECK(t.Stage==End && t.Page==20 && t.Young==int(young));
            CHECK(run.origin.Record[27]==convoy && run.origin.Captured==int(fail) && run.origin.Lost==int(fail));
        }
    }
}

#include "market_test.inl"

void coverage() {
    static_assert(std::size(Tally)==29);
    auto text=[](const TCHAR* str,std::size_t maxLength){
        CHECK(str && *str && std::wcslen(str)<=maxLength);
    };
    for(std::size_t i=0;i<choices.size();++i) {
        const auto& scene=Tally[i];
        text(scene.Title,35);text(scene.Speaker,36);text(scene.Body,195);
        CHECK(scene.Count>=1 && scene.Count<=4);
        CHECK(choices[i]==(1u<<scene.Count)-1);
        for(int n=0;n<scene.Count;++n){text(scene.Pick[n],60);text(scene.Result[n],128);}
    }
}
} // namespace

int main() {
    layout();market();search();baskets();seizure();river();coverage();
    TestKin();TestMarket();
    std::printf("Fisher passed 29 scenes, all choices, four convoy outcomes, Pentecost and %d save round trips\n",roundTrips);
}
