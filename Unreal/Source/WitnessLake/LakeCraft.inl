#pragma once
// Shared game-thread state for the active Lake world, never written to a story save.
namespace LakeCraft
{
    struct FSeason
    {
        TWeakObjectPtr<UWorld> World;
        TWeakObjectPtr<AActor> Decor;
        TWeakObjectPtr<UDynamicMeshComponent> Curtain;
        TArray<TWeakObjectPtr<USceneComponent>> Pools;
        int32 Level=1;
        bool Hardware=false,Supported=false,Requested=false;
        float Water=0,Rain=0,Outdoor=1,Forced=-1,LastPool=-1,Timer=0;
    };
    inline FSeason Climate;
    inline int32 Quality(){return Climate.Level;}
    inline float Wetness(){return Climate.Water;}
    inline void Start(UWorld* World)
    {
        Climate=FSeason();
        Climate.World=World;
        FParse::Value(FCommandLine::Get(),TEXT("LakeCraft="),Climate.Level);
        Climate.Level=FMath::Clamp(Climate.Level,0,2);
        FParse::Value(FCommandLine::Get(),TEXT("CraftShower="),Climate.Forced);
        FParse::Value(FCommandLine::Get(),TEXT("CraftWet="),Climate.Water);
        Climate.Water=FMath::Clamp(Climate.Water,0.f,1.f);
        Climate.Rain=FMath::Clamp(Climate.Forced,0.f,1.f);
    }
    inline float Rain(const UWorld* World)
    {
        return Quality()&&Climate.World.Get()==World?Climate.Rain:0.f;
    }
    inline bool Light(ALakeWalker* Walker,UDirectionalLightComponent* Light,USkyLightComponent* Diffuse,
                      APostProcessVolume* Exposure,const FLakeMood& Atmosphere)
    {
        if(!Walker||!Walker->bNatural||!Quality()||Walker->GetWorld()!=Climate.World.Get())return false;
        const float Day=FMath::SmoothStep(1.f,19.f,-Atmosphere.SunPitch);
        const float Shower=Rain(Walker->GetWorld());
        // Broad, warm light reflected by dry ground and masonry at low sun.
        // Fade back to the authored values under cloud or at night.
        const float LowSun=1.f-FMath::SmoothStep(4.f,38.f,-Atmosphere.SunPitch);
        static const bool Original=FParse::Param(FCommandLine::Get(),TEXT("LakeOriginalSun"));
        const float Bounce=Original?0.f:Day*LowSun*(1.f-Shower);
        // A heavy shower moves illumination from the direct beam into the
        // sky. A trace of drizzle leaves the low sun and contact detail intact.
        // Use the same smoothed rain intensity as the street and awning.
        const float Cloud=Original?0.f:Day*FMath::SmoothStep(.15f,.85f,Shower);
        const float Contact=Original?9.f:5.5f;
        if(Light)
        {
            if(!Light->ContactShadowLengthInWS||Light->ContactShadowLength!=Contact)
            {
                Light->ContactShadowLengthInWS=true;Light->ContactShadowLength=Contact;
                Light->MarkRenderStateDirty();
            }
            const float TargetAngle=.82f+Day*.31f+Shower*2.3f+Cloud*2.4f;
            const float TargetSpec=1.f-Day*(.33f+.18f*LowSun+.17f*Shower);
            const float TargetInt=Atmosphere.Sun*(1.f-.64f*Shower)*(1.f-.10f*Bounce)*(1.f-.58f*Cloud);
            if(FMath::Abs(Light->LightSourceAngle-TargetAngle)>.002f)Light->SetLightSourceAngle(TargetAngle);
            if(FMath::Abs(Light->SpecularScale-TargetSpec)>.002f)Light->SetSpecularScale(TargetSpec);
            if(FMath::Abs(Light->Intensity-TargetInt)>.005f*FMath::Max(1.f,Light->Intensity))Light->SetIntensity(TargetInt);
        }
        if(Diffuse)
        {
            const float TargetSky=Atmosphere.Sky*FMath::Lerp(1.10f,1.23f,Day)*(1.f-.14f*Shower+.23f*Cloud);
            if(FMath::Abs(Diffuse->Intensity-TargetSky)>.005f*FMath::Max(1.f,Diffuse->Intensity))Diffuse->SetIntensity(TargetSky);
        }
        if(Exposure)Exposure->Settings.AutoExposureBias=Atmosphere.Bias-Day*.21f+.12f*Shower;
        return true;
    }
}
