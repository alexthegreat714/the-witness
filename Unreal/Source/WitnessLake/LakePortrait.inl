#include "UObject/SoftObjectPath.h"

// Only the small set of full skeletal traders created by UpdateTraders.
// Preserve the body animation, counter contacts and garment leader.
namespace LakePortraitDetail
{
    template<class T> T* Asset(const FString& Path)
    {
        return LakeTraderStream::Resident<T>(Path);
    }

    static int32 Section(const USkeletalMesh& Mesh,int32 Part)
    {
        const FName Slot(*FString::Printf(TEXT("Part%d"),Part));
        return Mesh.GetMaterials().IndexOfByPredicate([Slot](const FSkeletalMaterial& M){return M.MaterialSlotName==Slot;});
    }

    static FTransform Bind(const USkeletalMesh& Mesh,const FName Joint)
    {
        const auto& Bones=Mesh.GetRefSkeleton();
        const int32 Index=Bones.FindBoneIndex(Joint);
        return Index==INDEX_NONE?FTransform::Identity:FAnimationRuntime::GetComponentSpaceTransformRefPose(Bones,Index);
    }

    // A static groom follows the skull, which leaves it hovering when the lip
    // or eyebrows move. Measure expression displacement in the skull's frame
    // after the MetaHuman post-process. Keep the authored card orientation.
    // These parts stay attached to Body so RemoveTrader removes them too.
    static void FollowExpression(USkeletalMeshComponent* Detail,UStaticMeshComponent* Piece,
        const FString& Style)
    {
        if(!Detail||!Piece||!Piece->IsRegistered()||!Detail->GetSkeletalMeshAsset())return;
        const bool Brow=Style.StartsWith(TEXT("Eyebrows_"));
        const bool Chin=Style.StartsWith(TEXT("Beard_"));
        if(!Brow&&!Chin&&!Style.StartsWith(TEXT("Mustache_")))return;
        const FName Head(TEXT("head"));
        const FName A(Brow?TEXT("FACIAL_L_ForeheadMid1"):Chin?TEXT("FACIAL_C_Chin"):TEXT("FACIAL_C_LipUpper"));
        const FName B(Brow?TEXT("FACIAL_R_ForeheadMid1"):Chin?TEXT("FACIAL_C_LipLower"):TEXT("FACIAL_C_LipUpperSkin"));
        const int32 H=Detail->GetBoneIndex(Head),I=Detail->GetBoneIndex(A),J=Detail->GetBoneIndex(B);
        if(H<0||I<0||J<0)return;
        const auto& Face=*Detail->GetSkeletalMeshAsset();
        const auto Skull=Bind(Face,Head);
        const double Mix=Brow?.5:Chin?.28:.35;
        const FVector Rest=Skull.InverseTransformPosition(FMath::Lerp(
            Bind(Face,A).GetLocation(),Bind(Face,B).GetLocation(),Mix));
        const FVector Origin=Piece->GetRelativeLocation();
        const double Response=Chin?.70:Brow?.92:.86;
        // A missing or collapsed LOD joint should never drag a card across
        // the face. Limit travel in centimetres, within the cheek overlap.
        const double Travel=Chin?.76:Brow?.42:.31;
        const TWeakObjectPtr<USkeletalMeshComponent> WeakFace(Detail);
        const TWeakObjectPtr<UStaticMeshComponent> WeakPiece(Piece);
        Detail->RegisterOnBoneTransformsFinalizedDelegate(FOnBoneTransformsFinalizedMultiCast::FDelegate::CreateLambda(
            [WeakFace,WeakPiece,Origin,H,I,J,Mix,Response,Rest,Travel]()
            {
                auto* Source=WeakFace.Get();
                auto* Part=WeakPiece.Get();
                if(!Source||!Part||!Part->IsRegistered())return;
                FVector Shift=FVector::ZeroVector;
                const auto& Pose=Source->GetComponentSpaceTransforms();
                if(Source->GetForcedLOD()==2&&Pose.IsValidIndex(H)&&Pose.IsValidIndex(I)&&Pose.IsValidIndex(J))
                {
                    const auto Mark=FMath::Lerp(Pose[I].GetLocation(),Pose[J].GetLocation(),Mix);
                    const auto Delta=Pose[H].InverseTransformPosition(Mark)-Rest;
                    if(!Delta.ContainsNaN()&&Delta.SizeSquared()<4.)
                        Shift=(Delta*Response).GetClampedToMaxSize(Travel);
                }
                // Absolute bind offset prevents any drift over repeated speech.
                if(!Part->GetRelativeLocation().Equals(Origin+Shift,.006))
                    Part->SetRelativeLocation(Origin+Shift);
            }));
    }

