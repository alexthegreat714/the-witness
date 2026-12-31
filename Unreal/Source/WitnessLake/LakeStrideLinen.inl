// Instanced town meshes merge the shirt into the body and discard the
// stride corrections. Refit the original sewn mesh to nearby walkers.
// The crowd track stays authoritative for legs, hands and carried props.
namespace LakeStrideLinen
{
    struct FCut
    {
        TSharedPtr<FStreamableHandle> Ticket;
        TWeakObjectPtr<USkeletalMesh> Tunic;
        TWeakObjectPtr<UMaterialInterface> Dye;
        bool bFailed=false;
    };
    struct FWalker
    {
        TWeakObjectPtr<USkeletalMeshComponent> Shirt;
        int32 Clip=INDEX_NONE;
        float LastRootZ=0.f;
        bool bGrounded=false;
    };
    struct FStreet
    {
        TMap<FString,FCut> Cuts;
        TMap<int32,FWalker> Active;
    };
    static TMap<FObjectKey,FStreet> Towns;

    static FCut* Ready(FStreet& Street,const FDweller& D)
    {
        const FString Path=FString::Printf(TEXT("/Game/FirstCatch/Villagers/SKM_%s_Tunic"),Kinds[D.Kind]);
        const FString Dye=NearestLinenPath(D.TradeDye);
        FCut& Cut=Street.Cuts.FindOrAdd(Path+Dye);
        if(Cut.bFailed)return nullptr;
        if(!Cut.Ticket)
        {
            TArray<FSoftObjectPath> Assets={LakeTraderStream::ObjectPath(Path),LakeTraderStream::ObjectPath(Dye),
                LakeTraderStream::ObjectPath(TEXT("/Game/FirstCatch/Villagers/M_AvnerLinen"))};
            Cut.Ticket=UAssetManager::GetStreamableManager().RequestAsyncLoad(MoveTemp(Assets),FStreamableDelegateWithHandle());
            Cut.bFailed=!Cut.Ticket.IsValid();
            return nullptr;
        }
        if(!Cut.Ticket->HasLoadCompleted())return nullptr;
        if(!Cut.Tunic.IsValid())
        {
            Cut.Tunic=LakeTraderStream::Resident<USkeletalMesh>(Path);
            Cut.Dye=LakeTraderStream::Resident<UMaterialInterface>(Dye);
            Cut.bFailed=!Cut.Tunic.IsValid()||!Cut.Dye.IsValid();
            Cut.bFailed|=Cut.Tunic.IsValid()&&Cut.Tunic->GetMorphTargets().Num()<12;
            if(Cut.bFailed)UE_LOG(LogTemp,Warning,TEXT("TOWN incomplete walking cloth %s %s"),*Path,*Dye);
        }
        return Cut.bFailed?nullptr:&Cut;
    }

    static USkeletalMeshComponent* Fit(ATownsfolk& Town,const FDweller& D,USkeletalMesh* Combined,
        UAnimSequence* Sequence,const FCut& Cut,FWalker& Walker)
    {
        const int32 Slot=Combined?Combined->GetMaterials().IndexOfByPredicate(
            [](const FSkeletalMaterial& M){return M.MaterialSlotName==TEXT("Part3");}):INDEX_NONE;
        if(Slot==INDEX_NONE||!Sequence)return nullptr;
        auto* Body=NewObject<USkeletalMeshComponent>(&Town);
        Body->SetMobility(EComponentMobility::Movable);
        Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Body->SetCanEverAffectNavigation(false);
        Body->SetSkeletalMeshAsset(Combined);
        Body->VisibilityBasedAnimTickOption=EVisibilityBasedAnimTickOption::OnlyTickPoseWhenRendered;
        Body->SetAllowAnimCurveEvaluation(false);
        Body->bAffectDynamicIndirectLighting=false;Body->bAffectDistanceFieldLighting=false;
        Body->SetForceDisableNanite(true);
        Body->SetupAttachment(Town.GetRootComponent());
        Body->SetWorldTransform(D.Now);
        Body->RegisterComponent();
        Body->ShowMaterialSection(Slot,Slot,false,0);
        Body->PlayAnimation(Sequence,true);
        Body->SetPlayRate(0.f);
        Body->SetComponentTickEnabled(true);
        if(Body->IsMaterialSectionShown(Slot,0)||!Body->GetSingleNodeInstance())
        {
            Body->DestroyComponent();
            return nullptr;
        }
        auto* Shirt=NewObject<USkeletalMeshComponent>(&Town);
        Shirt->SetCanEverAffectNavigation(false);
        Shirt->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Shirt->SetSkeletalMeshAsset(Cut.Tunic.Get());
        Shirt->SetMaterial(0,Cut.Dye.Get());
        Shirt->VisibilityBasedAnimTickOption=EVisibilityBasedAnimTickOption::OnlyTickPoseWhenRendered;
        Shirt->bAffectDynamicIndirectLighting=false;Shirt->bAffectDistanceFieldLighting=false;
        Shirt->SetupAttachment(Body);
        Shirt->RegisterComponent();
        Shirt->SetLeaderPoseComponent(Body,true);
        Shirt->SetComponentTickEnabled(false);
        Body->ComponentTags.Add(TEXT("LakeStrideLinen"));
        LakeDress(Body,Shirt);
        Walker.Shirt=Shirt;
        Walker.Clip=D.Clip;
        return Body;
    }
}

