// The pawn's eye remains the origin for every mission and line-of-sight test.
// Only the rendered camera retreats. No mission ever receives a through-wall view.
void ALakeWalker::EndPlay(const EEndPlayReason::Type Reason)
{
    if(Traveller && Traveller->Actor.IsValid())Traveller->Actor->Destroy();
    Traveller.Reset();
    Super::EndPlay(Reason);
}
void ALakeWalker::Ride(float Dt)
{
    ATownDay* Day=nullptr;
    for(TActorIterator<ATownDay> It(GetWorld());It;++It)if(It->bAfter&&!It->IsActorBeingDestroyed()){Day=*It;break;}
    auto* PC=Cast<APlayerController>(GetController());
    if(!Day||!PC||bSeated||bSwims||Day->Occupied())
    {
        if(Mount&&Mount->Root.IsValid())Mount->Root->SetVisibility(false,true);
        bRiding=false;return;
    }
    if(!Mount||!Mount->Root.IsValid())
    {
        Mount=MakeShared<FLakeHorse>();
        LakeSteed(*Mount,Day,true);
        Mount->Root->SetWorldLocationAndRotation(Day->Spot({-24,22}),FRotator(0,145,0));
    }
    auto* R=Mount->Root.Get();
    if(!R)return;
    R->SetVisibility(true,true);
    const auto Here=GetActorLocation();
    const bool Near=FVector::DistSquared(Here,R->GetComponentLocation())<FMath::Square(242.)&&
        !GetWorld()->LineTraceTestByChannel(Here,R->GetComponentLocation()+FVector(0,0,88),ECC_Pawn,FCollisionQueryParams(NAME_None,false,this));
    const bool Test=FParse::Param(FCommandLine::Get(),TEXT("LakeRide"))&&FApp::CanEverRender();
    if((PC->WasInputKeyJustPressed(EKeys::R)||(Test&&!bRiding&&GetWorld()->TimeSeconds>1))&&
        (bRiding||Near||Test)&&!bIsCrouched&&GetCharacterMovement()->IsMovingOnGround())
    {
        if(bRiding)
        {
            for(float Side:{1.f,-1.f})
            {
                const FVector Other=Here+R->GetRightVector()*Side*99;
                FHitResult Hit;
                if(!GetWorld()->LineTraceSingleByChannel(Hit,Other,Other-FVector(0,0,128),ECC_Pawn,FCollisionQueryParams(NAME_None,false,this))||
                    Hit.ImpactNormal.Z<.75||Hit.ImpactPoint.Z<-20)continue;
                if(TeleportTo(Hit.ImpactPoint+FVector(0,0,90),GetActorRotation())){bRiding=false;break;}
            }
        }
        else{bRiding=true;BodyYaw=GetControlRotation().Yaw;}
        UE_LOG(LogTemp,Display,TEXT("LAKE mounted %d"),int(bRiding));
    }
    Mount->Pace=bRiding?GetVelocity().Size2D():0;
    if(bRiding)
    {
        if(Mount->Pace>8)BodyYaw=FMath::FixedTurn(BodyYaw,GetVelocity().Rotation().Yaw,Dt*125.f);
        R->SetWorldLocationAndRotation(Here-FVector(0,0,88),FRotator(0,BodyYaw,0));
    }
    if(FVector::DistSquared(Here,R->GetComponentLocation())<FMath::Square(6000.))
        Mount->Gait(Dt,GetWorld()->GetTimeSeconds(),.80f);
    if((Near||bRiding)&&NoticeLeft<=0){Notice=bRiding?TEXT("R   Dismount"):TEXT("R   Ride");NoticeLeft=.3f;}
}
bool ALakeWalker::Sheltered() const
{
    if(!bIsCrouched)return false;
    const FVector P=GetActorLocation();
    FCollisionQueryParams Params(SCENE_QUERY_STAT(WitnessWall),false,this);
    for(int32 I=0;I<8;++I)
        if(GetWorld()->LineTraceTestByChannel(P,P+FRotator(0,I*45,0).Vector()*80,ECC_Visibility,Params))return true;
    return false;
}
void ALakeWalker::Follow(float Dt)
{
    if(!bShoulder||bSeated||bSwims||Standing||!GetActorEnableCollision())
    {
        if(Traveller)Traveller->Hide(true);
        return;
    }
    if(!bMade)
    {
        bMade=true; BodyYaw=GetControlRotation().Yaw;
        Traveller=MakeShared<FLakePerson>();
        if(!Traveller->Make(GetWorld(),TEXT("Clerk"),TEXT("Eliab"),false,
            {TEXT("Kneel"),TEXT("Run"),TEXT("Carry"),TEXT("Hold"),TEXT("Ride")}))
        {
            if(Traveller->Actor.IsValid())Traveller->Actor->Destroy();
            Traveller.Reset();return;
        }
        Traveller->Actor->Tags.AddUnique(TEXT("LakePlayer"));
        UE_LOG(LogTemp,Display,TEXT("LAKE shoulder traveller ready"));
    }
    if(!Traveller||!Traveller->Body.IsValid())return;
    if(bRiding&&Mount&&Mount->Root.IsValid())
    {
        Traveller->bLaden=false;Traveller->Act(TEXT("Ride"));
        const float Rise=FMath::Abs(FMath::Sin(Mount->Stride))*FMath::Clamp(Mount->Pace/180.f,0.f,1.f);
        Traveller->Stand(Mount->Root->GetComponentTransform().TransformPosition(FVector(-4,0,24+Rise*2.f)),BodyYaw);
        return;
    }
    const FVector V=GetVelocity();
    const float Speed=V.Size2D();
    const float Turn=Speed>8?V.Rotation().Yaw:GetControlRotation().Yaw;
    const float Left=FMath::FindDeltaAngleDegrees(BodyYaw,Turn);
    if(Speed>8 || FMath::Abs(Left)>55)
        BodyYaw=FMath::FixedTurn(BodyYaw,Turn,Dt*(Speed>8?410.f:145.f));
    Traveller->bLaden=Burden<.89f;
    const bool Running=Speed>310&&!Traveller->bLaden;
    Traveller->Act(Speed>8?(Running?TEXT("Run"):TEXT("Walk")):bIsCrouched?TEXT("Kneel"):TEXT("Idle"));
    Traveller->Body->SetPlayRate(Speed>8?FMath::Clamp(Speed/(Running?460.f:158.f),.66f,1.55f):1.f);
    const FQuat Bend(FRotator(bIsCrouched&&Speed>8?-16:0,BodyYaw,0));
    Traveller->Stand(GetActorLocation()-FVector(0,0,GetCapsuleComponent()->GetScaledCapsuleHalfHeight()),
        BodyYaw,Bend*FRotator(0,BodyYaw,0).Quaternion().Inverse());
}
void ALakeWalker::CalcCamera(float Dt,FMinimalViewInfo& View)
{
    Eye->GetCameraView(Dt,View);
    if(bNatural)
    {
        auto& PP=View.PostProcessSettings;
        View.PostProcessBlendWeight=1;
        PP.bOverride_ColorSaturation=true; PP.ColorSaturation=FVector4(1,1,1,.93);
        PP.bOverride_AmbientOcclusionIntensity=true; PP.AmbientOcclusionIntensity=.82f;
        PP.bOverride_AmbientOcclusionRadius=true; PP.AmbientOcclusionRadius=64;
        PP.bOverride_BloomIntensity=true;PP.BloomIntensity=.23f;
        PP.bOverride_MotionBlurAmount=true;PP.MotionBlurAmount=.13f;
        PP.bOverride_VignetteIntensity=true;PP.VignetteIntensity=.22f;
        PP.bOverride_FilmShoulder=true;PP.FilmShoulder=.31f;
    }
    if(!Traveller)return;
    // Constrained views (rowing, swimming, bed and dialogue close-ups) use eye level.
    const bool Behind=bShoulder&&!bSeated&&!bSwims&&!Standing&&GetActorEnableCollision();
    const FVector Start=View.Location+FVector(0,0,bRiding?39:0);
    const FVector Arm=View.Rotation.RotateVector(bRiding?FVector(-370,44,41):FVector(-290,49,29));
    FHitResult Hit;
    FCollisionQueryParams Q(SCENE_QUERY_STAT(WitnessShoulder),false,this);
    if(Traveller->Actor.IsValid())Q.AddIgnoredActor(Traveller->Actor.Get());
    float Clear=Behind?1.f:0.f;
    if(Behind&&GetWorld()->SweepSingleByChannel(Hit,Start,Start+Arm,FQuat::Identity,ECC_Camera,FCollisionShape::MakeSphere(13),Q))
        Clear=FMath::Max(0.f,Hit.Time-.015f);
    Reach=Clear<Reach?Clear:FMath::FInterpTo(Reach,Clear,Dt,8.f);
    Traveller->Hide(Reach<.31f||!Behind);
    View.Location=Start+Arm*Reach;
    View.FOV=FMath::Lerp(View.FOV,72.f,Reach);
}