    // The crowd mesh includes an opaque LOD5 helmet under LOD3 strips.
    // At a nearby stall stream the native groom once, on promotion. Keep
    // the crowd layers intact until both the mesh and material are ready.
    static void NativeCards(USkeletalMeshComponent* Body,USkeletalMeshComponent* Detail,USkeletalMesh* Face,const TCHAR* Kind,
        const FString& Label,int32 Slot,int32 CapSlot)
    {
        const FString Prefix=FString::Printf(TEXT("MI_%s_"),Kind);
        if(!Label.StartsWith(Prefix)||Label.EndsWith(TEXT("_Cap")))return;
        const FString Style=Label.Mid(Prefix.Len());
        const bool Scalp=Style.StartsWith(TEXT("Hair_"));
        if(!Scalp&&!Style.StartsWith(TEXT("Beard_"))&&!Style.StartsWith(TEXT("Mustache_"))&&
            !Style.StartsWith(TEXT("Eyebrows_")))return;
        const FName Head(TEXT("head"));
        const FTransform Skull=Bind(*Face,Head);
        if(Skull.GetLocation().Z<100.)return;
        const FString MeshName=Style+TEXT("_CardsMesh_Group0_LOD0");
        const FSoftObjectPath Path(FString::Printf(TEXT("/Game/MetaHumans/%s/Grooms/%s.%s"),Kind,*MeshName,*MeshName));
        const TWeakObjectPtr<USkeletalMeshComponent> Weak(Body);
        const TWeakObjectPtr<USkeletalMeshComponent> WeakFace(Detail);
        // All pieces are authored in full reference space. A single rigid
        // attachment uses the same head pose and lifetime as the live tunic.
        auto Install=[Weak,WeakFace,Style,Skull,Slot,CapSlot,Scalp,Head](const FSoftObjectPath&,UObject* Loaded)
        {
            auto* Parent=Weak.Get();
            auto* Mesh=Cast<UStaticMesh>(Loaded);
            if(!Parent||!Parent->IsRegistered()||!Mesh||Mesh->GetBounds().Origin.Z<100.)return;
            auto* Mat=Parent->GetMaterial(Slot);
            if(!Mat||!Mesh->GetStaticMaterials().Num())return;
            auto* Part=NewObject<UStaticMeshComponent>(Parent->GetOwner());
            Part->SetMobility(EComponentMobility::Movable);
            Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Part->SetGenerateOverlapEvents(false);
            Part->SetCanEverAffectNavigation(false);
            Part->SetStaticMesh(Mesh);
            Part->SetCastShadow(Scalp);
            Part->SetVisibleInRayTracing(false);
            Part->SetupAttachment(Parent,Head);
            FTransform CardRel=Skull.Inverse();
            if(Style.StartsWith(TEXT("Eyebrows_")))
            {
                const FVector C0=Mesh->GetBounds().Origin;
                const FVector B0=CardRel.TransformPosition(C0);
                CardRel.SetScale3D(CardRel.GetScale3D()*FVector(1.,1.,.72));
                CardRel.AddToTranslation(B0-CardRel.TransformPosition(C0));
            }
            Part->SetRelativeTransform(CardRel);
            for(int32 I=0;I<Mesh->GetStaticMaterials().Num();++I)Part->SetMaterial(I,Mat);
            Part->RegisterComponent();
            if(!Part->IsRegistered()){Part->DestroyComponent();return;}
            if(!Scalp)FollowExpression(WeakFace.Get(),Part,Style);
            Parent->ShowMaterialSection(Slot,Slot,false,0);
            if(CapSlot!=INDEX_NONE)Parent->ShowMaterialSection(CapSlot,CapSlot,false,0);
            if(FParse::Param(FCommandLine::Get(),TEXT("CraftCheck")))
                UE_LOG(LogTemp,Display,TEXT("TOWN FIBRE %s slot=%d cap=%d"),*Mesh->GetName(),Slot,CapSlot);
        };
        if(UObject* Ready=Path.ResolveObject())Install(Path,Ready);
        else Path.LoadAsync(FLoadSoftObjectPathAsyncDelegate::CreateLambda(MoveTemp(Install)));
    }