void ATownsfolk::UpdateStrideLinen(const FVector& Player)
{
    using namespace LakeStrideLinen;
    static const bool bSimple=FParse::Param(FCommandLine::Get(),TEXT("LakeSimpleWalkers"));
    if(!FApp::CanEverRender()||bSimple)return;
    TRACE_CPUPROFILER_EVENT_SCOPE(LakeStrideLinen);
    static const bool bProbe=FParse::Param(FCommandLine::Get(),TEXT("LakeMotionTest"));
    constexpr int32 Budget=3;
    constexpr double Enter=970.,Leave=1220.,Prefetch=1750.;
    const auto* PC=GetWorld()->GetFirstPlayerController();
    const auto* Cam=PC?PC->PlayerCameraManager.Get():nullptr;
    const FVector Eye=Cam?Cam->GetCameraLocation():Player;
    const FVector View=Cam?Cam->GetCameraRotation().Vector():FVector::ZeroVector;
    FStreet& Street=Towns.FindOrAdd(FObjectKey(this));
    int32 Pick=INDEX_NONE;
    double Nearest=DBL_MAX;
    int32 StandingPick=INDEX_NONE;
    double StandingRange=1960.*1960.;
    bool bStandingActive=false;
    for(int32 I=0;I<People.Num();++I)
    {
        FDweller& D=People[I];
        const bool bWalking=D.Doing==Walks&&(D.Clip==1||D.Clip==3)&&!D.bHidden&&!D.CounterBody.IsValid();
        FWalker* Existing=Street.Active.Find(I);
        // Some idle tracks on the Clerk crowd mesh display the reference
        // stance for seconds. Keep one visible idle on a looping skeleton,
        // independent of the three walking slots and their playback clocks.
        const bool bStanding=D.Kind==4&&D.Doing==Stands&&D.Clip==0&&!D.Load&&!D.bHidden&&!D.CounterBody.IsValid();
        if(!Existing&&!bWalking&&!bStanding)continue;
        const double Distance=FVector::DistSquared(D.Now.GetLocation(),Player);
        const FVector Ray=D.Now.GetLocation()+FVector(0,0,85)-Eye;
        const double Forward=Ray.Dot(View);
        const bool bInFrame=!Cam||Forward>FMath::Sqrt(Ray.SizeSquared())*.50-95.;
        const double Relax=bStanding?2160.:D.Clip==3?1890.:Leave;
        if(Existing)
        {
            if((bWalking||bStanding)&&Distance<=Relax*Relax&&Existing->Clip==D.Clip&&
               Existing->Shirt.IsValid()&&D.StrideBody.IsValid()&&
               (bInFrame||Distance<260.*260.||D.StrideBody->WasRecentlyRendered(.28f)))
            {
                bStandingActive|=bStanding;
                continue;
            }
            if(auto* Body=D.StrideBody.Get())
            {
                TArray<USceneComponent*> Worn;
                Body->GetChildrenComponents(false,Worn);
                for(auto* Part:Worn)Part->DestroyComponent();
                Body->DestroyComponent();
            }
            else if(auto* Shirt=Existing->Shirt.Get())Shirt->DestroyComponent();
            D.StrideBody.Reset();
            Street.Active.Remove(I);
            Show(D,D.Now);
            continue;
        }
        if(!bInFrame||D.StrideBlendLeft>0)continue;
        if(bStanding)
        {
            if(Distance<StandingRange&&Ready(Street,D)){StandingPick=I;StandingRange=Distance;}
            continue;
        }
        const double Radius=D.Clip==3?1680.:Enter;
        if(Distance>Prefetch*Prefetch||!Ready(Street,D)||Distance>Radius*Radius)continue;
        const double Rank=Distance*(D.Clip==3?.64:1.);
        if(Rank<Nearest){Pick=I;Nearest=Rank;}
    }
    // One registration per frame. Existing walkers have a wider exit
    // threshold to prevent repeated swaps at the edge of the street.
    if(Street.Active.Num()-int32(bStandingActive)>=Budget)Pick=INDEX_NONE;
    if(Pick==INDEX_NONE&&!bStandingActive)Pick=StandingPick;
    if(Pick!=INDEX_NONE)
    {
        FDweller& D=People[Pick];
        if(FCut* Cut=Ready(Street,D))
        {
            FWalker Walker;
            auto* Combined=Cast<USkeletalMesh>(Bodies[D.Kind]->GetSkinnedAsset());
            const auto& Clips=Limbs[D.Kind]->GetSequences();
            UAnimSequence* Sequence=Clips.IsValidIndex(D.Clip)?Clips[D.Clip].Sequence.Get():nullptr;
            if(auto* Body=Fit(*this,D,Combined,Sequence,*Cut,Walker))
            {
                D.StrideBody=Body;
                if(D.Clip==0)Body->SetPlayRate(FMath::Clamp(D.Rate,.82f,1.08f));
                Street.Active.Add(Pick,Walker);
                Show(D,D.Now);
                if(bProbe)UE_LOG(LogTemp,Display,TEXT("TOWN stride linen %s kind=%s clip=%d near=%d"),
                    *D.Name,Kinds[D.Kind],D.Clip,Street.Active.Num());
            }
            else Cut->bFailed=true;
        }
    }
    const float Delta=FMath::Clamp(GetWorld()->GetDeltaSeconds(),0.f,.05f);
    for(auto& Pair:Street.Active)
    {
        FDweller& D=People[Pair.Key];
        auto* Body=D.StrideBody.Get();
        auto* Shirt=Pair.Value.Shirt.Get();
        if(!Body||!Shirt)continue;
        const float Position=Limbs[D.Kind]->GetPosition(D.Track,0).TargetPosition;
        auto& WalkerInit=Pair.Value;
        const bool bVisible=Body->WasRecentlyRendered(.16f)||Shirt->WasRecentlyRendered(.16f);
        if(WalkerInit.bGrounded&&!bVisible){Body->SetWorldTransform(D.Now);continue;}
        if(D.Clip!=0||!WalkerInit.bGrounded)Body->SetPosition(Position,false);
        // Only refresh synchronously on the first frame; subsequent frames evaluate
        // in parallel on worker threads via USkeletalMeshComponent::TickComponent.
        if(!WalkerInit.bGrounded){Body->TickAnimation(0.f,false);Body->RefreshBoneTransforms();}
        // The route follows the ground below the pelvis. A planted sandal
        // can be a half stride farther uphill, especially on the road edge.
        // Work in absolute heights so last frame's lift cannot compound.
        FVector Root=D.Now.GetLocation();
        const FVector2D Centre=ALakeMission::Metres(Root);
        auto& Walker=Pair.Value;
        if(Paths.Open(Centre)&&!(D.bCounter&&D.Errand!=FDweller::EErrand::Home))
        {
            const float Ground=Paths.Height(Centre);
            float Support=Ground+1.3f;
            const auto Sample=[&](const FVector& Point,float Below)
            {
                const FVector2D Site=ALakeMission::Metres(Point);
                if(!Paths.Open(Site))return;
                const float Surface=Paths.Height(Site);
                if(FMath::Abs(Surface-Ground)>20.f)return;
                const float Clearance=FMath::Max(0.f,float(Point.Z-Root.Z)-Below*D.Size);
                Support=FMath::Max(Support,Surface+.6f-Clearance);
            };
            static const FName Ankle[]={TEXT("foot_l"),TEXT("foot_r")};
            static const FName Ball[]={TEXT("ball_l"),TEXT("ball_r")};
            for(int32 Side=0;Side<2;++Side)
            {
                if(Body->GetBoneIndex(Ankle[Side])==INDEX_NONE||Body->GetBoneIndex(Ball[Side])==INDEX_NONE)continue;
                const FVector Heel=D.Now.TransformPosition(Body->GetBoneLocation(Ankle[Side],EBoneSpaces::ComponentSpace));
                const FVector Toe=D.Now.TransformPosition(Body->GetBoneLocation(Ball[Side],EBoneSpaces::ComponentSpace));
                const FVector Axis=(Toe-Heel).GetSafeNormal2D();
                Sample(Heel-Axis*(4.f*D.Size),7.f);
                Sample(Toe+Axis*(4.f*D.Size),2.f);
            }
            // Preserve the route's own descent on flat ground. Never drag
            // the body up a nearby wall or snap up when promotion begins.
            if(Support>Ground+1.6f&&FMath::Abs(float(Root.Z)-Ground)<20.f)
            {
                const float From=Walker.bGrounded&&FMath::Abs(Walker.LastRootZ-Root.Z)<12.
                    ?Walker.LastRootZ:float(Root.Z);
                const float To=FMath::Min(Ground+9.f,Support);
                Root.Z=FMath::Max(float(Root.Z),FMath::FInterpConstantTo(From,To,Delta,To>From?48.f:29.f));
                D.Now.SetLocation(Root); // The basket and jar read this same pose after this pass.
            }
            Walker.LastRootZ=float(Root.Z);
            Walker.bGrounded=true;
        }
        else Walker.bGrounded=false;
        Body->SetWorldTransform(D.Now);
        if(Shirt->IsVisible())Shirt->UpdateFollowerComponent();
    }
}
