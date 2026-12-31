#include "LakeRegion.h"
#include "LakeTerrain.h"
#include "UObject/StrongObjectPtr.h"
#include "LakeContact.h"
#include "Components/PointLightComponent.h"
#include "Physics/Experimental/PhysScene_Chaos.h"
#include "Misc/ScopeExit.h"
#include "Animation/AnimSequence.h"
#include "Components/BoxComponent.h"
#include "LakeStory.h"
#include "LakeScene.h"
#include "LastPenny.h"
#include "MarketMorning.h"
#include "NightCatch.h"
#include "LakeTitle.h"
#include "LakeSound.h"
#include "Townsfolk.h"
#include "CanvasItem.h"
#include "Engine/Font.h"
#include "Engine/Texture2D.h"
#include "ImageUtils.h"
#include "Async/Async.h"
#include "Misc/ConfigCacheIni.h"
#include "Fonts/CompositeFont.h"
#include "Misc/Paths.h"
#include "Camera/CameraComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/VolumetricCloudComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Engine/ExponentialHeightFog.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Camera/CameraTypes.h"
#include "Misc/App.h"
#include "Engine/EngineTypes.h"
#include "Components/CapsuleComponent.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/StaticMesh.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "Misc/CommandLine.h"
#include "Modules/ModuleManager.h"
#include "RenderTimer.h"
#include "DynamicRHI.h"
#include "Scalability.h"
#include "UnrealClient.h"
#include "GameMapsSettings.h"
class FWitnessLakeModule final : public FDefaultModuleImpl
{
public:
    void StartupModule() override
    {
        // Development packages may still contain the old default. Explicit map URLs win.
        if(!GIsEditor && !IsRunningCommandlet())
            UGameMapsSettings::SetGameDefaultMap(TEXT("/Game/LakeRegion/LakeRegion.LakeRegion"));
    }
};
IMPLEMENT_MODULE(FWitnessLakeModule,WitnessLake);

namespace LakeClock
{
#include "../Witness/Timekeeping.inl"
}
#include "LakeMission.h"
#include "LakeShiftClock.inl"
#include "DayJob.h"
#include "UObject/UObjectAnnotation.h"
#include "Engine/GameViewportClient.h"
#include "Engine/PostProcessVolume.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/SkyLightComponent.h"
#include "RHI.h"
#include "RenderUtils.h"
#include "DynamicMesh/MeshNormals.h"
#include "LakeCraft.inl"
float LakeCounterRain(const UWorld* World){return LakeCraft::Rain(World);}
#include "LakeRoadRelief.inl"
#include "LakeMarketArt.inl"
#include "LakeHomeArt.inl"
#include "LakeRoofline.inl"
#include "LakeShoreArt.inl"
#include "LakeFootfall.inl"
#include "LakeWhistle.inl"
#include "LakeRescueTiming.inl"
#include "LakeView.inl"

namespace
{
    constexpr float Jog=480,Stroll=160,Wade=-90,Tall=88;
}
ALakeRoad::ALakeRoad(){PrimaryActorTick.bCanEverTick=false;}
ALakeTown::ALakeTown()
{
    PrimaryActorTick.bCanEverTick=false;
    RootComponent=CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
    RootComponent->SetMobility(EComponentMobility::Static);
}
void ALakeTown::BeginPlay()
{
    Super::BeginPlay();
    // Cloth isn't a floor. Keep the camera below its edge and stop bodies at
    // the front of the counter, leaving the walkable lane in between stalls.
    TInlineComponentArray<UInstancedStaticMeshComponent*> Parts(this);
    int32 Tables=0,Shades=0,Raised=0;
    for(auto* Part:Parts)
    {
        if(!Part->GetStaticMesh())continue;
        const FString MeshName=Part->GetStaticMesh()->GetName();
        // Two stacks on the synagogue street were baked before the
        // slope changed. The three stacks on its platform must stay level.
        // Land the two outside instances once, including their collision.
        if(MeshName==TEXT("SM_Blocks"))
        {
            for(int32 I=0;I<Part->GetInstanceCount();++I)
            {
                FTransform F;
                if(!Part->GetInstanceTransform(I,F,true))continue;
                const FVector Pos=F.GetLocation();
                const FVector2D TownAt=ALakeMission::Metres(Pos);
                if(TownAt.X<9. || TownAt.X>12. || TownAt.Y<31. || TownAt.Y>46.)continue;
                for(TActorIterator<ALandscapeProxy> Land(GetWorld());Land;++Land)
                {
                    if(!IsLakePlaySurface(**Land))continue;
                    const auto H=Land->GetHeightAtLocation(Pos);
                    if(!H.IsSet())continue;
                    double BedZ=*H;
                    // Bottom four blocks and the loose block at the side.
                    for(FVector Corner:{FVector(-55,0,0),FVector(55,5,0),FVector(-50,62,0),FVector(58,68,0),FVector(175,20,0)})
                        if(const auto Height=Land->GetHeightAtLocation(F.TransformPosition(Corner)))
                            BedZ=FMath::Min(BedZ,double(*Height));
                    const double Shift=FMath::Clamp(BedZ-2.-Pos.Z,-75.,0.);
                    if(Shift<-.5)
                    {
                        F.AddToTranslation(FVector(0,0,Shift));
                        const bool Placed=Part->UpdateInstanceTransform(I,F,true,true,true);
                        if(FParse::Param(FCommandLine::Get(),TEXT("LakeContactAudit")))
                            UE_LOG(LogTemp,Display,TEXT("LAKE stack %.1f %.1f base %.2f shift %.2f placed %d"),TownAt.X,TownAt.Y,Pos.Z,Shift,Placed);
                    }
                    break;
                }
            }
            continue;
        }
        const bool Counter=MeshName==TEXT("SM_Stall");
        if(!Counter&&!MeshName.StartsWith(TEXT("SM_Awning")))continue;
        for(int32 I=0;I<Part->GetInstanceCount();++I)
        {
            FTransform T;
            if(!Part->GetInstanceTransform(I,T,true))continue;
            auto Block=[&](FVector P,FVector Half,bool Solid)
            {
                auto* Box=NewObject<UBoxComponent>(this);
                Box->SetMobility(EComponentMobility::Static);
                Box->SetupAttachment(RootComponent);
                Box->SetRelativeTransform((FTransform(P)*T).GetRelativeTransform(GetActorTransform()));
                Box->InitBoxExtent(Half);
                Box->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
                Box->SetCollisionResponseToAllChannels(ECR_Ignore);
                Box->SetCollisionResponseToChannel(ECC_Camera,ECR_Block);
                if(Solid)Box->SetCollisionResponseToChannel(ECC_Pawn,ECR_Block);
                Box->CanCharacterStepUpOn=ECB_No;
                Box->SetGenerateOverlapEvents(false);
                Box->SetCanEverAffectNavigation(false);
                Box->RegisterComponent();
            };
            if(Counter)
            {
                Block({0,0,65},{128,90,75},true);
                ++Tables;
            }
            else
            {
                const FBox Bounds0=Part->GetStaticMesh()->GetBoundingBox();
                FVector C=Bounds0.GetCenter(),E=Bounds0.GetExtent();
                // The downhill edge of a stall can be half a metre lower than
                // a seller's feet. Lengthen the posts, keeping their bases fixed.
                double Uphill=0;
                FCollisionQueryParams IgnoreTown(NAME_None,false,this);
                for(double X:{-135.,0.,135.})for(double Y:{-112.,112.})
                {
                    const FVector P=T.TransformPosition({X,Y,0});
                    FHitResult Floor;
                    if(GetWorld()->LineTraceSingleByChannel(Floor,P+FVector(0,0,93),P-FVector(0,0,110),ECC_Pawn,IgnoreTown)
                        &&Floor.ImpactNormal.Z>.78&&Floor.GetComponent()&&Floor.GetComponent()->GetMobility()==EComponentMobility::Static)
                        Uphill=FMath::Max(Uphill,Floor.ImpactPoint.Z-P.Z);
                }
                FVector Size=T.GetScale3D();
                const double Needs=(Uphill+222.)/(MeshName==TEXT("SM_AwningReed")?210.:192.);
                if(Needs>Size.Z+.01)
                {
                    Size.Z=FMath::Min(Needs,1.51);
                    T.SetScale3D(Size);
                    if(Part->UpdateInstanceTransform(I,T,true,true,true))++Raised;
                }
                C.Z=Bounds0.Max.Z-23;
                Block(C,{E.X,E.Y,21},false);
                ++Shades;
            }
        }
    }
    if(Tables||Shades)UE_LOG(LogTemp,Display,TEXT("LAKE market clearance %d counters %d shades %d adjusted"),Tables,Shades,Raised);
}
#if WITH_EDITOR
int32 ALakeTown::Add(UStaticMesh* Mesh,const TArray<FTransform>& Places,bool bSolid,float FarthestCm)
{
    if(!Mesh||!Places.Num())return 0;
    const bool bFine=Mesh->IsNaniteEnabled();
    UInstancedStaticMeshComponent* Part=NewObject<UInstancedStaticMeshComponent>(this,
        bFine?UInstancedStaticMeshComponent::StaticClass():UHierarchicalInstancedStaticMeshComponent::StaticClass(),
        MakeUniqueObjectName(this,UInstancedStaticMeshComponent::StaticClass(),Mesh->GetFName()));
    Part->SetMobility(EComponentMobility::Static);
    Part->SetStaticMesh(Mesh);
    Part->SetupAttachment(RootComponent);
    Part->SetCollisionProfileName(bSolid?TEXT("BlockAll"):TEXT("NoCollision"));
    if(FarthestCm>0)Part->SetCullDistances(FarthestCm*.8f,FarthestCm);
    AddInstanceComponent(Part);
    Part->RegisterComponent();
    Part->AddInstances(Places,false,true);
    return Part->GetInstanceCount();
}
#endif
ALakeBounds::ALakeBounds(){PrimaryActorTick.bCanEverTick=false;}
ALakeGame::ALakeGame(){DefaultPawnClass=ALakeWalker::StaticClass();HUDClass=ALakeHUD::StaticClass();}
extern void LakeFinishTraderArrival(UWorld* World);
void ALakeGame::StartPlay()
{
    Super::StartPlay();
    // All town collision instances must be present before the first walk.
    // Integrate the first Chaos query tree at the end of level startup.
    ON_SCOPE_EXIT
    {
        UWorld* World=GetWorld();
        if(World && World->IsGameWorld() && !FParse::Param(FCommandLine::Get(),TEXT("LakeSkipPreflight")))
        {
            if(FPhysScene* Scene=World->GetPhysicsScene())
            {
                const double Began=FPlatformTime::Seconds();
                // Force the initial tree to finish, then consume its timestamp
                // so the external queue retires here, before we take input.
                // Restore normal time slicing for every subsequent simulation.
                TGuardConsoleVariable<int32> FullBuild(TEXT("p.Chaos.AccelerationStructureTimeSlicingMaxQueueSizeBeforeForce"),-1);
                Scene->Flush();
                Scene->Flush();
                UE_LOG(LogTemp,Display,TEXT("LAKE collision ready %.2f ms"),(FPlatformTime::Seconds()-Began)*1000.);
            }
        }
        if(World&&World->IsGameWorld())LakeFinishTraderArrival(World);
    };
    if(FParse::Param(FCommandLine::Get(),TEXT("LakeTrial")))return;
    // -LakeFree leaves the world open, with its people and no story.
    if(FParse::Param(FCommandLine::Get(),TEXT("LakeFree"))||FParse::Param(FCommandLine::Get(),TEXT("LakeTown"))){GetWorld()->SpawnActor<ATownDay>();return;}
    // -LakeMission=2 to 6 goes straight to that one. A player begins at the title.
    int32 Which=0;FParse::Value(FCommandLine::Get(),TEXT("LakeMission="),Which);
    if(Which>=4||FParse::Param(FCommandLine::Get(),TEXT("LakeSalt"))||FParse::Param(FCommandLine::Get(),TEXT("LakeLines"))||FParse::Param(FCommandLine::Get(),TEXT("LakeLaw"))||FParse::Param(FCommandLine::Get(),TEXT("LakeAsked"))||FParse::Param(FCommandLine::Get(),TEXT("LakeSight"))||FParse::Param(FCommandLine::Get(),TEXT("LakeTaxes"))||FString(FCommandLine::Get()).Contains(TEXT("LakePlay="))||(!ALakeMission::Opening().IsEmpty()&&ALakeMission::Opening()!=TEXT("title"))){ATownDay* Day=GetWorld()->SpawnActorDeferred<ATownDay>(ATownDay::StaticClass(),FTransform::Identity);Day->bAfter=true;Day->FinishSpawning(FTransform::Identity);}
    else if(Which==3||FParse::Param(FCommandLine::Get(),TEXT("LakePenny")))GetWorld()->SpawnActor<ALastPenny>();
    else if(Which==2||FParse::Param(FCommandLine::Get(),TEXT("LakeMorning")))GetWorld()->SpawnActor<AMarketMorning>();else if(Which==1||(ALakeMission::Tested()&&ALakeMission::Opening()!=TEXT("title")))GetWorld()->SpawnActor<ANightCatch>();else GetWorld()->SpawnActor<ALakeTitle>();
}

