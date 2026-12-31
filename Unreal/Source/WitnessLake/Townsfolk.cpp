#include "Townsfolk.h"
#include "LakeVoices.h"
#include "LandscapeProxy.h"
#include "LakeTerrain.h"
#include "LakeFacial.h"
#include "Components/SkeletalMeshComponent.h"
#include "LakeSound.h"
#include "DayJob.h"
#include "WorthItsSalt.h"
#include "BetweenTheLines.h"
#include "LetterOfTheLaw.h"
#include "OutOfSight.h"
#include "DeathAndTaxes.h"
#include "LakeRegion.h"
#include "LakeScene.h"
#include "LakeErrand.h"
#include "LakeStory.h"
#include "LakeBasketSlot.inl"
#include "Animation/AnimSequence.h"
#include "Animation/Skeleton.h"
#include "Animation/AnimSequenceTransformProviderBuilder.h"
#include "Animation/AnimSequenceTransformProviderData.h"
#include "AnimationRuntime.h"
#include "Async/Async.h"
#include "Async/ParallelFor.h"
#include "Camera/CameraComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/DynamicMeshComponent.h"
#include "Components/InstancedSkinnedMeshComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Dom/JsonObject.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "EngineUtils.h"
#include "MaterialCachedData.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

namespace
{
    enum{Stands,Sits,Lies,Away,Walks};
    const TCHAR* Kinds[]={TEXT("Salter"),TEXT("Miriam"),TEXT("Widow"),TEXT("Cook"),TEXT("Clerk")};
    const TCHAR* Moves[]={TEXT("Idle"),TEXT("Walk"),TEXT("Sit"),TEXT("Carry"),TEXT("Hold")};
    constexpr float Natural=140,Stool=43;      // the pace the walk was recorded at, and how far the salter comes down to sit
    const FVector Nowhere(0,0,-90000);
    // What people carry, and where in front of them it is.
    enum{Nothing,Water,Bread,Fishes0,Scroll};
    struct FPack{const TCHAR* Piece;FVector At=FVector::ZeroVector;float Size=1;};const FPack Packs[]={{TEXT("Jar"),{0,35,79}},{TEXT("BasketBread"),{0,39,93},.95f},{TEXT("BasketFish"),{0,40,92},1},{TEXT("RecordRolled"),{0,36,105},1.3f},
        {TEXT("Stool")},{TEXT("BasketFigs")},{TEXT("BasketGrain")},{TEXT("BasketOlives")},{TEXT("BasketEmpty")},{TEXT("StoneJar")},{TEXT("BowlFull")},{TEXT("Cookpot")},{TEXT("Bowls")}};
    enum{Seat0=4,Figs,Grain,Olives,Baskets,Milk,Curds,Pots0,Bowls0};
    const FVector Benches[]={{-215,0,24},{-95,0,32},{40,0,26},{150,0,26}};
    // The hour, then the sky as in the missions. The sun goes from 172 round by 270, which is north, to 372.
    struct FSky{float Hour;FLakeMood Mood;};
    const FSky Skies[]={
        {4.4f,LakeMood(24,165,6,.4f,1.2f,-1.1f,1,0,.06f,0)},{5.3f,LakeMood(4,172,6,.10f,1.4f,-.9f,.35f,0,.04f,0)},{6.1f,LakeMood(-5,174,6,0,1.8f,-.1f,0,0,.05f,0)},
        {7.5f,LakeMood(-17,190,7.5f,0,2,.45f,0,0,.05f,0)},{9.5f,LakeMood(-34,205,8,0,2,.6f,0,0,.05f,0)},{12.5f,LakeMood(-57,270,8.5f,0,2,.6f,0,0,.06f,0)},
        {15.5f,LakeMood(-33,325,8,0,2,.55f,0,0,.07f,0)},{17.2f,LakeMood(-15,344,7,0,1.95f,.4f,0,0,.06f,0)},{18.4f,LakeMood(-4,354,6,0,1.9f,-.3f,0,0,.05f,0)},
        {19.1f,LakeMood(5,362,6,.05f,1.5f,-.75f,.25f,0,.05f,0)},{20.f,LakeMood(24,372,6,.4f,1.2f,-1.1f,1,0,.06f,0)}};
    FLakeMood SkyAt(float Hour)
    {
        const int32 N=UE_ARRAY_COUNT(Skies);if(Hour<=Skies[0].Hour||Hour>=Skies[N-1].Hour)return Hour<=Skies[0].Hour?Skies[0].Mood:Skies[N-1].Mood;
        int32 I=0;while(Skies[I+1].Hour<Hour)++I;
        return Skies[I].Mood.Toward(Skies[I+1].Mood,(Hour-Skies[I].Hour)/(Skies[I+1].Hour-Skies[I].Hour));
    }
    // Who waits for him, with which mission, and between which hours.
    struct FLead{const TCHAR *Mission,*Knot,*Yes,*Test;float From,To;};
    const FLead Offers[]={{TEXT("Worth Its Salt"),TEXT("ws_start"),TEXT("Lead on"),TEXT("LakeSalt"),4.5f,11},{TEXT("Between the Lines"),TEXT("btl_start"),TEXT("We c"),TEXT("LakeLines"),17.4f,22.5f},
        {TEXT("By the Letter of the Law"),TEXT("bb_yoezer"),TEXT("find you a witness"),TEXT("LakeLaw"),12.5f,17},{TEXT("No Questions Asked"),TEXT("nq_reeds"),TEXT("come across"),TEXT("LakeAsked"),20.3f,24.1f},
        {TEXT("Out of Sight"),nullptr,nullptr,TEXT("LakeSight"),17.6f,21.5f},{TEXT("Death and Taxes"),nullptr,nullptr,TEXT("LakeTaxes"),17.2f,21.8f}};
    struct FPart{float From;const TCHAR* Name;};
    // Those who will not begin their work on the Sabbath, or have nobody to begin it with while the market is shut.
    bool Rests(const FLakeOffer& O){for(const TCHAR* K:{TEXT("heavy"),TEXT("old"),TEXT("two"),TEXT("hands"),TEXT("finders"),TEXT("long"),TEXT("stone"),TEXT("pinch"),TEXT("thieves"),TEXT("hog"),TEXT("remains"),TEXT("due"),TEXT("seller"),TEXT("bread"),TEXT("fruit"),TEXT("rome")})if(!FCString::Strcmp(O.Key,K))return true;return false;}
    const FPart Parts[]={{5.5f,TEXT("dawn")},{8,TEXT("morning")},{12,TEXT("midday")},{15.5f,TEXT("the afternoon")},{18.6f,TEXT("evening")},{22,TEXT("night")}};
    // This driver runs the human interaction path, in an isolated QA profile.
    bool LakeLifeTest()
    {
        static const bool bRun=FParse::Param(FCommandLine::Get(),TEXT("LakeLife"))&&
            FParse::Param(FCommandLine::Get(),TEXT("unattended"))&&FString(FCommandLine::Get()).Contains(TEXT("-UserDir="));
        return bRun;
    }
}

FLakeMood TownSky(float Hour){return SkyAt(Hour);}
TArray<FTransform> LakePlaces(const UInstancedSkinnedMeshComponent& Of)
{
    TArray<FTransform> Out;FTransform T;for(int32 I=0;I<Of.GetInstanceCount();++I)if(Of.GetInstanceTransform(FPrimitiveInstanceId{I},T,true))Out.Add(T);return Out;
}
bool LakeBody(AActor* On,int32 K,UInstancedSkinnedMeshComponent*& Body,UAnimSequenceTransformProviderDataInstance*& Limbs,float& Hips)
{
    const TCHAR* Kind=Kinds[K];
    USkeletalMesh* Mesh=LoadObject<USkeletalMesh>(nullptr,*FString::Printf(TEXT("/Game/LakeRegion/People/SKM_Town%s.SKM_Town%s"),Kind,Kind));
    if(!Mesh){UE_LOG(LogTemp,Error,TEXT("TOWN no body for %s"),Kind);return false;}
    const FReferenceSkeleton& Bones=Mesh->GetRefSkeleton();Hips=FAnimationRuntime::GetComponentSpaceTransformRefPose(Bones,Bones.FindBoneIndex(TEXT("thigh_l"))).GetLocation().Z;
    UE_LOG(LogTemp,Display,TEXT("TOWN %s has hips at %.1f"),Kind,Hips);
    UInstancedSkinnedMeshComponent* C=Body=NewObject<UInstancedSkinnedMeshComponent>(On);
    C->SetMobility(EComponentMobility::Movable);C->SetSkinnedAssetAndUpdate(Mesh);C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    C->SetNumCustomDataFloats(8);C->SetHasPerInstancePrevTransforms(true);C->bAffectDistanceFieldLighting=false;C->SetupAttachment(On->GetRootComponent());C->RegisterComponent();
    UAnimSequenceTransformProviderBuilder* Build=UAnimSequenceTransformProviderBuilder::MakeBuilder(Mesh);
    for(const TCHAR* Move:Moves)
    {
        FAnimSequenceTransformProviderSequence S;S.RootMotionMode=EAnimSequenceRootMotionMode::Animated;
        S.Sequence=LoadObject<UAnimSequence>(nullptr,*FString::Printf(TEXT("/Game/FirstCatch/Villagers/A_%s_%s.A_%s_%s"),Kind,Move,Kind,Move));
        if(!S.Sequence){UE_LOG(LogTemp,Error,TEXT("TOWN %s has no move %s"),Kind,Move);return false;}
        Build->AddSequence(S);
    }
    TArray<FText> Wrong;UAnimSequenceTransformProviderDataInstance* L=Limbs=Build->Build(C,Wrong);
    for(const FText& W:Wrong)UE_LOG(LogTemp,Error,TEXT("TOWN %s: %s"),Kind,*W.ToString());
    if(!L)return false;
    C->SetTransformProvider(L);return true;
}

extern float LakeCounterRain(const UWorld* World);
#include "LakeRescueTiming.inl"
#include "LakeTraders.inl"
#include "LakeJar.inl"
#include "LakeStrideLinen.inl"

// ---- the people ----
ATownsfolk::ATownsfolk()
{
    PrimaryActorTick.bCanEverTick=true;PrimaryActorTick.TickGroup=TG_PostPhysics;
    RootComponent=CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}