// Use the authored trees, stones and reed beds as seed points. Draw only where
// the collision surface is below the anchor and the slope can support roots.
void ALakeWalker::DressShore()
{
    if(!TActorIterator<AExponentialHeightFog>(GetWorld()))
    {
        auto* Fog=GetWorld()->SpawnActor<AExponentialHeightFog>()->GetComponent();
        Fog->SetMobility(EComponentMobility::Movable);
        Fog->SetFogDensity(.0095f);Fog->SetFogHeightFalloff(.17f);
        Fog->SetStartDistance(1900);Fog->SetFogMaxOpacity(.40f);
        Fog->SetFogInscatteringColor(FLinearColor(.31f,.41f,.51f));
        Fog->SetDirectionalInscatteringColor(FLinearColor(.49f,.38f,.23f));
    }
    if(!TActorIterator<AVolumetricCloud>(GetWorld()))
    if(auto* Material=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/FirstCatch/Sky/Surfaces/M_Cumulus.M_Cumulus")))
    {
        auto* Cloud=GetWorld()->SpawnActor<AVolumetricCloud>()->FindComponentByClass<UVolumetricCloudComponent>();
        Cloud->SetMobility(EComponentMobility::Movable);
        Cloud->SetMaterial(UMaterialInstanceDynamic::Create(Material,Cloud));
        Cloud->SetLayerBottomAltitude(.66f);Cloud->SetLayerHeight(2.5f);
        Cloud->SetTracingStartMaxDistance(48);Cloud->SetTracingMaxDistance(16);
        Cloud->SetViewSampleCountScale(1.5f);Cloud->SetShadowViewSampleCountScale(.75f);
    }
    FRandomStream Seed(27733);
    TMap<FString,TArray<FTransform>> Beds;
    const FVector2D Centre=ALakeMission::Town(0,0);
    int32 Count=0;
    for(TActorIterator<ALakeTown> It(GetWorld());It;++It)
    {
        TInlineComponentArray<UInstancedStaticMeshComponent*> Parts(*It);
        for(auto* Part:Parts)
        {
            if(!Part->GetStaticMesh())continue;
            const FString Kind=Part->GetStaticMesh()->GetName();
            const bool Wet=Kind.StartsWith(TEXT("SM_Reeds"));
            const bool Stall=Kind==TEXT("SM_Stall");
            const bool Masonry=Kind.StartsWith(TEXT("SM_WallCourt"))||Kind.StartsWith(TEXT("SM_FieldWall"));
            if(Stall||Masonry)
            {
                for(int32 I=0;I<Part->GetInstanceCount();++I)
                {
                    FTransform Site;if(!Part->GetInstanceTransform(I,Site,true))continue;
                    if(FVector2D::DistSquared(Centre,FVector2D(Site.GetLocation()))>FMath::Square(18000.))continue;
                    if(!Stall&&Seed.FRand()>.32f)continue;
                    const float Side=Seed.FRand()>.5f?1.f:-1.f;
                    const FVector Edge=Site.TransformPosition(Stall?FVector(Side*158,26,0):FVector(34,Side*56,0));
                    for(int32 N=0;N<(Stall?10:4);++N)
                    {
                        const FVector Foot=N==0?Edge:Edge+FVector(Seed.FRandRange(-65,65),Seed.FRandRange(-55,55),0);
                        FHitResult Soil;
                        if(!GetWorld()->LineTraceSingleByChannel(Soil,Foot+FVector(0,0,71),Foot-FVector(0,0,110),ECC_Pawn)||
                            Soil.ImpactNormal.Z<.81||Soil.ImpactPoint.Z>Foot.Z+27)continue;
                        const float Size=N==0?.91f:Seed.FRandRange(.30f,.66f);
                        const TCHAR* Piece=N==0&&Stall?(I%3==0?TEXT("Sacks"):I%3==1?TEXT("JarDark"):TEXT("BasketEmpty")):
                            N==1?TEXT("Shrub"):N%3==0?TEXT("Gravel2"):N%2==0?TEXT("GrassDry1"):TEXT("GrassMixed0");
                        Beds.FindOrAdd(Piece).Emplace(FRotator(0,Seed.FRandRange(0,360),0),Soil.ImpactPoint-FVector(0,0,2),FVector(Size));
                        ++Count;
                    }
                }
            }
            const bool TallPlant=Kind.StartsWith(TEXT("SM_Olive"))||Kind.StartsWith(TEXT("SM_Fig"))||Kind.StartsWith(TEXT("SM_Palm"));
            if(!Wet&&!TallPlant&&!Kind.StartsWith(TEXT("SM_BigRock"))&&!Kind.StartsWith(TEXT("SM_FieldStone")))continue;
            for(int32 I=0;I<Part->GetInstanceCount()&&Count<1800;++I)
            {
                FTransform Anchor;if(!Part->GetInstanceTransform(I,Anchor,true))continue;
                const FVector A=Anchor.GetLocation();
                if(FVector2D::DistSquared(Centre,FVector2D(A))>FMath::Square(30000.))continue;
                const float Angle=Seed.FRandRange(0,360);
                const int32 Clump=Seed.RandRange(3,8);
                for(int32 J=0;J<Clump;++J)
                {
                    FVector P=A+FRotator(0,Angle+Seed.FRandRange(-75,75),0).Vector()*Seed.FRandRange(37,TallPlant?195:116);
                    FHitResult Hit;
                    if(!GetWorld()->LineTraceSingleByChannel(Hit,P+FVector(0,0,110),P-FVector(0,0,175),ECC_WorldStatic) ||
                        Hit.ImpactNormal.Z<.76||Hit.ImpactPoint.Z>A.Z+26||Hit.ImpactPoint.Z< -8)continue;
                    const bool Stone=J%4==0;
                    const TCHAR* Name=Stone?(J?TEXT("Gravel1"):TEXT("Gravel0")):
                        Wet?TEXT("GrassGreen0"):J==1?TEXT("Weeds"):TallPlant?TEXT("GrassMixed1"):TEXT("GrassDry0");
                    const float Scale=Seed.FRandRange(.36f,.82f);
                    Beds.FindOrAdd(Name).Emplace(FRotator(0,Seed.FRandRange(0,360),0),Hit.ImpactPoint-FVector(0,0,Stone?0:2),FVector(Scale,Scale,Scale*Seed.FRandRange(.72f,1.27f)));
                    ++Count;
                }
            }
        }
    }
    // The upper, landward lip of the fish market. Keep the trade fronts and
    // gangways clear. Bark and foliage must receive exactly the same transform.
    const auto Plant=[&](double X,double Y,const FString& Variety,float Yaw,float Size)
    {
        FHitResult Hit;
        if(!GetWorld()->LineTraceSingleByChannel(Hit,FVector(X,Y,1800),FVector(X,Y,0),ECC_Pawn)||
            Hit.ImpactPoint.Z>900||Hit.ImpactNormal.Z<.8f)return;
        const FTransform Tr(FRotator(0,Yaw,0),Hit.ImpactPoint-FVector(0,0,7),FVector(Size));
        for(const auto* Suffix:{TEXT("Bark"),TEXT("Leaf")})Beds.FindOrAdd(TEXT("Tree/")+Variety+Suffix).Add(Tr);
        for(int32 I=0;I<17;++I)
        {
            const FVector P=Tr.TransformPosition(FVector(Seed.FRandRange(-159,181),Seed.FRandRange(-114,96),0));
            FHitResult Soil;
            if(!GetWorld()->LineTraceSingleByChannel(Soil,P+FVector(0,0,112),P-FVector(0,0,120),ECC_Pawn))continue;
            Beds.FindOrAdd(I<3?TEXT("Shrub"):I%2?TEXT("GrassMixed1"):TEXT("GrassGreen1")).Emplace(
                FRotator(0,Seed.FRandRange(0,360),0),Soil.ImpactPoint-FVector(0,0,3),FVector(Seed.FRandRange(.51f,.89f)));
        }
    };
    Plant(102425,59788,TEXT("Quay"),119,.50f);
    Plant(103343,59393,TEXT("Netshade"),238,.96f);
    Plant(104450,58506,TEXT("Courtyard"),17,.90f);
    Plant(103034,59156,TEXT("Rosemary"),63,.87f);
    if(!Beds.Num())return;
    auto* Ground=GetWorld()->SpawnActor<ALakeTown>();
    for(auto& Bed:Beds)
    {
        const bool Tree=Bed.Key.StartsWith(TEXT("Tree/"));
        const FString Model=Tree?Bed.Key.Mid(5):Bed.Key;
        const FString Path=FString::Printf(TEXT("/Game/%s/SM_%s.SM_%s"),Tree?TEXT("FirstCatch/TreeGen/Meshes"):TEXT("LakeRegion/Capernaum"),*Model,*Model);
        if(auto* Foliage=LoadObject<UStaticMesh>(nullptr,*Path))
        {
            // The four TreeGen specimens have ordinary static mesh shaders in
            // the cooked library. Instancing them drops both bark and alpha.
            if(Tree)
            {
                const FString Mat=FString::Printf(TEXT("/Game/FirstCatch/TreeGen/Surfaces/M_%s.M_%s"),*Model,*Model);
                auto* Surface=LoadObject<UMaterialInterface>(nullptr,*Mat);
                for(const FTransform& At:Bed.Value)
                {
                    auto* Limb=NewObject<UStaticMeshComponent>(Ground);
                    Limb->SetStaticMesh(Foliage);
                    if(Surface)Limb->SetMaterial(0,Surface);
                    Limb->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                    Limb->SetCanEverAffectNavigation(false);
                    Limb->SetupAttachment(Ground->GetRootComponent());
                    Limb->SetWorldTransform(At);
                    Limb->SetCullDistance(22500);
                    Ground->AddInstanceComponent(Limb);
                    Limb->RegisterComponent();
                }
                continue;
            }
            auto* Part=NewObject<UHierarchicalInstancedStaticMeshComponent>(Ground);
            Part->SetStaticMesh(Foliage);Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Part->SetCanEverAffectNavigation(false);Part->SetCullDistances(4000,6000);
            Part->SetCastShadow(Model==TEXT("Sacks")||Model==TEXT("JarDark"));Part->SetupAttachment(Ground->GetRootComponent());
            Ground->AddInstanceComponent(Part);Part->RegisterComponent();Part->AddInstances(Bed.Value,false,true,false);
        }
    }
    UE_LOG(LogTemp,Display,TEXT("LAKE %d contacts around vegetation and rocks"),Count);
}
