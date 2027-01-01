#include "NightCatch.h"
#include "LakeRegion.h"
#include "LakeStoryMotion.inl"
#include "MarketMorning.h"
#include "LakeStory.h"
#include "Animation/AnimSequence.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/DynamicMeshComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/LODSyncComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "DynamicMesh/DynamicMesh3.h"
#include "DynamicMesh/DynamicMeshAttributeSet.h"
#include "DynamicMesh/MeshNormals.h"
#include "Engine/DirectionalLight.h"
#include "Engine/PostProcessVolume.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/SkyLight.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/PackageName.h"
#include "DynamicRHI.h"
#include "RenderTimer.h"
#include "UnrealClient.h"

namespace
{
    // Where the story happens. Town metres: along the shore, then inland.
    const FVector2D Mooring(-21,-19),HananWaits(-19.5,-11.6),EleazarWaits(-22.4,-10.4),Begins(-12,-7.6),ShedDoor(-36,-10.6),ShedBed(-35.4,-4.5);
    const FVector2D GoodsAt[3]={{-27.5,-7.2},{-16.8,-6.9},{-14.2,-6.2}};
    const TCHAR* GoodsName[3]={TEXT("the net"),TEXT("the oars"),TEXT("the lamp")};
    const FVector2D FishAt(87200,75200);             // off the warm springs
    constexpr float Seaward=61,IntoWaves=180,Clear=70,Gale=40;
    const FVector Bench(-240,0,48),AtRail(-72,48,74),HananStands(62,-38,-14),EleazarStands(114,34,-14),EleazarMoves(116,-8,-14),EzraLies(17,36,0),LampHangs(-150,30,59),JugletRests(-268,24,-14);
    // The line each stage waits to release, Load first.
    const TCHAR* Openings[]={TEXT("Top up the lamp"),TEXT("Come on, come on"),TEXT("Keep her straight"),TEXT("See where the water"),TEXT("Wait for it... wait"),
        TEXT("Ha! Look at that"),TEXT("Abba. Abba, look"),TEXT("Bail! Keep the bow"),TEXT("That's this lake"),TEXT("The net's caught"),TEXT("No lamps"),
        TEXT("There's something in his belt"),TEXT("Lamp! Out there"),TEXT("Nobody move"),TEXT("Ouden"),TEXT("Up to the salting shed"),TEXT("Lay him by the jars")};
    const TCHAR* StageName[]={TEXT("Meet"),TEXT("Load"),TEXT("FillLamp"),TEXT("Board"),TEXT("Row"),TEXT("RowOut"),TEXT("Cast"),TEXT("CastAgain"),TEXT("Sail"),TEXT("Squall"),
        TEXT("LastHaul"),TEXT("Cut"),TEXT("Belt"),TEXT("Talk"),TEXT("LampOut"),TEXT("Drift"),TEXT("Home"),TEXT("Carry"),TEXT("Last"),TEXT("Done")};

