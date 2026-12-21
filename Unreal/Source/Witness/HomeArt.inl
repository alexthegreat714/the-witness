// All room coordinates are in centimetres from the centre of the earthen floor.
// Keep a single transient owner so unloading a lodging releases every prop and light.
    TWeakObjectPtr<AActor> HomeShell;
    TWeakObjectPtr<UPointLightComponent> HomeWick, HomeSky, HomeBounce;
    TWeakObjectPtr<UStaticMeshComponent> HomeFlame;
    TWeakObjectPtr<USceneComponent> ChestHinge;
    TArray<TWeakObjectPtr<UStaticMeshComponent>> Louvers;
    float ChestTime=0,ChestLift=0,SlatLight=0;
    bool Airing=false;
    bool HomeLampOn=true;
    float LampSeconds=0;

    bool HomeBuilt()const {return HomeShell.IsValid();}
    void SetHomeLamp(bool bLit)
    {
        const int Bit=1<<(LocalBed()-1);
        if(bLit)Tale.Snuffed&=~Bit;else Tale.Snuffed|=Bit;
        HomeLampOn=bLit;
        if(HomeFlame.IsValid())HomeFlame->SetVisibility(bLit);
        HomeLight(0,float(Tale.Minute));
    }
    void ClearHome()
    {
        if(HomeShell.IsValid()) HomeShell->Destroy();
        HomeShell.Reset(); HomeWick.Reset(); HomeSky.Reset(); HomeBounce.Reset();
        HomePortal.Reset();HomeShaft.Reset();HomeScreen.Reset();RoomUsesSun=false;
        HomeFlame.Reset(); HomeLampOn=true;
        ChestHinge.Reset();Louvers.Reset();ChestTime=ChestLift=SlatLight=0;Airing=false;
        LampSeconds=0;
    }
    void HomeLight(float Dt,float Minute)
    {
        if(!HomeBuilt()) return;
        LampSeconds+=Dt;
        ChestTime=FMath::Max(0.f,ChestTime-Dt);
        const float Lift=FMath::FInterpConstantTo(ChestLift,ChestTime>0?1.f:0.f,Dt,1.7f);
        if(ChestHinge.IsValid() && Lift!=ChestLift)
            ChestHinge->SetRelativeRotation(FRotator(0,0,69.f*FMath::SmoothStep(0.f,1.f,Lift)));
        ChestLift=Lift;
        const float SunThrough=FMath::FInterpConstantTo(SlatLight,Airing?1.f:0.f,Dt,1.95f);
        if(SlatLight!=SunThrough || Dt==0 || RoomUsesSun!=Realistic)
        {
            const float Swing=FMath::SmoothStep(0.f,1.f,SunThrough);
            // In the shadowed rig the boards overlap against rain from
            // outside and leave a narrow vent for low east light.
            const float Tilt=Realistic?-46.f-34.f*Swing:25.f+52.f*Swing;
            for(auto& Slat:Louvers)if(Slat.IsValid())
                Slat->SetRelativeRotation(FRotator(Tilt,0,0));
        }
        SlatLight=SunThrough;
        const float SunHeight=FMath::Sin((Minute-360.f)*UE_PI/720.f);
        const float Day=FMath::SmoothStep(-.11f,.20f,SunHeight);
        const float Gold=1.f-FMath::SmoothStep(.03f,.43f,FMath::Abs(SunHeight));
        const float Wick=1.f+.044f*FMath::Sin(LampSeconds*7.32f)+.023f*FMath::Sin(LampSeconds*11.73f);
        if(RoomUsesSun!=Realistic)SwitchRoomLight();
        if(Realistic){WindowLight(Minute,Day,Gold,Wick);return;}
        if(HomeWick.IsValid()) HomeWick->SetIntensity(HomeLampOn?(5.4f-3.65f*Day)*Wick:0.f);
        if(HomeSky.IsValid())
        {
            const auto Warm=FMath::Lerp(FLinearColor(.86f,.93f,1.f),FLinearColor(1.f,.60f,.3f),Gold);
            HomeSky->SetLightColor(FMath::Lerp(FLinearColor(.28f,.49f,1.f),Warm,Day));
            HomeSky->SetIntensity((.95f+Day*(4.f+6.f*FMath::Max(0.f,SunHeight)))*(.91f+.79f*SlatLight));
        }
        if(HomeBounce.IsValid())
        {
            const auto Ambient=HomeLampOn?FLinearColor(1.f,.57f,.31f):FLinearColor(.41f,.56f,.85f);
            HomeBounce->SetLightColor(FMath::Lerp(Ambient,FLinearColor(1.f,.91f,.77f),Day));
            HomeBounce->SetIntensity(FMath::Lerp(HomeLampOn?1.6f:.65f,4.f,Day));
        }
    }

    void BuildHome(UWorld* World,FVector Base,int Site)
    {
        ClearHome();
        if(!World)return;
        UStaticMesh* Cube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
        UStaticMesh* Round=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
        UStaticMesh* Soft=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Sphere.Sphere"));
        if(!Cube || !Round || !Soft)return;
        auto Surface=[](const TCHAR* Key,const TCHAR* Set=TEXT("Galilee")){
            return LoadObject<UMaterialInterface>(nullptr,*FString::Printf(TEXT("/Game/%s/Surfaces/M_%s.M_%s"),Set,Key,Key));
        };
        auto* Ashlar=Surface(TEXT("Masonry"),TEXT("FirstCatch/Finish/Near"));
        auto* Lime=Surface(TEXT("Limewash"),TEXT("FirstCatch/Finish/Near"));
        auto* Wood=Surface(TEXT("Timber"),TEXT("FirstCatch/Finish/Near"));
        auto* Bark=Surface(TEXT("Bark"));
        auto* Basalt=Surface(TEXT("Rock"));
        auto* Earth=Surface(TEXT("Ground"));
        auto* Linen=Surface(TEXT("Canvas"),TEXT("FirstCatch/Finish/Near"));
        auto* Reed=Surface(TEXT("Reed"));
        auto* Clay=Surface(TEXT("Mud"));
        auto* Cord=Surface(TEXT("Rope"));
        if(!Ashlar || !Lime || !Wood || !Bark || !Basalt || !Earth || !Linen || !Reed || !Clay || !Cord)return;
        FActorSpawnParameters Params;
        Params.ObjectFlags|=RF_Transient;
        AActor* Room=World->SpawnActor<AActor>(AActor::StaticClass(),Base,FRotator::ZeroRotator,Params);
        if(!Room)return;
        HomeShell=Room;
        auto* Root=NewObject<USceneComponent>(Room);
        Root->SetMobility(EComponentMobility::Movable);
        Room->SetRootComponent(Root);
        Root->SetWorldLocation(Base);
        Root->RegisterComponent();
        USceneComponent* Mount=Root;
        FVector Pivot=FVector::ZeroVector;
        auto Place=[&](UStaticMesh* Mesh,UMaterialInterface* Finish,FVector P,FVector Size,
                        FRotator Rot=FRotator::ZeroRotator,bool Solid=false,bool Shadow=true){
            auto* C=NewObject<UStaticMeshComponent>(Room);
            C->SetMobility(EComponentMobility::Movable);
            C->SetupAttachment(Mount);
            C->SetStaticMesh(Mesh);
            if(Finish)C->SetMaterial(0,Finish);
            C->SetRelativeTransform(FTransform(Rot,P-Pivot,Size*.01));
            C->SetCanEverAffectNavigation(false);
            C->SetGenerateOverlapEvents(false);
            C->SetCollisionProfileName(Solid?TEXT("BlockAllDynamic"):TEXT("NoCollision"));
            if(Solid && P.Z>0)C->CanCharacterStepUpOn=ECB_No;
            C->SetCastShadow(Shadow);
            C->RegisterComponent();
            return C;
        };
        auto Box=[&](UMaterialInterface* Finish,FVector P,FVector Size,bool Solid=false,double Yaw=0.){
            Place(Cube,Finish,P,Size,FRotator(0,Yaw,0),Solid);
        };
        auto Rod=[&](UMaterialInterface* Finish,FVector A,FVector B,double Gauge){
            Place(Round,Finish,(A+B)*.5,{Gauge,Gauge,(B-A).Size()},FRotationMatrix::MakeFromZ(B-A).Rotator());
        };
        auto Prop=[&](const TCHAR* Key,FVector P,double Yaw,double Scale,bool Flame=false){
            const TCHAR* Set=FCString::Strncmp(Key,TEXT("Night"),5)==0?TEXT("Night"):TEXT("Market");
            const FString Path=FString::Printf(TEXT("/Game/FirstCatch/%s/Meshes/SM_%s.SM_%s"),Set,Key,Key);
            if(auto* Mesh=LoadObject<UStaticMesh>(nullptr,*Path))
            {
                auto* PropPart=Place(Mesh,nullptr,P,FVector(100.*Scale),FRotator(0,Yaw,0),false,!Flame);
                if(Flame) HomeFlame=PropPart;
            }
        };

        // Thick walls, worn stone base courses, reed ceiling and exposed rafters.
        const bool CityLodging=Site==4 || Site==6;
        const bool RoadHouse=Site>=8;
        auto* Render=Site==3?Ashlar:RoadHouse?Clay:Lime;
        Box(Earth,{0,0,-14},{720,600,28},true);
        Box(Reed,{0,0,300},{718,594,24},true);
        Box(Render,{-338,0,144},{36,590,288},true);
        for(double Side:{-1.,1.})
        {
            Box(Render,{0,Side*278,144},{642,36,288},true);
            Box(Ashlar,{0,Side*257,33},{644,10,66});
            Box(Site==3?Basalt:Bark,{0,Side*251,66},{640,6,4});
            if(CityLodging)
            {
                Box(Cord,{0,Side*259,189},{640,3,11});
                Box(Clay,{0,Side*259,200},{640,3,4});
            }
            Box(Wood,{0,Side*250,254},{642,22,21});
            for(int I=-1;I<=1;I++)
                Box(Bark,{I*281.,Side*249,122},{14,17,245});
        }
        for(int I=-3;I<=3;I++)
        {
            const double X=I*94.;
            Rod(I%2?Bark:Wood,{X,-267,274},{X+I*1.2,267,274},21.-I%3);
        }
        for(int I=-6;I<=6;I++) Rod(Reed,{-326,I*39.,285},{326,I*39.+3,285},6.);
        // Recessed light well. Split the east wall around a genuine opening, with
        // angled shutters to screen the detached interior from the exterior map.
        Box(Ashlar,{338,-180,144},{36,160,288},true);
        Box(Ashlar,{338,140,144},{36,240,288},true);
        Box(Ashlar,{338,-40,61},{36,120,122},true);
        Box(Ashlar,{338,-40,255},{36,120,66},true);
        Box(Lime,{329,-40,120},{64,148,10});
        Box(Bark,{332,-40,225},{54,162,15});
        for(double Y:{-101.,-40.,21.}) Box(Wood,{325,Y,171},{14,7,95});
        Airing=(Tale.Shutters&(1<<(Site-1)))!=0;SlatLight=Airing?1.f:0.f;
        for(int I=0;I<9;I++)
            Louvers.Add(Place(Cube,(I%3)?Wood:Bark,{344,-40,129.+11*I},{2,126,15},FRotator(25,0,0)));
        HomeScreen=Place(Cube,Linen,{363,-40,171},{2,135,116});
        for(double Y:{-70.,-10.}) Box(Bark,{342,Y,171},{5,4,98});
        // Rebated plank door with a lifting bar and pegged mortises.
        for(int I=-3;I<=3;I++) Box(Wood,{-317,I*16.,101},{8,15.6,201});
        for(double Y:{-63.,63.}) Box(Bark,{-314,Y,101},{19,16,202});
        Box(Bark,{-314,0,210},{22,164,19});
        Box(Ashlar,{-304,0,2},{32,137,4});
        for(double Z:{26.,166.})
        {
            Box(Bark,{-310,0,Z},{8,108,12});
            for(double Y:{-45.,45.}) Rod(Wood,{-307,Y,Z},{-304,Y,Z},4);
        }
        Box(Bark,{-307,41,91},{6,58,7});
        for(double Y:{21.,43.,62.}) Box(Wood,{-304,Y,91},{7,5,18});

        // Low rope-strung frame. The linen bolster, rolled hem, hanging cloth
        // with a woven border and bound feet are visible at kneeling height.
        Box(Wood,{160,188,21},{200,100,16},true);
        for(double X:{65.,255.})for(double Y:{143.,233.})
        {
            Rod(Bark,{X,Y,0},{X,Y,34},10.);
            Rod(Cord,{X,Y,10},{X,Y,15},11.);
        }
        // Seat the pegs under the coverlet flush with the rail. Only the
        // uncovered ties at the bolster project past the frame.
        for(int I=0;I<20;I++)
        {
            const double End=I<15?49.:52.;
            Rod(Reed,{68.+I*9.6,188.-End,28},{68.+I*9.6,188.+End,28},4.7);
        }
        Box(Reed,{160,188,32},{193,96,8});
        MakeBedding(Room,Root,Linen,Reed,Site);
        Box(Reed,{143,89,.9},{210,82,1.8});
        for(double X:{47.,53.,233.,239.}) Box(Cord,{X,89,1.9},{2,82,.35});
        for(double X:{36.,250.})for(int I=0;I<14;I++)
            Box(Reed,{X,50.+6*I,.77},{9.+I%3,2.7,1.3},false,I%2?6.:-3.);

        // Cedar chest, bound lid and a fitted hasp.
        Box(Wood,{-150,215,8},{110,54,12},true);
        for(double X:{-202.,-98.})Box(Wood,{X,215,28},{6,54,38},true);
        for(double Y:{191.,239.})Box(Wood,{-150,Y,28},{100,6,38},true);
        Box(Reed,{-150,215,15},{97,39,3});
        Place(Soft,Linen,{-167,215,23},{53,36,14});
        Prop(TEXT("MarketLedger_Wood_726ec414c4"),{-168,214,30},4.,.54);
        for(int I=0;I<FMath::Min(Tale.Coins,9);++I)
            Prop(TEXT("MarketCoin_Bronze_b903e971dc"),{-118.-7.*(I%3),207.+8.*(I/3),17},I*23.,.92);
        for(double X:{-192.,-108.})Box(Bark,{X,215,4},{12,56,8});
        Pivot={-150,243,47};
        Mount=NewObject<USceneComponent>(Room);
        Mount->SetMobility(EComponentMobility::Movable);
        Mount->SetupAttachment(Root);Mount->SetRelativeLocation(Pivot);Mount->RegisterComponent();
        ChestHinge=Mount;
        Box(Bark,{-150,215,50},{114,57,7});
        for(double X:{-192.,-108.})
        {
            Box(Cord,{X,215,53.7},{5,58,1});
            Box(Cord,{X,186,50},{5,2,7});
        }
        Box(Basalt,{-150,185,46},{10,3,16});
        Mount=Root;Pivot=FVector::ZeroVector;
        for(double X:{-192.,-108.})Box(Cord,{X,186,28},{5,2,37});
        Rod(Wood,{-150,186,44},{-150,179,44},4);
        // A low family table, dishes, oil and the very lamp the brothers take out.
        Box(Wood,{72,-193,50},{134,74,10},true);
        for(double X:{14.,130.})for(double Y:{-220.,-166.})
            Box(Bark,{X,Y,23},{10,10,46},true);
        Box(Reed,{38,-192,55.5},{51,52,1});
        Prop(TEXT("MarketBread_Lime_f33337b9e2"),{37,-192,56},72.,1.08);
        const FVector LampPoint(78,-180,55);
        Prop(TEXT("NightLamp_Mud_d93a30e477"),LampPoint,15,1.);
        Prop(TEXT("NightLamp_Rope_b0f1a36c1d"),LampPoint,15,1.);
        Prop(TEXT("NightLamp_Botanical_279bddf3c3"),LampPoint,15,1.);
        Prop(TEXT("NightLamp_Ember_6083aa236c"),LampPoint,15,1.,true);
        auto Vessel=[&](FVector P,double S){
            const double Angle=P.X*.29;
            Prop(TEXT("MarketOil_Mud_0e897ebc6d"),P,Angle,S*1.3);
            Prop(TEXT("MarketOil_Wood_0af9759f12"),P,Angle,S*1.3);
            Prop(TEXT("MarketOil_Rope_39114195ed"),P,Angle,S*1.3);
            Prop(TEXT("MarketOil_Sail_01f510c3e8"),P,Angle,S*1.3);
        };
        Vessel({113,-211,55},.74);
        Box(Wood,{34,-243,145},{211,32,6});
        for(double X:{-42.,106.})Box(Bark,{X,-246,131},{9,26,22});
        Vessel({-49,-241,148},.76);
        Vessel({-18,-242,148},.59);
        Vessel({117,-241,148},.71);
        for(int I=0;I<5;I++)Place(Soft,I%2?Lime:Clay,{54,-241,151.+4.*I},{32,31,11});
        Box(Ashlar,{252,-209,13},{114,73,26},true);
        Vessel({225,-212,26},1.47);
        Vessel({275,-197,26},1.14);
        Vessel({292,212,0},1.04);
        Box(Reed,{-169,-215,8},{206,71,16},true);
        if(Site==1 || Site==5)
        {
            Prop(TEXT("NightNet_Rope_00f0c6777b"),{-180,-217,16},179,1.);
            Prop(TEXT("NightNet_Wood_a683e68a9b"),{-180,-217,16},179,1.);
            if(Site==1)
            {
                Prop(TEXT("NightOars_Wood_6e92f43486"),{-174,-228,171},0,.76);
                Prop(TEXT("NightOars_Rope_0ce965433d"),{-174,-228,171},0,.76);
                for(double X:{-229.,-144.})Rod(Bark,{X,-258,169},{X,-208,169},6);
            }
            else
            {
                Prop(TEXT("MarketCarry_Reed_91e52f8f28"),{-111,-214,16},90.,.84);
                Prop(TEXT("MarketCarry_LakeSilver_8b5f9a2a31"),{-111,-214,16},90.,.84);
            }
        }
        else if(CityLodging)
        {
            // Tiberias weighs and records the day's business.
            const FVector Balance(-203,-215,16);
            const FVector Arm=Balance+FVector(0,0,58);
            Prop(TEXT("MarketScale_Wood_e797929bbe"),Balance,90,1.);
            Prop(TEXT("MarketScale_Rope_6052b7e717"),Balance,90,1.);
            Prop(TEXT("MarketScale_Bronze_d7ac92258f"),Balance,90,1.);
            Prop(TEXT("MarketBeam_Wood_ac657a1ef8"),Arm,90,1.);
            Prop(TEXT("MarketBeam_Bronze_34fdefb69b"),Arm,90,1.);
            Prop(TEXT("MarketBeam_Rope_fac5994940"),Arm,90,1.);
            const FVector Book(-109,-212,16);
            Prop(TEXT("MarketLedger_Botanical_e8ef5edf94"),Book,79,1.);
            Prop(TEXT("MarketLedger_Rope_1aa4d3ba27"),Book,79,1.);
            Prop(TEXT("MarketLedger_Wood_726ec414c4"),Book,79,1.);
            Prop(TEXT("MarketCoin_Bronze_b903e971dc"),{-138,-198,16},33,1.);
        }
        else if(Site==2 || RoadHouse)
        {
            // Pilgrims roll the spare sleeping mats against the wall by day.
            for(double X:{-240.,-207.,-174.})
            {
                Rod(Reed,{X,-215,16},{X,-215,94},30.);
                for(double Z:{33.,77.})Rod(Cord,{X,-215,Z},{X,-215,Z+4},31.);
            }
            Vessel({-116,-215,16},1.2);
        }
        else
        {
            for(double X:{-220.,-167.,-114.})Vessel({X,-215,16},1.+.002*(X+225.));
        }
        auto Light=[&](FVector P,float Radius,float Source,FLinearColor Tint){
            auto* L=NewObject<UPointLightComponent>(Room);
            L->SetMobility(EComponentMobility::Movable);
            L->SetupAttachment(Root); L->SetRelativeLocation(P);
            L->SetCastShadows(false); L->SetIntensityUnits(ELightUnits::Candelas);
            L->SetIntensity(1.f); L->SetLightColor(Tint);
            L->SetSourceRadius(Source); L->SetAttenuationRadius(Radius);
            L->RegisterComponent(); return L;
        };
        HomeWick=Light(LampPoint+FVector(10,3,24),490,10,FLinearColor(1.f,.44f,.125f));
        HomeSky=Light({281,-38,176},640,57,FLinearColor::White);
        HomeBounce=Light({-102,12,222},650,95,FLinearColor::White);
        FitWindow(Room,Root);
        HomeLight(0,float(Tale.Minute));
    }