ALakeWalker::ALakeWalker()
{
    PrimaryActorTick.bCanEverTick=true;
    GetCapsuleComponent()->InitCapsuleSize(32,Tall);
    Eye=CreateDefaultSubobject<UCameraComponent>(TEXT("Eye"));
    Eye->SetupAttachment(GetCapsuleComponent());
    Eye->SetRelativeLocation(FVector(0,0,72));
    Eye->bUsePawnControlRotation=true;
    Eye->FieldOfView=85;
    GetCharacterMovement()->MaxWalkSpeed=Jog;
    GetCharacterMovement()->SetWalkableFloorAngle(48);
    GetCharacterMovement()->GetNavAgentPropertiesRef().bCanCrouch=true;
    GetCharacterMovement()->SetCrouchedHalfHeight(56);
    GetCharacterMovement()->MaxWalkSpeedCrouched=126;
}
void ALakeWalker::BeginPlay()
{
    Super::BeginPlay();
    Dry=GetActorLocation();
    for(TActorIterator<ALakeBounds> It(GetWorld());It;++It){Bounds=*It;break;}
    Trying=FParse::Param(FCommandLine::Get(),TEXT("LakeTrial"));
    Pictures=FParse::Param(FCommandLine::Get(),TEXT("LakePictures"));
    GConfig->GetBool(TEXT("Lake"),TEXT("Shoulder"),bShoulder,GGameUserSettingsIni);
    GConfig->GetBool(TEXT("Lake"),TEXT("Natural"),bNatural,GGameUserSettingsIni);
    LakeCraft::Start(GetWorld());
    if(FApp::CanEverRender())DressShore();
    // A lighter diffusion radius keeps eyes, nose and knuckles separate
    // in the backlit counter shots. Keep the selected rendering scale.
    if(FApp::CanEverRender()&&LakeCraft::Quality()&&bNatural)
    {
        auto SetDefault=[](const TCHAR* Key,float Value)
        {
            auto* V=IConsoleManager::Get().FindConsoleVariable(Key);
            if(V&&(V->GetFlags()&ECVF_SetByMask)<=ECVF_SetByScalability)
                V->Set(Value,ECVF_SetByGameSetting);
        };
        SetDefault(TEXT("r.Tonemapper.Sharpen"),.34f);
        SetDefault(TEXT("r.SSS.Scale"),.69f);
    }
    const bool bNight=ALakeMission::Tested();
    if(!Trying&&!bNight){if(FApp::CanEverRender())LakeCraft::Configure(GetWorld());return;}
    int32 Tier=2;FParse::Value(FCommandLine::Get(),TEXT("LakeQuality="),Tier);
    Scalability::FQualityLevels Quality;Quality.SetFromSingleQualityLevel(Tier);
    Scalability::SetQualityLevels(Quality);
    if(FApp::CanEverRender())LakeCraft::Configure(GetWorld());
    for(const TCHAR* Name:{TEXT("t.MaxFPS"),TEXT("r.VSync")})
        if(IConsoleVariable* Var=IConsoleManager::Get().FindConsoleVariable(Name))Var->Set(0,ECVF_SetByCode);
    if(IConsoleVariable* Blur=IConsoleManager::Get().FindConsoleVariable(TEXT("r.MotionBlurQuality")))Blur->Set(0,ECVF_SetByCode);
    if(!Trying)return;
    FString Spot=TEXT("Picture spots");
    Standing=FParse::Value(FCommandLine::Get(),TEXT("LakeSpots="),Spot)||FParse::Param(FCommandLine::Get(),TEXT("LakeSpots"));
    if(Standing)
    {
        for(TActorIterator<ALakeRoad> It(GetWorld());It;++It)if(It->RoadName==Spot)Route=It->Points;
        GetCharacterMovement()->SetMovementMode(MOVE_Flying);SetActorEnableCollision(false);
        return;
    }
    FString RoadName=TEXT("Shore road");FVector2D From(112573,58887),To(44900,137600);
    for(TActorIterator<ALakeRoad> It(GetWorld());It;++It)if(It->RoadName==RoadName)Route=It->Points;
    auto Nearest=[this](FVector2D P){int32 Best=0;for(int32 I=1;I<Route.Num();++I)
        if(FVector2D::DistSquared(FVector2D(Route[I]),P)<FVector2D::DistSquared(FVector2D(Route[Best]),P))Best=I;return Best;};
    if(FParse::Value(FCommandLine::Get(),TEXT("LakeRoute="),RoadName))
    {
        for(TActorIterator<ALakeRoad> It(GetWorld());It;++It)if(It->RoadName==RoadName){Route=It->Points;From=FVector2D(Route[0]);To=FVector2D(Route.Last());}
    }
    if(!Route.Num()){UE_LOG(LogTemp,Error,TEXT("LAKE no shore road in the map"));return;}
    const bool bWhole=RoadName!=TEXT("Shore road");
    const int32 A=bWhole?0:Nearest(From),B=bWhole?Route.Num()-1:Nearest(To);
    TArray<FVector> Part;for(int32 I=A;I!=B;I+=(B>A?1:-1))Part.Add(Route[I]);Part.Add(Route[B]);Route=MoveTemp(Part);
    float Speed=1500;FParse::Value(FCommandLine::Get(),TEXT("LakeSpeed="),Speed);
    GetCharacterMovement()->MaxWalkSpeed=Speed;GetCharacterMovement()->MaxAcceleration=8000;
    TeleportTo(Route[0]+FVector(0,0,Tall+60),FRotator::ZeroRotator);
    UE_LOG(LogTemp,Display,TEXT("LAKE trial of %d points at %.0f cm/s"),Route.Num(),Speed);
}
void ALakeWalker::PaceOnFoot(float Dt,bool bFast,bool bSlow,bool bPress)
{
    auto* Move=GetCharacterMovement();
    const float Pace=GetVelocity().Size2D();
    // Preserve authored speeds for path followers, the mount and swimming.
    // A live release still needs the same braking as the preceding press.
    static const bool Authored=ALakeMission::Tested();
    if(bRiding||bSwims||bSeated||SaddleMix>0.f||Authored)
    {
        Move->MaxAcceleration=2048;Move->BrakingDecelerationWalking=2048;
        Move->bUseSeparateBrakingFriction=false;
        Move->MaxWalkSpeed=(bSlow?Stroll:bFast?Jog*1.6f:Jog)*Burden;
        TurnStep=0;
        return;
    }
    TurnStep=bPress?.55f:FMath::Max(0.f,TurnStep-Dt);
    if(TurnStep<=0.f)
    {
        Move->MaxWalkSpeed=Jog*Burden;
        Move->MaxAcceleration=2048;Move->BrakingDecelerationWalking=2048;
        Move->bUseSeparateBrakingFriction=false;
        return;
    }
    const bool Hauling=Burden<.89f;
    const float Scale=Hauling?FMath::Min(1.f,Burden*1.65f):Burden;
    Move->MaxWalkSpeed=(bSlow?106.f:bFast&&!Hauling?528.f:174.f)*Scale;
    Move->MaxWalkSpeedCrouched=FMath::Min(108.f,Move->MaxWalkSpeed);
    // Set the first foot before lengthening into the run. Retain ground friction
    // for direction changes, but don't let its default 2x multiplier snap a stop.
    const float Run=FMath::SmoothStep(110.f,380.f,Pace);
    Move->bUseSeparateBrakingFriction=true;
    Move->BrakingFriction=.56f;
    Move->MaxAcceleration=(bFast&&!Hauling?810.f:bIsCrouched||bSlow?390.f:510.f)
        *FMath::Lerp(.76f,1.f,FMath::SmoothStep(0.f,56.f,Pace));
    Move->BrakingDecelerationWalking=FMath::Lerp(bIsCrouched||bSlow?412.f:568.f,1420.f,Run);
}
void ALakeWalker::Look(APlayerController* PC,float Dt)
{
    float X=0,Y=0;PC->GetInputMouseDelta(X,Y);
    AddControllerYawInput(X);AddControllerPitchInput(-Y);
    if(PC->WasInputKeyJustPressed(EKeys::V))
    {
        bShoulder=!bShoulder;
        GConfig->SetBool(TEXT("Lake"),TEXT("Shoulder"),bShoulder,GGameUserSettingsIni);
        GConfig->Flush(false,GGameUserSettingsIni);
    }
    if(!bSwims&&!bSeated&&!bRiding&&(PC->IsInputKeyDown(EKeys::LeftControl)||PC->IsInputKeyDown(EKeys::U)))Crouch();else UnCrouch();
    if(!bSeated&&(bIsCrouched||Eye->GetRelativeLocation().Equals(FVector(0,0,42))))
        Eye->SetRelativeLocation(FVector(0,0,bIsCrouched?42:72));
    LowTime=FMath::FInterpConstantTo(LowTime,bIsCrouched?1.f:0.f,Dt,bIsCrouched?2.85f:2.5f);
    LowPose=FMath::SmoothStep(0.f,1.f,LowTime);
    if(bSeated)return;
    const FRotationMatrix Way(FRotator(0,GetControlRotation().Yaw,0));
    const auto Down=[PC](const FKey& K){return PC->IsInputKeyDown(K)?1.f:0.f;};
    PaceOnFoot(Dt,Down(EKeys::LeftShift)>0,Down(EKeys::LeftAlt)>0,
        Down(EKeys::W)!=Down(EKeys::S)||Down(EKeys::D)!=Down(EKeys::A));
    if(bRiding)
    {
        GetCharacterMovement()->MaxWalkSpeed=(Down(EKeys::LeftShift)>0?680:315)*FMath::SmoothStep(.7f,1.f,SaddleMix);
    }
    AddMovementInput(Way.GetUnitAxis(EAxis::X),Down(EKeys::W)-Down(EKeys::S));
    AddMovementInput(Way.GetUnitAxis(EAxis::Y),Down(EKeys::D)-Down(EKeys::A));
    if(!bRiding&&PC->WasInputKeyJustPressed(EKeys::SpaceBar))Jump();
}
void ALakeWalker::KeepInside()
{
    FVector P=GetActorLocation();
    // He can wade, not walk the lake bed.
    const float Height=GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
    if(!bSwims&&P.Z-Height<Wade){P=FVector(Dry.X,Dry.Y,Dry.Z+Height-Tall);SetActorLocation(P);}
    else if(P.Z-Height>Wade+25)Dry=P+FVector(0,0,Tall-Height);
    if(!Bounds)return;
    const FString* Say=nullptr;
    if(P.Y<=Bounds->Low.Y)Say=&Bounds->North;else if(P.Y>=Bounds->High.Y)Say=&Bounds->South;
    else if(P.X<=Bounds->Low.X)Say=&Bounds->West;else if(P.X>=Bounds->High.X)Say=&Bounds->East;
    if(!Say)return;
    P.X=FMath::Clamp(P.X,Bounds->Low.X,Bounds->High.X);P.Y=FMath::Clamp(P.Y,Bounds->Low.Y,Bounds->High.Y);
    SetActorLocation(P);Notice=*Say;NoticeLeft=4;
}
void ALakeWalker::Trial(float Dt)
{
    if((Wait+=Dt)<8||Next>=Route.Num())return;          // shaders and textures settle first
    const FVector Here=GetActorLocation(),Goal=Route[Next];
    const FVector2D Way(Goal.X-Here.X,Goal.Y-Here.Y);
    if(AController* C=GetController())
    {
        const FRotator Face(-3,FMath::RadiansToDegrees(FMath::Atan2(Way.Y,Way.X)),0);
        C->SetControlRotation(FMath::RInterpTo(C->GetControlRotation(),Face,Dt,3));
    }
    AddMovementInput(FVector(Way.GetSafeNormal(),0));
    const double Ms=FApp::GetDeltaTime()*1000;
    if(Ms>500)return;                                  // the runner pauses the game when the card is hot
    Sum+=Ms;Worst=FMath::Max(Worst,Ms);++Frames;AllTime+=Ms;++AllFrames;
    Game+=FPlatformTime::ToMilliseconds(GGameThreadTime);Render+=FPlatformTime::ToMilliseconds(GRenderThreadTime);
    Card+=FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles());
    // A long leg uphill can take more than six seconds on foot.
    // Only time a stall when we stop making progress toward this point.
    const double Remaining=Way.Size();
    if(Remaining+10<BestRemaining){Stuck=0;BestRemaining=Remaining;}
    else Stuck+=Dt;
    if(Stuck>6)
    {
        UE_LOG(LogTemp,Error,TEXT("LAKE stuck at %.0f,%.0f,%.0f on the way to %.0f,%.0f,%.0f"),Here.X,Here.Y,Here.Z,Goal.X,Goal.Y,Goal.Z);
        FPlatformMisc::RequestExit(false);Next=Route.Num();return;
    }
    if(Remaining>=FMath::Clamp(GetCharacterMovement()->MaxWalkSpeed*Dt*1.5,40.,220.))return;
    BestRemaining=1.e12;Stuck=0;
    const double Off=Here.Z-Tall-Goal.Z;
    if(FMath::Abs(Off)>60)UE_LOG(LogTemp,Warning,TEXT("LAKE ground is %.0f cm from the road at point %d"),Off,Next);
    if(++Next%10==0||Next==Route.Num())
    {
        UE_LOG(LogTemp,Display,TEXT("LAKE leg=%d x=%.0f y=%.0f fps=%.1f worst=%.1f game=%.1f render=%.1f gpu=%.1f"),
            Leg++,Here.X/100,Here.Y/100,1000*Frames/Sum,Worst,Game/Frames,Render/Frames,Card/Frames);
        if(Pictures&&Leg%2==1)FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("lake%02d.png"),Shots++),false,false);
        Sum=Worst=Game=Render=Card=0;Frames=0;
    }
    if(Next>=Route.Num())
    {
        UE_LOG(LogTemp,Display,TEXT("LAKE arrived fps=%.1f over %.0f seconds"),1000*AllFrames/AllTime,AllTime/1000);
        FPlatformMisc::RequestExit(false);
    }
}
void ALakeWalker::Spots(float Dt)
{
    // Points come in pairs: where the camera stands, and what it looks at.
    if(Next+1>=Route.Num()){if(Wait>0){Wait=0;FPlatformMisc::RequestExit(false);}return;}
    if(Stuck==0)
    {
        SetActorLocation(Route[Next]-FVector(0,0,72));
        if(AController* C=GetController())C->SetControlRotation((Route[Next+1]-Route[Next]).Rotation());
    }
    Stuck+=Dt;Wait+=Dt;
    const double Settle=Next==0?14:5,Ms=FApp::GetDeltaTime()*1000;
    if(Stuck<Settle)return;
    if(Stuck<Settle+3)
    {
        if(Ms>500)return;
        Sum+=Ms;Worst=FMath::Max(Worst,Ms);++Frames;Card+=FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles());
        Render+=FPlatformTime::ToMilliseconds(GRenderThreadTime);
        return;
    }
    if(Frames)
    {
        UE_LOG(LogTemp,Display,TEXT("LAKE spot=%d fps=%.1f worst=%.1f render=%.1f gpu=%.1f"),Shots,1000*Frames/Sum,Worst,Render/Frames,Card/Frames);
        FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("spot%02d.png"),Shots++),false,false);
        Frames=0;Sum=Worst=Card=Render=0;
    }
    if(Stuck>Settle+3.6){Stuck=0;Next+=2;}
}
void ALakeWalker::Tick(float Dt)
{
    Super::Tick(Dt);
    NoticeLeft-=Dt;
    if(Standing){Spots(Dt);return;}
    if(Trying)Trial(Dt);
    else if(APlayerController* PC=Cast<APlayerController>(GetController()))Look(PC,Dt);
    if(!bSeated)KeepInside();
    if(!Trying&&!ALakeMission::Tested())Ride(Dt);
    if(bRiding&&Mount&&Mount->Root.IsValid())
    {
        // Resolve steering before the next movement update. A reversal
        // needs a turning step rather than a full-speed backwards slide.
        const FVector Intent=ConsumeMovementInputVector();
        const float Effort=FMath::Min(1.f,float(Intent.Size2D()));
        if(Effort>.01f&&SaddleMix>.7f)
        {
            const float Gap=FMath::Abs(FMath::FindDeltaAngleDegrees(BodyYaw,float(Intent.Rotation().Yaw)));
            const float Collect=FMath::SmoothStep(.70f,1.f,SaddleMix);
            const float TurnRate=(80.f+75.f*FMath::SmoothStep(4.f,55.f,Gap))*(.6f+.4f*Collect);
            BodyYaw=FMath::FixedTurn(BodyYaw,float(Intent.Rotation().Yaw),FMath::Min(.1f,Dt)*TurnRate);
            AddMovementInput(FRotator(0,BodyYaw,0).Vector(),Effort*(1.f-.88f*FMath::SmoothStep(18.f,99.f,Gap)));
        }
        else if(Effort<=.01f&&SaddleMix>.99f)
        {
            // Take a shortening step when releasing the reins. Use actual
            // velocity, so a wall, a break in input or a landing can't
            // restart a stopped animal. Collision remains authoritative.
            const FVector V=GetVelocity().GetSafeNormal2D();
            const float Top=GetCharacterMovement()->MaxWalkSpeed;
            const float Coast=float(GetVelocity().Size2D())-FMath::Max(950.f,Top*3.1f)*Dt;
            if(Coast>10.f&&Top>1.f)AddMovementInput(V,FMath::Min(1.f,Coast/Top));
        }
    }
    if(FApp::CanEverRender()){LakeCraft::Weather(this,Dt);LakeLife::Tick(this,Dt);Follow(Dt);LampTick(Dt);}
#if !UE_BUILD_SHIPPING
    else if(FParse::Param(FCommandLine::Get(),TEXT("LakeContactAudit")) &&
        FParse::Param(FCommandLine::Get(),TEXT("unattended")) && FString(FCommandLine::Get()).Contains(TEXT("-UserDir=")))
    {
        // Run the normal third-person contact proxy even when there is no viewport.
        const bool WasMade=bMade;
        Follow(Dt);
        if(!WasMade&&Traveller&&Traveller->Body.IsValid())
        {
            auto* Rig=Traveller->Body.Get();
            Rig->VisibilityBasedAnimTickOption=EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
            Rig->bEnableUpdateRateOptimizations=false;
            Rig->RegisterOnBoneTransformsFinalizedDelegate(FOnBoneTransformsFinalizedMultiCast::FDelegate::CreateWeakLambda(this,[this]()
            {
                if(!Traveller||!Traveller->Body.IsValid())return;
                auto* B=Traveller->Body.Get();
                const auto* Drive=Cast<ULakeContact>(B->GetAnimInstance());
                if(!Drive||!B->DoesSocketExist(TEXT("middle_01_r")))return;
                const auto& Pose=Drive->Target;
                const auto Print=[](const FVector& P){return FString::Printf(TEXT("%.3f,%.3f,%.3f"),P.X,P.Y,P.Z);};
                const auto Joint=[B](const TCHAR* N){return B->GetSocketTransform(N,RTS_Component).GetLocation();};
                for(int S=0;S<2;++S)
                {
                    const FVector Wrist=Joint(S?TEXT("hand_r"):TEXT("hand_l")),Elbow=Joint(S?TEXT("lowerarm_r"):TEXT("lowerarm_l"));
                    const FVector Forward=Joint(S?TEXT("middle_01_r"):TEXT("middle_01_l"))-Wrist;
                    const FVector Across=Joint(S?TEXT("pinky_01_r"):TEXT("pinky_01_l"))-Joint(S?TEXT("index_01_r"):TEXT("index_01_l"));
                    const FVector Pad=Wrist+.79*Forward+FVector::CrossProduct(Forward,Across).GetSafeNormal()*(S?-1.65:1.65);
                    const double Bend=FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp((Wrist-Elbow).GetSafeNormal()|Forward.GetSafeNormal(),-1.,1.)));
                    UE_LOG(LogTemp,Display,TEXT("CPUPOSE frame=%llu time=%.5f side=%d clip=%s rest=%d seat=%d guided=%d counter=%d grip=%.4f weight=%.4f bend=%.3f wrist=%s elbow=%s pad=%s goal=%s"),
                        static_cast<unsigned long long>(GFrameCounter),GetWorld()->GetTimeSeconds(),S,*Traveller->Doing.ToString(),
                        int(Pose.bRest),int(Pose.bSeat),int(Pose.bGuided),int(Pose.bCounter),Pose.Grip,Pose.HandWeight[S],Bend,
                        *Print(Wrist),*Print(Elbow),*Print(Pad),*Print(Pose.Palm[S]));
                }
            }));
        }
    }
