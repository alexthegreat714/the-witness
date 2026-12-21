// Standalone tests, intentionally outside Unreal/Source so UBT does not compile main().
#include <algorithm>
#include <array>
#include <cstdlib>
#include <cstdio>
#include <cwchar>
#include <iterator>
#include <vector>

using TCHAR = wchar_t;
#define TEXT(str) L##str
#include "Banks.inl"

namespace {
using namespace Banks;
#define CHECK(x) do { if (!(x)) { std::fprintf(stderr,"Banks test failed at %s:%d  %s\n",__FILE__,__LINE__,#x); std::exit(1); } } while (false)
int savedStates=0;
std::array<unsigned,48> seen{};
using File = std::vector<int>;

File save(FStory state) {
    File data;
    state.Values([&](int& field) { data.push_back(field); });
    return data;
}

FStory load(const File& data) {
    FStory state;
    auto next=data.begin();
    state.Values([&](int& field) {
        CHECK(next!=data.end());
        field=*next++;
    });
    CHECK(next==data.end());
    return state;
}

// Freeze the ordering independently of the visitor and make omitted/duplicated fields visible.
File layout(const FStory& s) {
    File p{s.Stage,s.Route,s.Name,s.Style,s.Young,s.Knots,s.Day,s.Minute,s.Coins,s.Bread,s.Debt};
    p.insert(p.end(), std::begin(s.Trust),std::end(s.Trust));
    p.insert(p.end(), {s.Honor,s.Wanted,s.DebtChoice,s.Aid,s.Allegiance,s.Testimony,s.News,
                       s.Jobs,s.Worked,s.Rested,s.Page});
    p.insert(p.end(), std::begin(s.Picked),std::end(s.Picked));
    p.insert(p.end(), {s.Side,s.Bank,s.Departed});
    p.insert(p.end(),std::begin(s.Friends),std::end(s.Friends));
    return p;
}

void checkpoint(FStory& s) {
    CHECK(s.Valid());
    File data=save(s);
    CHECK(data==layout(s));
    s=load(data);
    CHECK(s.Valid());
    CHECK(save(s)==data);
    ++savedStates;
}

void badSave() {
    File sentinels;
    for(int i=1;i<=89;i++)sentinels.push_back(i);
    CHECK(layout(load(sentinels))==sentinels);
    FStory initial;
    CHECK(initial.Valid());
    for(int i=0;i<8;++i)for(int n=1;n<=3;++n){
        FStory pilgrim;
        pilgrim.Begin(i,0,0,false);
        CHECK(!pilgrim.Meet((i+1)%8,n));
        pilgrim.Bank=1; pilgrim.Stage=Jordan;
        for(int other=0;other<8;++other){
            CHECK(pilgrim.Meet(other,n)==(i!=other));
            CHECK(pilgrim.Friends[other]==(i==other?0:n));
            CHECK(!pilgrim.Meet(other,n));
            checkpoint(pilgrim);
        }
    }
    auto reject=[](int FStory::*field,int value) {
        FStory state;
        state.*field=value;
        CHECK(!load(save(state)).Valid());
    };
    reject(&FStory::Stage,-1);
    reject(&FStory::Stage,After+1);
    reject(&FStory::Route,8);
    reject(&FStory::Name,6);
    reject(&FStory::Style,3);
    reject(&FStory::Young,2);
    reject(&FStory::Minute,1440);
    reject(&FStory::Day,-1);
    reject(&FStory::Knots,4);
    reject(&FStory::Page,-1);
    reject(&FStory::Page,21);
    reject(&FStory::Side,8);
    reject(&FStory::Coins,-1);
    reject(&FStory::News,8);
    reject(&FStory::Jobs,-1);
    reject(&FStory::Worked,16);
    reject(&FStory::Rested,-1);
    reject(&FStory::Departed,2);
    reject(&FStory::DebtChoice,4);
    reject(&FStory::Aid,4);
    reject(&FStory::Testimony,4);
    reject(&FStory::Allegiance,4);
    reject(&FStory::Bank,2);
    for(int i=0;i<48;i++) {
        FStory s;
        s.Picked[i]=4;
        CHECK(!load(save(s)).Valid());
    }
    FStory s;
    s.Stage=Net; s.Knots=3;
    CHECK(!s.Valid());
    s.Begin(1,0,0,false); s.Page=4;
    CHECK(!s.Valid());
    s.Begin(0,0,0,false); s.Stage=Road;
    CHECK(!s.Valid());
    s.Testimony=1; s.Page=20;
    CHECK(!s.Valid());
    s.Stage=End; s.Page=2;
    CHECK(!s.Valid());
}

void pick(FStory& s,int choice,int expected) {
    CHECK(s.Available(choice));
    CHECK(s.Choose(choice));
    CHECK(s.Stage==expected);
    checkpoint(s);
}

void blocked(FStory& s,int choice) {
    const auto snapshot=save(s);
    CHECK(!s.Available(choice));
    CHECK(!s.Choose(choice));
    CHECK(save(s)==snapshot);
}

FStory firstMorning(bool young) {
    FStory s;
    s.Begin(0,0,1,young);
    CHECK(!s.CanWork(Repair));
    CHECK(!s.Knot(2));
    blocked(s,0); blocked(s,4);
    pick(s,1,Net);
    CHECK(!s.Choose(2));
    constexpr int order[]={2,1,3};
    for(int n:order) {
        const auto snapshot=save(s);
        for(int k=0;k<5;k++) if(k!=n) {
            CHECK(!s.Knot(k));
            CHECK(save(s)==snapshot);
        }
        CHECK(s.Knot(n));
        checkpoint(s);
    }
    CHECK(s.Stage==Fish && s.Knots==3 && !s.Knot(1));
    pick(s,1,Hannah);
    pick(s,1,Neighbor);
    CHECK(s.Bread==2);
    return s;
}

void clocks() {
    auto s=firstMorning(false);
    for(int day=0;day<14;day++)for(int m=0;m<1440;m++) {
        s.Day=day; s.Minute=m;
        const bool closed=(day%7==5 && m>=1080) || (day%7==6 && m<1080);
        CHECK(s.Sabbath()==closed);
        CHECK(s.Open()==(!closed && m>=360 && m<1080));
        CHECK(s.CanWork(Scales)==s.Open());
        CHECK(s.CanWork(Letters)==s.Open());
        CHECK(s.CanWork(Repair) && s.CanWork(Haul));
    }
    s.Day=5; s.Minute=1079; CHECK(s.Open());
    s.Advance(1); CHECK(s.Sabbath());
    s.Work(Scales); s.Work(Letters);
    CHECK(!s.Worked && !s.Jobs);
    s.Wait(); CHECK(s.Minute==1200 && s.Rested==1);
    s.Wait(); CHECK(s.Day==6 && s.Minute==420 && s.Rested==2);
    s.Work(Haul);
    CHECK(s.Honor==-1 && s.Trust[2]==-1 && s.Jobs==1 && s.Coins==4);
    s.Wait(); CHECK(s.Minute==1020 && s.Rested==3);
    s.Wait(); CHECK(s.Minute==1200 && s.Rested==4 && !s.Sabbath());
    s.Wanted=3;
    s.Wait(); CHECK(s.Day==7 && s.Minute==420 && s.Open() && s.Rested==4);
    CHECK(!s.Worked && s.Wanted==2);
    s.Advance(3*1440);
    CHECK(s.Day==10 && s.Minute==420 && !s.Wanted);
    checkpoint(s);
}

void livelihoods() {
    auto s=firstMorning(false);
    CHECK(!s.CanWork(-1) && !s.CanWork(4));
    for(int j=0;j<4;j++) {
        for(int d=0;d<3;d++) {
            auto t=s; t.Day=d;
            std::array<int,3> order={t.Pattern(j,0),t.Pattern(j,1),t.Pattern(j,2)};
            std::sort(order.begin(),order.end());
            CHECK((order==std::array<int,3>{1,2,3}));
            t.Day++;
            CHECK(t.Pattern(j,0)==s.Pattern(j,(d+1-s.Day%3+3)%3));
        }
        CHECK(s.CanWork(j));
        int minute=s.Minute;
        s.Work(j);
        CHECK(s.Minute==minute+60 && !s.CanWork(j));
        CHECK(s.Worked==((1<<(j+1))-1));
        auto snapshot=save(s);
        s.Work(j);
        CHECK(save(s)==snapshot);
        checkpoint(s);
    }
    CHECK(s.Coins==10 && s.News==3 && s.Jobs==4);
    CHECK(s.Trust[6]==3 && s.Trust[5]==1 && s.Honor==0);
    s.Advance(1440-s.Minute);
    CHECK(!s.Worked && s.CanWork(Repair) && !s.CanWork(Letters));
    s.Wait();
    CHECK(s.CanWork(Letters));
    s.Bank=1;
    for(int j=0;j<4;j++) CHECK(!s.CanWork(j));
    s=firstMorning(false);
    pick(s,1,Home); pick(s,1,Customs);
    blocked(s,1);
    pick(s,2,Refuge);
    s.Bread=0;
    blocked(s,1);
    pick(s,2,Market); pick(s,1,Copyist); pick(s,1,Caravan);
    s.Coins=1; s.Trust[6]=1;
    blocked(s,3);
    s.Trust[6]=2;
    pick(s,3,Gate);
    CHECK(s.Coins==1);
}

void report(FStory& s,int choice) {
    pick(s,1,Water);
    CHECK((s.News&4)!=0);
    pick(s,1,Report);
    int honor=s.Honor,coins=s.Coins;
    pick(s,choice,Crossing);
    CHECK(s.Testimony==choice);
    CHECK(s.Honor==honor+(choice==1?1:choice==2?-1:0));
    CHECK(s.Coins==coins+(choice==2?2:0));
}

void visit(FStory s,int stage) {
    for(int branch:{2,3}) {
        auto t=s;
        pick(t,branch,After);
        CHECK(t.Bank==int(branch==2));
        for(int toggle:{2,3}) {
            pick(t,toggle,After);
            CHECK(t.Bank==int((branch==2)==(toggle==3)));
        }
        pick(t,1,stage);
        CHECK(t.Page==s.Page && t.Testimony==s.Testimony && t.Side==s.Side);
    }
}

void fisherman() {
    for(bool safe:{false,true})for(int debt=1;debt<=3;debt++)for(int aid=1;aid<=3;aid++)
    for(int loyalty=1;loyalty<=3;loyalty++)for(int witness=1;witness<=3;witness++) {
        auto s=firstMorning(safe);
        if(debt==1)s.Work(Haul);
        pick(s,1,Home);
        pick(s,1,Customs);
        CHECK(s.Bread==1);
        pick(s,debt,Refuge);
        CHECK(s.DebtChoice==debt && s.Debt==2*(debt-1) && s.Coins==(debt==1?0:1));
        if(debt==3)CHECK(s.Trust[0]==2 && s.Trust[4]==-1 && s.Trust[6]==-2);
        pick(s,aid,Market);
        CHECK(s.Aid==aid && s.Bread==int(aid!=1));
        pick(s,1,Copyist);
        pick(s,1,Caravan);
        CHECK(s.News==3);
        const int coins=s.Coins, traders=s.Trust[6];
        pick(s,loyalty,Gate);
        CHECK(s.Allegiance==loyalty && s.Alive()==(aid!=3 || loyalty==3));
        CHECK(s.Coins==coins-(loyalty==3&&traders<2?2:0));
        if(loyalty==2)CHECK(s.Debt==0 && !s.Wanted);
        int before=s.Coins,day=s.Day,wanted=s.Wanted;
        pick(s,1,Jordan);
        CHECK(s.Coins==before-int(wanted>=2 && before>0));
        CHECK(s.Day==day+3 && s.Bank==1 && s.Departed && !s.Worked);
        for(int j=0;j<4;j++)CHECK(!s.CanWork(j));
        report(s,witness);
        CHECK(s.News==7);
        visit(s,Crossing);
        pick(s,1,Road);
        CHECK(s.Page==0 && s.Scene()==0);
    }
}

void scene(FStory& s,int k,int n,int next) {
    CHECK(s.Scene()==k);
    const auto& answer=Book[k].Options[n-1];
    const int coins=s.Coins, group=s.Trust[answer.Group], honor=s.Honor;
    pick(s,n,next);
    CHECK(s.Picked[k]==n);
    CHECK(s.Honor==honor+answer.Honor);
    CHECK(s.Trust[answer.Group]==group+answer.Delta);
    CHECK(s.Coins==coins+(k==0 && n==3?2:0));
    if(k==Commitment)CHECK(s.Side==answer.Group && s.Best()==s.Side);
    if(k==TombIndex && n==2)CHECK(!s.Debt);
    seen[k]|=1u<<(n-1);
}

void arrivals() {
    FStory s;
    for(int r=0;r<8;r++)for(int name=0;name<6;name++)for(int style=0;style<3;style++)
    for(bool safe:{false,true}) {
        s.Coins=72; s.Wanted=19; s.Picked[42]=2; s.Side=4;
        s.Begin(r,name,style,safe);
        CHECK(s.Stage==(r?Origin:Uncle));
        CHECK(s.Route==r && s.Name==name && s.Style==style && s.Young==int(safe));
        CHECK(s.Coins==1 && s.Debt==(r?0:4) && !s.Wanted && !s.Picked[42] && s.Side==-1);
        checkpoint(s);
    }
    // Every prologue permutation, carried into the shared baptism and the common road.
    for(int r=0;r<8;r++)for(bool safe:{false,true})for(int path=0;path<(r?81:3);path++) {
        s.Begin(r,0,0,safe);
        if(r) {
            int choices=path;
            for(int i=0;i<4;i++,choices/=3) {
                for(int j=0;j<4;j++) CHECK(!s.CanWork(j));
                scene(s,20+4*(r-1)+i,1+choices%3,i==3?Jordan:Origin);
            }
            CHECK(s.Page==0 && s.Departed && s.Bank==1);
            CHECK(*s.Echo(-1));
        } else {
            s=firstMorning(safe);
            pick(s,1,Home); pick(s,1,Customs); pick(s,2,Refuge);
            pick(s,1,Market); pick(s,1,Copyist); pick(s,1,Caravan);
            pick(s,1,Gate); pick(s,1,Jordan);
        }
        report(s,1+path%3);
        pick(s,1,Road);
        for(int i=0;i<20;i++)scene(s,i,1+(i+path)%3,i==19?End:Road);
        CHECK(s.Scene()==-1 && s.Page==20 && s.Side>=0 && s.Best()==s.Side);
        CHECK(s.Picked[19]!=0 && Book[19].Act==8);
        visit(s,End);
    }
    for(unsigned bits:seen)CHECK(bits==7);
}

// Use the field visitors directly. The old checkpoint stops at Friends[7].
// The optional sixteen fields after that must be complete or entirely absent.
File valleySave(FStory story, FValley valley) {
    auto data=save(story);
    valley.Values([&](int& v){data.push_back(v);});
    return data;
}

bool valleyRestore(const File& data, FStory& story, FValley& valley) {
    FStory tmp;
    FValley region;
    std::size_t i=0;
    auto read=[&](int& value){ if(i<data.size())value=data[i]; ++i; };
    tmp.Values(read);
    if(i<data.size())region.Values(read);
    if(i!=data.size() || !tmp.Valid() || !region.Valid())return false;
    story=tmp;
    valley=region;
    return true;
}

void valleyStorage() {
    auto story=firstMorning(true);
    const auto old=save(story);
    FValley valley;
    valley.Area=3; valley.Visited=7; valley.Done[0]=3; valley.Done[6]=1;
    auto expected=old;
    expected.insert(expected.end(),{3, 3,0,0, 0,0,0, 1,0,0, 0,0,0,0, 0,7});
    CHECK(valleySave(story,valley)==expected);
    CHECK(valleyRestore(old,story,valley));
    CHECK(save(story)==old && valley.Count()==0 && valley.Area==0);
    CHECK(!valley.Learned && !valley.Visited);
    CHECK(valleyRestore(expected,story,valley));
    CHECK(valleySave(story,valley)==expected);
    auto reject=[&](const File& invalid){
        CHECK(!valleyRestore(invalid,story,valley));
        CHECK(valleySave(story,valley)==expected);
    };
    for(std::size_t i=0;i<expected.size();i++) {
        if(i!=old.size())reject(File(expected.begin(),expected.begin()+i));
    }
    auto trailing=expected;
    trailing.push_back(0);
    reject(trailing);
    auto invalidField=[&](int offset,int value) {
        auto invalid=expected;
        invalid[old.size()+offset]=value;
        reject(invalid);
    };
    invalidField(0,-1); invalidField(0,8);
    invalidField(14,-1); invalidField(14,2);
    invalidField(15,-1); invalidField(15,128);
    for(int slot=1;slot<=13;slot++){
        invalidField(slot,-1);
        invalidField(slot,4);
    }
    // Last task cannot be restored without a second step, even if step one exists.
    invalidField(3,2);invalidField(5,1);invalidField(6,1);invalidField(9,1);
}

void valleyRoutes() {
    static_assert(std::size(Banks::Work)==13);
    constexpr int district[]={1,1,1,2,2,2,3,3,3,4,5,6,7};
    constexpr int rival[]={4,2,1,0,0,3,5,6};
    constexpr int pay[][3]={{1,2,0},{1,2,0},{2,2,1},{1,1,3},{1,3,1},{1,2,0},
                           {1,2,0},{0,1,2},{1,0,3},{1,0,2},{0,1,2},{1,2,0},{0,1,2}};
    // Each run has a different settlement order. The mixed route starts all three
    // jobs before dispatching the cart, so the bonus must never be retroactive.
    constexpr int route[][13]={{0,1,2,9,3,4,5,11,6,7,8,10,12},
                               {6,7,8,12,11,3,4,5,9,0,1,2,10},
                               {10,0,9,3,6,1,4,7,12,11,2,8,5}};
    std::array<unsigned,13> covered{};
    for(int testimony:{0,1,2,3})for(int answer:{1,2,3})for(int shipment:{1,2,3})
    for(const auto& order:route) {
        FStory s;
        if(testimony) {
            s.Stage=Jordan; s.Bank=1; s.Departed=1;
            report(s,testimony);
            pick(s,3,After);
        } else s.Stage=Neighbor;
        s.Minute=1430; s.Wanted=2; s.Worked=3;
        FValley v;
        CHECK(v.Valid() && v.Count()==0);
        for(int i:{-1,0,8})CHECK(v.Next(i)==-1);
        auto refuse=[&](int i,int n){
            const auto before=valleySave(s,v);
            CHECK(!v.Decide(s,i,n));
            CHECK(valleySave(s,v)==before);
        };
        refuse(0,1);
        int count=0;
        for(int i:order) {
            const int area=district[i],n=i==2?shipment:answer;
            v.Area=area;
            v.Visited|=1<<(area-1);
            CHECK(v.Next(area)==i);
            refuse(-1,n); refuse(13,n);
            refuse(i,0); refuse(i,4);
            for(int k=0;k<13;k++)if(k!=i)refuse(k,n);
            const auto& task=Banks::Work[i];
            const auto& reply=task.Reply[n-1];
            CHECK(*task.Speaker && *task.Title && *task.Body && *task.Prompt);
            CHECK(*reply.Label && *reply.Result && reply.Group>=0 && reply.Group<8);
            CHECK(task.Copper[n-1]==pay[i][n-1]);
            const auto before=s;
            const int bonus=int((i==3 && v.Done[2]==1)||(i==6 && v.Done[2]==2));
            CHECK(v.Decide(s,i,n));
            covered[i]|=1u<<(n-1);
            CHECK(v.Valid() && s.Valid() && v.Done[i]==n && v.Count()==++count);
            CHECK(s.Coins==before.Coins+pay[i][n-1]+bonus);
            CHECK(s.Bread==before.Bread+int((i==8&&n==2)||(i==10&&n==1)));
            CHECK(s.Honor==before.Honor+reply.Honor);
            CHECK(s.Jobs==before.Jobs+int(i==0||i==3||i==6));
            CHECK(s.Minute+1440*s.Day==before.Minute+1440*before.Day+15);
            // The patrol changes at midnight. Work renews at sunset only.
            CHECK(s.Wanted==1 && s.Worked==3 && s.Stage==before.Stage && s.Testimony==testimony);
            for(int f=0;f<8;f++) {
                int delta=(f==reply.Group?reply.Delta:0)-int(reply.Delta>=2 && f==rival[reply.Group]);
                CHECK(s.Trust[f]==before.Trust[f]+delta);
            }
            CHECK(v.Learned==int(testimony!=0 && v.Done[7]!=0));
            refuse(i,n); refuse(i,n==3?1:3);
            auto data=valleySave(s,v);
            v={}; s={};
            CHECK(valleyRestore(data,s,v));
            CHECK(valleySave(s,v)==data);
        }
        CHECK(v.Count()==13 && v.Visited==127 && s.Jobs==3);
        for(int area=1;area<=7;area++)CHECK(v.Next(area)==-1);
        // Reaching the Jordan after helping with preparations cannot turn the
        // earlier visit into firsthand knowledge of the wedding.
        if(!testimony) {
            s.Stage=Jordan; s.Bank=1;
            report(s,2);
            CHECK(!v.Learned);
        }
    }
    for(auto mask:covered)CHECK(mask==7);
}

void content() {
    static_assert(std::size(Book)==48 && Commitment>=0 && Commitment<19 && TombIndex<19);
    for(int i=0;i<48;i++) {
        auto& entry=Book[i];
        CHECK(entry.Title && *entry.Title && entry.Place && *entry.Place && entry.Body && *entry.Body);
        CHECK(entry.Act>=1 && entry.Act<=8);
        if(i>0 && i<20)CHECK(entry.Act>=Book[i-1].Act);
        if(i>=20)CHECK(entry.Act==1);
        for(auto& opt:entry.Options) {
            CHECK(opt.Label && *opt.Label && opt.Result && *opt.Result);
            CHECK(opt.Group>=0 && opt.Group<8);
        }
    }
    for(const auto& e:Memory) {
        CHECK(e.From>=0 && e.From<48 && e.To>=-1 && e.To<48);
        if(e.To==-1) CHECK(e.From>=20 && e.From%4==3); // last origin choice at Jordan
        CHECK(e.From!=e.To);
        FStory s;
        CHECK(!*s.Echo(e.To));
        for(int choice=1;choice<=3;choice++) {
            s.Picked[e.From]=choice;
            CHECK(e.Lines[choice-1] && *e.Lines[choice-1]);
            CHECK(std::wcscmp(s.Echo(e.To),e.Lines[choice-1])==0);
        }
    }
    for(int i=0;i<8;i++) {
        FStory s;
        s.Reputation(i,2);
        CHECK(s.Best()==i && s.Trust[i]==2);
        CHECK(std::count(std::begin(s.Trust),std::end(s.Trust),-1)==1);
    }
}
} // namespace

int main() {
    badSave();
    clocks();
    livelihoods();
    fisherman();
    std::puts("Banks passed: calendar, work, net, family, gate, testimony and save validation");
    content();
    arrivals();
    valleyStorage();
    valleyRoutes();
    std::puts("West passed: 13 tasks, 39 replies, 108 circuits, shipment bonuses and old/new field layouts");
    std::printf("Banks passed: 8 origins, 144 scene options, %zu memories, %d save round trips, Pentecost\n",
                std::size(Banks::Memory),savedStates);
}
