// Recorded, dressed characters standing in for a street walker and the five at the stall.
// Run with -NoVillager for the originals, -Villager=<id> to choose the walker, or
// -VillagerWho=<name> to choose who plays him.
    struct FExpression;
    struct FVillager
    {
        FString Who=TEXT("Salter");
        TWeakObjectPtr<UVillagerFace> Mind;
        TWeakObjectPtr<AActor> Actor;
        TWeakObjectPtr<UVillagerAnim> Anim;
        TWeakObjectPtr<USkeletalMeshComponent> Tunic;
        FVector Last=FVector::ZeroVector;
        double Yaw=0.,Speed=0.;
        bool Tried=false,Fresh=true;

        static USkeletalMeshComponent* Wear(AActor* A,USkeletalMeshComponent* Body,const FString& Who,const TCHAR* Part)
        {
            const FString Path=FString::Printf(TEXT("/Game/FirstCatch/Villagers/SKM_%s_%s.SKM_%s_%s"),*Who,Part,*Who,Part);
            if(!FPackageName::DoesPackageExist(FPackageName::ObjectPathToPackageName(Path)))return nullptr;
            USkeletalMesh* Mesh=LoadObject<USkeletalMesh>(nullptr,*Path);
            if(!Mesh){UE_LOG(LogTemp,Warning,TEXT("VILLAGER missing %s"),*Path);return nullptr;}
            auto* C=NewObject<USkeletalMeshComponent>(A);
            C->SetSkeletalMeshAsset(Mesh);
            C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            C->SetupAttachment(Body);
            C->RegisterComponent();
            C->SetLeaderPoseComponent(Body,true);
            return C;
        }
        bool Start(UWorld* World)
        {
            Tried=true;
            const FString Kind=FString::Printf(TEXT("/Game/MetaHumans/%s/BP_%s"),*Who,*Who);
            if(!World || !FPackageName::DoesPackageExist(Kind))return false;
            UClass* Class=LoadClass<AActor>(nullptr,*(Kind+TEXT(".BP_")+Who+TEXT("_C")));
            auto Clip=[this](const TCHAR* Name){return LoadObject<UAnimSequence>(nullptr,*FString::Printf(TEXT("/Game/FirstCatch/Villagers/A_%s_%s.A_%s_%s"),*Who,Name,*Who,Name));};
            auto *Idle=Clip(TEXT("Idle")),*Stride=Clip(TEXT("Walk"));
            if(!Class || !Idle || !Stride)
            {
                UE_LOG(LogTemp,Warning,TEXT("VILLAGER not packaged: class=%d idle=%d walk=%d"),Class!=nullptr,Idle!=nullptr,Stride!=nullptr);
                return false;
            }
            FActorSpawnParameters Params;
            Params.ObjectFlags|=RF_Transient;
            Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
            AActor* A=World->SpawnActor<AActor>(Class,FTransform::Identity,Params);
            if(!A)return false;
            Actor=A;
            A->SetActorEnableCollision(false);
            USkeletalMeshComponent *Body=nullptr,*Face=nullptr;
            TInlineComponentArray<USkeletalMeshComponent*> Meshes;
            A->GetComponents(Meshes);
            for(auto* M:Meshes)if(M && M->GetSkeletalMeshAsset())
                (M->GetBoneIndex(TEXT("FACIAL_C_Jaw"))<0?Body:Face)=M;
            if(!Body || !Face)return false;
            // Hair drawn strand by strand costs more than the rest of him together. The
            // card version starts at the second detail level, so everything starts there.
            if(auto* Detail=A->FindComponentByClass<ULODSyncComponent>())Detail->MinLOD=1;
            if(auto* Cards=IConsoleManager::Get().FindConsoleVariable(TEXT("r.HairStrands.UseCardsInsteadOfStrands")))Cards->Set(1);
            // Each comes with a place for a beard, a moustache and down, filled or not.
            TInlineComponentArray<UPrimitiveComponent*> Drawn;
            A->GetComponents(Drawn);
            for(auto* P:Drawn)
                if(const auto* Hair=FindFProperty<FObjectPropertyBase>(P->GetClass(),TEXT("GroomAsset")))
                {
                    if(!Hair->GetObjectPropertyValue_InContainer(P)){P->DestroyComponent();continue;}
                    // Rebuilding hair for ray tracing costs a lot, and only its bounced light would show.
                    P->SetVisibleInRayTracing(false);
                    if(P->GetName().StartsWith(TEXT("Eye")))P->SetCastShadow(false);
                }
            Body->SetAnimInstanceClass(UVillagerAnim::StaticClass());
            Anim=::Cast<UVillagerAnim>(Body->GetAnimInstance());
            if(!Anim.IsValid())return false;
            Anim->Idle=Idle;Anim->Walk=Stride;
            // Nobody breathes in time with the person beside them.
            Anim->IdleAt=Idle->GetPlayLength()*FMath::Frac(.37*Who.Len()+.071*Who[0]);
            // A recording run may have no picture, so his pose can't wait to be seen.
            if(FCString::Stristr(FCommandLine::Get(),TEXT("-VillagerRecord=")))
                Body->VisibilityBasedAnimTickOption=EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
            Tunic=Wear(A,Body,Who,TEXT("Tunic"));
            for(const TCHAR* Part:{TEXT("Belt"),TEXT("Sandals"),TEXT("Veil")})Wear(A,Body,Who,Part);
            Face->SetLeaderPoseComponent(nullptr,true);
            Face->SetAnimInstanceClass(UVillagerFace::StaticClass());
            Face->SetDisablePostProcessBlueprint(false);
            Face->AddTickPrerequisiteComponent(Body);
            Mind=::Cast<UVillagerFace>(Face->GetAnimInstance());
            if(Mind.IsValid())Mind->Body=Body;
            UE_LOG(LogTemp,Display,TEXT("VILLAGER ready %s rig=%d body=%s face=%s"),*Who,Face->GetPostProcessInstance()!=nullptr,*Body->GetSkeletalMeshAsset()->GetName(),*Face->GetSkeletalMeshAsset()->GetName());
            return true;
        }
        void Show(bool On)
        {
            AActor* A=Actor.Get();
            if(!A || A->IsHidden()!=On)return;
            A->SetActorHiddenInGame(!On);
            for(auto* C:A->GetComponents())if(auto* P=::Cast<UPrimitiveComponent>(C))P->SetComponentTickEnabled(On);
            Fresh=true;
        }
        // Twelve moments of the tunic's swing, worked out over this same walk.
        struct FSleeve{FName Name;int Side;FVector2D Place;};
        TArray<FSleeve> Sleeves;
        void Swing(float Dt)
        {
            auto* T=Tunic.Get();
            if(!T)return;
            constexpr int Steps=12;
            static const TArray<FName> Names=[]{TArray<FName> N;for(int I=0;I<Steps;++I)N.Add(*FString::Printf(TEXT("Step%02d"),I));return N;}();
            // His pose is about to move on by one frame, and the cloth goes with it.
            const double At=FMath::Frac(Anim->WalkAt+Dt*Anim->Pace)*Steps;
            const int Now=FMath::Min(int(At),Steps-1);
            const float Part=float(At-Now),Amount=FMath::Clamp(Anim->Mix/.68f,0.f,1.25f);
            for(int I=0;I<Steps;++I)
                T->SetMorphTarget(Names[I],Amount*(I==Now?1.f-Part:I==(Now+1)%Steps?Part:0.f),false);
            // Each stored sleeve is named for the arm and the place it was hung from. share() in Tools/villager_drape.py does the same.
            const auto* Body=::Cast<USkeletalMeshComponent>(T->GetAttachParent());
            if(!Body)return;
            if(!Sleeves.Num())
                for(const auto& M:T->GetSkeletalMeshAsset()->GetMorphTargets())
                {
                    TArray<FString> P;
                    if(M && M->GetName().StartsWith(TEXT("Reach")) && M->GetName().ParseIntoArray(P,TEXT("_"))==3)
                        Sleeves.Add({M->GetFName(),P[0].EndsWith(TEXT("R"))?1:0,FVector2D(FCString::Atod(*P[1]),FCString::Atod(*P[2]))/100.});
                }
            for(int S=0;S<2;++S)
            {
                static const FName Arm[2][2]={{TEXT("upperarm_l"),TEXT("lowerarm_l")},{TEXT("upperarm_r"),TEXT("lowerarm_r")}};
                const FVector D=(Body->GetBoneLocation(Arm[S][1],EBoneSpaces::ComponentSpace)-Body->GetBoneLocation(Arm[S][0],EBoneSpaces::ComponentSpace)).GetSafeNormal();
                const FVector2D Aim(FMath::Atan2(D.Y,-D.Z),D.X*(S?-1.:1.));
                const auto Near=[&Aim](const FVector2D& P){return 1./FMath::Square(((P-Aim)*FVector2D(1.,1.2)).SizeSquared()+.004);};
                double Sum=Near(FVector2D(0.,.12));
                for(const auto& Q:Sleeves)if(Q.Side==S)Sum+=Near(Q.Place);
                for(const auto& Q:Sleeves)if(Q.Side==S)T->SetMorphTarget(Q.Name,float(Near(Q.Place)/Sum)*(1.f-FMath::Min(Amount,1.f)),false);
            }
        }
        void Record() const
        {
            // -VillagerRecord=<file> writes his bones as played, for Tools/villager_drape.py.
            static FString File;
            static const bool On=FParse::Value(FCommandLine::Get(),TEXT("-VillagerRecord="),File);
            // At the stall, add -StallGestures and the trader's name with -VillagerTrader=<name>.
            static FString Trader;
            static const bool Stall=FParse::Value(FCommandLine::Get(),TEXT("-VillagerTrader="),Trader);
            auto* B=On && Anim->Act.On==Stall && (!Stall || Who==Trader)?Anim->GetSkelMeshComponent():nullptr;
            if(!B)return;
            FString Out=FString::Printf(TEXT("%.5f %.5f"),Anim->WalkAt,Anim->Mix);
            const auto& Bones=B->GetComponentSpaceTransforms();
            for(int I=0;I<Bones.Num();++I)
            {
                const FVector V=Bones[I].GetTranslation(),Z=Bones[I].GetScale3D();
                const FQuat Q=Bones[I].GetRotation();
                Out+=FString::Printf(TEXT(" %s %.4f %.4f %.4f %.6f %.6f %.6f %.6f %.4f %.4f %.4f"),*B->GetBoneName(I).ToString(),V.X,V.Y,V.Z,Q.X,Q.Y,Q.Z,Q.W,Z.X,Z.Y,Z.Z);
            }
            FFileHelper::SaveStringToFile(Out+TEXT("\n"),*File,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM,&IFileManager::Get(),FILEWRITE_Append);
        }
        void Place(const FVector& Feet,double Heading,float Dt)
        {
            AActor* A=Actor.Get();
            if(!A || !Anim.IsValid())return;
            const double Gone=FVector::Dist2D(Feet,Last);
            const double Turned=FMath::Abs(FMath::UnwindRadians(Heading-Yaw));
            if(Dt>0.)
            {
                // Turning on the spot takes small steps too.
                const double Now=(Fresh || Gone>120.)?0.:(Gone+13.*Turned)/Dt;
                Speed+=(Now-Speed)*(1.-FMath::Exp(-10.*Dt));
            }
            Fresh=false;Last=Feet;Yaw=Heading;
            static const bool Still=FParse::Param(FCommandLine::Get(),TEXT("VillagerStill"));
            if(Still)Speed=0.;
            Anim->Speed=Speed;
            Swing(Dt);
            Record();
            // The character faces +Y, and his soles are 1.3 cm thick.
            A->SetActorLocationAndRotation(Feet+FVector(0,0,1.3),FRotator(0,FMath::RadiansToDegrees(Heading)-90.,0));
        }
    } Villager,Traders[5];
    int VillagerId=-2;
    template<typename TParts>
    bool StandIn(const TParts& Parts,int Id,const FVector& Feet,double Heading,float Dt,const FExpression* Mood=nullptr)
    {
        if(VillagerId==-2)
        {
            FParse::Value(FCommandLine::Get(),TEXT("-VillagerWho="),Villager.Who);
            VillagerId=FParse::Param(FCommandLine::Get(),TEXT("NoVillager"))?-1:DefaultVillager;
            FParse::Value(FCommandLine::Get(),TEXT("-Villager="),VillagerId);
        }
        static const bool Scan=FParse::Param(FCommandLine::Get(),TEXT("VillagerScan"));
        if(Scan && FVector::Dist2D(Feet,Walk.Location)<900.)
            UE_LOG(LogTemp,Display,TEXT("NEAR id=%d x=%.0f y=%.0f z=%.1f yaw=%.2f from %.0f,%.0f"),Id,Feet.X,Feet.Y,Feet.Z,Heading,Walk.Location.X,Walk.Location.Y);
        static TAutoConsoleVariable<int32> Use(TEXT("Witness.Villager"),1,TEXT("Show the recorded villager"));
        if(Id==VillagerId && !Use.GetValueOnGameThread())return false;
        if(Id!=VillagerId || (!Villager.Tried && !Villager.Start(Parts.Num() && Parts[0].IsValid()?Parts[0]->GetWorld():nullptr)))return false;
        if(!Villager.Actor.IsValid() || Double(Villager.Who))return false;
        Villager.Place(Feet,Heading,Dt);
        if(Mood)Express(Villager,*Mood,Active->GetTimeSeconds());
        Villager.Show(true);
        for(const auto& P:Parts)if(P.IsValid() && !P->IsHidden())P->SetActorHiddenInGame(true);
        return true;
    }
    void StandDown(int Id,bool Show)
    {
        if(Id==VillagerId && !Show)Villager.Show(false);
    }
    // The walker borrows a face from the stall, so he stays away while that person is there.
    bool Double(const FString& Who)const
    {
        static const bool Asked=FCString::Stristr(FCommandLine::Get(),TEXT("-VillagerWho="))!=nullptr;
        if(Asked)return false;
        for(const auto& T:Traders)if(T.Who==Who && T.Actor.IsValid() && !T.Actor->IsHidden())return true;
        return false;
    }
    static constexpr int DefaultVillager=PierCount+11;
