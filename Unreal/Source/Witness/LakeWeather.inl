// Campaign weather follows the watch, never a repeated background timer.
    TWeakObjectPtr<UMaterialInstanceDynamic> BankMaterial;
    TWeakObjectPtr<UExponentialHeightFogComponent> LowMist;
    TWeakObjectPtr<UDirectionalLightComponent> Daylight,Moonlight;
    TWeakObjectPtr<USkyLightComponent> SkyFill;
    TWeakObjectPtr<APostProcessVolume> LakeGrade;
    float BaseExposure=0.f,SkyMinute=0.f,SkipOrigin=0.f,SkipAge=2.f;
    FLinearColor BaseTint=FLinearColor::White;
    FVector4 StreetContrast,StreetSaturation,StreetShadow;
    bool WasContrast=false,WasSaturation=false,WasShadow=false;
    float RainFront=0,WindTravel=0,WeatherDelta=0;
    TStrongObjectPtr<UFont> BookFace;
    void FindWeather(UWorld* World)
    {
        BankMaterial.Reset();LowMist.Reset();
        Daylight.Reset();Moonlight.Reset();SkyFill.Reset();LakeGrade.Reset();
        SkipAge=2.f;
        RainFront=WindTravel=WeatherDelta=0;
        if(Sun.IsValid())
        {
            Daylight=::Cast<UDirectionalLightComponent>(Sun->GetLightComponent());
            if(Daylight.IsValid())
            {
                Daylight->SetMobility(EComponentMobility::Movable);
                Daylight->SetCastShadows(true);
                Daylight->SetAtmosphereSunLight(true);
                Daylight->SetUseTemperature(true);
                // A separate atmospheric light preserves the sunset through
                // the change of watch. No level edits or extra sky captures.
                auto* Moon=NewObject<UDirectionalLightComponent>(Sun.Get(),NAME_None,RF_Transient);
                Moon->SetMobility(EComponentMobility::Movable);
                Moon->SetAbsolute(true,true,true);
                Moon->SetAtmosphereSunLight(true);
                Moon->SetAtmosphereSunLightIndex(1);
                Moon->SetAtmosphereSunDiskColorScale(FLinearColor(.025f,.032f,.043f));
                Moon->SetLightSourceAngle(1.15f);
                Moon->SetLightColor(FLinearColor(.56f,.74f,1.f));
                Moon->SetCastShadows(true);
                Moon->SetIntensity(0.f);
                Moon->RegisterComponent();
                Moonlight=Moon;
            }
        }
        for(TActorIterator<ASkyLight> It(World);It;++It)
        {
            SkyFill=It->GetLightComponent();break;
        }
        for(TActorIterator<APostProcessVolume> It(World);It;++It)
        {
            if(!It->bEnabled || !It->bUnbound || (LakeGrade.IsValid() && LakeGrade->Priority>=It->Priority))continue;
            LakeGrade=*It;
            auto& Grade=It->Settings;
            BaseExposure=Grade.bOverride_AutoExposureBias?Grade.AutoExposureBias:0.f;
            BaseTint=Grade.bOverride_SceneColorTint?Grade.SceneColorTint:FLinearColor::White;
            Grade.bOverride_AutoExposureBias=true;
            Grade.bOverride_SceneColorTint=true;
            WasContrast=Grade.bOverride_ColorContrast;
            WasSaturation=Grade.bOverride_ColorSaturation;
            WasShadow=Grade.bOverride_ColorGainShadows;
            StreetContrast=WasContrast?Grade.ColorContrast:FVector4(1.,1.,1.,1.);
            StreetSaturation=WasSaturation?Grade.ColorSaturation:FVector4(1.,1.,1.,1.);
            StreetShadow=WasShadow?Grade.ColorGainShadows:FVector4(1.,1.,1.,1.);
        }
        for(TActorIterator<AVolumetricCloud> It(World);It;++It)
        {
            auto* Cloud=It->FindComponentByClass<UVolumetricCloudComponent>();
            if(!Cloud || !Cloud->GetMaterial())continue;
            auto* Bank=UMaterialInstanceDynamic::Create(Cloud->GetMaterial(),Cloud);
            Cloud->SetMaterial(Bank);BankMaterial=Bank;break;
        }
        for(TActorIterator<AExponentialHeightFog> It(World);It;++It)
        {
            LowMist=It->FindComponentByClass<UExponentialHeightFogComponent>();break;
        }
        const FString File=FPaths::ProjectContentDir()/TEXT("Lettering/SourceSerif4-Semibold.ttf");
        if(!BookFace.IsValid() && FPaths::FileExists(File))
        {
            BookFace.Reset(NewObject<UFont>());
            BookFace->FontCacheType=EFontCacheType::Runtime;
            BookFace->LegacyFontSize=34;
            BookFace->GetMutableInternalCompositeFont()=FCompositeFont(TEXT("Regular"),File,EFontHinting::AutoLight,EFontLoadingPolicy::LazyLoad);
        }
        UE_LOG(LogTemp,Display,TEXT("KIN weather cloud=%d haze=%d type=%d"),int(BankMaterial.IsValid()),int(LowMist.IsValid()),int(BookFace.IsValid()));
    }
    void WeatherTick(float Dt,bool Night)
    {
        using Watch= Banks::FFisher;
        WeatherDelta+=Dt;
        if(WeatherDelta<.066f && VisibleTime>=0)return;
        const float Step=FMath::Min(WeatherDelta,.16f);WeatherDelta=0;
        // A running clock is continuous down to the second. A long journey or
        // wait advances the sky even while the journal pauses simulation.
        constexpr float Duration=1.55f;
        const float TargetMinute=float(Tale.Minute)+FMath::Clamp(Clock/3.f,0.f,1.f);
        if(VisibleTime>=0 && (1440+Tale.Minute-VisibleTime)%1440>1)
        {
            SkipOrigin=SkyMinute;
            SkipAge=0.f;
        }
        const bool Skipping=SkipAge<Duration;
        SkipAge+=Step;
        SkyMinute=TargetMinute;
        if(SkipAge<Duration)
        {
            const float Ahead=FMath::Fmod(TargetMinute-SkipOrigin+1440.f,1440.f);
            SkyMinute=FMath::Fmod(SkipOrigin+Ahead*FMath::SmoothStep(0.f,Duration,SkipAge),1440.f);
        }
        const float Hour=SkyMinute/60.f;
        // Equinox at the latitude of the lake. The sun crosses the horizon at
        // 06:00 and 18:00. Keep the map's authored bearing at 08:00.
        const float Phase=(Hour-6.f)*UE_PI/12.f;
        const float SinPhase=FMath::Sin(Phase);
        const float Altitude=FMath::RadiansToDegrees(FMath::Asin(.84f*SinPhase));
        const float Bearing=FMath::RadiansToDegrees(FMath::Atan2(.5426f*SinPhase,FMath::Cos(Phase)));
        const float DayMix=FMath::SmoothStep(-7.f,8.f,Altitude);
        const float Gold=1.f-FMath::SmoothStep(0.f,21.f,FMath::Abs(Altitude));
        const float Blue=1.f-DayMix;
        float Front=0.f;
        if(Fisher.Mode==1 && Lake.Aboard)
        {
            if(Fisher.Watch==Watch::Gale)Front=1.f;
            else if(Fisher.Watch==Watch::Rescue)Front=.63f;
            else if(Fisher.Watch==Watch::Secret)Front=.39f;
            else if(Fisher.Watch==Watch::Patrol)Front=.18f;
            else if(Fisher.Catch==1)Front=.32f;
        }
        RainFront=FMath::Lerp(RainFront,Front,1.f-FMath::Exp(-Step*(Front>RainFront?.89f:.35f)));
        WindTravel+=.019f*RainFront*Step;
        if(BankMaterial.IsValid())
        {
            BankMaterial->SetScalarParameterValue(TEXT("RainFront"),RainFront);
            BankMaterial->SetScalarParameterValue(TEXT("WindOffsetKm"),WindTravel);
            BankMaterial->SetScalarParameterValue(TEXT("EdgeTurbulence"),1.16f+RainFront*.69f);
            BankMaterial->SetScalarParameterValue(TEXT("OpticalDensity"),.035f+.028f*RainFront);
        }
        const float MistAtDawn=FMath::Clamp(1.f-FMath::Abs(Hour-6.15f)*.53f,0.f,1.f);
        if(LowMist.IsValid())
        {
            LowMist->SetFogDensity(.018f+MistAtDawn*.009f+RainFront*.038f);
            LowMist->SetVolumetricFogExtinctionScale(.38f+RainFront*1.55f);
        }
        // Fade at the end of the street. Preserve the actual solar bearing,
        // sleeping room, storm exposure and watch transitions.
        const float Street=HomeBuilt() || Lake.Aboard?0.f:
            FMath::SmoothStep(-4270.f,-3120.f,float(Walk.Location.X))*
            (1.f-FMath::SmoothStep(540.f,1240.f,float(Walk.Location.X)))*
            (1.f-FMath::SmoothStep(335.f,970.f,float(FMath::Abs(Walk.Location.Y))))*
            FMath::SmoothStep(-4.f,2.f,Altitude)*(1.f-RainFront);
        const float SunPower=FMath::SmoothStep(-8.f,5.f,Altitude)*(2.83f+1.18f*FMath::Max(0.f,SinPhase))*(1.f-.38f*RainFront)
            *(1.f+Street*(.085f+.22f*Gold));
        const float MoonPower=.52f*(1.f-FMath::SmoothStep(-6.f,7.f,Altitude))*(1.f-.52f*RainFront);
        const float SkyPower=Realistic?FMath::Lerp(.91f,1.73f,DayMix)+.14f*Gold:
            FMath::Lerp(1.84f,2.18f,DayMix)+.35f*Gold;
        const float Exposure=BaseExposure-.94f*Blue-.38f*RainFront+
            (Realistic?(HomeBuilt()?.13f:.07f+.20f*Blue):0.f);
        if(Daylight.IsValid())
        {
            const double Yaw=Morning.Yaw-17.4+Bearing;
            Lake.SetSunlight(Altitude,float(Yaw),RainFront);
            if(SunPower>0)Daylight->SetWorldRotation(FRotator(-Altitude,Yaw,0.));
            Daylight->SetIntensity(SunPower);
            Daylight->SetTemperature((Realistic?5680.f-1910.f*Gold:5900.f-1320.f*Gold)+RainFront*640.f);
            Daylight->SetLightSourceAngle(Realistic?.54f+.19f*Gold+RainFront*1.6f:1.03f+.76f*Gold);
            // The moon rises across the lake before the sun disappears.
            if(Moonlight.IsValid())
            {
                if(MoonPower>0)Moonlight->SetWorldRotation(FRotator(-11.+Altitude*.72,Yaw+180.,0.));
                Moonlight->SetIntensity(MoonPower);
            }
        }
        if(SkyFill.IsValid())SkyFill->SetIntensity(SkyPower*(1.f-Street*.085f));
        if(LakeGrade.IsValid())
        {
            // Keep eye adaptation from turning moonlight back into daylight.
            auto& Grade=LakeGrade->Settings;
            Grade.AutoExposureBias=Exposure;
            Grade.SceneColorTint=BaseTint*FLinearColor(1.f-.29f*Blue,1.f-.12f*Blue,1.f-.055f*Gold);
            Grade.bOverride_ColorContrast=WasContrast || Street>0.f;
            Grade.bOverride_ColorSaturation=WasSaturation || Street>0.f;
            Grade.bOverride_ColorGainShadows=WasShadow || Street>0.f;
            Grade.ColorContrast=StreetContrast+FVector4(0.,0.,0.,.052*Street);
            Grade.ColorSaturation=StreetSaturation-FVector4(0.,0.,0.,.095*Street);
            Grade.ColorGainShadows=StreetShadow+FVector4(-.060,.016,.113,0.)*Street;
        }
        if(Test && VisibleTime!=Tale.Minute)
            UE_LOG(LogTemp,Display,TEXT("KIN watch=%d cloud=%.2f"),Tale.Minute,RainFront);
        if(Test && (VisibleTime!=Tale.Minute || (Skipping && SkipAge>=Duration)))
            UE_LOG(LogTemp,Display,TEXT("SKY minute=%d night=%d settled=%d elevation=%.2f sun=%.2f moon=%.2f fill=%.2f ev=%.2f rig=%d%d%d%d"),
                Tale.Minute,int(Night),int(SkipAge>=Duration),Altitude,SunPower,MoonPower,SkyPower,Exposure,
                int(Daylight.IsValid()),int(Moonlight.IsValid()),int(SkyFill.IsValid()),int(LakeGrade.IsValid()));
        VisibleTime=Tale.Minute;
    }