#endif
}
float ALakeHUD::Write(const FString& Text,float X,float Y,float Size,const FLinearColor& Ink,bool bMiddle,float Widest,bool bUp)
{
    // Breaks at words to fit, and returns the height it took.
    const FSlateFontInfo Pen(bJournal?Hand.Get():Face.Get(),FMath::Max(8,FMath::RoundToInt(Size*Canvas->ClipY/720)));
    TArray<FString> Words,Rows;Text.ParseIntoArray(Words,TEXT(" "),false);FString Row;
    // Source Serif runs close to .47 of its size to a letter; the canvas scales points by 4/3.
    const float Letter=Size*Canvas->ClipY/720*.64f,High=Size*Canvas->ClipY/720*1.75f;
    for(const FString& W:Words)
    {
        const FString Try=Row.IsEmpty()?W:Row+TEXT(" ")+W;
        if(Widest>0&&!Row.IsEmpty()&&Try.Len()*Letter>Widest){Rows.Add(Row);Row=W;}else Row=Try;
    }
    if(!Row.IsEmpty())Rows.Add(Row);
    if(Ink.A<=0)return High*Rows.Num();
    if(bUp)Y-=High*Rows.Num();
    for(const FString& R:Rows)
    {
        FCanvasTextItem Item(FVector2D(X,Y),FText::FromString(R),Pen,Ink);
        Item.bCentreX=bMiddle;if(!bJournal)Item.EnableShadow(FLinearColor(0,0,0,Ink.A*.85f),FVector2D(1.5f,1.5f));
        Canvas->DrawItem(Item);Y+=High;
    }
    return High*Rows.Num();
}
namespace
{
    // Each mission owns one transient minute, even when two worlds are running.
    // Unreal discards the annotation with the actor. Nothing enters a save.
    struct FShiftTime
    {
        int32 Minute = -1;
        bool IsDefault() const { return Minute < 0; }
    };
    FUObjectAnnotationSparse<FShiftTime,true> ShiftTimes;

