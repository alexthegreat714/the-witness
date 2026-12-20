// Street encounters have stable IDs. A witnessed exchange can be heard again
// after a quiet interval. A decision retires that exchange for this journey.
constexpr int StreetCount=15;
struct FStreetMemory
{
    enum EResult { Unknown, Heard, Left, Helped, Asked };
    int Result[StreetCount]={},Wait[StreetCount]={}; // seconds, rounded up on save
    template<class F> void Values(F V){for(int& N:Result)V(N);for(int& N:Wait)V(N);}
    bool Done(int Id)const{return Result[Id]==Helped || Result[Id]==Asked;}
    bool Started()const
    {
        for(int Id=0;Id<StreetCount;++Id)if(Result[Id] || Wait[Id])return true;
        return false;
    }
    bool Valid()const
    {
        for(int I=0;I<StreetCount;++I)
            if(Result[I]<Unknown || Result[I]>Asked || Wait[I]<0 || Wait[I]>600 || (Done(I)&&Wait[I]))return false;
        return true;
    }
    void Second()
    {
        for(int& N:Wait)if(N>0)--N;
    }
    void Pass(int Id,bool Seen,bool BrokeOff)
    {
        if(Done(Id))return;
        if(BrokeOff)Result[Id]=Left;
        else if(Seen && Result[Id]==Unknown)Result[Id]=Heard;
        Wait[Id]=(BrokeOff?260:Seen?148:63)+Id*5;
    }
    bool Same(const FStreetMemory& Other)const
    {
        for(int I=0;I<StreetCount;++I)
            if(Result[I]!=Other.Result[I] || Wait[I]!=Other.Wait[I])return false;
        return true;
    }
};
