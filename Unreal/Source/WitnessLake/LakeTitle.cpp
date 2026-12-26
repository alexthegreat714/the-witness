#include "LakeTitle.h"
#include "LakeRegion.h"
#include "LakeStory.h"
#include "LastPenny.h"
#include "MarketMorning.h"
#include "NightCatch.h"
#include "Townsfolk.h"
#include "Camera/CameraComponent.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Kismet/GameplayStatics.h"

void ALakeTitle::BeginPlay()
{
    Super::BeginPlay();if(!SetUp())return;
    MakeNight();Now=Want=TownSky(5.6f);Dark=1;Me->bSeated=true;Me->SetActorEnableCollision(false);
    Me->SetActorLocation(Spot({-30,-9})+FVector(0,0,150));Look(Spot({-9,-60})+FVector(0,0,-40));Goal.Reset();Card=TEXT("The Witness");CardLeft=1e6;
    Offers();
}
void ALakeTitle::Offers()
{
    Story->Choices.Reset();CardLeft=bCredits?0:1e6;if(bCredits){Story->Choices.Add(TEXT("Back"));return;}
    if(ULakeStory::Kept())Story->Choices.Add(TEXT("Continue"));
    Story->Choices.Add(ULakeStory::Kept()?TEXT("Begin again"):TEXT("Begin"));
    Story->Choices.Add(TEXT("Credits"));
    Story->Choices.Add(TEXT("Rev 03  -  Kinneret"));
    Story->Choices.Add(TEXT("Quit"));
}
void ALakeTitle::Tick(float Dt)
{
    Super::Tick(Dt);if(!Me)return;
    Dt=FMath::Min(Dt,.1f);In+=Dt;Clock+=Dt;Timing();Dark=FMath::FInterpConstantTo(Dark,Goes>=0?1:0,Dt,Goes>=0?1.2f:.5f);Shine(Dt);
    FHands H=Read(Dt);if(bAuto&&In>4&&Goes<0){if(Shots<(bSeen?2:1))Shot(TEXT("title"));if(In>5&&!bCredits&&!bSeen){bSeen=true;H.Pick=Story->Choices.IndexOfByKey(TEXT("Credits"));In=0;}else if(In>5)H.Pick=0;}
    if(Goes<0){if(!Story->Choices.IsValidIndex(H.Pick))return;const FString P=Story->Choices[H.Pick];if(P==TEXT("Credits")||P==TEXT("Back")){bCredits=!bCredits;Offers();return;}Goes=P==TEXT("Continue")?1:P==TEXT("Quit")?2:P.StartsWith(TEXT("Rev 03"))?3:0;Story->Choices.Reset();return;}
    if(Dark<.999f)return;
    if(Goes==3){UGameplayStatics::OpenLevel(this,FName(TEXT("/Game/FirstCatch/Kinneret")));return;}
    if(Goes==2){UKismetSystemLibrary::QuitGame(this,nullptr,EQuitPreference::Quit,false);return;}
    int32 At=1;float Hour=7.5f;
    if(Goes==1&&!Story->Recalls(At,Hour)){Goes=-1;Offers();Me->Notice=TEXT("Could not read this save.");Me->NoticeLeft=5;return;}
    Me->bSeated=false;Me->SetActorEnableCollision(true);
    UE_LOG(LogTemp,Display,TEXT("NIGHT goes on from %d at %.1f, %d behind him"),At,Hour,Story->Past.Num());
    const auto Into=[this](auto* Next){Next->Story=Story;Next->FinishSpawning(FTransform::Identity);Destroy();};
    if(At>=4)
    {
        ATownDay* T=GetWorld()->SpawnActorDeferred<ATownDay>(ATownDay::StaticClass(),FTransform::Identity);
        T->bAfter=true;T->Opens=Hour;
        if(!Story->RestorePlace(Me))Place(FVector2D(12,24),Spot(FVector2D(40,14))+FVector(0,0,150));
        Into(T);
    }
    else if(At==3)Into(GetWorld()->SpawnActorDeferred<ALastPenny>(ALastPenny::StaticClass(),FTransform::Identity));
    else if(At==2)Into(GetWorld()->SpawnActorDeferred<AMarketMorning>(AMarketMorning::StaticClass(),FTransform::Identity));
    else Into(GetWorld()->SpawnActorDeferred<ANightCatch>(ANightCatch::StaticClass(),FTransform::Identity));
}
