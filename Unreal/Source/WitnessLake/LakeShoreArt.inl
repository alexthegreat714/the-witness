// Cosmetic additions for the lake campaign. Retain map collision, routes and saves.
#include "LakeBeds.inl"
namespace LakeCraft
{
    static int32 ReadVar(const TCHAR* Name)
    {
        IConsoleVariable* V=IConsoleManager::Get().FindConsoleVariable(Name);
        return V?V->GetInt():-1;
    }
    static void SetVar(const TCHAR* Name,int32 Value)
    {
        if(IConsoleVariable* V=IConsoleManager::Get().FindConsoleVariable(Name))
            if(V->GetInt()!=Value && !V->TestFlags(ECVF_ReadOnly))V->Set(Value,ECVF_SetByCode);
    }
    static void Lighting(bool Request)
    {
        Climate.Requested=Request;
        Climate.Supported=IsRayTracingEnabled()&&GRHISupportsInlineRayTracing;
        const bool RT=Request&&Climate.Supported&&Quality();
        const TCHAR* Path=TEXT("r.Lumen.HardwareRayTracing");
        if(Quality())
        {
            SetVar(Path,RT?1:0);
            SetVar(TEXT("r.Lumen.HardwareRayTracing.LightingMode"),RT?2:0);
            SetVar(TEXT("r.Lumen.Reflections.DownsampleFactor"),RT?1:2);
            SetVar(TEXT("r.ContactShadows"),1);
        }
        Climate.Hardware=Climate.Supported&&ReadVar(Path)>0;
        UE_LOG(LogTemp,Display,TEXT("LAKE craft lighting level=%d requested=%d supported=%d hardware=%d gi=%d reflection=%d downsample=%d path=%d"),
            Quality(),int32(Request),int32(Climate.Supported),int32(Climate.Hardware),ReadVar(TEXT("r.DynamicGlobalIlluminationMethod")),
            ReadVar(TEXT("r.ReflectionMethod")),ReadVar(TEXT("r.Lumen.Reflections.DownsampleFactor")),ReadVar(TEXT("r.PathTracing")));
    }
    static void ToggleLighting()
    {
        if(!Climate.Supported)return;
        Lighting(!Climate.Hardware);
        GConfig->SetBool(TEXT("Lake"),TEXT("HardwareLumen"),Climate.Hardware,GGameUserSettingsIni);
        GConfig->Flush(false,GGameUserSettingsIni);
    }
    static void Configure(UWorld* World)
    {
        bool Request=false;
        GConfig->GetBool(TEXT("Lake"),TEXT("HardwareLumen"),Request,GGameUserSettingsIni);
        int32 Override=-1;
        if(FParse::Value(FCommandLine::Get(),TEXT("CraftRT="),Override))Request=Override>0;
        Lighting(Request);
#if !UE_BUILD_SHIPPING
        if(FParse::Param(FCommandLine::Get(),TEXT("CraftPath")))
        {
            auto* View=World->GetGameViewport();
            if(View&&ReadVar(TEXT("r.PathTracing"))>0&&IsRayTracingEnabled())
            {
                SetVar(TEXT("r.PathTracing.SamplesPerPixel"),24);
                SetVar(TEXT("r.PathTracing.MaxBounces"),4);
                View->ViewModeIndex=VMI_PathTracing;
                View->EngineShowFlags.SetPathTracing(true);
                UE_LOG(LogTemp,Display,TEXT("LAKE craft path reference requested. Show flag %d"),int32(View->EngineShowFlags.PathTracing));
            }
            else UE_LOG(LogTemp,Warning,TEXT("LAKE craft path unavailable for this runtime"));
        }
#endif
    }
    static void PlantBanks(UWorld* World,AActor* Owner)
    {
        Climate.Decor=Owner;
        for(auto* C:Owner->GetComponentsByTag(USceneComponent::StaticClass(),TEXT("LakePool")))
            Climate.Pools.Add(CastChecked<USceneComponent>(C));
        ALandscapeProxy* Land=nullptr;
        for(TActorIterator<ALandscapeProxy> It(World);It;++It)
            if(FMath::IsNearlyEqual(It->GetActorScale3D().X,100.,.5)){ Land=*It;break;}
        if(!Land)return;
        TArray<FVector2D> Line;
        for(TActorIterator<ALakeRoad> It(World);It;++It)if(It->RoadName==TEXT("Shore road"))
        {
            for(auto P:It->Points)
            {
                const auto At=ALakeMission::Metres(P);
                if(At.X>-160&&At.X<12&&At.Y>-10&&At.Y<75)Line.Add(FVector2D(P));
            }
            break;
        }
        if(Line.Num()<2)return;
        auto Clearance=[&](FVector2D Point)
        {
            double Best=1.e10;
            for(int32 K=1;K<Line.Num();++K)
            {
                const auto Axis=Line[K]-Line[K-1],Offset=Point-Line[K-1];
                const auto F=FMath::Clamp((Offset|Axis)/FMath::Max(1.,Axis.SizeSquared()),0.,1.);
                Best=FMath::Min(Best,(Offset-Axis*F).SizeSquared());
            }
            return FMath::Sqrt(Best);
        };
        TMap<FString,TArray<FTransform>> Plants;
        FRandomStream Grove(57319);
        int32 Trees=0,Tufts=0,Shallows=0,Thinned=0;
        TMap<FIntPoint,TArray<FVector2D>> Roots;
        // Resolve overlaps across separate islands on a one-metre grid.
        auto ReserveRoot=[&](FVector2D P,double Gap)
        {
            const FIntPoint Cell(FMath::FloorToInt(P.X*.01),FMath::FloorToInt(P.Y*.01));
            for(int I=-1;I<=1;++I)for(int J=-1;J<=1;++J)
                if(const auto* Nearby=Roots.Find(Cell+FIntPoint(I,J)))
                    for(const auto& Existing:*Nearby)
                        if((Existing-P).SizeSquared()<Gap*Gap)return false;
            Roots.FindOrAdd(Cell).Add(P);
            return true;
        };
        const auto Rand=[&](float A,float B){return Grove.FRandRange(A,B);};
        // Keep the harbour walkway open. Plant the damp margins and the open
        // bluff separately so the reed line follows the actual water level.
        for(int32 Group=0;Group<147;++Group)
        {
            const bool Shore=Group<43;
            float A=Rand(-137,-85),B=Rand(19,52);
            if(Shore)
            {
                A=Rand(-138,-48);
                B=-8;
                for(;B<31;B+=.65f)
                {
                    const auto H=Land->GetHeightAtLocation(FVector(ALakeMission::Town(A,B),0));
                    if(H.IsSet()&&H.GetValue()>4)break;
                }
                if(B>=31)continue;
            }
            else if(Group<106)
            {
                const int32 K=Grove.RandRange(1,Line.Num()-1);
                const auto D=(Line[K]-Line[K-1]).GetSafeNormal();
                auto C=ALakeMission::Metres(FVector(FMath::Lerp(Line[K-1],Line[K],Grove.FRand())+
                    FVector2D(-D.Y,D.X)*Rand(300,515)*(Group%2?-1.:1.),0));
                A=C.X;B=C.Y;
            }
            if(A>-85&&!Shore)continue;
            const float Span=Rand(1.25f,3.7f),Tone=Rand(.71f,1.23f);
            // Lay beds along the bank and vary their orientation inland.
            const auto& Bed=LakeHabitat::Beds[(Group*13+7)%32];
            const float Turn=Shore?Rand(-.21f,.21f):Rand(-1.54f,1.54f);
            const float Cos=FMath::Cos(Turn),Sin=FMath::Sin(Turn);
            const int32 Count=Grove.RandRange(14,25);
            for(int32 K=0;K<Count;++K)
            {
                const float Along=Bed[K].X*Span*1.29f,Across=Bed[K].Y*Span*(Shore?.76f:1.08f);
                const float X=A+Along*Cos-Across*Sin,Y=B+Along*Sin+Across*Cos;
                if(Y>51||X<-144||(X>-99&&Y>17&&Y<33))continue;
                const auto XY=ALakeMission::Town(X,Y);
                const double Room=Clearance(XY);
                if(Room<266+29*FMath::Sin(X*.92f))continue;
                const auto Height=Land->GetHeightAtLocation(FVector(XY,0));
                if(!Height.IsSet())continue;
                const float Z=Height.GetValue();
                if(Z< -37||Z>1090||(Shore&&Z>85))continue;
                const FVector Base(XY,Z);
                FHitResult Hit;
                if(World->LineTraceSingleByChannel(Hit,Base+FVector(0,0,510),Base-FVector(0,0,29),ECC_Pawn)&&
                   (Hit.ImpactPoint.Z>Z+14||Hit.ImpactNormal.Z<.72))continue;
                FString Kind;
                float Scale=Rand(.84f,1.18f)*Tone*Bed[K].Growth,Sink=2.7f;
                if(Z<13&&K%3)continue;
                if(!ReserveRoot(XY,Z<13?31.:17.)){++Thinned;continue;}
                if(Z<13)
                {
                    Kind=TEXT("Reeds");Scale*=.86f;Sink=6;++Shallows;
                }
                else if(K==0&&X<-102&&Z>107&&Room>538&&Trees<14&&Grove.FRand()<.54f)
                {
                    Kind=FString::Printf(TEXT("Olive%d"),Grove.RandRange(0,2));Scale=Rand(.78f,1.17f);Sink=13;++Trees;
                }
                else if(K<3&&Room>340)
                {
                    Kind=K==1?TEXT("Gravel2"):TEXT("Shrub");Sink=K==1?.9f:5.f;
                    Scale*=K==1?.77f:.84f;
                }
                else
                {
                    Kind=K%5==0?TEXT("Weeds"):FString::Printf(TEXT("Grass%s%d"),
                        Z<99||K%4==2?TEXT("Green"):Tone<.84f?TEXT("Dry"):TEXT("Mixed"),K%2);
                    Scale*=.76f+.09f*FMath::Sin(X*3.f+Y);
                    ++Tufts;
                }
                Plants.FindOrAdd(Kind).Emplace(FRotator(0,Rand(-180,180),0),Base-FVector(0,0,Sink*Scale),
                    FVector(Scale,Scale*Rand(.84f,1.15f),Scale*Rand(.79f,1.26f)));
            }
        }
        for(auto& Bed:Plants)
        {
            const FString Path=FString::Printf(TEXT("/Game/LakeRegion/Capernaum/SM_%s.SM_%s"),*Bed.Key,*Bed.Key);
            auto* Mesh=LoadObject<UStaticMesh>(nullptr,*Path);
            if(!Mesh)continue;
            const bool Tall=Bed.Key.StartsWith(TEXT("Olive"));
            const bool Short=Bed.Key.StartsWith(TEXT("Grass"))||Bed.Key==TEXT("Weeds");
            UInstancedStaticMeshComponent* Part=Short?NewObject<UInstancedStaticMeshComponent>(Owner)
                :NewObject<UHierarchicalInstancedStaticMeshComponent>(Owner);
            if(Short)Part->SetMobility(EComponentMobility::Movable);
            Part->SetStaticMesh(Mesh);Part->SetupAttachment(Owner->GetRootComponent());
            if(Short)Part->ComponentTags.Add(TEXT("LakeSoftGrass"));
            Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Part->SetCanEverAffectNavigation(false);Part->SetGenerateOverlapEvents(false);
            Part->SetCastShadow(!Short||Bed.Key.EndsWith(TEXT("0")));Part->bAffectDistanceFieldLighting=Tall;
            Part->SetCullDistances(Tall?14000:Short?3200:6500,Tall?18000:Short?4900:8800);
            Owner->AddInstanceComponent(Part);Part->RegisterComponent();Part->AddInstances(Bed.Value,false,true,false);
        }
        UE_LOG(LogTemp,Display,TEXT("LAKE craft banks trees=%d ground=%d reeds=%d pools=%d thinned=%d"),Trees,Tufts,Shallows,Climate.Pools.Num(),Thinned);
    }
    static void Weather(ALakeWalker* Walker,float Dt);
}
#include "LakeShower.inl"
