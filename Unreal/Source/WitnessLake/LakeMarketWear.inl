// Included in LakeMarketArt. All distances in local centimetres.
// Sample the board wear into the timber itself so puddle darkening can
// continue to work without decals or a second copy of the board.
void WorkSurface(Surface& Wood,double L,double H,double A,double B,double Z,
                 FVector3f Tint,float S,float T,int J)
{
    FRandomStream R(65482+J*41+int(S*302));
    auto Stain=[&](double X,double Y)
    {
        double U=X+2.*FMath::Sin(Y*.23)+FMath::Cos(X*.24);
        double V=Y+.8*FMath::Cos(X*.43+Y*.2);
        auto Wash=[&](double Ox,double Oy,double W,double D)
        {
            return FMath::Max(0.,1.-FMath::Square((U-Ox)/W)-FMath::Square((V-Oy)/D));
        };
        const double Soak=Wash(-10,-17,38,14)+Wash(-32,-27,24,4)+Wash(6,-25,12,15);
        const double Salt=Wash(38,7,24,12)+Wash(-28,12,21,8);
        // End grain, pot rings and a separate tide mark where the fish drain.
        const float Pore=LakeWear::Sample(LakeWear::Board,float(X*.108)+S*64,float(Y*.30)+T*64);
        const double Radius=FMath::Sqrt(FMath::Square(U-54.)+FMath::Square(V+19.));
        const double Ring=FMath::Exp(-FMath::Square((Radius-11.8)/2.3));
        const double Tide=FMath::Exp(-FMath::Square((Soak-.18)/.09));
        const double End=FMath::Clamp((FMath::Abs(X)-107.)/22.,0.,1.);
        return Tint*float(1.-.29*Soak-.13*Wash(-64,-12,31,23)-.19*Wash(64,-12,28,22)+.12*Salt
                         +Pore*(.18+.10*End)-.145*Ring-.068*Tide-.065*End);
    };
    for(int I=0;I<42;++I)for(int K=0;K<5;++K)
    {
        const double X=L+(H-L)*I/42.,Y=A+(B-A)*K/5.,U=X+(H-L)/42.,V=Y+(B-A)/5.;
        const FVector3f Pigment[]={Stain(X,Y),Stain(U,Y),Stain(U,V),Stain(X,V)};
        Wood.Quad({X,Y,Z},{U,Y,Z},{U,V,Z},{X,V,Z},Tint,S+float((X-L)*.01),T+float((Y-A)*.01),Pigment);
    }
    const double Mid=(A+B)*.5;
    for(int I=0;I<(J<3?22:5);++I)
    {
        const double X=R.FRandRange(-39,31),Y=Mid+R.FRandRange(-2,2),W=R.FRandRange(.09f,.34f);
        const double DX=R.FRandRange(-5,9),DY=R.FRandRange(2,5);
        FVector P(X,Y,Z+.055),Q=P+FVector(DX,DY,.012);
        Wood.Quad(P-FVector(W,0,0),P,Q,Q-FVector(.05,0,0),Tint*R.FRandRange(.43f,.74f));
        Wood.Quad(P,P+FVector(.085,0,0),Q+FVector(.04,0,0),Q,Tint*1.16f);
    }
}

// A turned band. Increasing angle winds around the outside of the pot.
// Starting with the outside and ending at the centre produces a cap.
void Band(Surface& M,const FTransform& Frame,double R,double Z,double R2,double Z2,FVector3f Hue)
{
    auto P=[&](int I,double Radius,double Height){
        const double A=I*2.*PI/28.;
        return Frame.TransformPosition({Radius*FMath::Cos(A),Radius*FMath::Sin(A),Height});
    };
    for(int I=0;I<28;++I)
        M.Quad(P(I,R,Z),P(I+1,R,Z),P(I+1,R2,Z2),P(I,R2,Z2),Hue,float(I)*.04f,0);
}

