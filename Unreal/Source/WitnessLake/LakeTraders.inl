#include "LakeTraderStream.inl"
#include "LakePortrait.inl"
#include "LakeGripTriangles.inl"
namespace LakeGripProbe
{
    // Only called in motion tests. Measure after the skeletal mesh has
    // finalized all joints, independently of the animation targets.
    template<size_t N> static double Gap(const FVector& P,const Point* Points,const Tri (&Triangles)[N],double Scale,double Radius)
    {
        double Best=1.e15;
        for(const Tri& T:Triangles)
        {
            const FVector A=Points[T.a].Vector(),B=Points[T.b].Vector(),C=Points[T.c].Vector();
            const FVector Near=FMath::ClosestPointOnTriangleToPoint(P,A,B,C);
            Best=FMath::Min(Best,FVector::DistSquared(P,Near));
        }
        // Signed clearance of a rounded tip pad and a triangle surface.
        // Negative means that the pad intersects the surface.
        return FMath::Sqrt(Best)*Scale-Radius;
    }
    static void Record(USkeletalMeshComponent& B,const FTransform& Item,int Stock,double Size,const FString& Name,int Action,float Phase)
    {
        static const TCHAR* const Names[2][5]={
            {TEXT("index_03_l"),TEXT("middle_03_l"),TEXT("ring_03_l"),TEXT("pinky_03_l"),TEXT("thumb_03_l")},
            {TEXT("index_03_r"),TEXT("middle_03_r"),TEXT("ring_03_r"),TEXT("pinky_03_r"),TEXT("thumb_03_r")}};
        const double Scale=Item.GetScale3D().X;
        const double Pad[]={.75,.75,.70,.66,.95};
        for(int S=0;S<2;++S)
        {
            int Contacts=0,Missing=0;double G[5]={};
            for(int D=0;D<5;++D)
            {
                const int Index=B.GetBoneIndex(Names[S][D]);
                if(Index==INDEX_NONE){++Missing;continue;}
                const FVector Tip=B.GetBoneTransform(Index).TransformPosition(FVector((S?-1.:1.)*(D==4?1.96:1.42),0,0));
                const FVector PointLocal=Item.InverseTransformPosition(Tip);
                const double R=Pad[D]*Size;
                G[D]=Stock==0?Gap(PointLocal,P0,T0,Scale,R):Stock==1?Gap(PointLocal,P1,T1,Scale,R):Gap(PointLocal,P2,T2,Scale,R);
                if(FMath::Abs(G[D])<=.35)++Contacts;
            }
            UE_LOG(LogTemp,Display,TEXT("TOWN TIPS %s task %d phase %.3f hand %d contacts %d missing %d indexCM %.4f middleCM %.4f ringCM %.4f pinkyCM %.4f thumbCM %.4f"),
                *Name,Action,Phase,S,Contacts,Missing,G[0],G[1],G[2],G[3],G[4]);
        }
    }
}

