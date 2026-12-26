#include "LakeSound.h"
#include "LakeMission.h"
#include "LakeRegion.h"
#include "LakeStory.h"
#include "LakeTitle.h"
#include "AudioDevice.h"
#include "AudioMixerBlueprintLibrary.h"
#include "Components/AudioComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/InstancedSkinnedMeshComponent.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "LandscapeProxy.h"
#include "LandscapeHeightfieldCollisionComponent.h"
#include "Misc/ConfigCacheIni.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundWave.h"
#include "UObject/Package.h"

namespace
{
    // Map metres: the middle of each town and how far it reaches.
    struct FPlace{double X,Y,Wide;};
    const FPlace Towns[]={{1100,560,170},{475,1300,190},{740,1910,260},{2170,1995,170},{1050,130,110},{1745,565,120}};
    const FVector Falls0[]={{81500,70700,900},{83000,71300,900},{80400,71600,900},{131940,42000,0},{129900,38200,0},{130350,40500,0}};
    const FPlace Folds[]={{638,318,60},{676,345,60},{616,352,60},{201,600,130}};
    // How loud the whole is at full. Measured: this brings the town to about -26 dB, and leaves the loudest blow some room.
    constexpr float Full=1.9f;
    // Share the close-water recordings and mix with Kinneret. Its static
    // emitter coordinates belong to a different landscape.
    struct FCoveMix {float Trim,Radius,Edge,Air,FarHz,Cut;};
#define COVE_SOUND(Cue, Trim, Radius, Db, Air, LP, HP) [[maybe_unused]] constexpr FCoveMix Cue{float(Trim),Radius,Db,Air,LP,HP};
#include "../Witness/ShoreMix.inl"
#undef COVE_SOUND
    bool Told(){static const bool b=FParse::Param(FCommandLine::Get(),TEXT("LakeHear"));return b;}
}
void LakeHear(const UObject* Of,const TCHAR* Name,const FVector& At,float Loud)
{
    if(const UWorld* W=Of?Of->GetWorld():nullptr)if(ULakeSound* S=W->GetSubsystem<ULakeSound>())S->Hear(Name,At,Loud);
}
TStatId ULakeSound::GetStatId() const {RETURN_QUICK_DECLARE_CYCLE_STAT(ULakeSound,STATGROUP_Tickables);}
void ULakeSound::Turn(int32 To)
{
    Level=FMath::Clamp(To,0,2);GConfig->SetInt(TEXT("Lake"),TEXT("Sound"),Level,GGameUserSettingsIni);GConfig->Flush(false,GGameUserSettingsIni);
    if(FAudioDevice* D=GetWorld()->GetAudioDeviceRaw())D->SetTransientPrimaryVolume(Level*.5f*Full);
}
USoundBase* ULakeSound::Find(const FString& Name)
{
    if(const TObjectPtr<USoundBase>* S=Kept.Find(Name))return *S;
    if(Lacking.Contains(Name))return nullptr;
    const FString Path=Name==TEXT("Shore_L")?FString(TEXT("/Game/FirstCatch/Finish/Audio/CoveForeshore.CoveForeshore")):
                       Name==TEXT("Hull_L")?FString(TEXT("/Game/FirstCatch/Finish/Audio/CoveHullwash.CoveHullwash")):
                       FString::Printf(TEXT("/Game/Sound/%s.%s"),*Name,*Name);
    USoundBase* S=FPackageName::DoesPackageExist(FPackageName::ObjectPathToPackageName(Path))?LoadObject<USoundBase>(nullptr,*Path):nullptr;
    if(S)Kept.Add(Name,S);else Lacking.Add(Name);return S;
}
USoundAttenuation* ULakeSound::Falls(float Near,float Far,FName Cue)
{
    // All positional one-shots share NAME_None. Each loop has its own mix.
    TObjectPtr<USoundAttenuation>& A=Reaches.FindOrAdd(Cue);if(A)return A;
    const FCoveMix* Mix=Cue==TEXT("Shore")?&Foreshore:Cue==TEXT("Hull")?&Hullwash:nullptr;
    A=NewObject<USoundAttenuation>(this);FSoundAttenuationSettings& T=A->Attenuation;T.bAttenuate=T.bSpatialize=true;T.AttenuationShape=EAttenuationShape::Sphere;T.AttenuationShapeExtents=FVector(Near,0,0);T.FalloffDistance=Far;
    T.DistanceAlgorithm=EAttenuationDistanceModel::NaturalSound;T.FalloffMode=ENaturalSoundFalloffMode::Silent;
    T.dBAttenuationAtMax=Mix?Mix->Edge:-48.f;T.bAttenuateWithLPF=true;T.AbsorptionMethod=EAirAbsorptionMethod::Linear;
    T.bEnableLogFrequencyScaling=true;T.LPFRadiusMin=0;T.LPFRadiusMax=Mix?Mix->Air:Far;
    T.LPFFrequencyAtMin=16500;T.LPFFrequencyAtMax=Mix?Mix->FarHz:2600.f;
    if(Mix)
    {
        T.HPFFrequencyAtMin=T.HPFFrequencyAtMax=Mix->Cut;
        T.NonSpatializedRadiusStart=230.f;T.NonSpatializedRadiusEnd=48.f;
    }
    if(!Cue.IsNone())
    {
        T.bEnableOcclusion=true;T.OcclusionVolumeAttenuation=Mix?.55f:.66f;
        T.OcclusionLowPassFilterFrequency=Mix?1100.f:2050.f;T.OcclusionInterpolationTime=.24f;
    }
    return A;
}
void ULakeSound::Hear(const TCHAR* Name,const FVector& At,float Loud)
{
    UWorld* W=GetWorld();const APlayerController* PC=W->GetFirstPlayerController();const APawn* Me=PC?PC->GetPawn():nullptr;if(!Me||Loud<=0)return;
    // A stone thrown at somebody else a street away is no fight of his.
    const FString N=Name;if((N==TEXT("Swish")||N==TEXT("Blow")||N==TEXT("Clack"))&&(At.IsZero()||FVector::Dist(At,Me->GetActorLocation())<1500))Fights=11;
    if(!At.IsZero()&&FVector::Dist(At,Me->GetActorLocation())>6500)return;
    int32* K=Many.Find(N);if(!K){int32 C=0;while(Find(FString::Printf(TEXT("%s%d"),Name,C+1)))++C;K=&Many.Add(N,C);}
    USoundBase* S=*K?Find(FString::Printf(TEXT("%s%d"),Name,FMath::RandRange(1,*K))):Find(N);if(!S){UE_LOG(LogTemp,Error,TEXT("HEAR there is no sound called %s"),Name);return;}
    if(Told())UE_LOG(LogTemp,Display,TEXT("HEAR %s %.2f, %.0f m off"),*S->GetName(),Loud,At.IsZero()?0:FVector::Dist(At,Me->GetActorLocation())/100);
    const float High=FMath::FRandRange(.94f,1.07f);
    if(At.IsZero())UGameplayStatics::PlaySound2D(W,S,Loud,High);else UGameplayStatics::PlaySoundAtLocation(W,S,At,FRotator::ZeroRotator,Loud,High,0,Falls(180,6000));
}
void ULakeSound::Layer(const TCHAR* Name,float Loud,float Dt,float Ease,const FVector& At)
{
    float& Now=Is.FindOrAdd(Name);const float Was=Now;Now=FMath::FInterpConstantTo(Now,Loud,Dt,Ease);TObjectPtr<UAudioComponent>& C=Loops.FindOrAdd(Name);
    if(Now<=.004f){if(C&&C->IsPlaying())C->Stop();if(Was>.004f&&Told())UE_LOG(LogTemp,Display,TEXT("HEAR %s stops"),Name);return;}
    if(!C)
    {
        USoundBase* S=Find(FString(Name)+TEXT("_L"));if(!S)return;
        if(At.IsZero())C=UGameplayStatics::CreateSound2D(GetWorld(),S,Now,1,0,nullptr,false,false);
        else
        {
            const FName Cue(Name);
            USoundAttenuation* Reach=Cue==TEXT("Shore")?Falls(Foreshore.Radius,2360,Cue):
                                    Cue==TEXT("Hull")?Falls(Hullwash.Radius,1640,Cue):
                                    Cue==TEXT("Fire")?Falls(110,1500,Cue):Falls(250,5600,Cue);
            C=UGameplayStatics::SpawnSoundAtLocation(GetWorld(),S,At,FRotator::ZeroRotator,Now,1,0,Reach,nullptr,false);
        }
        if(!C)return;
        C->bAutoDestroy=false;
    }
    // A vanishing emitter stays at its last position through the fade.
    // Never drag it through the listener on a scene change.
    if(Loud>0&&!At.IsZero())
    {
        const FVector Old=C->GetComponentLocation();
        const bool Jump=Was<=.01f||FVector::DistSquared(Old,At)>FMath::Square(600.);
        C->SetWorldLocation(Jump?At:FMath::VInterpTo(Old,At,Dt,5.f));
    }
    C->SetVolumeMultiplier(Now);if(!C->IsPlaying())C->Play(FMath::FRandRange(0.f,8.f));if(Was<=.004f&&Told())UE_LOG(LogTemp,Display,TEXT("HEAR %s begins"),Name);
}
void ULakeSound::Around(const ALakeMission& M,const ALakeWalker& Me)
{
    const FVector At=Me.GetActorLocation();const FLakeMood& Sky=M.Mood();bNight=Sky.SunPitch>2||Sky.Stars>.3f;
    FHitResult Hit;FCollisionQueryParams Skip;Skip.AddIgnoredActor(&Me);Roof=GetWorld()->LineTraceSingleByChannel(Hit,At+FVector(0,0,90),At+FVector(0,0,900),ECC_Visibility,Skip)?.42f:1;
    // Seek the nearest *edge*, even when the player is offshore. Averaging
    // wet samples put the surf at the player's feet on a narrow spit or boat.
    TArray<const ALandscapeProxy*,TInlineAllocator<4>> Lands;
    for(TActorIterator<ALandscapeProxy> It(GetWorld());It;++It)Lands.Add(*It);
    auto Height=[&](const FVector& P)->TOptional<float>
    {
        for(const ALandscapeProxy* Land:Lands)if(const TOptional<float> Z=Land->GetHeightAtLocation(P))return Z;
        return {};
    };
    Shore=FVector::ZeroVector;
    const TOptional<float> Floor=Height(At);bOverWater=Floor&&*Floor<-8;
    if(Floor)
    {
        double Previous=0,Best=1.e9;
        for(const double Radius:{300.,750.,1450.,2150.,2750.})
        {
            for(int32 K=0;K<12;++K)
            {
                const FVector Dir=FRotator(0,30*K,0).Vector();
                const TOptional<float> End=Height(At+Dir*Radius);
                if(!End||(*End<-8)==bOverWater)continue;
                double Low=Previous,High=Radius;
                for(int32 Step=0;Step<4;++Step)
                {
                    const double Mid=(Low+High)*.5;
                    const TOptional<float> Z=Height(At+Dir*Mid);
                    if(!Z)break;
                    if((*Z<-8)==bOverWater)Low=Mid;else High=Mid;
                }
                if(High<Best){Best=High;Shore=At+Dir*High;Shore.Z=15;}
            }
            if(!Shore.IsZero())break;
            Previous=Radius;
        }
    }
    Brook=FVector::ZeroVector;for(const FVector& P:Falls0)if(FVector::Dist2D(P,At)<6000&&(Brook.IsZero()||FVector::Dist2D(P,At)<FVector::Dist2D(Brook,At)))Brook=FVector(P.X,P.Y,At.Z);
    TArray<FVector> Burning;M.Burning(Burning);Fire=FVector::ZeroVector;for(const FVector& P:Burning)if(FVector::Dist(P,At)<1500&&(Fire.IsZero()||FVector::Dist(P,At)<FVector::Dist(Fire,At)))Fire=P;
    Folk=0;for(TObjectIterator<UInstancedSkinnedMeshComponent> It;It;++It)if(It->GetWorld()==GetWorld()&&It->IsVisible())
    {
        const TArray<FTransform> Who=LakePlaces(**It);for(const FTransform& T:Who)Folk+=FVector::Dist(T.GetLocation(),At)<1700;
    }
    bTown=false;for(const FPlace& P:Towns)bTown|=FVector::Dist2D(FVector(P.X*100,P.Y*100,0),At)<P.Wide*100;
}
void ULakeSound::Feet(const ALakeWalker& Me,float Dt)
{
    const FVector At=Me.GetActorLocation();const float Far=FVector::Dist2D(At,Last);Last=At;const UCharacterMovementComponent* Way=Me.GetCharacterMovement();
    if(Me.bSeated||Far>400||!Way||!Way->IsMovingOnGround())return;
    const float Pace=Far/FMath::Max(Dt,.001f);if(Pace<25){Trod=FMath::Min(Trod,40.f);return;}
    Trod+=Far;if(Trod<(Pace<220?72:Pace<560?112:145))return;Trod=0;
    const bool bWet=At.Z-Me.GetCapsuleComponent()->GetScaledCapsuleHalfHeight()<-4,bEarth=Cast<ULandscapeHeightfieldCollisionComponent>(Way->CurrentFloor.HitResult.GetComponent())!=nullptr;
    Hear(bWet?TEXT("StepWater"):bEarth?TEXT("StepDirt"):TEXT("StepStone"),FVector::ZeroVector,(Pace<220?.34f:Pace<560?.62f:.95f)*(Me.bIsCrouched?.45f:1));
}
void ULakeSound::Beasts(const ALakeMission& M,const FVector& Me,float Dt)
{
    const FLakeMood& Sky=M.Mood();if(Sky.Rain>.35f&&(Rolls-=Dt)<0){Rolls=FMath::FRandRange(13.f,32.f);Hear(TEXT("Thunder"),FVector::ZeroVector,FMath::FRandRange(.35f,1.f)*Roof);}
    if((Crows-=Dt)>0)return;Crows=FMath::FRandRange(14.f,46.f);
    const FVector From=Me+FRotator(0,FMath::FRandRange(0.f,360.f),0).Vector()*FMath::FRandRange(2400.f,5200.f);
    if(Sky.Rain>.35f)return;
    if(bTown){const float R=FMath::FRand();if(!bNight&&Sky.SunPitch>-17&&R<.6f)Hear(TEXT("Rooster"),From,.8f);else if(bNight){if(R<.5f)Hear(TEXT("Dog"),From,.7f);}else if(R<.22f)Hear(TEXT("Donkey"),From,.7f);else if(R<.5f)Hear(TEXT("Goat"),From,.6f);else if(R<.66f)Hear(TEXT("Dog"),From,.5f);return;}
    for(const FPlace& P:Folds)if(FVector::Dist2D(FVector(P.X*100,P.Y*100,0),Me)<P.Wide*180){Hear(FMath::RandBool()?TEXT("Goat"):TEXT("Sheep"),FMath::Lerp(From,FVector(P.X*100,P.Y*100,Me.Z),.5f),.8f);Crows*=.4f;return;}
}
void ULakeSound::Music(const ALakeMission& M,float Dt)
{
    // The gauges say what he is in the middle of.
    static const TSet<FString> Hushed={TEXT("Seen"),TEXT("Noticed"),TEXT("Noise"),TEXT("Heard")},Hard={TEXT("Strength"),TEXT("They gain"),TEXT("The flock"),TEXT("The door")};
    if(M.Gauge>.03f&&Hushed.Contains(M.GaugeName))Sneaks=12;if(M.Gauge>.02f&&Hard.Contains(M.GaugeName))Fights=FMath::Max(Fights,3.f);
    if(M.Gauge<Gauge-.12f&&M.GaugeName==TEXT("Strength")&&M.Gauge>0)Hear(TEXT("Blow"),FVector::ZeroVector,1);Gauge=M.Gauge;
    Fights-=Dt;Sneaks-=Dt;const bool bTitle=M.IsA<ALakeTitle>(),bTalk=!M.Story->Words.IsEmpty();const float Under=bTalk?.6f:1;
    Layer(TEXT("Title"),bTitle?1-M.Dark:0,Dt,.45f);Layer(TEXT("Fight"),!bTitle&&Fights>0?.85f*Under:0,Dt,.7f);Layer(TEXT("Sneak"),!bTitle&&Fights<=0&&Sneaks>0?.8f*Under:0,Dt,.28f);
    if(Tune&&Tune->IsPlaying()){if(Fights>0||Sneaks>0)Tune->FadeOut(2,0);return;}
    if(bTitle||bTalk||Fights>0||Sneaks>0||M.Mood().Rain>.3f||(Next-=Dt)>0)return;
    Next=FMath::FRandRange(170.f,330.f);if(USoundBase* S=Find(bNight||M.Mood().SunPitch>-14?TEXT("Evening"):TEXT("Calm"))){Tune=UGameplayStatics::SpawnSound2D(GetWorld(),S,.8f,1,0,nullptr,false,false);if(Told())UE_LOG(LogTemp,Display,TEXT("HEAR %s"),*S->GetName());}
}
void ULakeSound::Tick(float Dt)
{
    const APlayerController* PC=GetWorld()->GetFirstPlayerController();const ALakeWalker* Me=PC?Cast<ALakeWalker>(PC->GetPawn()):nullptr;if(!Me)return;
    if(!bSet){bSet=true;GConfig->GetInt(TEXT("Lake"),TEXT("Sound"),Level,GGameUserSettingsIni);Level=FMath::Clamp(Level,0,2);if(FAudioDevice* D=GetWorld()->GetAudioDeviceRaw())D->SetTransientPrimaryVolume(FParse::Param(FCommandLine::Get(),TEXT("LakeHush"))?0:Level*.5f*Full);}
    if(Taped==0&&FParse::Value(FCommandLine::Get(),TEXT("LakeTape="),Tape))UAudioMixerBlueprintLibrary::StartRecordingOutput(this,0);
    float TapeEnd=90;FParse::Value(FCommandLine::Get(),TEXT("LakeTapeEnd="),TapeEnd);
    if(!Tape.IsEmpty()&&(Taped+=Dt)>TapeEnd){UAudioMixerBlueprintLibrary::StopRecordingOutputToAnyPath(this,EAudioRecordingExportType::WavFile,FPaths::GetBaseFilename(Tape),FPaths::GetPath(Tape));Tape.Reset();UE_LOG(LogTemp,Display,TEXT("HEAR the tape is full"));}
    const ALakeMission* M=nullptr;for(TActorIterator<ALakeMission> It(GetWorld());It;++It)if(!It->IsActorBeingDestroyed())M=*It;if(!M||!M->Story)return;
    if((Look-=Dt)<=0){Look=.6f;Around(*M,*Me);if(Told())if(const FAudioDevice* D=GetWorld()->GetAudioDeviceRaw();D&&FMath::FRand()<.05f)UE_LOG(LogTemp,Display,TEXT("HEAR %d at once, %d people near, roof %.1f"),D->GetNumActiveSources(),Folk,Roof);}
    const FLakeMood& Sky=M->Mood();const FVector At=Me->GetActorLocation();const float Wet=FMath::Clamp(Sky.Rain,0.f,1.f),Blows=FMath::Clamp((Sky.Swell-.2f)/.5f,0.f,1.f),Seen=FMath::Clamp(1.25f-M->Dark,.25f,1.f);
    Layer(TEXT("Wind"),(.45f+FMath::Clamp(float(At.Z-6000)/8000,0.f,.55f))*Roof*(1-Blows)*Seen,Dt);Layer(TEXT("Gale"),Blows*(Roof<1?.5f:1)*Seen,Dt,.35f);Layer(TEXT("Rain"),Wet*(Roof<1?.55f:1)*Seen,Dt,.4f);
    Layer(TEXT("Crickets"),bNight&&Wet<.1f?.75f*Roof*Seen:0,Dt,.25f);Layer(TEXT("Day"),!bNight&&Wet<.1f?.8f*Roof*Seen:0,Dt,.25f);
    Layer(TEXT("Market"),FMath::Clamp((Folk-4)/9.f,0.f,1.f)*(Roof<1?.6f:1)*Seen,Dt,.3f);
    const bool Afloat=bOverWater&&Me->bSeated&&!Me->bSwims&&!Me->GetActorEnableCollision()&&FMath::Abs(At.Z)<200;
    const float WaterGain=Seen*(1+.65f*Blows)*Roof;
    Layer(TEXT("Shore"),Shore.IsZero()?0:.44f*Foreshore.Trim*WaterGain,Dt,.4f,Shore);
    Layer(TEXT("Hull"),Afloat?.39f*Hullwash.Trim*WaterGain:0,Dt,.5f,FVector(At.X,At.Y,12));
    Layer(TEXT("Brook"),Brook.IsZero()?0:.8f*Seen*Roof,Dt,.4f,Brook);
    Layer(TEXT("Fire"),Fire.IsZero()?0:.8f*Seen,Dt,.8f,Fire);
    if(M->Dark<.9f){Feet(*Me,Dt);Beasts(*M,At,Dt);}Music(*M,Dt);
    // What the screen shows, heard.
    const ULakeStory& S=*M->Story;if(S.ClueLeft>Clue+1)Hear(TEXT("Clue"),FVector::ZeroVector,.9f);Clue=S.ClueLeft;
    if(Options&&!S.Choices.Num())Hear(TEXT("Pick"),FVector::ZeroVector,.8f);Options=S.Choices.Num();
    if(!Coin.IsEmpty()&&!M->Coin.IsEmpty()&&Coin!=M->Coin)Hear(TEXT("Coins"),FVector::ZeroVector,.9f);Coin=M->Coin;
    if(M->Bar>Bar&&M->Bar<1&&M->BarHigh<=0&&M->Prompt.StartsWith(TEXT("Hold E"))){if((Busy-=Dt)<=0){Busy=.86f;Hear(TEXT("Work"),FVector::ZeroVector,.45f);}}else Busy=0;Bar=M->Bar;
}
