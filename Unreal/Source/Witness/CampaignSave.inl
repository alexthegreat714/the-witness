// Preserve the first 89 story fields, 16 regional fields and family extension.
// XP follows the complete family block so saves from all three releases still load.
constexpr int ExperienceV1=0x585001;
constexpr int StreetV1=0x535401;
constexpr int BedV1=0x424401;
constexpr int BedV2=0x424402;
constexpr int AtlasV1=0x415401;
constexpr int TraitsV1=0x545201;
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
    // A first visit can precede the first street encounter. Leave both
    // extensions optional so an untouched campaign keeps its original form.
    if(S.BedSite || S.Sleeps || S.Snuffed || S.Shutters || S.HomeLead)
    {
        Write(BedV2);
        Write(S.BedSite);
        Write(S.Sleeps);
        Write(S.Snuffed);
        Write(S.Shutters);
        Write(S.HomeLead);
    }
    if(S.Atlas.Started())
    {
        Write(AtlasV1);
        S.Atlas.Values([&](int& V){Write(V);});
    }
    if(!S.Traits.Same(FTraits{}))
    {
        Write(TraitsV1);
        S.Traits.Values([&](int& V){Write(V);});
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
    if(I<Count && Field(I)==StreetV1)
    {
        ++I;
        Save.Street.Values(Read);
    }
    if(I<Count && (Field(I)==BedV1 || Field(I)==BedV2))
    {
        const int Version=Field(I++);
        Read(Save.BedSite);
        Read(Save.Sleeps);
        if(Version==BedV2)
        {
            Read(Save.Snuffed);
            Read(Save.Shutters);
            Read(Save.HomeLead);
        }
    }
    if(I<Count && Field(I)==AtlasV1)
    {
        ++I;
        Save.Atlas.Values(Read);
        if(!Save.Atlas.Started())return false;
    }
    if(I<Count)
    {
        if(Field(I++)!=TraitsV1)return false;
        Save.Traits.Values(Read);
    }
    // No reliable action history exists for pre-XP repeatable work. Its
    // rewards and all prior decisions survive, and practice starts at zero.
    if(I!=Count || !Save.Valid() || !West.Valid() || !HomeLife.Valid() ||
       (HomeLife.Mode && Save.Route) || (West.Area && (HomeLife.Mode==1 || HomeLife.Mode==2)))return false;
    S=Save;Region=West;Family=HomeLife;
    return true;
}
