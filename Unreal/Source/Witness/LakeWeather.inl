// Campaign weather follows the watch, never a repeated background timer.
    TWeakObjectPtr<UMaterialInstanceDynamic> BankMaterial;
    TWeakObjectPtr<UExponentialHeightFogComponent> LowMist;
    float RainFront=0,WindTravel=0,WeatherDelta=0;
    TStrongObjectPtr<UFont> BookFace;
    void FindWeather(UWorld* World)
    {
        BankMaterial.Reset();LowMist.Reset();
        RainFront=WindTravel=WeatherDelta=0;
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
        const float Hour=float(Tale.Minute)/60.f;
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
        if(Sun.IsValid())
        {
            const float Day=FMath::Clamp((Hour-6.f)/12.f,0.f,1.f);
            // Raise dawn rays above the market awning. Ease lighting changes between watches.
            const double Arc=FMath::Sin(Day*UE_PI);
            const double Height=Night?-3.5:-13.-31.*Arc;
            const FRotator TargetSun(Height,Morning.Yaw-25.+Day*149.,Morning.Roll);
            auto* KeyLight=Sun->FindComponentByClass<UDirectionalLightComponent>();
            const float Output=(Night?2.48f:float(2.66+Arc*1.18))*(1.f-.38f*RainFront);
            const float A=VisibleTime<0?1.f:1.f-FMath::Exp(-Step*2.7f);
            const auto Old=Sun->GetActorRotation();
            if(!Old.Equals(TargetSun,.01))Sun->SetActorRotation(Old+(TargetSun-Old).GetNormalized()*A);
            if(KeyLight)
            {
                KeyLight->SetIntensity(FMath::Lerp(KeyLight->Intensity,Output,A));
                KeyLight->SetTemperature((Night?6100.f:float(5020.+920.*Arc))+RainFront*970.f);
            }
        }
        if(Test && VisibleTime!=Tale.Minute)
            UE_LOG(LogTemp,Display,TEXT("KIN watch=%d cloud=%.2f"),Tale.Minute,RainFront);
        VisibleTime=Tale.Minute;
    }
