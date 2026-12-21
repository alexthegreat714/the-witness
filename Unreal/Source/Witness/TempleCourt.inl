// The quiet end of a public portico, in centimetres. This is a playable
// interpretation of a Temple teaching court, not a reconstructed sanctuary.
// A transient owner holds the visual sections, simple walk surfaces and lamps.
    TWeakObjectPtr<AActor> TempleShell;
    static FVector TempleBase(){return {0,-60000,20000};}
    static FVector TempleSpot(int Station)
    {
        const FVector Points[]={{-1280,0,100},{0,-810,95},{900,0,135},{0,810,95}};
        return TempleBase()+Points[FMath::Clamp(Station,0,3)];
    }
    static FVector TempleStand(int Station)
    {
        const FVector Points[]={{-1110,0,107},{0,-680,107},{760,0,152},{0,680,107}};
        return TempleBase()+Points[FMath::Clamp(Station,0,3)];
    }
    bool TempleBuilt()const{return TempleShell.IsValid();}
    void ClearTemple()
    {
        if(TempleShell.IsValid())TempleShell->Destroy();
        TempleShell.Reset();
    }

    // One textured section per finish. The paving, drums, mouldings, rosettes
    // and writing all share these buffers instead of spawning individual actors.
    struct FCourtStonework
    {
        TArray<FVector> Points,Normals;
        TArray<FVector2D> UV;
        TArray<FProcMeshTangent> Tangents;
        TArray<FLinearColor> Colors;
        TArray<int32> Indices;
        double Repeat=150;
        void Quad(FVector A,FVector B,FVector C,FVector D,FLinearColor Tint)
        {
            const FVector U=B-A,V=D-A;
            const FVector N=FVector::CrossProduct(U,V).GetSafeNormal();
            const FProcMeshTangent Tx(U.GetSafeNormal(),false);
            const int I=Points.Num();
            const double S=FMath::Frac(.032*I+.006*A.X+.009*A.Y);
            const double T0=FMath::Frac(.014*I+.007*A.Z);
            const double DX=U.Size()/Repeat,DY=V.Size()/Repeat;
            Points.Append({A,B,C,D});
            UV.Append({FVector2D(S,T0),FVector2D(S+DX,T0),FVector2D(S+DX,T0+DY),FVector2D(S,T0+DY)});
            for(int J=0;J<4;++J){Normals.Add(N);Tangents.Add(Tx);Colors.Add(Tint);}
            Indices.Append({I,I+2,I+1,I,I+3,I+2});
        }
        // Six faces with the long grain running along the wood or stone.
        void Block(FVector P,FVector Size,FLinearColor Tint=FLinearColor::White,double Yaw=0.)
        {
            const double A=FMath::DegreesToRadians(Yaw);
            const FVector U(FMath::Cos(A)*Size.X*.5,FMath::Sin(A)*Size.X*.5,0);
            const FVector V(-FMath::Sin(A)*Size.Y*.5,FMath::Cos(A)*Size.Y*.5,0);
            const FVector W(0,0,Size.Z*.5);
            auto Face=[&](FVector O,FVector X,FVector Y)
            {
                Quad(O-X-Y,O+X-Y,O+X+Y,O-X+Y,Tint);
            };
            Face(P+W,U,V);Face(P-W,U,-V);
            Face(P+U,V,W);Face(P-U,-V,W);
            Face(P+V,-U,W);Face(P-V,U,W);
        }
        // Revolve a course around its axis. Shared normals keep shafts smooth
        // while the horizontal shadow lines between drums stay sharply cut.
        void Turn(FVector A,FVector B,double R0,double R1,FLinearColor Tint,int Segments=24)
        {
            const FVector Axis=(B-A).GetSafeNormal();
            const FVector Seed=FMath::Abs(Axis.Z)>.9?FVector(1,0,0):FVector(0,0,1);
            const FVector Y=FVector::CrossProduct(Axis,Seed).GetSafeNormal();
            const FVector X=FVector::CrossProduct(Y,Axis);
            const double H=(B-A).Size(),Length=FMath::Sqrt(H*H+FMath::Square(R1-R0));
            for(int J=0;J<=Segments;++J)
            {
                const double Q=2.*UE_DOUBLE_PI*J/Segments;
                const FVector Out=X*FMath::Cos(Q)+Y*FMath::Sin(Q);
                const FVector N=(Out*H+Axis*(R0-R1))/Length;
                const FProcMeshTangent Tx(Y*FMath::Cos(Q)-X*FMath::Sin(Q),false);
                const int I=Points.Num();
                const double S=Q*(R0+R1)*.5/Repeat;
                Points.Add(A+Out*R0);Points.Add(B+Out*R1);
                UV.Add({S,0});UV.Add({S,Length/Repeat});
                Normals.Add(N);Normals.Add(N);Tangents.Add(Tx);Tangents.Add(Tx);
                Colors.Add(Tint);Colors.Add(Tint);
                if(J<Segments)Indices.Append({I,I+1,I+2,I+2,I+1,I+3});
            }
        }
        void Finish(UProceduralMeshComponent* Cloth,int Section,UMaterialInterface* Surface)
        {
            if(Indices.IsEmpty())return;
            Cloth->CreateMeshSection_LinearColor(Section,Points,Indices,Normals,UV,Colors,Tangents,false);
            Cloth->SetMaterial(Section,Surface);
        }
    };
    bool BuildTemple(UWorld* World)
    {
        ClearTemple();
        if(!World)return false;
        auto* Cube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
        const TCHAR* Paths[]={
            TEXT("/Game/FirstCatch/Finish/Near/Surfaces/M_Masonry.M_Masonry"),
            TEXT("/Game/FirstCatch/Finish/Near/Surfaces/M_Limewash.M_Limewash"),
            TEXT("/Game/FirstCatch/Finish/Near/Surfaces/M_Timber.M_Timber"),
            TEXT("/Game/FirstCatch/Finish/Near/Surfaces/M_Canvas.M_Canvas"),
            TEXT("/Game/FirstCatch/Market/Surfaces/M_Bronze.M_Bronze"),
            TEXT("/Game/Galilee/Surfaces/M_Botanical.M_Botanical")
        };
        constexpr int Finishes=UE_ARRAY_COUNT(Paths);
        UMaterialInterface* Surfaces[Finishes];
        if(!Cube)return false;
        for(int I=0;I<Finishes;++I)
        {
            Surfaces[I]=LoadObject<UMaterialInterface>(nullptr,Paths[I]);
            if(!Surfaces[I])return false;
        }
        FActorSpawnParameters Params;
        Params.ObjectFlags|=RF_Transient;
        AActor* Court=World->SpawnActor<AActor>(AActor::StaticClass(),TempleBase(),FRotator::ZeroRotator,Params);
        if(!Court)return false;
        TempleShell=Court;
        auto* Root=NewObject<USceneComponent>(Court);
        Root->SetMobility(EComponentMobility::Movable);
        Court->SetRootComponent(Root);
        Root->SetWorldLocation(TempleBase());
        Root->RegisterComponent();
        auto Bounds=[&](FVector P,FVector Size,bool Tread=false)
        {
            auto* C=NewObject<UStaticMeshComponent>(Court);
            C->SetMobility(EComponentMobility::Movable);
            C->SetupAttachment(Root);C->SetStaticMesh(Cube);
            C->SetRelativeTransform(FTransform(FRotator::ZeroRotator,P,Size*.01));
            C->SetCanEverAffectNavigation(false);C->SetGenerateOverlapEvents(false);
            C->SetCollisionProfileName(TEXT("BlockAllDynamic"));
            C->CanCharacterStepUpOn=Tread?ECB_Yes:ECB_No;
            C->SetVisibility(false);C->SetCastShadow(false);C->RegisterComponent();
        };
        auto Prop=[&](const TCHAR* Key,FVector P,double Yaw,double Scale)
        {
            const TCHAR* Set=FCString::Strncmp(Key,TEXT("Night"),5)==0?TEXT("Night"):TEXT("Market");
            const FString Path=FString::Printf(TEXT("/Game/FirstCatch/%s/Meshes/SM_%s.SM_%s"),Set,Key,Key);
            auto* Mesh=LoadObject<UStaticMesh>(nullptr,*Path);
            if(!Mesh)return;
            auto* C=NewObject<UStaticMeshComponent>(Court);
            C->SetMobility(EComponentMobility::Movable);C->SetupAttachment(Root);
            C->SetStaticMesh(Mesh);
            C->SetRelativeTransform(FTransform(FRotator(0,Yaw,0),P,FVector(Scale)));
            C->SetCanEverAffectNavigation(false);C->SetGenerateOverlapEvents(false);
            C->SetCollisionProfileName(TEXT("NoCollision"));
            C->SetCastShadow(FCString::Strncmp(Key,TEXT("NightLamp_Ember"),15)!=0);
            C->RegisterComponent();
        };
        auto Wick=[&](FVector P,double Yaw)
        {
            for(const TCHAR* Key:{TEXT("NightLamp_Mud_d93a30e477"),TEXT("NightLamp_Rope_b0f1a36c1d"),
                                  TEXT("NightLamp_Botanical_279bddf3c3"),TEXT("NightLamp_Ember_6083aa236c")})
                Prop(Key,P,Yaw,1.13);
            auto* L=NewObject<UPointLightComponent>(Court);
            L->SetMobility(EComponentMobility::Movable);L->SetupAttachment(Root);
            L->SetRelativeLocation(P+FRotator(0,Yaw,0).RotateVector({12,0,24}));
            L->SetCastShadows(false);L->SetIntensityUnits(ELightUnits::Candelas);
            L->SetLightColor({1.f,.52f,.19f});L->SetIntensity(5.4f);
            L->SetSourceRadius(7.f);L->SetAttenuationRadius(480.f);L->RegisterComponent();
        };
        FCourtStonework Work[Finishes];
        auto& Stone=Work[0];auto& Lime=Work[1];auto& Cedar=Work[2];
        auto& Cloth=Work[3];auto& Brass=Work[4];auto& Ink=Work[5];
        Stone.Repeat=275;Cedar.Repeat=128;Cloth.Repeat=80;Lime.Repeat=195;
        const FLinearColor Cream(.99f,.98f,.95f),Dust(.62f,.58f,.51f),Shade(.39f,.35f,.30f);
        const FLinearColor Gold(.81f,.48f,.135f),Umber(.29f,.14f,.049f),Black(.039f,.026f,.018f);
        const FLinearColor Red(.65f,.11f,.065f),Blue(.07f,.21f,.41f),Violet(.44f,.10f,.23f);
        FRandomStream Rng(81397);
        // The avatar walks on one continuous sill under the thin paving.
        // Three shallow solid treads lead up to the teacher's stepped dais.
        Bounds({0,0,-30},{2660,2140,60},true);
        Stone.Block({0,0,-23},{2680,2160,43},Shade);
        for(int J=-12;J<12;++J)for(int I=-11;I<=11;++I)
        {
            const double X=I*132.+(J%2?66.:0.);
            const double Y=J*90.+45.;
            const double L=FMath::Max(-1340.,X-65.55),R=FMath::Min(1340.,X+65.55);
            if(R-L<1.)continue;
            const float Hue=Rng.FRandRange(.74f,.99f);
            Lime.Block({(L+R)*.5,Y,-2.},{R-L,89.35,4},{Hue,Hue,.99f});
        }
        for(int I=0;I<3;++I)
        {
            const double Edge=540.+45*I,D=1320.-Edge;
            const FVector Centre(Edge+.5*D,0,7.5+15*I);
            Bounds(Centre,{D,1020,15},true);
            Stone.Block(Centre,{D,1020,15},Dust);
            for(int J=-4;J<=4;++J)
                Lime.Block({Edge+19.,J*113.,12.25+I*15},{40,112.3,6},Cream);
        }
        for(int I=0;I<5;++I)for(int J=-4;J<=4;++J)
            Lime.Block({735.+I*130.,J*113.,44.7},{129.,112.,1.4},Cream);
        // Porphyry and dark limestone triangles surround an eight-petal rosette.
        auto Diamond=[&](double X,double Y,double Z,double Width,FLinearColor Tone){
            Lime.Block({X,Y,Z},{Width,Width,.65},Tone,45.);
        };
        for(double S:{-1.,1.})
        {
            Lime.Block({-330,S*482.,.5},{1720,22,.7},Blue);
            Lime.Block({-330,S*464.,.5},{1720,6,.7},Red);
            for(int I=-13;I<6;++I)Diamond(I*90.,482.*S,1.,12.,Cream);
        }
        for(int I=0;I<48;++I)
        {
            const double A=I*UE_DOUBLE_PI/24.;
            Lime.Block({211.*FMath::Cos(A),211.*FMath::Sin(A),.55},{16,27.,.7},I%2?Blue:Red,I*7.5);
        }
        for(int I=0;I<8;++I)
        {
            const double A=I*UE_DOUBLE_PI/4.;
            const FVector U(FMath::Cos(A),FMath::Sin(A),0),V(-U.Y,U.X,0),O(0,0,.96);
            Lime.Quad(O+U*28.,O+U*102.-V*34.,O+U*193.,O+U*102.+V*34.,I%2?Blue:Red);
        }
        Diamond(0,0,1.,36.,Shade);

        // Close-jointed ashlar with raised central bosses, alternating headers,
        // drafted margins and courses of different heights.
        for(double S:{-1.,1.})
        {
            Bounds({0,1085.*S,375},{2760,50,750});
            Bounds({1345.*S,0,375},{50,2200,750});
            Stone.Block({0,1092.*S,346},{2750,64,692},Shade);
            Stone.Block({1352.*S,0,370},{64,2126,740},Shade);
            for(int J=0;J<10;++J)
            {
                const double Z=J*73.+36.5;
                for(int I=-8;I<=8;++I)
                {
                    const double C=I*181.+(J%2?90.:0.);
                    const float Hue=Rng.FRandRange(.72f,.98f);
                    const FLinearColor Face(Hue,Hue,.97f);
                    if(FMath::Abs(C)<1405.)
                    {
                        Lime.Block({C,S*1058.,Z},{180.,6.,72.3},Face);
                        Lime.Block({C,S*1053.,Z},{168.,5.,60.},Face);
                    }
                    if(FMath::Abs(C)<1120.)
                    {
                        Lime.Block({S*1318.,C,Z},{6.,180.,72.3},Face);
                        Lime.Block({S*1313.,C,Z},{5.,168.,60.},Face);
                    }
                }
            }
            Stone.Block({1302.*S,0,730},{108,2220,43},Cream);
            Stone.Block({0,S*1030.,730},{2760,131,43},Cream);
            // Deep strip of shade over the benches, open sky over the rosette.
            Cedar.Block({0,S*801.,635},{2730,566,36},Dust);
            for(int I=-9;I<=9;++I)
                Cedar.Block({I*143.,S*789.,599},{601,24,37},Cream,90);
            Lime.Block({0,S*546.,553},{2700,111,65},Cream);
            Stone.Block({0,S*546.,583},{2720,139,18},Dust);
            Lime.Block({0,S*546.,639},{2760,158,36},Cream);
            for(int I=-17;I<=17;++I)
                Lime.Block({I*76.,S*496.,607},{35,65,28},Cream);
            Lime.Block({0,S*791.,667},{2780,688,27},Cream);
            Stone.Block({0,S*791.,687},{2740,651,13},Dust);
            Stone.Block({0,S*1041.,47},{2650,49,94},Dust);
            Lime.Block({0,S*1034.,94},{2650,66,12},Cream);
        }

        // Limestone colonnades with a slight entasis, projecting stone bells,
        // two ranks of folded foliage and a square abacus under the lintel.
        auto Column=[&](FVector O,double H,double K)
        {
            auto Part=[&](double Z,double Top,double R0,double R1,FLinearColor Dye)
            {
                Lime.Turn(O+FVector(0,0,Z),O+FVector(0,0,Top),R0*K,R1*K,Dye,32);
            };
            Bounds(O+FVector(0,0,H*.5),{82*K,82*K,H});
            Stone.Block(O+FVector(0,0,9),{94*K,94*K,18},Dust);
            Part(18,27,43,44,Cream);Part(27,32,44,37,Cream);Part(32,45,37,33,Dust);
            Part(45,51,33,38,Cream);Part(51,58,38,33,Cream);
            Part(58,H*.43,33,32,Cream);Part(H*.43,H-100,32,27,Cream);
            Part(H-100,H-94,27,31,Dust);Part(H-94,H-91,31,27,Cream);
            Part(H-91,H-73,27,29,Cream);Part(H-73,H-36,29,43,Cream);
            for(int I=0;I<16;++I)
            {
                const double A=I*UE_DOUBLE_PI/8.;
                const FVector D(FMath::Cos(A)*K,FMath::Sin(A)*K,0);
                const FVector Side(-D.Y,D.X,0);
                const FVector Heel=O+D*28.+FVector(0,0,H-90.);
                const FVector Rib=O+D*39.+FVector(0,0,H-66.+15.*(I%2));
                const FVector Curl=Rib+D*7.+FVector(0,0,11);
                for(double S:{-1.,1.})
                {
                    const FVector Mid=Rib+6.*S*Side-4.*D;
                    if(S>0)Lime.Quad(Heel,Mid,Curl,Rib,Cream);
                    else Lime.Quad(Heel,Rib,Curl,Mid,Dust);
                }
            }
            Part(H-36,H-26,43,46,Cream);Part(H-26,H-22,46,49,Dust);
            Lime.Block(O+FVector(0,0,H-14.),{108*K,108*K,16},Cream);
            Stone.Block(O+FVector(0,0,H-3.),{118*K,118*K,8},Dust);
        };
        for(double S:{-1.,1.})
        {
            for(double X:{-1180.,-810.,-440.,440.,810.,1180.})Column({X,540.*S,0},521.,1.);
            Column({730,340.*S,45},776.,1.37);
        }
        // The high gate is only a backdrop. The three lessons and the whole
        // walk take place in front of it on the public side.
        Stone.Block({1001,0,863},{730,906,86},Cream);
        Lime.Block({1001,0,913},{781,958,18},Cream);
        Lime.Block({1001,0,947},{760,938,51},Dust);
        Lime.Block({1001,0,980},{825,990,19},Cream);
        Brass.Block({631,0,859},{14,848,18},Gold);
        for(int I=-10;I<=10;++I)
            Lime.Block({615,I*43.,894},{57,24,22},Cream);
        for(double S:{-1.,1.})
        {
            Lime.Block({1237,S*272.,431},{178,133,771},Cream);
            Lime.Block({1208,S*272.,81},{221,165,72},Dust);
            Brass.Block({1138,S*215.,395},{26,18,692},Gold);
            Bounds({1233,S*269.,406},{177,156,722});
        }
        Cedar.Block({1230,0,715},{226,550,65},Cream);
        Brass.Block({1107,0,707},{25,518,24},Gold);
        // Hand-drawn wool folds and contrasting woven bands. Lower hems
        // scallop independently of the troughs under the lintel.
        auto Hanging=[&](FVector O,double W,double H,FLinearColor Main)
        {
            auto Draped=[&](int I,double V)
            {
                const double A=I*UE_DOUBLE_PI/4.;
                return O+FVector(-10.*FMath::Cos(A)*(1.+.17*V)-3.*FMath::Sin(2*A+V),W*(I/96.-.5),
                                 H*(1.-V)+(2.6*FMath::Cos(A)-3.*FMath::Cos(A*.34))*V);
            };
            const double Rows[]={0,.05,.061,.079,.092,.855,.878,.902,.94,.96,1.};
            for(int I=0;I<96;++I)for(int J=0;J<10;++J)
            {
                const double V=Rows[J],Next=Rows[J+1];
                const FLinearColor Tone=J==1||J==3||J==6||J==8||I==2||I==93?Gold:J==7?Blue:Main;
                Cloth.Quad(Draped(I,V),Draped(I+1,V),Draped(I+1,Next),Draped(I,Next),Tone);
            }
        };
        Hanging({1192,0,55},431.,630.,Violet);
        Bounds({1215,0,380},{65,418,670});
        // Cedar gate at the road, bronze bosses, lifting bars and jambs.
        Bounds({-1302,0,194},{50,304,388});
        for(int I=0;I<18;++I)
            Cedar.Block({-1293,(I-8.5)*15.,173},{29,14.7,346},I%2?Cream:Dust);
        for(double S:{-1.,1.})
        {
            Stone.Block({-1273,S*153.,189},{92,46,378},Cream);
            for(double Z:{32.,158.,308.})
            {
                Cedar.Block({-1274,66.*S,Z},{10,127,17},Dust);
                for(int J=0;J<4;++J)
                    Brass.Turn({-1269,S*(21.+J*30),Z},{-1264,S*(21.+J*30),Z},3.7,.5,Gold,10);
            }
        }
        Lime.Block({-1270,0,366},{117,376,48},Cream);
        Stone.Block({-1270,0,395},{136,406,12},Dust);

        auto Desk=[&](FVector P,double W,double D,double H)
        {
            Bounds(P+FVector(0,0,H*.5),{W,D,H});
            for(double S:{-1.,1.})
            {
                for(double V:{-1.,1.})
                {
                    const FVector A=P+FVector(S*(W*.5-8),V*(D*.5-8),0);
                    Cedar.Turn(A,A+FVector(0,0,H-6),6.,4.25,Cream,12);
                    Brass.Turn(A+FVector(0,0,8),A+FVector(0,0,12),6.12,6.1,Umber,12);
                }
                Cedar.Block(P+FVector(0,S*(D*.5-8),H-14),{W-10.,6.,14.},Dust);
                Cedar.Block(P+FVector(S*(W*.5-8),0,24),{8.,D-14.,8.},Cream);
            }
            Cedar.Block(P+FVector(0,0,24),{W-7,8,8},Dust);
            for(int I=-1;I<=1;++I)
                Cedar.Block(P+FVector(0,I*D/3.,H-4),{W,D/3.-.28,8},I?Cream:Dust);
        };
        // Reading table on one side, writing tools on the other, and low
        // benches against the back wall so the inner walk stays open.
        for(double S:{-1.,1.})
        {
            Desk({0,S*810,0},178,79,90);
            Wick({S*66,S*817,90},S<0?21.:196.);
            Cloth.Block({0,S*689.,.8},{212,115,1.5},S<0?Red:Blue);
            for(double V:{-1.,1.})
            {
                Cloth.Block({V*96.,S*689.,1.7},{5,115,.45},Gold);
                Desk({V*492.,S*927.,0},280,57,44);
                Cloth.Block({V*508.,S*927.,47},{118,50,6},V<0?Blue:Red);
            }
        }
        // Open scroll, a pair of ivory end knobs and three columns of uneven
        // strokes. The legible part of the lesson belongs in the player's UI.
        Cloth.Block({0,-810,90.55},{82,50,.88},Cream);
        for(double S:{-1.,1.})
        {
            const FVector P(41.*S,-810,95);
            Cloth.Turn(P-FVector(0,25,0),P+FVector(0,25,0),5.2,5.2,Cream);
            Cedar.Turn(P-FVector(0,32,0),P+FVector(0,32,0),1.2,1.2,Dust);
            for(double V:{-1.,1.})
            {
                Lime.Turn(P+FVector(0,25.*V,0),P+FVector(0,27.*V,0),5.3,1.3,Cream);
                Brass.Turn(P+FVector(0,31.*V,0),P+FVector(0,34.*V,0),2.6,.35,Gold);
            }
        }
        for(int C=-1;C<=1;++C)for(int J=0;J<14;++J)
        {
            const double Y=-829.+J*2.87;
            for(int I=0;I<(J==13?4:7);++I)
            {
                const double X=24.*C+9.-I*3.02;
                const double Stroke=Rng.FRandRange(1.f,2.87f);
                Ink.Quad({X-Stroke,Y,91.11},{X,Y,91.11},{X,Y+.57,91.11},{X-Stroke,Y+.62,91.11},Black);
            }
        }
        for(const TCHAR* Key:{TEXT("MarketLedger_Botanical_e8ef5edf94"),TEXT("MarketLedger_Rope_1aa4d3ba27"),
                               TEXT("MarketLedger_Wood_726ec414c4")})Prop(Key,{1,799,90},77.,1.4);
        for(int I=0;I<3;++I)
        {
            const FVector O(-64.+I*12.,811.,95.);
            Cloth.Turn(O-FVector(0,26,0),O+FVector(0,26,0),5.,5.,Cream);
            Cloth.Turn(O-FVector(0,3,0),O+FVector(0,3,0),5.25,5.25,I==1?Red:Blue);
            for(double S:{-1.,1.})
                Cloth.Turn(O+FVector(0,26*S,0),O+FVector(0,26.8*S,0),5.,1.,Cream);
        }
        Desk({900,0,45},84,230,80);
        Cloth.Block({900,0,126},{86,135,1.9},Blue);
        for(double S:{-1.,1.})Cloth.Block({900,S*58.,127.2},{86,4,.6},Gold);
        for(const TCHAR* Key:{TEXT("MarketScale_Wood_e797929bbe"),TEXT("MarketScale_Rope_6052b7e717"),
                               TEXT("MarketScale_Bronze_d7ac92258f")})Prop(Key,{908,0,127},0.,1.);
        for(const TCHAR* Key:{TEXT("MarketBeam_Wood_ac657a1ef8"),TEXT("MarketBeam_Bronze_34fdefb69b"),
                               TEXT("MarketBeam_Rope_fac5994940")})Prop(Key,{908,0,185},0.,1.);
        // The first case turns on two unequal stones bearing the same mark.
        for(double S:{-1.,1.})
        {
            const double R=7.+S;
            const FVector O(878,S*19.,127.);
            Stone.Turn(O,O+FVector(0,0,6),R,R+1.,Shade,16);
            Stone.Turn(O+FVector(0,0,6),O+FVector(0,0,12),R+1.,5.,Shade,16);
            Stone.Block(O+FVector(0,0,12),{8,8,1},Shade,45.);
            for(double A:{-24.,24.})Ink.Block(O+FVector(0,0,12.6),{6,.65,.2},Cream,A);
        }
        Wick({889,89,125},-152.);
        for(double S:{-1.,1.})
        {
            Stone.Block({-1196,224.*S,52},{61,58,104},Cream);
            Bounds({-1196,224.*S,52},{61,58,104});
            Wick({-1196,224.*S,104},-S*21.);
        }

        auto* Detail=NewObject<UProceduralMeshComponent>(Court);
        Detail->SetupAttachment(Root);Detail->SetMobility(EComponentMobility::Movable);
        Detail->SetCanEverAffectNavigation(false);Detail->SetGenerateOverlapEvents(false);
        Detail->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        for(int I=0;I<Finishes;++I)Work[I].Finish(Detail,I,Surfaces[I]);
        Detail->RegisterComponent();
        return true;
    }
