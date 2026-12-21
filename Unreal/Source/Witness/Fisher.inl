// Persistent rules for the Capernaum origin. The clocks of individual attempts
// are transient. Leaving during a squall always restores the start of the wave.
struct FFisher
{
    enum EWatch { Family, Nets, Oars, Lamp, Launch, Row, CastNet, Haul, Gale, Rescue, Secret, Patrol, Land, Carry };
    int Mode=0, Watch=Family, Catch=0, Pull=0, Side=0, Spotted=0, Scene=0;
    int Hanan=0, Miriam=0, Eleazar=0, Seen=0, Captured=0, Lost=0, Price=0;
    int Record[29]={};
    FKin Kin;
    template<typename V> void Values(V Visit)
    {
        Visit(Mode); Visit(Watch); Visit(Catch); Visit(Pull); Visit(Side); Visit(Spotted); Visit(Scene);
        Visit(Hanan); Visit(Miriam); Visit(Eleazar); Visit(Seen); Visit(Captured); Visit(Lost); Visit(Price);
        for(int& A:Record)Visit(A);
        Kin.Values(Visit);
    }
    bool Active()const{return Mode>=1 && Mode<=3;}
    bool InCity()const{return Mode==2 && Scene>=17 && Scene<=20;}
    bool Offshore()const{return Mode==1 && Watch>=Row && Watch<=Land;}
    bool Valid()const
    {
        if(Mode<0 || Mode>4 || Watch<Family || Watch>Carry || Scene<0 || Scene>28 ||
           Catch<0 || Catch>2 || Pull<0 || Pull>3 || Side<0 || Side>2 ||
           Spotted<0 || Spotted>1 || Captured<0 || Captured>1 || Lost<0 || Lost>1 ||
           Price<0 || Price>1 || Seen<0 || Seen>10 || !Kin.Valid())return false;
        for(int I=0;I<29;I++)if(Record[I]<0 || Record[I]>Tally[I].Count)return false;
        return !(Mode==2 && Scene>26) && !(Mode==3 && Scene<27) && !(Mode==4 && Scene!=28);
    }
    void Begin(FStory& S)
    {
        *this=FFisher{};Mode=1;
        S.Day=1; S.Minute=1045; S.Debt=12;
    }
    const TCHAR* Chapter()const
    {
        return Mode==1?TEXT("I     /     NIGHT CATCH"):Scene<7?TEXT("II     /     THE BOOTH"):
            Scene<13?TEXT("III     /     HIDE HIM"):Scene<21?TEXT("IV     /     FISH BASKETS"):
            Scene<26?TEXT("V     /     SEIZURE"):Scene==26?TEXT("THE FAMILY BOAT"):
            !Record[27]?TEXT("GET THE BOAT BACK"):TEXT("THE ROAD SOUTH");
    }
    void NextWatch(FStory& S,int Step)
    {
        // A missed cast, partial pull or capsize restores a challenge without an award.
        if(Watch==Haul && (Step==CastNet || Step==Gale) && Pull==4)
            S.Practice.Gain(FExperience::Craft);
        if(Watch==Gale && Step==Rescue){S.Practice.Gain(FExperience::Craft);S.Train();}
        if(Watch==Rescue && Step==Secret)S.Practice.Gain(FExperience::Fellowship);
        if(Watch==Patrol && Step==Land && !Spotted)S.Practice.Gain(FExperience::Insight);
        Watch=Step;Pull=0;
        if(Step==Row && S.Minute<1110)S.AdvanceTo(1110);
        if(Step==Gale && S.Minute<1285)S.AdvanceTo(1285);
        if(Step==Patrol && S.Minute<1390)S.AdvanceTo(1390);
        if(Step==Carry && S.Minute!=245)S.AdvanceTo(245);
    }
    void FinishNight(FStory& S)
    {
        Mode=2;Scene=0;S.AdvanceTo(372);S.Aid=1;
        Seen=Spotted;
    }
    const TCHAR* Company()const
    {
        return Record[27]==1?TEXT("Eleazar walks beside me. He keeps asking if Elijah will come with an army."):
            Record[27]==2?TEXT("Father has his best tunic on. He says there is something he needs to put right."):
            Record[27]==4?TEXT("I walk alone. There were no bodies to bring home. No one has thanked me."):
            TEXT("I left before the house woke. There was only one set of sandals by the door.");
    }
    int Count()const{return Scene==27 && !Kin.Friend()?3:Tally[Scene].Count;}
    bool Choose(FStory& S,int N)
    {
        if((Mode!=2 && Mode!=3) || N<1 || N>Count())return false;
        if(((Scene==9 && N==2)||(Scene==18 && N==1)) && S.Coins<1)return false;
        Record[Scene]=N;
        S.Practice.Gain(FExperience::FisherChoice(Scene,N));
        int Next=Scene+1;
        switch(Scene)
        {
        case 0: if(N==1)S.Reputation(2,1);else S.Reputation(2,-1);break;
        case 1:break; // Price is read by the salter.
        case 2: if(N==1){S.Coins++;S.Honor++;}else if(N==3){S.Honor+=2;Miriam++;}else S.Honor--;break;
        case 3:
            if(N==1)S.Coins+=Record[1]==1?2:Record[1]==2?3:1;
            if(N==2){S.Coins++;S.Reputation(6,2);}
            if(N==3)S.Reputation(6,-1);
            break;
        case 4: if(N==1){S.Coins+=Record[0]==2?3:1;S.Reputation(4,1);}
            else if(N==2)S.Bread++;
            break;
        case 5:
            Kin.Clerk=N==1?1:0;S.DebtChoice=N;S.Reputation(6,N==1?1:-1);
            if(S.Coins)S.Coins--;else S.Debt++;
            S.Debt+=2;break;
        case 6:
        {
            int Cost=S.Bread?1:2;
            if(S.Coins<Cost){S.Debt+=Cost-S.Coins;S.Coins=0;}else S.Coins-=Cost;
            S.Bread=1;Miriam++;break;
        }
        case 7: if(N==2){Miriam++;Seen++;} break;
        case 8: if(N!=3)Next=10;break;
        case 9: if(N==2)S.Coins--; if(N==3)Next=8;break;
        case 10: if(N==1)Eleazar++;else Seen++;break;
        case 11:
            if(N==1)Kin.Tamar--;
            if(N==2){if(S.Coins)S.Coins--;else Seen++;}
            if(N==3){S.Honor--;S.Wanted++;}
            break;
        case 12:
        {
            if(N==3){S.Honor-=3;S.Reputation(2,-2);}
            const int Risk=Seen+(Record[8]==2?2:Record[8]==1?1:0)+(N==2?1:0)
                            -(Record[11]==3?2:1);
            Captured=N!=3 && Risk>=2;
            if(Captured){S.Aid=3;Hanan--;Eleazar-=2;S.Reputation(0,-2);}
            else{S.Aid=1;Eleazar++;S.Reputation(0,1);}
            S.Advance(1440-S.Minute+290);break;
        }
        case 13:S.Advance(48);break;
        case 14:S.Train();S.Advance(55);break;
        case 15: S.Reputation(0,N==2?2:N==3?1:-1);if(N==1)Hanan++;if(N==3)Eleazar++;break;
        case 16:S.Advance(95);break;
        case 17:if(N==1){S.Honor++;S.Wanted++;}break;
        case 18:
            if(N==1)S.Coins--;
            if(N==3)S.Advance(70);
            if(N==4)S.Wanted++;
            if(Record[16]!=2 && N==2)S.Wanted+=2;
            break;
        case 19:if(N!=2)S.Wanted+=2;break;
        case 20:
            Lost=Record[19]!=2 || N==2 || (Record[16]!=2 && Record[18]==2 && S.Wanted>=3);
            S.Reputation(0,Lost?-2:2);Eleazar+=Lost?-1:1;
            if(Lost)S.Wanted+=2;
            S.Advance(145);break;
        case 21:break;
        case 22:
            if(N==2)Hanan++;
            if(N==3){S.Wanted+=2;Hanan--;Eleazar++;S.Traits.Exert(9,5);}
            break;
        case 23:
            Price=N!=1;Eleazar+=N==1?-1:1;Hanan+=N==1?1:-1;
            if(N==3)S.Wanted++;
            break;
        case 24:S.AdvanceTo(1120);break;
        case 25:
            S.Eat(0);
            if(N==1)Hanan+=2;
            if(N==2)Miriam+=2;
            if(N==3)Eleazar+=2;
            if(N==4)Kin.Tamar+=2;
            S.Advance(1440-S.Minute+405);break;
        case 26: Mode=3;S.Stage=Caravan;S.News|=1;break;
        case 27:
            S.Stage=Gate;S.Allegiance=N==4?3:N;
            if(N==1){Kin.Boat=1;S.Debt=0;S.Reputation(0,3);S.Wanted+=4;Eleazar+=4;Hanan-=4;Price=1;}
            if(N==2){Kin.Boat=1;S.Debt=0;S.Reputation(6,2);S.Reputation(3,3);Eleazar-=5;Hanan++;}
            if(N==3){S.Reputation(2,2);Eleazar--;if(!Kin.Boat)S.Debt+=2;}
            if(N==4){S.Honor++;S.Reputation(3,-1);S.Reputation(0,-1);}
            S.News|=2;break;
        case 28:
            Mode=4;S.Bank=S.Departed=1;S.Stage=Jordan;S.Journey(3*1440-S.Minute+460);
            if(Record[27]==1 && S.Wanted<2)S.Wanted=2;
            return true;
        default:return false;
        }
        S.Advance(6);Scene=Next;
        return true;
    }
};
