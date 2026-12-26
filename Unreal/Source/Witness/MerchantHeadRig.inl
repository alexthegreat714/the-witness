// Optional editor-game preview. The engine only propagates the single-node
// override map to its input pose in builds containing editor-only data.
#if WITH_EDITOR && WITH_EDITORONLY_DATA
    struct FMerchantHeadRig
    {
        TWeakObjectPtr<AActor> Actor;
        TWeakObjectPtr<USkeletalMeshComponent> Face;
        TWeakObjectPtr<UAnimSingleNodeInstance> Input;
        TArray<TWeakObjectPtr<UStaticMeshComponent>> Replaced;
        bool Tried=false,Ready=false,Shown=false;
        int Probe=0;
        FVector EyeCentre=FVector::ZeroVector;
        FQuat Align=FQuat::Identity,Jaw=FQuat::Identity,Left=FQuat::Identity,Right=FQuat::Identity;
        double Scale=1.;

        void Show(bool On)
        {
            if(Shown==On)return;
            Shown=On;
            if(Actor.IsValid())Actor->SetActorHiddenInGame(!On);
            for(const auto& Piece:Replaced)if(Piece.IsValid())Piece->SetVisibility(!On,false);
        }
        void Discard()
        {
            Show(false);
            if(AActor* A=Actor.Get())A->Destroy();
            Actor.Reset();Face.Reset();Input.Reset();Replaced.Reset();
            Ready=false;
        }
        static void Curves(UAnimSingleNodeInstance* Node,const FExpression& E,double Now,
                           bool Neutral,bool ProbeOpen)
        {
            // Use raw RigLogic control names from Face_Archetype_Skeleton.
            // Keep zero entries so the cached mapping and both eyes stay in sync.
            auto Put=[&](const TCHAR* Name,float Value)
            {
                Node->SetPreviewCurveOverride(FName(Name),FMath::Clamp(Value,0.f,1.f),false);
            };
            const float Blink=Neutral?0.f:float(MarketBeat((Now-E.BlinkAt)*E.BlinkSpeed,0.,.065,.096,.219));
            const float Horizontal=ProbeOpen?.29f:Neutral?0.f:FMath::Clamp(E.EyeYaw*2.1f,-.34f,.34f);
            const float Vertical=Neutral?0.f:FMath::Clamp((E.EyePitch-.04f*Blink)*2.2f,-.31f,.27f);
            const float Lip=Neutral?0.f:FMath::Clamp(E.Smile+E.Articulation,-.53f,.66f);
            const float Side=Neutral?0.f:FMath::Clamp(E.LipSide+E.CornerLead,-.17f,.17f);
            const float Purse=Neutral?0.f:.54f*E.Roundness;
            const float Brow=Neutral?0.f:E.Brow;
            const float Bias=Neutral?0.f:E.BrowSide;
            Put(TEXT("CTRL_expressions_jawOpen"),ProbeOpen?.48f:Neutral?0.f:.62f*E.Jaw);
            Put(TEXT("CTRL_expressions_mouthCornerPullL"),Lip+Side);
            Put(TEXT("CTRL_expressions_mouthCornerPullR"),Lip-Side);
            Put(TEXT("CTRL_expressions_mouthCornerDepressL"),-Lip-Side);
            Put(TEXT("CTRL_expressions_mouthCornerDepressR"),-Lip+Side);
            Put(TEXT("CTRL_expressions_mouthLipsPurseUL"),Purse);
            Put(TEXT("CTRL_expressions_mouthLipsPurseUR"),Purse);
            Put(TEXT("CTRL_expressions_mouthLipsPurseDL"),Purse*.88f);
            Put(TEXT("CTRL_expressions_mouthLipsPurseDR"),Purse*.88f);
            Put(TEXT("CTRL_expressions_browRaiseInL"),Brow+Bias);
            Put(TEXT("CTRL_expressions_browRaiseInR"),Brow-Bias);
            Put(TEXT("CTRL_expressions_browRaiseOuterL"),.73f*Brow+Bias);
            Put(TEXT("CTRL_expressions_browRaiseOuterR"),.73f*Brow-Bias);
            Put(TEXT("CTRL_expressions_browDownL"),-Brow-Bias);
            Put(TEXT("CTRL_expressions_browDownR"),-Brow+Bias);
            Put(TEXT("CTRL_expressions_eyeBlinkL"),Blink);
            Put(TEXT("CTRL_expressions_eyeBlinkR"),Blink);
            Put(TEXT("CTRL_expressions_eyeSquintInnerL"),Neutral?0.f:E.LidTone);
            Put(TEXT("CTRL_expressions_eyeSquintInnerR"),Neutral?0.f:E.LidTone);
            Put(TEXT("CTRL_expressions_eyeLookLeftL"),-Horizontal);
            Put(TEXT("CTRL_expressions_eyeLookLeftR"),-Horizontal);
            Put(TEXT("CTRL_expressions_eyeLookRightL"),Horizontal);
            Put(TEXT("CTRL_expressions_eyeLookRightR"),Horizontal);
            Put(TEXT("CTRL_expressions_eyeLookUpL"),Vertical);
            Put(TEXT("CTRL_expressions_eyeLookUpR"),Vertical);
            Put(TEXT("CTRL_expressions_eyeLookDownL"),-Vertical);
            Put(TEXT("CTRL_expressions_eyeLookDownR"),-Vertical);
        }

        bool Start(UWorld* World,int N,const FMerchant& Trader)
        {
            Tried=true;
            constexpr const TCHAR* Roles[]={TEXT("Miriam"),TEXT("Widow"),TEXT("Salter"),TEXT("Cook"),TEXT("Clerk")};
            const FString Package=FString::Printf(TEXT("/Game/MetaHumans/%s/BP_%s"),Roles[N],Roles[N]);
            if(!FPackageName::DoesPackageExist(Package))return false;
            const FString Path=Package+TEXT(".BP_")+Roles[N]+TEXT("_C");
            UClass* Class=LoadClass<AActor>(nullptr,*Path);
            if(!Class || Class->HasAnyClassFlags(CLASS_Abstract))return false;
            FActorSpawnParameters Params;
            Params.ObjectFlags|=RF_Transient;
            Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
            AActor* A=World->SpawnActor<AActor>(Class,FTransform::Identity,Params);
            if(!A)return false;
            Actor=A;
            A->SetActorHiddenInGame(true);
            A->SetActorEnableCollision(false);
            A->SetActorTickEnabled(false);
            TInlineComponentArray<USkeletalMeshComponent*> Meshes;
            A->GetComponents(Meshes);
            for(USkeletalMeshComponent* Mesh:Meshes)
            {
                if(!Mesh || !Mesh->IsRegistered() || !Mesh->GetSkeletalMeshAsset())continue;
                if(Mesh->GetBoneIndex(TEXT("FACIAL_L_Eye"))<0 || Mesh->GetBoneIndex(TEXT("FACIAL_R_Eye"))<0 ||
                   Mesh->GetBoneIndex(TEXT("FACIAL_C_Jaw"))<0 || Mesh->GetBoneIndex(TEXT("neck_01"))<0)continue;
                if(Face.IsValid())return false;
                Face=Mesh;
            }
            USkeletalMeshComponent* Mesh=Face.Get();
            if(!Mesh)return false;
            bool Veiled=false;
            for(const auto& Piece:Trader.Parts[2])if(Piece.IsValid())
            {
                UStaticMeshComponent* Part=Piece->GetStaticMeshComponent();
                if(!Part || !Part->GetStaticMesh())continue;
                const FString Name=Part->GetStaticMesh()->GetName();
                if(Name.Contains(TEXT("_Cloth")) || Name.StartsWith(TEXT("SM_Loom_")))
                {
                    Veiled=true;
                    continue;
                }
                if(Part->IsVisible())Replaced.Add(Part);
            }
            if(Replaced.IsEmpty())return false;
            TInlineComponentArray<UPrimitiveComponent*> Parts;
            A->GetComponents(Parts);
            for(UPrimitiveComponent* Part:Parts)
            {
                if(Part==Mesh)continue;
                const bool Groom=Part->IsAttachedTo(Mesh) && Part->GetClass()->GetName().Contains(TEXT("Groom"));
                if(!Groom || (Veiled && Part->GetName().StartsWith(TEXT("Hair"))))
                    Part->SetVisibility(false,false);
            }
            Mesh->SetVisibility(true,false);
            Mesh->SetLeaderPoseComponent(nullptr,true);
            Mesh->VisibilityBasedAnimTickOption=EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
            Mesh->SetForcedLOD(1);
            Mesh->SetDisablePostProcessBlueprint(false);
            Mesh->SetAnimationMode(EAnimationMode::AnimationSingleNode);
            Input=Mesh->GetSingleNodeInstance();
            return Input.IsValid() && Mesh->GetPostProcessInstance();
        }

        bool Drive(FVector Neck,FQuat Skull,FVector Eyes,const FExpression& E,double Now)
        {
            AActor* A=Actor.Get();
            USkeletalMeshComponent* Mesh=Face.Get();
            UAnimSingleNodeInstance* Node=Input.Get();
            if(!A || !Mesh || !Node || Mesh->GetSingleNodeInstance()!=Node ||
               !Mesh->GetPostProcessInstance() || Mesh->GetDisablePostProcessBlueprint())return false;
            // Validate actual DNA deformation while invisible. A loaded mesh
            // alone can be unrigged, missing its post process or mismatched.
            if(!Ready)
            {
                const FQuat J=Mesh->GetBoneQuaternion(TEXT("FACIAL_C_Jaw"),EBoneSpaces::ComponentSpace);
                const FQuat L=Mesh->GetBoneQuaternion(TEXT("FACIAL_L_Eye"),EBoneSpaces::ComponentSpace);
                const FQuat R=Mesh->GetBoneQuaternion(TEXT("FACIAL_R_Eye"),EBoneSpaces::ComponentSpace);
                if(Probe==3)
                {
                    Jaw=J;Left=L;Right=R;
                    const FVector EL=Mesh->GetBoneLocation(TEXT("FACIAL_L_Eye"),EBoneSpaces::ComponentSpace);
                    const FVector ER=Mesh->GetBoneLocation(TEXT("FACIAL_R_Eye"),EBoneSpaces::ComponentSpace);
                    const FVector Pivot=Mesh->GetBoneLocation(TEXT("neck_01"),EBoneSpaces::ComponentSpace);
                    EyeCentre=(EL+ER)*.5;
                    const FVector Axis=EyeCentre-Pivot;
                    if(Axis.ContainsNaN() || Axis.Size()<10. || Axis.Size()>32.)return false;
                    Scale=Eyes.Size()/Axis.Size();
                    const double Spacing=(ER-EL).Size()*Scale;
                    if(Scale<.72 || Scale>1.28 || Spacing<4.7 || Spacing>8.1)return false;
                    Align=FRotationMatrix::MakeFromZY(Eyes,FVector::RightVector).ToQuat()*
                          FRotationMatrix::MakeFromZY(Axis,ER-EL).ToQuat().Inverse();
                }
                if(Probe==8 && (!(J.AngularDistance(Jaw)>.015) || !(L.AngularDistance(Left)>.01) ||
                   !(R.AngularDistance(Right)>.01)))return false;
                if(Probe==11)
                {
                    if(J.AngularDistance(Jaw)>.012 || L.AngularDistance(Left)>.012 ||
                       R.AngularDistance(Right)>.012)return false;
                    Ready=true;
                    UE_LOG(LogTemp,Display,TEXT("MARKET HEAD verified %s, scale %.3f"),*A->GetName(),Scale);
                }
                Curves(Node,E,Now,!Ready,Probe>=3 && Probe<8);
                ++Probe;
                if(!Ready)return true;
            }
            else Curves(Node,E,Now,false,false);
            const FQuat Q=(Skull*Align).GetNormalized();
            const FVector Centre=Neck+Skull.RotateVector(Eyes);
            const FTransform FaceWorld(Q,Centre-Q.RotateVector(EyeCentre*Scale),FVector(Scale));
            const FTransform Local=Mesh->GetComponentTransform().GetRelativeTransform(A->GetActorTransform());
            const FTransform Next=Local.Inverse()*FaceWorld;
            A->SetActorTransform(Next,false,nullptr,Leap(A,Next.GetLocation()));
            if(FVector::DistSquared(Mesh->GetComponentTransform().TransformPosition(EyeCentre),Centre)>.16)return false;
            Show(true);
            return true;
        }
    } PreviewHeads[5];
