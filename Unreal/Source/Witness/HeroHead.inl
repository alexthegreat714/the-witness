// A private face rig for the player. Only the baked geometry and surface
// resources are shared with the market. Each component and its expression
// channels belong to the player, including the hair that reacts to a turn.
    struct FPlayerPortrait
    {
        TWeakObjectPtr<USceneComponent> Skull;
        TWeakObjectPtr<UProceduralMeshComponent> Curls;
        FExpression Face;
        FMarketTrack Eyes,Hair;
        FRotator Previous=FRotator::ZeroRotator;
        double Last=-1.,Listen=0.,Focus=0.;
        int Origin=1;
    } PlayerPortrait;

    // Additional growth around a fitted undercoat. One section for the
    // entire head. The silhouette comes from curved locks with a shared
    // root, separately combed fibres and deliberately uneven ends.
    static UProceduralMeshComponent* MakeHeroCurls(AActor* Owner,USceneComponent* Joint,
                                                  UMaterialInterface* Fibre,int Origin)
    {
        if(!Fibre)return nullptr;
        auto* Hair=NewObject<UProceduralMeshComponent>(Owner);
        Hair->SetMobility(EComponentMobility::Movable);
        Hair->SetupAttachment(Joint);
        Hair->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Hair->SetCanEverAffectNavigation(false);
        Hair->SetGenerateOverlapEvents(false);
        Hair->SetBoundsScale(1.12f);
        TArray<FVector> P,N;
        TArray<FProcMeshTangent> Tangent;
        TArray<FVector2D> UV,Flow,Empty;
        TArray<FLinearColor> Dye;
        TArray<int32> Faces;
        FRandomStream Comb(41041+119*Origin);
        auto DrawBetween=[&](double A,double B){return A+(B-A)*Comb.GetFraction();};
        const bool Cropped=Origin==3,Parted=Origin==2;
        const FLinearColor Pigment=Cropped?FLinearColor(.025f,.016f,.011f):
            Parted?FLinearColor(.039f,.023f,.014f):FLinearColor(.033f,.019f,.012f);
        constexpr double Tau=2.*UE_DOUBLE_PI;
        const int BanksOfHair=Cropped?2:3;
        for(int Band=0;Band<BanksOfHair;++Band)
        {
            const int Count=Band==0?53:Band==1?68:36;
            for(int I=0;I<Count;++I)
            {
                // In neck-local centimetres, +X is the nose. Fit the forehead,
                // ears and nape separately. The lower bank is behind the ears.
                const double U=(I+DrawBetween(.06,.94))/Count;
                const double A=Band==2?1.74+(Tau-3.48)*U:Tau*(U-.5);
                const double Front=FMath::Max(0.,FMath::Cos(A));
                const double Back=MarketEase(-FMath::Cos(A),.06,.78);
                // Bias the part to one side. The longer bank rolls across
                // the forehead, the short one tucks towards the temple.
                const double Fringe=MarketEase(Front,.32,.95);
                const double Part=A+(Parted?.54:.36);
                const double Lead=FMath::Clamp(Part*8.,-1.,1.);
                const double Phase=DrawBetween(0.,Tau);
                const double Curl=DrawBetween(.93,1.47)*(Parted?.67:Cropped?.73:1.);
                const double Arch=DrawBetween(.74,1.23)*(Cropped?.48:Parted?.79:1.);
                const double Crown=Band==0?DrawBetween(1.41,1.69):
                    Band==1?DrawBetween(.84,1.26):DrawBetween(.12,.58);
                const double Edge=.062+.28*Front+.077*Front*Front-.54*Back;
                const double End=Edge+(Band==0?DrawBetween(.11,.58):DrawBetween(-.19,.10))
                    +(Cropped?.18:0.)-.072*FMath::Sin(3.*A+Origin)
                    +Fringe*(.087-.067*Lead)+Back*(Band==0?.29:Band==1?.15:.05);
                const double Sweep=DrawBetween(.22,.57)*Lead*(Parted?1.24:Cropped?.64:1.);
                const double Fall=Back*(Band==0?.6:Band==1?DrawBetween(.9,2.4):DrawBetween(2.1,5.1))
                    *(Parted?.71:Cropped?.26:1.);
                const double Split=DrawBetween(.82,1.44);
                const double Shade=DrawBetween(.75,1.32);
                const double Thickness=DrawBetween(.31,.59)*(Cropped?.84:1.);
                const double Cowlick=FMath::Sin(5.*A+.87)+.51*FMath::Cos(9.*A-.72);
                constexpr int Segments=15;
                const int Fibres=Cropped?6:9;
                for(int Thread=0;Thread<Fibres;++Thread)
                {
                    const bool Core=Thread==0;
                    const bool Fine=Thread>=4;
                    const int Columns=Core?3:2;
                    const double Offset=Core?0.:DrawBetween(-.057,.057);
                    const double Lift=Core?0.:Fine?DrawBetween(.11,.54):DrawBetween(.02,.23);
                    const double Twist=Core?0.:DrawBetween(-.39,.39);
                    const double Length=Core?0.:DrawBetween(-.086,.101);
                    const double Width=Thickness*(Core?1.:Fine?DrawBetween(.037,.096):DrawBetween(.19,.43));
                    const double Tint=Shade*(Core?.87:Fine?DrawBetween(1.24,2.15):DrawBetween(.94,1.54));
                    const double Drag=(Core?.39:Fine?.79:.55)*(Cropped?.42:Parted?.81:1.);
                    FVector Guide[Segments+1],Normal[Segments+1];
                    for(int K=0;K<=Segments;++K)
                    {
                        const double T=double(K)/Segments;
                        const double CurlPhase=Phase+Twist*T+T*Curl*Tau;
                        const double Wave=FMath::Sin(CurlPhase)+.23*FMath::Sin(2.*CurlPhase+.56);
                        const double Tip=MarketEase(T,.53,1.);
                        const double Alt=FMath::Lerp(Crown,End+Length,T)+.045*Wave*T
                            +Back*.082*Cowlick*Tip+.065*Fringe*Tip;
                        const double CombOver=Lead*(.41+.13*Lead)*Fringe*(T*T-.27);
                        const double Whorl=Back*(.23*FMath::Sin(.77+3.2*T)+.117*Cowlick*Tip);
                        const double Theta=A+Sweep*(T-.62)+Offset*(.29+Split*T)
                            +(.064+.059*T)*Wave*Arch*(1.-.47*Fringe)+CombOver+Whorl;
                        const double X=FMath::Cos(Alt)*FMath::Cos(Theta);
                        const double Y=FMath::Cos(Alt)*FMath::Sin(Theta);
                        const double Z=FMath::Sin(Alt);
                        const FVector Out=FVector(X/10.6,Y/7.47,Z/10.02).GetSafeNormal();
                        // Start inside the undercoat. Let the bend of a curl
                        // carry the ends clear of the scalp before turning in.
                        const double Ease=MarketEase(T,0.,.36);
                        const double Ridge=FMath::Sin(UE_DOUBLE_PI*T);
                        const double Height=Ease*(1.09+Lift+.39*Wave*Arch)
                            +(.94*Arch+.17+.34*Cowlick)*Ridge-.12
                            +.38*Back*T+.12*Front-.39*Tip*(1.-Back)
                            +Fringe*Ridge*(Lead*.56+.46);
                        const double Fit=1.062-.078*Z*Z+.038*Back;
                        const FVector Scalp=FVector(1.4,0.,17.55)+FVector(10.6*X,7.47*Y,10.02*Z)*Fit;
                        // Break the radial silhouette. The fringe spreads
                        // from a shallow cleft and splits into finer wisps.
                        // Shorter nape locks flick out after circling the ear.
                        const double Slot=-2.04+.44*FMath::Sin(.38*Scalp.X);
                        const double DistanceToPart=Scalp.Y-Slot;
                        const double Cleft=FMath::Exp(-FMath::Square(DistanceToPart/1.85))
                            *MarketEase(Scalp.X,-3.,1.)*MarketEase(Scalp.Z,20.,25.);
                        const double FlowOut=FMath::Clamp(DistanceToPart,-1.,1.)*Cleft;
                        const double Roll=Back*Tip*(.3+.47*FMath::Sin(CurlPhase+1.7));
                        Guide[K]=Scalp+Out*(Height-(.28+Arch)*Cleft+Roll)
                            +FVector(0,.89*FlowOut,-Fall*T*T*T);
                        Normal[K]=Out;
                    }
                    for(int K=0;K<=Segments;++K)
                    {
                        const double T=double(K)/Segments;
                        const FVector Along=(Guide[FMath::Min(K+1,Segments)]-Guide[FMath::Max(K-1,0)]).GetSafeNormal();
                        const FVector Side=FVector::CrossProduct(Along,Normal[K]).GetSafeNormal();
                        const FVector Out=FVector::CrossProduct(Side,Along).GetSafeNormal();
                        const double Radius=Width*(.68+.32*MarketEase(T,0.,.23))*
                            (1.-.974*MarketEase(T,Core?.52:.73,1.));
                        const int Base=P.Num();
                        for(int C=0;C<Columns;++C)
                        {
                            const double B=2.*C/(Columns-1)-1.;
                            P.Add(Guide[K]+Radius*(Side*B+Out*(.34*(1.-B*B))));
                            const FVector Axis=(Side-Out*(B*(Core?.68:.28))).GetSafeNormal();
                            N.Add(FVector::CrossProduct(Axis,Along).GetSafeNormal());
                            Tangent.Emplace(Axis,false);
                            UV.Add({.5+.5*B,T});
                            // UE's local vertex factory repeats the last UV
                            // for missing channels. M_Fibre reads tip drag and
                            // a stable phase from UV6. This section never gets
                            // facial controls, so UV3 can safely carry both.
                            Flow.Add({Drag*T*T,Phase+Twist});
                            Dye.Add(Pigment*float(Tint*(.76+.34*FMath::Min(1.,3.*T))*(Core && C!=1?.71:1.)));
                            if(K>0 && C>0)
                            {
                                const int J=Base+C-1-Columns;
                                Faces.Append({J,J+Columns,J+1,J+1,J+Columns,J+1+Columns});
                            }
                        }
                    }
                }
            }
        }
        Hair->CreateMeshSection_LinearColor(0,P,Faces,N,UV,Empty,Empty,Flow,Dye,Tangent,false,false);
        Hair->SetMaterial(0,Fibre);
        Hair->RegisterComponent();
        return Hair;
    }

    void BuildHeroHead(UWorld* World,AActor* Body,int Origin)
    {
        PlayerPortrait=FPlayerPortrait{};
        if(!World || !Body || !Body->GetRootComponent())return;
        auto& Rig=PlayerPortrait;
        Rig.Origin=Origin;
        auto* Joint=NewObject<USceneComponent>(Body);
        Joint->SetMobility(EComponentMobility::Movable);
        Joint->SetupAttachment(Body->GetRootComponent());
        // All four meshes share one bind pose (MarketJoints[4][2]).
        // Scale here so brow fibres and corneas stay against their sockets.
        const FVector Bind(3.781,0.,140.295);
        Joint->SetRelativeLocation(Bind);
        Joint->SetRelativeScale3D(Origin==3?FVector(.981,1.108,.966):
            Origin==2?FVector(.965,1.012,1.013):FVector(.947,1.064,.976));
        Joint->RegisterComponentWithWorld(World);
        Rig.Skull=Joint;
        UMaterialInterface* Fibre=nullptr;
        for(const auto& Item:Portraits[4].Parts)
        {
            auto* Source=Item.Get();
            if(!Source || !Source->GetStaticMesh())continue;
            auto* Piece=NewObject<UStaticMeshComponent>(Body);
            Piece->SetMobility(EComponentMobility::Movable);
            Piece->SetupAttachment(Joint);
            Piece->SetRelativeLocation(-Bind);
            Piece->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Piece->SetCanEverAffectNavigation(false);
            Piece->SetGenerateOverlapEvents(false);
            Piece->SetStaticMesh(Source->GetStaticMesh());
            Piece->SetMaterial(0,Source->GetMaterial(0));
            Piece->SetBoundsScale(1.16f);
            Piece->RegisterComponentWithWorld(World);
            Rig.Face.Parts.Add(Piece);
            if(Portraits[4].Grooms.Contains(Item))
            {
                Rig.Face.Grooms.Add(Piece);
                Fibre=Source->GetMaterial(0);
            }
        }
        Rig.Curls=MakeHeroCurls(Body,Joint,Fibre,Origin);
        if(Test)UE_LOG(LogTemp,Display,TEXT("HERO portrait origin=%d surfaces=%d groom=%d curls=%d"),
            Origin,Rig.Face.Parts.Num(),Rig.Face.Grooms.Num(),int(Rig.Curls.IsValid()));
    }

    void PoseHeroHead(const FTransform& Neck,double Seconds,float Dt,double LookYaw,double LookPitch)
    {
        auto& Rig=PlayerPortrait;
        auto* Joint=Rig.Skull.Get();
        if(!Joint)return;
        const bool Snap=Rig.Last<0. || Seconds<Rig.Last || Seconds-Rig.Last>.34;
        Rig.Last=Seconds;
        const double StepTime=FMath::Clamp(double(Dt),0.,.12);
        const double Ease=Snap?1.:1.-FMath::Exp(-7.*StepTime);
        const bool Listening=AtCover() && HeardPair>=0 && HeardLine>=0;
        Rig.Listen+=((Listening?1.:0.)-Rig.Listen)*Ease;
        Rig.Focus+=((LowProfile() || AtCover()?1.:0.)-Rig.Focus)*Ease;
        // Orbiting past the shoulder releases the gaze before the camera
        // reaches the opposite side. Never twist through the back of the head.
        const double Heading=FMath::UnwindDegrees(LookYaw);
        const double Follow=1.-MarketEase(FMath::Abs(Heading),91.,147.);
        const double Breath=FMath::Sin(Seconds*1.43+.31*FMath::Sin(.81*Seconds));
        double Yaw=FMath::Clamp(Heading*.78,-52.,52.)*Follow;
        double Pitch=FMath::Clamp(FMath::UnwindDegrees(LookPitch)*.72,-22.,17.)*Follow;
        if(Listening)
        {
            // A slight turn to the active voice. Body and camera remain
            // independent, so a change of speaker never takes the view.
            const FVector ToSpeaker=Pairs[HeardPair].Feet[HeardLine%2].Position-Neck.GetLocation();
            const double Bearing=Neck.InverseTransformVectorNoScale(ToSpeaker).Rotation().Yaw;
            Yaw+=Rig.Listen*FMath::Clamp(FMath::UnwindDegrees(Bearing-Yaw)*.32,-13.,13.);
        }
        // The shawl gathers higher on the right shoulder. Lift the chin as
        // the neck turns over that fold, leaving the eyes to look down.
        const double TurnTo=FMath::Clamp(Yaw,-55.,55.);
        const double ChinLimit=-15.+11.*FMath::Clamp((TurnTo-12.)/43.,0.,1.);
        const double LookDown=Pitch-1.4+.51*Breath-2.4*Rig.Listen;
        const double Tip=FMath::Clamp(TurnTo/42.,-1.,1.);
        const FVector Wanted(FMath::Max(ChinLimit,LookDown),TurnTo,
            -(1.5+3.8*Rig.Listen)*Tip+.53*FMath::Sin(Seconds*.91));
        const FVector Angles=Rig.Eyes.Follow(Wanted,16.,StepTime,Snap);
        const FQuat Turn=FRotator(Angles.X,Angles.Y,Angles.Z).Quaternion();
        const FQuat Rotation=Neck.GetRotation()*Turn;
        const FVector Hinge(-1.,0.,3.7);
        Joint->SetWorldLocationAndRotation(Neck.TransformPosition(Hinge)-Rotation.RotateVector(Hinge),Rotation);

        // The hero's eyes lead a deliberate turn and linger on each speaker.
        // Do not inherit the merchant's mouth or its dialogue playback time.
        Rig.Face.LeadYaw=float(FMath::Clamp((Wanted.Y-Angles.Y)*.014,-.112,.112));
        Rig.Face.LeadPitch=float(FMath::Clamp((LookDown-Angles.X)*.016,-.09,.08));
        DriveFace(Rig.Face,4,TEXT(""),Seconds+.71*Rig.Origin,Dt,true);
        const float Alert=float(Rig.Focus),Hear=float(Rig.Listen);
        const float Expression[]={Rig.Face.Smile-.085f*Alert,Rig.Face.Brow-.12f*Alert+.08f*Hear};
        const float Tone[]={Rig.Origin==2?.67f:Rig.Origin==3?.93f:.84f,5.f,
            Rig.Face.BrowSide+float(.107*Tip)*Hear,Rig.Face.LidTone+.069f*Alert};
        for(const auto& Item:Rig.Face.Parts)if(auto* Piece=Item.Get())
        {
            Piece->SetCustomPrimitiveDataFloatArray(2,MakeArrayView(Expression));
            Piece->SetCustomPrimitiveDataFloatArray(9,MakeArrayView(Tone));
        }
        // Spring lag responds to a turn of the torso as well as the skull.
        const FRotator Now=Rotation.Rotator();
        const FRotator Change=(Now-Rig.Previous).GetNormalized();
        Rig.Previous=Now;
        const double Rate=Snap || StepTime<.0001?0.:1./StepTime;
        const FVector Drag=Rig.Hair.Follow({FMath::Clamp(-Change.Yaw*Rate/137.,-1.,1.),
            FMath::Clamp(Change.Pitch*Rate/89.,-1.,1.),0.},21.,StepTime,Snap);
        const float Lag[]={float(Drag.X),float(Drag.Y)};
        for(const auto& Item:Rig.Face.Grooms)if(auto* Piece=Item.Get())
            Piece->SetCustomPrimitiveDataFloatArray(20,MakeArrayView(Lag));
        if(Rig.Curls.IsValid())Rig.Curls->SetCustomPrimitiveDataFloatArray(20,MakeArrayView(Lag));
    }