    bool CrewAvailable(int32 Date, float Hour, int32 LastWork)
    {
        const bool bRest = (Date%7 == 6 && Hour >= 18.4f) || (Date%7 == 0 && Hour < 18.4f);
        return !bRest && LastWork != Date && Hour > 6.f && Hour < 20.f;
    }

    const LakeClock::FTimePeriod& LocalHour(const ALakeMission& M)
    {
        if (const int32 Minute = ShiftTimes.GetAnnotation(&M).Minute; Minute >= 0)
            return LakeClock::Periods[LakeClock::PeriodAt(Minute)];
        float Hour=-1;
        if(const auto* Town=Cast<ATownDay>(&M))Hour=Town->TimeOfDay();
        else for(TActorIterator<ATownsfolk> It(M.GetWorld());It;++It){Hour=It->Hour;break;}
        if (Hour < 0 && M.IsA<ANightCatch>())
        {
            // The cut back to shore uses an eastern dawn sky. Both the moonlit
            // lake and the pre-dawn walk to the shed have positive sun pitch.
            const FLakeMood& Sky = M.Mood();
            const bool bEast = FMath::Abs(Sky.SunYaw) > 90.f;
            Hour = bEast ? (Sky.SunPitch > 0.f ? 5.3f : 7.5f)
                         : (Sky.SunPitch > 0.f ? 22.f : 17.5f);
        }
        if (Hour < 0) Hour = M.Story->LastHour;
        return LakeClock::Periods[LakeClock::PeriodAt(FMath::FloorToInt(FMath::Max(0.f,Hour)*60)%1440)];
    }
}
const TCHAR* LakeShiftClock::BasketNote(const ALakeMission& Mission)
{
    const ULakeStory& S = *Mission.Story;
    const auto* Day = Cast<ATownDay>(&Mission);
    if (S.BasketReady())
    {
        if (Day && (Day->TimeOfDay() < 6.6f || Day->TimeOfDay() >= 18.2f))
            return TEXT("First basket. Mother, or Nahum when the market opens.");
        return TEXT("First basket. Nahum at market or Mother.");
    }
    if (S.FirstBasket != ULakeStory::EBasket::Promised) return TEXT("");

    // The job name survives a return to town and Continue. Only a live crew
    // scene means he has a berth. Other jobs leave the promise outstanding.
    if (Mission.IsA<ADayJob>() && S.Text(TEXT("job")) == TEXT("crew"))
        return TEXT("First basket. Set one aside for Nahum or Mother.");
    if (!Day) return TEXT("First basket. Nebat at the harbor on a working day.");
    const int32 Date = S.Number(TEXT("day"));
    const float Hour = Day->TimeOfDay();
    if (CrewAvailable(Date, Hour, S.LastWork))
        return TEXT("First basket. Crew for Nebat at the harbor.");
    if (Hour <= 6.f && Date%7 != 0 && S.LastWork != Date)
        return TEXT("First basket. Ask Nebat at the harbor after dawn.");
    return TEXT("First basket. Ask Nebat next working morning.");
}

void LakeShiftClock::Set(const ALakeMission& Mission, float Hour)
{
    const int32 Minute = FMath::RoundToInt(Hour * 60.f) % LakeClock::MinutesPerDay;
    if (ShiftTimes.GetAnnotation(&Mission).Minute == Minute) return;
    ShiftTimes.AddAnnotation(&Mission, FShiftTime{Minute});
#if !UE_BUILD_SHIPPING
    // Exercise the same lookup used by the journal and by looking at the sun.
    if (FParse::Param(FCommandLine::Get(), TEXT("nullrhi")) &&
        FParse::Param(FCommandLine::Get(), TEXT("unattended")))
    {
        const auto& Time = LocalHour(Mission);
        UE_LOG(LogTemp,Display,TEXT("LAKE shift clock %d %s | %s"),Minute,Time.Title,Time.Verse);
        UE_LOG(LogTemp,Display,TEXT("LAKE shift note [%s]"),BasketNote(Mission));
    }
#endif
}
#include "LakeCompass.inl"
#include "LakeField.inl"

