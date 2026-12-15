// Practice is separate from origin, reputation, money and the moral outcome.
// Only a committed action grants XP. Menus, repeated visits and waiting do not.
struct FExperience
{
    enum ESkill { Craft, Trade, Insight, Fellowship, SkillCount };
    static constexpr int Step=4, Top=3, Limit=10000000;
    int XP[SkillCount]={};
    bool Valid()const
    {
        for(int Value:XP)if(Value<0 || Value>Limit)return false;
        return true;
    }
    bool Same(const FExperience& Other)const
    {
        for(int I=0;I<SkillCount;++I)if(XP[I]!=Other.XP[I])return false;
        return true;
    }
    int Rank(int Skill)const{return XP[Skill]>=Top*Step?Top:XP[Skill]/Step;}
    void Gain(ESkill Skill,int Amount=1)
    {
        if(Skill==SkillCount)return;
        XP[Skill]=XP[Skill]>Limit-Amount?Limit:XP[Skill]+Amount;
    }
    static const TCHAR* Name(int Skill)
    {
        const TCHAR* Labels[]={TEXT("Craft"),TEXT("Trade"),TEXT("Insight"),TEXT("Fellowship")};
        return Labels[Skill];
    }
    static ESkill Job(int J){return J==Letters?Insight:J==Scales?Trade:Craft;}
    int WorkMinutes(int J)const{return 60-(J==Scales?0:5*Rank(Job(J)));}
    int Wage(int J)const{return J==Haul?3:2+(J==Scales?Rank(Trade):0);}
    int TripMinutes()const{return 30-5*Rank(Fellowship);}

    // Stable story option IDs. An individual's actual reply determines the skill.
    // C = practical work, T = dealing, I = examining evidence, F = working with people.
    static ESkill Dialogue(int Scene,int Choice)
    {
        constexpr ESkill C=Craft,T=Trade,I=Insight,F=Fellowship;
        constexpr ESkill Replies[][3]={
            {C,I,T},{F,C,C},{I,F,I},{F,I,F}, // Sychar to Machaerus
            {F,F,I},{I,I,C},{I,F,I},{I,F,F},
            {F,I,T},{I,T,T},{C,F,I},{F,C,F},
            {I,F,I},{I,T,F},{F,I,C},{I,F,I},
            {F,F,I},{F,I,F},{I,T,I},{F,I,C}, // Pentecost
            {T,F,F},{C,I,T},{I,C,T},{F,C,F}, // Jerusalem household
            {T,F,T},{T,T,I},{F,F,I},{F,I,T}, // customs
            {I,T,F},{I,F,T},{F,I,I},{F,T,I}, // Sebaste
            {I,C,T},{I,I,T},{T,I,F},{I,C,F}, // Tiberias
            {C,T,T},{F,C,T},{I,F,F},{T,F,C}, // Magdala
            {I,F,T},{F,I,F},{I,I,F},{I,F,F}, // Jerusalem student
            {C,F,I},{I,F,T},{F,F,T},{C,F,I}, // Sychar
            {C,F,T},{T,I,T},{F,I,T},{C,F,T}, // eight people at the Jordan
            {I,T,I},{I,F,T},{I,I,F},{F,C,T}
        };
        static_assert(sizeof(Replies)/sizeof(*Replies)==sizeof(Book)/sizeof(*Book)+sizeof(Travelers)/sizeof(*Travelers));
        return Replies[Scene][Choice-1];
    }
    static ESkill Western(int Stop,int Choice,bool Earlier)
    {
        constexpr ESkill C=Craft,T=Trade,I=Insight,F=Fellowship;
        constexpr ESkill Jobs[][3]={
            {I,T,F},{C,T,T},{C,T,F}, // Magdala
            {I,F,C},{I,T,F},{C,I,F}, // Tiberias
            {C,T,F},{I,F,T},{I,C,T}, // Cana
            {C,F,T},{C,F,T},{I,T,I},{F,F,T} // countryside
        };
        if(Stop==7 && Earlier)return Choice==3?T:C; // setting tables, drawing water
        if(Stop==8 && Earlier && Choice==1)return F; // invitation
        return Jobs[Stop][Choice-1];
    }
    static ESkill FisherChoice(int Scene,int Choice)
    {
        constexpr ESkill C=Craft,T=Trade,I=Insight,F=Fellowship,X=SkillCount;
        // Asking for Simon's roof (8.3) and withdrawing (9.3) can loop.
        // Only the final placement pays. Passive transitions never award XP.
        constexpr ESkill Replies[][4]={
            {C,C},{T,T,T},{T,T,F},{T,F,T},{T,T,F},{F,I},{T},
            {C,F},{C,C,X},{F,T,X},{F,C},{F,T,F},{I,I,F},
            {C},{C},{T,I,F},{C,C,C},{F,X},{T,T,I,F},{X,I,X},{C,F},
            {X},{I,T,F},{F,X,F},{F},{C,F,F,F},{X},{F,I,C,I},{X}
        };
        return Replies[Scene][Choice-1];
    }
};
