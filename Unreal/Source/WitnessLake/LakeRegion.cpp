#include "LakeRegion.h"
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
void ALakeGame::StartPlay()
{
    Super::StartPlay();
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
    if(FApp::CanEverRender())DressShore();
    const bool bNight=ALakeMission::Tested();
    if(!Trying&&!bNight)return;
    int32 Tier=2;FParse::Value(FCommandLine::Get(),TEXT("LakeQuality="),Tier);
    Scalability::FQualityLevels Quality;Quality.SetFromSingleQualityLevel(Tier);
    Scalability::SetQualityLevels(Quality);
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
void ALakeWalker::Look(APlayerController* PC)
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
    if(bSeated)return;
    const FRotationMatrix Way(FRotator(0,GetControlRotation().Yaw,0));
    const auto Down=[PC](const FKey& K){return PC->IsInputKeyDown(K)?1.f:0.f;};
    GetCharacterMovement()->MaxWalkSpeed=Down(EKeys::LeftAlt)>0?Stroll:Down(EKeys::LeftShift)>0?Jog*1.6f:Jog;
    GetCharacterMovement()->MaxWalkSpeed*=Burden;
    if(bRiding)GetCharacterMovement()->MaxWalkSpeed=Down(EKeys::LeftShift)>0?680:315;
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
    Stuck=Way.Size()<220?0:Stuck+Dt;
    if(Stuck>6)
    {
        UE_LOG(LogTemp,Error,TEXT("LAKE stuck at %.0f,%.0f,%.0f on the way to %.0f,%.0f,%.0f"),Here.X,Here.Y,Here.Z,Goal.X,Goal.Y,Goal.Z);
        FPlatformMisc::RequestExit(false);Next=Route.Num();return;
    }
    if(Way.Size()>=220)return;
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
    else if(APlayerController* PC=Cast<APlayerController>(GetController()))Look(PC);
    if(!bSeated)KeepInside();
    if(!Trying&&!ALakeMission::Tested())Ride(Dt);
    if(FApp::CanEverRender())Follow(Dt);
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
    const LakeClock::FTimePeriod& LocalHour(const ALakeMission& M)
    {
        float Hour=-1;
        if(const auto* Town=Cast<ATownDay>(&M))Hour=Town->TimeOfDay();
        else for(TActorIterator<ATownsfolk> It(M.GetWorld());It;++It){Hour=It->Hour;break;}
        if(Hour<0)Hour=M.IsA<ANightCatch>()?(M.Mood().SunPitch>0?22.f:17.5f):M.Story->LastHour;
        return LakeClock::Periods[LakeClock::PeriodAt(FMath::FloorToInt(FMath::Max(0.f,Hour)*60)%1440)];
    }
}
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
    FString Line,Left=M.Goal;
    while(Left.Split(TEXT(". "),&Line,&Left))Jobs.Add(Line);
    if(!Left.IsEmpty())Jobs.Add(Left);
    for(const FLakeOffer& O:LakeOffers())
        if(O.bSide&&S.Heard.Contains(O.Key)&&!S.Past.Contains(O.Mission))Jobs.AddUnique(O.Goal);
    constexpr int32 Each=3;
    const int32 Pages=FMath::Max(1,FMath::DivideAndRoundUp(FMath::Max(Jobs.Num(),S.Journal.Num()),Each));
    Page=FMath::Clamp(Page+int(PC->WasInputKeyJustPressed(EKeys::D))-int(PC->WasInputKeyJustPressed(EKeys::A)),0,Pages-1);
    for(int32 I=Each*Page;I<FMath::Min(Jobs.Num(),Each*Page+Each);++I)
        Y+=Write(Jobs[I].Len()>93?Jobs[I].Left(90)+TEXT("..."):Jobs[I],L,Y,14,I==0?Rust:Ink,false,Wide)+H*.014f;
    Write(FString::Printf(TEXT("Health %d     Strength %d     Intelligence %d"),S.Health,S.Strength,S.Intelligence),L,.672f*H,13,Blue,false);
    Y=.237f*H;
    if(!S.Journal.Num())Write(TEXT("No entries yet"),R,Y,14,Ink,false);
    for(int32 I=Each*Page;I<FMath::Min(S.Journal.Num(),Each*Page+Each);++I)
    {
        const FString& Entry=S.Journal[S.Journal.Num()-I-1];
        Y+=Write(Entry.Len()>117?Entry.Left(114)+TEXT("..."):Entry,R,Y,14,Ink,false,Wide)+H*.01f;
    }
    if(Pages>1)Write(FString::Printf(TEXT("A   %d / %d   D"),Page+1,Pages),R,H*.682f,12,Blue,false);
    ULakeSound* Sound=GetWorld()->GetSubsystem<ULakeSound>();
    const int32 Loud=Sound?Sound->Loudness():0,Much=Shows();
    auto* Me=Cast<ALakeWalker>(PC->GetPawn());
    Write(TEXT("1  Return      2  Map      5  Title      6  Quit"),L,H*.763f,13,Ink,false);
    Write(TEXT("V  View   Ctrl  Crouch   E  Use   R  Ride"),L,H*.827f,12,Blue,false);
    Write(FString::Printf(TEXT("3  Sound %s     4  %s"),Loud==2?TEXT("full"):Loud?TEXT("half"):TEXT("off"),
        Much==2?TEXT("Guided"):Much?TEXT("Standard"):TEXT("Immersive")),R,H*.763f,13,Ink,false);
    Write(Me&&Me->bNatural?TEXT("7  Realistic light"):TEXT("7  Standard light"),R,H*.827f,12,Blue,false);
    const auto Hit=[PC](FKey K){return PC->WasInputKeyJustPressed(K);};
    if(Hit(EKeys::Three)&&Sound)Sound->Turn((Loud+2)%3);
    if(Hit(EKeys::Four))Shows((Much+1)%3);
    if(Hit(EKeys::Two))bMap=true;
    if(Hit(EKeys::Seven)&&Me)
    {
        Me->bNatural=!Me->bNatural;
        GConfig->SetBool(TEXT("Lake"),TEXT("Natural"),Me->bNatural,GGameUserSettingsIni);
        GConfig->Flush(false,GGameUserSettingsIni);
    }
    const bool Back=Hit(EKeys::Five),Quit=Hit(EKeys::Six);
    if(!Back&&!Quit&&!Hit(EKeys::One))return;
    if(Back||Quit)if(auto* Day=Cast<ATownDay>(const_cast<ALakeMission*>(&M)))Day->Checkpoint();
    UGameplayStatics::SetGamePaused(this,false);
    if(Back)UGameplayStatics::OpenLevel(this,FName(*UGameplayStatics::GetCurrentLevelName(this)));
    if(Quit)UKismetSystemLibrary::QuitGame(this,PC,EQuitPreference::Quit,false);
}
int32 ALakeHUD::Shows(int32 Set)
{
    static int32 Much=-1;
    if(Set>=0){Much=Set;GConfig->SetInt(TEXT("Lake"),TEXT("Screen"),Much,GGameUserSettingsIni);GConfig->Flush(false,GGameUserSettingsIni);}
    if(Much<0){Much=1;GConfig->GetInt(TEXT("Lake"),TEXT("Screen"),Much,GGameUserSettingsIni);Much=FMath::Clamp(Much,0,2);}
    return Much;
}
void ALakeHUD::Chart(const ALakeMission& M,APlayerController* PC)
{
    // The sheet is drawn wider than a screen is high, and slides under the frame. Tools/lake_map.py draws it.
    const float W=Canvas->ClipX,H=Canvas->ClipY;const FLinearColor Gold(1,.78f,.42f),Dim(.78f,.73f,.65f),Red(.42f,.03f,.02f);constexpr float Wide=2268,Deep=3150;
    DrawRect(FLinearColor(.02f,.016f,.012f,.92f),0,0,W,H);
    if(!Sheet)Sheet=FImageUtils::ImportFileAsTexture2D(FPaths::ProjectContentDir()/TEXT("Town/lake_map.jpg"));if(!Sheet)return;
    if(PC->WasInputKeyJustPressed(EKeys::Z)){bLocal=!bLocal;Pan=-1;}
    const float L=W*.62f,X=W*.31f,Y=H*.04f,T=H*.92f,K=L/(bLocal?390.f:Wide),Room=FMath::Max(0.f,Deep*K-T);
    const FVector At=PC->GetPawn()?PC->GetPawn()->GetActorLocation()/100:FVector::ZeroVector;
    const float ScrollX=FMath::Clamp(float(At.X)*K-L/2,0.f,FMath::Max(0.f,Wide*K-L));
    if(Pan<0)Pan=FMath::Clamp(float(At.Y)*K-T/2,0.f,Room);
    Pan=FMath::Clamp(Pan+float(FApp::GetDeltaTime())*H*.9f*(float(PC->IsInputKeyDown(EKeys::S))-float(PC->IsInputKeyDown(EKeys::W)))+H*.12f*(float(PC->WasInputKeyJustPressed(EKeys::MouseScrollDown))-float(PC->WasInputKeyJustPressed(EKeys::MouseScrollUp))),0.f,Room);
    FCanvasTileItem Tile(FVector2D(X,Y),Sheet->GetResource(),FVector2D(L,T),FVector2D(ScrollX/(Wide*K),Pan/(Deep*K)),FVector2D((L+ScrollX)/(Wide*K),(Pan+T)/(Deep*K)),FLinearColor::White);Tile.BlendMode=SE_BLEND_Opaque;Canvas->DrawItem(Tile);
    const auto Known=[&](int32 A,int32 B)
    {
        return M.Story->Explored.Contains(FIntPoint(A,B)) ||
            (A==FMath::FloorToInt(At.X/100)&&B==FMath::FloorToInt(At.Y/100));
    };
    for(int32 B=0;B<32;++B)for(int32 A=0;A<23;++A)
    {
        if(Known(A,B))continue;
        const float Left=FMath::Max(X,X+A*100*K-ScrollX),Right=FMath::Min(X+L,X+(A+1)*100*K-ScrollX);
        const float Top=FMath::Max(Y,Y+B*100*K-Pan),Bottom=FMath::Min(Y+T,Y+(B+1)*100*K-Pan);
        if(Bottom<=Top||Right<=Left)continue;
        DrawRect(FLinearColor(.36f,.264f,.144f,1),Left,Top,Right-Left+.5f,Bottom-Top+.45f);
    }
    const auto On=[&](const FVector& P){return FVector2D(X+P.X*K-ScrollX,Y+P.Y*K-Pan);};const auto Inside=[&](const FVector2D& P){return P.X>X+8&&P.X<X+L-8&&P.Y>Y+8&&P.Y<Y+T-8;};
    const auto Three=[&](FVector2D A,FVector2D B,FVector2D C,const FLinearColor& Ink){FCanvasTriangleItem I(A,B,C,GWhiteTexture);I.SetColor(Ink);Canvas->DrawItem(I);};const float U=H/720;
    const FLinearColor Side(.038f,.20f,.35f),Food(.02f,.19f,.04f),Home(.14f,.027f,.012f),Law(.26f,.045f,.24f);
    const auto Mark=[&](FVector2D Pos,FLinearColor Ink,float Radius)
    {
        if(!Known(FMath::FloorToInt(Pos.X/10000),FMath::FloorToInt(Pos.Y/10000)))return;
        const FVector2D C=On(FVector(Pos/100,0));
        if(!Inside(C))return;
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
    }
    if(TArray<FVector> Main;Shows()>0)
    {
        M.Awaits(Main);
        for(const FVector& P:Main)if(const FVector2D C=On(P/100);Inside(C))for(const float R:{7.f,4.f}){const FLinearColor Ink=R>5?FLinearColor(.05f,.02f,.01f):Red;Three(C+FVector2D(0,-R*U),C+FVector2D(R*U,0),C+FVector2D(-R*U,0),Ink);Three(C+FVector2D(0,R*U),C+FVector2D(-R*U,0),C+FVector2D(R*U,0),Ink);}
    }
    if(const FVector2D C=On(At);Inside(C))
    {
        const float Turn=FMath::DegreesToRadians(PC->GetControlRotation().Yaw);const FVector2D F(FMath::Cos(Turn),FMath::Sin(Turn)),S(-F.Y,F.X);
        for(const float R:{1.f,.62f}){const FLinearColor Ink=R>.9f?FLinearColor(.02f,.01f,.005f):FLinearColor(1,.72f,.22f);Three(C+F*13*U*R,C-F*9*U*R+S*8*U*R,C-F*4.5f*U*R,Ink);Three(C+F*13*U*R,C-F*4.5f*U*R,C-F*9*U*R-S*8*U*R,Ink);}
    }
    float D=H*.08f;Write(TEXT("Map"),W*.05f,D,18,Gold,false);D+=H*.07f;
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
    if(I>=Length)
    {
        if(I==Length+3){UE_LOG(LogTemp,Display,TEXT("LAKE recorded %d frames"),Length);FPlatformMisc::RequestExit(false);}
        return;
    }
    if(FParse::Param(FCommandLine::Get(),TEXT("LakeWalk")))
    {
        if(I==-Warm)
        {
            float A=-101,B=31;
            FParse::Value(FCommandLine::Get(),TEXT("LakeA="),A);FParse::Value(FCommandLine::Get(),TEXT("LakeB="),B);
            for(TActorIterator<ATownDay> Day(GetWorld());Day;++Day)
                Me->TeleportTo(Day->Spot({A,B})+FVector(0,0,94),FRotator::ZeroRotator);
        }
        float Facing=-18;FParse::Value(FCommandLine::Get(),TEXT("LakeFacing="),Facing);
        if(I<154)
        {
            const float T=FMath::Clamp(I/154.f,0.f,1.f);
            PC->SetControlRotation(FRotator(-8,Facing+7.f-14.f*T,0));
            if(I>=0&&I<134)Me->AddMovementInput(FRotator(0,Facing,0).Vector(),.34f);
        }
        if(I==154){Page=0;bMap=false;Pan=-1;UGameplayStatics::SetGamePaused(this,true);UE_LOG(LogTemp,Display,TEXT("LAKE journal in %.4f"),GetWorld()->GetTimeSeconds());}
        if(I==210)bMap=true;
        if(I==260){UE_LOG(LogTemp,Display,TEXT("LAKE journal out %.4f"),GetWorld()->GetTimeSeconds());UGameplayStatics::SetGamePaused(this,false);bMap=false;Me->bShoulder=false;}
        if(I>260)PC->SetControlRotation(FRotator(-6,Facing-7.f+(I-260)*.43f,0));
    }
    if(I>=0)
    {
        if(I%24==0)UE_LOG(LogTemp,Display,TEXT("LAKE reel %d at %s"),I,*Me->GetActorLocation().ToString());
        FScreenshotRequest::RequestScreenshot(Film/FString::Printf(TEXT("f%05d.png"),I),false,false);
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
    if(!Face)
    {
        Face=NewObject<UFont>(this);Face->FontCacheType=EFontCacheType::Runtime;
        Face->GetMutableInternalCompositeFont()=FCompositeFont(TEXT("Regular"),FPaths::ProjectContentDir()/TEXT("Lettering/SourceSerif4-Semibold.ttf"),EFontHinting::AutoLight,EFontLoadingPolicy::LazyLoad);
        Hand=NewObject<UFont>(this);Hand->FontCacheType=EFontCacheType::Runtime;
        Hand->GetMutableInternalCompositeFont()=FCompositeFont(TEXT("Regular"),FPaths::ProjectContentDir()/TEXT("Lettering/Kalam-Regular.ttf"),EFontHinting::AutoLight,EFontLoadingPolicy::LazyLoad);
    }
    const float W=Canvas->ClipX,H=Canvas->ClipY;
    const FLinearColor Pale(1,.96f,.88f),Gold(1,.78f,.42f);
    if(Me->NoticeLeft>0)Write(Me->Notice,W/2,H*.78f,17,FLinearColor(1,.96f,.88f,FMath::Min(1.f,Me->NoticeLeft)),true,W*.7f);
    const ALakeMission* M=nullptr;for(TActorIterator<ALakeMission> It(GetWorld());It;++It)if(!It->IsActorBeingDestroyed())M=*It;
    if(!M||!M->Story)return;
    if(APlayerController* PC=GetOwningPlayerController();PC&&!M->IsA<ALakeTitle>())
    {
        // -LakePause opens it by itself, for a picture.
        static const bool bShown=ALakeMission::Tested()&&FParse::Param(FCommandLine::Get(),TEXT("LakePause"));
        if(PC->WasInputKeyJustPressed(EKeys::M)){const bool bOut=bMap&&UGameplayStatics::IsGamePaused(this);bMap=!bOut;Pan=-1;UGameplayStatics::SetGamePaused(this,!bOut);}
        if(PC->WasInputKeyJustPressed(EKeys::Escape)||PC->WasInputKeyJustPressed(EKeys::J)||(bShown&&Opened==0&&GetWorld()->GetTimeSeconds()>14)){const bool bStop=!UGameplayStatics::IsGamePaused(this);UGameplayStatics::SetGamePaused(this,bStop);Page=0;bMap=false;Pan=-1;Opened=FPlatformTime::Seconds();}
        if(UGameplayStatics::IsGamePaused(this))
        {
            bJournal=true;
            if(bMap)Chart(*M,PC);else Rest(*M,PC);if(!bShown)return;
            const double Open=FPlatformTime::Seconds()-Opened;static bool bTook=false;if(Open>2&&!bTook){bTook=true;FScreenshotRequest::RequestScreenshot(TEXT("night00_Pause.png"),true,false);}
            static bool bDrew=false;if(Open>3)bMap=true;if(Open>5&&!bDrew){bDrew=true;FScreenshotRequest::RequestScreenshot(TEXT("night01_Map.png"),true,false);}
            if(Open>7){UGameplayStatics::SetGamePaused(this,false);UE_LOG(LogTemp,Display,TEXT("NIGHT finished: stood still, and went on"));FPlatformMisc::RequestExit(false);}
            return;
        }
    }
    if(M->Dark>.001f)DrawRect(FLinearColor(0,0,0,FMath::Clamp(M->Dark,0.f,1.f)),0,0,W,H);
    if(const ALakeTitle* T=Cast<ALakeTitle>(M);T&&T->bCredits)
    {
        DrawRect(FLinearColor(.02f,.016f,.012f,.80f),W*.14f,H*.07f,W*.72f,H*.49f);float Y=H*.10f;Write(TEXT("Credits"),W*.17f,Y,20,Gold,false);Y+=H*.075f;
        for(const TCHAR* L:{TEXT("The land around the lake: Copernicus GLO-30 DEM, \u00A9 DLR e.V. 2010\u20132014 and \u00A9 Airbus Defence and Space GmbH 2014\u20132018, provided under COPERNICUS by the European Union and ESA."),
            TEXT("Dialogue runs on ink by Inkle Ltd. and Inkpot by The Chinese Room, used under the MIT License."),
            TEXT("The lettering is Source Serif 4 by Adobe, used under the SIL Open Font License."),
            TEXT("The Witness uses the Unreal\u00AE Engine. Unreal\u00AE is a trademark or registered trademark of Epic Games, Inc. in the United States of America and elsewhere. Unreal\u00AE Engine, Copyright 1998\u20132026, Epic Games, Inc. All rights reserved.")})Y+=Write(L,W*.17f,Y,13,Pale,false,W*.66f)+H*.02f;
    }
    const bool bName=M->IsA<ALakeTitle>();if(!bName&&Shows()>0&&M->Dark<.5f)Bearing(*M,Me->GetControlRotation().Yaw);
    if(M->CardLeft>0&&!M->Card.IsEmpty())Write(M->Card,W/2,H*(bName?.13f:.44f),bName?58:26,FLinearColor(1,.96f,.88f,FMath::Clamp(M->CardLeft,0.f,1.f)),true,W*.8f);
    // A long list goes away once he has had time to read it, and is in his journal. The least of screens keeps none.
    if(M->Goal!=GoalWas){GoalWas=M->Goal;GoalAt=GetWorld()->GetTimeSeconds();}
    // Three things at a time are enough to walk about with.
    FString Goal=M->Goal;{TArray<FString> Do;FString Left=Goal,One;while(Left.Split(TEXT(". "),&One,&Left))Do.Add(One+TEXT("."));Do.Add(Left);if(Do.Num()>4){const int32 More=Do.Num()-4;Do.SetNum(4);Goal=FString::Join(Do,TEXT(" "))+FString::Printf(TEXT(" And %d more, in your journal (Esc)."),More);}}
    if(Shows()<2&&M->IsA<ATownDay>()){int32 Stop;if(Goal.FindChar('.',Stop))Goal.LeftInline(Stop+1);}
    if(!Goal.IsEmpty()&&(Shows()>1||GetWorld()->GetTimeSeconds()-GoalAt<(Shows()?25:8)||(Shows()&&Goal.Len()<110)))
    {
        const float Deep=Write(Goal,W*.03f,H*.045f,14,FLinearColor(0,0,0,0),false,W*.36f);
        DrawRect(FLinearColor(0,0,0,.34f),W*.02f,H*.036f,FMath::Min(W*.38f,Goal.Len()*14*H/720*.64f+W*.024f),Deep+H*.022f);Write(Goal,W*.03f,H*.045f,14,Pale,false,W*.36f);
    }
    const ULakeStory& S=*M->Story;
    if(!bName&&S.ClueLeft<=0&&M->Dark<.2f)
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
        else if(Shows()>0)Write(TEXT("J   Journal     M   Map"),W*.89f,H*.045f,12,Pale,true);
    }
    if(S.ClueLeft>0)
    {
        const float A=FMath::Clamp(S.ClueLeft,0.f,1.f);DrawRect(FLinearColor(.02f,.016f,.012f,.62f*A),W*.66f,H*.04f,W*.31f,H*.15f);
        Write(TEXT("Added to your journal"),W*.675f,H*.05f,11,FLinearColor(1,.78f,.42f,A),false);Write(S.Clue,W*.675f,H*.085f,13,FLinearColor(1,.96f,.88f,A),false,W*.28f);
    }
    if(S.Choices.Num())
    {
        const float Row=H*.052f,Top=H*.60f;DrawRect(FLinearColor(.02f,.016f,.012f,.62f),W*.2f,Top-H*.02f,W*.6f,Row*S.Choices.Num()+H*.035f);
        for(int32 I=0;I<S.Choices.Num();++I){Write(FString::FromInt(I+1),W*.22f,Top+Row*I,15,Gold,false);Write(S.Choices[I],W*.245f,Top+Row*I,15,Pale,false);}
    }
    if(!S.Words.IsEmpty())
    {
        const FString* Known=S.Voices.Find(S.Speaker);const FString Who=Known?*Known:S.Speaker.IsEmpty()||S.Speaker==TEXT("player")?FString(TEXT("You")):S.Speaker==TEXT("ezra")&&!S.Journal.Num()&&M->IsA<ANightCatch>()?FString(TEXT("The man")):S.Speaker.Left(1).ToUpper()+S.Speaker.Mid(1);
        const float Size=S.bWhisper?15:17,Lines=FMath::CeilToFloat(S.Words.Len()*Size*H/720*.60f/(W*.62f)),Deep=Lines*Size*H/720*1.75f+H*.05f;
        DrawRect(FLinearColor(0,0,0,.34f),W*.17f,H*.958f-Deep,W*.66f,Deep);
        const float Up=Write(S.Words,W/2,H*.95f,Size,S.bWhisper?Pale*.82f:Pale,true,W*.62f,true);
        Write(Who,W/2,H*.95f-Up-H*.034f,12,Gold,true);
    }
    if(!M->Prompt.IsEmpty()&&!S.Choices.Num())
    {
        const float Long=M->Prompt.Len()*15*H/720*.60f+W*.02f;DrawRect(FLinearColor(0,0,0,.34f),W/2-Long/2,H*.692f,Long,H*.046f);
        Write(M->Prompt,W/2,H*.70f,15,Pale,true);
    }
    if(!M->Coin.IsEmpty())Write(M->Coin,W*.03f,H*.935f,15,Gold,false);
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