    // Groom card vertices are in the donor's full component space, including
    // the height from the floor. Remove it once. A beard also needs the actual
    // chin / upper lip offset between skulls, even with an identical rig.
    static bool Cards(USkeletalMeshComponent* Body,USkeletalMeshComponent* Detail,USkeletalMesh* Face,const TCHAR* Donor,
        const TCHAR* Style,FName Anchor,const FLinearColor& Tint,FName Other=NAME_None,double Weight=.5)
    {
        const FString Base=FString::Printf(TEXT("/Game/MetaHumans/%s/"),Donor);
        auto* Source=Asset<USkeletalMesh>(Base+FString::Printf(TEXT("Face/SKM_%s_FaceMesh"),Donor));
        auto* Mesh=Asset<UStaticMesh>(Base+FString::Printf(TEXT("Grooms/%s_CardsMesh_Group0_LOD0"),Style));
        auto* Mat=Asset<UMaterialInterface>(FString::Printf(TEXT("/Game/LakeRegion/People/MI_%s_%s"),Donor,Style));
        if(!Source||!Mesh||!Mat)return false;
        const FName Head(TEXT("head"));
        const FTransform Skull=Bind(*Source,Head);
        if(Skull.GetLocation().Z<100.||Mesh->GetBounds().Origin.Z<100.)return false;
        FTransform Relative=Skull.Inverse();
        if(Anchor==Head&&!FCString::Strcmp(Style,TEXT("Hair_M_Layered")))
        {
            const FTransform Target=Bind(*Face,Head);
            Relative.AddToTranslation(Target.InverseTransformVectorNoScale(FVector(0,1.55,-1.25)));
        }
        if(Anchor!=Head)
        {
            const FTransform Target=Bind(*Face,Head);
            const FVector Here=Bind(*Face,Anchor).GetLocation(),There=Bind(*Source,Anchor).GetLocation();
            if(Here.Z<100.||There.Z<100.)return false;
            FVector Shift=Target.InverseTransformPosition(Here)-Skull.InverseTransformPosition(There);
            if(!Other.IsNone())
            {
                // Fit a pair of landmarks in head space. The cheeks and the
                // lip line move relative to the chin between donor skulls.
                const FVector A=Bind(*Face,Other).GetLocation(),B=Bind(*Source,Other).GetLocation();
                if(A.Z<100.||B.Z<100.)return false;
                Shift=FMath::Lerp(Shift,Target.InverseTransformPosition(A)-Skull.InverseTransformPosition(B),Weight);
            }
            // An incompatible donor should leave the original cards in place.
            if(Shift.SizeSquared()>9.)return false;
            Relative.AddToTranslation(Shift);
            if(Anchor==TEXT("FACIAL_C_Chin")&&Face->GetName()==TEXT("SKM_Clerk_FaceMesh")&&
                Source->GetName()==TEXT("SKM_Cook_FaceMesh"))
            {
                // The Cook jaw is wider than the Clerk's. Scale in donor
                // component X around the head origin, then rotate in local
                // head space using the fit to both cheeks, chin and lower lip.
                #include "LakePortraitFit.inl"
                const FQuat Q=FitTurn*Skull.GetRotation().Inverse();
                const FVector Scale(FitWidth,1.,1.);
                Relative=FTransform(Q,FitOffset-Q.RotateVector(Skull.GetLocation()*Scale),Scale);
            }
            if(Anchor==TEXT("FACIAL_L_ForeheadMid1"))
            {
                // The dense card fringe falls below the landmark on the Clerk.
                // Thin the fringe vertically about its own centre, then clear
                // the eyelid by 2 mm. Transform the lift into local head space.
                const FVector Centre=Mesh->GetBounds().Origin;
                const FVector Before=Relative.TransformPosition(Centre);
                Relative.SetScale3D(Relative.GetScale3D()*FVector(1.,1.,.83));
                Relative.AddToTranslation(Before-Relative.TransformPosition(Centre)
                    +Target.InverseTransformVectorNoScale(FVector(0,0,.20)));
            }
        }
        auto* C=NewObject<UStaticMeshComponent>(Body->GetOwner());
        C->SetMobility(EComponentMobility::Movable);
        C->SetStaticMesh(Mesh);
        C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        C->SetVisibleInRayTracing(false);
        C->SetCastShadow(Anchor==Head);
        C->SetupAttachment(Body,Head);
        C->SetRelativeTransform(Relative);
        auto* Hair=UMaterialInstanceDynamic::Create(Mat,C);
        Hair->SetVectorParameterValue(TEXT("Brown"),Tint);
        for(int32 I=0;I<Mesh->GetStaticMaterials().Num();++I)C->SetMaterial(I,Hair);
        C->RegisterComponent();
        if(Anchor!=Head)FollowExpression(Detail,C,Style);
        return C->IsRegistered();
    }
}