bool ATownsfolk::Open(const ALakeMission& Of,const TCHAR* Town)
{
    FString Folder=FPaths::ProjectContentDir()/TEXT("Town");FParse::Value(FCommandLine::Get(),TEXT("LakeTownData="),Folder);
    if(FString Which0;FParse::Value(FCommandLine::Get(),TEXT("LakeWalkMap="),Which0)){Charts(Of,Which0);return false;}
    if(FParse::Param(FCommandLine::Get(),TEXT("LakeWalkMap")))
    {
        // Include the eastern post and baths and the approach beyond their doors.
        Paths.Build(GetWorld(),Of,FVector2D(-178,-32),FVector2D(244,178));
        UE_LOG(LogTemp,Display,TEXT("TOWN walking map kept: %d"),Paths.Save(FPaths::ProjectSavedDir()/TEXT("capernaum.walk")));
        return false;
    }
    FString Text;TSharedPtr<FJsonObject> All;
    if(!Paths.Load(Folder/Town+TEXT(".walk"))||!FFileHelper::LoadFileToString(Text,*(Folder/Town+TEXT(".json")))||!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text),All))
        {UE_LOG(LogTemp,Error,TEXT("TOWN has no people in this build"));return false;}
    const auto Row=[](const TSharedPtr<FJsonValue>& V,TArray<float>& N){N.Reset();for(const TSharedPtr<FJsonValue>& X:V->AsArray())N.Add(X->Type==EJson::Number?X->AsNumber():0);};
    TArray<float> N;
    for(const TSharedPtr<FJsonValue>& V:All->GetArrayField(TEXT("spots"))){Row(V,N);FSpot S;S.At=FVector2D(N[0],N[1]);S.Z=N[2];S.Yaw=N[3];S.Do=int32(N[4]);S.bSeat=N[5]>0;Spots.Add(S);}
    for(const TSharedPtr<FJsonValue>& V:All->GetArrayField(TEXT("lamps"))){Row(V,N);Lamps.Add(FVector(ALakeMission::Town(N[0],N[1]),N[2]));}
    for(const TSharedPtr<FJsonValue>& V:All->GetArrayField(TEXT("views")))
    {
        Row(V,N);FView W;W.Name=V->AsArray()[0]->AsString();W.Hour=N[1];W.Eye=FVector(ALakeMission::Town(N[2],N[3]),N[4]);W.At=FVector(ALakeMission::Town(N[5],N[6]),N[7]);Views.Add(W);
    }
    for(int32 K=0;K<UE_ARRAY_COUNT(Kinds);++K)
    {
        UInstancedSkinnedMeshComponent* C=nullptr;UAnimSequenceTransformProviderDataInstance* L=nullptr;float H=0;if(!LakeBody(this,K,C,L,H))return false;
        Bodies.Add(C);Limbs.Add(L);Hips.Add(H);
        const auto& Clips=L->GetSequences();
        for(int32 Grip:{3,4})
            if(Clips.IsValidIndex(Grip)&&Clips[Grip].Sequence)
                LakeJar::Sample(*Clips[Grip].Sequence.Get(),JarCradles.FindOrAdd(2*K+Grip-3));
    }
    for(const TSharedPtr<FJsonValue>& V:All->GetArrayField(TEXT("people")))
    {
        const TSharedPtr<FJsonObject> O=V->AsObject();FDweller D;if(Gone.Contains(O->GetStringField(TEXT("house"))+TEXT(" ")+O->GetStringField(TEXT("name"))))continue;
        O->TryGetBoolField(TEXT("reads"),D.bReads);D.Name=O->GetStringField(TEXT("name"));D.House=O->GetStringField(TEXT("house"));D.Work=O->GetStringField(TEXT("work"));D.Kind=O->GetIntegerField(TEXT("kind"));D.Size=O->GetNumberField(TEXT("size"));D.Pace=O->GetNumberField(TEXT("pace"));D.Side=O->GetNumberField(TEXT("side"));
        O->TryGetBoolField(TEXT("tells"),D.bTells);
        D.Rhythm.Initialize(HashCombine(GetTypeHash(D.House+TEXT("/")+D.Name),GetTypeHash(People.Num())));
        D.bAtStall=D.Work.Contains(TEXT("seller"))||D.Work.Contains(TEXT("market"))||D.Work.Contains(TEXT("merchant"))||D.Work.Contains(TEXT("trader"))||D.Work.Contains(TEXT("monger"))||D.Work.Contains(TEXT("dealer"))||D.Work==TEXT("baker")||D.Work==TEXT("potter");
        D.bOnWatch=D.Work.Contains(TEXT("overseer"))||D.Work.Contains(TEXT("guard"))||D.Work.Contains(TEXT("soldier"));
        D.bAtStall|=D.Work==TEXT("spinner");
        const auto Plan=[&](const TCHAR* Key,TArray<FDweller::FStop>& To){const TArray<TSharedPtr<FJsonValue>>* Has;if(O->TryGetArrayField(Key,Has))for(const TSharedPtr<FJsonValue>& S:*Has){Row(S,N);To.Add({N[0],int32(N[1])});}};
        Plan(TEXT("day"),D.Week);Plan(TEXT("fri"),D.Eve);Plan(TEXT("rest"),D.Rest);Plan(TEXT("fair"),D.Fair);
        TArray<float> Looks;Row(O->TryGetField(TEXT("looks")),Looks);
        if(Looks.Num()>=3)D.TradeDye=FVector3f(Looks[0],Looks[1],Looks[2]);
        D.Track=Limbs[D.Kind]->AllocateTrack();D.Id=Bodies[D.Kind]->AddInstance(FTransform(Nowhere),D.Track,true);
        Bodies[D.Kind]->SetCustomData(D.Id,TConstArrayView<float>(Looks));People.Add(MoveTemp(D));
    }
    for(int32 K=0;K<Bodies.Num();++K)
    {
        int32 Dyed=0;for(UMaterialInterface* M:Bodies[K]->GetMaterials())Dyed+=M&&M->GetCachedExpressionData().bHasPerInstanceCustomData;
        UE_LOG(LogTemp,Display,TEXT("TOWN %s: %d of %d materials take a person's own numbers"),Kinds[K],Dyed,Bodies[K]->GetNumMaterials());
    }
    Seats=NewObject<UInstancedStaticMeshComponent>(this);Seats->SetMobility(EComponentMobility::Movable);Seats->SetStaticMesh(LakeKit(TEXT("Stool")));Seats->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Seats->SetupAttachment(RootComponent);Seats->RegisterComponent();
    // Align both the stool and its resident to the same raised street.
    TArray<FTransform> Places;
    int32 Reseated=0;
    // Some residents use a built-in ledge, not a prop. When the street
    // rises above that ledge a ray from above can hit coping, not soil.
    // Look up the playable heightfield behind the masonry. If the seat is
    // buried, move to a level patch on the same frontage and bring a stool.
    ALandscapeProxy* StreetLand=nullptr;
    for(TActorIterator<ALandscapeProxy> It(GetWorld());It;++It)
        if(IsLakePlaySurface(**It)){StreetLand=*It;break;}
    if(StreetLand)for(FSpot& S:Spots)if(S.Do==Sits&&!S.bSeat)
    {
        const FVector Origin(ALakeMission::Town(S.At),S.Z);
        const FVector Aim=FRotator(0,S.Yaw,0).Vector(),Across(-Aim.Y,Aim.X,0.);
        const auto Centre=StreetLand->GetHeightAtLocation(Origin);
        const auto Toes=StreetLand->GetHeightAtLocation(Origin+Aim*44.);
        if(!Centre||!Toes||FMath::Max(*Centre,*Toes)<S.Z+21.f||FMath::Abs(*Centre-S.Z)>123.f)continue;
        float Best=1.e6f;
        const FCollisionQueryParams Fit(SCENE_QUERY_STAT(LakeLedge),false,this);
        for(float Reach:{74.f,105.f,139.f,173.f,205.f})
        for(float Side:{0.f,51.f,-51.f,95.f,-95.f})
        {
            FVector Foot=Origin+Aim*Reach+Across*Side;
            const FVector2D Site=ALakeMission::Metres(Foot);
            if(!Paths.Open(Site))continue;
            auto Base=StreetLand->GetHeightAtLocation(Foot);
            if(!Base||FMath::Abs(*Base-Paths.Height(Site))>26.f)continue;
            float Low=*Base,High=*Base;
            for(const FVector& Sample:{-Aim*18.,Across*18.,-Across*18.,Aim*46.+Across*14.,Aim*46.-Across*14.})
            {
                const auto H=StreetLand->GetHeightAtLocation(Foot+Sample);
                if(!H){High=1.e7f;break;}
                Low=FMath::Min(Low,*H);High=FMath::Max(High,*H);
            }
            if(High-Low>21.f)continue;
            Foot.Z=*Base;
            const float Cost=Reach+FMath::Abs(Side)*.65f+7.f*(High-Low);
            if(Cost>=Best||GetWorld()->OverlapBlockingTestByChannel(Foot+Aim*16.+FVector(0,0,83),
                FQuat::Identity,ECC_Pawn,FCollisionShape::MakeCapsule(37,65),Fit))continue;
            if(Spots.ContainsByPredicate([&](const FSpot& Other){
                return &Other!=&S&&Other.bSeat&&FVector2D::DistSquared(Other.At,Site)<.64;
            }))continue;
            Best=Cost; S.At=Site; S.Z=*Base+.6f; S.bSeat=true;
        }
        if(!S.bSeat)
        {
            // A standing pause is preferable to sitting in occupied stone.
            S.Do=Stands;S.Z=FMath::Max(*Centre,*Toes)+1.f;
        }
        if(FParse::Param(FCommandLine::Get(),TEXT("LakeMotionTest")))
            UE_LOG(LogTemp,Display,TEXT("TOWN ledge %d %.1f -> %.1f @ %.2f %.2f stool %d"),
                int32(&S-Spots.GetData()),Origin.Z,S.Z,S.At.X,S.At.Y,int32(S.bSeat));
    }
    // Ahiam's morning and afternoon stops were in the jar carriers' lane.
    // Both now face the lane from the low shoulder below the scaffold.
    // Relocate the schedule entries themselves before making the instances.
    if(StreetLand&&FCString::Stricmp(Town,TEXT("capernaum"))==0)
    {
        const auto ParkSeat=[&](FVector2D From,FVector2D To,float SeatYaw)
        {
            FSpot* Stop=Spots.FindByPredicate([&](const FSpot& S){
                return S.Do==Sits&&S.bSeat&&FVector2D::DistSquared(S.At,From)<.0004;
            });
            if(!Stop||!Paths.Open(To))return;
            const FVector Base(ALakeMission::Town(To),0.);
            const auto Z=StreetLand->GetHeightAtLocation(Base);
            if(!Z||FMath::Abs(*Z-Paths.Height(To))>8.f)return;
            const FRotator Feet(0,SeatYaw+7.f,0);
            float Low=*Z,High=*Z;
            for(double X:{-18.5,18.5})for(double Y:{-13.5,13.5})
            {
                const auto H=StreetLand->GetHeightAtLocation(Base+Feet.RotateVector(FVector(X,Y,0.)));
                if(!H)return;
                Low=FMath::Min(Low,*H);High=FMath::Max(High,*H);
            }
            if(High-Low>4.f||GetWorld()->OverlapBlockingTestByChannel(Base+FVector(0,0,*Z+84.),
                FQuat::Identity,ECC_Pawn,FCollisionShape::MakeCapsule(38,66),
                FCollisionQueryParams(SCENE_QUERY_STAT(LakeParkSeat),false,this)))return;
            Stop->At=To;Stop->Yaw=SeatYaw;Stop->Z=Low-.25f;
            if(FParse::Param(FCommandLine::Get(),TEXT("LakeMotionTest")))
                UE_LOG(LogTemp,Display,TEXT("TOWN lane stool %.2f %.2f z=%.1f leg spread=%.1f cm"),
                    To.X,To.Y,Stop->Z,High-Low);
        };
        ParkSeat({-7.04,28.23},{-3.80,29.90},51.f);
        ParkSeat({-5.51,26.18},{-2.10,29.90},69.f);
    }
    for(FSpot& S:Spots)if(S.bSeat)
    {
        const FVector2D XY=ALakeMission::Town(S.At);
        FHitResult Floor;
        const FVector Point(XY,S.Z);
        if(GetWorld()->LineTraceSingleByChannel(Floor,Point+FVector(0,0,136),Point-FVector(0,0,74),ECC_Pawn,
            FCollisionQueryParams(SCENE_QUERY_STAT(LakeSeat),false,this))&&Floor.ImpactNormal.Z>.8&&
            FMath::Abs(Floor.ImpactPoint.Z-S.Z)>2.&&Cast<ALandscapeProxy>(Floor.GetActor()))
        {
            S.Z=float(Floor.ImpactPoint.Z)+.6f;
            ++Reseated;
        }
        Places.Add(FTransform(FRotator(0,S.Yaw+7,0),FVector(XY,S.Z)));
    }
    UE_LOG(LogTemp,Display,TEXT("TOWN grounded seats %d/%d"),Reseated,Places.Num());
    if(Places.Num())Seats->AddInstances(Places,false,true);
    const auto Set0=[&](const TCHAR* Key,TSet<int32>& To){const TArray<TSharedPtr<FJsonValue>>* Has;if(All->TryGetArrayField(Key,Has))for(const TSharedPtr<FJsonValue>& V:*Has)To.Add(int32(V->AsNumber()));};
    Set0(TEXT("wells"),Wells);Set0(TEXT("buys"),Buys);Set0(TEXT("catch"),Catch);
    FindCounters();
    for(const FDweller& D:People)for(const FDweller::FStop& F:D.Fair)if(Spots[F.Spot].Do==Sits&&!Spots[F.Spot].bSeat&&!D.Week.ContainsByPredicate([&](const FDweller::FStop& S){return S.Spot==F.Spot;}))Pitches.Add(F.Spot);
    for(const FPack& P:Packs)
    {
        UInstancedStaticMeshComponent* C=NewObject<UInstancedStaticMeshComponent>(this);C->SetMobility(EComponentMobility::Movable);C->SetStaticMesh(LakeKit(P.Piece));C->SetCollisionEnabled(ECollisionEnabled::NoCollision);C->bAffectDistanceFieldLighting=false;
        C->SetupAttachment(RootComponent);C->RegisterComponent();Goods.Add(C);
    }
    Over=&Of;const TArray<TSharedPtr<FJsonValue>>* Moor;
    if(bBoats&&All->TryGetArrayField(TEXT("boats"),Moor))for(const TSharedPtr<FJsonValue>& V:*Moor)
    {
        Row(V,N);FSmack B;B.Moored=FVector(ALakeMission::Town(N[0],N[1]),0);B.Out=FVector(ALakeMission::Town(N[2],N[3]),0);
        USceneComponent* R=NewObject<USceneComponent>(this);R->SetMobility(EComponentMobility::Movable);R->SetupAttachment(RootComponent);R->RegisterComponent();B.Root=R;
        UStaticMeshComponent* C=NewObject<UStaticMeshComponent>(this);C->SetMobility(EComponentMobility::Movable);C->SetStaticMesh(LakeKit(TEXT("BoatMoored")));C->SetCollisionEnabled(ECollisionEnabled::NoCollision);C->SetupAttachment(R);C->RegisterComponent();
        UPointLightComponent* L=NewObject<UPointLightComponent>(this);L->SetMobility(EComponentMobility::Movable);L->SetupAttachment(R);L->SetRelativeLocation(FVector(-300,0,150));L->SetCastShadows(false);
        L->SetIntensityUnits(ELightUnits::Candelas);L->SetLightColor(FLinearColor(1,.56f,.22f));L->SetIntensity(16);L->SetAttenuationRadius(1300);L->SetVisibility(false);L->RegisterComponent();B.Lamp=L;
        B.Flame=const_cast<ALakeMission&>(Of).Card3(TEXT("M_Glow"),26,R,FVector(-300,0,138));Smacks.Add(B);
    }
    // Each goes out in the boat that lies nearest to where he comes down to the water.
    for(FDweller& D:People)
    {
        const FDweller::FStop* Goes=D.Week.FindByPredicate([this](const FDweller::FStop& S){return S.From>12&&Spots[S.Spot].Do==Away;});if(!Goes)continue;
        float Least=6000;for(int32 K=0;K<Smacks.Num();++K)if(const float Far=FVector::Dist2D(Smacks[K].Moored,FVector(ALakeMission::Town(Spots[Goes->Spot].At),0));Smacks[K].Crew<4&&Far<Least){Least=Far;D.Boat=K;}
        if(D.Boat>=0)D.Bench=Smacks[D.Boat].Crew++;
    }
    Turn(Date);UE_LOG(LogTemp,Display,TEXT("TOWN %d people, %d spots, %d lamps"),People.Num(),Spots.Num(),Lamps.Num());
    return true;
}
// Resolve selling spots once, before anyone spawns. Several authored stops
// coincide or stand on a sack. Keep both sellers on their own side of the
// same table, even when they switch between morning and afternoon shifts.
void ATownsfolk::FindCounters()
{
    TArray<FVector> Tables;
    for(TActorIterator<ALakeTown> It(GetWorld());It;++It)
    {
        TInlineComponentArray<UInstancedStaticMeshComponent*> TownMeshes(*It);
        for(auto* Part:TownMeshes)if(Part->GetStaticMesh()&&Part->GetStaticMesh()->GetName()==TEXT("SM_Stall"))
            for(int32 I=0;I<Part->GetInstanceCount();++I)
            {
                FTransform T;
                if(Part->GetInstanceTransform(I,T,true))Tables.Add(T.GetLocation());
            }
    }
    TMap<int32,TArray<TPair<int32,float>>> Reserved;
    for(int32 Number=0;Number<People.Num();++Number)
    {
        FDweller& D=People[Number];if(!D.bAtStall||D.bOnWatch)continue;
        for(const auto* Plan:{&D.Week,&D.Fair,&D.Eve})for(const auto& Stop:*Plan)
        {
            FSpot& S=Spots[Stop.Spot];if(S.Do!=Stands||S.bCounter||Wells.Contains(Stop.Spot)||Buys.Contains(Stop.Spot))continue;
            const FVector Front=FRotator(0,S.Yaw,0).Vector(),Right(-Front.Y,Front.X,0),Old(ALakeMission::Town(S.At),S.Z);
            const int32 Table=Tables.IndexOfByPredicate([&](const FVector& C)
            {
                const FVector Offset=C-Old;
                return (Offset|Front)>85&&(Offset|Front)<206&&FMath::Abs(Offset|Right)<144&&FMath::Abs(Offset.Z)<125;
            });
            if(Table<0)continue;
            const FVector Mid=Tables[Table];const float OriginalZ=S.Z;
            S.bCounter=true;S.Across=(Old-Mid)|Right;
            auto& Used=Reserved.FindOrAdd(Table);
            const auto* Known=Used.FindByPredicate([&](const auto& P){return P.Key==Number;});
            const float Preferred=Known?Known->Value:FMath::Clamp(S.Across,-71.f,71.f);
            float Best=1.e6f;
            for(float Back:{125.f,140.f,157.f,178.f,190.f})
            for(float X:{Preferred,-64.f,64.f,-39.f,39.f,0.f,-92.f,92.f})
            {
                if(Used.ContainsByPredicate([&](const auto& P){return P.Key!=Number&&FMath::Abs(P.Value-X)<81;}))continue;
                const FVector Foot=Mid+Right*X-Front*Back;
                const FVector2D P=ALakeMission::Metres(Foot);if(!Paths.Open(P))continue;
                const float Z=Paths.Height(P);
                // Check for narrow ledges and crates at the feet.
                int32 Level=0;
                for(const FVector& Offset:{Front*23,-Front*23,Right*26,-Right*26})
                {
                    const FVector2D Near0=ALakeMission::Metres(Foot+Offset);
                    Level+=Paths.Open(Near0)&&FMath::Abs(Paths.Height(Near0)-Z)<16;
                }
                // A broad lid can support all four samples. Compare to the
                // aisle behind the goods to disfavor elevated objects too.
                float Floor=Z;
                for(float Shift:{-30.f,0.f,30.f})
                {
                    const FVector2D P0=ALakeMission::Metres(Mid+Right*(X+Shift)-Front*218);
                    if(Paths.Open(P0))Floor=FMath::Min(Floor,Paths.Height(P0));
                }
                const float Cost=FMath::Abs(Preferred-X)+1.1f*(Back-125)+55*(4-Level)+12*FMath::Max(0.f,Z-Floor-32);
                if(Cost>=Best||Level<2||FMath::Abs(Z-OriginalZ)>74)continue;
                if(GetWorld()->OverlapBlockingTestByChannel(FVector(Foot.X,Foot.Y,Z+85),FQuat::Identity,ECC_Pawn,
                    FCollisionShape::MakeCapsule(25,64),FCollisionQueryParams(NAME_None,false,this)))continue;
                Best=Cost;S.At=P;S.Across=X;S.Z=Z;
            }
            if(!Known)Used.Emplace(Number,S.Across);
            if(FParse::Param(FCommandLine::Get(),TEXT("LakeMotionTest")))
                UE_LOG(LogTemp,Display,TEXT("TOWN COUNTER %s slot %d at %.2f %.2f height %.1f across %.0f"),*D.Name,Stop.Spot,S.At.X,S.At.Y,S.Z,S.Across);
        }
    }
}
void ATownsfolk::Turn(int32 To)
{
    Date=To;const int32 W=To%7;
    for(FDweller& D:People)
    {
        D.bLostAfternoon=false;
        D.Day=W==0&&D.Rest.Num()?D.Rest:W==6&&D.Eve.Num()?D.Eve:Market()&&D.Fair.Num()?D.Fair:D.Week;
    }
}
void ATownsfolk::Indoors()
{
    // The seat in his own courtyard is the second thing in his Sabbath.
    for(FDweller& D:People)if(D.Rest.Num()>1)D.Day={{0,D.Rest[1].Spot}};
}
void ATownsfolk::Clear(FVector2D Of,float Far)
{
    for(FDweller& D:People)for(const FDweller::FStop& S:D.Day)if(FVector2D::Distance(Spots[S.Spot].At,Of)<Far){D.bHidden=true;break;}
}
void ATownsfolk::Fishes()
{
    // By day the boats lie off the jetties. They go out when it is dark, and come in before it is light; on the eve of the Sabbath they stay in.
    const APlayerController* PC=GetWorld()->GetFirstPlayerController();const FVector Eye=PC&&PC->PlayerCameraManager?PC->PlayerCameraManager->GetCameraLocation():FVector::ZeroVector;
    const float Wind=FMath::SmoothStep(.12f,.84f,LakeCounterRain(GetWorld()));
    for(int32 K=0;K<Smacks.Num();++K)
    {
        FSmack& B=Smacks[K];if(!B.Root.IsValid())continue;
        const bool bLate=Hour>12,bStays=bLate?Date%7==6:Date%7==0;const float Goes=20.6f+.06f*K,Back=3.9f+.05f*K;
        const auto Between0=[&](float Before,float After){return bStays?0.f:bLate?FMath::SmoothStep(Goes-Before,Goes+After,Hour):1-FMath::SmoothStep(Back-Before,Back+After,Hour);};
        const float Far=Between0(0,1.1f),Turned=Between0(.2f,.1f),S=Hour*2.4f+K*1.7f;
        FVector P=FMath::Lerp(B.Moored,B.Out,Far)+FVector(FMath::Cos(S),FMath::Sin(S*.8f),0)*500*Far;if(Over.IsValid())P.Z=Over->Wave(FVector2D(P)).Z;
        const float Head=(B.Moored-B.Out).Rotation().Yaw+180*Turned+7*FMath::Sin(Rock*.13f+K);
        // Wind ruffles moored boats first at the exposed end of the jetty.
        // All passengers inherit the same motion through the boat's transform.
        const float Chop=Wind*FMath::Sin(float(P.X*.002+P.Y*.003)-Rock*2.32f);
        P.Z+=Chop*3.5f;
        B.At=FTransform(FRotator(1.6f*FMath::Sin(Rock*1.05f+K)+Chop*1.3f,Head,
            (2.4f+Wind*1.7f)*FMath::Sin(Rock*1.3f+K*2)+Chop),P);B.Root->SetWorldTransform(B.At);
        const bool bLit=Far>.002f&&(Hour>19||Hour<5.5f);B.Lamp->SetVisibility(bLit);B.Flame->SetVisibility(bLit);if(bLit)B.Flame->SetWorldRotation((Eye-B.Flame->GetComponentLocation()).Rotation());
    }
}
int32 ATownsfolk::Bears(const FDweller& D,int32 From,int32 To) const
{
    // Nobody carries anything on the Sabbath.
    if(Sabbath()&&D.Rest.Num())return Nothing;
    const bool bHauls=D.Kind==1||D.Kind==2||D.Size<.85f;
    return bHauls&&(Wells.Contains(From)||Wells.Contains(To))?Water:Buys.Contains(From)&&D.Size>.8f?Bread:Catch.Contains(From)&&Hour<9.5f&&D.Boat>=0?Fishes0:Nothing;
}
int32 ATownsfolk::StopAt(const FDweller& D,float At) const
{
    int32 I=D.Day.Num()-1;for(int32 K=0;K<D.Day.Num();++K)if(D.Day[K].From<=At)I=K;
    return I;
}
FTransform ATownsfolk::Pose(const FDweller& D,const FSpot& S) const
{
    const FVector At(ALakeMission::Town(S.At),S.Z);const FQuat Turn(FRotator(0,S.Yaw-90,0));const FVector Size(D.Size);
    if(S.Do==Away)
    {
        if(D.Boat<0)return FTransform(FQuat::Identity,Nowhere,Size);
        const FTransform& B=Smacks[D.Boat].At;return FTransform(B.GetRotation()*FQuat(FRotator(0,D.Bench?90:-90,0)),B.TransformPosition(Benches[D.Bench]-FVector(0,0,Stool+Hips[D.Kind]*D.Size-Hips[0])),Size);
    }
    if(S.Do==Sits)return FTransform(Turn,At-FVector(0,0,Stool+Hips[D.Kind]*D.Size-Hips[0]),Size);
    if(S.Do==Lies){const FVector Head=FRotator(0,S.Yaw,0).Vector();return FTransform(FRotationMatrix::MakeFromYZ(FVector::UpVector,Head).ToQuat(),At-Head*88*D.Size+FVector(0,0,13*D.Size),Size);}
    return FTransform(Turn,At+FVector(0,0,1.3f*D.Size),Size);
}
void ATownsfolk::Play(FDweller& D,int32 Move,float Blend)
{
    const bool bHold=D.bOffer||(D.Load&&(D.Way.Num()||D.Load==Scroll));
    const int32 Clip=Move==Walks?(D.Load?3:1):Move==Sits?2:Move==Stands&&bHold?4:0;
    if(D.Doing==Move&&D.Clip==Clip)return;
    D.Doing=Move;D.Clip=Clip;
    D.StrideBlendLeft=Blend;
    FAnimSequenceTrackAutoPlayData A;A.SequenceIndex=Clip;A.BlendTime=Blend;
    D.Rate=Move==Walks?FMath::Max(D.Speed,D.Pace*.28f)/(Natural*D.Size):Move==Lies?.25f:D.Rhythm.FRandRange(.79f,1.14f);
    A.PlayRate=D.Rate;
    A.Position=Limbs[D.Kind]->GetSequencePlayLength(Clip)*D.Rhythm.FRand();
    Limbs[D.Kind]->SetAutoPlayData(D.Track,0,A);
}
void ATownsfolk::Show(FDweller& D,const FTransform& At)
{
    // Where he was goes too, so that he is not smeared as he moves.
    const bool bFar=FVector::DistSquared(At.GetLocation(),D.Now.GetLocation())>250000;
    if(D.bHidden||D.CounterBody.IsValid()||D.StrideBody.IsValid()){const FTransform Off(Nowhere);Bodies[D.Kind]->SetInstanceTransforms(D.Id,Off,Off,true);}
    else Bodies[D.Kind]->SetInstanceTransforms(D.Id,At,bFar?At:D.Now,true);
    D.Now=At;D.bMoved=true;
}
TArray<FVector2D> ATownsfolk::Route(const FDweller& D,FVector2D From,const FSpot& To) const
{
    TArray<FVector2D> Way=Paths.Find(From,To.At);if(!Way.Num())return Way;
    // Each keeps to his own side of the street, where there is room.
    TArray<FVector2D> Out0;
    for(int32 I=0;I<Way.Num();++I)
    {
        const FVector2D A=Way[FMath::Max(I-1,0)],B=Way[FMath::Min(I+1,Way.Num()-1)],Along=(B-A).GetSafeNormal(),Aside=Way[I]+FVector2D(Along.Y,-Along.X)*D.Side;
        const bool bRoom=I>0&&I+1<Way.Num()&&Paths.Open(Aside)&&Paths.Open(Aside+Along*.4f)&&Paths.Open(Aside-Along*.4f)&&FMath::Abs(Paths.Height(Aside)-Paths.Height(Way[I]))<12;
        Out0.Add(bRoom?Aside:Way[I]);
    }
    if(FVector2D::Distance(Out0.Last(),To.At)>.05f)Out0.Add(To.At);
    return Out0;
}
void ATownsfolk::Jump(float To)
{
    Hour=FMath::Fmod(To+24,24.f);
    for(FDweller& D:People)if(D.Finding.IsValid()){D.Finding.Wait();D.Finding.Reset();}
    ParallelFor(People.Num(),[this](int32 I)
    {
        FDweller& D=People[I];const int32 Stop=StopAt(D,Hour),Before=D.Day[(Stop+D.Day.Num()-1)%D.Day.Num()].Spot;D.Place=D.Day[Stop].Spot;D.bAsked=false;D.Way.Reset();D.Step=0;D.Load=Nothing;
        const FSpot &S=Spots[D.Place],&Was=Spots[Before];if(&S==&Was)return;
        float Gone=FMath::Fmod(Hour-D.Day[Stop].From+24,24.f)/Pace*D.Pace/100;                    // metres he has walked since he set out
        if(Gone>700||D.Day.Num()<2)return;
        TArray<FVector2D> Way=Route(D,Was.At,S);
        for(int32 K=0;K+1<Way.Num();++K)
        {
            const float L=FVector2D::Distance(Way[K],Way[K+1]);
            if(Gone<L){D.Way.Add(FMath::Lerp(Way[K],Way[K+1],Gone/L));D.Way.Append(Way.GetData()+K+1,Way.Num()-K-1);D.Step=1;D.Load=Bears(D,Before,D.Place);return;}
            Gone-=L;
        }
    });
    Fishes();
    for(FDweller& D:People)
    {
        D.Errand=FDweller::EErrand::Home;
        D.CounterTurn=FResidentTurn{};D.Visitor={};D.bPivoting=false;
        D.Due=Rock+(D.bOnWatch?D.Rhythm.FRandRange(4.6f,6.2f):D.Rhythm.FRandRange(2.5f,18.f));
        D.Waits=D.Linger=D.Elapsed=0;D.Duration=D.Rhythm.FRandRange(.35f,3.1f);
        D.Speed=D.Way.Num()?D.Pace:0;D.Look=D.Lean=0;D.bOffer=false;
        D.JarSeat=FVector::ZeroVector;
        D.Doing=-1;D.Settle=1;const FSpot& S=Spots[D.Place];if(!D.Way.Num())D.Load=Holds(D);
        D.TradeTask=0;D.TradePhase=0;D.TradeDelay=S.bCounter?D.Rhythm.FRandRange(.12f,1.9f):0;
        if(S.bCounter)D.Due=Rock+D.Rhythm.FRandRange(4.f,10.f);
        if(D.Way.Num())
        {
            const FVector2D Go=ALakeMission::Town(D.Way[1])-ALakeMission::Town(D.Way[0]);
            Play(D,Walks,0);Show(D,FTransform(FRotator(0,FMath::RadiansToDegrees(FMath::Atan2(Go.Y,Go.X))-90,0),FVector(ALakeMission::Town(D.Way[0]),Paths.Height(D.Way[0])+1.3f),FVector(D.Size)));
        }
        else{Play(D,S.Do==Away?(D.Boat>=0?Sits:Stands):S.Do,0);Show(D,Pose(D,S));}
    }
}
// Only walk out on a short, reversible path. The heightfield predates some
// counters, so test the current world as well as the baked walking map.
bool ATownsfolk::VisitNearby(FDweller& D,const FSpot& S,const FVector& Player)
{
    const FVector Origin=D.Now.GetLocation();
    const bool bVendor=D.bAtStall&&!D.bOnWatch;
    const float Radius=D.bOnWatch?305.f:bVendor?108.f:207.f;
    int32 Neighbor=-1;
    float Nearest=Radius+139;
    for(int32 I=0;!D.bCounter&&I<People.Num();++I)
    {
        const FDweller& N=People[I];
        if(&D==&N||I==D.LastNeighbor||N.bHidden||N.bKept||N.Way.Num()||N.Doing!=Stands)continue;
        const FVector Offset=N.Now.GetLocation()-Origin;
        const float Range=Offset.Size2D();
        if(Range<202||Range>=Nearest||FMath::Abs(Offset.Z)>65)continue;
        if(!Sees(Origin+FVector(0,0,126),N))continue;
        Nearest=Range;Neighbor=I;
    }
    const float Side=D.Rhythm.FRand()<.5f?-1.f:1.f;
    const float Start=S.Yaw+Side*(bVendor?90.f:D.Rhythm.FRandRange(18.f,78.f));
    for(int32 Try=0;Try<10;++Try)
    {
        const bool bMeet=Try==0&&Neighbor>=0;
        float Bearing=bMeet?float((People[Neighbor].Now.GetLocation()-Origin).Rotation().Yaw):Start+Try*Side*137.5f;
        float Length=bMeet?FMath::Min(Nearest-121.f,Radius):Radius*D.Rhythm.FRandRange(.67f,1.f)*(Try>6?.66f:1.f);
        if(D.bCounter)
        {
            // Move along the back edge. Never cut through the display or go
            // out into the street to visit someone while on duty.
            const float Direction=Try%2?-Side:Side;
            Bearing=S.Yaw+Direction*(Try<4?90.f:Try<8?105.f:120.f);
            const float Room=100.f-S.Across*Direction;
            Length=FMath::Min(Room,D.Rhythm.FRandRange(64.f,91.f)*(Try%4<2?1.f:.69f));
            if(Length<43.f)continue;
        }
        if(D.LastBearing>-500&&FMath::Abs(FMath::FindDeltaAngleDegrees(D.LastBearing,Bearing))<37&&(!D.bCounter||Try<4))continue;
        const FVector End=Origin+FRotator(0,Bearing,0).Vector()*Length;
        if(FMath::PointDistToSegment(FVector(Player.X,Player.Y,Origin.Z),Origin,End)<106)continue;
        bool bSafe=true;float Z=Origin.Z;
        const int32 Samples=FMath::CeilToInt(Length/18.f);
        for(int32 I=1;I<=Samples;++I)
        {
            const FVector2D P=ALakeMission::Metres(Origin+(End-Origin)*(float(I)/Samples));
            if(!Paths.Open(P)||FMath::Abs(Paths.Height(P)-Z)>17||
               (D.bCounter&&FMath::Abs(Paths.Height(P)-S.Z)>14)){bSafe=false;break;}
            Z=Paths.Height(P);
        }
        if(!bSafe||FMath::Abs(Z-Origin.Z)>55)continue;
        for(const FDweller& N:People)
        {
            if(&N==&D||N.bHidden)continue;
            if(FMath::PointDistToSegment(N.Now.GetLocation(),Origin,End)<63||
                (N.Errand!=FDweller::EErrand::Home&&
                 (FVector2D::Distance(ALakeMission::Town(N.Visit),FVector2D(End))<82||
                  FVector2D::Distance(ALakeMission::Town(Spots[N.Place].At),FVector2D(End))<79)))
            {bSafe=false;break;}
        }
        if(!bSafe)continue;
        const FVector Lift(0,0,89);
        if(GetWorld()->SweepTestByChannel(Origin+Lift,FVector(End.X,End.Y,Z)+Lift,FQuat::Identity,
            ECC_Pawn,FCollisionShape::MakeCapsule(24,56),FCollisionQueryParams(NAME_None,false,this)))continue;
        D.LastBearing=Bearing;D.LastNeighbor=bMeet?Neighbor:-1;
        D.Visit=ALakeMission::Metres(End);
        D.StudyYaw=(bMeet?Bearing:bVendor?S.Yaw:D.bOnWatch?Bearing+Side*55:S.Yaw+Side*28)-90;
        D.StudyFor=D.bCounter?D.Rhythm.FRandRange(4.2f,6.2f):D.Rhythm.FRandRange(3.2f,7.8f);
        if(D.bCounter)D.TradeDelay=.1f;
        D.Way={S.At,D.Visit};D.Step=1;D.Errand=FDweller::EErrand::Outbound;
        D.Waits=D.Speed=0;D.bOffer=false;
        return true;
    }
    return false;
}
// Distinct rhythms for wet goods, thread and dry goods. The hands are free
// between tasks and both prior choices are excluded when choosing another.
void ATownsfolk::TradeAtCounter(FDweller& D,float Dt,const FVector& Player)
{
    const FVector ToBuyer=Player-D.Now.GetLocation();
    const bool bNear=ToBuyer.SizeSquared2D()<298.*298.&&FMath::Abs(ToBuyer.Z)<190.&&
        FMath::Abs(FMath::FindDeltaAngleDegrees(D.Now.Rotator().Yaw+90.,ToBuyer.Rotation().Yaw))<72.;
    if(D.TradeTask)
    {
        D.TradePhase=FMath::Min(1.f,D.TradePhase+Dt/D.TradeDuration);
        if(D.TradePhase<1)return;
        D.TradeTask=0;D.TradePhase=0;
        D.TradeDelay=D.Rhythm.FRandRange(.43f,1.72f)+LakeCounterRain(GetWorld())*.9f;
        return;
    }
    // Let the initial greeting finish before the seller turns to the goods.
    if(D.Visitor.Remaining>0&&D.CounterBody.IsValid())return;
    D.TradeDelay-=Dt;
    if(D.TradeDelay>0)return;
    const bool bWet=D.Work.Contains(TEXT("oil"))||D.Work.Contains(TEXT("fish"))||D.Work.Contains(TEXT("wine"));
    const bool bCloth=D.Work.Contains(TEXT("cloth"))||D.Work.Contains(TEXT("thread"))||D.Work==TEXT("spinner");
    // React to people actually visiting this stall. Give an approaching
    // neighbour a turn and let a demonstration finish before answering it.
    const FDweller* Visitor=nullptr;
    for(const FDweller& Other:People)
    {
        if(&Other==&D||Other.bHidden||Other.bKept||Other.Errand!=FDweller::EErrand::Attending||
           !People.IsValidIndex(Other.LastNeighbor)||&People[Other.LastNeighbor]!=&D)continue;
        if(FVector::DistSquared(Other.Now.GetLocation(),D.Now.GetLocation())<275.*275.){Visitor=&Other;break;}
    }
    if(Visitor&&Visitor->TradeTask==3&&Visitor->TradePhase<.78f)
    {
        D.TradeDelay=.24f;
        return;
    }
    const bool Damp=LakeCounterRain(GetWorld())>.38f;
    const int32 Favorite=Visitor?(Visitor->bOffer?2:3):bNear?3:Damp?5:bWet?5:bCloth?2:1;
    int32 Task=D.Rhythm.FRand()<.46f?Favorite:D.Rhythm.RandRange(1,5);
    if(Visitor)Task=Favorite;
    // Always incrementing chose identical runs of movements at shared stalls.
    if(Task==D.PreviousTask||Task==D.OlderTask)
    {
        const int32 Skip=D.Rhythm.RandRange(1,4);
        do{Task=1+(Task-1+Skip)%5;}while(Task==D.PreviousTask||Task==D.OlderTask);
    }
    D.OlderTask=D.PreviousTask;D.PreviousTask=D.TradeTask=Task;
    D.TradeSide=D.Rhythm.FRand()<.72f?-D.TradeSide:D.TradeSide;
    D.TradePhase=0;
    D.TradeDuration=D.Rhythm.FRandRange(1.85f,2.94f)*(Task==2?1.15f:Task==4?.84f:1.f);
    if(FParse::Param(FCommandLine::Get(),TEXT("LakeMotionTest")))
        UE_LOG(LogTemp,Display,TEXT("TOWN TRADE %.2f %s task %d seconds %.2f side %.0f"),Rock,*D.Name,Task,D.TradeDuration,D.TradeSide);
}
void ATownsfolk::Tick(float Dt)
{
    Super::Tick(Dt);Dt=FMath::Min(Dt,.1f);
    if(!People.Num())return;
    Rock+=Dt;Fishes();
    static const bool bTraceVisits=FParse::Param(FCommandLine::Get(),TEXT("LakeMotionTest"));
    using EVisit=FDweller::EErrand;
    const APlayerController* PC=GetWorld()->GetFirstPlayerController();const FVector Player=PC&&PC->GetPawn()?PC->GetPawn()->GetActorLocation():Nowhere;
    const ALakeWalker* Caller=PC?Cast<ALakeWalker>(PC->GetPawn()):nullptr;
    const float SinceCall=Caller?float(GetWorld()->GetTimeSeconds()-Caller->LastCall):100.f;
    const auto* MarketDay=Cast<ATownDay>(Over.Get());
    const float SinceSpill=MarketDay?float(GetWorld()->GetTimeSeconds()-MarketDay->ShowerSplashAt):100.f;
    const float Rain=LakeCounterRain(GetWorld());
    int32 Asking=0;Walking=Out=0;for(const FDweller& D:People)Asking+=D.bAsked;
    for(FDweller& D:People)
    {
        const bool bRested=!D.bMoved;D.bMoved=false;
        if(D.StrideBlendLeft>0)D.StrideBlendLeft-=Dt;
        D.bPivoting=false;
        D.bCounter=Spots.IsValidIndex(D.Place)&&Spots[D.Place].bCounter&&!D.bHidden&&!D.Load&&
            !D.bOnWatch&&D.bAtStall&&!Sabbath()&&Hour>=6.6f&&Hour<18.2f;
        if(!D.bCounter||D.bKept||D.Linger>0||D.Way.Num()||D.bAsked||D.Settle<1)
        {
            D.TradeTask=0;D.TradePhase=0;
        }
        // Turn in short weight-bearing steps. The gait cadence and range are
        // stable per person, so a conversation never swivels the whole street.
        const auto StepYaw=[&](float Desired,bool Moving)
        {
            const uint32 Seed=GetTypeHash(D.Name);
            const float Previous=D.Now.Rotator().Yaw;
            if(D.bCounter&&D.CounterBody.IsValid())
            {
                // Keep the supporting sandal still on the same turn model
                // the principal cast uses. No movement while returning goods.
                // A culled mesh skips pose evaluation. A stale grip must
                // never block a walk or a return to the schedule off camera.
                if(D.CounterBody->WasRecentlyRendered(.16f))
                    if(const auto* Idle=Cast<ULakeIdle>(D.CounterBody->GetAnimInstance()))
                        if(Idle->GripPose.Reach>.01f)return Previous;
                auto& P=D.CounterTurn;
                const double Yaw=FMath::DegreesToRadians(double(Previous));
                if(!P.Ready||FMath::Abs(FResidentTurn::Wrap(Yaw-P.Yaw))>.01)P.Reset(Yaw);
                const int Count=P.Count;
                P.Advance(int32(Seed&0x7fffffff),FMath::DegreesToRadians(double(Desired)),Dt,Moving);
                D.bPivoting=P.Length>0||P.Tail>0||FMath::Abs(P.Head)>.03;
                if(bTraceVisits&&P.Count>Count)
                    UE_LOG(LogTemp,Display,TEXT("TOWN PIVOT %.2f %s support %d arc %.3f step %.3f"),Rock,*D.Name,P.Foot,P.Arc,P.Length);
                return float(FMath::RadiansToDegrees(P.Yaw));
            }
            const float Delta=FMath::FindDeltaAngleDegrees(Previous,Desired);
            if(!Moving&&FMath::Abs(Delta)<6+(Seed%5))return Previous;
            const float Phase=Rock*(Moving?11.2f:8.7f)+.073f*(Seed%100);
            const bool bBalancing=D.Load==Water&&D.Way.Num();
            const float Rate=((Moving?235.f:136.f)+(Seed%52))*(bBalancing?.71f:1.f);
            const float Step=Dt*Rate*(.62f+.46f*FMath::Sin(Phase));
            return FMath::FixedTurn(Previous,Desired,Step);
        };
        if(D.bKept||D.Linger>0)
        {
            D.Speed=D.Waits=0;
            if(!D.bKept){D.Linger=FMath::Max(0.f,D.Linger-Dt);Show(D,D.Now);continue;}
            // Speakers attend to one another even if the listener walks behind them.
            D.bOffer=false;D.Elapsed=D.Look=D.Lean=0;
            if(D.Doing==Walks||D.Doing==Stands)Play(D,Stands,.3f);
            const FVector To=(People.IsValidIndex(D.Partner)?People[D.Partner].Now.GetLocation():Player)-D.Now.GetLocation();
            if(D.Doing==Stands)
            {
                // Keep the feet at the board when the buyer is already
                // within a comfortable neck turn. Continue any planted step.
                const float Aim=To.Rotation().Yaw-90;
                const float Present=D.Now.Rotator().Yaw;
                const bool AtBoard=D.bCounter&&D.CounterBody.IsValid()&&D.CounterTurn.Length<=0&&
                    D.CounterTurn.Tail<=0&&FMath::Abs(FMath::FindDeltaAngleDegrees(Present,Aim))<39.f;
                const float Turn=AtBoard?Present:StepYaw(Aim,false);
                Show(D,FTransform(FQuat(FRotator(0,Turn,0)),D.Now.GetLocation(),FVector(D.Size)));
                if(!D.Way.Num()&&D.Errand==EVisit::Home){D.From=D.Now;D.Settle=0;}
            }
            else if(D.Doing==Sits&&Spots[D.Place].Do==Sits&&!D.bAsked)
            {
                const float Center=Spots[D.Place].Yaw-90;
                const float Offset=FMath::FindDeltaAngleDegrees(Center,float(To.Rotation().Yaw)-90);
                Show(D,FTransform(FRotator(0,StepYaw(Center+FMath::Clamp(Offset,-25.f,25.f),false),0),D.Now.GetLocation(),FVector(D.Size)));
                D.From=D.Now;D.Settle=0;
            }
            else Show(D,D.Now);
            continue;
        }
        const int32 Next=D.Day[StopAt(D,Hour)].Spot;const FSpot& Goal0=Spots[Next];if(D.Place<0)D.Place=Next;
        if(Next!=D.Place&&!D.bAsked&&Asking<4)
        {
            const FVector2D Here=D.Way.Num()||D.Errand!=EVisit::Home?ALakeMission::Metres(D.Now.GetLocation()):Spots[D.Place].At;
            if(D.Errand!=EVisit::Home)
            {
                if(bTraceVisits)UE_LOG(LogTemp,Display,TEXT("TOWN VISIT %.2f %s %s schedule"),Rock,*D.House,*D.Name);
                D.Way.Reset();D.Errand=EVisit::Home;
            }
            const int32 Has=Bears(D,D.Place,Next);if(Has!=D.Load){D.Load=Has;if(D.Doing==Walks)D.Doing=-1;}
            D.Place=Next;D.bAsked=true;++Asking;D.bOffer=false;D.Waits=0;
            D.TradeTask=0;D.TradePhase=0;D.bCounter=false;
            D.Finding=Async(EAsyncExecution::ThreadPool,[this,&D,Here,&Goal0]{return Route(D,Here,Goal0);});
        }
        const FSpot& S=Spots[D.Place];
        if(D.Errand==EVisit::Attending)
        {
            D.StudyFor-=Dt;
            if(D.StudyFor>0||D.TradeTask)
            {
                const float Facing0=People.IsValidIndex(D.LastNeighbor)&&!People[D.LastNeighbor].bHidden?
                    float((People[D.LastNeighbor].Now.GetLocation()-D.Now.GetLocation()).Rotation().Yaw)-90:D.StudyYaw;
                if(D.bCounter&&(D.TradeTask||(D.StudyFor>2&&FMath::Abs(FMath::FindDeltaAngleDegrees(float(D.Now.Rotator().Yaw),Facing0))<13)))
                    TradeAtCounter(D,Dt,Player);
                D.bOffer=D.bCounter?(D.TradeTask==3&&D.TradePhase>.15f&&D.TradePhase<.82f):
                    !D.bOnWatch&&(D.bAtStall||D.LastNeighbor>=0)&&D.StudyFor>1&&D.StudyFor<2.75f;
                Play(D,Stands,.43f);
                Show(D,FTransform(FRotator(0,StepYaw(Facing0,false),0),D.Now.GetLocation(),FVector(D.Size)));
                continue;
            }
            D.Way={D.Visit,S.At};D.Step=1;D.Errand=EVisit::Returning;
            D.bOffer=false;D.Waits=0;
        }
        if(D.Errand==EVisit::Home&&!D.bAsked&&!D.Way.Num()&&S.Do==Stands&&D.Settle>=1&&D.Place==Next&&
            !D.bHidden&&!D.bReads&&!D.bTells&&!D.Load&&!D.bOffer&&!D.TradeTask&&Rock>=D.Due&&Hour>=5&&Hour<20&&
            (!D.bCounter||((!D.CounterBody.IsValid()||D.Visitor.Remaining<=0)&&
                FVector::DistSquared2D(Player,D.Now.GetLocation())>196.*196.))&&
            // Let errands already in progress finish. Dry goods and cloth stay under the awnings.
            (!D.bCounter||Rain<.28f+float(GetTypeHash(D.Name)%25)*.01f)&&
            !Sabbath()&&FVector::Dist2D(Player,D.Now.GetLocation())<4200)
        {
            D.Due=Rock+D.Rhythm.FRandRange(4.5f,9.f);
            const bool bFound=VisitNearby(D,S,Player);
            if(!bFound&&D.bCounter)D.TradeDelay=0;
            if(bTraceVisits)UE_LOG(LogTemp,Display,TEXT("TOWN VISIT %.2f %s %s %s at %.2f %.2f distance %.2fm"),
                Rock,*D.House,*D.Name,bFound?TEXT("leave"):TEXT("occupied"),S.At.X,S.At.Y,bFound?FVector2D::Distance(S.At,D.Visit):0.);
        }
        if(D.bAsked&&D.Finding.IsReady())
        {
            const bool bOut=D.Now.GetLocation().Z<-50000;const FVector2D Here=bOut?FVector2D::ZeroVector:ALakeMission::Metres(D.Now.GetLocation());
            D.Way=D.Finding.Get();D.Finding.Reset();D.bAsked=false;D.Step=1;D.Settle=1;
            if(D.Way.Num()<2){D.Way.Reset();Settles(D,S,.4f);if(bOut){D.Settle=1;Show(D,Pose(D,S));}}
            else
            {
                Play(D,Walks,bOut?0:.35f);
                const FVector2D At=bOut?D.Way[0]:Here;if(!bOut)D.Way[0]=Here;
                if(bOut)Show(D,FTransform(FRotator::ZeroRotator,FVector(ALakeMission::Town(At),Paths.Height(At)+1.3f),FVector(D.Size)));
            }
        }
        if(D.Way.Num())
        {
            ++Walking;
            FVector At=D.Now.GetLocation();const FVector2D Goal=ALakeMission::Town(D.Way[D.Step]);const FVector2D Gap(Goal.X-At.X,Goal.Y-At.Y);
            // Yield once, then splice a walkable sidestep into this leg. Never
            // alternate between standing and walking against a blocked doorway.
            const FVector Way(Gap.GetSafeNormal(),0);const FVector To=Player-At;
            const float Ahead=To|Way;
            const FVector Across(-Way.Y,Way.X,0);
            if(Ahead>0&&Ahead<115&&Ahead<Gap.Size()+44&&FMath::Abs(To.Z)<178&&FMath::Abs(To|Across)<60)
            {
                if(D.Waits==0)D.YieldFor=D.Rhythm.FRandRange(.45f,1.08f);
                D.Waits+=Dt;D.Speed=0;Play(D,Stands,.28f);
                if(D.Waits<D.YieldFor)continue;
                D.YieldFor=D.Waits+.6f;
                if(D.Errand==EVisit::Outbound)
                {
                    D.Errand=EVisit::Returning;D.Way={ALakeMission::Metres(At),S.At};D.Step=1;D.Waits=0;
                    continue;
                }
                if(D.Errand==EVisit::Returning)continue;
                // Walk past a short intermediate waypoint if the player is
                // standing on it. Never displace an occupied final destination.
                int32 Resume=D.Step;
                FVector Rejoin=FVector(Goal,At.Z);
                while(FVector::Dist2D(Player,Rejoin)<75&&Resume+1<D.Way.Num())
                    Rejoin=FVector(ALakeMission::Town(D.Way[++Resume]),At.Z);
                if(FVector::Dist2D(Player,Rejoin)<75)continue;
                const bool bLong=FVector::Dist2D(Rejoin,At)>Ahead+175.f;
                if(bLong)
                    Rejoin=At+(Rejoin-At).GetSafeNormal()*(Ahead+175.f);
                for(float Sign:{1.f,-1.f})
                {
                    const FVector Slip=Across*((To|Across)+Sign*((To|Across)>0?-88.f:88.f));
                    const FVector First=At+Slip,Last0=First+Way*(Ahead+80.f);
                    const auto Safe=[&](FVector A,FVector B)
                    {
                        for(int I=1;I<=8;++I)
                        {
                            const FVector Sample=A+(B-A)*(I/8.f);
                            if(FVector::Dist2D(Sample,Player)<63)return false;
                            const FVector2D P=ALakeMission::Metres(Sample);
                            if(!Paths.Open(P)||FMath::Abs(Paths.Height(P)-At.Z)>25)return false;
                        }
                        return true;
                    };
                    if(!Safe(At,First)||!Safe(First,Last0)||!Safe(Last0,Rejoin))continue;
                    D.Step=Resume;
                    if(bLong)D.Way.Insert(ALakeMission::Metres(Rejoin),D.Step);
                    D.Way.Insert(ALakeMission::Metres(Last0),D.Step);
                    D.Way.Insert(ALakeMission::Metres(First),D.Step);
                    D.Waits=0;break;
                }
                continue;
            }
            D.Waits=0;
            Play(D,Walks,.25f);
            const float Desired=Way.Rotation().Yaw-90;
            const float Swing=FMath::Abs(FMath::FindDeltaAngleDegrees(float(D.Now.Rotator().Yaw),Desired));
            const float Braking=D.Step==D.Way.Num()-1?FMath::Clamp(float(Gap.Size())/47.f,.27f,1.f):1.f;
            // A full jar takes a slower first step, and the bearer turns
            // before striding into a sharp corner. Keep speed driving gait.
            const bool bBalance=D.Load==Water;
            const float Corner=1-FMath::SmoothStep(18.f,D.CounterBody.IsValid()?65.f:bBalance?79.f:104.f,Swing);
            const float Response=bBalance&&D.Speed<D.Pace*Braking?166.f:285.f;
            D.Speed=FMath::Min(D.Pace*Corner,FMath::FInterpConstantTo(D.Speed,D.Pace*Braking,Dt,Response));
            const float Cadence=FMath::Max(D.Speed,.08f*D.Pace)/(Natural*D.Size);
            if(FMath::Abs(Cadence-D.Rate)>.035f){D.Rate=Cadence;Limbs[D.Kind]->SetPlayRate(D.Track,0,D.Rate);}
            const float Reach=D.Speed*Dt;
            const FVector2D Moved=Gap.Size()<=Reach?Gap:FVector2D(Way)*Reach;At.X+=Moved.X;At.Y+=Moved.Y;
            const FVector2D Here=ALakeMission::Metres(At);
            float GroundZ=Paths.Open(Here)?Paths.Height(Here)+1.3f:float(At.Z);
            if(D.bCounter&&D.Errand!=EVisit::Home)GroundZ=FMath::Clamp(GroundZ,S.Z-13.f,S.Z+15.f);
            At.Z=FMath::FInterpTo(float(At.Z),GroundZ,Dt,10.f);
            const FQuat Turn(FRotator(0,StepYaw(Desired,true),0));
            Show(D,FTransform(Turn,At,FVector(D.Size)));
            // Use travelled distance so a person waiting for the lane to
            // clear never walks in place audibly. Spread contacts across the
            // stride even for neighbours who set out at the same instant.
            if(!D.bHidden&&Moved.SizeSquared()>0.01&&FVector::DistSquared(Player,At)<880.*880.&&GetWorld()->GetAudioDeviceRaw())
            {
                const float Span=FMath::Clamp(63.f*D.Size*(bBalance?.94f:1.f),46.f,78.f);
                if(D.ToNextSandal<=0)D.ToNextSandal=Span*(.08f+.08f*(GetTypeHash(D.Name)%11));
                D.ToNextSandal-=float(Moved.Size());
                if(D.ToNextSandal<=0)
                {
                    D.ToNextSandal=Span-FMath::Fmod(-D.ToNextSandal,Span);
                    LakeHear(this,At.Z<-4.?TEXT("StepWater"):TEXT("StepDirt"),At,
                        (bBalance?.19f:.15f)*FMath::Clamp(D.Speed/115.f,.24f,1.07f));
                }
            }
            if(Gap.Size()<=Reach+3&&++D.Step>=D.Way.Num())
            {
                D.Way.Reset();
                if(D.Errand==EVisit::Outbound)
                {
                    D.Errand=EVisit::Attending;D.Speed=0;Play(D,Stands,.38f);
                }
                else
                {
                    if(bTraceVisits&&D.Errand==EVisit::Returning)UE_LOG(LogTemp,Display,TEXT("TOWN VISIT %.2f %s %s return"),Rock,*D.House,*D.Name);
                    D.Errand=EVisit::Home;D.Due=Rock+(D.bCounter?D.Rhythm.FRandRange(6.5f,13.5f):D.bOnWatch?D.Rhythm.FRandRange(8.f,19.f):D.Rhythm.FRandRange(15.f,38.f));
                    Settles(D,S,.5f);
                }
            }
        }
        else if(D.bAsked)continue;
        else if(D.Settle<1)
        {
            // Turning to his place, sitting down, or lying down
            D.Settle=FMath::Min(1.f,D.Settle+Dt/(S.Do==Lies?1.3f:.6f));
            FTransform At;At.Blend(D.From,Pose(D,S),FMath::SmoothStep(0.f,1.f,D.Settle));
            if(D.bCounter&&D.CounterBody.IsValid()&&S.Do==Stands)
            {
                // Arrival can require three distinct steps. Do not start a
                // new reach while the hips are still turning toward the stall.
                const float Heading=S.Yaw-90;
                const float Actual=StepYaw(Heading,true);
                At.SetRotation(FRotator(0,Actual,0).Quaternion());
                if(D.CounterTurn.Length>0||FMath::Abs(FMath::FindDeltaAngleDegrees(Actual,Heading))>2.f)
                    D.Settle=FMath::Min(D.Settle,.999f);
            }
            Show(D,At);
        }
        else if(S.Do==Away&&D.Boat>=0)Show(D,Pose(D,S));
        else if(D.bCounter&&S.Do==Stands)
        {
            TradeAtCounter(D,Dt,Player);
            D.bOffer=D.TradeTask==3&&D.TradePhase>.15f&&D.TradePhase<.82f;
            Play(D,Stands,.36f);
            // The upper body does the work. Keep the root planted.
            if(!bRested)Show(D,D.Now),D.bMoved=false;
        }
        else if((S.Do==Stands||S.Do==Sits)&&!D.bHidden&&!D.Load)
        {
            // Feet stay at the authored work station. Survey the street, shift
            // weight or present the wares, then let the arms settle again.
            D.Elapsed+=Dt;
            if(D.Elapsed>=D.Duration)
            {
                const bool bSell=!Sabbath()&&Hour>=6.6f&&Hour<=18.2f&&((Market()&&Pitches.Contains(D.Place))||D.bAtStall);
                int32 Choice=D.Rhythm.RandRange(0,4);
                while(Choice==D.Beat||Choice==D.Prior)Choice=(Choice+1)%5;
                D.Prior=D.Beat;D.Beat=Choice;D.Elapsed=0;
                D.Duration=D.Rhythm.FRandRange(3.1f,6.7f);
                const float TurnMax=D.bOnWatch?28.f:bSell?17.f:12.f;
                D.Look=Choice==0?0:Choice==1?-TurnMax:Choice==2?TurnMax:D.Rhythm.FRandRange(-8.f,8.f);
                D.Lean=Choice==3?(bSell?2.1f:1.1f):D.Rhythm.FRandRange(-.65f,.65f);
                D.Rate=D.Rhythm.FRandRange(.78f,1.17f);
                Limbs[D.Kind]->SetPlayRate(D.Track,0,D.Rate);
            }
            const float Phase=D.Elapsed/D.Duration;
            const float Ease=FMath::SmoothStep(0.f,.22f,Phase)*(1-FMath::SmoothStep(.65f,1.f,Phase));
            D.bOffer=S.Do==Stands&&D.Beat==3&&D.Lean>2&&Phase>.08f&&Phase<.58f;
            Play(D,S.Do,.55f);
            FTransform At=Pose(D,S);
            const float Weight=S.Do==Sits?.48f:1.f;
            float Look=D.Look*Ease;
            // A short turn towards the source, with independent reaction and
            // recovery times. People in dialogue or carrying a load keep working.
            const bool Spill=MarketDay&&SinceSpill>=0&&SinceSpill<4&&SinceSpill<SinceCall;
            if((Spill||(Caller&&SinceCall>=0&&SinceCall<4))&&!D.bKept&&!D.bAsked&&!D.bTells)
            {
                const FVector ToSound=(Spill?MarketDay->ShowerSound:Caller->CallOrigin)-At.GetLocation();
                const float Range=float(ToSound.Size());
                if(Range>45&&Range<1320&&FMath::Abs(ToSound.Z)<250)
                {
                    const uint32 Seed=GetTypeHash(D.Name);
                    const float Local=(Spill?SinceSpill:SinceCall)-.16f-.039f*(Seed%10)-Range/34300.f;
                    const float Hold=1.1f+.12f*((Seed/10)%9);
                    const float Hear=FMath::SmoothStep(0.f,.53f,Local)*(1-FMath::SmoothStep(Hold,Hold+.86f,Local))*(1-FMath::SmoothStep(760.f,1320.f,Range));
                    const float Turn=FMath::Clamp(FMath::FindDeltaAngleDegrees(S.Yaw,float(ToSound.Rotation().Yaw)),-35.f,35.f);
                    Look=FMath::Lerp(Look,Turn,Hear);
                    if(bTraceVisits&&Local>=0&&Local<Dt)UE_LOG(LogTemp,Display,TEXT("TOWN listen %s range=%.0f turn=%.1f"),*D.Name,Range,Turn);
                }
            }
            At.SetRotation(FRotator(0,S.Yaw-90+Look*Weight,D.Lean*Ease*Weight).Quaternion());
            Show(D,At);
        }
        else if(!bRested)Show(D,D.Now),D.bMoved=false;
        Out+=!D.Way.Num()&&S.Do==Away;
    }
    UpdateTraders(Dt,Player);
    UpdateStrideLinen(Player);
    // What they have in their hands. A jar stands on the ground while it is filled.
    TArray<FTransform> Lay[UE_ARRAY_COUNT(Packs)];
    for(FDweller& D:People)if(D.Load&&!D.bHidden)
    {
        const FPack& P=Packs[D.Load-1];
        if(D.Load==Water)
        {
            // Keep both handles lateral. A load cannot rotate independently of its holder.
            const FVector Local=LakeJar::Support(D,*Limbs[D.Kind],JarCradles,Dt,P.At,Hips[D.Kind]);
            // Reuse the existing basket instances. The foot rests on the
            // weave, including when the pair is put down at the well.
            Lay[Baskets].Add(FTransform(FQuat::Identity,Local,LakeJar::TraySize)*D.Now);
            Lay[Water-1].Add(FTransform(FQuat::Identity,Local+FVector(0,0,LakeJar::Mat),LakeJar::Size)*D.Now);
        }
        else Lay[D.Load-1].Add(FTransform(FRotator(0,D.Load==Scroll?90:D.Track*41,0),P.At,FVector(P.Size))*D.Now);
    }
    if(Market())for(const FDweller& D:People)if(!D.bHidden&&!D.Way.Num()&&Pitches.Contains(D.Place))Wares(D,Lay);
    for(int32 K=0;K<Goods.Num();++K)
    {
        UInstancedStaticMeshComponent* C=Goods[K];const TArray<FTransform>& At=Lay[K];
        if(C->GetInstanceCount()!=At.Num()){C->ClearInstances();if(At.Num())C->AddInstances(At,false,true);}
        else if(At.Num())
        {
            // Keep stall stock resident. Only report articles that moved,
            // without rebuilding the primitive's entire proxy every frame.
            bool Dirty=false;
            for(int32 I=0;I<At.Num();++I)
            {
                FTransform Existing;
                if(C->GetInstanceTransform(I,Existing,true)&&Existing.Equals(At[I],.0001))continue;
                Dirty|=C->UpdateInstanceTransform(I,At[I],true,false,true);
            }
            if(Dirty)C->MarkRenderInstancesDirty();
        }
    }
}
void ATownsfolk::Wares(const FDweller& D,TArray<FTransform>* Lay) const
{
    const FSpot& S=Spots[D.Place];const FVector Mid(ALakeMission::Town(S.At),S.Z);const FRotator Turn(0,S.Yaw,0);Lay[Seat0].Add(FTransform(FRotator(0,S.Yaw+7,0),Mid));
    const auto Is=[&](const TCHAR* Trade){return D.Work.Contains(Trade);};
    const int32 Has[3]={Is(TEXT("farmer"))?Figs:Is(TEXT("goat"))?Milk:Is(TEXT("basket"))||Is(TEXT("rope"))?Baskets:Is(TEXT("carpenter"))?Seat0:Pots0,Is(TEXT("farmer"))?Grain:Is(TEXT("goat"))?Curds:Is(TEXT("basket"))||Is(TEXT("rope"))?Baskets:Bowls0,Is(TEXT("farmer"))?Olives:Is(TEXT("goat"))?Milk:Is(TEXT("basket"))?Baskets:Pots0};
    const FVector Row[3]={{74,-52,0},{86,0,0},{72,50,0}};
    for(int32 K=0;K<3;++K)
    {
        FVector P=Mid+Turn.RotateVector(Row[(K+D.Track)%3]);const float Z=Paths.Height(ALakeMission::Metres(P));if(FMath::Abs(Z-S.Z)<45)P.Z=Z;
        Lay[Has[K]].Add(FTransform(FRotator(0,D.Track*57+K*110,0),P));
    }
}
int32 ATownsfolk::Holds(const FDweller& D) const
{
    // What he has by him once he is there.
    return Sabbath()&&D.Rest.Num()?(D.bReads&&Hour>7&&Hour<11&&Spots[D.Place].Do==Stands?Scroll:Nothing):Wells.Contains(D.Place)&&(D.Kind==1||D.Kind==2||D.Size<.85f)?Water:Nothing;
}
void ATownsfolk::Settles(FDweller& D,const FSpot& S,float Blend)
{
    // He has come to where he was going. If the boat has left without him, he is in it all the same.
    D.Speed=D.Waits=D.Elapsed=D.Look=D.Lean=0;D.bOffer=false;D.Duration=D.Rhythm.FRandRange(1.f,4.f);
    D.From=D.Now;D.Settle=0;D.Load=Holds(D);const bool bAway=S.Do==Away;Play(D,bAway?(D.Boat>=0?Sits:Stands):S.Do,Blend);
    if(bAway&&FVector::Dist(Pose(D,S).GetLocation(),D.Now.GetLocation())>700){D.Settle=1;Show(D,Pose(D,S));}
}
bool ATownsfolk::Sees(const FVector& Eye,const FDweller& D) const
{
    const FVector To=D.Now.GetLocation()+D.Now.GetRotation().GetUpVector()*(D.Doing==Sits?115:130)*D.Size;FHitResult Hit;
    return !GetWorld()->LineTraceSingleByChannel(Hit,Eye,To,ECC_Visibility,FCollisionQueryParams(NAME_None,false,GetWorld()->GetFirstPlayerController()?GetWorld()->GetFirstPlayerController()->GetPawn():nullptr))||Hit.Distance>FVector::Dist(Eye,To)-45;
}
const FDweller* ATownsfolk::Facing(const FVector& Eye,const FVector& Way) const
{
    const FDweller* Best=nullptr;float Most=.93f;
    for(const FDweller& D:People)
    {
        if(D.bHidden)continue;
        const FVector To=D.Now.GetLocation()+D.Now.GetRotation().GetUpVector()*(D.Doing==Sits?115:130)*D.Size-Eye;
        if(To.Size()<330&&(To.GetSafeNormal()|Way)>Most&&Sees(Eye,D)){Most=To.GetSafeNormal()|Way;Best=&D;}
    }
    return Best;
}
void ATownsfolk::TryAll()
{
    const double Began=FPlatformTime::Seconds();TArray<FString> Wrong;Wrong.SetNum(People.Num());TArray<int32> Ways;Ways.Init(0,People.Num());TArray<float> Long;Long.Init(0,People.Num());
    ParallelFor(People.Num(),[&](int32 I)
    {
        const FDweller& D=People[I];
        for(const TArray<FDweller::FStop>* Plan:{&D.Week,&D.Eve,&D.Rest,&D.Fair})for(int32 K=0;K<Plan->Num();++K)
        {
            const TArray<FDweller::FStop>& Day=*Plan;const int32 L=(K+1)%Day.Num();const FSpot &A=Spots[Day[K].Spot],&B=Spots[Day[L].Spot];if(&A==&B)continue;
            const TArray<FVector2D> Way=Route(D,A.At,B);float Far=0;for(int32 P=1;P<Way.Num();++P)Far+=FVector2D::Distance(Way[P-1],Way[P]);
            const float Time=FMath::Fmod(Day[(L+1)%Day.Num()].From-Day[L].From+24,24.f)/Pace;++Ways[I];Long[I]+=Far;
            if(!Way.Num())Wrong[I]+=FString::Printf(TEXT(" no way %.1f,%.1f to %.1f,%.1f;"),A.At.X,A.At.Y,B.At.X,B.At.Y);
            else if(Far/D.Pace*100>Time)Wrong[I]+=FString::Printf(TEXT(" %.0f m to %.1f,%.1f takes %.0f s of %.0f;"),Far,B.At.X,B.At.Y,Far/D.Pace*100,Time);
        }
    });
    int32 Sum=0,Bad=0;float Metres=0;for(int32 I=0;I<People.Num();++I){Sum+=Ways[I];Metres+=Long[I];if(!Wrong[I].IsEmpty()){++Bad;UE_LOG(LogTemp,Error,TEXT("TOWN %s:%s"),*People[I].Name,*Wrong[I]);}}
    UE_LOG(LogTemp,Display,TEXT("TOWN tried %d walks, %.0f m in all, in %.1f s; %d people cannot keep to their day"),Sum,Metres,FPlatformTime::Seconds()-Began,Bad);
}
void ATownsfolk::Veil(const TCHAR* Name,bool bOn)
{
    for(FDweller& D:People)if(D.bHidden!=bOn&&D.House+TEXT(" ")+D.Name==Name){D.bHidden=bOn;Show(D,D.Now);if(D.CounterBody.IsValid())D.CounterBody->SetVisibility(!bOn,true);if(D.StrideBody.IsValid())D.StrideBody->SetVisibility(!bOn,true);}
}
void ATownsfolk::Without(const ULakeStory& Story)
{
    // Tamar until she is brought home, those who have died or been taken, and those who have gone off by themselves.
    Gone.Add(TEXT("S1 Tamar"));
    if(Story.Is(TEXT("eleazar_marked"))||!Story.Past.Contains(TEXT("Worth Its Salt")))Gone.Add(TEXT("S1 Eleazar"));
    if(Story.Past.Contains(TEXT("By the Letter of the Law"))&&!Story.Is(TEXT("bb_witness_alive")))Gone.Add(TEXT("X2 Zakkai"));
    for(const FLakeOffer& O:LakeOffers())if(O.Loses&&Story.Past.Contains(O.Mission))O.Loses(Story,Gone);
}
void ATownsfolk::EndPlay(const EEndPlayReason::Type Why)
{
    LakeTraderStream::Rosters.Remove(FObjectKey(this));
    LakeStrideLinen::Towns.Remove(FObjectKey(this));
    for(FDweller& D:People)if(D.Finding.IsValid())D.Finding.Wait();
    Super::EndPlay(Why);
}

