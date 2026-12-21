// Centimetres in the same local frame as the wood and reed bedstead.
    void MakeBedding(AActor* Owner,USceneComponent* Parent,UMaterialInterface* Cloth,UMaterialInterface* Trim,int Site)
    {
        auto* Fabric=NewObject<UProceduralMeshComponent>(Owner);
        Fabric->SetupAttachment(Parent);
        Fabric->SetMobility(EComponentMobility::Movable);
        Fabric->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Fabric->SetCanEverAffectNavigation(false);
        Fabric->SetGenerateOverlapEvents(false);
        TArray<FVector> P,N;
        TArray<FVector2D> UV;
        TArray<FProcMeshTangent> T;
        TArray<FLinearColor> Dye;
        TArray<int32> Faces;
        auto Grid=[&](int W,int H,auto Point,auto Color,FVector2D Weave,bool Reverse=false)
        {
            const int Start=P.Num(),Stride=W+1;
            for(int J=0;J<=H;J++)for(int I=0;I<=W;I++)
            {
                const double U=double(I)/W,V=double(J)/H;
                P.Add(Point(U,V));
                UV.Add(FVector2D(.13+U*Weave.X,.12+V*Weave.Y));
                Dye.Add(Color(U,V));
            }
            for(int J=0;J<=H;J++)for(int I=0;I<=W;I++)
            {
                const int A=Start+J*Stride+I;
                const FVector Du=P[A+(I<W)]-P[A-(I>0)];
                const FVector Dv=P[A+(J<H?Stride:0)]-P[A-(J>0?Stride:0)];
                N.Add(FVector::CrossProduct(Du,Dv).GetSafeNormal()*(Reverse?-1.:1.));
                T.Emplace(Du.GetSafeNormal(),Reverse);
                if(I<W && J<H)
                {
                    const int B=A+(Reverse?1:Stride),C=A+(Reverse?Stride:1),D=A+Stride+1;
                    Faces.Append({A,B,C,C,B,D});
                }
            }
        };
        auto Section=[&](int Index,UMaterialInterface* Material)
        {
            Fabric->CreateMeshSection_LinearColor(Index,P,Faces,N,UV,Dye,T,false);
            Fabric->SetMaterial(Index,Material);
            P.Reset();N.Reset();UV.Reset();Dye.Reset();T.Reset();Faces.Reset();
        };
        // The casing is cut from two panels. Pinch both into the same seam,
        // bunch the ends around the stuffing and leave a hollow for the head.
        auto Plain=[](double,double){return FLinearColor(.98f,.90f,.77f);};
        for(bool Pillow:{false,true})for(bool Underside:{false,true})
        {
            Grid(62,38,[&](double U,double V){
                const double X=2*U-1,Y=2*V-1;
                const double Puff=FMath::Pow(FMath::Max(0.,(1.-X*X)*(1.-Y*Y)),.36);
                const double Crease=FMath::Sin(22.*Y+4.*X)+.46*FMath::Sin(31.*X-8.*Y);
                if(Pillow)
                    return FVector(229.+X*(23.-2.*Y*Y)+2.*Y,188.+Y*(38.-3.*X*X),
                        48.+Puff*(Underside?-8.:10.-3.*Puff*Puff)+Crease*(1.-Puff)*.74);
                return FVector(160.+X*(96.-2.*Y*Y),188.+Y*(47.-1.5*X*X),
                    37.8+Puff*(Underside?-4.:5.)+.34*Crease);
            },Plain,Pillow?FVector2D(.31,.54):FVector2D(1.2,.61),Underside);
        }
        // Cut a single sheet over both sides. The warp bends continuously
        // through a quarter round, then gravity pulls the free edges downward.
        auto Sheet=[](double U,double V){
            const double Across=V*146.-78.,D=FMath::Abs(Across);
            const double Bend=FMath::Clamp((D-43.)/9.,0.,UE_DOUBLE_HALF_PI);
            const double Drop=FMath::Max(0.,D-43.-9.*UE_DOUBLE_HALF_PI);
            const double A=U*142.,B=Across;
            const double Roll=FMath::Exp(-FMath::Square((A-135.+1.4*FMath::Sin(B*.07))/4.3));
            const double Pleat=.92*FMath::Sin(.17*A+.042*B+1.8*FMath::Sin(.055*B))+
                .46*FMath::Sin(.34*A-.18*B)+.23*FMath::Cos(.51*A+.28*B);
            const double Ridge=2.1*FMath::Exp(-FMath::Square((A+.53*B-87.)/5.))+
                1.6*FMath::Exp(-FMath::Square((A-.34*B-44.)/3.));
            const double Lift=4.8*Roll+Pleat*(.44+.012*D)+Ridge;
            // The rounded overhang needs clearance even in the deepest
            // pleats. The rail is 50 cm from the centre of the bed.
            const double Edge=FMath::Min(D,43.)+(10.4+.7*Lift)*FMath::Sin(Bend);
            return FVector(57.+A+(1.+U)*FMath::Sin(.061*B+U)+.037*Drop*Pleat,
                188.+(Across<0?-Edge:Edge),36.+(9.+Lift)*FMath::Cos(Bend)-Drop*(1.+.08*Pleat));
        };
        Grid(144,116,Sheet,[&](double U,double V){
            const double D=FMath::Abs(U-.105);
            const bool Band=D<.012 || (D>.029 && D<.038) || FMath::Abs(U-.887)<.008;
            if(Band)return Site%2?FLinearColor(.18f,.34f,.42f):FLinearColor(.53f,.23f,.16f);
            return V<.017 || V>.984?FLinearColor(.65f,.53f,.39f):FLinearColor(.93f,.85f,.76f);
        },{.87,.89});
        Section(0,Cloth);
        // Individual knotted ends follow the actual edge and sag unequally.
        for(int I=0;I<56;I++)
        {
            const double U=(I+.5)/56.;
            Grid(2,4,[&](double S,double V){
                const FVector Hem=Sheet(U+(S-.5)*.008*(1.-.58*V),0);
                return Hem+FVector(V*.7*FMath::Sin(I*1.1),-.48*FMath::Sin(V*UE_PI),
                    .12-V*(3.6+FMath::Sin(I*.68)+.45*FMath::Cos(I*1.6)));
            },Plain,{.04,.12},true);
        }
        Section(1,Trim);
        Fabric->RegisterComponent();
    }
