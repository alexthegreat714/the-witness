// The lodging shell is detached from the terrain. The opening in its +X
// wall has its own inward-facing sky and a sun proxy behind the shutters.
    TWeakObjectPtr<URectLightComponent> HomePortal;
    TWeakObjectPtr<USpotLightComponent> HomeShaft;
    TWeakObjectPtr<UStaticMeshComponent> HomeScreen;
    bool RoomUsesSun=false;

    void FitWindow(AActor* Room,USceneComponent* Root)
    {
        auto* Portal=NewObject<URectLightComponent>(Room);
        Portal->SetMobility(EComponentMobility::Movable);
        Portal->SetupAttachment(Root);
        Portal->SetRelativeLocationAndRotation(FVector(302,-40,174),FRotator(-3,180,0));
        Portal->SetSourceWidth(100);Portal->SetSourceHeight(78);
        Portal->SetCastShadows(true);Portal->SetAttenuationRadius(835);
        Portal->SetIntensityUnits(ELightUnits::Candelas);
        Portal->SetIntensity(0);Portal->SetSpecularScale(.46f);
        Portal->SetVolumetricScatteringIntensity(.12f);
        Portal->SetVisibility(false);
        Portal->RegisterComponent();HomePortal=Portal;

        auto* Sunbeam=NewObject<USpotLightComponent>(Room);
        Sunbeam->SetMobility(EComponentMobility::Movable);
        Sunbeam->SetupAttachment(Root);
        Sunbeam->SetInnerConeAngle(7.f);Sunbeam->SetOuterConeAngle(11.f);
        Sunbeam->SetAttenuationRadius(1800);
        Sunbeam->SetCastShadows(true);Sunbeam->SetShadowBias(.23f);
        Sunbeam->SetSourceRadius(3.7f);
        Sunbeam->SetIntensityUnits(ELightUnits::Candelas);
        Sunbeam->SetIntensity(0);
        Sunbeam->SetVolumetricScatteringIntensity(.65f);
        Sunbeam->SetVisibility(false);
        Sunbeam->RegisterComponent();HomeShaft=Sunbeam;
        RoomUsesSun=false;
    }
    void SwitchRoomLight()
    {
        RoomUsesSun=Realistic;
        if(HomePortal.IsValid())HomePortal->SetVisibility(Realistic);
        if(HomeShaft.IsValid())HomeShaft->SetVisibility(Realistic);
        // The linen backdrop hides the edge of the set. Only the actual
        // frame, window bars and wooden slats should block the east light.
        if(HomeScreen.IsValid())HomeScreen->SetCastShadow(!Realistic);
        if(HomeWick.IsValid())
        {
            HomeWick->SetRelativeLocation(Realistic?FVector(89,-177,70):FVector(88,-177,79));
            HomeWick->SetSourceRadius(Realistic?3.7f:10.f);
            HomeWick->SetLightColor(Realistic?FLinearColor(1.f,.351f,.078f):FLinearColor(1.f,.44f,.125f));
            HomeWick->SetCastShadows(Realistic);
            HomeWick->SetShadowBias(Realistic?.28f:.5f);
        }
        if(HomeSky.IsValid())
        {
            HomeSky->SetRelativeLocation(Realistic?FVector(355,-40,171):FVector(281,-38,176));
            HomeSky->SetAttenuationRadius(Realistic?84.f:640.f);
            HomeSky->SetSourceRadius(Realistic?32.f:57.f);
        }
    }
    void WindowLight(float Minute,float Day,float Gold,float Wick)
    {
        const float Phase=(Minute-360.f)*UE_PI/720.f;
        const float Height=FMath::Max(0.f,FMath::Sin(Phase));
        const float Clear=1.f-.8f*RainFront;
        const float Sky=Day*(.72f+.56f*Height)*Clear;
        const float Opening=FMath::SmoothStep(0.f,1.f,SlatLight);
        const float LowSun=FMath::SmoothStep(0.f,.085f,Height)*
            FMath::SmoothStep(.05f,.5f,FMath::Cos(Phase))*Clear;
        const FLinearColor SkyTint=FMath::Lerp(FLinearColor(.25f,.4f,.86f),FLinearColor(.59f,.78f,1.f),Day);
        const FLinearColor SunTint=FMath::Lerp(FLinearColor(1.f,.85f,.63f),FLinearColor(1.f,.53f,.215f),Gold);
        if(HomeShaft.IsValid())
        {
            // Track the passage of the sun across the east window. The bars
            // and independently moving slats produce the shadow pattern.
            const FVector Beam(-1.,1.30-.84*Height,-.274-.96*Height);
            const FVector Aperture(344,-40,171);
            HomeShaft->SetRelativeLocationAndRotation(Aperture-Beam*574.,Beam.Rotation());
            HomeShaft->SetLightColor(SunTint);
            HomeShaft->SetIntensity(LowSun*(1050.f+210.f*Opening));
        }
        if(HomePortal.IsValid())
        {
            HomePortal->SetLightColor(FMath::Lerp(SkyTint,FLinearColor(1.f,.85f,.68f),LowSun*.31f));
            HomePortal->SetIntensity((.49f+Sky*6.4f)*(.30f+.68f*Opening));
        }
        if(HomeSky.IsValid())
        {
            HomeSky->SetLightColor(FMath::Lerp(SkyTint,SunTint,LowSun*.86f));
            HomeSky->SetIntensity(.03f+.30f*Sky+LowSun*.18f);
        }
        if(HomeWick.IsValid())HomeWick->SetIntensity(HomeLampOn?1.7f*Wick:0.f);
        if(HomeBounce.IsValid())
        {
            // Low indirect floor for machines using reduced GI quality.
            HomeBounce->SetLightColor(FMath::Lerp(FLinearColor(.36f,.49f,.82f),
                FLinearColor(1.f,.76f,.50f),HomeLampOn?.84f:Day*.64f));
            HomeBounce->SetIntensity(.28f+.60f*Sky+(HomeLampOn?.34f:0.f));
        }
    }
