    // Preferences are separate from save games and from the exposure / light switch.
    bool HardwareLumen=false,GraphicsSaveFailed=false,SampleFrames=false,Indoors=false;
    int32 DisplayWarmup=0;
    int32 SampleIndex=0;
    double LastFrameSeconds=0.;
    TArray<FString> DisplayOverrides;
    FDelegateHandle EndDisplayHandle;
    FString QualityPath() const
    {
        if(Test)
        {
            if(Streaming || !FParse::Param(FCommandLine::Get(),TEXT("QualityCheck")))return FString();
            return FPaths::ProjectSavedDir()/FString::Printf(TEXT("WitnessGraphicsTest-%u.cfg"),FPlatformProcess::GetCurrentProcessId());
        }
        return FPaths::ChangeExtension(LightPath(),TEXT("graphics"));
    }
    void SaveQuality()
    {
        const FString Path=QualityPath();
        if(Path.IsEmpty())return;
        IFileManager::Get().MakeDirectory(*FPaths::GetPath(Path),true);
        GraphicsSaveFailed=!FFileHelper::SaveStringToFile(FString::FromInt(GraphicsTier),*Path);
    }
    int32 ReadQuality() const
    {
        FString Config;
        const FString Path=QualityPath();
        if(!Path.IsEmpty() && FFileHelper::LoadFileToString(Config,*Path))
        {
            Config.TrimStartAndEndInline();
            if(Config.Len()==1 && Config[0]>='0' && Config[0]<='2')return Config[0]-'0';
        }
        return Streaming?0:1;
    }
    void RestoreQuality()
    {
        for(const FString& Name:DisplayOverrides)
            if(auto* CV=IConsoleManager::Get().FindConsoleVariable(*Name))
                CV->Unset(ECVF_SetByGameOverride,FName(TEXT("WitnessQuality")));
        DisplayOverrides.Reset();
    }
    void EndDisplay(UWorld* World,bool,bool)
    {
        if(World==Active.Get())RestoreQuality();
    }
    void SetQuality(UWorld* World,int32 Requested,bool LightingOnly=false)
    {
        GraphicsTier=FMath::Clamp(Requested,0,2);
        const bool LeanMode=GraphicsTier==0;
        const bool UltraMode=GraphicsTier==2;
        const bool Supported=IsRayTracingEnabled() && GRHISupportsInlineRayTracing;
        auto Apply=[this](const TCHAR* Name,float Number)
        {
            IConsoleVariable* Var=IConsoleManager::Get().FindConsoleVariable(Name);
            if(!Var || Var->TestFlags(ECVF_ReadOnly))
            {
                UE_LOG(LogTemp,Warning,TEXT("WITNESS unavailable display control %s"),Name);
                return false;
            }
            DisplayOverrides.AddUnique(FString(Name));
            if(Var->IsVariableInt())Var->Set(FMath::RoundToInt(Number),ECVF_SetByGameOverride,FName(TEXT("WitnessQuality")));
            else Var->Set(Number,ECVF_SetByGameOverride,FName(TEXT("WitnessQuality")));
            return FMath::IsNearlyEqual(Var->GetFloat(),Number,.001f);
        };
        // Keep the virtual path for Nanite in every mode. A smaller raster budget
        // also reduces shadow page work without falling back to dense proxies.
        Apply(TEXT("r.Nanite.MaxPixelsPerEdge"),LeanMode?1.55f:UltraMode?.80f:1.f);
        // Conventional meshes still cast fine, view-dependent shadows. Avoid
        // redrawing entire remote banks for the volumetric coarse-page pass.
        Apply(TEXT("r.Shadow.Virtual.NonNanite.IncludeInCoarsePages"),0);
        Apply(TEXT("r.Shadow.Virtual.ResolutionLodBiasDirectional"),LeanMode?0.f:UltraMode?-1.5f:-.85f);
        Apply(TEXT("r.Shadow.Virtual.ResolutionLodBiasDirectionalMoving"),LeanMode?.35f:UltraMode?-1.f:-.5f);
        Apply(TEXT("r.Shadow.Virtual.SMRT.RayCountDirectional"),LeanMode?4:8);
        Apply(TEXT("r.Shadow.Virtual.SMRT.SamplesPerRayDirectional"),LeanMode?2:UltraMode?6:4);
        // Long rays step over thin leaves, and tree shade on people turns to speckle.
        Apply(TEXT("r.Shadow.Virtual.SMRT.RayLengthScaleDirectional"),.35f);
        Apply(TEXT("r.Shadow.Virtual.SMRT.RayCountLocal"),LeanMode?2:4);
        // Balanced has no bounce light outdoors. Darker shade, about 10 FPS more.
        // In a house it is all that lights the side facing away from the lamp.
        Indoors=Tale.BedSite!=0;
        Apply(TEXT("r.DynamicGlobalIlluminationMethod"),LeanMode && !Indoors?0:1);
        Apply(TEXT("r.ReflectionMethod"),LeanMode && !Indoors?2:1);
        Apply(TEXT("r.Lumen.ScreenProbeGather.DownsampleFactor"),LeanMode?32:16);
        Apply(TEXT("r.Lumen.Reflections.DownsampleFactor"),LeanMode?2:1);
        // Bounce light inside haze and water. No visible difference by day; about half a millisecond of GPU.
        Apply(TEXT("r.Lumen.TranslucencyVolume.Enable"),UltraMode?1:0);
        // The first frames populate mesh cards and the ray tracing scene. Start a
        // saved Ultra session with software lighting until these have settled.
        const bool Trace=UltraMode && Supported && DisplayWarmup<=0;
        Apply(TEXT("r.Lumen.HardwareRayTracing.HitLighting.Allowed"),Trace?1:0);
        Apply(TEXT("r.Lumen.HardwareRayTracing.LightingMode"),Trace?2:0);
        HardwareLumen=Apply(TEXT("r.Lumen.HardwareRayTracing"),Trace?1:0) && Trace;
        if(LightingOnly)
        {
            UE_LOG(LogTemp,Display,TEXT("WITNESS light ready tier=%d hwrt=%d"),GraphicsTier,int(HardwareLumen));
            return;
        }
        // The skin profile spreads red light centimetres past a shadow edge at full scale.
        Apply(TEXT("r.SSS.Scale"),LeanMode?0.f:.2f);
        Apply(TEXT("r.SSS.SampleSet"),GraphicsTier);
        Apply(TEXT("r.SSS.HalfRes"),UltraMode?0:1);
        Apply(TEXT("r.MaxAnisotropy"),LeanMode?4:UltraMode?16:8);
        Apply(TEXT("r.Streaming.Boost"),LeanMode?1.f:UltraMode?1.35f:1.15f);
        if(Streaming)Apply(TEXT("r.ScreenPercentage"),LeanMode?76:UltraMode?100:88);
        MarketFlora::Apply(World,GraphicsTier);
        UE_LOG(LogTemp,Display,TEXT("WITNESS quality=%d hwrt=%d capable=%d streaming=%d saved=%d"),
            GraphicsTier,int(HardwareLumen),int(Supported),int(Streaming),ReadQuality());
    }
    // Only these two at a doorway. Setting the hardware Lumen control again rebuilds
    // the scene, and a room that was just built vanishes while it does.
    void BalancedBounce()
    {
        Indoors=Tale.BedSite!=0;
        auto Put=[](const TCHAR* Name,int32 Number)
        {
            if(auto* Var=IConsoleManager::Get().FindConsoleVariable(Name))
                Var->Set(Number,ECVF_SetByGameOverride,FName(TEXT("WitnessQuality")));
        };
        Put(TEXT("r.DynamicGlobalIlluminationMethod"),Indoors?1:0);
        Put(TEXT("r.ReflectionMethod"),Indoors?1:2);
        UE_LOG(LogTemp,Display,TEXT("WITNESS bounce=%d"),int(Indoors));
    }
    void BeginDisplay(UWorld* World)
    {
        if(!EndDisplayHandle.IsValid())
            EndDisplayHandle=FWorldDelegates::OnWorldCleanup.AddRaw(this,&FWitnessModule::EndDisplay);
        int32 Pick=ReadQuality();
        GraphicsSaveFailed=false;
        SampleFrames=Test && !Streaming && FParse::Param(FCommandLine::Get(),TEXT("QualityTrace"));
        SampleIndex=0;LastFrameSeconds=0.;
        if(Test && !Streaming)FParse::Value(FCommandLine::Get(),TEXT("WitnessQuality="),Pick);
        // The lake's two huge animated sheets receive shadows. Neither should darken
        // the lake bed or generate shadow marking jobs across the entire map.
        for(TActorIterator<AStaticMeshActor> It(World);It;++It)
        {
            auto* C=It->GetStaticMeshComponent();
            if(!C || !C->GetStaticMesh())continue;
            const FString Name=C->GetStaticMesh()->GetName();
            if(Name==TEXT("SM_Kinneret") || Name.StartsWith(TEXT("SM_Valley_Galilee_")))
                C->SetCastShadow(false);
        }
        DisplayWarmup=IsRayTracingEnabled() && GRHISupportsInlineRayTracing ? 42 : 0;
        SetQuality(World,Pick);
    }
    void RecordFrameSample()
    {
        if(!SampleFrames)return;
        const double Now=FPlatformTime::Seconds();
        if(LastFrameSeconds>0.)
        {
            UE_LOG(LogTemp,Display,TEXT("QUALITY_SAMPLE frame=%d wall=%.3f gpu=%.3f game=%.3f render=%.3f"),
                SampleIndex,(Now-LastFrameSeconds)*1000.,
                double(FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles(0))),
                double(FPlatformTime::ToMilliseconds(GGameThreadTime)),
                double(FPlatformTime::ToMilliseconds(GRenderThreadTime)));
        }
        ++SampleIndex;LastFrameSeconds=Now;
    }
