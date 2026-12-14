namespace West
{
    constexpr double South=290000.;
    static const TCHAR* const Names[]={TEXT("Campaign"),TEXT("Magdala"),TEXT("Tiberias"),TEXT("Cana"),TEXT("Coast road"),TEXT("Cana spring"),TEXT("Ridge road"),TEXT("Orchard road")};
    struct FSite {double X,Y,Z,Angle;};
    static const FSite Landings[]={
        {0,0,0,0},{-2960,0,0,0},{0,16350,0,90},{-16610,0,680,180},{0,8660,0,90},{-8810,0,295,180},
        {-8820,19000,295,180},{-19500,8680,680,90}
    };
    static const FSite Centers[]={
        {0,0,0,0},{0,0,0,0},{0,19000,0,0},{-19500,0,680,0},
        {0,9500,0,0},{-9750,0,340,0},{-9750,19000,340,0},{-19500,9500,680,0}
    };
    // First thirteen residents are also stops with conversations.
    static const FSite Actors[]={
        {-1160,-243,0,90},{1115,245,0,-90},{-242,1770,0,0},
        {265,17810,0,180},{-980,19260,0,-90},{1020,19262,0,-90},
        {-18080,236,680,-90},{-18440,-235,680,90},{-20610,242,680,-90},
        {235,9240,5,180},{-10010,210,361,-90},{-10010,18790,368,90},{-19245,9240,692,180},
        {-246,-1160,0,10},{254,-1670,0,159},{680,-252,0,115},{-2070,301,0,-85},{235,2475,0,177},{1850,-311,0,128},
        {265,17280,0,74},{-310,16840,0,-109},{-790,18640,0,-57},{-1760,19290,0,-52},{-275,20470,0,11},{1520,19310,0,-115},
        {-18580,-665,680,25},{-18140,-780,680,132},{-18880,672,680,20},{-20330,-460,680,-90},{-21330,525,680,35},{-19742,1645,680,0}
    };
    constexpr int Faces[]={2,0,4,5,2,2,4,5,2,1,2,4,3,1,2,4,0,1,3,0,4,1,2,5,4,0,2,3,1,0,4};
    static_assert(UE_ARRAY_COUNT(Faces)==UE_ARRAY_COUNT(Actors));
    static FVector Feet(int I){const auto& P=Actors[I];return FVector(P.X,South+P.Y,P.Z);}
    static int Nearest(const FVector& L)
    {
        int K=0;double Min=4540.;
        for(int I=1;I<8;I++)
        {
            const double D=FVector::Dist2D(L,FVector(Centers[I].X,South+Centers[I].Y,0));
            if(D<Min){Min=D;K=I;}
        }
        return K;
    }
}