    const FLakeMood Dusk=LakeMood(-4,12,6,0,1.9f,-.3f,0,0,.05f,0),Night=LakeMood(24,12,6,.4f,1.2f,-1.1f,1,0,.07f,0),Storm=LakeMood(24,12,6,.24f,1.2f,-1.05f,0,1,.85f,.8f),
        After=LakeMood(24,12,6,.4f,1.2f,-1.1f,.8f,0,.12f,.05f),Hiding=LakeMood(24,12,6,.32f,1.1f,-2.1f,1,0,.09f,0),Dawn=LakeMood(4,172,6,.10f,1.4f,-.9f,.35f,0,.04f,0),Day;
    float Slide(float A,float B,float X){return FMath::SmoothStep(A,B,X);}
}
// ---- making the scene ----
void ANightCatch::BeginPlay()
{
    Super::BeginPlay();
    if(!SetUp()){Destroy();return;}
    MakeNight();
    Haze=NewObject<UExponentialHeightFogComponent>(this);Haze->SetMobility(EComponentMobility::Movable);Haze->SetFogDensity(0);Haze->SetFogHeightFalloff(.05f);Haze->RegisterComponent();Haze->SetVisibility(false);

    Hull=NewObject<USceneComponent>(this);Hull->SetMobility(EComponentMobility::Movable);Hull->SetupAttachment(RootComponent);Hull->RegisterComponent();Ship.Root=Hull;
    Guard=NewObject<USceneComponent>(this);Guard->SetMobility(EComponentMobility::Movable);Guard->SetupAttachment(RootComponent);Guard->RegisterComponent();
    Rigged=Piece(TEXT("BoatSail"),Hull,FTransform::Identity);Bare=Piece(TEXT("BoatMoored"),Hull,FTransform::Identity);Rigged->SetVisibility(false);
    Ship.Pos=FVector(Town(Mooring.X,Mooring.Y),0);Ship.Head=LastHead=Seaward;
    const TCHAR* Kinds[]={TEXT("NetHeap"),TEXT("Oar"),TEXT("Lamp")};
    for(int32 I=0;I<3;++I)Goods.Add(Piece(Kinds[I],RootComponent,FTransform(FRotator(0,40*I,0),Ground(Town(GoodsAt[I].X,GoodsAt[I].Y))+FVector(0,0,I==1?8:2),FVector(I==0?.8f:I==2?1.7f:1))));
    // The juglet of oil stands on the boards under the stern bench. It is the town's jar, made small.
    Juglet=Piece(TEXT("Jar"),Hull,FTransform(FRotator::ZeroRotator,JugletRests,FVector(.30f)));
    Wreck=Piece(TEXT("Wreck"),Hull,FTransform(FRotator(0,12,0),FVector(60,215,-6)));Wreck->SetVisibility(false);
    for(int32 I=0;I<2;++I){Catch.Add(Piece(TEXT("BasketFish"),Hull,FTransform(FRotator(0,70*I,0),FVector(-200,60-I*120,-12))));Catch[I]->SetVisibility(false);}
    Lamp=NewObject<UPointLightComponent>(this);Lamp->SetMobility(EComponentMobility::Movable);Lamp->SetupAttachment(Hull);Lamp->SetRelativeLocation(LampHangs);
    Lamp->SetIntensityUnits(ELightUnits::Candelas);Lamp->SetIntensity(6);Lamp->SetAttenuationRadius(1400);Lamp->SetSourceRadius(3);Lamp->SetLightColor(FColor(255,158,82));Lamp->RegisterComponent();
    Flame=Card3(TEXT("M_Glow"),22,Hull,LampHangs);

    Piece(TEXT("BoatMoored"),Guard,FTransform::Identity);
    GuardLamp=NewObject<UPointLightComponent>(this);GuardLamp->SetMobility(EComponentMobility::Movable);GuardLamp->SetupAttachment(Guard);GuardLamp->SetRelativeLocation({250,0,205});
    GuardLamp->SetIntensityUnits(ELightUnits::Candelas);GuardLamp->SetIntensity(14);GuardLamp->SetAttenuationRadius(1300);GuardLamp->SetLightColor(FColor(255,164,90));GuardLamp->SetCastShadows(false);GuardLamp->RegisterComponent();
    GuardBeam=NewObject<USpotLightComponent>(this);GuardBeam->SetMobility(EComponentMobility::Movable);GuardBeam->SetupAttachment(Guard);GuardBeam->SetRelativeLocation({260,0,210});
    GuardBeam->SetIntensityUnits(ELightUnits::Candelas);GuardBeam->SetIntensity(420);GuardBeam->SetAttenuationRadius(3600);GuardBeam->SetOuterConeAngle(12);GuardBeam->SetInnerConeAngle(5);GuardBeam->SetLightColor(FColor(255,176,104));GuardBeam->RegisterComponent();
    GuardFlame=Card3(TEXT("M_Glow"),60,Guard,{250,0,205});
    Guard->SetVisibility(false,true);

    MakeWater();
    FLakeSheet Fall;
    for(int32 L=0;L<3;++L)for(int32 K=0;K<=24;++K){const float A=2*PI*K/24,D=130+L*190;for(int32 V=0;V<2;++V)Fall.Add(FVector(D*FMath::Cos(A),D*FMath::Sin(A),V?450:-300),K/24.f*(3+L*4),V?0:1.6f+L*.9f);}
    for(int32 L=0;L<3;++L)for(int32 K=0;K<24;++K){const int32 B=L*50+K*2;Fall.Quad(B,B+1,B+3,B+2);}
    Rain=Sheet(Fall,TEXT("M_Rain"),RootComponent);Rain->SetVisibility(false);
    FLakeSheet Disc;Disc.Add({0,0,34},.5f,.5f);
    for(int32 R=1;R<=5;++R)for(int32 K=0;K<28;++K){const float A=2*PI*K/28,D=R/5.f;Disc.Add({260*D*FMath::Cos(A),260*D*FMath::Sin(A),34*(1-D*D)},.5f+.5f*D*FMath::Cos(A),.5f+.5f*D*FMath::Sin(A));}
    const auto Rim=[](int32 R,int32 K){return 1+(R-1)*28+K%28;};
    for(int32 K=0;K<28;++K)Disc.T.Add({0,Rim(1,K+1),Rim(1,K)});
    for(int32 R=1;R<5;++R)for(int32 K=0;K<28;++K)Disc.Quad(Rim(R,K),Rim(R,K+1),Rim(R+1,K+1),Rim(R+1,K));
    Net=Sheet(Disc,TEXT("M_CastNet"),RootComponent);Net->SetVisibility(false);
    FLakeSheet Flat;const float W=330;Flat.Quad(Flat.Add({-W,-W,0},0,0),Flat.Add({W,-W,0},1,0),Flat.Add({W,W,0},1,1),Flat.Add({-W,W,0},0,1));
    Shoal=Sheet(Flat,TEXT("M_Shoal"),RootComponent);Shoal->SetVisibility(false);
    FRandomStream R(11);
    for(int32 I=0;I<14;++I)Card3(TEXT("M_Steam"),R.FRandRange(420,900),RootComponent,FVector(FishAt+FVector2D(R.FRandRange(-1900,-300),R.FRandRange(-1500,900)),R.FRandRange(60,190)));

    Hanan.Make(GetWorld(),TEXT("Salter"));Eleazar.Make(GetWorld(),TEXT("Clerk"));Ezra.Make(GetWorld(),TEXT("Cook"));
    if(Ezra.Actor.IsValid())Ezra.Actor->SetActorHiddenInGame(true);
    const FVector H=Ground(Town(HananWaits.X,HananWaits.Y)),E=Ground(Town(EleazarWaits.X,EleazarWaits.Y));
    const FVector From=Ground(Town(Begins.X,Begins.Y));
    Me->TeleportTo(From+FVector(0,0,95),FRotator::ZeroRotator);
    if(AController* C=Me->GetController())C->SetControlRotation((H+FVector(0,0,150)-(From+FVector(0,0,160))).Rotation());
    Hanan.Stand(H,(From-H).Rotation().Yaw);Eleazar.Stand(E,(From-E).Rotation().Yaw);
    Now=Want=Dusk;SetLamp(false);
    if(bAuto)Story->Pace=bPictures?2.6f:9;
    Enter(EStage::Meet);
}
void ANightCatch::SetLamp(bool bOn){bLamp=bOn;Lamp->SetVisibility(bOn);Flame->SetVisibility(bOn);}

