// Small conversations run on world time. No quest marker or gaze triggers them.
// Locking a site reserves room for a pair, even if the player never approaches.
struct FStreetSite
{
    const TCHAR *Title,*Help,*Question;
    int Group,Region,X,Y,First,ModelA,ModelB,Faction;
    FExperience::ESkill Skill;
};
static constexpr FStreetSite StreetSites[]={
    {TEXT("The torn net"),TEXT("Splice the net"),TEXT("What tore it?"),0,0,1090,246,3,4,3,-1,FExperience::Craft},
    {TEXT("A thumb on the scale"),TEXT("Check the weight"),TEXT("How much for the fish?"),2,0,-2730,180,19,2,0,6,FExperience::Trade},
    {TEXT("Two riders"),TEXT("Keep watch"),TEXT("Who followed you?"),1,0,-1980,167,35,1,5,0,FExperience::Fellowship},
    {TEXT("Hoofprints by the jar"),TEXT("Follow the tracks"),TEXT("What did you lose?"),1,0,-751,148,5,2,2,-1,FExperience::Fellowship},
    {TEXT("The guard's search"),TEXT("Lift the baskets"),TEXT("What are you looking for?"),0,0,1065,-110,39,0,5,3,FExperience::Craft},
    {TEXT("A fever on the Sabbath"),TEXT("Sit with the sick man"),TEXT("Can we help today?"),2,0,-3775,167,4,4,1,2,FExperience::Fellowship},
    {TEXT("A smaller piece"),TEXT("Give one copper"),TEXT("Who is hungry?"),2,0,-3410,149,3,2,5,-1,FExperience::Fellowship},
    {TEXT("Jars from Magdala"),TEXT("Unload the jars"),TEXT("How was the crossing?"),0,0,850,157,74,1,0,6,FExperience::Trade},
    {TEXT("One mark too many"),TEXT("Check the tally"),TEXT("Why does he owe?"),1,0,-1480,138,24,1,3,6,FExperience::Trade},
    {TEXT("A loose rope"),TEXT("Tie up the boat"),TEXT("Why are you here?"),0,0,1460,-94,112,1,2,-1,FExperience::Craft},
    {TEXT("Blood on the road"),TEXT("Bind his wound"),TEXT("Where did you fall?"),3,0,-4730,-147,36,1,4,-1,FExperience::Fellowship},
    {TEXT("Word from the Jordan"),TEXT("Share your water"),TEXT("Who did you hear?"),3,0,-5220,-130,6,5,0,-1,FExperience::Fellowship},
    {TEXT("The missing salt"),TEXT("Look under the sail"),TEXT("Did the shipment arrive?"),4,1,-1630,163,2,0,2,6,FExperience::Trade},
    {TEXT("Stone at the gate"),TEXT("Help move the stone"),TEXT("What are you building?"),5,2,-156,17640,3,4,3,3,FExperience::Craft},
    {TEXT("The dry vines"),TEXT("Clear the channel"),TEXT("Where is the spring?"),6,3,-17430,153,2,0,2,-1,FExperience::Craft}
};
static_assert(sizeof(StreetSites)/sizeof(*StreetSites)==StreetCount);
// The two opening lines contain these details. Reserve answers, personal
// favors, paid work and locations on the atlas for an actual introduction.
static constexpr const TCHAR* StreetClues[]={
    TEXT("Half the catch"),TEXT("A thumb on it"),TEXT("Lost in the reeds"),
    TEXT("Tracks by the jar"),TEXT("Toll paid"),TEXT("Can we carry?"),
    TEXT("A copper a tail"),TEXT("Two jars left"),TEXT("A split in the wood"),
    TEXT("Slipping rope"),TEXT("Need a bandage"),TEXT("He came home wet"),
    TEXT("Three by the vats"),TEXT("A blocked gate"),TEXT("Leaves in the ditch")
};
static_assert(sizeof(StreetClues)/sizeof(*StreetClues)==StreetCount);