// ---- the day ----
void ATownDay::BeginPlay()
{
    Super::BeginPlay();
    if(!SetUp())return;
    Folk=GetWorld()->SpawnActor<ATownsfolk>();if(bAfter)
    {
        // Eleazar keeps out of the town until they have been up to Arbel, and for good if the soldiers know his face.
        const bool bChain=bAuto&&!Story->Lines&&FParse::Param(FCommandLine::Get(),TEXT("LakeChain"));
        if(bChain)
        {
            int32 Where=0;float When=0;
            if(!Story->Recalls(Where,When)||Where!=4)
            {
                UE_LOG(LogTemp,Error,TEXT("NIGHT chain needs a real town save"));
                FPlatformMisc::RequestExit(false);return;
            }
            Story->Lines=0;Story->LastHour=When; // allow the test driver to walk up to the next meeting
            UE_LOG(LogTemp,Display,TEXT("NIGHT chain restored %d missions at %.2f"),Story->Past.Num(),When);
        }
        const TCHAR* Nights=TEXT("No Questions Asked");if(int32 From=0;!bChain&&!Story->Lines&&(FParse::Param(FCommandLine::Get(),TEXT("LakeAsked"))||(FParse::Value(FCommandLine::Get(),TEXT("LakeMission="),From)&&From==7)))Story->Past.Add(TEXT("Worth Its Salt"));
        if(bAuto&&!Story->Lines&&!bChain)Story->Suppose();
        if(!Story->Wake()){Folk->Destroy();Folk=nullptr;return;}
        const bool bRoad=!Story->Past.Contains(TEXT("Worth Its Salt")),bFirst=LakeAct(*Story)==1;Folk->Without(*Story);
        Leads.SetNum(UE_ARRAY_COUNT(Offers));FLakePerson &Brother=Leads[0],&Yair=Leads[1],&Yoezer=Leads[2],&Gidon=Leads[3],&Hanan=Leads[4],&Asks0=Leads[5];
        Tablet=Piece(TEXT("Tablet"),Me->GetEye(),FTransform(FRotator(-24,192,0),FVector(48,15,-17)));Copy=Piece(TEXT("RecordRolled"),Me->GetEye(),FTransform(FRotator(8,62,0),FVector(44,17,-21)));
        for(UStaticMeshComponent* C:{Tablet.Get(),Copy.Get()}){C->SetCastShadow(false);C->SetVisibility(false);}
        if(bFirst&&!Story->Past.Contains(TEXT("Between the Lines"))&&Yair.Make(GetWorld(),TEXT("Clerk"),TEXT("Yair"),false,{TEXT("Sit")}))
        {
            // He eats alone on an upturned basket, looking at the water.
            const FVector Beach=Spot(ABetweenTheLines::Meeting());Folk->Gone.Add(TEXT("W1 Yair"));Yair.Act(TEXT("Sit"));
            Yair.Stand(Beach-FVector(0,0,Stool),(Spot(ABetweenTheLines::Meeting()+FVector2D(2,-9))-Beach).Rotation().Yaw);
            Piece(TEXT("BasketEmpty"),RootComponent,FTransform(FRotator(0,0,180),Beach+FVector(0,0,40),FVector(1.5f)));if(UStaticMeshComponent* Supper=Yair.Wear(TEXT("BasketBread"),TEXT("pelvis"),{0,27,9}))Supper->SetWorldScale3D(FVector(.85f));
        }
        if(bFirst&&bRoad&&Brother.Make(GetWorld(),TEXT("Clerk")))
        {
            Brother.Stand(Ground(AWorthItsSalt::Meeting()*100),45);Brother.Wear(TEXT("Knife"),TEXT("pelvis"),{-15,9,6});
            if(UStaticMeshComponent* Bundle=Brother.Wear(TEXT("Sacks"),TEXT("spine_04"),{0,-17,-8}))Bundle->SetWorldScale3D(FVector(.38f));
        }
        if(bFirst&&!Story->Past.Contains(TEXT("By the Letter of the Law"))&&Yoezer.Make(GetWorld(),TEXT("Clerk"),TEXT("Yoezer"),false,{TEXT("Sit")}))
        {
            // He reads in the shade of his courtyard.
            // The elder is also the synagogue reader. His daily actor is veiled
            // only while the courtyard encounter is actually on stage.
            const FVector2D At=ALetterOfTheLaw::Shade();const FVector Seat=Spot(At);Yoezer.Act(TEXT("Sit"));
            Yoezer.Stand(Seat-FVector(0,0,Stool),(Spot(At+FVector2D(3,-2))-Seat).Rotation().Yaw);Piece(TEXT("Stool"),RootComponent,FTransform(Seat));
            if(UStaticMeshComponent* Scroll=Yoezer.Wear(TEXT("RecordRolled"),TEXT("pelvis"),{0,24,12}))Scroll->SetWorldRotation(FRotator(0,Yoezer.Yaw()+90,0));
        }
        // The smugglers land on nights with no moon, once Menahem has had his say about the tablet, for as long as he still has it.
        const bool bLands=bFirst&&!bRoad&&Keeps()&&!Story->Past.Contains(Nights);Landing.Make(this,*this,bLands);
        if(bLands&&Gidon.Make(GetWorld(),TEXT("Salter"),TEXT("Gidon"))){Gidon.Stand(Ground(ANoQuestionsAsked::Meeting()*100),-150);Landing.Load->SetVisibility(false);Landing.Show(false);}
        // Hanan watches the street from his gate, while Ezra is still hidden in the house.
        if(bFirst&&!Story->Past.Contains(TEXT("Out of Sight"))&&(!Story->Lines||Story->Is(TEXT("ezra_alive")))&&Hanan.Make(GetWorld(),TEXT("Salter"))){Folk->Gone.Add(TEXT("S1 Hanan"));Hanan.Stand(Spot(AOutOfSight::Gate()),(Spot({-40,30})-Spot(AOutOfSight::Gate())).Rotation().Yaw);}
        // Once he has been out on one of the roads, Eleazar waits for him by their father's empty mooring.
        bool bBeen=!Story->Lines&&(FParse::Param(FCommandLine::Get(),TEXT("LakeTaxes"))||FString(FCommandLine::Get()).Contains(TEXT("LakeMission=9")));for(int32 I=0;I<5;++I)bBeen|=Story->Past.Contains(Offers[I].Mission);
        if(bFirst&&bBeen&&!Story->Past.Contains(Offers[5].Mission)&&Asks0.Make(GetWorld(),TEXT("Clerk"),nullptr,false,{TEXT("Sit")}))
        {
            const FVector Seat=Spot(ADeathAndTaxes::Shore());Folk->Gone.Add(TEXT("S1 Eleazar"));Asks0.Act(TEXT("Sit"));Asks0.Wear(TEXT("Knife"),TEXT("pelvis"),{-15,9,6});
            Asks0.Stand(Seat-FVector(0,0,Stool),(Spot(ADeathAndTaxes::Shore()+FVector2D(2,-9))-Seat).Rotation().Yaw);Piece(TEXT("Boulder1"),RootComponent,FTransform(Seat));
        }
        for(int32 I=0;I<Leads.Num();++I)if(bAuto&&Leads[I].Actor.IsValid()&&FParse::Param(FCommandLine::Get(),Offers[I].Test))Tried=I;
        Gathers();
        // Hanan's sleeping place, also used in The Harvest Is Past.
        const FVector Mat=Ground(Bed());MatLocation=Mat;
        Piece(TEXT("MatRed"),RootComponent,FTransform(FRotator(0,(Spot({-26.45,16.04})-Mat).Rotation().Yaw,0),Mat+FVector(0,0,3)));
    }
    Folk->bBoats=true;if(!Folk->Open(*this)){if(bAuto)FPlatformMisc::RequestExit(false);Folk=nullptr;Dark=0;return;}
    for(int32 I=0;I<8;++I)
    {
        UPointLightComponent* L=NewObject<UPointLightComponent>(this);L->SetMobility(EComponentMobility::Movable);L->SetupAttachment(RootComponent);L->SetCastShadows(false);
        L->SetIntensityUnits(ELightUnits::Candelas);L->SetLightColor(FLinearColor(1,.56f,.22f));L->SetAttenuationRadius(900);L->SetIntensity(0);L->RegisterComponent();Lit.Add(L);
        Flames.Add(Card3(TEXT("M_Glow"),16,RootComponent,FVector(0,0,-9000)));Which.Add(-1);
    }
    MakeNight();if(Leads.Num()&&Leads[3].Actor.IsValid()){Moon->SetAtmosphereSunDiskColorScale(FLinearColor::Black);Moon->SetSpecularScale(0);}
    float At=6.4f;FParse::Value(FCommandLine::Get(),TEXT("LakeHour="),At);
    int32 First=Tried;if(FParse::Value(FCommandLine::Get(),TEXT("LakeMission="),First))First=First>=4?First-4:-1;
    if(bAfter)
    {
        At=Story->Lines?7.5f:First==1?18.2f:First==2?14:First==3?22.2f:First==4?18.6f:First==5?18.3f:7.5f;if(Opens>=0)At=Opens;Tasks();
        if(Sought>=0&&!Story->Lines)At=LakeOffers()[Parties[Sought].Offer].Start;
    }
    if(bAuto)Folk->TryAll();
    if(bAfter)
    {
        Story->Count(TEXT("act"),LakeAct(*Story));if(!Story->Number(TEXT("day"))){Story->Count(TEXT("day"),1);if(!Story->Number(TEXT("purse")))Story->Count(TEXT("purse"),Opening()==TEXT("talk")?40:5);if(Opening()==TEXT("talk"))Story->Count(TEXT("fish"),2);}
        if(int32 Set0=0;FParse::Value(FCommandLine::Get(),TEXT("LakeDay="),Set0))Story->Count(TEXT("day"),Set0);else if(Story->LastHour>At+.5f)Rises();
        Story->LastHour=-1;Folk->Turn(Story->Number(TEXT("day")));Last=At;if(const FString J=Opening();!Story->Past.Num()&&ADayJob::Knows(J)){if(bAuto&&!Story->Lines)Story->Suppose();Story->Set(TEXT("job"),J);Leaves=ADayJob::StaticClass();if(!Story->Lines)Story->Pace=bPictures?2.6f:9;}
        bWorked=Story->LastWork==Folk->Date;bAttended=Story->LastReading==Folk->Date;
#if !UE_BUILD_SHIPPING
        {FString TB;if(FParse::Param(FCommandLine::Get(),TEXT("unattended"))&&FString(FCommandLine::Get()).Contains(TEXT("-UserDir="))&&FParse::Value(FCommandLine::Get(),TEXT("LakeTestBasket="),TB)){if(TB.Equals(TEXT("Sold"),ESearchCase::IgnoreCase))Story->FirstBasket=ULakeStory::EBasket::Sold;else if(TB.Equals(TEXT("Shared"),ESearchCase::IgnoreCase))Story->FirstBasket=ULakeStory::EBasket::Shared;int32 TD=-1;if(FParse::Value(FCommandLine::Get(),TEXT("LakeTestBasketDay="),TD))Story->BasketDay=TD;else Story->BasketDay=Folk->Date;}}
#endif
        RollDay();
        SyncBasketProps();
        SyncShowerProps();
        if(Story->Lines)LakeHear(this,TEXT("Done"));
    }
    if(int32 Set0=0;!bAfter&&FParse::Value(FCommandLine::Get(),TEXT("LakeDay="),Set0))Folk->Turn(Set0);
    Folk->Jump(At);Now=Want=SkyAt(Folk->Hour);bHoly=Folk->Sabbath();CardLeft=0;if(!Heading.IsEmpty()){Card=Heading;CardLeft=6;}
    if(bAfter&&LakeBasketSlot::Active(Story)&&!Story->Lines&&Story->Past.IsEmpty()&&
       Story->FirstBasket==ULakeStory::EBasket::None)
    {
        // Place the player in the aisle. Nahum remains on his normal schedule
        // and the offer only goes in the journal if the player accepts it.
        for(const FDweller& D:Folk->People)
        {
            if(D.bHidden||D.Name!=TEXT("Nahum")||D.House!=TEXT("W3")||D.Work!=TEXT("fishmonger"))continue;
            const FVector FacingOut=D.Now.GetRotation().RotateVector(FVector(0,1,0));
            Place(Metres(D.Now.GetLocation()+FacingOut*272),D.Now.GetLocation()+FVector(0,0,130)*D.Size);
            Story->RememberPlace(Me);
            Me->Notice=TEXT("Ask Nahum about work.  E   Speak");Me->NoticeLeft=7;
            UE_LOG(LogTemp,Display,TEXT("BASKET arrival %.0f cm from Nahum"),FVector::Dist2D(Me->GetActorLocation(),D.Now.GetLocation()));
            break;
        }
    }
    if(bAfter)Checkpoint();
    if(!bAuto&&!bAfter)Place(FVector2D(12,24),Spot(FVector2D(40,14))+FVector(0,0,150));
    // -LakeMission=4 to 9 begin beside the man who offers it.
    if(Leads.IsValidIndex(First)&&Leads[First].Actor.IsValid()&&!Story->Lines){if(bAuto)Story->Pace=bAuto&&bPictures&&First>=1?2.6f:9;Place(First==1?ABetweenTheLines::Meeting()+FVector2D(4.5,2.5):First==2?ALetterOfTheLaw::Shade()+FVector2D(4.4,-2.6):First==3?Metres(FVector(166850,53600,0)):First==4?AOutOfSight::Gate()+FVector2D(3.2,2.4):First==5?ADeathAndTaxes::Shore()+FVector2D(4.2,2):Metres(FVector(102450,59060,0)),Leads[First].Feet()+FVector(0,0,First>=1?120:150));}
    // -LakePlay=<key> begins beside whoever offers that one.
    if(Sought>=0&&!Story->Lines){if(bAuto)Story->Pace=bPictures?2.6f:9;const FParty& P=Parties[Sought];const FLakeOffer& O=LakeOffers()[P.Offer];Place(O.bChance?O.At+(O.At-O.Faces).GetSafeNormal()*2.6f:O.At,P.Who.Num()?P.Who[0].Feet()+FVector(0,0,130):Spot(O.Faces)+FVector(0,0,120));}
    LakeTraderStream::Prime(*Folk,*this,Me->GetActorLocation());
}
bool ATownDay::Keeps() const
{
    // Before the story has begun there is nothing to ask it, and he has it.
    const FString Deal=Story->Text(TEXT("nq_choice"));return !Story->Lines||(Story->Is(TEXT("ezra_alive"))&&!Story->Is(TEXT("gave_menahem_tablet"))&&Deal!=TEXT("sold")&&Deal!=TEXT("run"));
}
void ATownDay::Burning(TArray<FVector>& Out) const {for(const auto& F:Flames)if(F&&F->IsVisible())Out.Add(F->GetComponentLocation());}
void ATownDay::Awaits(TArray<FVector>& Out) const
{
    if(!Story)return;
    for(int32 I=0;I<Leads.Num();++I)if(Leads[I].Actor.IsValid()&&(I!=3||Keeps())&&Story->Discovered.Contains(Offers[I].Mission))Out.Add(Leads[I].Feet());
    for(const FParty& P:Parties)if(const FLakeOffer& O=LakeOffers()[P.Offer];!O.bSide&&Story->Discovered.Contains(O.Mission))Out.Add(FVector(Town(O.At),0));
}
void ATownDay::Tasks()
{
    // The night raid has already decided the rescue. The following
    // morning must reflect that decision, even before breakfast begins.
    const bool AfterRaid=Story->Past.Contains(TEXT("One Night Only"));
    const bool Back=Story->Is(TEXT("on_tamar_out"))||
        (Story->Text(TEXT("a2_road"))==TEXT("outlaw")&&Story->Is(TEXT("on_records_burned")));
    Goal=Story->Past.Contains(TEXT("The Harvest Is Past"))?TEXT(""):
         AfterRaid?(Back?TEXT("Join Tamar and the family at home."):TEXT("Go home to your family.")):
         TEXT("Bring Tamar home.");
    if(Leads[0].Actor.IsValid())Goal+=TEXT(" Eleazar waits on the shore road west of town in the mornings.");
    if(Leads[1].Actor.IsValid())Goal+=TEXT(" Yair eats alone on the beach west of the jetties in the evenings.");
    if(Leads[2].Actor.IsValid())Goal+=TEXT(" Yoezer the elder reads in his courtyard in the afternoons.");
    if(Leads[3].Actor.IsValid()&&Keeps())Goal+=TEXT(" Smugglers land at night in the reeds by the river mouth, along the shore east of town.");
    if(Leads[4].Actor.IsValid())Goal+=TEXT(" At dusk your father watches the street from his gate.");
    if(Leads[5].Actor.IsValid())Goal+=TEXT(" In the evenings Eleazar sits by the water at your father's old mooring.");
    for(const FParty& P:Parties)if(!LakeOffers()[P.Offer].bSide)Goal+=FString(TEXT(" "))+LakeOffers()[P.Offer].Goal;
}
void ATownDay::Gathers()
{
    FString Want0;const bool bKey=FParse::Value(FCommandLine::Get(),TEXT("LakePlay="),Want0)&&!Story->Lines;
    const TArray<FLakeOffer>& All=LakeOffers();const int32 Act=LakeAct(*Story);
    for(int32 I=0;I<All.Num();++I)
    {
        const FLakeOffer& O=All[I];const bool bSought=bKey&&Want0==O.Key;if(O.bSide&&!bSought&&Opening()==TEXT("talk"))continue;
        if((!bSought||FParse::Param(FCommandLine::Get(),TEXT("LakeChain")))&&(Story->Past.Contains(O.Mission)||(O.Act&&O.Act!=Act)||!O.Open(*Story)))
        {
            if(bSought){UE_LOG(LogTemp,Error,TEXT("NIGHT chain blocked %s"),O.Mission);FPlatformMisc::RequestExit(false);}
            continue;
        }
        // Keep the candidates across midnight. RollDay chooses today's encounters.
        FParty& P=Parties.AddDefaulted_GetRef();P.Offer=I;if(bSought){Sought=Parties.Num()-1;Makes(P);}
        if(bSought)for(const TCHAR* N:O.Gone)Folk->Gone.Add(N);
    }
}
bool ATownDay::FindFishStall()
{
    if(FishSeller!=INDEX_NONE)return Folk&&Folk->People.IsValidIndex(FishSeller);
    if(!Folk)return false;
    const int32 Seller=Folk->People.IndexOfByPredicate([](const FDweller& D){
        return D.House==TEXT("W3")&&D.Name==TEXT("Nahum")&&D.Work==TEXT("fishmonger");
    });
    if(Seller==INDEX_NONE)return false;
    // The town can move a stop sideways during its clearance pass. Read the
    // resolved work station and centre the props on the real timber counter.
    for(const auto& Stop:Folk->People[Seller].Week)
    {
        if(!Folk->Spots.IsValidIndex(Stop.Spot))continue;
        const auto& S=Folk->Spots[Stop.Spot];
        if(!S.bCounter)continue;
        const FVector Forward=FRotator(0,S.Yaw,0).Vector(),Right(-Forward.Y,Forward.X,0),Foot(Town(S.At),S.Z);
        for(TActorIterator<ALakeTown> It(GetWorld());It;++It)
        {
            TInlineComponentArray<UInstancedStaticMeshComponent*> StallParts(*It);
            for(auto* Part:StallParts)if(Part->GetStaticMesh()&&Part->GetStaticMesh()->GetName()==TEXT("SM_Stall"))
            for(int32 I=0;I<Part->GetInstanceCount();++I)
            {
                FTransform T;if(!Part->GetInstanceTransform(I,T,true))continue;
                const FVector Delta=T.GetLocation()-Foot;
                if((Delta|Forward)<85||(Delta|Forward)>210||FMath::Abs((Delta|Right)+S.Across)>18)continue;
                FishStall=FTransform(FRotator(0,S.Yaw-90,0),T.TransformPosition(FVector(0,0,79.6)));
                FishSeller=Seller;
                ShowerSound=Ground(FVector2D(FishStall.TransformPosition(FVector(50,88,0))))+FVector(0,0,1);
                // A short patch of replacement linen hangs from the front
                // rail even in fine weather. Keep the shaded side behind the
                // fixed fringe. Only this small free end can lift in the gust.
                ShAwning=Piece(TEXT("RugBlue"),RootComponent,FTransform(FRotator::ZeroRotator,FVector(-112,106,207),FVector(.52,.15,.39))*FishStall);
                // Yair's woven material is compiled for ordinary meshes. Use
                // the rug's fallback geometry for this single moving flap.
                ShAwning->SetForceDisableNanite(true);
                if(auto* Linen=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/FirstCatch/Villagers/M_YairLinen.M_YairLinen")))
                    ShAwning->SetMaterial(0,Linen);
                ShAwning->SetCullDistance(4800);
                UE_LOG(LogTemp,Display,TEXT("SHOWER counter %s yaw %.1f"),*FishStall.GetLocation().ToString(),S.Yaw);
                return true;
            }
        }
    }
    return false;
}
void ATownDay::SyncBasketProps()
{
    for(auto& C:BasketProps)if(C.IsValid())C->DestroyComponent();
    BasketProps.Reset();
    if(!Story||!Folk||Story->BasketDay<1||Folk->Date-Story->BasketDay>1)return;
    const bool NextDay=Folk->Date>Story->BasketDay;
    if(Story->FirstBasket==ULakeStory::EBasket::Sold&&FindFishStall())
    {
        if(bShowerActive||Story->ShowerDay==Folk->Date)return; // Only one basket on this board.
        const auto Set=[&](const TCHAR* Name,FVector P,float Yaw,float Size){
            BasketProps.Add(Piece(Name,RootComponent,FTransform(FRotator(0,Yaw,0),P,FVector(Size))*FishStall));
        };
        Set(NextDay?TEXT("BasketEmpty"):TEXT("BasketFish"),FVector(-44,29,0),16,.79f);
        Set(TEXT("FishBig"),FVector(33,30,0),-7,1.f);
        if(!NextDay)Set(TEXT("FishSmall"),FVector(29,42,0),7,.96f);
        UE_LOG(LogTemp,Display,TEXT("BASKET props_sold day=%d cured=%d"),Folk->Date,int(NextDay));
    }
    else if(Story->FirstBasket==ULakeStory::EBasket::Shared)
    {
        // Keep the narrow route from the mat to the street free. The full-size
        // drying rack is an outdoor tool and used to span the entire doorway.
        const FVector Meal=MatLocation+FVector(103,-54,3);
        const auto Set=[&](const TCHAR* Name,FVector P,float Yaw,float Size){
            BasketProps.Add(Piece(Name,RootComponent,FTransform(FRotator(0,Yaw,0),Meal+P,FVector(Size))));
        };
        Set(NextDay?TEXT("BasketEmpty"):TEXT("BasketFish"),FVector::ZeroVector,5,.9f);
        Set(TEXT("BowlFull"),FVector(33,12,0),-25,.92f);
        Set(TEXT("BowlFull"),FVector(14,39,0),14,1.f);
        if(NextDay)Set(TEXT("BowlFull"),FVector(-14,33,0),58,.8f);
        UE_LOG(LogTemp,Display,TEXT("BASKET props_shared day=%d breakfast=%d"),Folk->Date,int(NextDay));
    }
}
// Local Y points toward the customer. The board ends at 55 cm.
// Nothing touches the other lane. Reload the exact pose in which the goods settled.
void ATownDay::SyncShowerProps()
{
    bPackedShower=false;
    for(auto* C:{ShBasket.Get(),ShFishA.Get(),ShFishB.Get()})if(C)C->DestroyComponent();
    if(auto* A=ShAwning.Get())A->SetRelativeRotation(FishStall.GetRotation());
    if(ShSpill.IsValid())ShSpill->DestroyComponent();
    ShBasket=ShFishA=ShFishB=nullptr;ShSpill=nullptr;
    if(!Story||!Folk)return;
    if(Story->MarketShower==ULakeStory::EShower::None)
    {
        if((Folk->Date%10==8||LakeCounterRain(GetWorld())>=.4f)&&FindFishStall()&&!BasketProps.Num())
        {
            ShBasket=Piece(TEXT("BasketFish"),RootComponent,LakeSpill::Basket(0)*FishStall);
            ShFishA=Piece(TEXT("FishBig"),RootComponent,LakeSpill::Fish(0)*FishStall);
        }
        return;
    }
    if(Story->ShowerDay!=Folk->Date||!FindFishStall())return;
    const bool Helped=Story->MarketShower==ULakeStory::EShower::Helped;
    if(!Helped)
    {
        // Leave by the usual route home and miss the afternoon shift.
        // Only change the active copy of the schedule. Turn rebuilds tomorrow.
        FDweller& D=Folk->People[FishSeller];
        D.bLostAfternoon=true;
        D.Day.RemoveAll([this](const FDweller::FStop& Stop){
            return Stop.From>=14.f&&Stop.From<17.f&&Folk->Spots.IsValidIndex(Stop.Spot)&&Folk->Spots[Stop.Spot].bCounter;
        });
        for(auto& Stop:D.Day)if(Stop.From>12.f&&Stop.From<14.f){Stop.From=12.f;break;}
        UE_LOG(LogTemp,Display,TEXT("SQUALL Nahum closes at noon day=%d"),Folk->Date);
    }
    ShBasket=Piece(TEXT("BasketFish"),RootComponent,LakeSpill::Basket(Helped&&!Story->bCaughtFish?.25f:1.f)*FishStall);
    if(Helped)ShFishA=Piece(TEXT("FishBig"),RootComponent,LakeSpill::Fish(Story->bCaughtFish?.28f:0.f)*FishStall);
    else ShFishA=Piece(TEXT("FishBig"),RootComponent,FTransform(FishStall.GetRotation()*FRotator(0,38,0).Quaternion(),ShowerSound));
    UE_LOG(LogTemp,Display,TEXT("SHOWER persisted_props %s day=%d"),Helped?TEXT("helped"):TEXT("ignored"),Folk->Date);
}
bool ATownDay::TickMarketShower(float Dt,const FHands& H)
{
    if(!Story||!Me||!Folk)return false;
    if(!bPackedShower&&Story->MarketShower==ULakeStory::EShower::Ignored&&Story->ShowerDay==Folk->Date&&Folk->Hour>=12.f)
    {
        bPackedShower=true;
        for(auto* C:{ShBasket.Get(),ShFishA.Get()})if(C)C->DestroyComponent();
        ShBasket=nullptr;ShFishA=nullptr;
    }
    if(Story->MarketShower!=ULakeStory::EShower::None&&ShowerTime>=0)return false;
    // First the basket drifts to the lip. A second gust reaches the loose
    // fish only after the basket has stopped. Support the hand all the way
    // through the push, and keep the unhandled item where it came to rest.
    const auto MoveGoods=[&](float Time,float Return)
    {
        const bool Saved=Story->MarketShower==ULakeStory::EShower::Helped;
        const float Drift=LakeSpill::Drift(Time);
        const float Slide=LakeSpill::Slide(Time);
        if(auto* B=ShBasket.Get())
            B->SetRelativeTransform(LakeSpill::Basket(FMath::Lerp(Drift,.25f,Story->bCaughtFish?0.f:Return))*FishStall);
        if(auto* F=ShFishA.Get())
        {
            FTransform Fish=LakeSpill::Fish(FMath::Lerp(Slide,.28f,Story->bCaughtFish?Return:0.f))*FishStall;
            if(!Saved&&Time>5.8f)
            {
                const double Drop=FMath::Clamp((Time-5.8)/.43,0.,1.);
                const FVector Edge=Fish.GetLocation(),End=ShowerSound;
                Fish.SetLocation(Edge+(End-Edge)*FVector(Drop,Drop,Drop*Drop));
                Fish.SetRotation(FQuat::Slerp(Fish.GetRotation(),(FishStall.GetRotation()*FRotator(0,38,0).Quaternion()),Drop));
            }
            F->SetRelativeTransform(Fish);
        }
    };
    const auto MoveFringe=[&](float Gust,float WindTime)
    {
        if(auto* A=ShAwning.Get())A->SetRelativeRotation((FTransform(FRotator(0,0,-Gust*(26.f+4.f*FMath::Sin(WindTime*8))),FVector::ZeroVector)*FishStall).Rotator());
        if(auto* C=ShSpill.Get())
        {
            C->SetVisibility(Gust>.08f);
            if(auto* M=Cast<UMaterialInstanceDynamic>(C->GetMaterial(0)))M->SetScalarParameterValue(TEXT("Amount"),3.5f*Gust);
        }
    };
    if(Story->MarketShower==ULakeStory::EShower::Helped)
    {
        ShowerTime=FMath::Min(0.f,ShowerTime+Dt);
        const float Elapsed=LakeRescue::RecoverySeconds+ShowerTime;
        MoveGoods(ShowerWarm,LakeRescue::ReturnAt(Elapsed));
        if(Elapsed>=.58f&&Elapsed-Dt<.58f)
        {
            const auto* Item=Story->bCaughtFish?ShFishA.Get():ShBasket.Get();
            LakeHear(this,TEXT("Take"),Item?Item->GetComponentLocation():FishStall.GetLocation(),.23f);
            if(!Speech&&Folk->People.IsValidIndex(FishSeller)&&FVector::Dist2D(Me->GetActorLocation(),FishStall.GetLocation())<500.)
            {
                Me->Notice=Story->bCaughtFish?TEXT("Nahum: Quick hands!"):TEXT("Nahum: Steady. That's it.");
                Me->NoticeLeft=1.15f;
                LakeVoices::Say(this,Folk->People[FishSeller],Me->Notice);
            }
        }
        if(ShSpill.IsValid())
        {
            const float AtHelp=FMath::SmoothStep(0.f,.55f,ShowerWarm)*(1.f-FMath::SmoothStep(1.4f,4.f,ShowerWarm));
            MoveFringe(AtHelp*(1.f-FMath::SmoothStep(0.f,.68f,Elapsed)),ShowerWarm+Elapsed);
            if(Elapsed>=.68f){ShSpill->DestroyComponent();ShSpill=nullptr;}
        }
        if(!Speech&&!bOffered&&!Abroad&&Folk->People.IsValidIndex(FishSeller)&&
           Folk->Facing(Me->GetEye()->GetComponentLocation(),Me->GetControlRotation().Vector())==&Folk->People[FishSeller])
        {Prompt.Reset();return true;}
        return false;
    }
    static const bool Test=
#if !UE_BUILD_SHIPPING
        FParse::Param(FCommandLine::Get(),TEXT("unattended"))&&FString(FCommandLine::Get()).Contains(TEXT("-UserDir="))&&
        FParse::Param(FCommandLine::Get(),TEXT("LakeMarketShower"));
#else
        false;
#endif
    if(!bShowerActive)
    {
        if(Abroad||Speech||bOffered||Folk->Sabbath()||Folk->Hour<6.82f||Folk->Hour>11.5f||
           (!Test&&LakeCounterRain(GetWorld())<.4f)||In<.9f)return false;
        ShowerWarm-=Dt;if(ShowerWarm>0)return false;
        ShowerWarm=.28f;
        if(!FindFishStall())
        {
            if(Test)UE_LOG(LogTemp,Warning,TEXT("SHOWER no market counter"));
            return false;
        }
        FDweller& Seller=Folk->People[FishSeller];
        if(Seller.bHidden||Seller.bKept||!Seller.bCounter||Seller.Way.Num()||Seller.Errand!=FDweller::EErrand::Home||
           FVector::Dist2D(Seller.Now.GetLocation(),FishStall.GetLocation())>239||
           FVector::Dist2D(Me->GetActorLocation(),FishStall.GetLocation())>880||
           !Folk->Sees(Me->GetEye()->GetComponentLocation(),Seller))return false;
        bShowerActive=true;ShowerTime=0.f;bShowerBirds=false;bShowerDonkey=false;
        // Finish this job before starting a discretionary visit across the aisle.
        Seller.Due=FMath::Max(Seller.Due,Clock+8.25f);
        Story->ShowerDay=Folk->Date;
        Checkpoint();
        SyncBasketProps();
        if(!ShBasket.IsValid())ShBasket=Piece(TEXT("BasketFish"),RootComponent,LakeSpill::Basket(0)*FishStall);
        if(!ShFishA.IsValid())ShFishA=Piece(TEXT("FishBig"),RootComponent,LakeSpill::Fish(0)*FishStall);
        FLakeSheet Stream;
        const FVector Top=FishStall.TransformPosition(FVector(-115,119,179));
        const FVector Bottom=Ground(FVector2D(FishStall.TransformPosition(FVector(-105,167,0))));
        // Three staggered strands share a single draw. Gravity accelerates
        // the runoff so the ribbons break up and arc away from the timber.
        for(int32 Strand=0;Strand<3;++Strand)
        for(int32 I=0;I<=10;++I)
        {
            const float V=I/10.f;
            const FVector P=FMath::Lerp(Top,Bottom,double(V))+FVector(0,0,168*V*(1-V))+
                FishStall.TransformVector(FVector((Strand-1)*(2+5*V),Strand*2.+V*(Strand-1)*9,0));
            const FVector Width=FishStall.GetUnitAxis(EAxis::X)*(5.+4*V);
            const float U=.41f*Strand;
            const int32 B=Stream.Add(P-Width,U,V*(1.5f+.23f*Strand));
            Stream.Add(P+Width,U+.20f,V*(1.5f+.23f*Strand));
            if(I)Stream.Quad(B-2,B-1,B+1,B);
        }
        ShSpill=Sheet(Stream,TEXT("M_Rain"),RootComponent);
        ShSpill->SetVisibility(false);
        UE_LOG(LogTemp,Display,TEXT("SHOWER onset rain=%.2f test=%d range=%.1f"),LakeCounterRain(GetWorld()),int(Test),FVector::Dist2D(Me->GetActorLocation(),FishStall.GetLocation()));
    }
    ShowerTime+=Dt;
    const float T=ShowerTime;
    if(!bShowerBirds&&T>=.35f)
    {
        bShowerBirds=true;ShowerSplashAt=GetWorld()->GetTimeSeconds();
        LakeHear(this,TEXT("StepWater"),FishStall.TransformPosition(FVector(-108,155,-70)),.72f);
    }
    if(!bShowerDonkey&&T>=.85f)
    {
        bShowerDonkey=true;
        if(Me->Mount&&Me->Mount->Root.IsValid())
        {
            const FVector Feet=Me->Mount->Root->GetComponentLocation();
            if(FVector::Dist2D(Feet,FishStall.GetLocation())<850)
            {
                Me->Mount->HeadDown=0;LakeHear(this,TEXT("Donkey"),Feet+FVector(0,0,112),.47f);
            }
        }
    }
    FDweller& Seller=Folk->People[FishSeller];
    Seller.TradeDelay=FMath::Max(Seller.TradeDelay,2.2f);
    const float Gust=FMath::SmoothStep(0.f,.55f,T)*(1.f-FMath::SmoothStep(1.4f,4.f,T));
    MoveFringe(Gust,T);
    MoveGoods(T,0);
    const FVector To=FishStall.GetLocation()-Me->GetActorLocation();
    const FVector Customer=FishStall.InverseTransformPosition(Me->GetActorLocation());
    const bool Reach=!Me->bRiding&&!Speech&&!bOffered&&!Abroad&&To.Size2D()<163&&Customer.Y>52.&&
        FMath::Abs(Customer.X-(T>=4.45f?52.:14.))<105.&&FMath::Abs(To.Z)<110&&
        (To.GetSafeNormal2D()|Me->GetControlRotation().Vector().GetSafeNormal2D())>.21&&Folk->Sees(Me->GetEye()->GetComponentLocation(),Seller);
    if(Test&&T>=3.f&&T-Dt<3.f)
        UE_LOG(LogTemp,Display,TEXT("SHOWER range=%.0f z=%.0f face=%.2f speech=%d offered=%d reach=%d"),To.Size2D(),To.Z,
            To.GetSafeNormal2D()|Me->GetControlRotation().Vector().GetSafeNormal2D(),int(Speech),int(bOffered),int(Reach));
    const bool Catch=T>=4.45f;
    if(Reach&&T<5.8f)Prompt=Catch?TEXT("E   Catch the slipping fish"):TEXT("E   Steady Nahum's basket");
    const bool AutoTap=Test&&((FParse::Param(FCommandLine::Get(),TEXT("LakeShowerHelp"))&&T>=3)||
                            (FParse::Param(FCommandLine::Get(),TEXT("LakeShowerCatch"))&&T>=5));
    const bool Helped=Reach&&(H.bUse||AutoTap)&&T<5.8f;
    if(Helped||T>=6.23f)
    {
        bShowerActive=false;Story->MarketShower=Helped?ULakeStory::EShower::Helped:ULakeStory::EShower::Ignored;
        Story->bCaughtFish=Helped&&Catch;Story->ShowerDay=Folk->Date;
        Story->Journal.AddUnique(Helped?TEXT("The squall. Saved Nahum's catch."):TEXT("The squall. Nahum lost his salt."));
        if(Helped){ShowerWarm=T;ShowerTime=-LakeRescue::RecoverySeconds;Prompt.Reset();Calm=5;}
        else {LakeHear(this,TEXT("StepWater"),ShowerSound,.43f);SyncShowerProps();}
        if(!Helped&&!Speech&&To.Size2D()<660)
        {
            Prompt.Reset();Me->Notice=TEXT("Nahum: A little sand. I'll wash it off.");
            Me->NoticeLeft=3.f;Calm=5;
            if(Folk->People.IsValidIndex(FishSeller))LakeVoices::Say(this,Folk->People[FishSeller],Me->Notice);
        }
        Checkpoint();
        UE_LOG(LogTemp,Display,TEXT("SHOWER resolved %s caught=%d t=%.2f"),Helped?TEXT("helped"):TEXT("ignored"),int(Story->bCaughtFish),T);
    }
    return Reach||Helped;
}
void ATownDay::RollDay()
{
    for(FParty& P:Parties)
    {
        const FLakeOffer& O=LakeOffers()[P.Offer];
        const uint32 Seed=GetTypeHash(FString(O.Key))+uint32(Folk->Date)*7919u;
        P.bToday=!O.bChance||FRandomStream(int32(Seed)).FRand()<=.42f;
    }
}
void ATownDay::Checkpoint()
{
    if(!bAfter||!Story||!Me||!Folk||IsActorBeingDestroyed())return;
    if(!bAuto&&!Me->bSwims&&Me->GetActorEnableCollision()&&Me->GetCharacterMovement()->IsMovingOnGround())
        Story->RememberPlace(Me);
    if(!Story->Saves(4,Folk->Hour)){Me->Notice=TEXT("Could not save progress");Me->NoticeLeft=6;}
    SaveIn=20.f;
}
void ATownDay::Makes(FParty& P)
{
    const FLakeOffer& O=LakeOffers()[P.Offer];P.bMade=true;
    for(const FLakeOffer::FOther& W:O.There)
    {
        FLakePerson& M=P.Who.AddDefaulted_GetRef();TArray<const TCHAR*> More;if(W.bSits)More.Add(TEXT("Sit"));
        if(!M.Make(GetWorld(),W.Body,W.Dress,false,MoveTemp(More))){P.Who.Pop();continue;}
        const FVector2D At=O.At+W.By;const FVector Foot=Spot(At);const float Yaw=(Spot(FVector2D::Distance(O.Faces,At)<.6f?O.At:O.Faces)-Foot).Rotation().Yaw;M.Actor->SetActorScale3D(FVector(W.Size));
        if(W.bSits){M.Act(TEXT("Sit"));M.Stand(Foot+FVector(0,0,-Stool*W.Size),Yaw);UStaticMeshComponent* C=Piece(TEXT("Stool"),RootComponent,FTransform(FRotator::ZeroRotator,Foot,FVector(W.Size)));P.Things.Add(C);}
        else M.Stand(Foot,Yaw);
    }
    for(const FLakeOffer::FBit& B:O.Bits){const FVector Foot=Spot(O.At+B.By);P.Things.Add(Piece(B.Piece,RootComponent,FTransform(FRotator(0,(Spot(O.At+B.Faces)-Foot).Rotation().Yaw,0),Foot+FVector(0,0,B.Up),FVector(B.Size))));}
    if(O.Donkey&&!P.Donkey.Root.IsValid())
    {
        LakeSteed(P.Donkey,this,true);const FVector2D At=O.At+O.Beast;P.Donkey.Root->SetWorldLocationAndRotation(Spot(At),FRotator(0,(Spot(O.Faces)-Spot(At)).Rotation().Yaw,0));Piece(O.Donkey,P.Donkey.Root.Get(),FTransform::Identity);
    }
}
void ATownDay::Lets(FParty& P)
{
    for(FLakePerson& W:P.Who)if(W.Actor.IsValid())W.Actor->Destroy();for(auto& C:P.Things)if(C.IsValid())C->DestroyComponent();P.Who.Reset();P.Things.Reset();P.bMade=false;
}
bool ATownDay::Called(float Dt)
{
    // Those who wait with a mission. Walking up and saying yes begins it; their first words are the mission's own.
    const FVector At=Me->GetActorLocation();
    // Mission leads come before errands. Claim people by household name, and
    // shared meeting spots too (Yose outside town has no household entry).
    const int32 Focus=Led>=0?Led:Sought;
    TArray<int32,TInlineAllocator<64>> Present;
    const auto& All=LakeOffers();
    for(int32 K=-1;K<Parties.Num();++K)
    {
        if(K<0){if(Focus>=0)Present.Add(Focus);continue;}
        if(K==Focus||!Parties[K].bToday)continue;
        const FLakeOffer& O=All[Parties[K].Offer];const float H=Folk->Hour;
        // The Act 2 offer must not take the reader away during Sabbath services.
        if(Folk->Sabbath()&&!FCString::Strcmp(O.Key,TEXT("two")))continue;
        if(!(O.From<O.To?H>O.From&&H<O.To:H>O.From||H<O.To))continue;
        bool bTaken=false;
        for(const int32 Other:Present)
        {
            const FLakeOffer& Q=All[Parties[Other].Offer];
            if(Q.At.Equals(O.At,.1)){bTaken=true;break;}
            for(const TCHAR* N:O.Gone)
                if(Q.Gone.ContainsByPredicate([N](const TCHAR* X){return !FCString::Strcmp(X,N);})){bTaken=true;break;}
            if(bTaken)break;
        }
        if(!bTaken)Present.Add(K);
    }
    for(int32 I=0;I<Parties.Num();++I)
    {
        FParty& P=Parties[I];const FLakeOffer& O=All[P.Offer];
        const bool bThere=Present.Contains(I);
        if(bThere!=P.bVeils){P.bVeils=bThere;for(const TCHAR* N:O.Gone){bool bElse=false;for(const FParty& Q:Parties)bElse|=&Q!=&P&&Q.bVeils&&LakeOffers()[Q.Offer].Gone.ContainsByPredicate([N](const TCHAR* X){return !FCString::Strcmp(X,N);});Folk->Veil(N,bThere||bElse);}}
        // They are made when he comes near, and let go when he is far off again.
        const float Off0=FVector2D::Distance(O.At,Metres(At));if(!P.bMade){if(!bThere||Off0>130)continue;Makes(P);}else if(Off0>190&&Led!=I){Lets(P);if(P.Donkey.Root.IsValid())P.Donkey.Root->SetVisibility(false,true);continue;}
        for(FLakePerson& W:P.Who)W.Hide(!bThere);if(P.Donkey.Root.IsValid()){P.Donkey.Root->SetVisibility(bThere,true);if(bThere)P.Donkey.Gait(Dt,Clock+I,.80f);}for(auto& C:P.Things)if(C.IsValid())C->SetVisibility(bThere);
        if(!bThere)continue;
        const FVector To=P.Who.Num()?P.Who[0].Feet():Spot(O.At),Eyed=P.Who.Num()?To:Spot(O.Faces);const float Far=FVector::Dist2D(To,At);
        // These two encounters have one speaker, one line and no set
        // change. Keep the original actor, crowd, clock, lens and controls.
        const bool Reminder=!bAuto&&O.bChance&&P.Who.Num()==1&&
            (!FCString::Strcmp(O.Key,TEXT("days"))||!FCString::Strcmp(O.Key,TEXT("weather")));
        if(Reminder&&Story->Past.Contains(O.Mission))
        {
            FLakePerson& W=P.Who[0];
            const FVector2D Ahead=(O.Faces-O.At).GetSafeNormal();
            const FVector2D Across(-Ahead.Y,Ahead.X);
            const FVector2D Rel=Metres(At)-O.At;
            // If the player is in his path, pass on the open side. Once
            // chosen, keep the mark rather than weaving after every input.
            if(Off0>24.f){P.bToday=false;continue;}
            const FVector2D Exit=O.At+Ahead*15.;
            if(W.Bound.X>1.e8&&FMath::Abs(Rel|Across)<1.1&&(Rel|Ahead)>0.&&(Rel|Ahead)<4.)
                W.Travel(*this,Folk->Paths,O.At+Ahead*4.7+Across*((Rel|Across)>0.?-1.55:1.55),112.f,Dt);
            else
            {
                const bool Passing=FVector2D::Distance(W.Bound,Exit)>.8&&W.Bound.X<1.e8&&
                    FVector2D::Distance(Metres(W.Feet()),W.Bound)>.45;
                if(Far<79.f&&((Metres(At)-Metres(W.Feet()))|Ahead)>.15)
                    {W.Act(TEXT("Idle"));W.Face(At,Dt);}
                else W.Travel(*this,Folk->Paths,Passing?W.Bound:Exit,120.f,Dt);
            }
            continue;
        }
        if(Far<900)for(FLakePerson& W:P.Who)if(W.Doing!=TEXT("Sit"))W.Face(At,Dt);
        if(Sought==I)
        {
            if(Far>260)Me->AddMovementInput((To-At).GetSafeNormal2D());Look(Eyed+FVector(0,0,130));
            if(In>90&&Led<0){UE_LOG(LogTemp,Error,TEXT("NIGHT stuck at the meeting, %.0f cm away"),Far);FPlatformMisc::RequestExit(false);In=-1e6;}
        }
        if(Led!=I)
        {
            if(Led>=0||Asked>=0||Far>340||(!bAuto&&(bOffered||Speech||bBed||Until>=0||Leaves)))continue;
            bOffered=true;
            if(Sought!=I&&Folk->Sabbath()&&Rests(O)){Prompt=O.To>18.4f?TEXT("Not on the Sabbath. Come back after sundown"):TEXT("Not on the Sabbath. Come back tomorrow");continue;}
            const bool bAsk=O.bSide&&!O.bChance&&!Story->Heard.Contains(O.Key)&&!bAuto;
            Prompt=bAsk?FString(TEXT("E   Ask about the errand")):O.Ask?FString::Printf(TEXT("E   %s"),O.Ask):FString::Printf(TEXT("Start \"%s\"?     E   Yes"),O.Mission);
            if(Sought!=I&&!Read(Dt).bUse)continue;
            Story->Discovered.Add(O.Mission);
            if(O.bSide&&!O.bChance)Story->Heard.AddUnique(O.Key);
            if(bAsk){Me->Notice=O.Goal;Me->NoticeLeft=6;Checkpoint();continue;}
            if(Sought==I&&In<3)continue;if(bPictures&&Sought==I)Shot(TEXT("Meeting"));Led=I;Until=-1;
            if(Reminder)
            {
                Story->Voices.Reset();Story->Count(TEXT("bt_line"),!FCString::Strcmp(O.Key,TEXT("weather"))?1:0);
                Story->Set(TEXT("errand"),O.Key);
                P.Who[0].Speaker(TEXT("ishmael"));
                if(!Story->Begin(TEXT("bt_reminder"),{})){Led=-1;continue;}
                UE_LOG(LogTemp,Display,TEXT("TOWN reminder started in place %s"),O.Key);
                Story->Tick(Dt,false);Prompt.Reset();continue;
            }
        }
        if(Reminder)
        {
            bOffered=true;Prompt.Reset();Coin.Reset();
            Story->Tick(Dt,Read(Dt).bNext);
            if(Story->bOver&&Story->Words.IsEmpty())
            {
                Led=-1;Story->Past.Add(O.Mission);Calm=FMath::Max(Calm,8.f);
                Hum=FMath::Max(Hum,5.f);Checkpoint();
                UE_LOG(LogTemp,Display,TEXT("TOWN reminder completed in place %s, range %.1f"),O.Key,Far);
            }
            continue;
        }
        Prompt.Reset();Fade=1;Dark=FMath::FInterpConstantTo(Dark,1,Dt,1.4f);if(Dark<.999f)continue;
        if(O.bSide)Story->Set(TEXT("errand"),O.Key);ALakeErrand::Hour0=O.bChance&&Sought!=I?Folk->Hour:-1;Into(O.Kind());return false;
    }
    return true;
}
void ATownDay::Dismiss()
{
    if(!bAuto)Checkpoint();
    Me->Burden=1;
    for(FLakePerson& W:Leads)if(W.Actor.IsValid())W.Actor->Destroy();
    for(FParty& Q:Parties)Lets(Q);
    Landing.Leave();for(UStaticMeshComponent* C:{Tablet.Get(),Copy.Get()})if(C)C->DestroyComponent();Me->bSeated=false;Story->LastHour=Folk->Hour;Folk->Destroy();if(Abroad)Abroad->Destroy();Story->Voices.Reset();
}
void ATownDay::Into(UClass* Kind)
{
    Dismiss();
    ALakeScene* Next=GetWorld()->SpawnActorDeferred<ALakeScene>(Kind,FTransform::Identity);Next->Story=Story;Next->FinishSpawning(FTransform::Identity);Destroy();
}
void ATownDay::Lights(float Dt)
{
    // The lamps nearest the player are real lights.
    // On the eve of the Sabbath they are lit before the sun goes down.
    const float H=Folk->Hour,Early=Folk->Date%7==6?1.5f:0,Burn=FMath::Max(FMath::SmoothStep(17.6f-Early,18.8f-Early,H)*(1-FMath::SmoothStep(21.6f,22.4f,H)),FMath::SmoothStep(4.6f,5.f,H)*(1-FMath::SmoothStep(5.8f,6.3f,H)));
    const FVector From=Me->GetEye()->GetComponentLocation();
    if((Search-=Dt)<0&&Burn>0)
    {
        Search=.5f;const TArray<FVector>& Oil=Around().Lamps;TArray<int32> Near;for(int32 I=0;I<Oil.Num();++I)Near.Add(I);
        Near.Sort([&](int32 A,int32 B){return FVector::DistSquared(Oil[A],From)<FVector::DistSquared(Oil[B],From);});Near.SetNum(FMath::Min(Near.Num(),Lit.Num()));
        for(int32 I=0;I<Lit.Num();++I)if(!Near.Contains(Which[I]))Which[I]=-1;else Near.Remove(Which[I]);
        for(int32 I=0;I<Lit.Num();++I)if(Which[I]<0&&Near.Num()){Which[I]=Near.Pop();Lit[I]->SetWorldLocation(Oil[Which[I]]+FVector(0,0,12));Flames[I]->SetWorldLocation(Oil[Which[I]]);}
    }
    for(int32 I=0;I<Lit.Num();++I)
    {
        Lit[I]->SetVisibility(Burn>.01f);Flames[I]->SetVisibility(Burn>.01f);if(Burn<=.01f)continue;
        Lit[I]->SetIntensity(7*Burn*(.9f+.1f*FMath::Sin(Clock*(7+I))*FMath::Sin(Clock*3.1f+I)));Flames[I]->SetWorldRotation((From-Flames[I]->GetComponentLocation()).Rotation());
    }
}
bool ATownDay::WatchRoad(int32 Index,FLakePerson& Person,const FVector& Player,float Dt)
{
    FWatch& W=Watch[Index];
    const FVector Feet=Person.Feet();
    if(W.Home.IsZero())
    {
        W.Home=Feet;
        W.Due=Clock+(Index==0?9.7f:5.4f);
    }
    const float Far=FVector::Dist2D(Feet,Player);
    if(Far<470.f||Asked==Index||Tried==Index||Led>=0||bBed||Until>=0)
    {
        // Do not walk off while the player is approaching, reading a prompt
        // or talking. Resume from here after a short grace period.
        if(W.Phase==FWatch::Walking||W.Phase==FWatch::Returning)W.Phase=FWatch::Surveying;
        W.Speed=0;W.Due=Clock+3.5f;
        if(Person.Doing==TEXT("Walk"))Person.Step(false);
        return false;
    }
    if(W.Phase==FWatch::Waiting)
    {
        if(Far>3500.f||Clock<W.Due)return false;
        W.Due=Clock+5.5f;
        // Eleazar checks the road toward the market. Hanan takes only a
        // step or two from his doorway. Pick a different shoulder next time.
        const float Sign=(W.Visits%2==0)?1.f:-1.f;
        const FVector Along=Index==0?FVector(.59,.81,0):FRotator(0,Person.Yaw()+80,0).Vector();
        for(int32 Attempt=0;Attempt<2;++Attempt)
        {
            const FVector Offset=Along*Sign*(Attempt?-1.:1.)*(Index==0?177.:103.);
            const FVector End=W.Home+Offset;
            bool Clear=true;
            for(int32 K=1;K<=8;++K)
            {
                const FVector2D Local=Metres(W.Home+Offset*(K/8.));
                if(!Folk->Paths.Open(Local)||FMath::Abs(Folk->Paths.Height(Local)-Feet.Z)>55){Clear=false;break;}
            }
            if(!Clear)continue;
            FCollisionQueryParams Skip(NAME_None,false,Person.Actor.Get());
            const FVector Raise(0,0,90);
            if(GetWorld()->SweepTestByChannel(Feet+Raise,End+Raise,FQuat::Identity,ECC_Pawn,
                FCollisionShape::MakeCapsule(27,57),Skip))continue;
            W.Lookout=End;W.Phase=FWatch::Walking;++W.Visits;
            break;
        }
        if(W.Phase==FWatch::Waiting)return false;
    }
    if(W.Phase==FWatch::Surveying)
    {
        if(Clock<W.Due)
        {
            Person.Face(Feet+(Index==0?FVector(450,640,0):FVector(-450,270,0)),Dt);
            return true;
        }
        W.Phase=FWatch::Returning;
    }
    const bool Back=W.Phase==FWatch::Returning;
    const FVector To=Back?W.Home:W.Lookout;
    for(const auto& Other:Folk->People)
        if(!Other.bHidden&&FMath::PointDistToSegment(Other.Now.GetLocation(),Feet,To)<75)
        {
            if(!Back){W.Phase=FWatch::Surveying;W.Due=Clock+2.5f;}
            W.Speed=0;Person.Step(false);return false;
        }
    W.Speed=FMath::FInterpConstantTo(W.Speed,FMath::Clamp(float(FVector::Dist2D(Feet,To))*2.4f,42.f,105.f),Dt,175.f);
    if(Person.Go(To,W.Speed,Dt,10.f))
    {
        W.Speed=0;
        W.Phase=Back?FWatch::Waiting:FWatch::Surveying;
        W.Due=Clock+(Back?19.f:4.f)+FMath::Fmod(2.23f*W.Visits+Index,Back?12.f:3.1f);
        if(FParse::Param(FCommandLine::Get(),TEXT("LakeMotionTest")))
            UE_LOG(LogTemp,Display,TEXT("LAKE watch %d %.2f %s %.0fcm"),Index,Clock,Back?TEXT("home"):TEXT("lookout"),FVector::Dist2D(W.Home,Person.Feet()));
    }
    return true;
}
bool ATownDay::Meet(float Dt)
{
    // Each is there at his own hours, and is there again the next day.
    const FVector Here=Me->GetActorLocation();
    for(int32 I=0;I<Leads.Num();++I)
    {
        FLakePerson& P=Leads[I];if(!P.Actor.IsValid())continue;
        const FLead& L=Offers[I];
        const bool bThere=Asked==I||(Folk->Hour>L.From&&Folk->Hour<L.To&&(I!=2||Tried==I||!Folk->Sabbath()));
        if(I==2)for(const FDweller& Reader:Folk->People)if(Reader.bReads&&Reader.bHidden!=bThere)
        {
            Folk->Veil(TEXT("S3 Yoezer"),bThere);break;
        }
        P.Hide(!bThere);if(I==3)Landing.Show(bThere&&FVector::Dist2D(P.Feet(),Here)<14000);
        if(!bThere){Not.Remove(I);if(I==3&&!Keeps()){Landing.Leave();P.Actor->Destroy();}continue;}
        const bool Roams=I==0||I==4;
        const bool Busy=Roams&&WatchRoad(I,P,Here,Dt);
        const float Far=FVector::Dist2D(P.Feet(),Here);
        if(!Busy&&Far<1500&&(Asked==I||P.Doing!=TEXT("Sit")))
        {
            // Check the road between visitors instead of following a
            // distant passerby with an uninterrupted stare.
            if(Roams&&Far>650.f&&Asked!=I&&Tried!=I&&FMath::Fmod(Clock+I*2.f,17.3f)<5.6f)
                P.Face(P.Feet()+(I==0?FVector(500,280,0):FVector(-460,360,0)),Dt);
            else P.Face(Here,Dt);
        }
        if(Tried==I)
        {
            if(Far>260)Me->AddMovementInput((P.Feet()-Here).GetSafeNormal2D());
            const FRotator To=(P.Feet()+FVector(0,0,P.Doing==TEXT("Sit")?115:145)-Me->GetEye()->GetComponentLocation()).Rotation();if(AController* C=Me->GetController())C->SetControlRotation(FMath::RInterpTo(C->GetControlRotation(),To,Dt,5));
            if(In>90&&Asked<0){UE_LOG(LogTemp,Error,TEXT("NIGHT stuck at the meeting, %.0f cm from him"),Far);FPlatformMisc::RequestExit(false);In=-1e6;}
        }
        if(Asked!=I)
        {
            if(Asked>=0||Not.Contains(I)||Far>340||(!bAuto&&(bOffered||Speech||Led>=0||Until>=0||bBed||Leaves)))continue;
            bOffered=true;
            if(I==2&&Tried!=I&&Folk->Sabbath()){Prompt=TEXT("Not on the Sabbath. Come back tomorrow");continue;}
            Prompt=FString::Printf(TEXT("Start \"%s\"?     E   Yes"),L.Mission);if(!Read(Dt).bUse&&Tried!=I)continue;
            Story->Discovered.Add(L.Mission);
            if(!bAuto)Checkpoint();
            // On another evening Yair doesn't tell it all again.
            const bool bKnows=I==1&&Story->Journal.ContainsByPredicate([](const FString& J){return J.Contains(TEXT("two sets of numbers"));});
            if(!L.Knot){Asked=I;continue;}
            Story->Begin(bKnows?TEXT("btl_plan"):I==3&&Story->Text(TEXT("nq_choice"))==TEXT("kept")?TEXT("nq_reeds.nq_reeds_choose"):L.Knot,{});Asked=I;Beat=0;if(bAuto&&FParse::Param(FCommandLine::Get(),TEXT("LakeTaken")))Story->Mark(TEXT("ezra_alive"),false);
            if(FString Has;I==2&&bAuto&&FParse::Value(FCommandLine::Get(),TEXT("LakeShow="),Has)&&Has!=TEXT("tablet")){Story->Mark(TEXT("gave_menahem_tablet"),true);if(Has==TEXT("copy"))Story->Set(TEXT("btl_choice"),TEXT("copy"));}
            continue;
        }
        if(!bAuto&&Far>470&&L.Knot&&!Story->bOver)
        {
            Hushes();Asked=-1;Beat=0;Tablet->SetVisibility(false);Copy->SetVisibility(false);continue;
        }
        // The tablet in his hand, while Yair looks at it.
        if(I==1&&Tablet){const bool bHas=Keeps();Beat+=Dt;Tablet->SetVisibility(bHas&&Story->Speaker==TEXT("yair")&&(Story->Words.Contains(TEXT("Where did you get"))||Story->Words.Contains(TEXT("father's hand"))||Story->Words.Contains(TEXT("real amounts. The"))));if(Beat>1.5f&&Shots==0)Shot(TEXT("Shore"));}
        if(I==2)
        {
            Beat+=Dt;Tablet->SetVisibility(Story->Speaker==TEXT("yoezer")&&Story->Words.Contains(TEXT("Greek numbers")));Copy->SetVisibility(Story->Speaker==TEXT("yoezer")&&Story->Words.Contains(TEXT("copied in a young hand")));
            if((Tablet->IsVisible()||Copy->IsVisible()||Beat>5)&&Shots==0)Shot(TEXT("Yoezer"));
        }
        if(I==3){Beat+=Dt;Tablet->SetVisibility(Story->Speaker==TEXT("gidon")&&(Story->Words.Contains(TEXT("Greek. Numbers"))||Story->Words.Contains(TEXT("four denarii now"))));if(Beat>2&&Shots==0)Shot(TEXT("Landing"));if(Tablet->IsVisible()&&Shots==1)Shot(TEXT("Gidon"));}
        const FHands H=Read(Dt);int32 Pick=H.Pick;
        if(Tried==I&&Story->Choices.Num())
        {
            FString Way=TEXT("copy");FParse::Value(FCommandLine::Get(),TEXT("LakePlan="),Way);Pick=0;
            FString Deal=TEXT("run");FParse::Value(FCommandLine::Get(),TEXT("LakeDeal="),Deal);
            const TCHAR* Part=I==3?(Story->Choices.Num()==1||Story->Choices.Last()==TEXT("Decide.")?TEXT("Decide"):Deal==TEXT("sell")?TEXT("Four denarii"):Deal==TEXT("haggle")?TEXT("Six, not"):Deal==TEXT("keep")?TEXT("Neither"):TEXT("come across")):Way==TEXT("alter")?TEXT("We change it"):Way==TEXT("no")?TEXT("No. I won't"):TEXT("We copy it");if(const int32 K=Story->Choices.IndexOfByPredicate([Part](const FString& S){return S.Contains(Part);});K>=0)Pick=K;
        }
        if(Pick>=0)Story->Pick(Pick);
        Story->Tick(Dt,H.bNext);Prompt.Reset();
        if(L.Knot&&(!Story->bOver||Story->Choices.Num()))continue;
        if(L.Knot&&!Story->Picked.Contains(L.Yes))
        {
            Asked=-1;Not.Add(I);Tablet->SetVisibility(false);if(I==3){Tasks();UE_LOG(LogTemp,Display,TEXT("NIGHT the tablet is %s"),*Story->Text(TEXT("nq_choice")));}
            if(Tried==I){UE_LOG(LogTemp,Display,TEXT("NIGHT turns down %s after %d lines, clues %d"),L.Mission,Story->Lines,Story->Journal.Num());FPlatformMisc::RequestExit(false);Tried=-1;}
            continue;
        }
        Until=-1;Fade=1;Dark=FMath::FInterpConstantTo(Dark,1,Dt,1.4f);if(Dark<.999f)continue;
        Dismiss();
        const auto Goes=[this](auto* Next){Next->Story=Story;Next->FinishSpawning(FTransform::Identity);Destroy();return false;};
        if(I==5)return Goes(GetWorld()->SpawnActorDeferred<ADeathAndTaxes>(ADeathAndTaxes::StaticClass(),FTransform::Identity));
        if(I==4)return Goes(GetWorld()->SpawnActorDeferred<AOutOfSight>(AOutOfSight::StaticClass(),FTransform::Identity));
        if(I==3)return Goes(GetWorld()->SpawnActorDeferred<ANoQuestionsAsked>(ANoQuestionsAsked::StaticClass(),FTransform::Identity));
        if(I==2)return Goes(GetWorld()->SpawnActorDeferred<ALetterOfTheLaw>(ALetterOfTheLaw::StaticClass(),FTransform::Identity));
        return I==1?Goes(GetWorld()->SpawnActorDeferred<ABetweenTheLines>(ABetweenTheLines::StaticClass(),FTransform::Identity)):Goes(GetWorld()->SpawnActorDeferred<AWorthItsSalt>(AWorthItsSalt::StaticClass(),FTransform::Identity));
    }
    return true;
}
bool ATownDay::RestOrStudy(float Dt)
{
    if(!bAfter||bAuto||Me->bRiding||Speech||Asked>=0||Led>=0||Leaves||Until>=0)return false;
    const FVector Here=Me->GetActorLocation();
    if(FVector::Dist2D(Here,MatLocation)<175&&FMath::Abs(Here.Z-MatLocation.Z-88)<75&&
        Me->GetCharacterMovement()->IsMovingOnGround()&&
        !GetWorld()->LineTraceTestByChannel(Here,MatLocation+FVector(0,0,70),ECC_Pawn,FCollisionQueryParams(NAME_None,false,Me)))
    {
        FHands H=Read(Dt);
        if(LakeLifeTest()&&View==0&&In>1)
        {
            // Open the mat and select tomorrow's dawn in separate frames.
            if(!bBed)H.bUse=true;else H.Pick=0;
        }
        if(H.bUse)bBed=!bBed;
        Prompt=bBed?TEXT("Wake   1 Dawn   2 Morning   3 Noon   4 Afternoon   5 Dusk   6 Night   E Leave"):TEXT("E   Sleep at home");
        if(bBed&&H.Pick>=0&&H.Pick<UE_ARRAY_COUNT(Parts))
        {
            Until=H.Pick;bBed=false;Me->bSeated=true;Prompt.Reset();
        }
        return true;
    }
    bBed=false;
    // Keep the eastern doorstep free of the stonemasons by using the
    // inside edge for study. The Sabbath reading has its own reward.
    if(Folk->Hour>=6&&Folk->Hour<18&&!Folk->Sabbath()&&Story->LastStudy!=Folk->Date&&
        FVector2D::Distance(FVector2D(Here),Town(8.1,38.1))<190&&
        FMath::Abs(Spot({8.1,38.1}).Z-Here.Z+88)<90)
    {
        struct FStudy{const TCHAR *Question,*First,*Second,*Reference;int32 Right;};
        static const FStudy Studies[]={
            {TEXT("A neighbour's ox has strayed."),TEXT("Bring it home"),TEXT("Wait for a reward"),TEXT("Dt 22:1"),0},
            {TEXT("A worker finishes at dusk."),TEXT("Pay at next market"),TEXT("Pay before sundown"),TEXT("Dt 24:15"),1},
            {TEXT("A sheaf lies forgotten."),TEXT("Fetch it tomorrow"),TEXT("Leave it for the poor"),TEXT("Dt 24:19"),1},
            {TEXT("Two scales at the stall."),TEXT("Use one honest weight"),TEXT("Use the lighter to sell"),TEXT("Lev 19:36"),0},
            {TEXT("A field's old boundary stone."),TEXT("Move it a handspan"),TEXT("Leave it in place"),TEXT("Dt 19:14"),1},
            {TEXT("The seventh year comes."),TEXT("Rest the land"),TEXT("Sow it as before"),TEXT("Ex 23:11"),0}};
        FHands H=Read(Dt);
        if(LakeLifeTest()&&View==2&&Since>1)
        {
            if(Lesson<0)H.bUse=true;else H.Pick=1; // day two: pay before sundown
        }
        if(H.bUse)Lesson=Lesson>=0?-1:(Folk->Date-1)%int32(UE_ARRAY_COUNT(Studies));
        Prompt=TEXT("E   Study at the synagogue");
        if(Lesson>=0)
        {
            const FStudy& S=Studies[Lesson];
            Prompt=FString::Printf(TEXT("%s    1 %s    2 %s    E Leave"),S.Question,S.First,S.Second);
            if(H.Pick==0||H.Pick==1)
            {
                const bool bCorrect=H.Pick==S.Right;
                Me->Notice=FString::Printf(TEXT("%s   %s"),bCorrect?TEXT("Lesson learned"):TEXT("Read again"),S.Reference);
                Me->NoticeLeft=5;Lesson=-1;Prompt.Reset();
                if(bCorrect)
                {
                    Story->Journal.AddUnique(FString::Printf(TEXT("%s   %s"),S.Right==0?S.First:S.Second,S.Reference));
                    Story->Study();Checkpoint();
                }
            }
        }
        return true;
    }
    Lesson=-1;
    return false;
}
void ATownDay::Tick(float Dt)
{
    Super::Tick(Dt);if(!Me||!Folk)return;
    Dt=FMath::Min(Dt,.1f);Clock+=Dt;In+=Dt;CardLeft-=Dt;Timing();Prompt.Reset();bOffered=false;
    if(Until<0)Folk->Hour=FMath::Fmod(Folk->Hour+Dt*ATownsfolk::Pace,24.f);
    APlayerController* PC=Cast<APlayerController>(Me->GetController());
    if(bAfter&&!bAuto&&LakeLifeTest())
    {
        Calm=Hum=120;Since+=Dt;
        if(In>80)
        {
            UE_LOG(LogTemp,Error,TEXT("LIFE stalled step %d day %d hour %.2f at %s prompt %s"),View,Folk->Date,Folk->Hour,*Me->GetActorLocation().ToString(),*Prompt);
            FPlatformMisc::RequestExit(false);return;
        }
        if(View<0&&In>.5f)
        {
            View=0;Since=0;
            // Start beside the mat once spawning and initial placement are
            // complete. Leave collision, floor, range and line of sight active.
            Place({-26.55,16.04},MatLocation+FVector(0,0,10));
            UE_LOG(LogTemp,Display,TEXT("LIFE mat %s, player %s"),*MatLocation.ToString(),*Me->GetActorLocation().ToString());
        }
        else if(View==0&&Folk->Date==2&&Story->LastRest==2&&Until<0&&!Me->bSeated&&
                Folk->Hour>=5.5f&&Folk->Hour<5.55f&&Story->Health==58&&Story->Strength==54)
        {
            UE_LOG(LogTemp,Display,TEXT("LIFE woke day 2 at dawn"));
            View=1;Since=0;Place({8.1,38.1},Spot({5,38})+FVector(0,0,120));
        }
        else if(View==1&&Since>1&&Lesson<0&&Folk->Hour>5.5f&&Folk->Hour<6)
        {
            UE_LOG(LogTemp,Display,TEXT("LIFE clock advanced and study closed before dawn"));
            // Move to market hours only after checking the natural clock.
            Folk->Jump(9.8f);View=2;Since=0;
        }
        else if(View==2&&Story->LastStudy==2&&Story->Intelligence==56&&Lesson<0)
        {
            UE_LOG(LogTemp,Display,TEXT("LIFE lesson completed"));
            View=3;Since=0;
        }
        else if(View==3&&Since>1)
        {
            TArray<FVector> Vendors;Food(Vendors);
            for(const FDweller& D:Folk->People)
            {
                if(D.Work!=TEXT("fishmonger")||!Vendors.Contains(D.Now.GetLocation()))continue;
                const FVector Front=D.Now.GetRotation().RotateVector(FVector(0,1,0));
                Place(Metres(D.Now.GetLocation()+Front*195),D.Now.GetLocation()+FVector(0,0,130));
                View=4;Since=0;break;
            }
        }
        else if(View==4&&Since>1&&PC&&!Speech)
        {
            // Deliver the trade key inside the isolated controller only.
            const bool bDown=PC->IsInputKeyDown(EKeys::E);
            PC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),EKeys::E,bDown?IE_Released:IE_Pressed,FPlatformTime::Cycles64()));
        }
        else if(View==4&&Menu.Contains(TEXT("a")))
        {
            const int32 Purse=Story->Number(TEXT("purse"));
            Chose(Menu.IndexOfByKey(TEXT("a")));
            if(Story->LastMeal==2&&Story->Number(TEXT("purse"))==Purse-1&&Story->Health==60&&Story->Strength==55)
            {
                UE_LOG(LogTemp,Display,TEXT("LIFE meal purchased"));
                View=5;Since=0;Place({8.1,38.1},Spot({5,38})+FVector(0,0,120));
            }
        }
        else if(View==5&&Since>1&&!Speech&&!Me->bSeated&&Lesson<0&&Me->GetCharacterMovement()->IsMovingOnGround())
        {
            Checkpoint();UE_LOG(LogTemp,Display,TEXT("LIFE walkaway and save complete"));FPlatformMisc::RequestExit(false);return;
        }
    }
    static const bool bRound=Opening()==TEXT("talk")||Opening()==TEXT("towns");if(bAfter)Travels();
    if(bAfter)
    {
        if(Last>=0&&Folk->Hour<Last-12)Rises();
        Last=Folk->Hour;
        if(Abroad&&Abroad->Date!=Folk->Date){Abroad->Turn(Folk->Date);Abroad->Jump(Folk->Hour);}
        if(!bAuto)
        {
            // A missed meal has a small effect over days, never a hard travel lock.
            Me->Burden=FMath::Clamp(1.f+(Story->Health-55)*.0025f,.9f,1.08f);
            const FVector Here=Me->GetActorLocation();
            for(int32 Y=-1;Y<=1;++Y)for(int32 X=-1;X<=1;++X)
            {
                const FIntPoint Cell(FMath::FloorToInt(Here.X/10000.)+X,FMath::FloorToInt(Here.Y/10000.)+Y);
                if(FVector2D::DistSquared(FVector2D(Here),FVector2D(Cell.X+.5,Cell.Y+.5)*10000)<FMath::Square(12800.))
                    Story->Explored.Add(Cell);
            }
            if((SaveIn-=Dt)<=0&&!Occupied())Checkpoint();
        }
    }
    if(Tried>=0||Sought>=0||(bAuto&&bRound))
    {
        // Mission QA walked up in first person and abruptly revealed a
        // third-person player. Leave on-foot captures in the chosen view.
        if(!bPictures||bRound)Me->bSeated=true;
    }
    else if(bAuto&&bAfter)
    {
        // The street as he finds it, then someone up close, then the wait for midday.
        if(View<0&&In>4){View=0;UE_LOG(LogTemp,Display,TEXT("TOWN after the story at %.2f: %d people, %d walking"),Folk->Hour,Folk->People.Num(),Folk->Walking);Shot(TEXT("world_opens"));}
        const FDweller* Near=nullptr;for(const FDweller& D:Folk->People)if(!D.Way.Num()&&D.Doing==0&&(!Near||FVector::Dist(D.Now.GetLocation(),Me->GetActorLocation())<FVector::Dist(Near->Now.GetLocation(),Me->GetActorLocation())))Near=&D;
        if(View==0&&In>5&&Near)
        {
            const FVector Front=Near->Now.GetRotation().RotateVector(FVector(0,1,0));Me->bSeated=true;Me->SetActorEnableCollision(false);
            Me->SetActorLocation(Near->Now.GetLocation()+Front*170+FVector(0,0,88));Look(Near->Now.GetLocation()+FVector(0,0,130));
            if(const FDweller* D=Folk->Facing(Me->GetEye()->GetComponentLocation(),Me->GetControlRotation().Vector()))Prompt=D->Work.IsEmpty()?D->Name:D->Name+TEXT(", ")+D->Work;
            if(In>7){View=1;UE_LOG(LogTemp,Display,TEXT("TOWN the name shown: %s"),*Prompt);Shot(TEXT("name"));}
        }
        if(View<1&&In>9){View=1;UE_LOG(LogTemp,Error,TEXT("TOWN found nobody to look at"));}
        if(View==1&&In>8){View=2;Until=2;}
        if(View==2&&In>12){View=3;UE_LOG(LogTemp,Display,TEXT("TOWN waited until %.2f"),Folk->Hour);Shot(TEXT("waited"));}
        if(View==3&&In>13){FPlatformMisc::RequestExit(false);return;}
    }
    else if(bAuto)
    {
        // Each view in turn: go there, let it settle, then measure and take its picture.
        if(View<0||(In>9&&View<Folk->Views.Num()))
        {
            if(View>=0)Report(*Folk->Views[View].Name);
            if(++View>=Folk->Views.Num()){UE_LOG(LogTemp,Display,TEXT("TOWN finished"));FPlatformMisc::RequestExit(false);return;}
            Folk->Jump(Folk->Views[View].Hour);Now=SkyAt(Folk->Hour);In=0;Search=0;Meter=0;
            Me->bSeated=true;Me->SetActorEnableCollision(false);
        }
        const ATownsfolk::FView& V=Folk->Views[View];Me->SetActorLocation(V.Eye-FVector(0,0,72));Look(V.At);
        if(Meter==0&&In>4.5f){Meter=1;Report(TEXT("settling"));}
        if(Meter==1&&In>8.4f){Meter=2;UE_LOG(LogTemp,Display,TEXT("TOWN %s at %.2f: %d walking, %d away"),*V.Name,Folk->Hour,Folk->Walking,Folk->Out);Shot(*V.Name);}
    }
    else if(PC)
    {
        if(const FDweller* D=Around().Facing(Me->GetEye()->GetComponentLocation(),Me->GetControlRotation().Vector()))Prompt=D->Work.IsEmpty()?D->Name:D->Name+TEXT(", ")+D->Work;
        bOffered=RestOrStudy(Dt);
    }
    if(Leads.Num()&&(!Meet(Dt)||!Called(Dt)))return;
    if(bAfter)
    {
        if(!Leaves)Talks(Dt);
        else
        {
            // Keep the existing camera until the fade covers the handoff.
            Prompt.Reset();Fade=1;Dark=FMath::FInterpConstantTo(Dark,1,Dt,1.4f);
            if(Dark>.999f){Into(Leaves);return;}
        }
    }
    if(const bool bNow=Folk->Sabbath();bNow!=bHoly){bHoly=bNow;if(bAfter&&Dark<.1f){Card=bNow?TEXT("The Sabbath begins"):TEXT("The Sabbath is over");CardLeft=4;}}
    const bool bLed=Leaves||Led>=0||Asked>=0&&(!Offers[Asked].Knot||(Story->bOver&&!Story->Choices.Num()));
    if(bLed&&Dark>.45f&&Me->GetCharacterMovement()->IsMovingOnGround())
    {
        Me->ConsumeMovementInputVector();
        Me->GetCharacterMovement()->StopMovementImmediately();
    }
    if(!bLed){Fade=Until>=0?1:0;Dark=FMath::FInterpConstantTo(Dark,Fade,Dt,1.4f);}
    if(Until>=0&&Dark>.999f)
    {
        const FPart& P=Parts[int32(Until)];
        const float Slept=P.From-Folk->Hour+(P.From<=Folk->Hour?24.f:0.f);
        if(bAfter&&P.From<=Folk->Hour)Rises();
        Last=P.From;Folk->Jump(P.From);bHoly=Folk->Sabbath();if(Abroad)Abroad->Jump(P.From);Now=SkyAt(P.From);Until=-1;Search=0;
        if(!bAuto)
        {
            Me->bSeated=false;
            if(Slept>=3&&Story->LastRest!=Folk->Date)
            {
                Story->LastRest=Folk->Date;Story->Health=FMath::Clamp(Story->Health+5,15,100);
            }
            Checkpoint();
        }
        Card=FString(P.Name).Replace(TEXT("the "),TEXT(""));Card=Card.Left(1).ToUpper()+Card.Mid(1);if(bAfter)Card=Named(Card);CardLeft=2.5f;
    }
    FLakeMood Sky0=SkyAt(Folk->Hour);if(Leads.Num()&&Leads[3].Actor.IsValid()){Sky0.Bias-=.4f*Sky0.Stars;Sky0.Moon*=1-.5f*Sky0.Stars;}
    if(FMath::Abs(Sky0.SunYaw-Now.SunYaw)>60)Now=Sky0;
    Want=Sky0;Ease=3;Shine(Dt);Lights(Dt);
}
