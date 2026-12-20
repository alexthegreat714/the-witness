// Preserve the first 89 story fields, 16 regional fields and family extension.
// XP follows the complete family block so saves from all three releases still load.
constexpr int ExperienceV1=0x585001;
constexpr int StreetV1=0x535401;
template<class F> void WriteCampaign(FStory& S,FValley& Region,FFisher& Family,F Write)
{
    S.Values(Write);
    Region.Values(Write);
    Family.Values(Write);
    Write(ExperienceV1);
    for(int Value:S.Practice.XP)Write(Value);
    if(S.Street.Started())
    {
        Write(StreetV1);
        S.Street.Values([&](int& V){Write(V);});
    }
}
template<class F> bool ReadCampaign(FStory& S,FValley& Region,FFisher& Family,int Count,F Field)
{
    FStory Save;
    FValley West;
    FFisher HomeLife;
    int I=0;
    auto Read=[&](int& Value){if(I<Count)Value=Field(I); ++I;};
    Save.Values(Read);
    if(I<Count)West.Values(Read);
    if(I<Count)HomeLife.Values(Read);
    if(I<Count)
    {
        if(Field(I++)!=ExperienceV1)return false;
        for(int& Value:Save.Practice.XP)Read(Value);
    }
    if(I<Count)
    {
        if(Field(I++)!=StreetV1)return false;
        Save.Street.Values(Read);
    }
    // No reliable action history exists for pre-XP repeatable work. Its
    // rewards and all prior decisions survive, and practice starts at zero.
    if(I!=Count || !Save.Valid() || !West.Valid() || !HomeLife.Valid() ||
       (HomeLife.Mode && Save.Route) || (West.Area && (HomeLife.Mode==1 || HomeLife.Mode==2)))return false;
    S=Save;Region=West;Family=HomeLife;
    return true;
}
