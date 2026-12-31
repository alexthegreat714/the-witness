#include "LakeSound.h"
#include "LakeMission.h"
#include "LakeRegion.h"
#include "LakeStory.h"
#include "Townsfolk.h"
#include "LakeTitle.h"
#include "AudioDevice.h"
#include "AudioMixerBlueprintLibrary.h"
#include "Components/AudioComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/InstancedSkinnedMeshComponent.h"
#include "EngineUtils.h"
#include "Engine/AssetManager.h"
#include "Engine/StreamableManager.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "LakeTerrain.h"
#include "LandscapeHeightfieldCollisionComponent.h"
#include "Misc/ConfigCacheIni.h"
#include "Sound/ReverbEffect.h"
#include "Sound/SoundAttenuation.h"
#include "Materials/MaterialInterface.h"
#include "Sound/SoundWave.h"
#include "UObject/Package.h"

extern float LakeCounterRain(const UWorld* World);
extern float LakeStreetWetness(const UWorld* World);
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
    USoundBase* S=Cast<USoundBase>(FSoftObjectPath(Path).ResolveObject());
    if(!S&&FPackageName::DoesPackageExist(FPackageName::ObjectPathToPackageName(Path)))
        S=LoadObject<USoundBase>(nullptr,*Path);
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
        T.bEnableOcclusion=true;T.OcclusionVolumeAttenuation=Mix?.28f:.55f;
        T.OcclusionLowPassFilterFrequency=Mix?650.f:1800.f;T.OcclusionInterpolationTime=.24f;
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
    // A brief rush of displaced air, with the bird's own propagation and
    // attenuation. A distant takeoff must not trigger the combat mix.
    if(N==TEXT("Wings"))
    {
        if(auto* Air=Find(FString::Printf(TEXT("Swish%d"),FMath::RandRange(1,3))))S=Air;
        if(!At.IsZero())Loud*=1.f-FMath::SmoothStep(510.f,2140.f,float(FVector::Dist(At,Me->GetActorLocation())));
        if(Loud<.008f)return;
    }
    if(Told())UE_LOG(LogTemp,Display,TEXT("HEAR %s %.2f, %.0f m off"),*S->GetName(),Loud,At.IsZero()?0:FVector::Dist(At,Me->GetActorLocation())/100);
    const float High=FMath::FRandRange(.94f,1.07f);
    // A hoof or a call heard through masonry loses the sharp attack first.
    // Separate the short, low impacts from a bray that carries across the street.
    if(At.IsZero())UGameplayStatics::PlaySound2D(W,S,Loud,High);
    else
    {
        const bool Foot=N==TEXT("Hoof");
        const bool Animal=N==TEXT("Donkey")||N==TEXT("Wings");
        const bool Sandal=N.StartsWith(TEXT("Step"));
        auto* Range=Sandal?Falls(120,1020,TEXT("Sandal")):Foot?Falls(265,2590,TEXT("Hoof")):Animal?Falls(230,N==TEXT("Wings")?2850:5400,FName(*N)):Falls(180,6000);
        // Hooves originate on the ground. Lift just the emitter so a terrain
        // micro-slope doesn't muffle every beat. Preserve the bray at a distance.
        const FVector Source=(Foot||Sandal)?At+FVector(0,0,26):At;
        UGameplayStatics::PlaySoundAtLocation(W,S,Source,FRotator::ZeroRotator,Loud*(Foot?1.85f:1.f),High,0,Range);
    }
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
    C->SetVolumeMultiplier(Now);
    const bool bOutdoor=FCString::Strcmp(Name,TEXT("Wind"))==0||FCString::Strcmp(Name,TEXT("Gale"))==0||FCString::Strcmp(Name,TEXT("Rain"))==0||FCString::Strcmp(Name,TEXT("Crickets"))==0||FCString::Strcmp(Name,TEXT("Day"))==0||FCString::Strcmp(Name,TEXT("Market"))==0||FCString::Strcmp(Name,TEXT("Shore"))==0||FCString::Strcmp(Name,TEXT("Brook"))==0;
    if(bOutdoor){const bool bWater=FCString::Strcmp(Name,TEXT("Shore"))==0;const float Cut=bIndoors?(bWater?850.f:1400.f):(bWater&&WaterCover<.85f?FMath::Lerp(900.f,18000.f,WaterCover):20000.f);float* Prev=LastCut.Find(Name);if(!Prev||FMath::Abs(Cut-*Prev)>50.f){LastCut.Add(Name,Cut);C->SetLowPassFilterEnabled(Cut<19000.f);C->SetLowPassFilterFrequency(Cut);}}
    if(!C->IsPlaying())
    {
        // Start the score on its downbeat. Seeking the streamed title into
        // chunk 1 on cold entry can fail before the seek table is resident.
        const float Start=FCString::Strcmp(Name,TEXT("Title"))==0?0.f:FMath::FRandRange(0.f,8.f);
        C->Play(Start);
        if(Told())UE_LOG(LogTemp,Display,TEXT("HEAR layer %s start %.3f"),Name,Start);
    }
    if(Was<=.004f&&Told())UE_LOG(LogTemp,Display,TEXT("HEAR %s begins"),Name);
}
void ULakeSound::Around(const ALakeMission& M,const ALakeWalker& Me)
{
    const FVector At=Me.GetActorLocation();const FLakeMood& Sky=M.Mood();bNight=Sky.SunPitch>2||Sky.Stars>.3f;
    FHitResult Hit;FCollisionQueryParams Skip;Skip.AddIgnoredActor(&Me);
    const bool bOverhead=GetWorld()->LineTraceSingleByChannel(Hit,At+FVector(0,0,90),At+FVector(0,0,900),ECC_Visibility,Skip);
    int32 Walls=0;
    if(bOverhead)for(int32 W=0;W<4;++W){const FVector Dir=FRotator(0,90*W,0).Vector();if(GetWorld()->LineTraceSingleByChannel(Hit,At+FVector(0,0,120),At+FVector(0,0,120)+Dir*650.,ECC_Visibility,Skip))++Walls;}
    bIndoors=bOverhead&&Walls>=2;
    Roof=bIndoors?.36f:bOverhead?.58f:1.f;
    // Seek the nearest *edge*, even when the player is offshore. Averaging
    // wet samples put the surf at the player's feet on a narrow spit or boat.
    TArray<const ALandscapeProxy*,TInlineAllocator<4>> Lands;
    for(TActorIterator<ALandscapeProxy> It(GetWorld());It;++It)if(IsLakePlaySurface(**It))Lands.Add(*It);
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
    if(!Shore.IsZero()){const float SDist=float(FVector::Dist2D(At,Shore));if(SDist<=500.f){WaterCoverGoal=1.f;}else{FCollisionQueryParams WSkip=Skip;for(const ALandscapeProxy* Land:Lands)WSkip.AddIgnoredActor(Land);int32 Open=0;const FVector Ear=At+FVector(0,0,145);const FVector To(Shore.X-Ear.X,Shore.Y-Ear.Y,0.f);for(const float Deg:{-16.f,0.f,16.f}){const FVector End=Ear+FRotator(0,Deg,0).RotateVector(To);if(!GetWorld()->LineTraceSingleByChannel(Hit,Ear,End,ECC_Visibility,WSkip))++Open;}WaterCoverGoal=Open==3?1.f:Open==2?.68f:Open==1?.42f:.24f;}}else WaterCoverGoal=.24f; if(Told())UE_LOG(LogTemp,Display,TEXT("HEAR shore dist=%.1fm cover=%.2f indoors=%d"),Shore.IsZero()?-1.f:float(FVector::Dist2D(At,Shore))/100.f,WaterCoverGoal,bIndoors?1:0);
    Brook=FVector::ZeroVector;for(const FVector& P:Falls0)if(FVector::Dist2D(P,At)<6000&&(Brook.IsZero()||FVector::Dist2D(P,At)<FVector::Dist2D(Brook,At)))Brook=FVector(P.X,P.Y,At.Z);
    TArray<FVector> Burning;M.Burning(Burning);Fire=FVector::ZeroVector;for(const FVector& P:Burning)if(FVector::Dist(P,At)<1500&&(Fire.IsZero()||FVector::Dist(P,At)<FVector::Dist(Fire,At)))Fire=P;
    // Count actual neighbours, not every skinned mesh (including animals and hidden
    // proxy bodies) in the global object pool. Keep individual voices local to their source.
    Folk=0;
    for(TActorIterator<ATownsfolk> It(GetWorld());It;++It)
    {
        for(const FDweller& D:It->People)
            if(!D.bHidden&&D.Doing!=2&&FVector::DistSquared(D.Now.GetLocation(),At)<1700.*1700.)++Folk;
    }
    bTown=false;for(const FPlace& P:Towns)bTown|=FVector::Dist2D(FVector(P.X*100,P.Y*100,0),At)<P.Wide*100;
}
void ULakeSound::Feet(const ALakeWalker& Me,float Dt)
{
    const FVector At=Me.GetActorLocation();const float Far=FVector::Dist2D(At,Last);Last=At;const UCharacterMovementComponent* Way=Me.GetCharacterMovement();
    if(Me.bRiding||Me.bSeated||Far>400||!Way||!Way->IsMovingOnGround()){Trod=0;return;}
    const float Pace=Far/FMath::Max(Dt,.001f);if(Pace<25){Trod=FMath::Min(Trod,.55f);return;}
    // Carry the unused stride into the next frame, even on a slow host.
    const float Step=Me.StepLength(Pace);
    Trod+=Far/Step;if(Trod<1.f)return;Trod=FMath::Fmod(Trod,1.f);
    const bool bWet=At.Z-Me.GetCapsuleComponent()->GetScaledCapsuleHalfHeight()<-4;
    const UPrimitiveComponent* FloorComp=Way->CurrentFloor.HitResult.GetComponent();
    bool bEarth=Cast<ULandscapeHeightfieldCollisionComponent>(FloorComp)!=nullptr,bWood=false;
    if(!bEarth&&FloorComp){if(const UMaterialInterface* Mat=FloorComp->GetMaterial(0)){const FString MN=Mat->GetName();bEarth=MN.Contains(TEXT("Earth"))||MN.Contains(TEXT("Mud"))||MN.Contains(TEXT("Floor"))||MN.Contains(TEXT("Yard"))||MN.Contains(TEXT("Sand"));bWood=MN.Contains(TEXT("Wood"))||MN.Contains(TEXT("Plank"))||MN.Contains(TEXT("Timber"))||MN.Contains(TEXT("Boat"));}}
    const float StepGain=(.19f+.11f*FMath::SmoothStep(45.f,195.f,Pace)+.18f*FMath::SmoothStep(210.f,530.f,Pace))*(Me.bIsCrouched?.45f:1)*(bWood?.88f:1.f)*(bIndoors?.92f:1.f);
    const float Mud=bEarth&&!bWet&&Roof>=1.f?FMath::SmoothStep(.23f,.85f,LakeStreetWetness(GetWorld())):0.f;
    Hear(bWet?TEXT("StepWater"):bEarth?TEXT("StepDirt"):TEXT("StepStone"),FVector::ZeroVector,StepGain*(1.f-.32f*Mud));
    if(Mud>.08f)Hear(TEXT("StepWater"),Way->CurrentFloor.HitResult.ImpactPoint,StepGain*.39f*Mud);
}
void ULakeSound::Beasts(const ALakeMission& M,const FVector& Me,float Dt)
{
    const FLakeMood& Sky=M.Mood();if(Sky.Rain>.35f&&(Rolls-=Dt)<0){Rolls=FMath::FRandRange(13.f,32.f);Hear(TEXT("Thunder"),FVector::ZeroVector,FMath::FRandRange(.35f,1.f)*Roof);}
    if((Crows-=Dt)>0)return;Crows=FMath::FRandRange(14.f,46.f);
    const FVector From=Me+FRotator(0,FMath::FRandRange(0.f,360.f),0).Vector()*FMath::FRandRange(2400.f,5200.f);
    if(Sky.Rain>.35f||LakeCounterRain(GetWorld())>.35f)return;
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
    if(bTitle||bTalk||Fights>0||Sneaks>0||M.Mood().Rain>.3f||LakeCounterRain(GetWorld())>.3f||(Next-=Dt)>0)return;
    Next=FMath::FRandRange(170.f,330.f);if(USoundBase* S=Find(bNight||M.Mood().SunPitch>-14?TEXT("Evening"):TEXT("Calm"))){Tune=UGameplayStatics::SpawnSound2D(GetWorld(),S,.8f,1,0,nullptr,false,false);if(Told())UE_LOG(LogTemp,Display,TEXT("HEAR %s"),*S->GetName());}
}
void ULakeSound::Tick(float Dt)
{
    const APlayerController* PC=GetWorld()->GetFirstPlayerController();const ALakeWalker* Me=PC?Cast<ALakeWalker>(PC->GetPawn()):nullptr;if(!Me)return;
    if(!bSet)
    {
        bSet=true;
        GConfig->GetInt(TEXT("Lake"),TEXT("Sound"),Level,GGameUserSettingsIni);
        Level=FMath::Clamp(Level,0,2);
        if(FAudioDevice* Device=GetWorld()->GetAudioDeviceRaw())
        {
            Device->SetTransientPrimaryVolume(FParse::Param(FCommandLine::Get(),TEXT("LakeHush"))?0:Level*.5f*Full);
            // Load the short transients together while the street settles. Discovering
            // every variation with LoadObject during the first step blocked streaming.
            TArray<FSoftObjectPath> Sounds;
            auto Add=[&](FString Key,int32 Count)
            {
                for(int32 I=0;I<FMath::Max(1,Count);++I)
                {
                    const FString Id=Count?Key+FString::FromInt(I+1):Key;
                    Sounds.Emplace(FString::Printf(TEXT("/Game/Sound/%s.%s"),*Id,*Id));
                }
            };
            Add(TEXT("StepDirt"),5);Add(TEXT("StepStone"),5);Add(TEXT("StepWater"),4);
            Add(TEXT("Wings"),2);Add(TEXT("Swish"),3);Add(TEXT("Hoof"),3);Add(TEXT("Donkey"),0);
            Add(TEXT("Cheep"),3);Add(TEXT("Cluck"),4);Add(TEXT("Goat"),3);
            Add(TEXT("Rooster"),0);Add(TEXT("Dog"),2);Add(TEXT("Sheep"),2);
            UAssetManager::GetStreamableManager().RequestAsyncLoad(Sounds,
                FStreamableDelegateWithHandle::CreateWeakLambda(this,[this,Sounds](TSharedPtr<FStreamableHandle>){
                    int32 Ready=0;
                    for(const FSoftObjectPath& Path:Sounds)
                        if(auto* Cue=Cast<USoundBase>(Path.ResolveObject()))
                        {
                            Kept.Add(Cue->GetName(),Cue);
                            ++Ready;
                        }
                    if(Told())UE_LOG(LogTemp,Display,TEXT("HEAR resident street cues %d/%d"),Ready,Sounds.Num());
                }));
        }
    }
    if(Taped==0&&FParse::Value(FCommandLine::Get(),TEXT("LakeTape="),Tape))UAudioMixerBlueprintLibrary::StartRecordingOutput(this,0);
    float TapeEnd=90;FParse::Value(FCommandLine::Get(),TEXT("LakeTapeEnd="),TapeEnd);
    if(!Tape.IsEmpty()&&(Taped+=Dt)>TapeEnd){UAudioMixerBlueprintLibrary::StopRecordingOutputToAnyPath(this,EAudioRecordingExportType::WavFile,FPaths::GetBaseFilename(Tape),FPaths::GetPath(Tape));Tape.Reset();UE_LOG(LogTemp,Display,TEXT("HEAR the tape is full"));}
    const ALakeMission* M=nullptr;for(TActorIterator<ALakeMission> It(GetWorld());It;++It)if(!It->IsActorBeingDestroyed())M=*It;if(!M||!M->Story)return;
    if((Look-=Dt)<=0){Look=.6f;Around(*M,*Me);if(Told())if(const FAudioDevice* D=GetWorld()->GetAudioDeviceRaw();D&&FMath::FRand()<.05f)UE_LOG(LogTemp,Display,TEXT("HEAR %d at once, %d people near, roof %.1f"),D->GetNumActiveSources(),Folk,Roof);}
    const FLakeMood& Sky=M->Mood();const FVector At=Me->GetActorLocation();
    // The town shower runs independently of Night Catch. Use the same
    // weather signal as the visible drops, without doubling a scripted storm.
    const float Wet=FMath::Clamp(FMath::Max(float(Sky.Rain),LakeCounterRain(GetWorld())),0.f,1.f);
    const float Blows=FMath::Clamp((Sky.Swell-.2f)/.5f,0.f,1.f),Seen=FMath::Clamp(1.25f-M->Dark,.25f,1.f);
    Layer(TEXT("Wind"),(.45f+FMath::Clamp(float(At.Z-6000)/8000,0.f,.55f))*Roof*(1-Blows)*Seen,Dt);Layer(TEXT("Gale"),Blows*(Roof<1?.5f:1)*Seen,Dt,.35f);
    // Keep the lake storm at its authored gain. In town the diffuse wash
    // sits behind individual footsteps, birds and nearby conversation.
    // Lower the diffuse rain and surf beneath close market speech.
    // Layer eases back once the line ends, without affecting a distant storm.
    const bool Speaking=(Me->NoticeLeft>0&&Me->Notice.StartsWith(TEXT("Nahum:")))||
        (M->Story->Speaker==TEXT("trader")&&!M->Story->Words.IsEmpty());
    const float BedLevel=Speaking?.49f:1.f;
    const float RainGain=FMath::Max(float(Sky.Rain),Wet*.36f*BedLevel);
    Layer(TEXT("Rain"),RainGain*(bIndoors?.31f:Roof<1?.72f:1.f)*Seen,Dt,Speaking?1.5f:.4f);
    Layer(TEXT("Crickets"),bNight&&Wet<.1f?.75f*Roof*Seen:0,Dt,.25f);
    // Quiet after a flush. Let the approaching hoofbeats take the foreground.
    const double After=GetWorld()->GetTimeSeconds()-Me->LastCall;
    const float Song=FMath::SmoothStep(2.f,8.f,float(After));
    Layer(TEXT("Day"),!bNight&&Wet<.1f?(.12f+.30f*Song)*Roof*Seen:0,Dt,After<1?.85f:.25f);
    const float Crowd=FMath::Clamp((Folk-4)/9.f,0.f,1.f)*(1.f-.54f*Wet);
    Layer(TEXT("Market"),Crowd*(Roof<1?.6f:1)*Seen*(M->Story->Words.IsEmpty()?1.f:.58f),Dt,.3f);
    const bool Afloat=bOverWater&&Me->bSeated&&!Me->bSwims&&!Me->GetActorEnableCollision()&&FMath::Abs(At.Z)<200;
    const float WaterGain=Seen*(1+.65f*Blows)*Roof;
    WaterCover=FMath::FInterpTo(WaterCover,WaterCoverGoal,Dt,2.5f);
    if(bIndoors!=bReverbOn){bReverbOn=bIndoors;if(FAudioDevice* Dev=GetWorld()->GetAudioDeviceRaw()){if(!RoomReverb){RoomReverb=NewObject<UReverbEffect>(this);RoomReverb->Density=.82f;RoomReverb->Diffusion=.78f;RoomReverb->Gain=.40f;RoomReverb->GainHF=.52f;RoomReverb->DecayTime=1.15f;RoomReverb->DecayHFRatio=.62f;RoomReverb->ReflectionsGain=.16f;RoomReverb->LateGain=1.15f;}if(bIndoors)UGameplayStatics::ActivateReverbEffect(GetWorld(),RoomReverb,TEXT("LakeRoom"),10.f,.55f,.35f);else UGameplayStatics::DeactivateReverbEffect(GetWorld(),TEXT("LakeRoom"));if(Told())UE_LOG(LogTemp,Display,TEXT("HEAR reverb %s (roof=%.2f)"),bIndoors?TEXT("INDOORS"):TEXT("OUTDOORS"),Roof);}}
    const float ShoreDist=Shore.IsZero()?9999.f:float(FVector::Dist2D(At,Shore));
    const float ShoreFall=FMath::GetMappedRangeValueClamped(FVector2D(350.f,2650.f),FVector2D(1.f,.14f),ShoreDist);
    Layer(TEXT("Shore"),Shore.IsZero()?0:.44f*Foreshore.Trim*WaterGain*ShoreFall*WaterCover*BedLevel,Dt,Speaking?1.5f:.4f,Shore);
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
