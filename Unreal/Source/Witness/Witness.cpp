#include "Modules/ModuleManager.h"
#include "HAL/IConsoleManager.h"
#include "RHI.h"
#include "RenderUtils.h"
#include "MarketFlora.h"
#include "Engine/World.h"
#include "Engine/Engine.h"
#include "Engine/Canvas.h"
#include "CanvasItem.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/StaticMesh.h"
#include "ProceduralMeshComponent.h"
#include "GameFramework/PawnMovementComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/BoxComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "CollisionQueryParams.h"
#include "Engine/DirectionalLight.h"
#include "Engine/SkyLight.h"
#include "Engine/PostProcessVolume.h"
#include "Components/SkyLightComponent.h"
#include "Components/VolumetricCloudComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/RectLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "Math/ControlRigMathLibrary.h"
#include "StreetMatcher.h"
#include "StreetCloth.h"
#include "ResidentTurn.h"
#include "StreetBody.h"
#include "VillagerAnim.h"
#include "Components/LODSyncComponent.h"
#if WITH_EDITOR
#include "Materials/Material.h"
#include "Materials/MaterialInterface.h"
#include "MaterialShared.h"
#endif
#include "Components/ExponentialHeightFogComponent.h"
#include "Engine/ExponentialHeightFog.h"
#include "Engine/Font.h"
#include "UObject/StrongObjectPtr.h"
#include "HAL/FileManager.h"
#include "Misc/Crc.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundWave.h"
#include "Sound/AmbientSound.h"
#include "AudioDevice.h"
#include "Sound/SoundAttenuation.h"
#include "Components/AudioComponent.h"
#include "Banks.inl"
#include "MissionHours.inl"
#include "Sleep.inl"
#include "Components/StaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#if WITH_EDITOR
#include "Animation/AnimSingleNodeInstance.h"
#include "Engine/SkeletalMesh.h"
#include "Misc/PackageName.h"
#include "Math/RotationMatrix.h"
#include "AssetCompilingManager.h"
#endif
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/HUD.h"
#include "InputCoreTypes.h"
#include "InputKeyEventArgs.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
// A teleport clears the motion that the upscaler follows, and the mover smears.
// Only a real jump should count as one.
static ETeleportType Leap(const AActor* A,const FVector& To)
{
    return FVector::DistSquared(A->GetActorLocation(),To)>FMath::Square(100.)?ETeleportType::TeleportPhysics:ETeleportType::None;
}
#include "Lake.inl"

namespace Shore
{
#include "../../../ArtSource/RigLab/Movement/Sway.inl"
struct FBody
{
    FVector Feet;
    double Heading;
};
const FBody Bodies[]={
    {{447,-281,0},.74},{{626,-166,0},3.31},{{50,205,0},-1.12},{{1336,-195,0},-1.79},
    {{1678,105,0},2.16},{{1618,277,0},-1.98},{{1808,-257,0},-2.16}
};
struct FStop { FVector Where; const TCHAR* Goal; const TCHAR* Action; float Reach; };
static const FStop Stops[] = {
    {{447,-281,169}, TEXT("Find Uncle by the tree"), TEXT("Ask for twine"), 327},
    {{1190,391,156}, TEXT("Mend the net on the rack"), TEXT("Inspect the tear"), 440},
    {{1300,-241,79}, TEXT("Collect the fish by the boat"), TEXT("Lift the catch"), 310},
    {{50,205,175}, TEXT("Bring the catch to Hannah"), TEXT("Trade the fish for bread"), 285},
    {{626,-166,185}, TEXT("Listen to the man in blue"), TEXT("Ask about the healer"), 265}
};
static const TCHAR* Notes[] = {
    TEXT("Uncle gave me flax twine by the old tree."),
    TEXT("Three knots held when I pulled the net tight."),
    TEXT("I picked up the fish for Hannah."),
    TEXT("Hannah gave me two loaves for home."),
    TEXT("Hannah said four men carried a man through the lane."),
    TEXT("The man in blue said Jesus healed a woman in Simon's house."),
    TEXT("He said some Pharisees were asking who could forgive sins.")
};
constexpr int32 Finish = UE_ARRAY_COUNT(Stops);
struct FWalk
{
    int32 Stage=0, Knots=0;
    bool Weaving=false, Journal=false, Hide=false, Reviewed=false;
    FString Quote, Speaker;
    float Remaining=0;
    FVector Location=FVector::ZeroVector;
    bool Near() const { return Stage<Finish && FVector::Dist2D(Location,Stops[Stage].Where)<Stops[Stage].Reach; }
    void Say(const TCHAR* Name,const TCHAR* Words,float Time=5.f)
    {
        Speaker=Name; Quote=Words; Remaining=Time;
    }
};
}