// ---- the order of things ----
void ANightCatch::Enter(EStage To)
{
    Report(StageName[int32(Stage)]);Stage=To;In=0;bDone=false;Meter=0;Bar=-1;Prompt.Reset();ShotAt=1.6f;ShotName=StageName[int32(To)];
    switch(To)
    {
    case EStage::Meet:Goal=TEXT("Meet your father and brother at the boat");break;
    case EStage::Load:Goal=TEXT("Carry the net, the oars and the lamp to the boat");break;
    case EStage::FillLamp:Goal=TEXT("Fill the lamp from the juglet");break;
    case EStage::Board:Goal=TEXT("Get in the boat");Juglet->SetRelativeLocationAndRotation(JugletRests,FRotator::ZeroRotator);break;
    case EStage::Row:Goal=TEXT("Row out past the harbor");Ease=.03f;Want=Night;ShotAt=14;break;
    case EStage::RowOut:Goal=TEXT("Row to the warm springs, west along the shore. The moon is ahead of you.");ShotAt=30;break;
    case EStage::Cast:case EStage::CastAgain:Goal=To==EStage::Cast?TEXT("Cast over the fish"):TEXT("Cast again");NetAt=ENet::Ready;Pulled=0;Breath=1;ShotAt=1.8f;ShotName=TEXT("Shoal");break;
    case EStage::Sail:Goal=TEXT("Get the sail down");Ease=.35f;Want=Storm;Net->SetVisibility(false);Shoal->SetVisibility(false);break;
    case EStage::Squall:Goal=TEXT("Keep the bow into the waves, and bail");Gauge=.12f;Survived=0;ShotAt=9;break;
    case EStage::LastHaul:Goal=TEXT("Haul in the last net");Ease=.22f;Want=After;Gauge=0;Pulled=0;Breath=1;NetAt=ENet::Hauling;break;
    case EStage::Cut:Goal=TEXT("Cut him loose");ShotAt=4;Net->SetWorldLocation(Ship.At().TransformPosition({70,232,8}));Net->SetWorldScale3D(FVector(.46f,.30f,.75f));Net->SetWorldRotation(FRotator(0,Ship.Head,0));bCut=false;Pulled=0;Breath=1;Wreck->SetVisibility(true);if(Ezra.Actor.IsValid())Ezra.Actor->SetActorHiddenInGame(false);break;
    case EStage::Belt:Goal=TEXT("See what he has in his belt");Wreck->SetVisibility(false);Net->SetVisibility(false);break;
    case EStage::Talk:Goal.Reset();bDone=true;break;
    case EStage::LampOut:Goal=TEXT("Put out the lamp");Seen=0;Wind=FRotator(0,Ship.Head-28,0).Vector();GuardPos=Ship.Pos+Wind*6200+FVector(-Wind.Y,Wind.X,0)*1500;Guard->SetVisibility(true,true);break;
    case EStage::Drift:Goal=TEXT("Keep still and let the current take you");Ease=.8f;Want=Hiding;Seen=0;ShotAt=14;break;
    case EStage::Home:Goal.Reset();ShotAt=-1;break;
    case EStage::Carry:Goal=TEXT("Carry him to the salting shed");Me->Burden=.42f;break;
    case EStage::Last:Goal.Reset();SetDownFrom=LakeStoryMotion::Cradle(*Me);ShotAt=5;break;
    case EStage::Done:Goal.Reset();ShotAt=-1;break;
    }
    UE_LOG(LogTemp,Display,TEXT("NIGHT enters %s"),StageName[int32(To)]);
}
ANightCatch::FHands ANightCatch::Auto(float Dt)
{
    // Plays the mission by itself for the tests. It gets the first cast, the squall and the patrol wrong once each on purpose.
    FHands H;AController* C=Me->GetController();if(!C)return H;
    const FVector Here=Me->GetActorLocation();
    const auto Walk=[&](const FVector2D& To){Me->AddMovementInput(FVector(To-FVector2D(Here),0).GetSafeNormal());Gaze=FVector(To,Here.Z+20);};
    const auto Steer=[&](float To){return FMath::Clamp(FMath::FindDeltaAngleDegrees(Ship.Head,To)/9,-1.f,1.f);};
    const bool bBeat=int32(In*5)!=int32((In-Dt)*5);
    if(Story->Choices.Num()&&bBeat)H.Pick=Story->Choices.Num()>1&&int32(In*5)%3?int32(In*7)%Story->Choices.Num():Story->Choices.Num()-1;
    const FVector Boatside=FVector(Town(Mooring.X+1.5f,Mooring.Y+2.4f),0);
    switch(Stage)
    {
    case EStage::Meet:if(In>2.5f)Walk(FVector2D(Ground(Town(HananWaits.X+2,HananWaits.Y))));break;
    case EStage::Load:
        if(!Story->Holding(Openings[0]))break;
        if(Holding<0){int32 I=0;while(I<2&&(Loaded&(1<<I)))++I;const FVector G=Goods[I]->GetComponentLocation();Walk(FVector2D(G));H.bUse=Near(G,150);}
        else{Walk(FVector2D(Boatside));H.bUse=Near(Boatside,140);}
        break;
    case EStage::FillLamp:case EStage::Board:if(Near(Boatside,140)){H.bHold=Stage==EStage::FillLamp;H.bUse=true;Gaze=Ship.At().TransformPosition(LampHangs);}else Walk(FVector2D(Boatside));break;
    case EStage::Row:case EStage::RowOut:H.Pull=1;{const FVector Way[]={{113500,66000,0},{108000,70000,0},{100000,72200,0},FVector(FishAt,0)};if(Turning<3&&FVector::Dist2D(Ship.Pos,Way[Turning])<1200)++Turning;H.Turn=Steer(float((Way[Turning]-FVector(Ship.Pos.X,Ship.Pos.Y,0)).Rotation().Yaw));}Gaze=Ship.At().TransformPosition({-20,0,135})+FRotator(0,Ship.Head,0).Vector()*200;break;
    case EStage::Cast:case EStage::CastAgain:
        Gaze=Shoal->GetComponentLocation();
        if(NetAt==ENet::Winding)H.bHold=!(Wound>(Fails==0?.2f:.74f)&&Wound<(Fails==0?.5f:.82f));
        else if(NetAt==ENet::Ready)H.bHold=In>2;
        else if(NetAt==ENet::Hauling&&bBeat){H.bLeft=!bLastLeft;H.bRight=bLastLeft;}
        break;
    case EStage::Sail:H.bHold=true;Gaze=Ship.At().TransformPosition({40,0,260});break;
    case EStage::Squall:Gaze=Ship.At().TransformPosition(In>20?FVector(700,900,20):FVector(900,0,130));if(In>30&&ShotAt==-1){Shot(TEXT("Waves"));ShotAt=-2;}if(Fails>1){H.Turn=Steer(IntoWaves);H.bHold=Gauge>.3f&&FMath::Abs(H.Turn)<.6f;}break;
    case EStage::LastHaul:if(bBeat){H.bLeft=!bLastLeft;H.bRight=bLastLeft;}Gaze=Ship.At().TransformPosition({30,220,0});break;
    case EStage::Cut:H.bHold=!bCut;if(bCut&&bBeat){H.bLeft=!bLastLeft;H.bRight=bLastLeft;}Gaze=Ship.At().TransformPosition({60,190,0});break;
    case EStage::Belt:H.bUse=In>3;Gaze=Ship.At().TransformPosition(EzraLies);break;
    case EStage::LampOut:H.bUse=In>1&&Fails>2;Gaze=GuardPos+FVector(0,0,150);break;
    case EStage::Drift:Gaze=GuardPos+FVector(0,0,150);break;
    case EStage::Carry:
        {
            const FVector2D Way[]={Town(-27,-11.4f),Town(ShedDoor.X,ShedDoor.Y-.4f),Town(ShedBed.X-.5f,ShedBed.Y-1.1f)};
            if(Leg<2&&FVector2D::Distance(FVector2D(Here),Way[Leg])<70)++Leg;
            Walk(Way[Leg]);H.bUse=Near(FVector(Town(ShedBed.X,ShedBed.Y),0),190);break;
        }
    default:break;
    }
    if(Stage==EStage::Meet||Stage==EStage::Talk||Stage==EStage::Last)Gaze=Hanan.Actor.IsValid()?Hanan.Actor->GetActorLocation()+FVector(0,0,150):Gaze;
    const FVector From=Here+FVector(0,0,72);
    if(!Gaze.IsZero())C->SetControlRotation(FMath::RInterpTo(C->GetControlRotation(),(Gaze-From).Rotation(),Dt,5));
    if(In>(bPictures?200:140)){UE_LOG(LogTemp,Error,TEXT("NIGHT stuck in %s at %.0f,%.0f,%.0f waiting for '%s'"),StageName[int32(Stage)],Here.X,Here.Y,Here.Z,*Story->Held);FPlatformMisc::RequestExit(false);In=-1e6;}
    return H;
}
void ANightCatch::Play(const FHands& H,float Dt)
{
    Prompt.Reset();Bar=-1;
    const FVector Side=Ship.At().TransformPosition({-60,0,0});
    const auto Hold=[&](const TCHAR* Say,float Seconds){Prompt=Say;Meter=H.bHold?Meter+Dt/Seconds:FMath::Max(0.f,Meter-Dt);Bar=Meter;BarLow=BarHigh=0;return Meter>=1;};
    switch(Stage)
    {
    case EStage::Meet:
        if(Near(FVector(Town(HananWaits.X,HananWaits.Y),0),420))
        {
            TArray<FString> Waits;for(const TCHAR* W:Openings)Waits.Add(W);
            if(!Story->Begin(TEXT("m1_harbor"),Waits)){Destroy();return;}
            Enter(EStage::Load);Goal=TEXT("Talk with your father and brother");
        }
        break;
    case EStage::Load:
        if(!Story->Holding(Openings[0]))break;
        Goal=TEXT("Carry the net, the oars and the lamp to the boat");
        if(Holding<0){for(int32 I=0;I<3;++I)if(!(Loaded&(1<<I))&&Near(Goods[I]->GetComponentLocation(),190))
        {
            Prompt=FString::Printf(TEXT("E   Pick up %s"),GoodsName[I]);
            if(H.bUse){Holding=I;LoadFrom=Goods[I]->GetComponentTransform();LoadTime=0;bStowing=false;}
            break;
        }}
        else
        {
            const FTransform Rest[]={FTransform(FRotator::ZeroRotator,FVector(-110,-26,-12),FVector(.8f)),FTransform(FRotator(0,-3,0),FVector(-250,-49,61)),FTransform(FRotator::ZeroRotator,LampHangs-FVector(0,0,7),FVector(1.7f))};
            const FTransform Grip[]={FTransform(FRotator::ZeroRotator,FVector(48,0,9),FVector(.6f)),FTransform(FRotator(0,90,0),FVector(42,-37,14)),FTransform(FRotator::ZeroRotator,FVector(41,0,10),FVector(1.7f))};
            auto* Item=Goods[Holding].Get();
            if(!bStowing&&LoadTime>=.7f&&Near(Side,330))
            {
                Prompt=FString::Printf(TEXT("E   Put %s in the boat"),GoodsName[Holding]);
                if(H.bUse){bStowing=true;LoadFrom=Item->GetComponentTransform();LoadTime=0;Prompt.Reset();}
            }
            LoadTime+=Dt;
            const FTransform Target=bStowing?Rest[Holding]*Hull->GetComponentTransform():Grip[Holding]*LakeStoryMotion::Frame(*Me);
            const FTransform Pose=LakeStoryMotion::Transfer(LoadFrom,Target,(LoadTime-.1f)/(bStowing?.76f:.60f),bStowing?52.f:12.f);
            Item->SetWorldTransform(Pose);
            const float Support=bStowing?1-Slide(.12f,.49f,LoadTime):Slide(0,.34f,LoadTime);
            LakeStoryMotion::Support(*Me,Holding==1?Pose.TransformPosition({37,0,0}):Pose.GetLocation(),Holding==2?8:24,Support);
            if(bStowing&&LoadTime>=.86f)
            {
                Item->AttachToComponent(Hull,FAttachmentTransformRules::KeepWorldTransform);
                Item->SetRelativeTransform(Rest[Holding]);
                Loaded|=1<<Holding;Holding=-1;bDone=Loaded==7;
            }
        }
        break;
    case EStage::FillLamp:
        if(!Story->Holding(Openings[1]))break;
        {
            // Lift it to the lamp while he pours, and set it back after.
            const bool bPours=!bDone&&H.bHold&&Near(Side,330);
            const FVector At=bPours?LampHangs+FVector(-20,0,6):JugletRests;
            Juglet->SetRelativeLocation(FMath::VInterpTo(Juglet->GetRelativeLocation(),At,Dt,6));
            Juglet->SetRelativeRotation(FMath::RInterpTo(Juglet->GetRelativeRotation(),FRotator(bPours?-70:0,0,0),Dt,6));
        }
        if(Near(Side,330)&&!bDone&&Hold(TEXT("Hold E   Pour oil into the lamp"),2)){SetLamp(true);bDone=true;}
        break;
    case EStage::Board:
        if(!bBoarding)
        {
            if(!Story->Holding(Openings[2])||!Near(Side,330))break;
            Prompt=TEXT("E   Get in");
            if(!H.bUse)break;
            bBoarding=true;Prompt.Reset();
        }
        Fade=1;Me->ConsumeMovementInputVector();Me->GetCharacterMovement()->StopMovementImmediately();
        if(Dark>=.999f)
        {
            bAboard=bDone=true;Me->bSeated=true;Me->SetActorEnableCollision(false);Me->GetCharacterMovement()->SetMovementMode(MOVE_None);
            Goods[1]->SetVisibility(false);Rigged->SetVisibility(true);Bare->SetVisibility(false);
            for(int32 I=0;I<2;++I)Goods.Add(Piece(TEXT("Oar"),Hull,FTransform::Identity));
            if(AController* C=Me->GetController())C->SetControlRotation(FRotator(-4,Ship.Head,0));
        }
        break;
    case EStage::Row:bDone=FVector::Dist2D(Ship.Pos,FVector(Town(Mooring.X,Mooring.Y),0))>Clear*100;if(In<14)Prompt=TEXT("W   Pull     A D   Steer");break;
    case EStage::RowOut:
        {
            const float Far=FVector2D::Distance(FVector2D(Ship.Pos),FishAt)/100;bDone=Far<16;
            if(Far<120)Goal=TEXT("Row to where the water steams");
        }
        break;
    case EStage::Cast:case EStage::CastAgain:Fish(H,Dt);break;
    case EStage::Sail:if(Story->Holding(Openings[7])&&!bDone&&Hold(TEXT("Hold E   Let the sail down"),1.6f)){bSailUp=false;Rigged->SetVisibility(false);Bare->SetVisibility(true);bDone=true;}break;
    case EStage::Squall:
        {
            const float Off=FMath::Abs(FMath::FindDeltaAngleDegrees(Ship.Head,IntoWaves));
            Gauge+=Dt*(.012f+.075f*FMath::Clamp((Off-14)/50,0.f,1.f));if(H.bHold)Gauge-=.06f*Dt;
            Gauge=FMath::Max(0.f,Gauge);Prompt=TEXT("A D   Bow into the waves     Hold E   Bail");
            if((Survived+=Dt)>Gale)bDone=true;
            else if(Gauge>=1){++Fails;Fade=1;Card=TEXT("The boat goes over. The squall begins again.");CardLeft=4;Ship.Head=IntoWaves-35;Ship.Spin=0;Survived=0;Gauge=.12f;UE_LOG(LogTemp,Display,TEXT("NIGHT capsized, starts again"));}
        }
        break;
    case EStage::LastHaul:
        if(!Story->Holding(Openings[9]))break;
        Haul(H,Dt);if(Pulled>=.62f)bDone=true;
        {
            const float Pull=Slide(0,.62f,Pulled);
            Net->SetVisibility(true);Net->SetWorldLocation(Ship.At().TransformPosition(FMath::Lerp(FVector(40,620,6),FVector(70,232,8),Pull)));
            Net->SetWorldScale3D(FMath::Lerp(FVector(.62f,.5f,.35f),FVector(.46f,.30f,.75f),Pull));Net->SetWorldRotation(FRotator(0,Ship.Head,0));
        }
        break;
    case EStage::Cut:
        if(!Story->Holding(Openings[10]))break;
        if(!bCut){if(Hold(TEXT("Hold E   Cut him out of the net"),3)){bCut=true;Goal=TEXT("Drag him aboard");Net->SetVisibility(false);}}
        else if(Haul(H,Dt))bDone=true;
        break;
    case EStage::Belt:if(Story->Holding(Openings[11])){Prompt=TEXT("E   Look in his belt");bDone|=H.bUse;}break;
    case EStage::LampOut:
        if(!Story->Holding(Openings[13]))break;
        Prompt=TEXT("E   Put out the lamp");if(H.bUse){SetLamp(false);bDone=true;}break;
    case EStage::Home:
        // Leave the patrol's final line and Hanan's reply on the water.
        // The next wait point belongs to the harbor after the time cut.
        if(!Story->Holding(Openings[15])){In=0;break;}
        Fade=1;
        if(In>2.2f&&!bOpened)
        {
            bOpened=true;bAboard=false;Ship.Pos=FVector(Town(Mooring.X,Mooring.Y),0);Ship.Head=LastHead=Seaward+180;Ship.Speed=Ship.Spin=0;Guard->SetVisibility(false,true);
            Now=Want=Dawn;Me->bSeated=false;Me->SetActorEnableCollision(true);Me->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
            Me->TeleportTo(Ground(Town(-22.5f,-11))+FVector(0,0,95),FRotator::ZeroRotator);
            if(AController* C=Me->GetController())C->SetControlRotation((FVector(Town(ShedDoor.X,ShedDoor.Y),0)-FVector(Town(-22.5f,-11),0)).Rotation());
            Hanan.Stand(Ground(Town(-27,-10.6f)),180);Eleazar.Stand(Ground(Town(-24.6f,-11.2f)),180);
            // A lamp is burning in the shed.
            const FVector Shelf(Town(-33.9f,-4.8f),147);
            for(USceneComponent* C:TArray<USceneComponent*>{Goods[2].Get(),Lamp.Get(),Flame.Get()}){C->AttachToComponent(RootComponent,FAttachmentTransformRules::KeepWorldTransform);C->SetWorldLocation(Shelf+FVector(0,0,C==Goods[2].Get()?1:11));}
            SetLamp(true);
            Card=TEXT("Before dawn");CardLeft=3.5f;
        }
        if(In>3.4f)bDone=true;
        break;
    case EStage::Carry:
        if(Near(FVector(Town(ShedBed.X,ShedBed.Y),0),230)&&Story->Holding(Openings[16])){Prompt=TEXT("E   Lay him down");bDone|=H.bUse;}break;
    case EStage::Last:
        if(!Story->bOver||In<1.15f)break;
        Enter(EStage::Done);Card=TEXT("A Good Night's Catch");CardLeft=3;
        UE_LOG(LogTemp,Display,TEXT("NIGHT in the shed: floor %.0f, Hanan %.0f, Eleazar %.0f, the man %.0f, you %.0f"),Ground(Town(ShedBed.X,ShedBed.Y)).Z,Hanan.Actor->GetActorLocation().Z,Eleazar.Actor->GetActorLocation().Z,Ezra.Actor->GetActorLocation().Z,Me->GetActorLocation().Z-88);
        UE_LOG(LogTemp,Display,TEXT("NIGHT finished: lines %d, clues %d, trust in Hanan %d, in Eleazar %d, restarts %d"),Story->Lines,Story->Journal.Num(),Story->Number(TEXT("trust_hanan")),Story->Number(TEXT("trust_eleazar")),Fails);
        break;
    case EStage::Done:
        if(In<2.6f)Fade=1;
        else if(!bCut){}
        else
        {
            bCut=false;Now=Want=Day;for(FLakePerson* P:{&Hanan,&Eleazar,&Ezra})if(P->Actor.IsValid())P->Actor->Destroy();
            if(!bAuto||FParse::Param(FCommandLine::Get(),TEXT("LakeBoth")))
            {
                // The next mission starts when he goes back to the boat.
                AMarketMorning* Next=GetWorld()->SpawnActorDeferred<AMarketMorning>(AMarketMorning::StaticClass(),FTransform::Identity);
                Next->Story=Story;Story->Saves(2,6);Next->FinishSpawning(FTransform::Identity);Destroy();return;
            }
        }
        break;
    default:break;
    }
    if(bAuto&&Stage==EStage::Done&&In>9){FPlatformMisc::RequestExit(false);In=-1e6;}
    const int32 Gate=int32(Stage)-1;
    if(bDone&&Gate>=0&&Gate<UE_ARRAY_COUNT(Openings)&&Story->Holding(Openings[Gate])){Story->Go();Enter(EStage(int32(Stage)+1));}
}
bool ANightCatch::Haul(const FHands& H,float Dt)
{
    Prompt=TEXT("A   D   Haul, hand over hand");Bar=Pulled;BarLow=BarHigh=0;
    Breath=FMath::Min(1.f,Breath+.30f*Dt);
    if((H.bLeft&&!bLastLeft)||(H.bRight&&bLastLeft))
    {
        bLastLeft=H.bLeft;
        if(Breath<.08f){Pulled=FMath::Max(0.f,Pulled-.10f);Breath=.35f;}      // hauled too fast, and the rope runs back
        else{Pulled+=.075f;Breath-=.09f;}
    }
    return Pulled>=1;
}
void ANightCatch::Fish(const FHands& H,float Dt)
{
    const float Way=Ship.Head+34*FMath::Sin(Clock*.16f)+18;
    if(NetAt==ENet::Ready||NetAt==ENet::Winding){Shoal->SetVisibility(true);Shoal->SetWorldLocation(FVector(FVector2D(Ship.Pos)+FVector2D(FRotator(0,Way,0).Vector())*880,7));}
    switch(NetAt)
    {
    case ENet::Ready:Prompt=TEXT("Hold the left mouse button to swing the net, and let go to throw");if(H.bHold){NetAt=ENet::Winding;Wound=0;}break;
    case ENet::Winding:
        Prompt=TEXT("Let go in the bright part, over the fish");Wound=FMath::Fmod(Wound+Dt/1.7f,1.f);Bar=Wound;BarLow=.68f;BarHigh=.88f;
        if(!H.bHold)
        {
            const FVector From=Me->GetEye()->GetComponentLocation(),D=Me->GetControlRotation().Vector();
            const float Far=FMath::Clamp(D.Z<-.02f?float(-From.Z/D.Z)*float(FVector2D(D).Size()):1400.f,350.f,1400.f);
            NetFrom=From+FVector(0,0,-20);NetTo=FVector(FVector2D(From)+FVector2D(D).GetSafeNormal()*Far,0);Fly=0;NetAt=ENet::Flying;Net->SetVisibility(true);
        }
        break;
    case ENet::Flying:
        {
            Fly+=Dt/.9f;const float A=FMath::Min(Fly,1.f);const bool bWide=Wound>BarLow&&Wound<BarHigh;
            Net->SetWorldLocation(FMath::Lerp(NetFrom,NetTo,A)+FVector(0,0,230*A*(1-A)*4*.6f+8));Net->SetWorldScale3D(FVector(FMath::Lerp(.12f,bWide?1.f:.42f,Slide(.1f,.85f,A))));Net->SetWorldRotation(FRotator(0,240*A,0));
            if(Fly>.7f&&ShotAt>-2&&bWide&&Hauls==0){Shot(TEXT("Cast"));ShotAt=-2;}
            if(Fly<1.25f)break;
            const float Miss=FVector2D::Distance(FVector2D(NetTo),FVector2D(Shoal->GetComponentLocation()));
            if(bWide&&Miss<340){NetAt=ENet::Hauling;Pulled=0;Breath=1;Shoal->SetVisibility(false);}
            else{NetAt=ENet::Ready;Net->SetVisibility(false);++Fails;Story->Bark(TEXT("hanan"),TEXT("\"Too soon. Gather it up and try again.\""));UE_LOG(LogTemp,Display,TEXT("NIGHT bad cast at %.2f, %.0f cm off"),Wound,Miss);}
        }
        break;
    case ENet::Hauling:
        if(bDone)break;
        Net->SetWorldLocation(FMath::Lerp(NetTo,Ship.At().TransformPosition({0,130,40}),Pulled)+FVector(0,0,4));Net->SetWorldScale3D(FVector(FMath::Lerp(.9f,.35f,Pulled)));
        if(Haul(H,Dt)){Net->SetVisibility(false);Catch[FMath::Min(Hauls,1)]->SetVisibility(true);++Hauls;bDone=true;}
        break;
    }
}

