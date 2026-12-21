// Solar minutes only. The journal, previews and real-world time between
// sessions cannot start a new day of practice or use up a meal.
struct FTraits
{
    static constexpr int Base=55, Limit=100, Floor=15, Gain=5;
    static constexpr int DayLength=MinutesPerDay, Grace=3*DayLength, LossStep=DayLength/2;
    static constexpr int MealInterval=240, Nourishment=480;
    int Health=45,Strength=45,Intelligence=Base;
    int MaxHealth=Base,MaxStrength=Base;
    int Lessons=0,StudyStep=0,InCourt=0;
    int FedMinutes=0,HealthAge=DayLength,WorkAge=DayLength,StudyDelay=0;

    static int Left(int Minutes){return Minutes>0?Minutes:0;}
    int HealthWait()const{return Left(DayLength-HealthAge);}
    int WorkWait()const{return Left(DayLength-WorkAge);}
    int StudyWait()const{return StudyDelay;}
    int MealWait()const{return Left(FedMinutes-(Nourishment-MealInterval));}
    bool Fed()const{return FedMinutes>0;}
    bool Ready()const{return Health>=25 && Strength>=25;}
    static int Level(int Capacity){return 1+(Capacity-Base)/(3*Gain);}
    int HealthLevel()const{return Level(MaxHealth);}
    int StrengthLevel()const{return Level(MaxStrength);}
    int IntelligenceLevel()const{return Level(Intelligence);}
    bool Learned()const{return IntelligenceLevel()>=2;}

    template<class F> void Values(F Field)
    {
        Field(Health);Field(Strength);Field(Intelligence);Field(MaxHealth);Field(MaxStrength);
        Field(Lessons);Field(StudyStep);Field(InCourt);
        Field(FedMinutes);Field(HealthAge);Field(WorkAge);Field(StudyDelay);
    }
    bool Same(const FTraits& B)const
    {
        return Health==B.Health && Strength==B.Strength && Intelligence==B.Intelligence &&
               MaxHealth==B.MaxHealth && MaxStrength==B.MaxStrength && Lessons==B.Lessons &&
               StudyStep==B.StudyStep && InCourt==B.InCourt && FedMinutes==B.FedMinutes &&
               HealthAge==B.HealthAge && WorkAge==B.WorkAge && StudyDelay==B.StudyDelay;
    }
    bool Valid()const
    {
        return MaxHealth>=Base && MaxHealth<=Limit && Health>=Floor && Health<=MaxHealth &&
               MaxStrength>=Base && MaxStrength<=Limit && Strength>=Floor && Strength<=MaxStrength &&
               Intelligence>=Base && Intelligence<=Limit && (Intelligence-Base)%Gain==0 &&
               Lessons>=0 && Lessons<=3 && StudyStep>=0 && StudyStep<=2 && InCourt>=0 && InCourt<=1 &&
               FedMinutes>=0 && FedMinutes<=Nourishment && StudyDelay>=0 && StudyDelay<=DayLength &&
               HealthAge>=0 && HealthAge<Grace+LossStep && WorkAge>=0 && WorkAge<Grace+LossStep;
    }

    static int Raise(int Value,int Amount,int Ceiling)
    {
        return Amount>=Ceiling-Value?Ceiling:Value+Amount;
    }
    void Exert(int HealthCost,int StrengthCost)
    {
        // A free supper can always restore enough for the next job.
        if(HealthCost>0)Health=Floor+Left((Health-Floor)-HealthCost);
        if(StrengthCost>0)Strength=Floor+Left((Strength-Floor)-StrengthCost);
    }
    void Restore(int Life,int Muscle)
    {
        Health=Raise(Health,Life,MaxHealth);
        Strength=Raise(Strength,Muscle,MaxStrength);
    }
    void BuildHealth()
    {
        if(HealthWait())return;
        MaxHealth=Raise(MaxHealth,Gain,Limit);
        HealthAge=0;
    }
    bool Train()
    {
        if(!Ready() || WorkWait())return false;
        if(Fed())BuildHealth();
        Exert(Fed()?0:2,6);
        MaxStrength=Raise(MaxStrength,Gain,Limit);
        WorkAge=0;
        return true;
    }
    bool Study(int Lesson)
    {
        // A second lesson on the same visit can finish its story, but a
        // repeat exercise only becomes available after another full day.
        if(Lesson!=Lessons || (Lesson==3 && StudyWait()))return false;
        if(Lessons<3)++Lessons;
        StudyStep=0;
        if(!StudyWait())
        {
            Intelligence=Raise(Intelligence,Gain,Limit);
            StudyDelay=DayLength;
        }
        return true;
    }
    static void AgeCapacity(int& Age,int& Capacity,int& Current,int Minutes)
    {
        Age+=Minutes;
        if(Age>=Grace+LossStep)
        {
            const int Missed=(Age-Grace)/LossStep;
            Age-=Missed*LossStep;
            Capacity=Base+Left(Capacity-Base-Missed);
            if(Current>Capacity)Current=Capacity;
        }
        if(Capacity==Base && Age>=DayLength)Age=DayLength;
    }
    void Travel(int Minutes){FedMinutes=Left(FedMinutes-Minutes);}
    void Elapse(int From,int Minutes,bool Sleeping)
    {
        const bool Ate=Fed();
        if(!Sleeping && Minutes>FedMinutes)
        {
            // Use fixed points on the existing solar clock. One journey of
            // 180 walking minutes and 180 one-minute ticks cost the same.
            const int Start=From+FedMinutes,End=From+Minutes;
            Exert(End/360-Start/360,End/180-Start/180);
        }
        Travel(Minutes);
        StudyDelay=Left(StudyDelay-Minutes);
        AgeCapacity(HealthAge,MaxHealth,Health,Minutes);
        AgeCapacity(WorkAge,MaxStrength,Strength,Minutes);
        if(Sleeping)
        {
            const int Hours=Minutes<480?Minutes/60:8;
            if(Ate && Hours>=6)BuildHealth();
            Restore(Hours,2*Hours);
        }
    }
};
