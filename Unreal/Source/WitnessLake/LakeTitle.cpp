#include "LakeTitle.h"
#include "LakeRegion.h"
#include "LakeStory.h"
#include "LastPenny.h"
#include "MarketMorning.h"
#include "NightCatch.h"
#include "Townsfolk.h"
#include "LakeBasketQA.inl"
#include "LakeBasketSlot.inl"

namespace
{
    constexpr const TCHAR* BasketStart=TEXT("Play First Basket   /   Separate save");
    constexpr const TCHAR* BasketResume=TEXT("Continue First Basket   /   Separate save");
}
#include "Camera/CameraComponent.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/FileHelper.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "GameFramework/PlayerController.h"

void ALakeTitle::BeginPlay()
{
    Super::BeginPlay();if(!SetUp())return;
    bKept=ULakeStory::Kept();
    // Preview just the hour from the local slot, without opening Ink or touching a streaming guest.
    if(bKept&&!FParse::Param(FCommandLine::Get(),TEXT("WitnessStream")))
    {
        FString Json;TSharedPtr<FJsonObject> O;double Hour=0;
        if(FFileHelper::LoadFileToString(Json,*(FPaths::ProjectSavedDir()/TEXT("SaveGames/witness.json")))&&
           FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Json),O)&&O&&
           O->TryGetNumberField(TEXT("hour"),Hour)&&Hour>=0&&Hour<24)PreviewHour=Hour;
    }
    MakeNight();Now=Want=TownSky(PreviewHour);Dark=1;Me->bSeated=true;Me->SetActorEnableCollision(false);
    Me->SetActorLocation(Spot({-30,-9})+FVector(0,0,150));LookPoint=Spot({-9,-60})+FVector(0,0,-40);Look(LookPoint);Goal.Reset();Card=TEXT("The Witness");CardLeft=1e6;
    Offers();
}
int32 ALakeTitle::StoryIndex() const {return FMath::Max(0,Story->Choices.IndexOfByKey(TEXT("Settings")));}
void ALakeTitle::Offers()
{
    auto& List=Story->Choices;
    List.Reset();Cursor=0;
    if(bCredits){List.Add(TEXT("Back"));return;}
    if(bConfirm){List={TEXT("Keep my checkpoint"),TEXT("Start over")};return;}
    if(bExtras){List={TEXT("Kinneret"),TEXT("Credits"),TEXT("Back")};return;}
    if(bKept)List.Add(TEXT("Continue"));
    List.Add(TEXT("New Story"));
    if(LakeBasketSlot::Available())List.Add(LakeBasketSlot::Saved()?BasketResume:BasketStart);
    List.Add(TEXT("Settings"));List.Add(TEXT("Extras"));List.Add(TEXT("Quit"));
}
extern void LakeFinishTraderArrival(UWorld* World);
void ALakeTitle::Tick(float Dt)
{
    Super::Tick(Dt);if(!Me)return;
    Dt=FMath::Min(Dt,.1f);In+=Dt;Clock+=Dt;Timing();Dark=FMath::FInterpConstantTo(Dark,Goes>=0?1:0,Dt,Goes>=0?1.2f:.5f);Shine(Dt);
    // A very slow pan from the pier. Keep the camera anchored to real water.
    Look(LookPoint+FVector(385+210*FMath::Sin(Clock*.084f),0,45*FMath::Cos(Clock*.107f)-Dark*155));
    if(bOptions)return;
    FHands H=Read(Dt);
    if(!bAuto&&Goes<0&&Story->Choices.Num())
    {
        auto* PC=Cast<APlayerController>(Me->GetController());
        if(!PC)return;
        const auto Hit=[&](FKey Key){return PC->WasInputKeyJustPressed(Key);};
        // Legacy quick keys are safe only on the landing page. Confirmation
        // always requires selecting the row and accepting it explicitly.
        if(bConfirm||bExtras||bCredits)H.Pick=-1;
        const bool Back=Hit(EKeys::Escape)||Hit(EKeys::BackSpace)||Hit(EKeys::Gamepad_FaceButton_Right);
        if(Back)
        {
            if(bCredits){bCredits=false;Offers();Cursor=1;}
            else if(bExtras||bConfirm){const bool Extra=bExtras;bExtras=bConfirm=false;Offers();if(Extra)Cursor=Story->Choices.IndexOfByKey(TEXT("Extras"));}
            return;
        }
        const int32 N=Story->Choices.Num();
        const bool Next=Hit(EKeys::S)||Hit(EKeys::Down)||Hit(EKeys::Gamepad_DPad_Down)||Hit(EKeys::MouseScrollDown);
        const bool Prev=Hit(EKeys::W)||Hit(EKeys::Up)||Hit(EKeys::Gamepad_DPad_Up)||Hit(EKeys::MouseScrollUp);
        Cursor=(Cursor+N+int32(Next)-int32(Prev))%N;
        if(H.bNext||H.bUse||Hit(EKeys::Gamepad_FaceButton_Bottom))H.Pick=Cursor;
    }
    if(bAuto&&In>4&&Goes<0){if(Shots<(bSeen?2:1))Shot(TEXT("title"));if(In>5&&!bCredits&&!bSeen){bSeen=true;bExtras=true;Offers();H.Pick=1;In=0;}else if(In>5)H.Pick=0;}
#if !UE_BUILD_SHIPPING
    if(!FirstBasketQA::Route().IsEmpty()&&In>1&&Goes<0)
    {
        const bool Quick=FParse::Param(FCommandLine::Get(),TEXT("LakeTestQuick"));
        const bool Fresh=FirstBasketQA::Route()==TEXT("earn")&&!FParse::Param(FCommandLine::Get(),TEXT("LakeStray"));
        H.Pick=Story->Choices.IndexOfByKey(Quick?(Fresh?BasketStart:BasketResume):TEXT("Continue"));
        if(H.Pick<0||H.Pick>=6||!Story->Choices.Contains(TEXT("Continue")))
        {UE_LOG(LogTemp,Error,TEXT("BASKET missing title choice"));FPlatformMisc::RequestExit(false);return;}
        UE_LOG(LogTemp,Display,TEXT("BASKET title %s"),*Story->Choices[H.Pick]);
    }
#endif
    if(Goes<0)
    {
        if(!Story->Choices.IsValidIndex(H.Pick))return;
        const FString P=Story->Choices[H.Pick];
        UE_LOG(LogTemp,Display,TEXT("LAKE front %s"),*P);
        if(P==TEXT("Settings")){bOptions=true;return;}
        if(P==TEXT("Extras")){bExtras=true;Offers();return;}
        if(P==TEXT("Credits")){bCredits=true;Offers();return;}
        if(P==TEXT("Back")){if(bCredits){bCredits=false;if(bAuto)bExtras=false;}else bExtras=false;Offers();return;}
        if(P==TEXT("New Story")&&bKept){bConfirm=true;Offers();return;}
        if(P==TEXT("Keep my checkpoint")){bConfirm=false;Offers();return;}
        bConfirm=false;

        Goes=P==TEXT("Continue")?1:P==TEXT("Quit")?2:P==TEXT("Kinneret")?3:
            P==BasketStart?4:P==BasketResume?5:0;
        Story->Choices.Reset();return;
    }
    if(Dark<.999f)return;
    if(Goes==3){UGameplayStatics::OpenLevel(this,FName(TEXT("/Game/FirstCatch/Kinneret")));return;}
    if(Goes==2){UKismetSystemLibrary::QuitGame(this,nullptr,EQuitPreference::Quit,false);return;}
    int32 At=1;float Hour=7.5f;
    LakeBasketSlot::Select(Story,Goes==4||Goes==5);
    if(Goes==4)
    {
        if(LakeBasketSlot::Saved()||!LakeBasketSlot::Active(Story)){Goes=-1;Offers();return;}
        At=4;Hour=9.8f;
    }
    if((Goes==1||Goes==5)&&!Story->Recalls(At,Hour))
    {
        LakeBasketSlot::Select(Story,false);
        Goes=-1;Offers();Me->Notice=TEXT("Could not read this save.");Me->NoticeLeft=5;return;
    }
    Me->bSeated=false;Me->SetActorEnableCollision(true);
    UE_LOG(LogTemp,Display,TEXT("NIGHT goes on from %d at %.1f, %d behind him"),At,Hour,Story->Past.Num());
    const auto Into=[this](auto* Next){Next->Story=Story;Next->FinishSpawning(FTransform::Identity);Destroy();};
    if(At>=4)
    {
        ATownDay* T=GetWorld()->SpawnActorDeferred<ATownDay>(ATownDay::StaticClass(),FTransform::Identity);
        T->bAfter=true;T->Opens=Hour;
        if(!Story->RestorePlace(Me))Place(FVector2D(12,24),Spot(FVector2D(40,14))+FVector(0,0,150));
        Into(T);
        if(IsValid(T))LakeFinishTraderArrival(T->GetWorld());
    }
    else if(At==3)Into(GetWorld()->SpawnActorDeferred<ALastPenny>(ALastPenny::StaticClass(),FTransform::Identity));
    else if(At==2)Into(GetWorld()->SpawnActorDeferred<AMarketMorning>(AMarketMorning::StaticClass(),FTransform::Identity));
    else Into(GetWorld()->SpawnActorDeferred<ANightCatch>(ANightCatch::StaticClass(),FTransform::Identity));
}
