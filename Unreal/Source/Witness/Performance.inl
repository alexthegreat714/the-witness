// Performance data is shared. Each world actor owns a separate set of face controls.
    struct FExpression
    {
        TArray<TWeakObjectPtr<UStaticMeshComponent>> Parts,Grooms,EyeParts,BeardParts;
        float BrowSide=0,LidTone=0,LipSide=0,Thought=0;
        float Articulation=0,CornerLead=0;
        bool LookingAway=false;
        float Stress=0,FollowThrough=0;
        double LastTake=-1,SpeechAt=-1,ReleasedAt=-1;
        double VoiceAt=-1.,VoiceOffset=0.,LastPacket=-1.,PacketAt=-1.;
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
        if(!Shop && Name.Contains(TEXT("_Residents_Skin")))
        {
            Face.BeardParts.Add(C);
            return;
        }
        if(!Name.Contains(Shop?TEXT("_Head_"):TEXT("_Face_")))return;
        auto Words=TArray<FString>();
        Name.ParseIntoArray(Words,TEXT("_"),true);
        if(Words.Num()<4 || Words[3]==TEXT("Cloth"))return;
        if(!Shop && Words[3]==TEXT("Iris"))
        {
            Face.EyeParts.Add(C);
            return;
        }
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
        // Install the same expression surfaces on the pier and in western
        // towns. These people have no voice track and listen on their own clock.
        int Fitted=0;
        auto Dress=[&](const auto& Parts,int Model)
        {
            FExpression Rig;
            for(const auto& Part:Parts)if(Part.IsValid())
                FitFace(Rig,CastChecked<AStaticMeshActor>(Part.Get()),Model,false);
            if(Rig.Parts.Num()==2 && Rig.EyeParts.Num()==1 && Rig.BeardParts.Num()==1)++Fitted;
        };
        for(int I=0;I<PierCount;++I)Dress(Cast[I],I);
        for(int I=0;I<UE_ARRAY_COUNT(West::Actors);++I)Dress(TownParts[I],West::Faces[I]);
        if(Test)UE_LOG(LogTemp,Display,TEXT("FACIAL background=%d/%d"),Fitted,int(PierCount+UE_ARRAY_COUNT(West::Actors)));
        if(Test)UE_LOG(LogTemp,Display,TEXT("FACIAL sections=%d"),Pieces);
        if(Test)UE_LOG(LogTemp,Display,TEXT("FINGER_RIG active=%d/10"),GrippingHands);
        if(Test)UE_LOG(LogTemp,Display,TEXT("MARKET fitted grooms=%d loom=%d"),GroomCount,FabricCount);
        // Bodies are posed in the shader, which leaves no motion vectors. Tell the
        // temporal upscaler, or its anti-flicker pass holds old frames on faces and scarves.
        TSet<UMaterialInterface*> Posed;
        int32 Trimmed=0;
        auto Mark=[&Posed,&Trimmed](const auto& Group)
        {
            for(const auto& Piece:Group)if(Piece.IsValid())
            {
                auto* C=CastChecked<AStaticMeshActor>(Piece.Get())->GetStaticMeshComponent();
                for(auto* Mat:C->GetMaterials())if(Mat)
                {
                    Posed.Add(Mat);
                    Mat->GetMaterial()->bHasPixelAnimation=true;
                    if(auto* Child=::Cast<UMaterialInstance>(Mat))Child->bHasPixelAnimation=true;
                }
                Trimmed+=TrimDetail(C);
                // The distance field only knows the bind pose, and moving it refreshes Lumen's field.
                C->SetAffectDistanceFieldLighting(false);
                C->MarkRenderStateDirty();
            }
        };
        for(const auto& Actor:Merchants)
            for(const auto& Group:Actor.Parts)Mark(Group);
        for(const auto& Group:Cast)Mark(Group);
        for(const auto& Group:Extras)Mark(Group);
        for(const auto& Group:TownParts)Mark(Group);
        int32 Flagged=0;
        for(auto* Mat:Posed)Flagged+=Mat->HasPixelAnimation();
        UE_LOG(LogTemp,Display,TEXT("MARKET posed materials %d of %d, trimmed %d"),Flagged,Posed.Num(),Trimmed);
#if WITH_EDITOR
        // The uncooked game loads the face and costume materials on demand.
        // Complete their first compilation before showing the player the market.
        if(!IsRunningCommandlet() && !GIsEditor && TableCam.IsValid())
        {
            // Hidden and freshly swapped meshes may not have scene proxies yet.
            // Resident eyes and faces are separate meshes. They must both
            // have their vertex deformation shader on the first visible frame.
            TSet<UMaterialInterface*> Required;
            TSet<UStaticMeshComponent*> Components;
            auto Gather=[&](const auto& Group)
            {
                for(const auto& Piece:Group)if(Piece.IsValid())
                {
                    auto* C=CastChecked<AStaticMeshActor>(Piece.Get())->GetStaticMeshComponent();
                    if(auto* Mat=C->GetMaterial(0))
                    {
                        Required.Add(Mat);
                        Components.Add(C);
                    }
                }
            };
            for(const auto& Actor:Merchants)
                for(const auto& Group:Actor.Parts)Gather(Group);
            for(const auto& Group:Cast)Gather(Group);
            for(const auto& Group:Extras)Gather(Group);
            for(const auto& Group:TownParts)Gather(Group);
            int32 Warmed=0;
            {
                FMaterialUpdateContext Context(FMaterialUpdateContext::EOptions::SyncWithRenderingThread);
                for(auto* Mat:Required)
                {
                    auto* Resource=Mat->GetMaterialResource(TableCam->GetWorld()->GetFeatureLevel());
                    if(!Resource)continue;
                    Resource->FinishCacheShaders();
                    Context.AddMaterialInterface(Mat);
                    if(!Mat->IsComplete() || Mat->IsCompiling() || !Resource->GetGameThreadShaderMap())
                    {
                        Mat->CacheShaders(EMaterialShaderPrecompileMode::Synchronous);
                        ++Warmed;
                    }
                    Resource->FinishCompilation();
                }
            }
            for(auto* Component:Components)Component->MarkRenderStateDirty();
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
    // Facial beats share the dialogue clock with the voice. Preserve the
    // consonant closures in the baked track and let the slower expression
    // carry through silences, overlapping the next actor's reply.
    struct FFaceNotes
    {
        float Side,RestBrow,RestLip,Narrow,Energy,Gaze;
    };
    static FFaceNotes FaceNotes(const TCHAR* Role,int Id)
    {
        struct FRoleNotes { const TCHAR* Name; FFaceNotes Notes; };
        static constexpr FRoleNotes CastNotes[]={
            {TEXT("Miriam"), { .83f, .08f, .07f,.042f,.84f,.71f}},
            {TEXT("Widow"),  {-.74f, .14f,-.06f,.064f,.92f,1.14f}},
            {TEXT("Salter"), {1.f,  -.04f, .08f,.10f,1.06f,.88f}},
            {TEXT("Cook"),   {-.87f, .04f, .12f,.072f,1.f,.97f}},
            {TEXT("Clerk"),  {-.66f,-.07f,-.04f,.086f,.77f,1.23f}},
            {TEXT("Hanan"),  { .64f,-.07f,-.05f,.102f,.74f,.82f}},
            {TEXT("Eleazar"),{-.88f,-.04f, .03f,.045f,1.08f,1.16f}},
            {TEXT("Wounded"),{ .43f, .10f,-.12f,.18f,.58f,.61f}},
            {TEXT("Tamar"),  { .96f, .12f, .09f,.024f,1.11f,1.13f}},
            {TEXT("Captain"),{-.71f,-.12f,-.09f,.13f,.76f,.64f}},
            {TEXT("Menahem"),{ .79f,-.13f,-.07f,.124f,.76f,.83f}},
            {TEXT("Simon"),  { .92f, .02f, .04f,.088f,.93f,.96f}}
        };
        for(const auto& Entry:CastNotes)
            if(!FCString::Strcmp(Role,Entry.Name))return Entry.Notes;
        return {Id%2?.77f:-.63f,.03f*(Id%5-2),.032f*(Id%4-1),.035f+.013f*(Id%6),.9f,1.f};
    }
    struct FFaceBeat
    {
        float Brow=0,Smile=0,Side=0,Squint=0,Corner=0,Look=0,Down=0;
    };
    static FFaceBeat ReadLine(const FFaceNotes& Notes,const TCHAR* Key,const TCHAR* Role,float U,float Accent)
    {
        // One thought per phrase. The eye leads the weighed goods, the
        // clerk checks the street, and the widow looks up to ask a favour.
        const float First=float(MarketBeat(U,.015,.14,.21,.43));
        const float Pivot=float(MarketBeat(U,.28,.46,.56,.74));
        const float Last=float(MarketBeat(U,.58,.76,.91,1.06));
        auto Is=[&](const TCHAR* A){return FCString::Strcmp(Key,A)==0;};
        FFaceBeat B;
        B.Side=.08f*First+.15f*Accent-.09f*Last;
        B.Corner=.056f*Pivot+.035f*Accent;
        // Timing follows each recorded line. A glance lands before the
        // emphasis, the eyelids and brow change more slowly, then release.
        auto Pulse=[U](double A,double B1,double C,double D){return float(MarketBeat(U,A,B1,C,D));};
        if(Is(TEXT("Widow1")))
        {
            const float Copper=Pulse(.18,.207,.33,.357);
            const float Appeal=Pulse(.34,.47,.61,.77);
            B.Look=.072f*Copper;B.Down=-.128f*Copper;
            B.Brow=-.17f*First+.28f*Appeal-.19f*Last;
            B.Side+=.18f*Appeal;B.Smile=-.13f*First+.16f*Last;
            B.Squint=.084f*Last;
        }
        else if(Is(TEXT("Widow2")))
        {
            B.Look=.055f*First;B.Down=-.106f*First;
            B.Brow=.20f*Last-.12f*Pivot; B.Smile=-.12f*Pivot+.07f*Last;
            B.Side+=.13f*Last;B.Squint=.069f*Pivot;
        }
        else if(Is(TEXT("Salt2")))
        {
            const float Offer=Pulse(.58,.69,.84,1.);
            B.Look=-.059f*Pulse(.12,.16,.21,.25);
            B.Down=-.105f*Pulse(.12,.16,.24,.28);
            B.Brow=-.22f*Pivot+.24f*Offer;B.Side+=.20f*Offer;
            B.Corner+=.107f*Pivot;B.Smile=.18f*Pivot-.11f*Offer;
            B.Squint=.108f*Pivot;
        }
        else if(Is(TEXT("Salt1")) || Is(TEXT("Salt3")))
        {
            B.Brow=.15f*First-.18f*Pivot;
            B.Corner+=.10f*Last;B.Side+=.13f*Pivot;
            B.Squint=.076f*Pivot;B.Look=-.105f*Pulse(.36,.389,.51,.542);
            B.Smile=Is(TEXT("Salt3"))?-.13f*Last:.18f*Last;
        }
        else if(Is(TEXT("Clerk")) || Is(TEXT("Compare")) || Is(TEXT("Toll")))
        {
            const bool Warning=Is(TEXT("Clerk"));
            const float Street=Pulse(.467,.496,.59,.62);
            B.Look=Warning?.143f*Street:-.04f*Pivot;
            B.Down=Warning?-.082f*Pulse(.14,.17,.30,.33):-.11f*First;
            B.Brow=.16f*First-.14f*Last+.14f*Street;B.Smile=-.10f*Pivot;
            B.Side+=.10f*First;B.Squint=.082f*Last;
        }
        else if(Is(TEXT("Catfish")))
        {
            const float Fish=Pulse(.105,.14,.255,.29);
            const float Bread=Pulse(.49,.61,.72,.92);
            B.Down=-.114f*Fish;B.Look=.08f*Fish;
            B.Brow=-.17f*First+.23f*Bread;B.Side+=.185f*Bread;
            B.Smile=.157f*Last;B.Corner+=.103f*Last;B.Squint=.089f*Last;
        }
        else if(Is(TEXT("Mullet")) || Is(TEXT("Price")) || Is(TEXT("Weight")))
        {
            B.Down=-.095f*First;B.Brow=.22f*Pivot;B.Side+=.14f*Pivot;
            B.Smile=.16f*Last;B.Corner+=.08f*Last;B.Squint=.06f*Last;
        }
        else if(Is(TEXT("Scene25")))
        {
            const bool Child=!FCString::Strcmp(Role,TEXT("Tamar"));
            const bool Brother=!FCString::Strcmp(Role,TEXT("Eleazar"));
            B.Brow=Child?.27f*Last:Brother?-.27f*First:.15f*Pivot;
            B.Smile=Child?-.18f*Pivot:-.12f*Last;
            B.Down=Child?.076f*Pivot:Brother?0.f:-.10f*First;
            B.Look=.091f*Pulse(.31,.37,.53,.59);
            B.Side+=.13f*Last;B.Squint=Brother?.086f*Last:.047f*Pivot;
        }
        else if(Is(TEXT("Secret")) || Is(TEXT("Scene10")) || Is(TEXT("Reply24_1")))
        {
            B.Brow=.11f*First-.16f*Last;B.Down=-.096f*Last;
            B.Look=.073f*Pivot;B.Smile=-.085f*Last;B.Squint=.056f*Pivot;
        }
        else
        {
            B.Brow=.086f*First-.078f*Pivot;B.Down=-.039f*Pivot;
            B.Side+=.086f*Last; B.Squint=.038f*Last;
        }
        B.Side*=Notes.Side;B.Corner*=Notes.Side;B.Look*=Notes.Side;
        return B;
    }
    void DriveFace(FExpression& Face,int Id,const TCHAR* Role,double Sec,float Dt,bool Shop)
    {
        if(!Face.Parts.Num())return;
        const double Elapsed=Sec-StartSpeech;
        // Audio playback percentage arrives in packets. Correct the offset
        // of a continuous clock instead of holding and jumping between them.
        if(Face.VoiceAt!=StartSpeech || Sec<Face.GazeTimestamp)
        {
            Face.VoiceAt=StartSpeech;Face.VoiceOffset=0.;Face.LastPacket=-1.;
        }
        if(Sync.IsValid() && Sync->Position>=0.f && double(Sync->Position)>Face.LastPacket)
        {
            Face.LastPacket=Sync->Position;Face.PacketAt=Sec;
        }
        const double Error=Face.LastPacket-(Face.PacketAt-StartSpeech);
        const double TargetOffset=Face.LastPacket>=0. && Sec-Face.PacketAt<.115 && FMath::Abs(Error)<.25?Error:0.;
        const double Limit=.18*double(Dt);
        Face.VoiceOffset+=FMath::Clamp((TargetOffset-Face.VoiceOffset)*(1.-FMath::Exp(-9.*Dt)),-Limit,Limit);
        const double Local=Elapsed+Face.VoiceOffset;
        float Goal[5]={};
        float Anticipate=0,Progress=0,Listen=0,Shape=0,Uneven=0;
        const FFaceNotes Notes=FaceNotes(Role,Id);
        int Hit=-1;
        if(PlayingTake>=0 && *Role)
        {
            for(int I=PlayingTake;I<UE_ARRAY_COUNT(Acting::Takes);I++)
            {
                const auto& Take=Acting::Takes[I];
                if(CurrentCue!=Take.Key)break;
                const double Point=(Local-Take.Start)*60.;
                if(Point<0 || Point>=Take.Count-1)continue;
                if(FCString::Strcmp(Take.Actor,Role)!=0)
                {
                    // Family members in an exchange absorb each line in turn.
                    // A random passer-by should not react to the conversation.
                    const bool Shared=Shop?Id==0 && (CurrentCue.StartsWith(TEXT("Widow")) ||
                        CurrentCue.StartsWith(TEXT("Salt")) || CurrentCue==TEXT("Catfish")):
                        CurrentCue==TEXT("Scene25")?(Id==0 || Id==2 || Id==6 || Id==10):
                        CurrentCue==TEXT("Scene7")?(Id==0 || Id==9 || Id==10):
                        Fisher.Offshore() && (Id==2 || Id==6);
                    if(Shared)
                    {
                        const double Delay=.14+.043*(Id%5);
                        const double Seconds=Point/60.;
                        const double ThoughtAt=(Take.Count-1)/60.*(.65+.026*(Id%5));
                        Listen=float(MarketBeat(Seconds,Delay,Delay+.22,Delay+.4,Delay+.97));
                        if(ThoughtAt>Delay+.97)
                            Listen+=.53f*float(MarketBeat(Seconds,ThoughtAt-.16,ThoughtAt+.07,ThoughtAt+.18,ThoughtAt+.58));
                    }
                    continue;
                }
                Progress=float(Point/(Take.Count-1));
                const int Index=Take.First+int(Point);
                auto Sample=[&](int Channel,int Delta)
                {
                    const int A=FMath::Clamp(Index+Delta,Take.First,Take.First+Take.Count-1);
                    const int B=FMath::Clamp(Index+Delta+1,Take.First,Take.First+Take.Count-1);
                    return float(FMath::Lerp(double(Acting::Samples[A][Channel]),
                                    double(Acting::Samples[B][Channel]),Point-int(Point))/120.);
                };
                for(int K=0;K<5;K++)Goal[K]=Sample(K,0);
                // The jaw carries weight through neighboring vowels. Sample
                // in voice time so the degree of smoothing is independent of
                // frame rate. Keep the exact closures of m, p and b.
                const float Open=Goal[0];
                const float Seal=1.f-float(MarketEase(Open,.012,.125));
                const float Sweep=.28f*Open+.23f*Sample(0,-1)+.20f*Sample(0,1)
                    +.11f*Sample(0,-2)+.10f*Sample(0,2)+.04f*(Sample(0,-3)+Sample(0,3));
                const float Force=.81f+.135f*Notes.Energy+.096f*Goal[4];
                Goal[0]=FMath::Lerp(Sweep,Open,Seal)*Force*(1.f-.147f*Sweep);
                // More mobile lips lead the mandible. The dominant corner
                // prepares the next vowel, the opposite one follows a little
                // later. Read both sides of this take, never another voice.
                const float AheadLip=.47f*Sample(1,1)+.34f*Sample(1,2)+.19f*Sample(1,3);
                const float BehindLip=.42f*Sample(1,-1)+.34f*Sample(1,-2)+.24f*Sample(1,-3);
                const float ShapeNow=.43f*Goal[1]+.44f*AheadLip+.13f*BehindLip;
                const float LipStretch=FMath::Max(0.f,-ShapeNow);
                const float Gather=FMath::Max(0.f,ShapeNow);
                const float Press=Seal*float(MarketEase(Sweep,.014,.105));
                Goal[1]=FMath::Clamp(ShapeNow*(1.f+.27f*LipStretch-.71f*Seal),-.50f,1.f);
                Goal[2]*=1.f-.34f*Goal[0]-.22f*FMath::Max(Goal[1],0.f);
                // Keep the fleeting stretch of an 'ee' separate from a
                // genuine smile. Release the corners as the lips meet.
                Shape=Notes.Energy*((.17f*LipStretch-.062f*Gather)*(1.f-Seal)
                    +.047f*Goal[0]-.038f*Press);
                Uneven=Notes.Side*FMath::Clamp((BehindLip-AheadLip)*.068f
                    +.036f*(Sample(0,2)-Sample(0,-2))+.035f*LipStretch-.021f*Press,-.073f,.073f);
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
        const FFaceBeat Beat=Hit<0?FFaceBeat{}:ReadLine(Notes,Acting::Takes[Hit].Key,Role,Progress,Goal[4]);
        const float Reflect=Face.ReleasedAt<0.?0.f:float(MarketBeat(Sec-Face.ReleasedAt,.09,.33,.56,1.34));
        const float Idle=1.f-Face.Attention;
        const float Hear=Listen+.54f*Reflect;
        Face.Thought=FMath::Lerp(Face.Thought,Hear,1.f-FMath::Exp(-Dt*8.f));
        const float ResponseBrow=Notes.RestBrow+.20f*Hear-.047f*float(Face.LookingAway);
        // One gentle compression on release. No looping idle chatter.
        const float Settle=Face.ReleasedAt<0.?0.f:float(MarketBeat(Sec-Face.ReleasedAt,.015,.112,.161,.38));
        const float LipBias=Notes.RestLip*(1.f+Hear)+.04f*Notes.Side*Hear;
        const float SmileAim=Goal[2]*Notes.Energy+Beat.Smile+LipBias*(.38f+.62f*Idle);
        const float BrowAim=Goal[3]*Notes.Energy+Beat.Brow+ResponseBrow*(.54f+.46f*Idle);
        const float Narrow=Notes.Narrow+Beat.Squint+.11f*FMath::Max(0.f,SmileAim)
            +.043f*Goal[4]-.084f*FMath::Max(0.f,BrowAim);
        const float Side=Beat.Side+Notes.Side*(.026f+.12f*Hear+.058f*float(Face.LookingAway));
        const float Corner=Beat.Corner+Notes.Side*(.022f+.046f*Hear-.029f*Settle);
        Face.BrowSide=FMath::Lerp(Face.BrowSide,FMath::Clamp(Side,-.28f,.28f),1.f-FMath::Exp(-Dt*11.f));
        Face.LidTone=FMath::Lerp(Face.LidTone,FMath::Clamp(Narrow,0.f,.22f),1.f-FMath::Exp(-Dt*12.f));
        Face.LipSide=FMath::Lerp(Face.LipSide,FMath::Clamp(Corner,-.17f,.17f),1.f-FMath::Exp(-Dt*9.f));
        // Faster response than the cheeks and expression. Let a stopped or
        // interrupted phrase settle through the same path as a normal pause.
        Face.Articulation=FMath::Lerp(Face.Articulation,Shape-.048f*Settle,1.f-FMath::Exp(-Dt*27.f));
        Face.CornerLead=FMath::Lerp(Face.CornerLead,Uneven,1.f-FMath::Exp(-Dt*23.f));
        Face.Jaw=Hit>=0?Goal[0]:Face.Jaw*Relax;
        Face.Roundness=Hit>=0?Goal[1]:Face.Roundness*Relax;
        Face.Smile=FMath::Lerp(Face.Smile,FMath::Clamp(SmileAim,-.53f,.66f),1.f-FMath::Exp(-Dt*(Hit<0?4.2f:10.f)));
        Face.Brow=FMath::Lerp(Face.Brow,FMath::Clamp(BrowAim,-.65f,.97f),1.f-FMath::Exp(-Dt*(Hit<0?5.4f:14.f)));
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
            Face.LookingAway=false;Face.YawAim=Face.PitchAim=0;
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
            // A short look to hands or goods returns to the other person's
            // eyes. Vary how long they hold the answer before looking away.
            Face.LookingAway=!Face.LookingAway && Face.Attention<.18f &&
                Face.Thought<.09f && Face.EyeNoise.FRand()<.22f*Notes.Gaze;
            const float Range=Face.LookingAway?.116f:.034f;
            Face.YawAim=Face.EyeNoise.FRandRange(-Range,Range);
            Face.PitchAim=Face.LookingAway?Face.EyeNoise.FRandRange(-.11f,-.053f):Face.EyeNoise.FRandRange(-.023f,.017f);
            Face.NextLook=Sec+(Face.LookingAway?Face.EyeNoise.FRandRange(.25f,.6f):
                Face.EyeNoise.FRandRange(.44f,1.56f)/Notes.Gaze);
        }
        const float Blink=float(MarketBeat((Sec-Face.BlinkAt)*Face.BlinkSpeed,0.,.065,.096,.219));
        const float Fixation=1.f-.62f*Face.Attention;
        const float Response=1.f-FMath::Exp(-Dt*38.f);
        Face.EyeYaw=FMath::Lerp(Face.EyeYaw,Face.YawAim*Fixation+Face.LeadYaw+Beat.Look,Response);
        Face.EyePitch=FMath::Lerp(Face.EyePitch,Face.PitchAim*Fixation+Face.LeadPitch+Beat.Down-.045f*Listen,Response);
        const float EyeX=FMath::Clamp(Face.EyeYaw,-.16f,.16f);
        const float EyeY=FMath::Clamp(Face.EyePitch-.04f*Blink,-.145f,.113f);
        const float Pull=FMath::Clamp(Face.Smile+Face.Articulation,-.53f,.66f);
        const float LipOffset=FMath::Clamp(Face.LipSide+Face.CornerLead,-.17f,.17f);
        const float Values[]={Face.Jaw,Face.Roundness,Pull,Face.Brow,Blink,EyeX,EyeY,Shop?1.f:0.f,
            Shop?0.f:float(Shore::Bodies[Banks::People[Id].Model].Heading),Shop && Id==4?1.f:0.f,
            Shop?float(Id+1):0.f,Face.BrowSide,Face.LidTone,LipOffset};
        // The resident's iris stays in its original mesh. Sync its gaze
        // without touching the footfall data or shared head transform.
        const float EyeData[]={Blink,EyeX,EyeY,1.f};
        for(auto& Part:Face.EyeParts)if(Part.IsValid())Part->SetCustomPrimitiveDataFloatArray(4,MakeArrayView(EyeData));
        for(auto& Part:Face.BeardParts)if(Part.IsValid())Part->SetCustomPrimitiveDataFloatArray(0,MakeArrayView(Values,3));
        for(auto& Part:Face.Parts)if(Part.IsValid())Part->SetCustomPrimitiveDataFloatArray(0,MakeArrayView(Values));
    }
