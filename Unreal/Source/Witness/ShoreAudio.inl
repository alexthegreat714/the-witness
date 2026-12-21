// Reuse the level's mono loops. Keep each emitter at its placed location
// and let Unreal follow the actual listener, even during a camera change.
    struct FShoreSource
    {
        TWeakObjectPtr<UAudioComponent> Loop;
        bool Water;
    };
    TArray<FShoreSource> ShoreSources;

    void PrepareShore(UWorld* World)
    {
        ShoreSources.Reset();
        struct FProfile { FName Cue; float Trim,Radius,Decibels,AirRange,FarHz,LowCut; };
        static const FProfile Profiles[]={
#define COVE_SOUND(Cue, Trim, Radius, Db, Air, LP, HP) {FName(TEXT("Cove") TEXT(#Cue)),float(Trim),Radius,Db,Air,LP,HP},
#include "ShoreMix.inl"
#undef COVE_SOUND
        };
        for(TActorIterator<AAmbientSound> It(World);It;++It)
        {
            auto* Source=It->GetAudioComponent();
            auto* Clip=Source?Source->GetSound():nullptr;
            if(!Clip || !Clip->GetPathName().StartsWith(TEXT("/Game/FirstCatch/Finish/Audio/Cove")))continue;
            const auto* Authored=Source->GetAttenuationSettingsToApply();
            if(!Authored || Authored->FalloffDistance<=0)continue;
            for(const auto& Profile:Profiles)
            {
                if(Clip->GetFName()!=Profile.Cue)continue;
                auto Settings=*Authored;
                const bool Water=Profile.Cue==TEXT("CoveForeshore") || Profile.Cue==TEXT("CoveHullwash");
                Settings.bAttenuate=true;
                Settings.bSpatialize=true;
                Settings.AttenuationShape=EAttenuationShape::Sphere;
                Settings.AttenuationShapeExtents.X=FMath::Min(Settings.AttenuationShapeExtents.X,double(Profile.Radius));
                Settings.DistanceAlgorithm=EAttenuationDistanceModel::NaturalSound;
                Settings.FalloffMode=ENaturalSoundFalloffMode::Silent;
                Settings.dBAttenuationAtMax=Profile.Decibels;
                // Distance here is measured from the edge of the near field.
                Settings.bAttenuateWithLPF=true;
                Settings.AbsorptionMethod=EAirAbsorptionMethod::Linear;
                Settings.bEnableLogFrequencyScaling=true;
                Settings.LPFRadiusMin=0.f;
                Settings.LPFRadiusMax=FMath::Min(Profile.AirRange,Settings.FalloffDistance);
                Settings.LPFFrequencyAtMin=16500.f;
                Settings.LPFFrequencyAtMax=Profile.FarHz;
                Settings.HPFFrequencyAtMin=Settings.HPFFrequencyAtMax=Profile.LowCut;
                Settings.NonSpatializedRadiusStart=230.f;
                Settings.NonSpatializedRadiusEnd=48.f;
                Settings.bEnableOcclusion=true;
                Settings.OcclusionVolumeAttenuation=Water?.55f:.66f;
                Settings.OcclusionLowPassFilterFrequency=Water?1100.f:2050.f;
                Settings.OcclusionInterpolationTime=.24f;
                Source->AdjustAttenuation(Settings);
                Source->SetVolumeMultiplier(Source->VolumeMultiplier*Profile.Trim);
                ShoreSources.Add(FShoreSource{Source,Water});
                if(Test)UE_LOG(LogTemp,Display,TEXT("COVE %s xyz=%s radius=%.0f range=%.0f db=%.0f gain=%.4f"),
                    *Clip->GetName(),*Source->GetComponentLocation().ToString(),double(Settings.AttenuationShapeExtents.X),
                    double(Settings.FalloffDistance),double(Profile.Decibels),double(Source->VolumeMultiplier));
                break;
            }
        }
    }
    // Audit the actual actor configurations. Audio output also includes
    // panning, filtering, occlusion and the waveform of each loop.
    float ShoreLevel(const FVector& Listener,bool WaterOnly)const
    {
        float Sum=0;
        for(const auto& S:ShoreSources)
        {
            auto* Source=S.Loop.Get();
            if(!Source || (WaterOnly && !S.Water))continue;
            if(const auto* A=Source->GetAttenuationSettingsToApply())
                Sum+=Source->VolumeMultiplier*A->Evaluate(Source->GetComponentTransform(),Listener);
        }
        return Sum;
    }