void ALakeHUD::Rest(const ALakeMission& M,APlayerController* PC)
{
    const float W=Canvas->ClipX,H=Canvas->ClipY,L=W*.109f,R=W*.536f,Wide=W*.35f;
    const FLinearColor Ink(.102f,.049f,.021f),Rust(.34f,.055f,.022f),Blue(.015f,.12f,.14f),Paper(.86f,.72f,.47f);
    const ULakeStory& S=*M.Story;
    DrawRect(FLinearColor(0,0,0,.54f),0,0,W,H);
    DrawRect(FLinearColor(.065f,.028f,.009f),.063f*W,.063f*H,W*.874f,H*.862f);
    DrawRect(Paper,W*.075f,H*.076f,W*.85f,H*.832f);
    for(int32 I=1;I<=22;++I)DrawRect(FLinearColor(.08f,.025f,.01f,.029f),W*(.5f-.001f*I),H*.076f,.002f*I*W,H*.832f);
    for(float X:{L,R})for(float Y:{.205f,.74f})DrawRect(FLinearColor(.26f,.12f,.04f,.65f),X,Y*H,Wide,1.4f);
    const auto& Time=LocalHour(M);
    Write(TEXT("On the road"),L,H*.121f,21,Ink,false);
    Write(FString::Printf(TEXT("%s    %s"),Time.Title,Time.Verse),R,H*.121f,19,Rust,false);
    float Y=H*.237f;
    TArray<FString> Jobs;
    const FString BasketNote = LakeShiftClock::BasketNote(M);
    FString Line,Left=M.Goal;
    while(Left.Split(TEXT(". "),&Line,&Left))Jobs.Add(Line);
    if(!Left.IsEmpty())Jobs.Add(Left);
    const int32 BasketRow=BasketNote.IsEmpty()?INDEX_NONE:FMath::Min(1,Jobs.Num());
    if(BasketRow!=INDEX_NONE)Jobs.Insert(BasketNote,BasketRow);
    for(const FLakeOffer& O:LakeOffers())
        if(O.bSide&&S.Heard.Contains(O.Key)&&!S.Past.Contains(O.Mission))Jobs.AddUnique(O.Goal);
    constexpr int32 Each=3;
    const int32 Pages=FMath::Max(1,FMath::DivideAndRoundUp(FMath::Max(Jobs.Num(),S.Journal.Num()),Each));
    Page=FMath::Clamp(Page+int(PC->WasInputKeyJustPressed(EKeys::D))-int(PC->WasInputKeyJustPressed(EKeys::A)),0,Pages-1);
    for(int32 I=Each*Page;I<FMath::Min(Jobs.Num(),Each*Page+Each);++I)
        Y+=Write(Jobs[I].Len()>93?Jobs[I].Left(90)+TEXT("..."):Jobs[I],L,Y,14,I==BasketRow?Blue:I==0?Rust:Ink,false,Wide)+H*.014f;
    Write(FString::Printf(TEXT("Health %d     Strength %d     Intelligence %d"),S.Health,S.Strength,S.Intelligence),L,.672f*H,13,Blue,false);
    Y=.237f*H;
    if(!S.Journal.Num())Write(TEXT("No entries yet"),R,Y,14,Ink,false);
    for(int32 I=Each*Page;I<FMath::Min(S.Journal.Num(),Each*Page+Each);++I)
    {
        const FString& Entry=S.Journal[S.Journal.Num()-I-1];
        Y+=Write(Entry.Len()>117?Entry.Left(114)+TEXT("..."):Entry,R,Y,14,Ink,false,Wide)+H*.01f;
    }
    if(Pages>1)Write(FString::Printf(TEXT("A   %d / %d   D"),Page+1,Pages),R,H*.682f,12,Blue,false);
    Write(TEXT("J    Close        M    Map"),L,H*.79f,14,Blue,false);
    if(!M.Coin.IsEmpty())Write(TEXT("Purse    ")+M.Coin,R,H*.79f,14,Ink,false,Wide);
}
int32 ALakeHUD::Shows(int32 Set)
{
    static int32 Much=-1;
    if(Set>=0){Much=Set;GConfig->SetInt(TEXT("Lake"),TEXT("Screen"),Much,GGameUserSettingsIni);GConfig->Flush(false,GGameUserSettingsIni);}
    if(Much<0){Much=1;GConfig->GetInt(TEXT("Lake"),TEXT("Screen"),Much,GGameUserSettingsIni);Much=FMath::Clamp(Much,0,2);}
    return Much;
}
// Independent, text-free street survey. Keep the broad regional sheet available at Z.
// Both textures are read off-thread. Only touch this shared immutable texture on the game thread.
static TStrongObjectPtr<UTexture2D> StreetChart;
void ALakeHUD::Chart(const ALakeMission& M,APlayerController* PC)
{
    // The sheet is drawn wider than a screen is high, and slides under the frame. Tools/lake_map.py draws it.
    const float W=Canvas->ClipX,H=Canvas->ClipY;const FLinearColor Gold(1,.78f,.42f),Dim(.78f,.73f,.65f),Red(.42f,.03f,.02f);
    DrawRect(FLinearColor(.02f,.016f,.012f,.92f),0,0,W,H);
    if(!Sheet || !Sheet->GetResource())
    {
        Write(ActorHasTag(TEXT("LakeChartFailed"))?TEXT("Map unavailable"):TEXT("Unfolding the map..."),W*.5f,H*.48f,16,Gold,true);
        return;
    }
    // The sheet covers the landscape including its 20 m safety margin. Fog
    // and saved discoveries stay in the original world grid, even west of 0.
    FVector2D Origin(0,0),End(2268,3150);
    for(TActorIterator<ALakeBounds> It(GetWorld());It;++It)
    {
        Origin=It->Low/100.-FVector2D(20,20);
        End=It->High/100.+FVector2D(20,20);
        break;
    }
    if(PC->WasInputKeyJustPressed(EKeys::Z)){bLocal=!bLocal;Pan=-1;}
    const FVector At=PC->GetPawn()?PC->GetPawn()->GetActorLocation()/100:FVector::ZeroVector;
    const bool Survey=bLocal&&StreetChart.IsValid()&&StreetChart->GetResource()&&
        At.X>=910&&At.X<=1290&&At.Y>=390&&At.Y<=770&&W/H>0.5f;
    if(Survey){Origin=FVector2D(800,280);End=FVector2D(1400,880);}
    const float Wide=End.X-Origin.X,Deep=End.Y-Origin.Y;
    if(Pan<0 && FParse::Param(FCommandLine::Get(),TEXT("CraftCheck")))
        UE_LOG(LogTemp,Display,TEXT("LAKE chart displayed %d x %d"),Sheet->GetSizeX(),Sheet->GetSizeY());
    const float L=W*.62f,X=W*.31f,Y=H*.04f,T=H*.92f,K=L/(Survey?170.f:(bLocal?390.f:Wide)),Room=FMath::Max(0.f,Deep*K-T);
    const float ScrollX=FMath::Clamp(float(At.X-Origin.X)*K-L/2,0.f,FMath::Max(0.f,Wide*K-L));
    if(Pan<0)Pan=FMath::Clamp(float(At.Y-Origin.Y)*K-T/2,0.f,Room);
    Pan=FMath::Clamp(Pan+float(FApp::GetDeltaTime())*H*.9f*(float(PC->IsInputKeyDown(EKeys::S))-float(PC->IsInputKeyDown(EKeys::W)))+H*.12f*(float(PC->WasInputKeyJustPressed(EKeys::MouseScrollDown))-float(PC->WasInputKeyJustPressed(EKeys::MouseScrollUp))),0.f,Room);
    FCanvasTileItem Tile(FVector2D(X,Y),Survey?StreetChart->GetResource():Sheet->GetResource(),FVector2D(L,T),FVector2D(ScrollX/(Wide*K),Pan/(Deep*K)),FVector2D((L+ScrollX)/(Wide*K),(Pan+T)/(Deep*K)),FLinearColor::White);Tile.BlendMode=SE_BLEND_Opaque;Canvas->DrawItem(Tile);
    const auto Known=[&](int32 A,int32 B)
    {
        return M.Story->Explored.Contains(FIntPoint(A,B)) ||
            (A==FMath::FloorToInt(At.X/100)&&B==FMath::FloorToInt(At.Y/100));
    };
    for(int32 B=FMath::FloorToInt(Origin.Y/100);B*100<End.Y;++B)
    for(int32 A=FMath::FloorToInt(Origin.X/100);A*100<End.X;++A)
    {
        if(Known(A,B))continue;
        const float CX=X+float(A*100-Origin.X)*K-ScrollX,CY=Y+float(B*100-Origin.Y)*K-Pan;
        const float Left=FMath::Max(X,CX),Right=FMath::Min(X+L,CX+100*K);
        const float Top=FMath::Max(Y,CY),Bottom=FMath::Min(Y+T,CY+100*K);
        if(Bottom<=Top||Right<=Left)continue;
        DrawRect(FLinearColor(.36f,.264f,.144f,1),Left,Top,Right-Left+.5f,Bottom-Top+.45f);
    }
    const auto On=[&](const FVector& P){return FVector2D(X+(P.X-Origin.X)*K-ScrollX,Y+(P.Y-Origin.Y)*K-Pan);};const auto Inside=[&](const FVector2D& P){return P.X>X+8&&P.X<X+L-8&&P.Y>Y+8&&P.Y<Y+T-8;};
    const auto Three=[&](FVector2D A,FVector2D B,FVector2D C,const FLinearColor& Ink){FCanvasTriangleItem I(A,B,C,GWhiteTexture);I.SetColor(Ink);Canvas->DrawItem(I);};const float U=H/720;
    const FLinearColor Side(.038f,.20f,.35f),Food(.02f,.19f,.04f),Home(.14f,.027f,.012f),Law(.26f,.045f,.24f);
    const auto Mark=[&](FVector2D Pos,FLinearColor Ink,float Radius)
    {
        if(!Known(FMath::FloorToInt(Pos.X/10000),FMath::FloorToInt(Pos.Y/10000)))return;
        const FVector2D C=On(FVector(Pos/100,0));
        if(!Inside(C))return;
        if(Survey)Radius+=1.5f;
        Canvas->K2_DrawPolygon(nullptr,C,FVector2D((Radius+1.4)*U),8,FLinearColor(1,.83f,.61f));
        Canvas->K2_DrawPolygon(nullptr,C,FVector2D(Radius*U),8,Ink);
    };
    for(const auto& O:LakeOffers())
        if(O.bSide&&!M.Story->Past.Contains(O.Mission)&&M.Story->Discovered.Contains(O.Mission))
            Mark(ALakeMission::Town(O.At),Side,4);
    if(const auto* Day=Cast<ATownDay>(&M))
    {
        TArray<FVector> Shops;Day->Food(Shops);
        for(const FVector& P:Shops)Mark(FVector2D(P),Food,2.6f);
        Mark(ATownDay::Bed(),Home,4);
        Mark(ALakeMission::Town(8.1,38.1),Law,4);
        // Follow the people, including Miriam on her way home. Mark() still checks the fog.
        if(M.Story->FirstBasket==ULakeStory::EBasket::Promised||M.Story->BasketReady())
            for(TActorIterator<ATownsfolk> It(M.GetWorld());It;++It)
                for(const FDweller& D:It->People)
                {
                    if(D.bHidden||D.Doing==2||D.Now.GetLocation().Z<-50000)continue;
                    const bool Crew=D.Name==TEXT("Nebat")&&D.House==TEXT("H2")&&
                        CrewAvailable(It->Date,It->Hour,M.Story->LastWork);
                    const bool Buyer=D.Name==TEXT("Nahum")&&D.House==TEXT("W3")&&Shops.Contains(D.Now.GetLocation());
                    const bool Mother=D.Name==TEXT("Miriam")&&D.House==TEXT("S1");
                    if(M.Story->BasketReady()?(Buyer||Mother):Crew)Mark(FVector2D(D.Now.GetLocation()),Side,4);
                }
    }
    if(TArray<FVector> Main;Shows()>0)
    {
        M.Awaits(Main);
        for(const FVector& P:Main)if(Known(FMath::FloorToInt(P.X/10000),FMath::FloorToInt(P.Y/10000)))if(const FVector2D C=On(P/100);Inside(C))for(const float R:{7.f,4.f}){const FLinearColor Ink=R>5?FLinearColor(.05f,.02f,.01f):Red;Three(C+FVector2D(0,-R*U),C+FVector2D(R*U,0),C+FVector2D(-R*U,0),Ink);Three(C+FVector2D(0,R*U),C+FVector2D(-R*U,0),C+FVector2D(R*U,0),Ink);}
    }
    if(const FVector2D C=On(At);Inside(C))
    {
        const float Turn=FMath::DegreesToRadians(PC->GetControlRotation().Yaw);const FVector2D F(FMath::Cos(Turn),FMath::Sin(Turn)),S(-F.Y,F.X);
        for(const float R:{1.f,.62f}){const FLinearColor Ink=R>.9f?FLinearColor(.02f,.01f,.005f):FLinearColor(1,.72f,.22f);Three(C+F*13*U*R,C-F*9*U*R+S*8*U*R,C-F*4.5f*U*R,Ink);Three(C+F*13*U*R,C-F*4.5f*U*R,C-F*9*U*R-S*8*U*R,Ink);}
    }
    if(Survey)
    {
        const float A=W*.05f,B=H*.67f;
        DrawRect(Gold,A,B,20*K,U*1.6f);
        for(int I:{0,1,2})DrawRect(Gold,A+I*10*K,B-4*U,1.5f*U,9*U);
        Write(TEXT("20 m"),A,B+6*U,12,Dim,false);
    }
    float D=H*.08f;Write(Survey?TEXT("Capernaum"):TEXT("Map"),W*.05f,D,18,Gold,false);D+=H*.07f;
    const auto Key=[&](const TCHAR* What,FLinearColor Ink)
    {
        DrawRect(Ink,W*.05f,D+H*.011f,H*.014f,H*.014f);Write(What,W*.074f,D,15,Dim,false);D+=H*.061f;
    };
    Key(TEXT("My steps"),Gold);if(Shows()>0)Key(TEXT("The story"),Red);Key(TEXT("Other work"),Side);
    Key(TEXT("Home"),Home);Key(TEXT("Food"),Food);Key(TEXT("Study"),Law);
    Write(bLocal?TEXT("Z   Whole lake"):TEXT("Z   Nearby"),W*.05f,H*.79f,12,Dim,false);
    Write(TEXT("W   S   slide the map"),W*.05f,H*.84f,12,Dim,false);Write(TEXT("M   put it away"),W*.05f,H*.88f,12,Dim,false);
}
void ALakeHUD::Bearing(const ALakeMission& M,float Yaw)
{
    // North is up the map, where Y falls.
    const float W=Canvas->ClipX,H=Canvas->ClipY,X=W/2,Y=H*.030f,Half=W*.082f;constexpr float Span=62;const FLinearColor Pale(1,.96f,.88f);
    DrawRect(FLinearColor(0,0,0,.26f),X-Half-W*.006f,Y,2*Half+W*.012f,H*.036f);
    for(int32 D=0;D<360;D+=15)
    {
        const float Off=FMath::FindDeltaAngleDegrees(Yaw,float(D-90));if(FMath::Abs(Off)>Span)continue;const float A=1-FMath::Pow(FMath::Abs(Off)/Span,3),P=X+Off/Span*Half;
        static const TCHAR* Points[]={TEXT("N"),TEXT("E"),TEXT("S"),TEXT("W")};
        if(D%90==0)Write(Points[D/90],P,Y+H*.002f,14,FLinearColor(1,D?.96f:.78f,D?.88f:.42f,A),true);else{const float T=D%45?H*.007f:H*.014f;DrawRect(FLinearColor(Pale.R,Pale.G,Pale.B,.7f*A),P-1,Y+H*.018f-T/2,2,T);}
    }
    if(TArray<FVector> Main;Shows()>1&&GetOwningPawn())
    {
        M.Awaits(Main);const FVector At=GetOwningPawn()->GetActorLocation();
        for(const FVector& P:Main){const float Off=FMath::Clamp(FMath::FindDeltaAngleDegrees(Yaw,float((P-At).Rotation().Yaw)),-Span,Span),C=X+Off/Span*Half,U=H/720;Canvas->K2_DrawPolygon(nullptr,FVector2D(C,Y+H*.036f),FVector2D(4*U,4*U),4,FLinearColor(1,.62f,.2f,.95f));}
    }
}
// Fixed-step development capture uses the live viewport, after the normal HUD draws.
void ALakeHUD::Record()
{
#if !UE_BUILD_SHIPPING
    if(Reel<0)
    {
        Reel=0;
        if(!FParse::Value(FCommandLine::Get(),TEXT("LakeFilm="),Film))Film.Reset();
    }
    if(Film.IsEmpty())return;
    auto* PC=GetOwningPlayerController();
    auto* Me=Cast<ALakeWalker>(GetOwningPawn());
    if(!PC||!Me)return;
    int32 Warm=96,Length=312;
    FParse::Value(FCommandLine::Get(),TEXT("LakeWarm="),Warm);
    FParse::Value(FCommandLine::Get(),TEXT("LakeLength="),Length);
    const int32 I=Reel++-Warm;
    if(I>=0&&FParse::Param(FCommandLine::Get(),TEXT("unattended"))&&FString(FCommandLine::Get()).Contains(TEXT("-UserDir=")))
    {
        if(FParse::Param(FCommandLine::Get(),TEXT("LakeContactAudit"))&&Me->Traveller&&Me->Traveller->Body.IsValid())
        {
            for(TActorIterator<ATownDay> It(GetWorld());It;++It)if(It->ShBasket.IsValid()&&It->ShFishA.IsValid())
            {
                const auto* Body=Me->Traveller->Body.Get();
                auto Local=[&](const FVector& P){return It->FishStall.InverseTransformPosition(P);};
                auto Joint=[&](const TCHAR* N){return Local(Body->GetSocketLocation(N));};
                auto Print=[&](const FVector& P){return FString::Printf(TEXT("%.2f,%.2f,%.2f"),P.X,P.Y,P.Z);};
                for(int S=0;S<2;++S)
                {
                    const auto Wrist=Joint(S?TEXT("hand_r"):TEXT("hand_l")),Elbow=Joint(S?TEXT("lowerarm_r"):TEXT("lowerarm_l"));
                    const auto Forward=Joint(S?TEXT("middle_01_r"):TEXT("middle_01_l"))-Wrist;
                    const auto Across=Joint(S?TEXT("pinky_01_r"):TEXT("pinky_01_l"))-Joint(S?TEXT("index_01_r"):TEXT("index_01_l"));
                    const auto Palm=Wrist+.79*Forward+FVector::CrossProduct(Forward,Across).GetSafeNormal()*(S?-1.65:1.65);
                    const double Angle=FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp((Wrist-Elbow).GetSafeNormal()|Forward.GetSafeNormal(),-1.,1.)));
                    UE_LOG(LogTemp,Display,TEXT("REACH frame=%d side=%d clock=%.3f root=%s hand=%s elbow=%s palm=%s wrist=%.2f basket=%s fish=%s"),
                        I,S,It->ShowerTime,*Print(Local(Me->GetActorLocation())),*Print(Wrist),*Print(Elbow),*Print(Palm),Angle,
                        *Print(Local(It->ShBasket->Bounds.Origin)),*Print(Local(It->ShFishA->Bounds.Origin)));
                }
                if(I==22||I==95)UE_LOG(LogTemp,Display,TEXT("REACH local bounds %s %s"),*It->ShBasket->GetStaticMesh()->GetBoundingBox().ToString(),*It->ShFishA->GetStaticMesh()->GetBoundingBox().ToString());
                break;
            }
        }
        auto Tap=[&](FKey Key,int32 At,int32 Span=1)
        {
            if(I==At||I==At+Span)PC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),Key,
                I==At?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
        };
        if(Film.Contains(TEXT("qa-ui-"))&&FParse::Param(FCommandLine::Get(),TEXT("LakeCompassTest")))
        {
            Tap(EKeys::S,12);Tap(EKeys::Enter,20);Tap(EKeys::Two,25);Tap(EKeys::Escape,30);Tap(EKeys::Enter,45);
            Tap(EKeys::Escape,105);Tap(EKeys::S,113);Tap(EKeys::S,118);Tap(EKeys::S,123);
            Tap(EKeys::Enter,130);Tap(EKeys::Right,140);Tap(EKeys::Left,150);Tap(EKeys::Escape,160);
            Tap(EKeys::Escape,172);Tap(EKeys::J,184);Tap(EKeys::M,202);Tap(EKeys::M,220);
            Tap(EKeys::Tab,232,26);Tap(EKeys::Up,238);Tap(EKeys::Tab,278,21);Tap(EKeys::Up,285);
            if(I%5==0)UE_LOG(LogTemp,Display,TEXT("LAKE compass frame=%d paused=%d menu=%d map=%d page=%d row=%d world=%.3f"),
                I,int(UGameplayStatics::IsGamePaused(this)),int(bPause),int(bMap),PausePage,Focus,GetWorld()->GetTimeSeconds());
        }
        if(Film.Contains(TEXT("trade-"))&&FParse::Param(FCommandLine::Get(),TEXT("LakeTradeTest")))
        {Tap(EKeys::E,20);Tap(EKeys::Q,150);}
        if(Film.Contains(TEXT("shower-"))&&FParse::Param(FCommandLine::Get(),TEXT("LakeReturnTest")))
        {Tap(EKeys::E,157);Tap(EKeys::Q,408);}
    }
    // Exercise the real Continue selection against a disposable test slot.
    if((Reel==30||Reel==31)&&FParse::Param(FCommandLine::Get(),TEXT("LakeResumeCheck"))&&
        FParse::Param(FCommandLine::Get(),TEXT("unattended"))&&
        FString(FCommandLine::Get()).Contains(TEXT("-UserDir="))&&Film.Contains(TEXT("qa-tether-")))
        PC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),
            EKeys::One,Reel==30?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
    if(FParse::Param(FCommandLine::Get(),TEXT("LakeStrideTest"))&&
        FParse::Param(FCommandLine::Get(),TEXT("unattended"))&&
        FString(FCommandLine::Get()).Contains(TEXT("-UserDir="))&&I>=0&&I<Length)
    {
        // Input goes through the player controller. Never set pawn velocity or pose.
        const auto Hold=[&](FKey Key,int Begin,int End)
        {
            if(I==Begin||I==End)PC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),
                Key,I==Begin?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
        };
        Hold(EKeys::W,10,34);
        Hold(EKeys::LeftAlt,51,81);Hold(EKeys::W,52,77);
        Hold(EKeys::W,94,123);Hold(EKeys::LeftShift,100,115);
        Hold(EKeys::U,136,182);Hold(EKeys::W,145,164);Hold(EKeys::D,164,176);
        Hold(EKeys::W,198,201);Hold(EKeys::W,212,215);
        if(Me->Traveller&&Me->Traveller->Body.IsValid())
        {
            const auto* Mesh=Me->Traveller->Body.Get();
            const auto Foot=[&](const TCHAR* Name){return Mesh->GetSocketLocation(Name)-Me->GetActorLocation();};
            const FVector L=Foot(TEXT("foot_l")),R=Foot(TEXT("foot_r")),P=Me->GetActorLocation();
            const auto* Clip=Me->Traveller->Moves.Find(Me->Traveller->Doing);
            UE_LOG(LogTemp,Display,TEXT("LAKE stride i=%d w=%d v=%.3f x=%.2f y=%.2f z=%.2f yaw=%.2f pose=%s lx=%.2f ly=%.2f lz=%.2f rx=%.2f ry=%.2f rz=%.2f seconds=%.4f"),
                I,PC->IsInputKeyDown(EKeys::W),Me->GetVelocity().Size2D(),P.X,P.Y,P.Z,Me->BodyYaw,*Me->Traveller->Doing.ToString(),
                L.X,L.Y,L.Z,R.X,R.Y,R.Z,Clip?Clip->Get()->GetPlayLength():0.f);
        }
    }
    const int32 SpillTap=FParse::Param(FCommandLine::Get(),TEXT("LakeLateSpill"))?157:93;
    if(FParse::Param(FCommandLine::Get(),TEXT("LakeSpillInput"))&&
        FParse::Param(FCommandLine::Get(),TEXT("unattended"))&&
        FString(FCommandLine::Get()).Contains(TEXT("-UserDir="))&&(I==SpillTap||I==SpillTap+1))
        PC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),
            EKeys::E,I==SpillTap?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
    if(FParse::Param(FCommandLine::Get(),TEXT("LakeRecall")))
    {
        // Feed real press/release pairs through the same controller as a player.
        const auto Tap=[&](FKey Key,int Index)
        {
            if(I==Index||I==Index+1)
                PC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),
                    Key,I==Index?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
        };
        Tap(EKeys::T,10);
        Tap(EKeys::R,382);
        // Exercise steering through real input. Direct movement here used to
        // bypass Look() and force even a backwards-facing steed up the street.
        // Dwell in the saddle before setting off so the contact check
        // samples a stationary animal as well as the first turn.
        const int32 StartRide=FParse::Param(FCommandLine::Get(),TEXT("LakeRestContact"))?421:389;
        if(I==StartRide||I==437||I==466||I==482)
            PC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),
                EKeys::W,(I==StartRide||I==466)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
        if(I>=382&&I<=485&&Me->Mount&&Me->Mount->Root.IsValid())
        {
            const auto* Steed=Me->Mount->Root.Get();
            UE_LOG(LogTemp,Display,TEXT("LAKE bridle %d riding=%d w=%d yaw=%.2f along=%.2f speed=%.2f x=%.2f y=%.2f"),
                I,Me->bRiding,PC->IsInputKeyDown(EKeys::W),Steed->GetComponentRotation().Yaw,
                FVector::DotProduct(Me->GetVelocity().GetSafeNormal2D(),Steed->GetForwardVector()),
                Me->GetVelocity().Size2D(),Steed->GetComponentLocation().X,Steed->GetComponentLocation().Y);
        }
        Tap(EKeys::R,446);
        if(I==456)UE_LOG(LogTemp,Display,TEXT("LAKE call review riding=%d waiting=%d"),Me->bRiding,Me->Calling());
    }
    if(I==-32&&FParse::Param(FCommandLine::Get(),TEXT("CraftPath")))
        UGameplayStatics::SetGamePaused(this,true);
    if((I==-24||I==-10)&&FParse::Param(FCommandLine::Get(),TEXT("CraftMenuTest")))
        LakeCraft::ToggleLighting();
    if(I==-8 && FParse::Param(FCommandLine::Get(),TEXT("CraftMapTest")))
    {
        bMap=true;Pan=-1;UGameplayStatics::SetGamePaused(this,true);
    }
    if(I>=Length)
    {
        if(I==Length+3){UE_LOG(LogTemp,Display,TEXT("LAKE recorded %d frames"),Length);FPlatformMisc::RequestExit(false);}
        return;
    }
    const bool HoldView=FParse::Param(FCommandLine::Get(),TEXT("LakeStill"));
    if(HoldView||FParse::Param(FCommandLine::Get(),TEXT("LakeWalk")))
    {
        if(I==-Warm)
        {
            float A=-101,B=31;
            FParse::Value(FCommandLine::Get(),TEXT("LakeA="),A);FParse::Value(FCommandLine::Get(),TEXT("LakeB="),B);
            for(TActorIterator<ATownDay> Day(GetWorld());Day;++Day)
                Me->TeleportTo(Day->Spot({A,B})+FVector(0,0,94),FRotator::ZeroRotator);
        }
        float Facing=-18;FParse::Value(FCommandLine::Get(),TEXT("LakeFacing="),Facing);
        if(HoldView)
        {
            float Pitch=-8;
            FParse::Value(FCommandLine::Get(),TEXT("LakePitch="),Pitch);
            PC->SetControlRotation(FRotator(Pitch,Facing,0));
        }
        else if(I<154)
        {
            const float T=FMath::Clamp(I/154.f,0.f,1.f);
            PC->SetControlRotation(FRotator(-8,Facing+7.f-14.f*T,0));
            if(I>=0&&I<134)Me->AddMovementInput(FRotator(0,Facing,0).Vector(),.34f);
        }
        else if(I==154){Page=0;bMap=false;Pan=-1;UGameplayStatics::SetGamePaused(this,true);UE_LOG(LogTemp,Display,TEXT("LAKE journal in %.4f"),GetWorld()->GetTimeSeconds());}
        else if(I==210)bMap=true;
        else if(I==260){UE_LOG(LogTemp,Display,TEXT("LAKE journal out %.4f"),GetWorld()->GetTimeSeconds());UGameplayStatics::SetGamePaused(this,false);bMap=false;Me->bShoulder=false;}
        else if(I>260)PC->SetControlRotation(FRotator(-6,Facing-7.f+(I-260)*.43f,0));
    }
    if(I>=0)
    {
        if(I%24==0)UE_LOG(LogTemp,Display,TEXT("LAKE reel %d at %s"),I,*Me->GetActorLocation().ToString());
        if(FParse::Param(FCommandLine::Get(),TEXT("CraftTiming")))
        {
            static double LastPresent=0;
            const double Present=FPlatformTime::Seconds();
            UE_LOG(LogTemp,Display,TEXT("LAKE craft sample i=%d wall=%.4f gpu=%.4f game=%.4f render=%.4f"),
                I,I?(Present-LastPresent)*1000.:0.,FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles()),
                FPlatformTime::ToMilliseconds(GGameThreadTime),FPlatformTime::ToMilliseconds(GRenderThreadTime));
            LastPresent=Present;
        }
        else FScreenshotRequest::RequestScreenshot(Film/FString::Printf(TEXT("f%05d.png"),I),false,false);
    }