// Speech still travels beyond readable words. Paying attention to one pair
// makes individual words clearer, but never through a whole building.
struct FStreetEar
{
    static constexpr double Voices=980.,Words=685.;
    bool Focus=false,Clear=false,Muffled=false;
    double Rank=Voices;
    static FStreetEar Listen(double Distance,double Aim,bool Wall,bool Low,bool Open,bool Holding)
    {
        if(Distance>=Voices)return {};
        const bool Intent=(Wall || Low) && Aim>=(Holding?.51:.574);
        const bool PickUp=Open && Intent && Distance<(Wall?940.:800.);
        const bool Readable=Open && (Distance<Words || PickUp);
        // A nearby mumble shouldn't drown out intelligible speech down the
        // lane. Small biases prevent flipping voices as the player turns.
        return {PickUp,Readable,!Open,Distance-(Readable?1000.:0.)-(PickUp?310.:0.)-(Holding?75.:0.)};
    }
};
// One window per saved encounter ID. Pairs sharing the same patch of road
// are staggered so people can finish their work before another crew arrives.
static constexpr FHourWindow StreetHours[]={
    {0,2,   TEXT("First to third")},       // Mend the morning catch
    {3,5,   TEXT("Fourth to sixth")},      // Weigh the fish
    {12,13, TEXT("Evening to midnight")},  // Riders
    {1,3,   TEXT("Second to fourth")},     // Tamar's lamb
    {3,5,   TEXT("Fourth to sixth")},      // Guard's search
    {0,11,  TEXT("Sabbath daylight")},     // Fever
    {1,2,   TEXT("Second to third")},      // Widow
    {6,8,   TEXT("Seventh to ninth")},     // Unload jars
    {6,9,   TEXT("Seventh to tenth")},     // Tally
    {9,11,  TEXT("Tenth to dusk")},        // Loose rope
    {13,14, TEXT("Midnight to cockcrow")}, // Wounded traveler
    {15,0,  TEXT("Morning to first")},     // News from the Jordan
    {0,5,   TEXT("Dawn to sixth")},        // Magdala
    {2,8,   TEXT("Third to ninth")},       // Tiberias
    {7,10,  TEXT("Eighth to eleventh")}    // Cana
};
static_assert(sizeof(StreetHours)/sizeof(*StreetHours)==StreetCount);
inline bool StreetScheduled(const FStory& S,const FFisher& Family,int Id)
{
    if(Id<0 || Id>=StreetCount || !StreetHours[Id].Allows(S.Minute))return false;
    if(Family.Mode==2 && Family.Scene<=12 && (Id==1 || Id==6 || Id==8))return false;
    if(Id==0 && Family.Mode==1 && Family.Watch!=FFisher::Family)return false;
    if(Id==5)return S.Sabbath();
    if(Id==3 && (Family.Kin.Lamb || Family.Kin.Search))return false;
    if(Id==2 && S.Allegiance)return false;
    return Id==2 || Id==10 || Id==11 || !S.Sabbath();
}
inline bool StreetOpen(const FStory& S,const FFisher& Family,int Id)
{
    return StreetScheduled(S,Family,Id) && !S.Street.Done(Id) && !S.Street.Wait[Id];
}
inline bool StreetAnswer(FStory& S,FFisher& Family,int Id,int Answer)
{
    if(!StreetOpen(S,Family,Id) || (Answer!=1 && Answer!=2))return false;
    if(Answer==1 && Id==6 && S.Coins<1)return false;
    S.Street.Result[Id]=Answer==1?FStreetMemory::Helped:FStreetMemory::Asked;
    S.Street.Wait[Id]=0;
    if(Answer==2)
    {
        S.Practice.Gain(FExperience::Insight);
        if(Id==11)S.News|=2;
        if(Id==8 && Family.Mode)Family.Kin.Clerk=1;
        return true;
    }
    const auto& Site=StreetSites[Id];
    S.Practice.Gain(Site.Skill);
    if(Site.Faction>=0)S.Reputation(Site.Faction,1);
    if(Id==6){--S.Coins;++S.Honor;}
    if(Id==10 || Id==11)++S.Honor;
    if(Family.Mode)
    {
        if(Id==0)++Family.Hanan;
        if(Id==1)++Family.Miriam;
        if(Id==2)++Family.Eleazar;
        if(Id==3 && Family.Kin.Tamar<100)++Family.Kin.Tamar;
    }
    return true;
}
// Pending input never cuts off a line. An invitation has one bounded
// extension even if Q is pressed repeatedly. The actors leave afterwards.
struct FStreetBeat
{
    enum EPhase { Rest, Approach, Opening, Reply, Pause, Ending, Departure, Home };
    int Phase=Rest,Answer=0;
    float Age=0,Grace=0;
    float Heard[2]={};
    bool Seen=false,Joined=false,Interrupted=false,Extended=false;
    void Start(){*this=FStreetBeat{};Phase=Approach;}
    bool CanJoin()const{return Phase>=Opening && Phase<=Pause && !Answer;}
    void Join()
    {
        if(!CanJoin())return;
        Seen=Joined=true;
        if(!Extended){Grace=9.f;Extended=true;}
    }
    void Leave()
    {
        if(!Joined)return;
        Joined=false;Grace=0;
        if(!Answer)Interrupted=true;
    }
    int Line()const{return Phase==Opening?0:Phase==Reply?1:Phase==Ending?2+Answer:-1;}
    bool Listen(float Dt,float Duration)
    {
        const int N=Line();
        if(Seen || N<0 || N>1 || Age>Duration || Duration<=0.f)return false;
        Heard[N]+=(Age<Dt?Age:Dt)/Duration;
        // No clue for walking past the final words, missing a speaker, or
        // sitting through a silent pause. The journal never advances Age.
        if(Heard[0]<.55f || Heard[1]<.65f)return false;
        Seen=true;return true;
    }
    void Tick(float Dt,bool Arrived,float Duration)
    {
        Age+=Dt;
        if(Grace>0)Grace-=Dt;
        if((Phase==Approach && Arrived && Age>=.46f) ||
           (Phase==Opening && Age>=Duration+.40f) ||
           (Phase==Reply && Age>=Duration+.12f) ||
           (Phase==Pause && Age>=(Answer?.38f:2.2f) && (Answer || Grace<=0)) ||
           (Phase==Ending && Age>=Duration+.93f) ||
           (Phase==Departure && Arrived && Age>=1.25f))
        {
            Phase++;Age=0;
            if(Phase==Departure)Joined=false;
        }
    }
};
