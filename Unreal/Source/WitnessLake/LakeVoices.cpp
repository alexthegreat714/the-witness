#include "LakeVoices.h"
#include "LakeStory.h"
#include "Townsfolk.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/AudioComponent.h"
#include "Engine/World.h"
#include "Sound/SoundWaveProcedural.h"
#include "Sound/SoundAttenuation.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "TimerManager.h"

// A take belongs to exactly one counter, and a game-time cleanup owns the
// stream even on audio devices that keep playing silence after a FIFO drains.
namespace LakeVoices
{
    namespace
    {
        struct FTake
        {
            TWeakObjectPtr<USkeletalMeshComponent> Body;
            TWeakObjectPtr<UAudioComponent> Component;
            TArray<float> Mouth;
            double Start=0;
        };
        TMap<TWeakObjectPtr<UWorld>,FTake> Takes;
        constexpr int32 Hz=24000,Step=Hz/60;
        constexpr const TCHAR* Lines[]={
            TEXT("Nahum: Steady. That's it."),TEXT("Nahum: Quick hands!"),TEXT("Nahum: A little sand. I'll wash it off."),
            TEXT("I've seen herons miss a catch like that."),TEXT("You saved me a morning of picking grit out of my fish."),
            TEXT("No more baskets near the edge. That one cost me half my salt."),
            TEXT("Dried fish for the road! Salted fish to take home."),
            TEXT("Buying fish today, or have you brought me a basket?"),
            TEXT("You know fish. I'll save my best lies for the next man."),
            TEXT("From the lake. I bought the catch right off the boat."),
            TEXT("Magdala. The salters packed it tight. Look here."),
            TEXT("From a crew down on the shore. You'd know the boat.")};
    }
    float JawAt(USkeletalMeshComponent* Body)
    {
        if(!Body||Takes.IsEmpty())return -1.f;
        const auto* Take=Takes.Find(Body->GetWorld());
        if(!Take||Take->Body.Get()!=Body||!Take->Component.IsValid())return -1.f;
        const int32 I=FMath::Max(0,FMath::FloorToInt((Body->GetWorld()->GetTimeSeconds()-Take->Start)*60.));
        return Take->Mouth.IsValidIndex(I)?Take->Mouth[I]:-1.f;
    }
    void Say(ATownDay* Scene,const FDweller& Seller,const FString& Caption)
    {
        if(!Scene||Seller.Name!=TEXT("Nahum")||Seller.House!=TEXT("W3")||!FApp::CanEverRender())return;
        UWorld* W=Scene->GetWorld();
        if(!W||!W->AllowAudioPlayback())return;
        const FString Plain=Caption.TrimQuotes();
        int32 Id=0;
        while(Id<UE_ARRAY_COUNT(Lines)&&Plain!=Lines[Id])++Id;
        if(Id>=UE_ARRAY_COUNT(Lines))return;
        const FString Path=FPaths::ProjectContentDir()/TEXT("Town/Voices")/FString::Printf(TEXT("Nahum%d.pcm"),Id);
        TArray<uint8> Data;
        if(!FFileHelper::LoadFileToArray(Data,*Path,FILEREAD_Silent)||Data.Num()<Hz||Data.Num()>Hz*14||Data.Num()%2)
        {
            UE_LOG(LogTemp,Warning,TEXT("LAKE missing or invalid Nahum take %d, using captions"),Id);return;
        }
        for(auto It=Takes.CreateIterator();It;++It)if(!It.Key().IsValid())It.RemoveCurrent();
        FTake& Take=Takes.FindOrAdd(W);
        if(auto* Last=Take.Component.Get())Last->FadeOut(.055f,0.f);
        Take.Body=Seller.CounterBody;Take.Start=W->GetTimeSeconds();
        Take.Mouth.Reset();
        const int16* PCM=reinterpret_cast<const int16*>(Data.GetData());
        const int32 Samples=Data.Num()/2;
        for(int32 I=0;I<Samples;I+=Step)
        {
            const int32 N=FMath::Min(2*Step,Samples-I);double Power=0;
            for(int32 K=0;K<N;++K){const double V=PCM[I+K]/32768.;Power+=V*V;}
            Take.Mouth.Add(FMath::SmoothStep(.004f,.118f,float(FMath::Sqrt(Power/N))));
        }
        auto* Wave=NewObject<USoundWaveProcedural>(W);
        Wave->SetSampleRate(Hz);Wave->NumChannels=1;Wave->bLooping=false;
        const float Duration=Samples/float(Hz);
        Wave->Duration=Duration;Wave->QueueAudio(Data.GetData(),Data.Num());
        auto* Speech=NewObject<UAudioComponent>(Scene);
        Speech->bAutoActivate=false;Speech->bAutoDestroy=true;Speech->bStopWhenOwnerDestroyed=true;
        Speech->SetSound(Wave);Speech->SetVolumeMultiplier(.78f);
        Speech->bOverrideAttenuation=true;
        auto& A=Speech->AttenuationOverrides;
        A.bAttenuate=true;A.bSpatialize=true;A.AttenuationShape=EAttenuationShape::Sphere;
        A.AttenuationShapeExtents=FVector(415,0,0);A.FalloffDistance=1450;
        A.bEnableOcclusion=true;A.OcclusionVolumeAttenuation=.54f;A.OcclusionLowPassFilterFrequency=2400;
        A.OcclusionInterpolationTime=.16f;
        A.OcclusionTraceChannel=ECC_Visibility;
        if(auto* B=Take.Body.Get();B&&B->DoesSocketExist(TEXT("head")))
            Speech->SetupAttachment(B,TEXT("head"));
        else Speech->SetWorldLocation(Seller.Now.GetLocation()+FVector(0,0,146));
        Speech->RegisterComponent();Take.Component=Speech;
        Speech->Play();
        if(Id>=3&&Scene->Story)Scene->Story->HoldRecording(Duration);
        UE_LOG(LogTemp,Display,TEXT("LAKE spoken Nahum cue=%d secs=%.2f attached=%d at %s"),Id,Duration,int(Take.Body.IsValid()),*Speech->GetComponentLocation().ToString());
        FTimerHandle End;
        W->GetTimerManager().SetTimer(End,FTimerDelegate::CreateWeakLambda(Speech,[Speech]()
        {
            if(auto* Current=Takes.Find(Speech->GetWorld());Current&&Current->Component.Get()==Speech)
                Takes.Remove(Speech->GetWorld());
            Speech->Stop();
        }),Duration+.07f,false);
    }
}