#endif
}
void ALakeHUD::DrawHUD()
{
    Super::DrawHUD();
    bJournal=false;
    ALakeWalker* Me=Cast<ALakeWalker>(GetOwningPawn());
    if(!Me||!Canvas)return;
    Record();
#if !UE_BUILD_SHIPPING
    if(!Film.IsEmpty()&&FParse::Param(FCommandLine::Get(),TEXT("CraftPath")))return;
#endif
    if(!Face)
    {
        Face=NewObject<UFont>(this);Face->FontCacheType=EFontCacheType::Runtime;
        Face->GetMutableInternalCompositeFont()=FCompositeFont(TEXT("Regular"),FPaths::ProjectContentDir()/TEXT("Lettering/SourceSerif4-Semibold.ttf"),EFontHinting::AutoLight,EFontLoadingPolicy::LazyLoad);
        Hand=NewObject<UFont>(this);Hand->FontCacheType=EFontCacheType::Runtime;
        Hand->GetMutableInternalCompositeFont()=FCompositeFont(TEXT("Regular"),FPaths::ProjectContentDir()/TEXT("Lettering/Kalam-Regular.ttf"),EFontHinting::AutoLight,EFontLoadingPolicy::LazyLoad);
        // Decode once during the first view. Keep all UObject work on the
        // game thread, and discard the pixels if the player has changed levels.
        FModuleManager::Get().LoadModule(TEXT("ImageWrapper"));
        const TWeakObjectPtr<ALakeHUD> Recipient(this);
        const FString ChartPath=FPaths::ProjectContentDir()/TEXT("Town/lake_map.jpg");
        const FString NearbyPath=StreetChart.IsValid()?FString():FPaths::ProjectContentDir()/TEXT("Town/capernaum_chart.jpg");
        Async(EAsyncExecution::ThreadPool,[ChartPath,Recipient,NearbyPath]()
        {
            const double Start=FPlatformTime::Seconds();
            auto Pixels=MakeShared<FImage,ESPMode::ThreadSafe>();
            const bool Loaded=FImageUtils::LoadImage(*ChartPath,*Pixels);
            auto Nearby=MakeShared<FImage,ESPMode::ThreadSafe>();
            const bool HasTown=!NearbyPath.IsEmpty()&&FImageUtils::LoadImage(*NearbyPath,*Nearby);
            const double Decoded=FPlatformTime::Seconds();
            AsyncTask(ENamedThreads::GameThread,[Recipient,Pixels,Loaded,Start,Decoded,Nearby,HasTown]()
            {
                ALakeHUD* HUD=Recipient.Get();
                if(!HUD || HUD->IsActorBeingDestroyed() || HUD->Sheet)return;
                const double Commit=FPlatformTime::Seconds();
                if(Loaded)HUD->Sheet=FImageUtils::CreateTexture2DFromImage(*Pixels);
                if(HasTown&&!StreetChart.IsValid())StreetChart.Reset(FImageUtils::CreateTexture2DFromImage(*Nearby));
                if(!HUD->Sheet)HUD->Tags.AddUnique(TEXT("LakeChartFailed"));
                UE_LOG(LogTemp,Display,TEXT("LAKE chart ready=%d background=%.2f ms upload=%.2f ms dispatch=%.2f ms"),
                    HUD->Sheet!=nullptr,(Decoded-Start)*1000.,(FPlatformTime::Seconds()-Commit)*1000.,(Commit-Decoded)*1000.);
            });
        });
    }
    const float W=Canvas->ClipX,H=Canvas->ClipY;
    const FLinearColor Pale(1,.96f,.88f),Gold(1,.78f,.42f);
    if(Me->NoticeLeft>0&&!Me->Notice.IsEmpty()&&!UGameplayStatics::IsGamePaused(this)&&!bPicking)
    {
        const float Alpha=FMath::Min(1.f,Me->NoticeLeft*5.f);
        const float Width=FMath::Min(W*.74f,(Me->Notice.Len()*12.f+40.f)*H/720.f);
        const bool Spoken=Me->Notice.StartsWith(TEXT("Nahum:"));
        const float Row=Spoken?.866f:Me->Notice.StartsWith(TEXT("R   "))?.908f:.178f;
        DrawRect(FLinearColor(.012f,.009f,.006f,.63f*Alpha),(W-Width)*.5f,H*(Row-.009f),Width,H*.052f);
        Write(Me->Notice,W/2,H*Row,17,FLinearColor(1,.96f,.88f,Alpha),true,W*.7f);
    }
    const ALakeMission* M=nullptr;for(TActorIterator<ALakeMission> It(GetWorld());It;++It)if(!It->IsActorBeingDestroyed())M=*It;
    if(!M||!M->Story)return;
    if(APlayerController* PC=GetOwningPlayerController();PC&&!M->IsA<ALakeTitle>())
    {
        using namespace LakeUI;
        static const bool bShown=ALakeMission::Tested()&&FParse::Param(FCommandLine::Get(),TEXT("LakePause"));
        const bool Paused=UGameplayStatics::IsGamePaused(this);
        const bool JournalKey=Hit(PC,EKeys::J)||(bShown&&Opened==0&&GetWorld()->GetTimeSeconds()>14);
        const bool MapKey=Hit(PC,EKeys::M);
        const bool EscapeKey=Hit(PC,EKeys::Escape)||Hit(PC,EKeys::Gamepad_Special_Right);
        if(!Paused&&EscapeKey)
        {
            bPicking=bFromPause=bMap=false;bPause=true;PausePage=Focus=SetFocus=0;
            UGameplayStatics::SetGamePaused(this,true);return;
        }
        if((JournalKey||MapKey)&&(!bPause||PausePage==0))
        {
            if(Paused&&!bPause&&MapKey==bMap)
            {
                if(bFromPause){bPause=true;bFromPause=bMap=false;return;}
                Resume();return;
            }
            bPicking=false;bFromPause=bPause||bFromPause;bPause=false;bMap=MapKey;
            Page=0;Pan=-1;Opened=FPlatformTime::Seconds();
            UGameplayStatics::SetGamePaused(this,true);
        }
        if(UGameplayStatics::IsGamePaused(this))
        {
            if(bPause){PauseScreen(*M,PC);return;}
            if(ReturnKey(PC)||EscapeKey)
            {
                if(bFromPause){bPause=true;bFromPause=bMap=false;return;}
                Resume();return;
            }
            bJournal=true;
            if(bMap)Chart(*M,PC);else Rest(*M,PC);if(!bShown)return;
            const double Open=FPlatformTime::Seconds()-Opened;static bool bTook=false;if(Open>2&&!bTook){bTook=true;FScreenshotRequest::RequestScreenshot(TEXT("night00_Pause.png"),true,false);}
            static bool bDrew=false;if(Open>3)bMap=true;if(Open>5&&!bDrew){bDrew=true;FScreenshotRequest::RequestScreenshot(TEXT("night01_Map.png"),true,false);}
            if(Open>7){UGameplayStatics::SetGamePaused(this,false);UE_LOG(LogTemp,Display,TEXT("NIGHT finished: stood still, and went on"));FPlatformMisc::RequestExit(false);}
            return;
        }
        const auto* Day=Cast<ATownDay>(M);
        if(!Day)Me->bHandLight=false;
        Me->FocusMix=FMath::FInterpTo(Me->FocusMix,Day&&M->Story->Choices.Num()?1.f:0.f,GetWorld()->GetDeltaSeconds(),3.f);
        Kit(Day,PC);
        if(bPicking||UGameplayStatics::IsGamePaused(this))return;
    }
    if(M->Dark>.001f)DrawRect(FLinearColor(0,0,0,FMath::SmoothStep(0.f,1.f,M->Dark)),0,0,W,H);
    if(const ALakeTitle* T=Cast<ALakeTitle>(M);T&&T->bCredits)
    {
        DrawRect(FLinearColor(.02f,.016f,.012f,.80f),W*.14f,H*.07f,W*.72f,H*.49f);float Y=H*.10f;Write(TEXT("Credits"),W*.17f,Y,20,Gold,false);Y+=H*.075f;
        for(const TCHAR* L:{TEXT("The land around the lake: Copernicus GLO-30 DEM, \u00A9 DLR e.V. 2010\u20132014 and \u00A9 Airbus Defence and Space GmbH 2014\u20132018, provided under COPERNICUS by the European Union and ESA."),
            TEXT("Dialogue runs on ink by Inkle Ltd. and Inkpot by The Chinese Room, used under the MIT License."),
            TEXT("The lettering is Source Serif 4 by Adobe, used under the SIL Open Font License."),
            TEXT("The Witness uses the Unreal\u00AE Engine. Unreal\u00AE is a trademark or registered trademark of Epic Games, Inc. in the United States of America and elsewhere. Unreal\u00AE Engine, Copyright 1998\u20132026, Epic Games, Inc. All rights reserved.")})Y+=Write(L,W*.17f,Y,13,Pale,false,W*.66f)+H*.02f;
    }
    if(auto* T=Cast<ALakeTitle>(const_cast<ALakeMission*>(M))){Front(*T,GetOwningPlayerController());return;}
    if(M->Goal!=GoalWas){GoalWas=M->Goal;GoalAt=GetWorld()->GetTimeSeconds();}
    const float Since=GetWorld()->GetTimeSeconds()-GoalAt;
    const bool Peek=GetOwningPlayerController()&&GetOwningPlayerController()->IsInputKeyDown(EKeys::B);
    const float Hint=Shows()==2||Peek?1.f:FMath::Clamp((Shows()?6.f:3.f)-Since,0.f,1.f);
    if((Peek||Shows()==2||(Shows()==1&&Since<5))&&M->Dark<.5f)Bearing(*M,Me->GetControlRotation().Yaw);
    if(M->CardLeft>0&&!M->Card.IsEmpty())
    {
        // Keep scene headings clear of faces and subtitles. End cards
        // still occupy the centre of the fully dark interval.
        const bool Scene=M->IsA<ALakeScene>()&&M->Dark<.999f;
        if(Scene)
        {
            const float Alpha=FMath::SmoothStep(0.f,.68f,M->CardLeft)*FMath::SmoothStep(.0f,.48f,1.f-M->Dark);
            if(Me->bSeated)Write(M->Card,W*.04f,H*.14f,18,FLinearColor(1,.96f,.88f,Alpha),false,W*.46f);
            else Write(M->Card,W/2,H*.145f,19,FLinearColor(1,.96f,.88f,Alpha),true,W*.8f);
        }
        else Write(M->Card,W/2,H*.44f,26,FLinearColor(1,.96f,.88f,FMath::Clamp(M->CardLeft,0.f,1.f)),true,W*.8f);
    }
    // Three things at a time are enough to walk about with.
    FString Goal=M->Goal;{TArray<FString> Do;FString Left=Goal,One;while(Left.Split(TEXT(". "),&One,&Left))Do.Add(One+TEXT("."));Do.Add(Left);if(Do.Num()>4){const int32 More=Do.Num()-4;Do.SetNum(4);Goal=FString::Join(Do,TEXT(" "))+FString::Printf(TEXT(" And %d more, in your journal (J)."),More);}}
    if(Shows()<2&&M->IsA<ATownDay>()){int32 Stop;if(Goal.FindChar('.',Stop))Goal.LeftInline(Stop+1);}
    if(!Goal.IsEmpty()&&Hint>0&&M->Dark<.4f)
    {
        const float Deep=Write(Goal,W*.03f,H*.045f,14,FLinearColor(0,0,0,0),false,W*.36f);
        DrawRect(FLinearColor(0,0,0,.34f*Hint),W*.02f,H*.036f,FMath::Min(W*.38f,Goal.Len()*14*H/720*.64f+W*.024f),Deep+H*.022f);Write(Goal,W*.03f,H*.045f,14,FLinearColor(1,.96f,.88f,Hint),false,W*.36f);
    }
    const ULakeStory& S=*M->Story;
    if(S.ClueLeft<=0&&M->Dark<.2f)
    {
        const auto& Light=M->Mood();
        const FVector Sun=-FRotator(Light.SunPitch,Light.SunYaw,0).Vector();
        const FVector Eye=Me->GetEye()->GetComponentLocation();
        if(Light.Sun>.01f&&Sun.Z>0&&FVector::DotProduct(Sun,Me->GetControlRotation().Vector())>.986 &&
            !GetWorld()->LineTraceTestByChannel(Eye,Eye+Sun*200000,ECC_Visibility,FCollisionQueryParams(SCENE_QUERY_STAT(LakeSun),false,Me)))
        {
            const auto& Time=LocalHour(*M);
            DrawRect(FLinearColor(.02f,.016f,.012f,.65f),W*.69f,H*.05f,W*.28f,H*.067f);
            Write(FString::Printf(TEXT("%s    %s"),Time.Title,Time.Verse),W*.83f,H*.061f,16,Gold,true);
        }
        else if(Me->bIsCrouched)Write(Me->Sheltered()?TEXT("In cover"):TEXT("Low"),W*.9f,H*.06f,13,Gold,true);
        else if(Peek||(Shows()&&GetWorld()->GetTimeSeconds()<6))Write(TEXT("J   Journal     M   Map     B   Bearing"),W*.845f,H*.045f,12,Pale,true);
    }
    if(S.ClueLeft>0)
    {
        const float A=FMath::Clamp(S.ClueLeft,0.f,1.f);DrawRect(FLinearColor(.02f,.016f,.012f,.62f*A),W*.66f,H*.04f,W*.31f,H*.15f);
        Write(TEXT("Added to your journal"),W*.675f,H*.05f,11,FLinearColor(1,.78f,.42f,A),false);Write(S.Clue,W*.675f,H*.085f,13,FLinearColor(1,.96f,.88f,A),false,W*.28f);
    }
    Context(*M,GetOwningPlayerController());
    if(M->Bar>=0)
    {
        const float X=W*.4f,Y=H*.752f,L=W*.2f,T=H*.010f;DrawRect(FLinearColor(0,0,0,.6f),X-2,Y-2,L+4,T+4);
        if(M->BarHigh>M->BarLow)DrawRect(FLinearColor(1,.78f,.42f,.75f),X+L*M->BarLow,Y,L*(M->BarHigh-M->BarLow),T);
        DrawRect(Pale,X,Y,M->BarHigh>M->BarLow?0:L*FMath::Clamp(M->Bar,0.f,1.f),T);
        if(M->BarHigh>M->BarLow)DrawRect(Pale,X+L*M->Bar-2,Y-4,4,T+8);
    }
    if(M->Gauge>.01f)
    {
        const float X=W*.955f,Y=H*.35f,L=H*.3f;DrawRect(FLinearColor(0,0,0,.6f),X-2,Y-2,14,L+4);DrawRect(FLinearColor(.25f,.5f,.62f,.9f),X,Y+L*(1-FMath::Min(M->Gauge,1.f)),10,L*FMath::Min(M->Gauge,1.f));
        Write(M->GaugeName,X+5,Y+L+6,11,Pale,true);
    }
}