#include "BanksPlaces.inl"
#include "WestPlaces.inl"
namespace Acting {
#include "PerformanceFrames.inl"
}
class FWitnessModule final : public FDefaultGameModuleImpl
{
    TWeakObjectPtr<UWorld> Active;
    Shore::FWalk Walk;
    Kinneret::FLake Lake;
    bool Test=false;
    FDelegateHandle UpdateHandle, DrawHandle;
    TArray<TWeakObjectPtr<AActor>> Cast[UE_ARRAY_COUNT(Shore::Bodies)];
    TSet<FKey> Held;
    bool Streaming=false;
    int32 GraphicsTier=1;
    float StreamProbe=0;
#include "ResidentMotion.inl"
#include "PassingLook.inl"
#include "Villager.inl"
#include "BanksRuntime.inl"
#include "Dialogue.inl"
#include "Performance.inl"
#include "MerchantHeadRig.inl"
#include "VillagerActing.inl"
#include "StreetRuntime.inl"
#include "TimeRuntime.inl"
#include "HomeCloth.inl"
#include "WindowLight.inl"
#include "HomeArt.inl"
#include "HomeRuntime.inl"
#include "TempleCourt.inl"
#include "DailyLife.inl"
#include "AtlasRuntime.inl"
#include "CookedLifeCheck.inl"
#include "HeroHead.inl"
#include "HeroGarments.inl"
#include "HeroMotion.inl"
#include "Shoulder.inl"
#include "RideHome.inl"
#include "CookedHeroCheck.inl"
#include "SunGaze.inl"
#include "CookedSunCheck.inl"
#include "CookedBedCheck.inl"
#include "DisplayQuality.inl"
#include "LightingSettings.inl"
#include "CookedLightCheck.inl"
#include "ShoreAudio.inl"
#include "CookedShoreCheck.inl"
    void Lean(UWorld* World,float Dt)
    {
        constexpr int32 Count=UE_ARRAY_COUNT(Shore::SwayFrames);
        for(int32 I=0; I<UE_ARRAY_COUNT(Shore::Bodies); ++I)
        {
            // The net crew uses the two permanent pier outfits. While those
            // residents are at the rack, leave their old stations vacant.
            const bool AtRack=Campaign && Pairs[0].Visible;
            if(Campaign && (I==3 || I==4))
            {
                for(auto& Part:Cast[I])
                    if(Part.IsValid() && Part->IsHidden()!=AtRack)Part->SetActorHiddenInGame(AtRack);
                if(AtRack)continue;
            }
            const auto& Pose=Shore::Bodies[I];
            const double Sample=FMath::Fmod(double(World->GetTimeSeconds())*(18.0+I*.58)+I*93.,double(Count));
            const auto& From=Shore::SwayFrames[int32(Sample)];
            const auto& To=Shore::SwayFrames[(int32(Sample)+1)%Count];
            const float Mix=float(Sample-int32(Sample));
            const FVector Local(FMath::Lerp(From[0],To[0],Mix),FMath::Lerp(From[1],To[1],Mix),0);
            const FVector Offset=FQuat(FVector::UpVector,Pose.Heading).RotateVector(Local);
            const FQuat Tilt=FQuat::FindBetweenNormals(FVector::UpVector,(FVector(0,0,132)+Offset).GetSafeNormal());
            FVector Place=Pose.Feet;
            double Yaw=Pose.Heading;
            FQuat Rotation=Tilt;
            if(Campaign && !Valley.Area && !Tale.Bank)
            {
                if(I==5 || I==1)
                {
                    auto& V=Pier[I];
                    const bool Hold=Panel!=EPanel::Outside || (InConversation() && V.Leg==-1);
                    if(I==5)
                    {
                        // Break off from the boat conversation to check the racks.
                        const FWay Rack[]={{1505,213},{1330,174},{1120,205},{907,170}};
                        Visit(V,305,Dt,Place,Yaw,Rack,1.35,14.,95.,Hold);
                    }
                    else
                    {
                        // Keep the opening family interaction and the old errand staffed.
                        const FWay Dock[]={{735,-104},{928,-89},{1120,-105},{1245,-109}};
                        const bool Needed=!Fisher.Mode || (Fisher.Mode==1 && Fisher.Watch==FNet::Family);
                        Visit(V,301,Dt,Place,Yaw,Dock,-1.2,31.,108.,Hold || Needed);
                    }
                    Footfall(Cast[I],V,I);
                    Place.Z+=V.Blend*1.9*FMath::Square(FMath::Sin(V.Cycle()*2.*UE_DOUBLE_PI));
                }
                if(I==4 || I==0)
                {
                    const auto& Partner=Pier[I==4?5:1];
                    if(Partner.Started && Partner.Leg!=-1)
                    {
                        const FVector OffsetToFriend=Partner.Position-Pose.Feet;
                        const double Interest=FMath::Clamp((OffsetToFriend.Size2D()-220.)/150.,0.,1.);
                        const double Follow=FMath::Atan2(OffsetToFriend.Y,OffsetToFriend.X);
                        Yaw=Follow+Interest*FMath::UnwindRadians((I==4?-.4:1.62)-Follow);
                    }
                }
                auto& Body=Pier[I];
                if(I==4 || I==0)
                {
                    if(!Body.Started){Body.Started=true;Body.Pivot.Reset(Pose.Heading);}
                    Body.Pivot.Advance(I,Yaw,Walk.Journal?0.:Dt,false);
                    Body.Heading=Yaw=Body.Pivot.Yaw;
                    Footfall(Cast[I],Body,I);
                }
                Rotation=Tilt*FQuat(FVector::UpVector,Yaw-Pose.Heading);
                Place+=PlantOffset(Body,Yaw);
            }
            const bool Conversing=Walk.Remaining>0 && ((I==0 && Walk.Stage==1) || (I==2 && Walk.Stage==4) || (I==1 && Walk.Stage==5));
            auto& Look=BystanderLooks[I];
            const double Now=World->GetTimeSeconds();
            Look.Update(I,Now,Walk.Location.X-Place.X,Walk.Location.Y-Place.Y,Yaw,
                Riding?-48.:-3.,Riding,
                Campaign && !Valley.Area && !Tale.Bank && Panel==EPanel::Outside && !Conversing &&
                !InConversation() && I!=3 && I!=6 && Pier[I].Blend<.35 && !Tale.BedSite);
            // Hannah's eyes move to the tray before her shoulders follow the reach.
            // Use the same non-periodic action clock as the hand and ease back
            // to the customer rather than rotating her sandals at the stall.
            double Examine=0.,Down=0.,Across=0.;
            if(I==2)
            {
                const auto& Motion=Moves[I];
                const double Stroke=FMath::Clamp(Motion.LiftArc*.47,0.,1.);
                const double Anticipate=FMath::Clamp(1.-Motion.Elapsed/(.72*Motion.Length),0.,1.);
                const double Task=Conversing?0.:(1.-Look.Weight)*FMath::Max(Stroke,Anticipate*.65);
                CounterLook+=(Task-CounterLook)*(1.-FMath::Exp(-6.*FMath::Clamp(double(Dt),0.,.12)));
                Examine=CounterLook;
                Down=.396;
                Across=Motion.Action==1?.071:-.38;
                const FVector Axis(-FMath::Sin(Yaw),FMath::Cos(Yaw),0.);
                const double ClearTable=FMath::SmoothStep(2.26,2.68,Motion.LiftArc);
                Rotation=FQuat(Axis,.079*ClearTable*Examine)*Rotation;
            }
            const double L=Look.Weight;
            const double Blend=L+(1.-L)*Examine;
            const double Share=Blend>.0001?L/Blend:0.;
            FacingTurns[I]=Pier[I].Pivot;
            PerformResident(Cast[I],I,I,Now,Dt,Pier[I].Blend,Conversing,0.f,false,-1,-1,0.f,
                            Blend,FMath::Lerp(Across,Look.Yaw,Share),FMath::Lerp(Down,Look.Pitch,Share));
            const FVector Delta=Place-Rotation.RotateVector(Pose.Feet);
            const bool Seen=Watched(Cast[I]);
            for(auto& Part:Cast[I])
                if(Part.IsValid()) Settle(Part.Get(),Delta,Rotation,Seen);
        }
    }
    double CounterLook=0.;
    FString File() const { return FPaths::ProjectSavedDir()/TEXT("FirstCatch-v1.txt"); }
    void Refresh()
    {
        if (!Active.IsValid()) return;
        for (TActorIterator<AActor> It(Active.Get());It;++It)
        {
            if (It->ActorHasTag(TEXT("Catch"))) It->SetActorHiddenInGame(Walk.Stage>=3);
            if (It->ActorHasTag(TEXT("Bread"))) It->SetActorHiddenInGame(Walk.Stage>=4);
            if (It->ActorHasTag(TEXT("Twine"))) It->SetActorHiddenInGame(Walk.Stage>=1);
            for(int32 I=1;I<=3;++I)
                if (It->ActorHasTag(FName(*FString::Printf(TEXT("Lashing%d"),I))))
                    It->SetActorHiddenInGame(Walk.Knots<I);
        }
        UE_LOG(LogTemp,Display,TEXT("WITNESS stage=%d knots=%d position=%.0f,%.0f"),Walk.Stage,Walk.Knots,Walk.Location.X,Walk.Location.Y);
    }
    void Store()
    {
        Refresh();
        if (!Test)
        {
            FString Record=FString::Printf(TEXT("%d %d %d"),Walk.Stage,Walk.Knots,int(Walk.Reviewed));
            if(!FFileHelper::SaveStringToFile(Record,*File())) UE_LOG(LogTemp,Warning,TEXT("WITNESS checkpoint could not be written"));
        }
    }
    void Start(UWorld* World)
    {
        ReleaseLightMenu();
        HouseLens=Test && !Streaming && FParse::Param(FCommandLine::Get(),TEXT("HouseLens"));
        LoadLighting();
        Active=World;
        PrepareShore(World);
        Hero=FPlayerRig{};
        Riding=false;RideRegion=-1;RideSpeed=0;
        SunInk=SunHold=0.f;
        for(auto& M:Moves)M=FResidentMotion{};
        Lake=Kinneret::FLake{};
        Lake.Setup(World,Test);
        BeginDisplay(World);
        Held.Reset();
        int32 PartCount=0;
        for(auto& Person:Cast)Person.Reset();
        for (TActorIterator<AStaticMeshActor> It(World);It;++It)
        {
            const UStaticMesh* Mesh=It->GetStaticMeshComponent()->GetStaticMesh();
            if(!Mesh) continue;
            const FString Name=Mesh->GetName();
            // The old merged grass meshes can still collide when hidden by
            // the new planting pass. They aren't floors, walls or sound baffles.
            if(Name==TEXT("SM_Meadow_Orchard") || Name==TEXT("SM_Rushes") ||
               Name==TEXT("SM_Stems_Orchard") || Name==TEXT("SM_Heart_Orchard"))
            {
                It->GetStaticMeshComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                continue;
            }
            if(!Name.StartsWith(TEXT("SM_Person"))||Name.Len()<11)continue;
            const int32 Index=Name[9]-'0';
            if(Index<0 || Index>=UE_ARRAY_COUNT(Shore::Bodies))continue;
            It->GetStaticMeshComponent()->SetMobility(EComponentMobility::Movable);
            It->GetStaticMeshComponent()->SetBoundsScale(1.42f);
            Cast[Index].Add(*It);
            ++PartCount;
        }
        UE_LOG(LogTemp,Display,TEXT("WITNESS posture parts=%d"),PartCount);
        Walk={};
        Campaign=World->GetOutermost()->GetName().Contains(TEXT("Kinneret")) && (!Test || FParse::Param(FCommandLine::Get(),TEXT("BanksPreview")));
        if(Campaign){BeginBanks(World,World->GetFirstPlayerController());return;}
        FString Record;
        TArray<FString> Parts;
        if(!Test && FFileHelper::LoadFileToString(Record,*File()) && Record.ParseIntoArrayWS(Parts)==3)
        {
            Walk.Stage=FMath::Clamp(FCString::Atoi(*Parts[0]),0,Shore::Finish);
            Walk.Knots=Walk.Stage==1?FMath::Clamp(FCString::Atoi(*Parts[1]),0,2):(Walk.Stage>1?3:0);
            Walk.Reviewed=Walk.Stage==Shore::Finish && Parts[2]==TEXT("1");
        }
        Refresh();
    }
    void Step(UWorld* World,ELevelTick TickType,float Dt)
    {
        if (!World || !World->IsGameWorld() || !World->GetOutermost()->GetName().Contains(TEXT("/FirstCatch/"))) return;
        APlayerController* PC=World->GetFirstPlayerController();
        if(!PC || !PC->GetPawn() || !PC->IsLocalController()) return;
        if(World!=Active.Get()) Start(World);
        if(DisplayWarmup>0 && --DisplayWarmup==0 && GraphicsTier==2)
            SetQuality(World,GraphicsTier,true);
        if(GraphicsTier==0 && Indoors!=(Tale.BedSite!=0))BalancedBounce();
        RecordFrameSample();
        if(Streaming)
        {
            StreamProbe=PC->WasInputKeyJustPressed(EKeys::Z) ? .55f : FMath::Max(0.f,StreamProbe-Dt);
        }
        Walk.Location=PC->GetPawn()->GetActorLocation();
        if(Campaign && SettingsInput(PC))return;
        Lean(World,Dt);
        Walk.Remaining-=Dt;
        if(Campaign)
        {
            FootControls(PC,Dt);
            Steer(PC,Dt);
            if(Riding || !LifeInput(World,PC,Dt))
            {
                if(Tale.BedSite)InsideHome(World,PC,Dt);
                else
                {
                    WalkChart(Dt);
                    if(!PC->WasInputKeyJustPressed(EKeys::J) && !PC->WasInputKeyJustPressed(EKeys::M))LiveClock(Dt);
                    StreetTick(World,PC,Dt);RunBanks(World,PC,Dt);
                }
            }
            FlushChart();
            FollowOnFoot(World,PC,Dt);
            ReadSun(World,PC,Dt);
            return;
        }
        if(PC->WasInputKeyJustPressed(EKeys::B) && !Walk.Journal && !Walk.Weaving)
        {
            if(Lake.Aboard)Lake.Leave();
            else if(Lake.AtBeach(Walk.Location))Lake.Board(PC);
        }
        if(Lake.Aboard && PC->WasInputKeyJustPressed(EKeys::V))
            Lake.Mode=(Lake.Mode+1)%(Lake.Pos.X>=3080.?3:2);
        Lake.Tick(PC,Dt);
        if(Lake.Aboard)
        {
            if(PC->WasInputKeyJustPressed(EKeys::H))Walk.Hide=!Walk.Hide;
            return;
        }
        TSet<FKey> New;
        for (const FKey& Key:{EKeys::E,EKeys::H,EKeys::J,EKeys::R,EKeys::One,EKeys::Two,EKeys::Three})
        {
            if(PC->WasInputKeyJustPressed(Key) && !Held.Contains(Key)) New.Add(Key);
            if(PC->IsInputKeyDown(Key)) Held.Add(Key);
            else Held.Remove(Key);
        }
        auto Hit=[&New](const FKey& Key){return New.Contains(Key);};
        if(Test && New.Num()>0)UE_LOG(LogTemp,Display,TEXT("WITNESS input stage=%d position=%.0f,%.0f yaw=%.1f"),Walk.Stage,Walk.Location.X,Walk.Location.Y,PC->GetControlRotation().Yaw);
        if(Hit(EKeys::H)) Walk.Hide=!Walk.Hide;
        if(Hit(EKeys::J))
        {
            Walk.Journal=!Walk.Journal;
            UE_LOG(LogTemp,Display,TEXT("WITNESS journal=%d"),int(Walk.Journal));
        }
        if(Walk.Journal)
        {
            if(Hit(EKeys::R) && (PC->IsInputKeyDown(EKeys::LeftShift)||PC->IsInputKeyDown(EKeys::RightShift)))
            {
                Walk={}; Store();
            }
            return;
        }
        if(Walk.Stage==Shore::Finish)
        {
            if(!Walk.Reviewed && (Hit(EKeys::One)||Hit(EKeys::Two)))
            {
                if(Hit(EKeys::One))
                    Walk.Say(TEXT("ELI"),TEXT("I was at the boats. I only heard about the healing. Let me try again."));
                else
                {
                    Walk.Reviewed=true; Store();
                    Walk.Say(TEXT("ELI"),TEXT("Two loaves in my hands. A story to tell Mother on the way home."),7.f);
                }
            }
            return;
        }
        if(!Walk.Near()){Walk.Weaving=false;return;}
        if(Walk.Weaving)
        {
            const int32 Pressed=Hit(EKeys::One)?1:Hit(EKeys::Two)?2:Hit(EKeys::Three)?3:0;
            if(!Pressed)return;
            const int32 Pattern[3]={2,1,3};
            if(Pressed!=Pattern[Walk.Knots])
            {
                Walk.Say(TEXT("ELI"),TEXT("That strand came loose. Follow the marked end."),1.6f);return;
            }
            Walk.Remaining=0;
            if(++Walk.Knots==3)
            {
                Walk.Weaving=false; Walk.Stage++;
                Walk.Say(TEXT("UNCLE"),TEXT("Give it a pull. Good. Take those fish to Hannah before the sun gets high."));
            }
            Store();return;
        }
        if(!Hit(EKeys::E))return;
        switch(Walk.Stage)
        {
            case 0: Walk.Say(TEXT("UNCLE"),TEXT("Here, Eli. Take this twine. The net tore right through the middle."));break;
            case 1: Walk.Weaving=true; Walk.Remaining=0;return;
            case 2: Walk.Say(TEXT("ELI"),TEXT("These will pay for the bread. Hannah is up the path, past the olive tree."));break;
            case 3: Walk.Say(TEXT("HANNAH"),TEXT("Your bread, Eli. Four men just hurried past with a man on a mat. Ask my neighbor."));break;
            case 4: Walk.Say(TEXT("NEIGHBOR"),TEXT("They say Jesus healed a woman at Simon's house. Now some Pharisees are asking who can forgive sins."),8.f);break;
            default: return;
        }
        Walk.Stage++; Store();
    }
    void Draw(AHUD* HUD,UCanvas* Canvas);
public:
    virtual void StartupModule() override
    {
        Test=FParse::Param(FCommandLine::Get(),TEXT("WitnessPreview"));
        Streaming=FParse::Param(FCommandLine::Get(),TEXT("WitnessStream"));
        if(Test && !Streaming && FParse::Param(FCommandLine::Get(),TEXT("BanksPreview")) &&
           FParse::Param(FCommandLine::Get(),TEXT("LifePreview")) && FParse::Param(FCommandLine::Get(),TEXT("CheckCookedLife")))
            CookedCheckHandle=FWorldDelegates::OnWorldPreActorTick.AddRaw(this,&FWitnessModule::CheckCookedLife);
        if(Test && !Streaming && FParse::Param(FCommandLine::Get(),TEXT("BanksPreview")) &&
           FParse::Param(FCommandLine::Get(),TEXT("StreetPreview")) && FParse::Param(FCommandLine::Get(),TEXT("MarketPreview")) &&
           FParse::Param(FCommandLine::Get(),TEXT("CheckCookedHero")))
            HeroCheckHandle=FWorldDelegates::OnWorldPreActorTick.AddRaw(this,&FWitnessModule::CheckCookedHero);
        if(Test && !Streaming && FParse::Param(FCommandLine::Get(),TEXT("BanksPreview")) &&
           FParse::Param(FCommandLine::Get(),TEXT("MarketPreview")) && FParse::Param(FCommandLine::Get(),TEXT("CheckCookedSun")))
            SunCheckHandle=FWorldDelegates::OnWorldPreActorTick.AddRaw(this,&FWitnessModule::CheckCookedSun);
        if(Test && !Streaming && FParse::Param(FCommandLine::Get(),TEXT("BanksPreview")) &&
           FParse::Param(FCommandLine::Get(),TEXT("MarketPreview")) && FParse::Param(FCommandLine::Get(),TEXT("CheckCookedBed")))
            BedCheckHandle=FWorldDelegates::OnWorldPreActorTick.AddRaw(this,&FWitnessModule::CheckCookedBed);
        if(Test && !Streaming && FParse::Param(FCommandLine::Get(),TEXT("BanksPreview")) &&
           FParse::Param(FCommandLine::Get(),TEXT("MarketPreview")) && FParse::Param(FCommandLine::Get(),TEXT("CheckCookedLight")))
            LightCheckHandle=FWorldDelegates::OnWorldPreActorTick.AddRaw(this,&FWitnessModule::CheckCookedLight);
        if(Test && !Streaming && FParse::Param(FCommandLine::Get(),TEXT("BanksPreview")) &&
           FParse::Param(FCommandLine::Get(),TEXT("MarketPreview")) && FParse::Param(FCommandLine::Get(),TEXT("CheckCookedShore")))
            ShoreCheckHandle=FWorldDelegates::OnWorldPreActorTick.AddRaw(this,&FWitnessModule::CheckCookedShore);
        UpdateHandle=FWorldDelegates::OnWorldPostActorTick.AddRaw(this,&FWitnessModule::Step);
        DrawHandle=AHUD::OnHUDPostRender.AddRaw(this,&FWitnessModule::Draw);
    }
    virtual void ShutdownModule() override
    {
        if(EndDisplayHandle.IsValid())FWorldDelegates::OnWorldCleanup.Remove(EndDisplayHandle);
        RestoreQuality();
        ResetMerchantHeads();
        FWorldDelegates::OnWorldPostActorTick.Remove(UpdateHandle);
        if(CookedCheckHandle.IsValid())FWorldDelegates::OnWorldPreActorTick.Remove(CookedCheckHandle);
        if(HeroCheckHandle.IsValid())FWorldDelegates::OnWorldPreActorTick.Remove(HeroCheckHandle);
        if(SunCheckHandle.IsValid())FWorldDelegates::OnWorldPreActorTick.Remove(SunCheckHandle);
        if(BedCheckHandle.IsValid())FWorldDelegates::OnWorldPreActorTick.Remove(BedCheckHandle);
        if(LightCheckHandle.IsValid())FWorldDelegates::OnWorldPreActorTick.Remove(LightCheckHandle);
        if(ShoreCheckHandle.IsValid())FWorldDelegates::OnWorldPreActorTick.Remove(ShoreCheckHandle);
        ReleaseLightMenu();
        AHUD::OnHUDPostRender.Remove(DrawHandle);
    }
};
IMPLEMENT_PRIMARY_GAME_MODULE(FWitnessModule, Witness, "Witness");
#include "LandingOverlay.inl"