void Seal(Surface& M,const FTransform& Frame,int I,bool Large)
{
    const FVector3f Pitch(.16f,.106f,.062f),Flax(.61f,.47f,.29f);
    if(Large)
    {
        Band(M,Frame,37.6,70,37.8,73,Pitch);
        Band(M,Frame,37.8,74,37.9,75,Flax);
        if(I%2==0)return;
        Band(M,Frame,26.4,120,24.1,125,Flax*.77f);
        Band(M,Frame,24.1,125,.03,125.6,Flax);
        Band(M,Frame,22.8,113,23.7,115,Pitch);
        return;
    }
    const FVector3f Slip=I==0?FVector3f(.36f,.14f,.08f):Pitch;
    const double Z=43.+I*4.,R=17.4+(Z-42)*.036;
    Band(M,Frame,R,Z,R+.08,Z+2.2,Slip);
    Band(M,Frame,R+.11,Z+3,R+.14,Z+3.8,Slip);
    if(I==1)return;
    Band(M,Frame,4.5,94,5.15,99,Oak);
    Band(M,Frame,5.15,99,.02,99.1,Flax*.8f);
    for(int K=0;K<3;++K)Band(M,Frame,6.7-K*.08,87+K*1.2,6.64-K*.08,88+K*1.2,Flax*(.88f+.05f*K));
}

// Rope wrapped around the existing bollard. Keep loose ends outside
// the walking line and let a few unravel against the stone.
void Hitch(Surface& M,const FTransform& At,int I)
{
    const FVector3f Hemp(.465f,.35f,.20f);
    const int Count=I%3+1;
    for(int J=0;J<Count;++J)
    {
        Band(M,At,8.,54.+J*3,10.3,55.5+J*3,Hemp*.84f);
        Band(M,At,10.3,55.5+J*3,8.,57.+J*3,Hemp*1.13f);
    }
    const double Side=I%2==0?1.:-1.;
    auto Point=[&](int K,int L){
        const double U=K/12.,A=L*PI/3.;
        const double X=Side*(8.+15.*U+4.*FMath::Sin(5.*U));
        return At.TransformPosition({X+1.3*FMath::Cos(A),5.*FMath::Sin(U*5.)+1.3*FMath::Sin(A),54.+Count*3.-(25.+Count*3.)*U});
    };
    for(int K=0;K<12;++K)for(int L=0;L<6;++L)
        M.Quad(Point(K,L),Point(K+1,L),Point(K+1,L+1),Point(K,L+1),Hemp*((K+L)%3?.92f:1.02f));
}

// Flank facing up. The sill of the eye, gill slit and fins use the same
// length/section profile as the body. Tail tapers to a fork, never a triangle.
void CatchFish(Surface& M,const FTransform& At,double Length,int Species,float Tone)
{
    const FVector3f Ink(.066f,.073f,.058f),Bronze(.58f,.42f,.21f);
    const FVector3f Back[]={FVector3f(.135f,.24f,.245f),FVector3f(.243f,.26f,.14f),FVector3f(.17f,.225f,.31f)};
    const FVector3f Mid[]={FVector3f(.36f,.49f,.5f),FVector3f(.54f,.46f,.31f),FVector3f(.435f,.50f,.57f)};
    const FVector3f Belly(.71f,.68f,.575f);
    constexpr int Count=12,N=14;
    const double Width[]={.013,.064,.106,.138,.151,.147,.135,.112,.087,.059,.035,.031,.029};
    const double Broad=Species==1?1.23:Species==2?.8:1.;
    auto P=[&](double X,double Y,double Z){return At.TransformPosition(FVector(X-.49,Y*Broad,Z)*Length);};
    struct FSample{FVector Position; FVector3f Normal,Tint;};
    FSample Row[Count+1][N];
    for(int J=0;J<=Count;++J)
    {
        const double X=.81*J/Count;
        const double Slope=(Width[FMath::Min(Count,J+1)]-Width[FMath::Max(0,J-1)])*Count/(J==0||J==Count?.81:1.62);
        for(int K=0;K<N;++K)
        {
            const double A=2.*PI*K/N,Y=FMath::Cos(A),Z=FMath::Sin(A);
            const double Bend=.015*X*X;
            FVector3f Hue=Y>0?Mid[Species]+(Back[Species]-Mid[Species])*float(Y):
                               Mid[Species]+(Belly-Mid[Species])*float(-Y);
            if(J<3)Hue*=.83f;
            if(Species==1&&J>=4&&J<=9&&J%2==0&&Y>-.3)Hue*=.79f;
            if(K==4&&J>2)Hue*=1.16f;
            const FVector Normal=At.TransformVectorNoScale(FVector(-Slope,Y/Broad,Z/.46)).GetSafeNormal();
            Row[J][K]={P(X,Width[J]*Y+Bend,Width[J]*Z*.46),FVector3f(Normal),Hue*Tone};
        }
    }
    for(int J=0;J<Count;++J)for(int K=0;K<N;++K)
    {
        const int Next=(K+1)%N;
        const auto& A=Row[J][K]; const auto& B=Row[J][Next];
        const auto& C=Row[J+1][Next]; const auto& D=Row[J+1][K];
        const FVector3f Normals[]={A.Normal,B.Normal,C.Normal,D.Normal};
        const FVector3f Colors[]={A.Tint,B.Tint,C.Tint,D.Tint};
        M.Quad(A.Position,B.Position,C.Position,D.Position,Ink,0,0,Colors,Normals);
    }
    auto Pad=[&](double X,double Y,double Z,double Rx,double Ry,FVector3f Hue){
        auto Rim=[&](int I){
            const double A=2.*PI*I/12.;
            return P(X+Rx*FMath::Cos(A),Y+Ry*FMath::Sin(A),Z);
        };
        for(int I=0;I<12;I+=2)M.Quad(P(X,Y,Z+.002),Rim(I),Rim(I+1),Rim(I+2),Hue);
    };
    Pad(.12,.031,.056,.036,.034,Bronze);
    Pad(.12,.031,.059,.023,.022,Ink*.55f);
    Pad(.113,.041,.062,.007,.007,Belly*1.32f);
    for(int I=0;I<6;++I)
    {
        auto Gill=[&](int K,double DX){
            const double A=(K-3)*.37;
            return P(.174+.041*FMath::Cos(A)+DX,.132*FMath::Sin(A),.066*FMath::Cos(A)+.004);
        };
        M.Quad(Gill(I,0),Gill(I,.01),Gill(I+1,.01),Gill(I+1,0),FVector3f(.265f,.12f,.094f));
    }
    for(int K=-5;K<5;++K)
    {
        auto Ray=[&](int I,bool Tip){
            double Y=I*.2;
            return Tip?P(.93+.07*FMath::Abs(Y),.01+.105*Y,-.035):
                       P(.79,.01+.028*Y,.009);
        };
        M.Quad(Ray(K,false),Ray(K,true),Ray(K+1,true),Ray(K+1,false),Back[Species]*(K%2?1.09f:1.35f));
    }
    M.Quad(P(.24,-.03,.067),P(.39,-.094,.057),P(.34,-.02,.072),P(.25,.007,.073),Back[Species]*1.1f);
    M.Quad(P(.29,.127,0),P(.56,.094,0),P(.59,.156,-.028),P(.37,.188,-.041),Back[Species]*1.14f);
}