// The joined town meshes are ideal for the distant crowd, but their baked
// tunic has no simulation samples. Use the matching separate tunic and local
// pose driver for the small number of shopkeepers close to the player.
namespace
{
    FString NearestLinenPath(const FVector3f& Hue)
    {
        // The classic skinned mesh has no per-instance vertex data. Choose
        // a woven dye from the same palette as the original market clothes.
        struct FDye { const TCHAR* Id; FVector3f RGB; };
        static const FDye Linen[]={
            {TEXT("Miriam"),{.36f,.105f,.045f}}, {TEXT("Widow"),{.085f,.165f,.18f}},
            {TEXT("Salter"),{.56f,.455f,.305f}}, {TEXT("Cook"),{.31f,.205f,.115f}},
            {TEXT("Clerk"),{.62f,.54f,.41f}}, {TEXT("Pedaiah"),{.085f,.055f,.135f}},
            {TEXT("Igal"),{.10f,.13f,.27f}}, {TEXT("Neighbor"),{.40f,.27f,.10f}},
            {TEXT("Gidon"),{.105f,.115f,.085f}}, {TEXT("Menahem"),{.075f,.062f,.052f}},
            {TEXT("Yair"),{.47f,.45f,.40f}}, {TEXT("Dositheos"),{.21f,.028f,.045f}},
            {TEXT("Zimri"),{.025f,.105f,.150f}}, {TEXT("Avner"),{.37f,.33f,.26f}},
            {TEXT("Yose"),{.235f,.205f,.165f}}, {TEXT("Rebel"),{.155f,.115f,.07f}}};
        const auto Distance=[Hue](const FVector3f& C)
        {
            return (Hue-C).SizeSquared()+.24f*(Hue.GetSafeNormal()-C.GetSafeNormal()).SizeSquared();
        };
        const FDye* Choice=Linen;
        for(const FDye& L:Linen)if(Distance(L.RGB)<Distance(Choice->RGB))Choice=&L;
        return FString::Printf(TEXT("/Game/FirstCatch/Villagers/M_%sLinen"),Choice->Id);
    }
    // A small work surface at the home station. The display stays there
    // even when the seller steps away. It never changes player inventory.
    struct FTradeSample
    {
        TWeakObjectPtr<USkeletalMeshComponent> Body;
        TWeakObjectPtr<UStaticMeshComponent> Prop;
        FString Name;
        FVector Home,Base;
        FQuat Facing;
        double Scale=1,Size=1;
        bool Fish=false,Oil=false;
        int Action=0;
        float Phase=0,Side=1,Rest=0,Landing=0;
        FTransform Goods=FTransform::Identity;
        FVector Seat[2]={FVector::ZeroVector,FVector::ZeroVector};
        bool Planted=false,Returning=false;
        void Plan(ULakeIdle& Drive,float Dt)
        {
            auto* B=Body.Get();
            auto& Goal=Drive.GripPose;
            Goal.Reach=Goal.Close=0;
            if(!B||!Prop.IsValid())return;
            const float P=Drive.Completion;
            const bool Local=FVector::DistSquared2D(Home,B->GetComponentLocation())<8.*8.;
            const bool Lifting=Local&&Drive.Work>=1&&Drive.Work<=3;
            if(!Action&&Lifting&&P<.17f)
            {
                Action=Drive.Work;Side=Drive.WorkSide;Phase=P;Returning=false;
                // The fish stays supported by its narrow board. A vessel
                // can move farther. Inspect and offer return it to its seat.
                Landing=Action!=1?Rest:Rest==0.f?Side:-Rest;
            }
            if(!Action)return;
            // A conversation can interrupt a sale. Finish the return before
            // releasing the grip, even if the trade task was already cleared.
            // A second sale can reuse the same task ID. It must not steal
            // the first sale's wrist targets before both hands are clear.
            Returning=Returning||!Lifting||Drive.Work!=Action||P<Phase;
            if(!Returning)Phase=P;
            // Reverse an empty reach. For a lifted item, bring it back to
            // rest first and give the fingers and arms time to let go.
            else if(Phase<.255f)Phase=FMath::Max(0.f,Phase-.39f*Dt);
            else Phase=FMath::Min(1.f,Phase+Dt*FMath::Lerp(1.12f,.30f,FMath::SmoothStep(.65f,.83f,Phase)));
            const auto Window=[this](float A,float B0,float C,float D)
            {
                return FMath::SmoothStep(A,B0,Phase)*(1.f-FMath::SmoothStep(C,D,Phase));
            };
            Goal.Reach=Window(.015f,.19f,.86f,.99f);
            Goal.Close=Window(.155f,.24f,.79f,.89f);
            const double Lift=Window(.255f,Action==1?.40f:.49f,.59f,.775f);
            const double Move=FMath::SmoothStep(.36f,.64f,Phase);
            // A short, low sorting arc, a closer examination or an offer.
            // Tilt the fish more than the jar. Keep a filled bowl level.
            const double Across=Action==1?Side*(4.-8.*Move):Side*1.9;
            // Inspect the fish low above its raised board to keep both wrists straight.
            const double Forward=Action==1?0.:Action==2?(Fish?0.:-3.):6.;
            const double Height=Action==1?8.:Action==2?(Fish?9.:19.):14.;
            const double Slot=FMath::Lerp(double(Rest),double(Landing),Move);
            const FVector Travel=FVector(Across*Lift+Slot*(Fish?1.35:Oil?4.5:3.3),Forward*Lift,Height*Lift)*Size;
            const FQuat Tilt=FQuat(FVector::UpVector,Side*Lift*(Action==2?.24:.12))*
                FQuat(FVector::RightVector,Side*Lift*(Fish?.14:Oil?.060:.022));
            const FQuat RestTurn(FVector::UpVector,Slot*(Fish?.106:.185));
            Goods=FTransform(Facing*Tilt*RestTurn,Base+Facing.RotateVector(Travel),FVector(Scale));
            if(Phase>=.99f)Rest=Landing;
            Planted=Phase>=.24f&&Phase<=.79f;
            for(int I=0;I<2;++I)
            {
                const double Out=I?-1.:1.;
                // Mesh-space sockets at the bottom of two actual sections
                // through FishSmall, the jar belly and the outer bowl rim.
                // Contact just forward of each vessel's widest point. Use
                // authored ring vertices (22 sides on the jar, 26 on the bowl).
                const double Theta=4.*PI/(Oil?22.:26.);
                const double C=FMath::Cos(Theta),Sn=FMath::Sin(Theta),R=Oil?14.5:15.5;
                Seat[I]=Fish?(I?FVector(-5.1,.0,2.087):FVector(5.1,.0,2.523)):
                    FVector(Out*R*C,R*Sn,Oil?17.:9.5);
                const FVector Normal=Fish?FVector(-Out*.12,0,1.):FVector(-Out*C,-Sn,Oil?.03:.23);
                const FQuat Frame=FRotationMatrix::MakeFromZX(Normal,FVector(-Out*.63,1.,Fish?.08:.03)).ToQuat();
                const FQuat Rot=Goods.GetRotation()*Frame;
                const FVector Pad=Goods.TransformPosition(Seat[I]);
                const auto& Actor=B->GetComponentTransform();
                Goal.Hand[I]=FTransform(Actor.GetRotation().Inverse()*Rot,Actor.InverseTransformPosition(Pad));
            }
            if(Phase>=.99f||(Returning&&Phase<=.015f))Action=0;
        }
        void Place()
        {
            auto* B=Body.Get();auto* Item=Prop.Get();
            if(!B||!Item||!Item->IsRegistered())return;
            if(!Item->GetComponentTransform().Equals(Goods,.00001))Item->SetWorldTransform(Goods);
            static const bool Probe=FParse::Param(FCommandLine::Get(),TEXT("LakeMotionTest"));
            if(!Probe)return;
            if(Name==TEXT("Nahum"))
            {
                if(const auto* Idle=Cast<ULakeIdle>(B->GetAnimInstance()))
                {
                    const auto& Brace=Idle->Brace;
                    const FVector Board=B->GetComponentTransform().TransformPosition(Brace.Board);
                    for(int I=0;I<2;++I)
                    {
                        const FVector Wrist=B->GetBoneLocation(I?TEXT("hand_r"):TEXT("hand_l"));
                        const FVector Axis=(Wrist-B->GetBoneLocation(I?TEXT("lowerarm_r"):TEXT("lowerarm_l"))).GetSafeNormal();
                        const FVector Finger=B->GetBoneLocation(I?TEXT("middle_01_r"):TEXT("middle_01_l"))-Wrist;
                        const double Bend=FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(Axis|Finger.GetSafeNormal(),-1.,1.)));
                        const FVector Span=B->GetBoneLocation(I?TEXT("pinky_01_r"):TEXT("pinky_01_l"))-
                            B->GetBoneLocation(I?TEXT("index_01_r"):TEXT("index_01_l"));
                        const FVector Pad=Wrist+Finger*.91+FVector::CrossProduct(Finger,Span).GetSafeNormal()*(2.*Size);
                        const double Error=I||Brace.Support<.999f?-1.:FVector::Dist(Board,Pad);
                        UE_LOG(LogTemp,Display,TEXT("TOWN WRIST %s hand=%d support=%.3f reach=%.3f bend=%.2f pad=%.3f wrist=%.2f,%.2f,%.2f"),
                            *Name,I,Brace.Support,Brace.Extend,Bend,Error,Wrist.X,Wrist.Y,Wrist.Z);
                    }
                }
            }
            if(!Planted)return;
            double Gap[2];
            for(int I=0;I<2;++I)
            {
                const FVector Wrist=B->GetBoneLocation(I?TEXT("hand_r"):TEXT("hand_l"));
                const FVector Finger=B->GetBoneLocation(I?TEXT("middle_01_r"):TEXT("middle_01_l"))-Wrist;
                const FVector Span=B->GetBoneLocation(I?TEXT("pinky_01_r"):TEXT("pinky_01_l"))-
                    B->GetBoneLocation(I?TEXT("index_01_r"):TEXT("index_01_l"));
                const FVector Normal=FVector::CrossProduct(Finger,Span).GetSafeNormal()*(I?-1.:1.);
                const FVector Actual=Wrist+Finger*.91+Normal*(1.65*Size);
                Gap[I]=FVector::Dist(Actual,Item->GetComponentTransform().TransformPosition(Seat[I]));
            }
            UE_LOG(LogTemp,Display,TEXT("TOWN GRIP %s task %d phase %.3f leftCM %.4f rightCM %.4f liftCM %.3f"),
                *Name,Action,Phase,Gap[0],Gap[1],Goods.GetLocation().Z-Base.Z);
            LakeGripProbe::Record(*B,Item->GetComponentTransform(),Fish?0:Oil?1:2,Size,Name,Action,Phase);
        }
    };
    void LaySample(ATownsfolk* Town,USkeletalMeshComponent* Body,const FDweller& D,const ATownsfolk::FSpot& Spot)
    {
        const bool Fish=D.Work==TEXT("fishmonger");
        const bool Oil=D.Work.Contains(TEXT("oil"))||D.Work.Contains(TEXT("wine"));
        const bool Grain=D.Work.Contains(TEXT("grain"))||D.Work==TEXT("potter");
        if(!Fish&&!Oil&&!Grain)return;
        const auto Kit=[](const TCHAR* Item)
        {
            return LakeTraderStream::Resident<UStaticMesh>(FString::Printf(TEXT("/Game/LakeRegion/Capernaum/SM_%s"),Item));
        };
        UStaticMesh* Stock=Kit(Fish?TEXT("FishSmall"):Oil?TEXT("SealedJar"):TEXT("BowlFull"));
        UStaticMesh* Wood=Kit(TEXT("Stool"));
        auto* Idle=Cast<ULakeIdle>(Body->GetAnimInstance());
        UStaticMesh* Block=Fish?Kit(TEXT("SternBoard")):nullptr;
        if(!Idle||!Stock||!Wood||(Fish&&!Block))return;
        const auto Part=[Body,Town](UStaticMesh* Mesh)
        {
            auto* C=NewObject<UStaticMeshComponent>(Town);
            C->SetMobility(EComponentMobility::Movable);
            C->SetStaticMesh(Mesh);C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            C->SetupAttachment(Body);C->SetAbsolute(true,true,true);
            C->RegisterComponent();return C;
        };
        auto Sample=MakeShared<FTradeSample>();
        Sample->Home=FVector(ALakeMission::Town(Spot.At),Spot.Z);
        Sample->Facing=FRotator(0,Spot.Yaw-90,0).Quaternion();
        const FVector Anchor=Sample->Home+Sample->Facing.RotateVector(FVector(0,32.*D.Size,0));
        const float Top=(D.Kind==0?98.f:D.Kind==3?96.f:93.f)*D.Size;
        Part(Wood)->SetWorldTransform(FTransform(Sample->Facing,Anchor,FVector(.95f,.77f,Top/38.25f)));
        Sample->Scale=(Fish?1.35:Oil?.41:.51)*D.Size;
        Sample->Name=D.Name;Sample->Size=D.Size;Sample->Fish=Fish;Sample->Oil=Oil;
        const double Height=-Stock->GetBoundingBox().Min.Z*Sample->Scale;
        Sample->Base=Anchor+FVector(0,0,Top+Height);
        if(Fish)
        {
            // A narrow central cutting block leaves space to lift the fish
            // from underneath without digging the fingers through the wood.
            const FVector Support=Anchor+Sample->Facing.RotateVector(FVector(-3.15*D.Size,0,Top+4.*D.Size));
            Part(Block)->SetWorldTransform(FTransform(Sample->Facing,Support,FVector(.15,.135,8./3.5)*D.Size));
            Sample->Base.Z+=8.*D.Size;
        }
        Sample->Body=Body;Sample->Prop=Part(Stock);
        Sample->Goods=FTransform(Sample->Facing,Sample->Base,FVector(Sample->Scale));
        Sample->Prop->SetWorldTransform(Sample->Goods);
        Idle->GripPose.Kind=D.Kind;Idle->GripPose.Stock=Fish?0:Oil?1:2;
        Idle->TradeContact=[Sample](ULakeIdle& Drive,float Dt){Sample->Plan(Drive,Dt);};
        Body->RegisterOnBoneTransformsFinalizedDelegate(FOnBoneTransformsFinalizedMultiCast::FDelegate::CreateLambda([Sample]{Sample->Place();}));
    }
    void RemoveTrader(FDweller& D)
    {
        if(auto* Body=D.CounterBody.Get())
        {
            TArray<USceneComponent*> Worn;
            Body->GetChildrenComponents(false,Worn);
            for(auto* Part:Worn)Part->DestroyComponent();
            Body->DestroyComponent();
        }
        D.CounterBody.Reset();
    }
}