static void LakePortrait(USkeletalMeshComponent* Body,ULakeIdle* Drive,const FDweller& D,const TCHAR* Kind)
{
    using namespace LakePortraitDetail;
    if(!Body||!Drive)return;
    if(D.Work==TEXT("fishmonger"))Body->ComponentTags.AddUnique(TEXT("LakeFishGuard"));
    else if(D.Work==TEXT("potter"))Body->ComponentTags.AddUnique(TEXT("LakeClayGuard"));
    if(FParse::Param(FCommandLine::Get(),TEXT("LakeSimpleTraders")))return;
    auto* Combined=Body->GetSkeletalMeshAsset();
    if(!Combined||Body->GetBoneIndex(TEXT("head"))==INDEX_NONE)return;
    const int32 FaceSlot=Section(*Combined,0),Eyes=Section(*Combined,2);
    if(FaceSlot==INDEX_NONE||Eyes==INDEX_NONE)return;
    const FString Base=FString::Printf(TEXT("/Game/MetaHumans/%s/"),Kind);
    auto* Face=Asset<USkeletalMesh>(Base+FString::Printf(TEXT("Face/SKM_%s_FaceMesh"),Kind));
    if(!Face||Face->GetRefSkeleton().FindBoneIndex(TEXT("FACIAL_C_Jaw"))==INDEX_NONE)return;
    auto* Detail=NewObject<USkeletalMeshComponent>(Body->GetOwner());
    Detail->SetMobility(EComponentMobility::Movable);
    Detail->SetSkeletalMeshAsset(Face);
    Detail->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Detail->SetupAttachment(Body);
    Detail->SetForceDisableNanite(true);
    // Use the first card-compatible facial LOD for close interaction.
    // The body uses the same head/neck joints at every distance.
    Detail->OverrideMinLOD(1);
    Detail->RegisterComponent();
    Detail->AddTickPrerequisiteComponent(Body);
    Detail->SetAnimInstanceClass(ULakeFacial::StaticClass());
    Detail->SetDisablePostProcessBlueprint(false);
    Detail->VisibilityBasedAnimTickOption=EVisibilityBasedAnimTickOption::OnlyTickPoseWhenRendered;
    auto* Rig=Cast<ULakeFacial>(Detail->GetAnimInstance());
    if(!Rig||!Detail->GetPostProcessInstance()){Detail->DestroyComponent();return;}
    Rig->Body=Body;
    Rig->Seed=float(FResidentTurn::Vary(Drive->Person,411));
    Rig->StartBlink();
    // OverrideMinLOD sets a floor on the LOD index. A small face can still
    // fall back to the quarter-density normal map while serving the player.
    // Retain the first card-compatible LOD for a close, on-axis exchange.
    // Reuse the final pose update so a hidden trader has no extra tick.
    const TWeakObjectPtr<USkeletalMeshComponent> Portrait(Detail);
    static const bool TracePortrait=FParse::Param(FCommandLine::Get(),TEXT("CraftCheck"));
    Detail->RegisterOnBoneTransformsFinalizedDelegate(FOnBoneTransformsFinalizedMultiCast::FDelegate::CreateLambda(
        [Portrait]()
        {
            USkeletalMeshComponent* Mesh=Portrait.Get();
            if(!Mesh||!Mesh->GetWorld())return;
            const APlayerController* Viewer=Mesh->GetWorld()->GetFirstPlayerController();
            if(!Viewer||!Viewer->PlayerCameraManager)return;
            const bool Held=Mesh->GetForcedLOD()==2;
            const FVector Ray=Mesh->GetSocketLocation(TEXT("head"))-Viewer->PlayerCameraManager->GetCameraLocation();
            const double Sq=Ray.SizeSquared();
            const double Reach=Held?390.:335.;
            const double Cone=Held?.76:.83;
            const bool NearEye=Sq<Reach*Reach&&
                FVector::DotProduct(Viewer->PlayerCameraManager->GetCameraRotation().Vector(),Ray)>Cone*FMath::Sqrt(Sq);
            if(NearEye==Held)return;
            // SetForcedLOD takes a one-based level. Zero restores automatic selection.
            Mesh->SetForcedLOD(NearEye?2:0);
            if(TracePortrait)UE_LOG(LogTemp,Display,TEXT("TOWN CLOSE %s prior=%d held=%d cm=%.1f"),
                *GetNameSafe(Mesh->GetSkeletalMeshAsset()),Mesh->GetPredictedLODLevel(),int32(NearEye),FMath::Sqrt(Sq));
        }));
    // Leave Role unset. Physical acting at the counter must never turn this
    // vendor into the speaker for a nearby mission sharing a first name.
    Drive->Face=Rig;
    Body->ShowMaterialSection(FaceSlot,FaceSlot,false,0);
    Body->ShowMaterialSection(Eyes,Eyes,false,0);
    const bool Nahum=D.Name==TEXT("Nahum")&&D.Kind==4;
    const bool Chelub=D.Name==TEXT("Chelub")&&D.Kind==3;
    const bool Libni=D.Name==TEXT("Libni")&&D.Kind==4;
    const bool Pottery=D.Work==TEXT("potter");
    // One complexion for the head, neck and arms at every baked LOD.
    // Preserve the authored melanin map, pore direction and specular mask.
    const float Sun=Chelub?.96f:Nahum?.92f:Libni?.18f:float(FResidentTurn::Vary(Drive->Person,419));
    const float Grain=float(FResidentTurn::Vary(Drive->Person,421));
    const auto SkinFinish=[Sun,Grain](UMaterialInstanceDynamic* MID)
    {
        if(!MID)return;
        MID->SetVectorParameterValue(TEXT("Basecolor Global Multiply Post-Bake"),
            FLinearColor(1.f-.092f*Sun,1.f-.154f*Sun,1.f-.198f*Sun));
        // Preserve differences between the naturally oily and dry areas.
        // Attenuate shiny pore recesses independently of cheekbone highlights.
        MID->SetScalarParameterValue(TEXT("Roughness Global Offset Post-Bake"),.009f+.015f*Grain);
        MID->SetScalarParameterValue(TEXT("Specular Global Multiply Post-Bake"),.95f-.055f*Sun);
        MID->SetScalarParameterValue(TEXT("Scatter Distance Global Multiply Post-Bake"),.94f-.045f*Sun);
        MID->SetScalarParameterValue(TEXT("Normal Global Strength Post-Bake"),1.085f+.085f*Grain);
        MID->SetScalarParameterValue(TEXT("Micro Skin Normal Strength"),.83f+.105f*Grain);
        MID->SetScalarParameterValue(TEXT("Micro Skin Cavity Specular Multiply"),.51f+.045f*Grain);
    };
    // The paired eyes share one iris and pupil prescription. Leave each
    // side's authored sclera map, UV rotation and gaze rig untouched.
    const float Iris=float(FResidentTurn::Vary(Drive->Person,427));
    for(int32 I=0;I<Detail->GetNumMaterials();++I)
    {
        auto* Mat=Detail->GetMaterial(I);
        if(!Mat)continue;
        const FString Label=Mat->GetName();
        if(Label.Contains(TEXT("Face_Skin_Baked")))
            SkinFinish(Detail->CreateDynamicMaterialInstance(I,Mat));
        else if(Label==TEXT("MI_EyeL_Baked")||Label==TEXT("MI_EyeR_Baked"))
        {
            if(auto* Eye=Detail->CreateDynamicMaterialInstance(I,Mat))
            {
                Eye->SetScalarParameterValue(TEXT("Pupil Dilation"),.64f+.075f*Iris);
                Eye->SetScalarParameterValue(TEXT("Cornea Roughness"),.086f+.016f*Iris);
                Eye->SetScalarParameterValue(TEXT("Iris Normal Strength"),1.055f+.065f*Iris);
                Eye->SetVectorParameterValue(TEXT("Iris Color Multiply"),
                    FLinearColor(1.18f+.24f*Iris,1.08f+.22f*Iris,1.02f+.08f*Iris));
                // Each sclera is already tinted in the baked eye instance.
            }
        }
        else if(Label==TEXT("MI_Face_EyeShell"))
        {
            if(auto* Shell=Detail->CreateDynamicMaterialInstance(I,Mat))
            {
                Shell->SetScalarParameterValue(TEXT("Blur Size"),.054f);
                Shell->SetScalarParameterValue(TEXT("ShadowMultiply"),.275f);
            }
        }
        else if(Label==TEXT("MI_Face_Eyelashes")||Label==TEXT("MI_Face_EyelashesHiLODs"))
        {
            if(auto* Lashes=Detail->CreateDynamicMaterialInstance(I,Mat))
            {
                Lashes->SetScalarParameterValue(TEXT("Roughness"),.39f+.05f*Grain);
                Lashes->SetScalarParameterValue(TEXT("HairMelanin"),.44f+.13f*Sun);
            }
        }
    }
    const int32 SkinSlot=Section(*Combined,1);
    if(SkinSlot!=INDEX_NONE)
        if(auto* Skin=Asset<UMaterialInterface>(Base+TEXT("Body/Materials/MI_Body_Baked_VT")))
            SkinFinish(Body->CreateDynamicMaterialInstance(SkinSlot,Skin));

    // Nahum and Libni share the Clerk body. Give Nahum swept layered locks
    // and a short beard, keep Libni's close cut and clean jaw. The other
    // sellers retain their own hairline, cap, veil and eyebrow placement.
    const FLinearColor Tint=Chelub?FLinearColor(.28f,.26f,.23f):Nahum?FLinearColor(.055f,.030f,.017f):
        Libni?FLinearColor(.041f,.025f,.016f):Pottery?FLinearColor(.065f,.041f,.029f):
        FLinearColor(.036f,.023f,.014f)*(1.f+Rig->Seed*.73f);
    const bool Hair=Nahum&&Cards(Body,Detail,Face,TEXT("Salter"),TEXT("Hair_M_Layered"),TEXT("head"),Tint);
    const bool Beard=Nahum&&Cards(Body,Detail,Face,TEXT("Cook"),TEXT("Beard_S_Full"),TEXT("FACIAL_C_Chin"),
        Tint*1.28f,TEXT("FACIAL_C_LipLower"),.38);
    const bool Lip=Beard&&Cards(Body,Detail,Face,TEXT("Cook"),TEXT("Mustache_S_Full"),TEXT("FACIAL_C_LipUpper"),Tint*1.32f);
    bool Brows=false;
    for(int32 I=0;I<Combined->GetMaterials().Num();++I)
    {
        auto* Mat=Body->GetMaterial(I);
        if(!Mat)continue;
        const FString Label=Mat->GetName();
        if(Hair&&Label.Contains(TEXT("_Hair_"))){Body->ShowMaterialSection(I,I,false,0);continue;}
        if(Nahum&&Label.Contains(TEXT("_Eyebrows_")))
        {
            Brows=Brows||Cards(Body,Detail,Face,TEXT("Cook"),TEXT("Eyebrows_M_Unruly"),
                TEXT("FACIAL_L_ForeheadMid1"),FLinearColor(.086f,.051f,.031f),TEXT("FACIAL_R_ForeheadMid1"));
            if(Brows){Body->ShowMaterialSection(I,I,false,0);continue;}
        }
        if(Label.Contains(TEXT("_Hair_"))||Label.Contains(TEXT("_Beard_"))||
           Label.Contains(TEXT("_Mustache_"))||Label.Contains(TEXT("_Eyebrows_")))
        {
            const bool Cap=Label.EndsWith(TEXT("_Cap"));
            const bool BeardLine=Label.Contains(TEXT("_Beard_"))||Label.Contains(TEXT("_Mustache_"));
            if(auto* Fiber=Body->CreateDynamicMaterialInstance(I,Mat))
            {
                const bool BrowSlot=Label.Contains(TEXT("_Eyebrows_"));
                const FLinearColor UseTint=(Chelub&&BrowSlot)?FLinearColor(.085f,.076f,.068f):Tint;
                Fiber->SetVectorParameterValue(TEXT("Brown"),UseTint*(Cap?(Chelub&&BrowSlot?.55f:.81f):BeardLine?1.32f:1.f));
            }
            if(!Cap)
            {
                const FString CapName=Label+TEXT("_Cap");
                const int32 CapSlot=Combined->GetMaterials().IndexOfByPredicate([&](const FSkeletalMaterial& M)
                    {return M.MaterialInterface&&M.MaterialInterface->GetName()==CapName;});
                NativeCards(Body,Detail,Face,Kind,Label,I,CapSlot);
            }
        }
    }
    if(FParse::Param(FCommandLine::Get(),TEXT("LakeMotionTest"))||FParse::Param(FCommandLine::Get(),TEXT("CraftCheck")))
        UE_LOG(LogTemp,Display,TEXT("TOWN PORTRAIT %s %s face=%s rig=%s hair=%d beard=%d lip=%d brows=%d"),
            *D.Name,Kind,*Face->GetName(),*GetNameSafe(Detail->GetPostProcessInstance()),int32(Hair),int32(Beard),int32(Lip),int32(Brows));
}
