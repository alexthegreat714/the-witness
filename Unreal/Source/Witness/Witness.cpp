#include "Modules/ModuleManager.h"
#include "Engine/World.h"
#include "Engine/Engine.h"
#include "Engine/Canvas.h"
#include "CanvasItem.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/DirectionalLight.h"
#include "Components/VolumetricCloudComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/PointLightComponent.h"
#if WITH_EDITOR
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
#include "Sound/SoundAttenuation.h"
#include "Components/AudioComponent.h"
#include "Banks.inl"
#include "Components/StaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#if WITH_EDITOR
#include "AssetCompilingManager.h"
#endif
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/HUD.h"
#include "InputCoreTypes.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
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
    float StreamProbe=0;
#include "ResidentMotion.inl"
#include "BanksRuntime.inl"
#include "Dialogue.inl"
#include "Performance.inl"
#include "StreetRuntime.inl"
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
                    Place.Z+=V.Blend*1.9*FMath::Square(FMath::Sin(V.Travel*UE_DOUBLE_PI/52.));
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
                    if(!Body.Started){Body.Started=true;Body.Heading=Pose.Heading;}
                    Body.Heading+=FMath::Clamp(FMath::UnwindRadians(Yaw-Body.Heading),-1.8*Dt,1.8*Dt);
                    Yaw=Body.Heading;
                }
                Rotation=Tilt*FQuat(FVector::UpVector,Yaw-Pose.Heading);
            }
            const bool Conversing=Walk.Remaining>0 && ((I==0 && Walk.Stage==1) || (I==2 && Walk.Stage==4) || (I==1 && Walk.Stage==5));
            PerformResident(Cast[I],I,I,World->GetTimeSeconds(),Dt,Pier[I].Blend,Conversing);
            const FVector Delta=Place-Rotation.RotateVector(Pose.Feet);
            for(auto& Part:Cast[I])
                if(Part.IsValid()) Part->SetActorLocationAndRotation(Delta,Rotation,false,nullptr,ETeleportType::TeleportPhysics);
        }
    }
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
        Active=World;
        for(auto& M:Moves)M=FResidentMotion{};
        Lake=Kinneret::FLake{};
        Lake.Setup(World,Test);
        Held.Reset();
        int32 PartCount=0;
        for(auto& Person:Cast)Person.Reset();
        for (TActorIterator<AStaticMeshActor> It(World);It;++It)
        {
            const UStaticMesh* Mesh=It->GetStaticMeshComponent()->GetStaticMesh();
            if(!Mesh) continue;
            const FString Name=Mesh->GetName();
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
        if(Streaming)
        {
            StreamProbe=PC->WasInputKeyJustPressed(EKeys::Z) ? .55f : FMath::Max(0.f,StreamProbe-Dt);
        }
        Walk.Location=PC->GetPawn()->GetActorLocation();
        Lean(World,Dt);
        Walk.Remaining-=Dt;
        if(Campaign){StreetTick(World,PC,Dt);RunBanks(World,PC,Dt);return;}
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
        UpdateHandle=FWorldDelegates::OnWorldPostActorTick.AddRaw(this,&FWitnessModule::Step);
        DrawHandle=AHUD::OnHUDPostRender.AddRaw(this,&FWitnessModule::Draw);
    }
    virtual void ShutdownModule() override
    {
        FWorldDelegates::OnWorldPostActorTick.Remove(UpdateHandle);
        AHUD::OnHUDPostRender.Remove(DrawHandle);
    }
};
IMPLEMENT_PRIMARY_GAME_MODULE(FWitnessModule, Witness, "Witness");
#include "LandingOverlay.inl"