namespace LakeTraderStream
{
    // Called once, after Jump and Place have selected the actual schedule
    // and landing point. bCounter itself is not initialized until Tick.
    static void Prime(ATownsfolk& Town,const ATownDay& Day,FVector Player)
    {
        if(!FApp::CanEverRender()||Town.Sabbath()||Town.Hour<6.6f||Town.Hour>=18.2f)return;
        bool bFilm=false;
#if !UE_BUILD_SHIPPING
        // ALakeHUD::Record teleports on the first DrawHUD. Use its planned
        // destination without querying ground before Chaos is initialized.
        FString Film;
        const TCHAR* Args=FCommandLine::Get();
        if(FParse::Value(Args,TEXT("LakeFilm="),Film)&&!Film.IsEmpty()&&
            (FParse::Param(Args,TEXT("LakeStill"))||FParse::Param(Args,TEXT("LakeWalk"))))
        {
            float A=-101,B=31;
            FParse::Value(Args,TEXT("LakeA="),A);FParse::Value(Args,TEXT("LakeB="),B);
            Player=FVector(Day.Town(A,B),0.);
            bFilm=true;
        }
#endif
        double Nearest=360.*360.;
        int32 Pick=INDEX_NONE;
        for(int32 I=0;I<Town.People.Num();++I)
        {
            const FDweller& D=Town.People[I];
            if(!D.bAtStall||D.bHidden||D.Load||D.bOnWatch||D.CounterBody.IsValid()||
                !Town.Spots.IsValidIndex(D.Place)||!Town.Spots[D.Place].bCounter||
                D.Doing==Sits||D.Doing==Lies||D.Doing==Away)continue;
            const double Sq=bFilm?FVector::DistSquared2D(D.Now.GetLocation(),Player):
                FVector::DistSquared(D.Now.GetLocation(),Player);
            if(Sq<=Nearest){Nearest=Sq;Pick=I;}
        }
        if(Pick==INDEX_NONE)return;
        auto& Roster=Rosters.FindOrAdd(FObjectKey(&Town));
        if(Roster.Contains(Pick))return;
        const FDweller& D=Town.People[Pick];
        Roster.FindOrAdd(Pick).Request(D,Kinds[D.Kind],NearestLinenPath(D.TradeDye),true);
        UE_LOG(LogTemp,Display,TEXT("TOWN primed %s before arrival"),*D.Name);
    }
}

