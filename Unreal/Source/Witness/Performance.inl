// Performance data is shared. Each world actor owns a separate set of face controls.
    struct FExpression
    {
        TArray<TWeakObjectPtr<UStaticMeshComponent>> Parts,Grooms;
        float Stress=0,FollowThrough=0;
        double LastTake=-1,SpeechAt=-1,ReleasedAt=-1;
        float BlinkSpeed=1;
        bool SecondBlink=false;
        float Jaw=0,Roundness=0,Smile=0,Brow=0,Accent=0,Attention=0;
        double NextBlink=-1,BlinkAt=-1,NextLook=-1,GazeTimestamp=-1;
        float EyeYaw=0,EyePitch=0,YawAim=0,PitchAim=0,LeadYaw=0,LeadPitch=0;
        FRandomStream EyeNoise;
        int Last=-1;
    };
    FExpression Portraits[5],Villagers[UE_ARRAY_COUNT(Banks::People)];
    int PlayingTake=-1;
    double StartSpeech=0;
    struct FSync {float Position=-1;};
    TSharedPtr<FSync> Sync;
    void BeginTake(const FString& Key)
    {
        PlayingTake=-1;Sync.Reset();
        for(int I=0;I<UE_ARRAY_COUNT(Acting::Takes);I++)
            if(Key==Acting::Takes[I].Key){PlayingTake=I;break;}
        StartSpeech=Active->GetTimeSeconds();
        if(UAudioComponent* Audio=FisherSpeech.Get())
        {
            Sync=MakeShared<FSync>();
            Audio->OnAudioPlaybackPercentNative.AddLambda([ClockRef=Sync](const UAudioComponent*,const USoundWave* Wave,float Percent)
            {
                if(Wave && Percent>0 && Percent<1)ClockRef->Position=Percent*Wave->GetDuration();
            });
        }
    }
    void FitFace(FExpression& Face,AStaticMeshActor* Actor,int Model,bool Shop)
    {
        auto* C=Actor->GetStaticMeshComponent();
        if(!C->GetStaticMesh())return;
        const FString Name=C->GetStaticMesh()->GetName();
        if(Shop && Name.StartsWith(TEXT("SM_Groom_")))
        {
            Face.Parts.Add(C);
            Face.Grooms.Add(C);
            return;
        }
        if(Name.StartsWith(TEXT("SM_Loom_")))return;
        if(!Name.Contains(Shop?TEXT("_Head_"):TEXT("_Face_")))return;
        auto Words=TArray<FString>();
        Name.ParseIntoArray(Words,TEXT("_"),true);
        if(Words.Num()<4 || Words[3]==TEXT("Cloth") || (!Shop && Words[3]==TEXT("Iris")))return;
        const FString Part=FString::Printf(TEXT("SM_%s%d_%s_%s"),Shop?TEXT("Market"):TEXT("Resident"),Model,*Words[3],
                                           Shop?TEXT("Portrait"):TEXT("B"));
        const FString Path=TEXT("/Game/FirstCatch/Banks/Performance/Meshes/")+Part+TEXT(".")+Part;
        auto* Mesh=LoadObject<UStaticMesh>(nullptr,*Path);
        if(!Mesh){UE_LOG(LogTemp,Warning,TEXT("Missing face %s"),*Part);return;}
#if WITH_EDITOR
        if(Test && Model==0)UE_LOG(LogTemp,Display,TEXT("FACIAL %s UV=%d"),*Part,Mesh->GetNumUVChannels(0));
#endif
        C->SetStaticMesh(Mesh);
        C->SetMaterial(0,Mesh->GetMaterial(0));
        Face.Parts.Add(C);
    }
    void PreparePerformances()
    {
        int Pieces=0,GrippingHands=0,GroomCount=0,FabricCount=0;
        for(int N=0;N<5;N++)
        {
            Portraits[N]=FExpression{};
            for(const auto& Group:Merchants[N].Parts)
                for(const auto& Part:Group)if(Part.IsValid())
                {
                    const UStaticMesh* Mesh=Part->GetStaticMeshComponent()->GetStaticMesh();
                    if(Mesh && Mesh->GetName().StartsWith(TEXT("SM_Loom_")))++FabricCount;
                }
            for(int Side=0;Side<2;Side++)
            {
                const FString HandPath=FString::Printf(TEXT("/Game/FirstCatch/Banks/Performance/Meshes/SM_Grip%d_%d_A.SM_Grip%d_%d_A"),N,Side,N,Side);
                if(auto* Hand=LoadObject<UStaticMesh>(nullptr,*HandPath))
                {
                    for(auto& Part:Merchants[N].Parts[5+Side])if(Part.IsValid())
                    {
                        auto* C=Part->GetStaticMeshComponent();
                        if(C->GetStaticMesh() && C->GetStaticMesh()->GetName().StartsWith(TEXT("SM_Loom_")))continue;
                        C->SetStaticMesh(Hand);
                        C->SetMaterial(0,Hand->GetMaterial(0));
                        C->SetBoundsScale(1.35f);
                        if(C->GetStaticMesh()==Hand && C->GetMaterial(0)==Hand->GetMaterial(0))++GrippingHands;
                    }
                }
            }
            for(auto& Part:Merchants[N].Parts[1])if(Part.IsValid())
            {
                auto* C=Part->GetStaticMeshComponent();
                if(!C->GetStaticMesh() || C->GetStaticMesh()->GetName().StartsWith(TEXT("SM_Loom_")) ||
                   !C->GetStaticMesh()->GetName().Contains(TEXT("_Body_Cloth_")))continue;
                const FString Asset=FString::Printf(TEXT("/Game/FirstCatch/Banks/Performance/Meshes/SM_Mantle%d_Cloth_B.SM_Mantle%d_Cloth_B"),N,N);
                if(auto* Mesh=LoadObject<UStaticMesh>(nullptr,*Asset))
                {
                    C->SetStaticMesh(Mesh);
                    C->SetMaterial(0,Mesh->GetMaterial(0));
                }
            }
            for(auto& Part:Merchants[N].Parts[2])if(Part.IsValid())FitFace(Portraits[N],Part.Get(),N,true);
            Pieces+=Portraits[N].Parts.Num();
            GroomCount+=Portraits[N].Grooms.Num();
        }
        for(int I=0;I<UE_ARRAY_COUNT(Banks::People);I++)
        {
            Villagers[I]=FExpression{};
            for(auto& Part:Extras[I])if(Part.IsValid())FitFace(Villagers[I],Part.Get(),Banks::People[I].Model,false);
            Pieces+=Villagers[I].Parts.Num();
        }
        if(Test)UE_LOG(LogTemp,Display,TEXT("FACIAL sections=%d"),Pieces);
        if(Test)UE_LOG(LogTemp,Display,TEXT("FINGER_RIG active=%d/10"),GrippingHands);
        if(Test)UE_LOG(LogTemp,Display,TEXT("MARKET fitted grooms=%d loom=%d"),GroomCount,FabricCount);
#if WITH_EDITOR
        // The uncooked game loads the face and costume materials on demand.
        // Complete their first compilation before showing the player the market.
        if(!IsRunningCommandlet() && !GIsEditor && TableCam.IsValid())
        {
            // Hidden and freshly swapped meshes may not have scene proxies yet.
            // Limit this barrier to the five performers and their costumes.
            TSet<UMaterialInterface*> Required;
            for(const auto& Actor:Merchants)
                for(const auto& Group:Actor.Parts)
                    for(const auto& Piece:Group)if(Piece.IsValid())
                        if(auto* Mat=Piece->GetStaticMeshComponent()->GetMaterial(0))
                            Required.Add(Mat);
            int32 Warmed=0;
            {
                FMaterialUpdateContext Context(FMaterialUpdateContext::EOptions::SyncWithRenderingThread);
                for(auto* Mat:Required)
                {
                    auto* Resource=Mat->GetMaterialResource(TableCam->GetWorld()->GetFeatureLevel());
                    if(!Resource)continue;
                    Resource->FinishCacheShaders();
                    if(!Mat->IsComplete() || Mat->IsCompiling() || !Resource->GetGameThreadShaderMap())
                    {
                        Context.AddMaterialInterface(Mat);
                        Mat->CacheShaders(EMaterialShaderPrecompileMode::Synchronous);
                        Resource->FinishCompilation();
                        ++Warmed;
                    }
                }
            }
            UE_LOG(LogTemp,Display,TEXT("MARKET materials ready %d (%d warmed)"),Required.Num(),Warmed);
        }
#endif
    }
    const TCHAR* ResidentRole(int I)const
    {
        switch(I)
        {
        case 0:return TEXT("Miriam");
        case 1:return TEXT("Clerk");
        case 2:return Fisher.Offshore()?TEXT("Hanan"):TEXT("Eleazar");
        case 3:return TEXT("Wounded");
        case 4:return TEXT("Simon");
        case 6:return AtArbel()?TEXT("Menahem"):Fisher.Offshore()?TEXT("Eleazar"):TEXT("Hanan");
        case 9:return TEXT("Captain");
        case 10:return TEXT("Tamar");
        default:return TEXT("");
        }
    }
    void DriveFace(FExpression& Face,int Id,const TCHAR* Role,double Sec,float Dt,bool Shop)
    {
        if(!Face.Parts.Num())return;
        const double Elapsed=Sec-StartSpeech;
        double Local=Elapsed;
        if(Sync.IsValid() && Sync->Position>=0.f && FMath::Abs(double(Sync->Position)-Elapsed)<.25)
            Local=Sync->Position;
        float Goal[5]={};
        float Anticipate=0;
        int Hit=-1;
        if(PlayingTake>=0 && *Role)
        {
            for(int I=PlayingTake;I<UE_ARRAY_COUNT(Acting::Takes);I++)
            {
                const auto& Take=Acting::Takes[I];
                if(CurrentCue!=Take.Key)break;
                if(FCString::Strcmp(Take.Actor,Role)!=0)continue;
                const double Point=(Local-Take.Start)*60.;
                if(Point<0 || Point>=Take.Count-1)continue;
                const int Index=Take.First+int(Point);
                for(int K=0;K<5;K++)
                    Goal[K]=float(FMath::Lerp(double(Acting::Samples[Index][K]),double(Acting::Samples[Index+1][K]),Point-int(Point))/120.);
                // Articulation anticipates the stressed vowel. Read about 117 ms
                // ahead so the heavier hand can arrive on the spoken accent.
                if(Shop)
                    for(int Ahead=4;Ahead<=10 && Index+Ahead<Take.First+Take.Count;++Ahead)
                        Anticipate+=Acting::Samples[Index+Ahead][4]/840.f;
                Hit=I;break;
            }
        }
        if(Test && Hit>=0 && Hit!=Face.Last)
            UE_LOG(LogTemp,Display,TEXT("FACE_CUE %s %s parts=%d time=%.3f"),*CurrentCue,Role,Face.Parts.Num(),Local);
        const bool StartLine=Hit>=0 && (Face.Last!=Hit || Face.LastTake!=StartSpeech);
        if(StartLine)
        {
            Face.LastTake=StartSpeech;
            Face.SpeechAt=Sec;
            Face.ReleasedAt=-1.;
        }
        else if(Face.Last>=0 && Hit<0)Face.ReleasedAt=Sec;
        Face.Last=Hit;
        Face.Stress=FMath::Lerp(Face.Stress,Anticipate,1.f-FMath::Exp(-Dt*15.f));
        Face.FollowThrough=FMath::Lerp(Face.FollowThrough,Face.Stress,1.f-FMath::Exp(-Dt*5.6f));
        const float Relax=FMath::Exp(-Dt*24.f);
        Face.Jaw=Hit>=0?Goal[0]:Face.Jaw*Relax;
        Face.Roundness=Hit>=0?Goal[1]:Face.Roundness*Relax;
        Face.Smile=FMath::Lerp(Face.Smile,Goal[2],1.f-FMath::Exp(-Dt*13.f));
        Face.Brow=FMath::Lerp(Face.Brow,Goal[3],1.f-FMath::Exp(-Dt*18.f));
        Face.Accent=FMath::Lerp(Face.Accent,Goal[4],1.f-FMath::Exp(-Dt*17.f));
        Face.Attention=FMath::Lerp(Face.Attention,Hit>=0?1.f:0.f,1.f-FMath::Exp(-Dt*9.f));
        // Event-based, seeded per person. The eye holds a fixation rather
        // than panning continuously while the rest of the head moves.
        if(Face.GazeTimestamp<0. || Sec<Face.GazeTimestamp)
        {
            Face.EyeNoise.Initialize(41389+Id*1927+(Shop?101:0));
            Face.BlinkAt=-1.;Face.NextBlink=Sec+Face.EyeNoise.FRandRange(.42f,4.25f);
            Face.NextLook=Sec;
        }
        Face.GazeTimestamp=Sec;
        // Reset eye contact on a new phrase. A blink is likelier in the
        // pause after speaking than halfway through an emphasized word.
        if(StartLine)
        {
            Face.YawAim=Face.PitchAim=0;
            Face.NextLook=Sec+Face.EyeNoise.FRandRange(.34f,.66f);
        }
        if(Sec==Face.ReleasedAt && Sec-Face.BlinkAt>1.5 && Face.EyeNoise.FRand()<.55f)
            Face.NextBlink=Sec+Face.EyeNoise.FRandRange(.06f,.28f);
        if(Sec>=Face.NextBlink && (Face.Accent<.19f || Sec-Face.NextBlink>.42))
        {
            Face.BlinkAt=Sec;
            const bool Pair=!Face.SecondBlink && Face.Attention<.5f && Face.EyeNoise.FRand()<.095f;
            Face.BlinkSpeed=Face.SecondBlink?1.23f:Face.EyeNoise.FRandRange(.89f,1.25f);
            Face.NextBlink=Sec+(Pair?.31f:Face.EyeNoise.FRandRange(2.12f,6.23f));
            Face.SecondBlink=Pair;
        }
        if(Sec>=Face.NextLook)
        {
            const float Linger=Face.EyeNoise.FRand();
            // Brief nearby glances during gaps, small eye-to-eye shifts when speaking.
            const float Reach=Linger<.17f?.112f:.037f;
            Face.YawAim=Face.EyeNoise.FRandRange(-Reach,Reach);
            Face.PitchAim=Face.EyeNoise.FRandRange(-Reach*.69f,Reach*.23f);
            Face.NextLook=Sec+(Linger<.17f?.28:Face.EyeNoise.FRandRange(.43f,1.56f));
        }
        const float Blink=float(MarketBeat((Sec-Face.BlinkAt)*Face.BlinkSpeed,0.,.065,.096,.219));
        const float Fixation=1.f-.62f*Face.Attention;
        const float Response=1.f-FMath::Exp(-Dt*38.f);
        Face.EyeYaw=FMath::Lerp(Face.EyeYaw,Face.YawAim*Fixation+Face.LeadYaw,Response);
        Face.EyePitch=FMath::Lerp(Face.EyePitch,Face.PitchAim*Fixation+Face.LeadPitch,Response);
        const float EyeX=FMath::Clamp(Face.EyeYaw,-.16f,.16f);
        const float EyeY=FMath::Clamp(Face.EyePitch-.04f*Blink,-.145f,.113f);
        const float Values[]={Face.Jaw,Face.Roundness,Face.Smile,Face.Brow,Blink,EyeX,EyeY,Shop?1.f:0.f,
            Shop?0.f:float(Shore::Bodies[Banks::People[Id].Model].Heading),Shop && Id==4?1.f:0.f,
            Shop?float(Id+1):0.f};
        for(auto& Part:Face.Parts)if(Part.IsValid())Part->SetCustomPrimitiveDataFloatArray(0,MakeArrayView(Values));
    }
