// The trunk, neck, upper legs and dock share the barrel's coordinate frame.
// The carpi and hocks are supplied by the same solver as the lower legs.
TWeakObjectPtr<UProceduralMeshComponent> DonkeyCoat;
double DonkeyCoatAt=0.;
void PoseDonkeyCoat(const FVector* Bends,const FQuat& NeckBend,double Seconds,double Angle,double Lean)
{
    auto* Skin=DonkeyCoat.Get();
    FWeave Pelt;
    Pelt.Posed=Skin->GetNumSections()>0;
    const FLinearColor Dun(.205f,.161f,.121f),Bay(.15f,.111f,.082f),Seal(.043f,.03f,.023f);
    constexpr double Tau=FWeave::Tau;
    // Each station spans the complete back-to-breast contour. Its upper
    // and lower ends follow separate curves as the neck leaves the chest.
    // The coat remains continuous through turns and dips of the head.
    struct FBack {double TopX,TopZ,LowX,LowZ,Half,Weight;};
    constexpr FBack Spine[]={
        {-65.,92.2,-65.,91.8,.22,0}, {-63.,102,-63.,82,10,0},
        {-59.,108.4,-59.,74,15.1,0}, {-54.,111.6,-54.,70,18.3,0},
        {-48.,113.5,-48.,67.5,20,0}, {-42.,113.8,-42.,67,20.6,0},
        {-36.,112.7,-36.,66,19.5,0}, {-29.,111.3,-29.,65,19.4,0},
        {-20.,111.2,-20.,63,21,0}, {-10.,112.3,-10.,61,23,0},
        {0.,113.,0.,61,23.8,0}, {12.,114.,12.,61.8,23.5,0},
        {21.,114.5,22.,63,22.4,0}, {28.,115.2,34.,64.8,21.3,0},
        {32.,116.8,44.,67,20.3,.02}, {36.,119,52.,71.4,19.3,.12},
        {40.,122.2,58.,78.6,17.8,.27}, {44.,125.4,62.5,87.8,16.2,.47},
        {48.,129.,65.,96.5,14.7,.66}, {52.,132.6,67.,104.,13.3,.82},
        {56.,136.1,69.5,111.3,12,.93}, {60.,139.,72.6,118.1,11.,1},
        {64.,141.,76.,124.4,10.,1}, {68.,142.,79.,129.3,9.,1},
        {72.,140.2,81.,134.,6.,1}, {76.,136.7,78.,135.,1.,1}};
    constexpr int BackLast=UE_ARRAY_COUNT(Spine)-1;
    auto AtNeck=[&](FVector P,double Amount){
        const FVector Joint(38,0,103);
        return FMath::Lerp(P,Joint+NeckBend.RotateVector(P-Joint),Amount);
    };
    auto Back=[](const FBack& S,double A){
        const double H=.5+.5*FMath::Sin(A);
        return FVector(FMath::Lerp(S.LowX,S.TopX,H),S.Half*FMath::Cos(A),FMath::Lerp(S.LowZ,S.TopZ,H));
    };
    Pelt.Sheet(56,BackLast,[&](double U,double V){
        const auto& S=Spine[FMath::RoundToInt(V*BackLast)];
        return AtNeck(Back(S,Tau*U),S.Weight);
    },[&](double U,double V){
        const auto& S=Spine[FMath::RoundToInt(V*BackLast)];
        const double A=U*Tau;
        const FVector Point=Back(S,A);
        const double Pale=FMath::SmoothStep(.38,.97,-FMath::Sin(A))*FMath::SmoothStep(-53.,-21.,Point.X);
        const double Stripe=FMath::Exp(-FMath::Square(Point.Y/3.4))*FMath::SmoothStep(.3,.94,FMath::Sin(A));
        const double Dock=FMath::SmoothStep(41.,63.,-Point.X)*FMath::Exp(-FMath::Square(Point.Y/7.));
        const double Cross=FMath::Exp(-FMath::Square((Point.X-36.+.09*FMath::Abs(Point.Y))/3.3));
        const double Hair=.024*FMath::Sin(A*17.+V*12.)+.035*FMath::Sin(A*4.+V*21.);
        return FMath::Lerp(Dun,FLinearColor(.395f,.339f,.26f),float(Pale))*
            float((.96+Hair-FMath::Max(.58*Stripe,.39*Dock))*(1.-.32*Cross*FMath::Max(0.,FMath::Sin(A))));
    },1.,1.);
    // Short upright mane. Taper the two flanks to ragged independent points.
    for(int I=0;I<81;++I)
    {
        const double P=14.+8.85*I/80.;
        const int J=FMath::FloorToInt(P);
        auto Crest=[&](int K){
            const auto& S=Spine[K];
            return AtNeck({S.TopX,0.,S.TopZ},S.Weight);
        };
        const FVector Root=FMath::Lerp(Crest(J),Crest(J+1),P-J)+FVector(0.,1.24*FMath::Sin(I*4.7),-1.65);
        const double Height=6.8+1.25*FMath::Sin(17.*I)+.6*FMath::Cos(3.75*I);
        const double Tip=1.1*FMath::Sin(2.74*I);
        Pelt.Sheet(5,2,[&](double U,double V){
            const double Radius=.98-.94*V;
            return Root+FVector(-3.4*V*V+Radius*FMath::Cos(Tau*U),Tip*V+Radius*FMath::Sin(Tau*U),Height*V);
        },[&](double,double V){
            return Seal*float(.88+.19*FMath::Cos(I*8.3)-.23*V);
        },.12,.13);
    }
    for(int I=0;I<2;++I)
    {
        const double Side=I?1.:-1.;
        const FVector Bend=Bends[I+2];
        // Round over the point of the hip, carry muscle forward to the
        // stifle, then narrow behind it toward the tendon at the hock.
        struct FRing { double X,Y,Z,Depth,Width,Flex; };
        constexpr FRing Profile[]={
             {-45, 8,112, 1,1,0}, {-46, 9,110,10,6,0},
             {-46,10,106,15.7,9.8,0}, {-46,11,100,18.8,11.3,.015},
             {-46,11.6,94,20.1,12,.045}, {-46,11.7,87,20.4,12.2,.08},
             {-45,11.7,80,19.5,12.1,.14}, {-44,11.8,74,17.8,11.4,.22},
             {-43,12,69,15.3,10.3,.31}, {-44,12,64,12.8,8.9,.43},
             {-47,12.4,59,10.7,7.8,.58}, {-51,12.8,54,8.2,6.3,.75},
             {-55,13,49,6.2,5,.91}, {-58,13,45,5.6,4.5,.99},
             {-59,13,42,5.4,4.9,1}, {-59,13,40,4.9,4.6,1},
             {-59,13,38,3.8,3.4,1}, {-59,13,37,.2,.2,1}};
        constexpr int Last=UE_ARRAY_COUNT(Profile)-1;
        const FVector Flex=Bend-FVector(-59.,Side*13.,42.);
        constexpr FRing Fore[]={
             {35.,6,111,1,1,0}, {36.,8,108,7,5,.01},
             {38.,9,104,10.,8,.02}, {40.,10,99,13.,10,.03},
             {42.,11,93,15.,10.8,.06}, {43.,11.5,87,15.8,11.3,.1},
             {43.,11.8,81.,15.4,11.1,.15}, {42.,12.,75,14.,10.1,.21},
             {41.,12.,69,12.,8.9,.31}, {41.,12.3,64,10.1,8.1,.43},
             {42.,12.4,59,8.1,6.95,.58}, {43.,12.8,54,6.8,5.8,.75},
             {44.,13,49,5.45,4.8,.91}, {45.,13,45,5.12,4.65,.99},
             {45.,13,42,5.25,4.95,1}, {45.,13,40,4.9,4.6,1},
             {45.,13,38,3.8,3.4,1}, {45.,13,37,.2,.2,1}};
        static_assert(UE_ARRAY_COUNT(Fore)==Last+1);
        for(int Leg=0;Leg<2;++Leg)
        {
            const FVector Shift=Leg?Bends[I]-FVector(45.,Side*13.,42.):Flex;
            Pelt.Sheet(32,Last,[&](double U,double V){
                const auto& Row=(Leg?Fore:Profile)[FMath::RoundToInt(V*Last)];
                const double A=-Tau*U;
                FVector Point=FVector(Row.X+Row.Depth*FMath::Cos(A),Side*Row.Y+Row.Width*FMath::Sin(A),Row.Z)+Row.Flex*Shift;
                // Keep moving muscle under the taper at either end of the pad.
                const double End=FMath::SmoothStep(34.,45.,-Point.X)+FMath::SmoothStep(24.,34.,Point.X);
                Point.Y*=.822+.178*End;
                return Point;
            },[&](double U,double V){
                const double A=U*Tau,Inside=FMath::Max(0.,Side*FMath::Sin(A));
                const double Grain=.032*FMath::Sin(A*13.+V*6.*Side)+.016*FMath::Cos(A*7.+13.*V);
                return FMath::Lerp(Dun,Bay,float(FMath::SmoothStep(.17,.76,V)))*
                    float(1.-.25*Inside*Inside-.08*FMath::Cos(A*3.-7.*V)+Grain);
            },1.,1.);
        }
    }

    // Integrate a constant-length centreline starting well inside the croup.
    // Closer to the tip, the step and occasional fly flick arrive later.
    constexpr int Steps=36;
    FVector Tail[Steps+1];
    Tail[0]={-52.,0.,106.5};
    const double W=DonkeyWeight;
    for(int J=1;J<=Steps;++J)
    {
        const double T=(J-.5)/Steps;
        const double Lag=Seconds-.31*T;
        const double Phase=Angle-(.94+.54*DonkeyTrot)*T;
        const double Pulse=FMath::Pow(.5+.5*FMath::Sin(Lag*.82+.76*FMath::Sin(Lag*.56)),8.);
        const double Swat=Pulse*FMath::Sin(6.9*Lag+.54*FMath::Sin(1.33*Lag));
        const double Weight=FMath::SmoothStep(.07,.72,T);
        const double Pitch=1.31*FMath::Exp(-FMath::Square(5.5*T))+.075+
             (.085+.13*DonkeyTrot+.059*FMath::Cos(2.*Phase-.96))*W+.1*Pulse+.035*FMath::Sin(Lag*1.59+T*5.)
             +.14*FMath::Square(Lean/1.5)*(1.-DonkeyTrot);
        const double Sway=Weight*(.52*Swat+.16*W*FMath::Sin(Phase-.67)+.047*FMath::Sin(1.36*Lag)+.13*Lean);
        Tail[J]=Tail[J-1]+(85./Steps)*FVector(-FMath::Sin(Pitch),FMath::Cos(Pitch)*FMath::Sin(Sway),
            -FMath::Cos(Pitch)*FMath::Cos(Sway));
    }
    // Continuous taper and gradual darkening into the switch. No open ends
    // or stacked cylinders at the bend above the hind legs.
    FVector Width=FVector::ZeroVector,Depth=FVector::ZeroVector;
    Pelt.Sheet(20,Steps,[&](double U,double T){
        const int J=FMath::RoundToInt(T*Steps);
        if(U==0.)
        {
            const FVector Axis=(Tail[FMath::Min(J+1,Steps)]-Tail[FMath::Max(J-1,0)]).GetSafeNormal();
            Depth=Axis.Cross(FVector::RightVector).GetSafeNormal();
            Width=Depth.Cross(Axis);
        }
        const double A=U*Tau;
        const double R=5.6-3.8*FMath::SmoothStep(0.,.1,.1-T)-2.93*FMath::SmoothStep(.05,.32,T)-.86*FMath::SmoothStep(.3,.66,T)
            +1.35*FMath::SmoothStep(.56,.8,T)-3.12*FMath::SmoothStep(.81,1.,T);
        return Tail[J]+R*(Width*FMath::Cos(A)+Depth*FMath::Sin(A));
    },[&](double U,double T){
        const float Shade=float(.94-.26*FMath::SmoothStep(.0,.32,.32-T)
             +.13*FMath::Sin(7.*U*Tau+T*4.)+.06*FMath::Cos(3.*U*Tau));
        return FMath::Lerp(Bay,Seal,float(FMath::SmoothStep(.12,.73,T)))*Shade;
    },1.,1.);

    // Uneven locks grow out of the same curve. Each narrows to its own tip.
    for(int I=0;I<43;++I)
    {
        const double A=2.39996323*I;
        const double Start=.54+.058*FMath::Sin(3.7*I);
        const double End=.936+.063*FMath::Cos(.83*I);
        const double Fan=3.4+1.3*FMath::Cos(I*1.64);
        FVector Strand=FVector::ZeroVector;
        Pelt.Sheet(5,8,[&](double U,double V){
            if(U==0.)
            {
                const double T=FMath::Lerp(Start,End,V)*Steps;
                const int K=FMath::FloorToInt(T);
                const double Curl=A+.51*V+.22*V*FMath::Sin(Seconds*3.+A);
                const double R=1.05+V*Fan+.84*FMath::Sin(V*UE_DOUBLE_PI);
                Strand=FMath::Lerp(Tail[K],Tail[K+1],T-K)+FVector(R*FMath::Cos(Curl),
                    R*FMath::Sin(Curl)+V*V*1.1*W*FMath::Sin(Angle-1.9+.53*I),0.);
            }
            const double R=.65-.6*FMath::SmoothStep(.47,1.,V);
            return Strand+FVector(R*FMath::Cos(-Tau*U),R*FMath::Sin(-Tau*U),0.);
        },[&](double,double V){
            return Seal*float(.91+.33*FMath::Sin(2.7*I)+.28*FMath::Cos(.72*I)-.14*V);
        },.1,.4);
    }
    if(!Skin->GetNumSections())Pelt.Put(Skin,0,Skin->GetMaterial(0));
    else Skin->UpdateMeshSection_LinearColor(0,Pelt.P,Pelt.N,Pelt.UV,Pelt.Dye,Pelt.Tangents,false);
}