// ALakeGame calls this at the end of startup, after the collision preflight.
// Hold just the foreground ticket. Loading may service delegates, so retain
// no live iterator or reference into the roster while completing the request.
void LakeFinishTraderArrival(UWorld* World)
{
    if(!World||!FApp::CanEverRender())return;
    struct FArrival {TSharedPtr<FStreamableHandle> Ticket; FString Name; double Start;};
    TArray<FArrival> Pending;
    for(TActorIterator<ATownsfolk> Town(World);Town;++Town)
    {
        auto* Roster=LakeTraderStream::Rosters.Find(FObjectKey(*Town));
        if(!Roster)continue;
        for(auto& Pair:*Roster)
        {
            auto& Look=Pair.Value;
            if(!Look.bArrival)continue;
            Look.bArrival=false;
            if(Town->People.IsValidIndex(Pair.Key)&&Look.Ticket.IsValid())
                Pending.Add(FArrival{Look.Ticket,Town->People[Pair.Key].Name,Look.Start});
        }
    }
    for(const auto& Item:Pending)
    {
        TRACE_CPUPROFILER_EVENT_SCOPE(LakeTrader_Startup);
        const double Began=FPlatformTime::Seconds();
        if(!Item.Ticket->HasLoadCompleted()&&!Item.Ticket->WasCanceled())Item.Ticket->WaitUntilComplete();
        UE_LOG(LogTemp,Display,TEXT("TOWN arrival %s overlap=%.1fms wait=%.1fms ready=%d"),
            *Item.Name,(Began-Item.Start)*1000.,(FPlatformTime::Seconds()-Began)*1000.,int(Item.Ticket->HasLoadCompleted()));
    }
}

