// Individually cut tunic, loose outer fold, sandals and trade equipment.
// All dimensions in cm. Torso bind coordinates match the portrait arm rig.
    struct FWeave
    {
        TArray<FVector> P,N;
        TArray<FVector2D> UV;
        TArray<FLinearColor> Dye;
        TArray<int32> Tris;
        TArray<FProcMeshTangent> Tangents;
        // The first build stores colors, UVs and triangles in the section.
        // Later poses of the same sheet only move its vertices.
        bool Posed=false;
        static constexpr double Tau=UE_DOUBLE_PI*2.;
        // Differentiate the finished pattern, including the folds. No normal
        // seam along the back of a closed sleeve or around the neck.
        template<class FP,class FC> void Sheet(int Columns,int Rows,FP Point,FC Tint,double Width,double Drop,bool Closed=true)
        {
            const int Start=P.Num(),Row=Columns+1;
            for(int J=0;J<=Rows;++J)for(int I=0;I<=Columns;++I)
            {
                const double U=double(I)/Columns,V=double(J)/Rows;
                P.Add(Point(U,V));
                if(Posed)continue;
                UV.Add({Width*U,.32+V*Drop});Dye.Add(Tint(U,V));
                if(J<Rows && I<Columns)
                {
                    const int A=Start+J*Row+I;
                    Tris.Append({A,A+Row,A+1,A+1,A+Row,A+Row+1});
                }
            }
            for(int J=0;J<=Rows;++J)for(int I=0;I<=Columns;++I)
            {
                const int K=Start+J*Row+I;
                const FVector X=(P[I==Columns?(Closed?K-Columns+1:K):K+1]-P[I==0?(Closed?K+Columns-1:K):K-1]).GetSafeNormal();
                const FVector Y=P[J==Rows?K:K+Row]-P[J==0?K:K-Row];
                N.Add(X.Cross(Y).GetSafeNormal());Tangents.Add(FProcMeshTangent(X,false));
            }
        }
        void Oval(FVector Center,FVector Radii,FLinearColor Color,int S=16)
        {
            Sheet(S,10,[=](double U,double V){
                const double A=U*Tau,B=(V-.5)*3.135;
                return Center+Radii*FVector(FMath::Cos(A)*FMath::Cos(B),FMath::Sin(A)*FMath::Cos(B),FMath::Sin(B));},
                [=](double,double V){return Color*float(.65+.35*V);},.42,.3);
        }
        template<class Curve> void Cord(Curve Path,double Radius,FLinearColor Color,int Length=18,int S=7)
        {
            FVector Ref=FVector::ZeroVector,U,V;
            int Ring=-1;
            Sheet(S,Length,[&](double A,double T){
                const int Index=FMath::RoundToInt(T*Length);
                if(Index!=Ring)
                {
                    const FVector Axis=(Path(FMath::Min(1.,T+.002))-Path(FMath::Max(0.,T-.002))).GetSafeNormal();
                    if(Ring<0)Ref=FMath::Abs(Axis.Z)<.91?FVector::UpVector:FVector::ForwardVector;
                    U=Axis.Cross(Ref).GetSafeNormal();V=Axis.Cross(U);Ref=V*-1.;Ring=Index;
                }
                return Path(T)+Radius*(U*FMath::Cos(A*Tau)+V*FMath::Sin(A*Tau));},
                [=](double A,double T){return Color*float(.84+.13*FMath::Cos(3.*Tau*A+44.*T));},.12,.64);
        }
        void Put(UProceduralMeshComponent* C,int Slot,UMaterialInterface* Mat)const
        {
            if(P.IsEmpty())return;
            C->CreateMeshSection_LinearColor(Slot,P,Tris,N,UV,Dye,Tangents,false,false);
            C->SetMaterial(Slot,Mat);
        }
    };
    static UProceduralMeshComponent* Needle(AActor* Owner,USceneComponent* Joint)
    {
        auto* Part=NewObject<UProceduralMeshComponent>(Owner);
        Part->SetMobility(EComponentMobility::Movable);
        Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Part->SetCanEverAffectNavigation(false);Part->SetGenerateOverlapEvents(false);
        Part->SetupAttachment(Joint);Part->RegisterComponent();
        return Part;
    }
    // Linen parcel with crossed twine. Attach to this errand's instance only,
    // so the same villager rig can still talk with empty hands at the pier.
    void MakeBakeryParcel(AActor* Owner)
    {
        if(!Owner)return;
        auto* Linen=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/FirstCatch/Finish/People/Surfaces/M_Cloth.M_Cloth"));
        if(!Linen)return;
        auto* Part=Needle(Owner,Owner->GetRootComponent());
        BakeryParcel=Part;
        const FLinearColor Flax(.58f,.37f,.17f),String(.14f,.062f,.019f);
        FWeave Wrap;
        Wrap.Sheet(48,24,[](double U,double V){
            const double A=U*FWeave::Tau,B=(V-.5)*3.138;
            const double F=FMath::Cos(B)*(1.+.034*FMath::Cos(11.*A+1.5*B)+.022*FMath::Sin(17.*A-1.3*B));
            return FVector(10.3*F*FMath::Cos(A),15.1*F*FMath::Sin(A),7.*FMath::Sin(B));
        },[=](double U,double V){return Flax*float(.84+.12*FMath::Sin(11.*U*FWeave::Tau+4.7*V));},.97,.42);
        for(double Side:{-1.,1.})
            Wrap.Cord([=](double T){
                const double A=T*FWeave::Tau;
                return FVector(10.13*FMath::Cos(A),4.4*Side,7.*FMath::Sin(A));},.49,String,40);
        Wrap.Cord([](double T){return FVector(0.,15.55*FMath::Cos(T*FWeave::Tau),7.25*FMath::Sin(T*FWeave::Tau));},.43,String,40);
        Wrap.Oval({0.,4.4,7.15},{1.02,1.,.83},String);
        Wrap.Put(Part,0,Linen);
    }
    static USceneComponent* Pin(AActor* Owner)
    {
        auto* Joint=NewObject<USceneComponent>(Owner);
        Joint->SetMobility(EComponentMobility::Movable);
        Joint->SetupAttachment(Owner->GetRootComponent());Joint->RegisterComponent();
        return Joint;
    }
    static FLinearColor TunicDye(int Origin)
    {
        return Origin==2?FLinearColor(.68f,.55f,.37f):Origin==3?FLinearColor(.36f,.069f,.037f):FLinearColor(.112f,.23f,.25f);
    }
    static FLinearColor ShawlDye(int Origin)
    {
        return Origin==2?FLinearColor(.082f,.113f,.165f):Origin==3?FLinearColor(.203f,.103f,.049f):FLinearColor(.63f,.402f,.209f);
    }
    void DressHero(UWorld* World,int Origin)
    {
        if(Hero.Body.IsValid())Hero.Body->Destroy();
        FActorSpawnParameters Params;
        Params.ObjectFlags|=RF_Transient;
        auto* Owner=World->SpawnActor<AActor>(AActor::StaticClass(),HeroFeet(),FRotator::ZeroRotator,Params);
        if(!Owner)return;
        Hero.Body=Owner;Hero.Origin=Origin;Hero.Fresh=true;
        Hero.InSaddle=false;
        auto* Root=NewObject<USceneComponent>(Owner);
        Root->SetMobility(EComponentMobility::Movable);Owner->SetRootComponent(Root);
        Root->SetWorldLocation(HeroFeet());Root->RegisterComponent();
        Owner->SetActorEnableCollision(false);
        BuildHeroHead(World,Owner,Origin);
        auto* Linen=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/FirstCatch/Finish/People/Surfaces/M_Cloth.M_Cloth"));
        auto* Hide=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/FirstCatch/Finish/People/Surfaces/M_Skin.M_Skin"));
        auto* Metal=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/FirstCatch/Market/Surfaces/M_Bronze.M_Bronze"));
        if(!Linen || !Hide || !Metal){UE_LOG(LogTemp,Error,TEXT("HERO costume surface missing"));return;}
        const FLinearColor Sea=TunicDye(Origin),Weft=ShawlDye(Origin),Russet(.176f,.069f,.029f),Walnut(.081f,.034f,.015f);
        const FLinearColor Sand(.68f,.487f,.27f),Gold(.55f,.29f,.077f),Skin(.39f,.183f,.103f);
        constexpr double Tau=2.*UE_DOUBLE_PI;
        FWeave Shirt,Belt,Buttons;
        auto* Chest=Pin(Owner);Hero.Torso=Chest;
        auto* Blouse=Needle(Owner,Chest);
        // Linen blouses out just above the tight sash and pulls into a handful
        // of diagonal compression folds. A tucked opening sits under the scarf.
        Shirt.Sheet(104,36,[](double U,double V){
            const double A=Tau*U,X=FMath::Cos(A),Y=FMath::Sin(A);
            const double Rib=FMath::Sin(UE_DOUBLE_PI*V),Upper=FMath::SmoothStep(.8,1.,V);
            const double Fold=.64*FMath::Sin(14*A+3*V+.9*FMath::Sin(6*V+4*A))+.35*FMath::Sin(26*A-V*4)
               +(1.-V)*1.1*FMath::Cos(32*V+2.*Y)*FMath::Sin(9*A+V);
            const double Tuck=2.4*FMath::Exp(-FMath::Square((V-.25)*10.));
            return FVector(3.2*V+X*(13.+1.9*Rib+Tuck+Fold-5.*Upper),Y*(16.+5.*V+3.*Rib+Fold+Tuck-11.*Upper),
                           90.+V*51.-2.3*Upper*X+.7*FMath::Sin(A*3.+V*5));},
            [=](double U,double V){return Sea*float(.85+.084*FMath::Cos(Tau*U*14+V*3)+.07*FMath::Sin(22.*V+3.*U));},2.62,1.45);
        // Overlapping folds of one long wrap gathered on the left shoulder.
        for(int B=0;B<2;B++)
        {
            Shirt.Sheet(108,21,[=](double U,double V){
                const double A=Tau*U,X=FMath::Cos(A),Y=FMath::Sin(A),W=1.-V;
                const double Billow=FMath::Sin(V*UE_DOUBLE_PI);
                const double Crimp=.49*FMath::Sin(V*17.+3.*Y+B)+.35*FMath::Sin(A*10.-V*4.);
                const double Roll=2.1*Billow+Crimp+.56*FMath::Cos(23.*V-2.*X);
                const double Fold=FMath::Pow(W,.69),Shoulder=FMath::SmoothStep(.41,.94,FMath::Abs(Y));
                const double Drape=142.8+2.4*B-W*(21.4-8.3*B+(4.9-4.8*B)*Y+4.*FMath::Cos(A*2)+3.4*FMath::Sin(A*3+.84*B))
                    -W*X*X*2.05+.95*Billow*FMath::Cos(2*A+V*9)+1.8*Y+1.12*FMath::Cos(3*A)-6.3*FMath::Max(0.,X)*V;
                const double Rest=143.5+1.25*B-W*(6.1-.83*B)+.68*Roll+.8*X+.75*Y;
                return FVector(2.9+X*(8.9+9.6*Fold+1.6*B+Roll),Y*(9.6+11.8*Fold+1.4*B+Roll-Shoulder*Fold*1.15),
                    FMath::Lerp(Drape,Rest,Shoulder));},
                [=](double U,double V){
                    const int Row=FMath::RoundToInt(21.*V);
                    const auto Color=Row==1||(B==0 && Row==3)?Sea*.78f:Row==0?Sand:Weft;
                    return Color*float(.72+.09*B+.06*FMath::Sin(Tau*U*9+V));},2.6,.57);
        }
        // Narrow cross-body bridle hide, doubled edge and saddle stitching.
        auto Strap=[](double U,double V,double Side){
            const double Y=-14.+34.*V+4.5*(U-.5);
            const double A=Y/22.75;
            const double Radius=FMath::Lerp(6.25,18.85,FMath::SmoothStep(.37,.68,V));
            return FVector(3.1-V*3.2+Side*Radius*FMath::Sqrt(FMath::Max(.05,1.-A*A)),
                Y,140.-48.*V);};
        for(double S:{-1.,1.})
        {
            Belt.Sheet(10,42,[&](double U,double V){return Strap(U,V,S);},
                [=](double U,double V){return Russet*float((U<.09||U>.91?.51:.94)+.12*FMath::Cos(V*12.));},.12,1.,false);
            for(double J:{.06,.94})for(int K=0;K<23;K++)
                Belt.Cord([=](double T){return Strap(J,(K+.7*T)/23.,S)+FVector(S*.16,0,0);},.095,Sand,2,4);
        }
        for(int Band=0;Band<2;Band++)
            Belt.Sheet(82,9,[=](double U,double V){
                const double A=U*Tau;
                return FVector(.5+(16.1+Band*.48+.3*FMath::Sin(V*3.14))*FMath::Cos(A),
                    (20.6+Band*.6)*FMath::Sin(A),89.4+V*(Band?3.5:8.6)+Band*1.7+1.5*FMath::Sin(A+Band*.65));},
                [=](double,double V){return (Band?Russet:Walnut)*float(.88+.2*FMath::Sin(V*3.14));},1.8,.15);
        // Buckle, fastening pin, belt studs and a loop of net cord at the hip.
        for(int I=-2;I<=2;I++)
        {
            const double A=I*.31;
            Buttons.Oval({17.5*FMath::Cos(A),21.4*FMath::Sin(A),93.+FMath::Sin(A)},I?FVector(.65,.66,.7):FVector(1.1,4.,2.5),Gold);
        }
        // A narrow collar turns inward over the neckline. The leather sling
        // emerges from under the wrap below the shoulder bone.
        Shirt.Sheet(80,10,[](double U,double V){
            const double A=U*Tau;
            return FVector(3.1+(7.85+V*5.8)*FMath::Cos(A),(7.65+V*6.4)*FMath::Sin(A),
                142.2-2.35*FMath::Cos(A)-V*7.3+.42*FMath::Sin(A*9+V));},
            [=](double,double V){return V<.18?Weft*.63f:Sea*.61f;},1.55,.25);
        if(Origin==1)
        {
            // The coil hangs aft of the thigh and follows the flare of the
            // cloth. Each wrap closes back on itself inside the belt keeper.
            for(int G=0;G<5;++G)Belt.Cord([=](double T){
                const double A=Tau*T,H=.5-.5*FMath::Sin(A);
                return FVector(-8.6+5.65*FMath::Cos(A)+G*.55-1.6*H,
                    -21.3-8.2*H-.61*G,94.3-(20.8+G*.54)*H);},.55,Sand,42);
            for(double Offset:{-1.,0.,1.})Belt.Cord([=](double T){
                const double A=Tau*T;
                return FVector(-7.5+Offset,-21.1-4.6*FMath::Cos(A),93.1+3.85*FMath::Sin(A));},.68,Russet,24);
        }
        if(Origin==3)
        {
            // A recruit carries a studded belt over a bound sash. Keep the
            // front tabs wide of the legs and clear of the shoulder wrap.
            auto Sash=[](double A,double V){
                const double R=FMath::Sin(V*UE_DOUBLE_PI);
                return FVector(.48+.63*V+(16.8+2.2*V+.63*R)*FMath::Cos(A),
                    (21.1+2.4*V+.54*R)*FMath::Sin(A),
                    95.4+V*10.8+1.4*FMath::Sin(A)+.52*FMath::Cos(4.*A));};
            Belt.Sheet(104,12,[&](double U,double V){return Sash(Tau*U,V);},
                [=](double,double V){return (V<.1 || V>.91?Walnut:Russet)*float(.8+.19*FMath::Sin(V*8.));},2.7,.29);
            for(double H:{.11,.9})
                Belt.Cord([&](double T){return Sash(T*Tau,H);},.27,Walnut,96);
            for(int I=0;I<20;++I)
            {
                const double A=I*Tau/20.;
                for(double H:{.26,.71})
                    Buttons.Oval(Sash(A,H),FVector(.57,.57,.56),Gold*.73f,10);
                if(I%2==0)
                    Belt.Sheet(7,10,[=](double U,double V){
                        const double T=A+.145*(U-.5);
                        return Sash(T,V)+FVector(.58*FMath::Cos(T),.58*FMath::Sin(T),0);},
                        [=](double,double){return Walnut;},.12,.28,false);
            }
            Buttons.Cord([](double T){const double A=T*Tau;
                return FVector(20.4,4.4*FMath::Cos(A),101.+3.35*FMath::Sin(A));},.53,Gold,34);
            Buttons.Cord([](double T){return FVector(20.65,4.-8.*T,101.+.83*T);},.29,Gold,4);
            for(int I=-2;I<=2;++I)
            {
                auto Tab=[=](double U,double V){
                    const double A=.235*I+.17*(U-.5);
                    return FVector((17.5+V*5.)*FMath::Cos(A)+.83*FMath::Sin(UE_DOUBLE_PI*V),
                        (21.+V*4.)*FMath::Sin(A),94.5-(15.-FMath::Abs(I)*1.5)*V+.9*V*FMath::Abs(2.*U-1.));};
                Belt.Sheet(7,14,Tab,[=](double U,double){return U<.13||U>.86?Russet:Walnut;},.09,.46,false);
                for(double T:{.24,.54,.84})Buttons.Oval(Tab(.5,T),FVector(.56,.67,.69),Gold*.82f,12);
            }
        }
        Shirt.Put(Blouse,0,Linen);Belt.Put(Blouse,1,Hide);Buttons.Put(Blouse,2,Metal);
        // The officer's borrowed ochre coat is visible while the disguise is on.
        auto* CoatMesh=Needle(Owner,Chest);Hero.CoatPanel=CoatMesh;
        FWeave Outer;
        Outer.Sheet(78,25,[](double U,double V){
            const double A=.48+U*(Tau-.96),W=1.-V;
            const double Fold=1.6*FMath::Sin(12*A+V)+.7*FMath::Cos(23*A-2*V);
            return FVector(1.+(14.+7.*W+Fold)*FMath::Cos(A)-W*5.,(17.+11.*W+Fold)*FMath::Sin(A),143.-72.*W+2.*FMath::Cos(A*3));},
            [=](double,double V){return V<.05?Sand:Russet;},2.3,1.8,false);
        Outer.Put(CoatMesh,0,Linen);CoatMesh->SetVisibility(false);
        auto* Pocket=Needle(Owner,Root);Hero.Pack=Pocket;
        FWeave Bag,Clasp;
        Bag.Sheet(56,18,[](double U,double V){
            const double A=Tau*U,K=.27+.73*FMath::Pow(FMath::Max(.0,FMath::Sin(V*UE_DOUBLE_PI)),.21);
            return FVector((9.4*K+.48*FMath::Sin(A*9.+V*2.))*FMath::Cos(A),5.*K*FMath::Sin(A),-19.+19.*V);},
            [=](double,double V){return V>.7?Walnut:Russet*.86f;},.85,.52);
        Bag.Oval({0,3.,-5.},{9.,2.6,5.5},Russet);
        Clasp.Oval({0,5.45,-7.3},{1.15,.55,1.15},Gold);
        if(Origin==2)for(double S:{-1.,1.})
            Bag.Cord([=](double T){return FVector(-4.+T*4.,S*1.6,-12.+T*26.);},2.15,Sand,12,14);
        Bag.Put(Pocket,0,Hide);Clasp.Put(Pocket,1,Metal);
        Hero.Skirt=Needle(Owner,Root);
        Hero.Skirt->SetMaterial(0,Linen);
        int ArmsFound=0;
        for(int Key=0;Key<2;++Key)
        {
            const double S=Key?1.:-1.;
            for(int Group=0;Group<2;++Group)
            {
                const int Part=3+Key+2*Group;
                auto* Bone=Pin(Owner);
                if(Group)Hero.Hands[Key]=Bone;else Hero.Arms[Key]=Bone;
                for(const auto& Ref:Merchants[4].Parts[Part])if(Ref.IsValid())
                {
                    auto* Source=Ref->GetStaticMeshComponent();
                    UStaticMesh* Mesh=Source->GetStaticMesh();
                    if(!Mesh || Mesh->GetName().StartsWith(TEXT("SM_Loom_")) || Mesh->GetName().Contains(TEXT("_Cloth_")))continue;
                    auto* SkinMesh=NewObject<UStaticMeshComponent>(Owner);
                    SkinMesh->SetupAttachment(Bone);SkinMesh->SetMobility(EComponentMobility::Movable);
                    SkinMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);SkinMesh->SetCanEverAffectNavigation(false);
                    SkinMesh->SetStaticMesh(Mesh);SkinMesh->SetMaterial(0,Source->GetMaterial(0));
                    if(Group)
                    {
                        Hero.Forearms[Key]=SkinMesh;
                        Hero.OpenHands[Key].Reset(Mesh);
                        Hero.ReinHands[Key].Reset(LoadObject<UStaticMesh>(nullptr,Key?
                            TEXT("/Game/FirstCatch/Market/Meshes/SM_RiderGripR.SM_RiderGripR"):
                            TEXT("/Game/FirstCatch/Market/Meshes/SM_RiderGripL.SM_RiderGripL")));
                    }
                    SkinMesh->SetCustomPrimitiveDataFloat(18,.38f);SkinMesh->RegisterComponent();
                    ArmsFound++;
                }
            }
            auto* Sleeve=Needle(Owner,Hero.Arms[Key].Get());
            FWeave Arm;
            Arm.Sheet(56,36,[=](double U,double Row){
                const double V=FMath::Min(1.,Row*36./32.);
                const double Lip=FMath::Max(0.,Row*9.-8.);
                const double A=Tau*U,Cuff=FMath::SmoothStep(.82,.92,V);
                const double Crimp=.44*FMath::Cos(10*A+3*V)+.21*FMath::Sin(18*A-7*V)+.35*FMath::Cos(V*31.-A*3.);
                const double Radius=3.4+2.98*V+3.4*FMath::Sin(3.08*V)+(1.-.7*Cuff)*Crimp-4.3*Lip*Lip;
                return FVector(3.+(Key?1.6:3.)*V+Radius*FMath::Cos(A),S*(17.35+(Key?7.55:6.1)*V)+Radius*FMath::Sin(A),
                    137.3-V*34.8+.54*FMath::Sin(5*A)+.55*FMath::Sin(A+V*5)+Lip*(3.7*Lip-1.9));},
                [=](double,double V){
                    int Row=FMath::RoundToInt(V*36.);
                    return Row>=34?Sea*.33f:Row==32||Row==29?Weft:Sea;},1.28,1.);
            // A gathered inner sleeve rounds the bent elbow under the cuff.
            Arm.Oval({Key?4.625:5.976,S*(Key?24.866:23.253),104.47},{5.57,5.41,5.65},Sea*.78f,32);
            Arm.Put(Sleeve,0,Linen);
            auto* Thigh=Needle(Owner,Root);Hero.Thighs[Key]=Thigh;
            FWeave UpperLeg;
            UpperLeg.Sheet(30,14,[=](double U,double V){
                const double A=Tau*U,W=6.35+V*1.7+1.85*FMath::Sin(3.1*V);
                return FVector(W*FMath::Cos(A),W*.87*FMath::Sin(A),42.*V);},
                [=](double,double V){return Skin*float(.79-.21*V);},.76,.87);
            UpperLeg.Put(Thigh,0,Hide);
            // Two independent shin bones, heels and fitted crossed sandal ties.
            auto* Shin=Needle(Owner,Root);Hero.Shins[Key]=Shin;
            FWeave Leg;
            Leg.Sheet(36,22,[=](double U,double V){
                const double A=Tau*U,Calf=FMath::Exp(-FMath::Square((V-.68)*4.));
                const double Width=3.27+2.55*Calf+2.09*V+.36*FMath::Cos(2*A);
                return FVector(-.8*Calf+Width*FMath::Cos(A),(.83*Width)*FMath::Sin(A),V*44.);},
                [=](double U,double V){return Skin*float(.75+.095*FMath::Cos(Tau*U)+.09*V);},.7,.9);
            Leg.Oval({0,0,41.},{6.7,5.8,7.6},Skin*.88f);
            for(int K=0;K<4;K++)Leg.Cord([=](double T){
                const double A=T*Tau;
                return FVector(4.5*FMath::Cos(A),3.36*FMath::Sin(A),K*2.8+1.95+S*1.45*FMath::Cos(A+K));},.53,K==3?Walnut:Russet,28);
            Leg.Put(Shin,0,Hide);
            auto* Shoe=Needle(Owner,Root);Hero.Feet[Key]=Shoe;
            FWeave Foot;
            Foot.Oval({5.8,0,1.38},{13.96,5.32,1.36},Walnut,32);
            Foot.Oval({3.8,0,4.65},{10.5,4.71,3.84},Skin*.81f);
            Foot.Oval({-.7,0,7.2},{5.,3.7,4.9},Skin*.8f);
            for(int I=0;I<5;I++)Foot.Oval({16.05-I*.52,S*(-3.47+I*1.74),3.48},{2.68-.14*I,1.17-.074*I,1.36},Skin*.83f,12);
            for(int K=0;K<4;K++)Foot.Cord([=](double T){
                const double A=T*UE_DOUBLE_PI;
                return FVector(K==3?12.:K*2.+(K==1?-5.:5.)*FMath::Cos(A),5.*FMath::Cos(A),1.7+(K==3?5.1:7.7)*FMath::Sin(A));},.74,Russet);
            Foot.Put(Shoe,0,Hide);
        }
        if(Test)UE_LOG(LogTemp,Display,TEXT("HERO outfit=%d arms=%d woven=1"),Origin,ArmsFound);
    }
