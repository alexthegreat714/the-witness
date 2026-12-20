// Rules shared by Unreal and the small, renderer-independent story test.
namespace Banks
{
struct FOption { const TCHAR *Label,*Result; int Group,Delta,Honor; };
struct FScene { int Act; const TCHAR *Title,*Place,*Body; FOption Options[3]; };
struct FEcho { int From,To; const TCHAR* Lines[3]; };
#include "RoadScenes.inl"
static_assert(sizeof(Book)/sizeof(*Book)==48);
static const TCHAR* const Factions[]={
    TEXT("Rebels"),TEXT("Temple households"),TEXT("Pharisees"),TEXT("Herod's court"),
    TEXT("Rome"),TEXT("Desert community"),TEXT("Traders"),TEXT("Samaritans")};
static const TCHAR* const Names[]={TEXT("Simon"),TEXT("Eleazar"),TEXT("Yohanan"),TEXT("Matthias"),TEXT("Judah"),TEXT("Yosef")};
static const TCHAR* const Origins[]={TEXT("Fisherman's son"),TEXT("High priest's servant"),TEXT("Tax collector's son"),TEXT("Roman auxiliary recruit"),
    TEXT("Steward's servant"),TEXT("Salter's son"),TEXT("Pharisee's student"),TEXT("Samaritan")};
// The eight household IDs also index NPCs, past decisions, voices and old saves.
// A new game only offers these three. Never store a menu number as a route ID.
struct FBeginning { int Route; const TCHAR* Hook; };
constexpr FBeginning Beginnings[]={
    {0,TEXT("Your family owes money on its boat. A storm is coming.")},
    {6,TEXT("Two neighbors tell different stories about a borrowed cloak.")},
    {3,TEXT("Your first pay could feed your family or get you through winter.")}
};
constexpr int BeginningCount=sizeof(Beginnings)/sizeof(*Beginnings);
constexpr int StartingRoute(int Digit)
{
    return Digit>=1 && Digit<=BeginningCount?Beginnings[Digit-1].Route:-1;
}
static const TCHAR* const Towns[]={TEXT("Capernaum"),TEXT("Jerusalem"),TEXT("Capernaum"),TEXT("Sebaste"),TEXT("Tiberias"),TEXT("Magdala"),TEXT("Jerusalem"),TEXT("Sychar")};
static const TCHAR* const Trades[]={TEXT("the net-mender"),TEXT("the runner"),TEXT("the tally keeper"),TEXT("the recruit"),TEXT("the steward's boy"),TEXT("the salter"),TEXT("the student"),TEXT("the guide")};
static const TCHAR* const Acts[]={TEXT(""),TEXT("I    /    Origins"),TEXT("II    /    The wilderness"),TEXT("III    /    Galilee"),TEXT("IV    /    The prophet's head"),TEXT("V    /    Blood in the courts"),TEXT("VI    /    Passover"),TEXT("VII    /    Three days"),TEXT("Epilogue    /    Pentecost")};
static const TCHAR* const Dates[]={TEXT(""),TEXT("AD 27"),TEXT("AD 28"),TEXT("AD 28 - 29"),TEXT("AD 29"),TEXT("AD 30 - 32"),TEXT("AD 33"),TEXT("AD 33"),TEXT("AD 33")};
static const TCHAR* const Days[]={TEXT("First day"),TEXT("Second day"),TEXT("Third day"),TEXT("Fourth day"),TEXT("Fifth day"),TEXT("Preparation"),TEXT("Sabbath")};
static const TCHAR* const Truth[]={
    TEXT("I wrote down what I saw. The rest I left blank."),
    TEXT("I gave my patron the story he wanted."),
    TEXT("I kept the names of the people in the water to myself.")};
enum EStage { Uncle,Net,Fish,Hannah,Neighbor,Home,Customs,Refuge,Market,Copyist,Caravan,Gate,Jordan,Water,Report,Crossing,Road,End,Origin,After };
enum EJob { Repair,Scales,Letters,Haul };
constexpr int NetOrder[]={2,1,3};
#include "Experience.inl"
#include "StreetMemory.inl"
struct FStory
{
    int Stage=0,Route=0,Name=0,Style=0,Young=0,Knots=0,Day=4,Minute=480,Coins=1,Bread=0,Debt=4;
    int Trust[8]={},Honor=0,Wanted=0,DebtChoice=0,Aid=0,Allegiance=0,Testimony=0,News=0;
    int Jobs=0,Worked=0,Rested=0,Page=0,Picked[48]={},Side=-1,Bank=0,Departed=0;
    int Friends[8]={};
    // The original field order stays fixed. Experience is a trailing save extension.
    FExperience Practice;
    FStreetMemory Street;
    template<typename F> void Values(F Visit)
    {
        Visit(Stage); Visit(Route); Visit(Name); Visit(Style); Visit(Young); Visit(Knots); Visit(Day); Visit(Minute);
        Visit(Coins); Visit(Bread); Visit(Debt);
        for(int& V:Trust)Visit(V);
        Visit(Honor); Visit(Wanted); Visit(DebtChoice); Visit(Aid); Visit(Allegiance); Visit(Testimony); Visit(News);
        Visit(Jobs); Visit(Worked); Visit(Rested); Visit(Page); for(int& V:Picked)Visit(V);
        Visit(Side); Visit(Bank); Visit(Departed);
        for(int& V:Friends)Visit(V);
    }
    bool Valid() const
    {
        if(Stage<0 || Stage>After || Route<0 || Route>=8 || Name<0 || Name>=6 || Style<0 || Style>=3 ||
           Young<0 || Young>1 || Knots<0 || Knots>3 || Minute<0 || Minute>=1440 || Day<0 || Day>100000 ||
           Aid<0 || Aid>3 || Allegiance<0 || Allegiance>3 || DebtChoice<0 || DebtChoice>3 || Testimony<0 || Testimony>3 ||
           Page<0 || Page>20 || Side< -1 || Side>=8 || Bank<0 || Bank>1 || News<0 || News>7 || Coins<0 || Debt<0 ||
           Jobs<0 || Jobs>400004 || Worked<0 || Worked>15 || Rested<0 || Departed<0 || Departed>1 ||
           (Stage==End && Page!=20) || (Stage==After && Page!=0 && Page!=20) ||
           (Stage==Net && Knots==3) || (Stage==Road && Page==20) || (Stage==Origin && (!Route || Page>=4)) ||
           (Stage>=Crossing && Stage!=Origin && !Testimony))return false;
        for(int V:Picked) if(V<0 || V>3)return false;
        for(int V:Friends) if(V<0 || V>3)return false;
        if(Friends[Route] || !Practice.Valid() || !Street.Valid())return false;
        return true;
    }
    bool Meet(int Other,int Choice)
    {
        if(!Bank || Other<0 || Other>=8 || Route==Other || Friends[Other] || Choice<1 || Choice>3)return false;
        const auto& Option=Travelers[Other].Options[Choice-1];
        Honor+=Option.Honor; Reputation(Option.Group,Option.Delta);
        Practice.Gain(FExperience::Dialogue(48+Other,Choice));
        Friends[Other]=Choice;return true;
    }
    void Begin(int R,int N,int S,bool Safe)
    {
        *this=FStory{};
        Route=R; Name=N; Style=S; Young=int(Safe);
        if(R){ Stage=Origin; Debt=0; }
    }
    int Scene() const {return Stage==Origin?20+4*(Route-1)+Page:Stage==Road?Page:-1;}
    bool Sabbath() const {return (Day+(Minute>=1080))%7==6;}
    bool Open() const {return !Sabbath() && Minute>=360 && Minute<1080;}
    bool Alive() const {return Aid!=3 || Allegiance==3;}
    int Best() const
    {
        if(Side>=0)return Side;
        int Top=0; for(int I=1;I<8;I++)if(Trust[I]>Trust[Top])Top=I;
        return Top;
    }
    void Reputation(int G,int N)
    {
        // A public favor can cost as much as it wins.
        constexpr int Rival[]={4,2,1,0,0,3,5,6};
        Trust[G]+=N;
        if(N>=2)Trust[Rival[G]]--;
    }
    void Advance(int Minutes)
    {
        Minute+=Minutes;
        while(Minute>=1440){Minute-=1440;++Day;Worked=0; if(Wanted>0)--Wanted;}
    }
    void Wait()
    {
        if(Sabbath())Rested++;
        Advance(Minute<420?420-Minute:Minute<1020?1020-Minute:Minute<1200?1200-Minute:1860-Minute);
    }
    bool AtWorksite() const
    {
        return !Bank && (Stage==After || (!Route && Stage>=Neighbor && Stage<=Gate));
    }
    bool CanWork(int J) const
    {
        return J>=0 && J<4 && AtWorksite() && !(Worked&(1<<J)) &&
            ((J==Repair || J==Haul) || Open());
    }
    int Pattern(int J,int I) const
    {
        const int Patterns[][3]={{2,1,3},{1,3,2},{3,2,1},{1,2,3}};
        return Patterns[J][(I+Jobs+Day)%3];
    }
    void Work(int J)
    {
        if(!CanWork(J))return;
        if(Sabbath()){Honor--; Reputation(2,-1);}
        Coins+=Practice.Wage(J);
        if(J==Scales)News|=1;
        if(J==Letters)News|=2;
        Worked|=1<<J; Jobs++; Reputation(J==Letters?5:6,1);
        Advance(Practice.WorkMinutes(J));
        Practice.Gain(FExperience::Job(J),2);
    }
    bool Knot(int N)
    {
        if(Stage!=Net || N!=NetOrder[Knots])return false;
        if(++Knots==3){Stage=Fish; Advance(15); Practice.Gain(FExperience::Craft);}
        return true;
    }
    bool Available(int N) const
    {
        if(N<1 || N>3)return false;
        if(Stage==Customs && N==1 && Coins<Debt)return false;
        if(Stage==Refuge && N==1 && !Bread)return false;
        if(Stage==Caravan && N==3 && Coins<2 && Trust[6]<2)return false;
        return true;
    }
    bool Choose(int N)
    {
        if(!Available(N))return false;
        int K=Scene();
        if(K>=0)
        {
            const FOption& Opt=Book[K].Options[N-1];
            Practice.Gain(FExperience::Dialogue(K,N));
            Picked[K]=N; Honor+=Opt.Honor; Reputation(Opt.Group,Opt.Delta);
            if(K==Commitment)Side=Opt.Group;
            if(K==0 && N==3)Coins+=2;
            if(K==TombIndex && N==2)Debt=0;
            if(Stage==Origin && ++Page==4){Page=0; Stage=Jordan; Bank=1; Departed=1; Day+=3;}
            else if(Stage==Road && ++Page==20)Stage=End;
            return true;
        }
        switch(Stage)
        {
        case Uncle: case Fish: break;
        case Hannah: Bread=2;break;
        case Neighbor: News|=1;break;
        case Home: --Bread;break;
        case Customs:
            Practice.Gain(N==1?FExperience::Trade:N==2?FExperience::Fellowship:FExperience::Insight);
            DebtChoice=N;
            if(N==1){Coins-=Debt;Debt=0;Reputation(6,2);Honor++;}
            if(N==2){Debt=2;Reputation(3,1);Reputation(6,1);}
            if(N==3){Wanted++;Reputation(0,2);Reputation(6,-2);}
            break;
        case Refuge:
            Practice.Gain(N==1?FExperience::Fellowship:N==2?FExperience::Insight:FExperience::Trade);
            Aid=N;
            if(N==1){Bread--;Honor++;Reputation(0,2);Wanted++;}
            if(N==2){Reputation(2,1);Honor++;}
            if(N==3){Reputation(3,2);Honor--;Coins+=2;}
            break;
        case Market: News|=1;Coins++;Practice.Gain(FExperience::Trade);break;
        case Copyist: News|=2;Reputation(5,1);Practice.Gain(FExperience::Insight);break;
        case Caravan:
            Practice.Gain(N==1?FExperience::Fellowship:N==2?FExperience::Insight:FExperience::Trade);
            Allegiance=N;
            if(N==1){Reputation(0,3);Wanted+=2;Reputation(3,-2);}
            if(N==2){Debt=0;Reputation(3,3);Reputation(4,1);Wanted=0;}
            if(N==3){if(Trust[6]<2)Coins-=2;Reputation(6,2);Reputation(7,1);Honor++;}
            break;
        case Gate:
            if(Wanted>=2){Advance(120);if(Coins)Coins--;}
            Bank=1; Departed=1; Day+=3; Minute=460; Worked=0;break;
        case Jordan: News|=4;break;
        case Water: break;
        case Report:
            Practice.Gain(N==1?FExperience::Insight:N==2?FExperience::Trade:FExperience::Fellowship);
            Testimony=N;
            if(N==1){Honor++;Reputation(5,2);}
            if(N==2){Honor--;Reputation(3,2);Coins+=2;}
            if(N==3){Reputation(0,1);Reputation(7,1);}
            break;
        case Crossing:
            if(N==1){Stage=Road;Page=0;}else {Stage=After;Bank=int(N==2);}
            return true;
        case End: Stage=After; Bank=int(N==2);return true;
        case After:
            if(N==1)Stage=Page==20?End:Crossing;
            else Bank=1-Bank;
            return true;
        default:return false;
        }
        Stage++; Advance(12);return true;
    }
    const TCHAR* Echo(int K) const
    {
        for(auto& M:Memory)if(M.To==K && Picked[M.From])return M.Lines[Picked[M.From]-1];
        return TEXT("");
    }
};
#include "WestStories.inl"
#include "Kin.inl"
#include "TallyScenes.inl"
#include "Fisher.inl"
#include "Market.inl"
#include "StreetRules.inl"
#include "CampaignSave.inl"
}