void ATownsfolk::UpdateTraders(float Dt,const FVector& Player)
{
    // Isolated contact tests still need the real counter skeleton, prop
    // sockets and final bone callback even when the viewport is disabled.
#if !UE_BUILD_SHIPPING
    static const bool bAuditSeller=!FApp::CanEverRender()&&
        FParse::Param(FCommandLine::Get(),TEXT("LakeContactAudit"))&&
        FParse::Param(FCommandLine::Get(),TEXT("LakeMotionTest"))&&
        FParse::Param(FCommandLine::Get(),TEXT("unattended"))&&
        FString(FCommandLine::Get()).Contains(TEXT("-UserDir="));
#else
    constexpr bool bAuditSeller=false;
#endif
    if(!FApp::CanEverRender()&&!bAuditSeller)return;
    TRACE_CPUPROFILER_EVENT_SCOPE(LakeTrader_Update);
    static const bool bTrace=FParse::Param(FCommandLine::Get(),TEXT("LakeMotionTest"));
    static const bool bProfile=bTrace||FParse::Param(FCommandLine::Get(),TEXT("CraftTiming"))||
        FParse::Param(FCommandLine::Get(),TEXT("CraftCheck"));
    constexpr double Enter=1320.,Leave=1590.,Prefetch=2450.;
    auto& Roster=LakeTraderStream::Rosters.FindOrAdd(FObjectKey(this));
    int32 Request=INDEX_NONE,Promote=INDEX_NONE;
    double NearestRequest=Prefetch*Prefetch,NearestReady=Enter*Enter;
    const auto IsSeatedElder=[](const FDweller& D){return D.Name==TEXT("Chelub")&&D.House==TEXT("S2")&&D.Doing==Sits;};
    const auto* Day=Cast<ATownDay>(Over.Get());
    for(int32 I=0;I<People.Num();++I)
    {
        const FDweller& D=People[I];
        if(bAuditSeller&&(D.House!=TEXT("W3")||D.Name!=TEXT("Nahum")||D.Work!=TEXT("fishmonger")))continue;
        const bool bElder=IsSeatedElder(D);
        if(D.CounterBody.IsValid()||D.bHidden||D.Load||(!bElder&&(!D.bAtStall||!D.bCounter||D.Doing==Sits||D.Doing==Lies||D.Doing==Away)))continue;
        const double Sq=FVector::DistSquared(D.Now.GetLocation(),Player);
        if(Sq>Prefetch*Prefetch)continue;
        if(auto* Look=Roster.Find(I))
        {
            if(Sq<=NearestReady&&!Look->bFailed&&Look->Ticket->HasLoadCompleted())
            {
                NearestReady=Sq;Promote=I;
            }
        }
        else if(Sq<=NearestRequest){NearestRequest=Sq;Request=I;}
    }
    // Ordinary traversal never waits. Existing arrivals join the same
    // nearest-ready selection and count against the same promotion budget.
    if(Request!=INDEX_NONE)
    {
        const FDweller& D=People[Request];
        Roster.FindOrAdd(Request).Request(D,Kinds[D.Kind],NearestLinenPath(D.TradeDye));
    }
    for(int32 DwellerIndex=0;DwellerIndex<People.Num();++DwellerIndex)
    {
        FDweller& D=People[DwellerIndex];
        const bool bElder=IsSeatedElder(D);
        const bool Existing=D.CounterBody.IsValid();
        // A seated resident is promoted without a stall. Retire that rig
        // on the first frame out of the chair, before stride promotion.
        if(!D.bAtStall&&!bElder&&!Existing)continue;
        const double Range=Existing?Leave:Enter;
        if(D.bHidden||D.Load||(!bElder&&(!D.bAtStall||!D.bCounter||D.Doing==Sits||D.Doing==Lies||D.Doing==Away))||
            FVector::DistSquared(D.Now.GetLocation(),Player)>Range*Range)
        {
            if(Existing){RemoveTrader(D);Show(D,D.Now);D.CounterTurn=FResidentTurn{};D.Visitor={};}
            continue;
        }
        if(!Existing)
        {
            if(DwellerIndex!=Promote)continue;
            TRACE_CPUPROFILER_EVENT_SCOPE(LakeTrader_Promote);
            const double Began=FPlatformTime::Seconds();
            auto& Look=Roster.FindChecked(DwellerIndex);
            const TCHAR* Kind=Kinds[D.Kind];
            USkeletalMesh* Combined=Cast<USkeletalMesh>(Bodies[D.Kind]->GetSkinnedAsset());
            const FString Prefix(TEXT("/Game/FirstCatch/Villagers/"));
            const FString Path=Prefix+FString::Printf(TEXT("SKM_%s_Tunic"),Kind);
            auto* Tunic=LakeTraderStream::Resident<USkeletalMesh>(Path);
            auto* Still=LakeTraderStream::Resident<UAnimSequence>(Prefix+FString::Printf(TEXT("A_%s_Idle"),Kind));
            auto* Walk=LakeTraderStream::Resident<UAnimSequence>(Prefix+FString::Printf(TEXT("A_%s_Walk"),Kind));
            auto* SitAnim=bElder?LakeTraderStream::Resident<UAnimSequence>(Prefix+FString::Printf(TEXT("A_%s_Sit"),Kind)):nullptr;
            const int32 Slot=Combined?Combined->GetMaterials().IndexOfByPredicate([](const FSkeletalMaterial& M){return M.MaterialSlotName==TEXT("Part3");}):INDEX_NONE;
            if(!Tunic||!Still||!Walk||(bElder&&!SitAnim)||Slot==INDEX_NONE)
            {
                Look.bFailed=true;
                UE_LOG(LogTemp,Warning,TEXT("TOWN missing streamed trader assets %s %s"),*D.Name,Kind);
                continue;
            }
            auto* Body=NewObject<USkeletalMeshComponent>(this);
            Body->SetMobility(EComponentMobility::Movable);
            Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Body->SetSkeletalMeshAsset(Combined);
            if(bElder)Body->ComponentTags.AddUnique(TEXT("LakeSeatedResident"));
            Body->VisibilityBasedAnimTickOption=bAuditSeller?EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones:
                EVisibilityBasedAnimTickOption::OnlyTickPoseWhenRendered;
            if(bAuditSeller)Body->AddTickPrerequisiteActor(this);
            Body->bEnableUpdateRateOptimizations=true;
            Body->bAffectDynamicIndirectLighting=false;Body->bAffectDistanceFieldLighting=false;
            // Section visibility must apply to both base and shadow rendering.
            Body->SetForceDisableNanite(true);
            Body->SetupAttachment(RootComponent);
            Body->SetWorldTransform(D.Now);
            Body->RegisterComponent();
            Body->ShowMaterialSection(Slot,Slot,false,0);
            Body->SetAnimInstanceClass(ULakeIdle::StaticClass());
            auto* Drive=Cast<ULakeIdle>(Body->GetAnimInstance());
            if(!Drive||(!bAuditSeller&&Body->IsMaterialSectionShown(Slot,0)))
            {
                Body->DestroyComponent();Look.bFailed=true;
                UE_LOG(LogTemp,Warning,TEXT("TOWN cannot rig trader %s %s"),*D.Name,Kind);
                continue;
            }
            Drive->Clip=SitAnim?SitAnim:Still;Drive->TradeWalk=Walk;
            Drive->Person=int32(GetTypeHash(D.House+D.Name)&0x7fffffff);
            Drive->Time=Drive->Clip->GetPlayLength()*FResidentTurn::Vary(Drive->Person,52);
            Drive->ClothPhase=FResidentTurn::Vary(Drive->Person,27);
            auto* Linen=NewObject<USkeletalMeshComponent>(this);
            Linen->SetSkeletalMeshAsset(Tunic);Linen->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            if(auto* Dye=LakeTraderStream::Resident<UMaterialInterface>(Look.Dye))Linen->SetMaterial(0,Dye);
            Linen->VisibilityBasedAnimTickOption=EVisibilityBasedAnimTickOption::OnlyTickPoseWhenRendered;Linen->bAffectDynamicIndirectLighting=false;Linen->bAffectDistanceFieldLighting=false;Linen->SetupAttachment(Body);Linen->RegisterComponent();
            Linen->SetLeaderPoseComponent(Body,true);LakeDress(Body,Linen);
            LakePortrait(Body,Drive,D,Kind);
            if(!bElder)LaySample(this,Body,D,Spots[D.Place]);
            D.CounterBody=Body;
            Show(D,D.Now);
            if(bProfile)UE_LOG(LogTemp,Display,TEXT("TOWN promote %s %s at=%.1fcm build=%.3fms since_request=%.1fms"),
                *D.Name,Kind,FMath::Sqrt(NearestReady),(FPlatformTime::Seconds()-Began)*1000.,(Began-Look.Start)*1000.);
            if(bTrace)UE_LOG(LogTemp,Display,TEXT("TOWN LINEN %s %s %s"),*D.Name,Kind,*GetNameSafe(Linen->GetMaterial(0)));
        }
        USkeletalMeshComponent* Body=D.CounterBody.Get();
        if(!Body->GetComponentTransform().Equals(D.Now,.00001))Body->SetWorldTransform(D.Now);
        if(auto* Drive=Cast<ULakeIdle>(Body->GetAnimInstance()))
        {
            const float Speed=D.Doing==Walks?D.Speed:0.f;
            Drive->ClothStride+=(FMath::SmoothStep(0.f,60.f,Speed)-Drive->ClothStride)*(1.f-FMath::Exp(-16.f*Dt));
            const float Seconds=Drive->TradeWalk?FMath::Max(.05f,Drive->TradeWalk->GetPlayLength()):1.f;
            Drive->ClothPhase=FMath::Frac(Drive->ClothPhase+Dt*Speed/(Natural*D.Size*Seconds));
            Drive->bFree=!D.bKept&&D.Linger<=0;
            Drive->Work=Drive->bFree&&D.Doing==Stands?D.TradeTask:0;
            Drive->WorkSide=D.TradeSide;Drive->Completion=D.TradePhase;
            // A gust interrupts the demonstration. The fish on the rear
            // cutting block must settle before a free hand can move forward.
            auto& Brace=Drive->Brace;
            const bool Seller=Day&&Day->FishSeller==DwellerIndex;
            const bool Saving=Seller&&Day->ShowerTime<0.f;
            const bool Slipping=Seller&&Day->bShowerActive;
            const bool AtBench=Seller&&D.Doing==Stands&&!D.bPivoting&&!D.Way.Num()&&
                D.Errand==FDweller::EErrand::Home&&Spots.IsValidIndex(D.Place);
            if(AtBench&&(Saving||Slipping))
            {
                Drive->Work=0;
                D.TradeDelay=FMath::Max(D.TradeDelay,1.45f);
            }
            if((AtBench&&(Slipping||Saving))||Brace.Support>0.f||Brace.Extend>0.f||Brace.Attend>0.f)
            {
                const auto Ramp=[Dt](float& Value,bool On,float In,float Out)
                {
                    Value=FMath::Clamp(Value+(On?Dt/In:-Dt/Out),0.f,1.f);
                };
                const float Recovery=Saving?LakeRescue::RecoverySeconds+Day->ShowerTime:0.f;
                const bool Active=AtBench&&(Slipping||Saving);
                const bool HandsFree=Active&&Drive->GripPose.Reach<.01f&&!D.bKept;
                Ramp(Brace.Attend,Active&&Recovery<.72f,.23f,.41f);
                Ramp(Brace.Support,HandsFree&&Recovery<1.03f,.56f,.74f);
                Ramp(Brace.Extend,HandsFree&&Recovery<.77f&&Brace.Support>.34f,.63f,.69f);
                if(Active)
                {
                    // A single failed reach. Check the buyer, draw back the
                    // hand and indicate the rim. A late spill needs a new cue.
                    // Continue from the actual interruption time, even when
                    // the player intervenes during the first reach.
                    const float SpillAge=Saving?Day->ShowerWarm+Recovery:Day->ShowerTime;
                    const auto SpillBeat=[SpillAge](float A,float B,float C,float E)
                    {
                        return FMath::SmoothStep(A,B,SpillAge)*(1.f-FMath::SmoothStep(C,E,SpillAge));
                    };
                    const float Urgency=1.f-FMath::SmoothStep(.03f,.54f,Recovery);
                    Brace.Appeal=(SpillBeat(1.12f,1.61f,1.80f,2.51f)+.76f*SpillBeat(3.59f,4.06f,4.17f,4.70f))*Urgency;
                    const float Recoil=SpillBeat(.90f,1.38f,1.51f,2.22f)+.70f*SpillBeat(3.31f,3.90f,4.03f,4.65f);
                    Brace.Retract=Recoil*Urgency+.94f*FMath::SmoothStep(.54f,1.20f,Recovery);
                    const auto& S=Spots[D.Place];
                    const FQuat Facing=FRotator(0,S.Yaw-90.f,0).Quaternion();
                    const FVector Home(ALakeMission::Town(S.At),S.Z);
                    // Left palm on the clear outer strip of the rear stool,
                    // outside the block and its separate FishSmall sample.
                    const float Top=(D.Kind==0?98.f:D.Kind==3?96.f:93.f);
                    Brace.Board=D.Now.InverseTransformPosition(Home+Facing.RotateVector(FVector(13.,34.,Top)*D.Size));
                    const FVector AtRisk=Day->ShBasket.IsValid()?Day->ShBasket->GetComponentLocation():Day->FishStall.GetLocation();
                    const FVector Spot=D.Now.InverseTransformPosition(AtRisk+FVector(0.,0.,13.));
                    Brace.Look=FMath::Clamp(float(FMath::Atan2(-Spot.X,FMath::Max(25.,Spot.Y))),-.47f,.47f);
                    // The customer alone can reach the slipping basket. Keep
                    // this pleading hand on the seller's own side of the stall.
                    const float Slide=FMath::SmoothStep(125.f,156.f,float(Spot.Y));
                    const float Slip=FMath::SmoothStep(2.22f,3.56f,SpillAge);
                    const float FishSlip=FMath::SmoothStep(4.32f,4.94f,SpillAge);
                    Brace.Offer=FVector(FMath::Clamp(Spot.X,-29.,-11.)-8.*Brace.Appeal-6.*FishSlip,
                        60.+10.*Slide-16.*Brace.Retract+4.*Slip,
                        110.+7.*Slide+11.*Brace.Appeal-5.*Slip+6.*FMath::SmoothStep(.47f,.91f,Recovery));
                }
                else if(Brace.Extend<=0.f)Brace.Appeal=Brace.Retract=0.f;
            }
            // URO interpolates the arms for several frames after the prop
            // reaches its new transform. Evaluate their common clock once
            // per frame from approach through release, only in close view.
            const bool Handling=Brace.Support>0.f||Brace.Extend>0.f||D.bKept||
                (Drive->TradeContact&&((Drive->Work>=1&&Drive->Work<=3)||Drive->GripPose.Reach>.001f));
            const double GripRange=Body->bEnableUpdateRateOptimizations?680.:765.;
            const bool FullRate=Handling&&FVector::DistSquared(D.Now.GetLocation(),Player)<GripRange*GripRange;
            Body->bEnableUpdateRateOptimizations=!FullRate&&!bAuditSeller;
            // If an approaching buyer catches a seller already halfway
            // through a proxy action, restart the held item from its board.
            if(!Existing&&Drive->Work>=1&&Drive->Work<=3&&D.TradePhase>=.17f)
            {
                D.TradePhase=0;Drive->Completion=0;
            }
            const auto& P=D.CounterTurn;
            Drive->Support=D.bPivoting?float(P.Shift):0.f;
            Drive->Drop=D.bPivoting?float(P.Drop):0.f;
            for(int I=0;I<2;++I)
            {
                Drive->Load[I]=D.bPivoting?float(I?P.Right:P.Left):0.f;
                Drive->Plant[I]=D.bPivoting?FVector(-P.PlantY,P.PlantX+(I?P.Swing:-P.Swing),0.):FVector::ZeroVector;
            }
            if(D.bPivoting)
            {
                Drive->MeetAt=-1;
                Drive->Mark=GetWorld()->GetTimeSeconds();
                Drive->Head=float(P.Head);Drive->Ribs=float(P.Ribs);
            }
            const FVector At=D.Now.GetLocation();
            const FVector ToPlayer=Player-At;
            // Reach across the whole trading table, including the buyer's
            // capsule at the front edge. Treat the aisle as a separate visit.
            constexpr double CounterRange=285.;
            const bool InView=ToPlayer.SizeSquared2D()<CounterRange*CounterRange&&FMath::Abs(ToPlayer.Z)<190.&&
                FMath::Abs(FMath::FindDeltaAngleDegrees(D.Now.Rotator().Yaw+90.,ToPlayer.Rotation().Yaw))<81.;
            const bool Ready=(bElder||(D.Doing==Stands&&(D.Settle>=1.f||D.bKept)))&&!D.bPivoting&&!Drive->Work&&Drive->GripPose.Reach<.01f;
            const int Visits=D.Visitor.Visits;
            const bool Greet=D.Visitor.Advance(Drive->Person,Dt,InView,ToPlayer.SizeSquared2D()>345.*345.,
                Ready&&Drive->bFree&&D.Errand==FDweller::EErrand::Home);
            if(bTrace&&Visits!=D.Visitor.Visits)
                UE_LOG(LogTemp,Display,TEXT("TOWN GREET %.2f %s visit %d hold %.2f id=%d"),Rock,*D.Name,D.Visitor.Visits,D.Visitor.Remaining,Drive->Person);
            // Attention is independent of body yaw. In a pause acknowledge
            // someone at this counter. Animation handles the return to neutral.
            if(Ready)
            {
                FVector LookTo=Player;
                bool Chat=false;
                float PeerScale=1.f;
                const int Contact=D.bKept||D.Linger>0?D.Partner:
                    D.Errand==FDweller::EErrand::Attending?D.LastNeighbor:INDEX_NONE;
                if(People.IsValidIndex(Contact)&&!People[Contact].bHidden)
                {
                    LookTo=People[Contact].Now.GetLocation();PeerScale=People[Contact].Size;Chat=true;
                }
                else if(!D.bKept&&!Slipping&&!Saving)
                {
                    for(const FDweller& Other:People)
                    {
                        if(Other.bHidden||Other.Errand!=FDweller::EErrand::Attending||
                            !People.IsValidIndex(Other.LastNeighbor)||&People[Other.LastNeighbor]!=&D)continue;
                        LookTo=Other.Now.GetLocation();PeerScale=Other.Size;Chat=true;break;
                    }
                }
                const FVector To=LookTo-At;
                const float Angle=FMath::FindDeltaAngleDegrees(float(D.Now.Rotator().Yaw)+90.f,float(To.Rotation().Yaw));
                if(To.SizeSquared2D()<(Chat?320.*320.:CounterRange*CounterRange)&&FMath::Abs(Angle)<84.f&&
                    (Chat||D.bKept||Greet||Saving||Slipping))
                {
                    Drive->Mark=GetWorld()->GetTimeSeconds();
                    if(Drive->Mark-Drive->MeetAt>.15f)Drive->MeetSince=Drive->Mark;
                    Drive->MeetAt=Drive->Mark;
                    // A chase camera may be several metres behind the buyer.
                    // Address the person, including changes in stance and elevation.
                    Drive->EyeTarget=LookTo+FVector(0,0,Chat?160.f*PeerScale:64.f);
                    if(!Chat)
                        if(const auto* Controller=GetWorld()->GetFirstPlayerController())
                            if(const APawn* Buyer=Controller->GetPawn())
                            {
                                const auto* Walker=Cast<ALakeWalker>(Buyer);
                                Drive->EyeTarget=Walker&&Walker->GetEye()?Walker->GetEye()->GetComponentLocation():Buyer->GetPawnViewLocation();
                            }
                    if(AtBench&&Brace.Attend>0.f&&!Chat&&Day->ShBasket.IsValid())
                    {
                        const FVector Stock=Day->ShBasket->GetComponentLocation()+FVector(0,0,13);
                        Drive->EyeTarget=FMath::Lerp(Drive->EyeTarget,Stock,
                            FMath::SmoothStep(0.f,1.f,Brace.Attend)*(1.f-.90f*Brace.Appeal));
                    }
                    Drive->Head=FMath::Lerp(FMath::DegreesToRadians(FMath::Clamp(Angle,-49.f,49.f))*.88f,Brace.Look,Brace.Attend);
                    Drive->Ribs=Drive->Head*.27f;
                }
            }
        }
    }
}