// ---- boat, water, light ----
void ANightCatch::Sail(const FHands& H,float Dt)
{
    const bool bRows=bAboard&&(Stage==EStage::Row||Stage==EStage::RowOut||Stage==EStage::Drift),bStorm=Stage==EStage::Squall;
    float Pull=bRows?H.Pull:0,Turn=bRows||bStorm?H.Turn:0;if(bStorm&&H.bHold)Turn*=.5f;
    Ship.Speed+=(Pull*(bSailUp?150:110)-Ship.Speed*.42f)*Dt;if(!bRows)Ship.Speed*=FMath::Exp(-.5f*Dt);
    float Shove=0;if(bStorm)Shove=17*FMath::Sin(.71f*Clock)+11*FMath::Sin(1.63f*Clock+1);
    if(bStorm)Shove+=FMath::Clamp(FMath::FindDeltaAngleDegrees(IntoWaves,Ship.Head)*.22f,-9.f,9.f);      // side on, the waves turn her further
    Ship.Spin=FMath::FInterpTo(Ship.Spin,Turn*(bStorm?34:21)+Shove,Dt,2.2f);Ship.Head+=Ship.Spin*Dt;
    if(bAboard)
    {
        FVector To=Ship.Pos+FRotator(0,Ship.Head,0).Vector()*Ship.Speed*Dt;if(Stage==EStage::Drift)To+=FVector(14,9,0)*Dt;
        const FVector Bow=To+FRotator(0,Ship.Head,0).Vector()*(Ship.Speed>=0?430:-430);
        FHitResult Hit;FCollisionQueryParams Skip;Skip.AddIgnoredActor(Me);
        if(GetWorld()->LineTraceSingleByChannel(Hit,Bow+FVector(0,0,220),Bow-FVector(0,0,900),ECC_Pawn,Skip)&&Hit.ImpactPoint.Z>-38)Ship.Speed*=-.25f;else Ship.Pos=To;
    }
    Float(Ship,Dt);
    if(Goods.Num()>=5)
    {
        const float Power=FMath::Clamp(FMath::Abs(Pull)+FMath::Abs(Turn)*.5f,0.f,1.f);Stroke+=Dt*(Pull<0?-3.f:3.f)*Power;
        for(int32 I=0;I<2;++I)Oar(Goods[3+I],Ship,I?1:-1,Power,Stroke);
    }
}
void ANightCatch::ToShed(FLakePerson& P,int32& At,bool bFirst,float Dt)
{
    // Through the gate and the doorway, then to his place by the mat.
    const FVector2D Way[]={Town(ShedDoor.X,ShedDoor.Y+.3f),Town(-36,-5.9f),bFirst?Town(-36.35f,-3.72f):Town(-34.7f,-5.65f)};
    if(P.Go(FVector(Way[At],0),bFirst?150:165,Dt))
    {
        if(At<2)++At;
        else P.Face(Me->GetActorLocation(),Dt);
    }
}
void ANightCatch::Seat(float Dt)
{
    const FTransform B=Ship.At();
    const float Turned=FMath::FindDeltaAngleDegrees(LastHead,Ship.Head);LastHead=Ship.Head;
    if(bAboard)
    {
        // He stands at the rail to cast and to haul, and sits to row.
        const bool bStands=Stage==EStage::Cast||Stage==EStage::CastAgain||Stage==EStage::LastHaul||Stage==EStage::Cut;
        Rise=FMath::FInterpConstantTo(Rise,bStands?1:0,Dt,1.1f);Aft=FMath::FInterpConstantTo(Aft,Stage>EStage::Cut?1:0,Dt,.5f);
        Me->SetActorLocation(B.TransformPosition(FMath::Lerp(Bench,AtRail,Slide(0,1,Rise)))+FVector(0,0,4));
        if(AController* C=Me->GetController())
        {
            FRotator R=C->GetControlRotation();R.Yaw+=Turned;
            const float A=FMath::DegreesToRadians(R.Yaw-Ship.Head);R.Roll=.45f*(Ship.Roll*FMath::Cos(A)-Ship.Pitch*FMath::Sin(A));C->SetControlRotation(R);
        }
        const FQuat Lean=(FRotator(Ship.Pitch,Ship.Head,Ship.Roll).Quaternion()*FRotator(0,Ship.Head,0).Quaternion().Inverse());const FQuat Half=FQuat::Slerp(FQuat::Identity,Lean,.6f);
        const bool bAtSide=Stage==EStage::Cut||Stage==EStage::LastHaul;
        Hanan.Step(false);Eleazar.Step(false);
        // They watch the lake, and turn to whoever they speak to.
        const bool bSays=!Story->Words.IsEmpty(),bHanan=bSays&&Story->Speaker==TEXT("hanan"),bEleazar=bSays&&Story->Speaker==TEXT("eleazar");
        HananYaw=FMath::FInterpTo(HananYaw,bHanan?170:bAtSide?75:-60,Dt,2.5f);EleazarYaw=FMath::FInterpTo(EleazarYaw,bEleazar?190:bAtSide?95:50,Dt,2.5f);
        Hanan.Stand(B.TransformPosition(HananStands),Ship.Head+HananYaw,Half);Eleazar.Stand(B.TransformPosition(FMath::Lerp(EleazarStands,EleazarMoves,Slide(0,1,Aft))),Ship.Head+EleazarYaw,Half);
        if(Stage>=EStage::Cut)
        {
            // Same heading throughout the lift. Carry the last tug into the belt dialogue.
            RescueLift=FMath::FInterpConstantTo(RescueLift,Stage==EStage::Cut?(bCut?FMath::Min(1.f,Pulled):0.f):1.f,Dt,.78f);
            const float Up=Slide(0,1,RescueLift);
            const FVector Centre=FMath::Lerp(FVector(70,195,-6),EzraLies,Up)+FVector(0,0,440*Up*(1-Up));
            Ezra.Lie(B.TransformPosition(Centre),B.TransformVector({-1,0,.05}),B.TransformVector({0,-.2*(1-Up),1}));
        }
        return;
    }
    if(Stage==EStage::Carry)
    {
        LakeStoryMotion::Bear(*Me,Ezra,LakeStoryMotion::Cradle(*Me),1);
        const float Along=FVector2D::Distance(FVector2D(Me->GetActorLocation()),Town(ShedBed.X,ShedBed.Y));
        ToShed(Hanan,HananLeg,true,Dt);if(Along<1900)ToShed(Eleazar,EleazarLeg,false,Dt);
        return;
    }
    if(Stage>=EStage::Last&&Stage<EStage::Done)
    {
        const FVector Bed(Town(ShedBed.X,ShedBed.Y),0);const float Floor=Ground(FVector2D(Bed)).Z;
        const auto Mat=LakeStoryMotion::Litter(FVector(Bed.X,Bed.Y,Floor+14),FVector(Town(0,1)-Town(0,0),0));
        LakeStoryMotion::Bear(*Me,Ezra,LakeStoryMotion::Transfer(SetDownFrom,Mat,In/1.15f,7),1-Slide(.3f,.95f,In));
        if(In>=1.15f)Me->Burden=1;
        ToShed(Hanan,HananLeg,true,Dt);ToShed(Eleazar,EleazarLeg,false,Dt);
    }
}
void ANightCatch::Patrol(float Dt)
{
    if(Stage!=EStage::LampOut&&Stage!=EStage::Drift&&!(Stage==EStage::Home&&!bOpened))return;
    GuardPos-=Wind*(Stage==EStage::LampOut?130:330)*Dt;
    const FVector W=Wave(FVector2D(GuardPos));Guard->SetWorldLocationAndRotation(FVector(GuardPos.X,GuardPos.Y,W.Z),(-Wind).Rotation());
    BeamYaw=58*FMath::Sin(In*.85f);GuardBeam->SetRelativeRotation(FRotator(-5,BeamYaw,0));
    const FVector2D Gap=FVector2D(Ship.Pos-GuardPos);const float Far=Gap.Size(),Off=FMath::Abs(FMath::FindDeltaAngleDegrees((-Wind).Rotation().Yaw+BeamYaw,FMath::RadiansToDegrees(FMath::Atan2(Gap.Y,Gap.X))));
    if(Stage==EStage::LampOut&&Story->Holding(Openings[13])&&bLamp)Seen+=Dt/12;
    if(Stage==EStage::Drift)
    {
        if(Far<2400&&Off<10)Seen+=Dt/1.6f;                       // caught in the lamp for longer than a sweep
        else if(Far<4200&&FMath::Abs(Ship.Speed)>90)Seen+=Dt/2.5f;     // oars can be heard
        else Seen=FMath::Max(0.f,Seen-Dt*.2f);
        if(FVector::DotProduct(GuardPos-Ship.Pos,Wind)<-1300)bDone=true;
    }
    if(Seen>=1&&!bDone)
    {
        ++Fails;Seen=0;Fade=1;Card=TEXT("They saw you. The patrol comes again.");CardLeft=4;SetLamp(true);Ship.Speed=0;
        GuardPos=Ship.Pos+Wind*6200+FVector(-Wind.Y,Wind.X,0)*1500;UE_LOG(LogTemp,Display,TEXT("NIGHT seen, starts again"));
    }
    // After a restart the lamp has to go out again, though his father has already said so.
    if(Stage==EStage::Drift&&bLamp){Prompt=TEXT("E   Put out the lamp");Goal=TEXT("Put out the lamp");}
}
void ANightCatch::Light(float Dt)
{
    Shine(Dt);
    Haze->SetVisibility(Now.Haze>.01f);Haze->SetFogDensity(.05f*Now.Haze);
    const FVector From=Me->GetEye()->GetComponentLocation();
    const auto Set=[](UDynamicMeshComponent* C,const TCHAR* Name,float V){if(C)if(UMaterialInstanceDynamic* M=Cast<UMaterialInstanceDynamic>(C->GetMaterial(0)))M->SetScalarParameterValue(Name,V);};
    Rain->SetVisibility(Now.Rain>.02f);Rain->SetWorldLocationAndRotation(From,FRotator(9*Now.Rain,0,0));Set(Rain,TEXT("Amount"),Now.Rain);
    const float Flicker=1+.09f*FMath::Sin(Clock*11.3f)+.06f*FMath::Sin(Clock*23.1f+1);Lamp->SetIntensity(6*Flicker);GuardLamp->SetIntensity(14*Flicker);
    for(UDynamicMeshComponent* C:Cards)C->SetWorldRotation((From-C->GetComponentLocation()).Rotation());
}
void ANightCatch::Tick(float Dt)
{
    Super::Tick(Dt);
    if(!Me)return;
    Dt=FMath::Min(Dt,.1f);Clock+=Dt;In+=Dt;CardLeft-=Dt;
    Timing();
    Fade=0;
    const FHands H=Read(Dt);
    if(H.Pick>=0)Story->Pick(H.Pick);
    if(Dark<.7f)Story->Tick(Dt,H.bNext);
    Play(H,Dt);
    if(!IsValid(this)||IsActorBeingDestroyed())return;
    if(Stage==EStage::Drift&&bLamp&&(H.bUse||(bAuto&&In>1)))SetLamp(false);
    Patrol(Dt);Sail(H,Dt);Seat(Dt);Water({&Ship},bAboard||FVector::Dist2D(Me->GetActorLocation(),Ship.Pos)<4000);Light(Dt);
    Dark=FMath::FInterpConstantTo(Dark,CardLeft>2.4f&&Stage!=EStage::Home?1:Fade,Dt,.8f);
    if(ShotAt>0&&In>ShotAt){ShotAt=-1;Shot(*ShotName);}
}