void Creel(Surface& Fish,Surface& Wood,const FTransform& At,FRandomStream& R,int Kind)
{
    const double H=R.FRandRange(21.2f,23.6f);
    Band(Fish,At,22.1,H-1.5,.04,H,FVector3f(.17f,.15f,.11f));
    for(int Tier=0;Tier<2;++Tier)
    {
        const double Turn=R.FRandRange(0,180);
        for(int I=-2;I<=2;++I)
        {
            const double Length=(I==0?32: FMath::Abs(I)==1?27:20)*R.FRandRange(.86f,1.02f);
            const double Y=I*7.25;
            const FRotator Yaw(0.,Turn,0.);
            const FVector C=Yaw.RotateVector({R.FRandRange(-1.6f,1.6f),Y,H+1.12+Tier*3.3-.003*Y*Y});
            const int Type=R.FRand()<.69f?Kind:R.RandRange(0,2);
            const FTransform Local(FRotator(R.FRandRange(-3,3),Turn+R.FRandRange(-6,6)+(I%2==0?180.:0.),R.FRandRange(-10,10)),C);
            CatchFish(Fish,Local*At,Length,Type,R.FRandRange(.79f,1.09f));
        }
    }
    // Broken ends of the binding curl away from the rim.
    for(int Clump=0;Clump<3;++Clump)
    {
        const double T=R.FRandRange(0,6.28f);
        for(int K=0;K<5;++K)
        {
            double A=T+R.FRandRange(-.08f,.08f),D=R.FRandRange(2,6);
            auto Point=[&](double Radius,double Z,double Shift)
            { return At.TransformPosition({Radius*FMath::Cos(A+Shift),Radius*FMath::Sin(A+Shift),Z}); };
            const double V=R.FRandRange(-.15f,.15f);
            Wood.Quad(Point(23.5,27,0),Point(25,28,.02),Point(25,28,.034),Point(23.5,27,.014),Oak*1.64f);
            Wood.Quad(Point(25,28,.02),Point(26+D*.22,28-D,V),Point(26+D*.22,28-D,V+.008),Point(25,28,.034),Oak*1.44f);
        }
    }
}
