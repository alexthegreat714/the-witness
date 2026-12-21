// Keep map discoveries separate from mission progress. A walk can uncover
// the road to a stranger without recording the stranger's story.
struct FAtlasMemory
{
    static constexpr int RegionCount=16,Columns=12,Rows=8,MarkerCount=192;
    // Two rows per word. Stay below the sign bit of the save's decimal ints.
    static constexpr int WordBits=2*Columns, WordMask=(1<<WordBits)-1;
    static_assert(Rows%2==0 && MarkerCount%WordBits==0);
    int Regions=0;
    int Marks[MarkerCount/WordBits]={};
    int Terrain[RegionCount][Rows/2]={};
    // Hauling a net is the one job without a fixed place on shore.
    static constexpr int HaulId=99;
    int HaulX=0,HaulY=0;

    static bool MarkBit(int& Word,int Bit)
    {
        if(Word&(1<<Bit))return false;
        Word|=1<<Bit;
        return true;
    }
    bool Visit(int Region)
    {
        return Region>=0 && Region<RegionCount && MarkBit(Regions,Region);
    }
    bool Visited(int Region)const
    {
        return Region>=0 && Region<RegionCount && (Regions&(1<<Region));
    }
    bool Discover(int Id)
    {
        return Id>=0 && Id<MarkerCount && MarkBit(Marks[Id/WordBits],Id%WordBits);
    }
    bool Known(int Id)const
    {
        return Id>=0 && Id<MarkerCount && (Marks[Id/WordBits]&(1<<(Id%WordBits)));
    }
    static bool InFishingWater(int X,int Y)
    {
        // BanksActions::AvailableJob and FLake::Advance, rounded to whole cm.
        return X>=2700 && X<=11200 && Y>=-5250 && Y<=5250;
    }
    bool RecordHaul(int X,int Y)
    {
        if(HaulX || !InFishingWater(X,Y))return false;
        Discover(HaulId);
        HaulX=X;HaulY=Y;
        return true;
    }
    bool Reveal(int Region,int Col,int Row)
    {
        if(Region<0 || Region>=RegionCount || Col<0 || Col>=Columns || Row<0 || Row>=Rows)return false;
        Visit(Region);
        return MarkBit(Terrain[Region][Row/2],Col+Columns*(Row%2));
    }
    bool Seen(int Region,int Col,int Row)const
    {
        return Visited(Region) && Col>=0 && Col<Columns && Row>=0 && Row<Rows &&
               (Terrain[Region][Row/2]&(1<<(Col+Columns*(Row%2))));
    }
    bool Started()const
    {
        if(Regions)return true;
        for(int Word:Marks)if(Word)return true;
        return false;
    }
    bool Valid()const
    {
        if(Regions<0 || Regions>=(1<<RegionCount))return false;
        if((HaulX || HaulY) && (!Known(HaulId) || !InFishingWater(HaulX,HaulY)))return false;
        for(int Word:Marks)if(Word<0 || Word>WordMask)return false;
        for(int I=0;I<RegionCount;++I)for(int Word:Terrain[I])
            if(Word<0 || Word>WordMask || (Word && !Visited(I)))return false;
        return true;
    }
    bool Same(const FAtlasMemory& Other)const
    {
        if(Regions!=Other.Regions || HaulX!=Other.HaulX || HaulY!=Other.HaulY)return false;
        for(int I=0;I<MarkerCount/WordBits;++I)if(Marks[I]!=Other.Marks[I])return false;
        for(int R=0;R<RegionCount;++R)for(int I=0;I<Rows/2;++I)
            if(Terrain[R][I]!=Other.Terrain[R][I])return false;
        return true;
    }
    // The first word selects which terrain rows follow. A legacy save has
    // no atlas section at all, and no empty records for unvisited regions.
    template<class F> void Values(F Field)
    {
        Field(Regions);
        for(int& Word:Marks)Field(Word);
        for(int I=0;I<RegionCount;++I)
            if(Visited(I))for(int& Word:Terrain[I])Field(Word);
        if(Known(HaulId)){Field(HaulX);Field(HaulY);}
    }
};