#endif
    void ResetMerchantHeads()
    {
#if WITH_EDITOR && WITH_EDITORONLY_DATA
        for(auto& Rig:PreviewHeads){Rig.Discard();Rig=FMerchantHeadRig{};}
#endif
    }
    void HideMerchantHead(int N)
    {
#if WITH_EDITOR && WITH_EDITORONLY_DATA
        PreviewHeads[N].Show(false);
#endif
    }
    void DriveMerchantHead(int N,FVector Neck,FQuat Skull,FVector Eyes,double Now)
    {
#if WITH_EDITOR && WITH_EDITORONLY_DATA
        static const bool Enabled=FParse::Param(FCommandLine::Get(),TEXT("MerchantHeadPreview"));
        if(!Enabled || !Active.IsValid())return;
        auto& Rig=PreviewHeads[N];
        if(Rig.Tried && !Rig.Actor.IsValid()){Rig.Show(false);return;}
        if((!Rig.Tried && !Rig.Start(Active.Get(),N,Merchants[N])) ||
           !Rig.Drive(Neck,Skull,Eyes,Portraits[N],Now))
        {
            Rig.Discard();
            UE_LOG(LogTemp,Display,TEXT("MARKET HEAD %d fallback, preview stage %d"),N,Rig.Probe);
        }
#endif
    }
