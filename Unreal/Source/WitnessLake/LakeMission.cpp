#include "LakeMission.h"
#include "Townsfolk.h"
#include "LakeFacial.h"
#include "LakeStep.h"
#include "LandscapeHeightfieldCollisionComponent.h"
#include "LakeSound.h"
#include "LakeRegion.h"
#include "LakeTitle.h"
#include "LakeStory.h"
#include "Algo/Count.h"
#include "Algo/Reverse.h"
#include "Animation/AnimSequence.h"
#include "Animation/AnimSingleNodeInstance.h"
#include "Animation/MorphTarget.h"
#include "Camera/CameraComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/VolumetricCloudComponent.h"
#include "LakeFabricSurface.h"
#include "Components/LODSyncComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "DynamicMesh/DynamicMesh3.h"
#include "DynamicMesh/DynamicMeshAttributeSet.h"
#include "DynamicMesh/MeshNormals.h"
#include "DynamicRHI.h"
#include "Engine/DirectionalLight.h"
#include "Engine/PostProcessVolume.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/SkyLight.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "LakeTerrain.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Misc/PackageName.h"
#include "RenderTimer.h"
#include "UnrealClient.h"

namespace
{
    constexpr float Side=.4f,StepUp=.42f;          // the walking map's squares, and what a man steps onto, in metres
    constexpr float TownCos=.8746197f,TownSin=.4848096f;
    // Heading, length in metres, share of the height, phase. M_LakeSwell in lake_region_build.py holds the same four.
    struct FSwell{float Turn,Long,High,Phase;};
    constexpr FSwell Swells[4]={{10,17,.42f,0},{-25,9.5f,.24f,1.7f},{35,5.3f,.13f,4.1f},{0,31,.21f,2.6f}};
}
FLakeMood LakeMood(float SunPitch,float SunYaw,float Sun,float Moon,float Sky,float Bias,float Stars,float Rain,float Swell,float Haze)
{
    FLakeMood M;M.SunPitch=SunPitch;M.SunYaw=SunYaw;M.Sun=Sun;M.Moon=Moon;M.Sky=Sky;M.Bias=Bias;M.Stars=Stars;M.Rain=Rain;M.Swell=Swell;M.Haze=Haze;return M;
}
UStaticMesh* LakeKit(const TCHAR* Name){return LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("/Game/LakeRegion/Capernaum/SM_%s.SM_%s"),Name,Name));}

FLakeMood FLakeMood::Toward(const FLakeMood& To,float A) const
{
    const auto L=[A](float X,float Y){return FMath::Lerp(X,Y,A);};
    return LakeMood(L(SunPitch,To.SunPitch),L(SunYaw,To.SunYaw),L(Sun,To.Sun),L(Moon,To.Moon),L(Sky,To.Sky),L(Bias,To.Bias),L(Stars,To.Stars),L(Rain,To.Rain),L(Swell,To.Swell),L(Haze,To.Haze));
}

// ---- finding the way ----
int32 FLakePaths::Cell(FVector2D At) const
{
    const int32 X=FMath::FloorToInt((At.X-Low.X)/Side),Y=FMath::FloorToInt((At.Y-Low.Y)/Side);
    return X>=0&&Y>=0&&X<Wide&&Y<Deep?Y*Wide+X:-1;
}
void FLakePaths::Build(UWorld* World,const ALakeMission& Of,FVector2D From,FVector2D To)
{
    const double Began=FPlatformTime::Seconds();
    Low=From;Wide=FMath::CeilToInt((To.X-From.X)/Side);Deep=FMath::CeilToInt((To.Y-From.Y)/Side);
    High.Init(-1e6,Wide*Deep);Free.Init(0,Wide*Deep);Tight.Init(0,Wide*Deep);
    TArray<ALandscapeProxy*,TInlineAllocator<4>> Lands;
    for(TActorIterator<ALandscapeProxy> It(World);It;++It)if(IsLakePlaySurface(**It))Lands.Add(*It);
    FCollisionQueryParams Skip;if(const APlayerController* PC=World->GetFirstPlayerController())Skip.AddIgnoredActor(PC->GetPawn());
    for(int32 Y=0;Y<Deep;++Y)for(int32 X=0;X<Wide;++X)
    {
        const FVector2D At=Of.Town(FVector2D(Low.X+(X+.5f)*Side,Low.Y+(Y+.5f)*Side));
        float Earth=-1e6;
        for(const ALandscapeProxy* Land:Lands)if(const TOptional<float> Z=Land->GetHeightAtLocation(FVector(At,0))){Earth=*Z;break;}
        if(Earth<-60)continue;
        Earth=FMath::Max(Earth,Of.Perch);
        // From under a door's lintel, so that doorways are open and walls are not.
        FHitResult Hit;
        // As wide as a foot, so a crack between two stones is not a pit.
        if(!World->SweepSingleByChannel(Hit,FVector(At,Earth+165),FVector(At,Earth-60),FQuat::Identity,ECC_Pawn,FCollisionShape::MakeSphere(13),Skip)||Hit.bStartPenetrating)continue;
        High[Y*Wide+X]=Hit.ImpactPoint.Z;Free[Y*Wide+X]=1;
    }
    const TArray<uint8> Bare=Free;
    for(int32 Y=0;Y<Deep;++Y)for(int32 X=0;X<Wide;++X)
    {
        const int32 I=Y*Wide+X;if(!Bare[I])continue;
        for(int32 V=-1;V<=1;++V)for(int32 U=-1;U<=1;++U)
        {
            const int32 P=X+U,Q=Y+V,J=Q*Wide+P;if(P<0||Q<0||P>=Wide||Q>=Deep||!Bare[J]||FMath::Abs(High[J]-High[I])>StepUp*100*(U&&V?1.4f:1))++Tight[I];
        }
        // The top of a jar or a bench is no place to walk.
        if(Tight[I]>=8)Free[I]=0;
    }
    if(FParse::Param(FCommandLine::Get(),TEXT("LakePathMap")))
    {
        // For Tools/lake_path_map.py: the squares' heights in cm, then what is open.
        TArray<uint8> Out0;Out0.Append(reinterpret_cast<const uint8*>(High.GetData()),High.Num()*4);Out0.Append(Free);
        FFileHelper::SaveArrayToFile(Out0,*(FPaths::ProjectSavedDir()/FString::Printf(TEXT("walking_%d_%d.bin"),Wide,Deep)));
    }
    UE_LOG(LogTemp,Display,TEXT("NIGHT walking map %d by %d in %.2f s, %d open"),Wide,Deep,FPlatformTime::Seconds()-Began,int32(Algo::Count(Free,uint8(1))));
}
float FLakePaths::Height(FVector2D At) const
{
    const int32 I=Cell(At);if(I<0)return 0;
    const FVector2D P=(At-Low)/Side-FVector2D(.5,.5);const int32 X=FMath::FloorToInt(P.X),Y=FMath::FloorToInt(P.Y);float Sum=0,Whole=0;
    for(int32 K=0;K<4;++K)
    {
        const int32 U=X+(K&1),V=Y+(K>>1);if(U<0||V<0||U>=Wide||V>=Deep)continue;
        const int32 J=V*Wide+U;if(!Free[J]||FMath::Abs(High[J]-High[I])>StepUp*100)continue;
        const float W=(1-FMath::Abs(P.X-U))*(1-FMath::Abs(P.Y-V));Sum+=W*High[J];Whole+=W;
    }
    return Whole>.01f?Sum/Whole:High[I];
}
bool FLakePaths::Save(const FString& File,float Base) const
{
    TArray<uint8> Out;const auto Put=[&Out](const void* P,int32 N){Out.Append(static_cast<const uint8*>(P),N);};
    const float Corner[2]={float(Low.X),float(Low.Y)};const int32 Size[2]={Wide,Deep};Put(Corner,8);Put(Size,8);
    // Two bytes hold 40 m either way. A town on a hill above the lake is measured from halfway up.
    float Least=1e6,Most=-1e6;for(int32 I=0;I<High.Num();++I)if(Free[I]){Least=FMath::Min(Least,High[I]);Most=FMath::Max(Most,High[I]);}
    if(Least<Base-3990||Most>Base+3990)Base=(Least+Most)/2;
    TArray<int16> H;for(const float Z:High)H.Add(int16(FMath::Clamp((Z-Base)*8,-32000.f,32000.f)));Put(H.GetData(),H.Num()*2);Put(Free.GetData(),Free.Num());Put(Tight.GetData(),Tight.Num());if(Base)Put(&Base,4);
    return FFileHelper::SaveArrayToFile(Out,*File);
}
bool FLakePaths::Load(const FString& File)
{
    TArray<uint8> In;if(!FFileHelper::LoadFileToArray(In,*File,FILEREAD_Silent)||In.Num()<16)return false;
    const float* Corner=reinterpret_cast<const float*>(In.GetData());const int32* Size=reinterpret_cast<const int32*>(In.GetData()+8);
    Low=FVector2D(Corner[0],Corner[1]);Wide=Size[0];Deep=Size[1];const int32 N=Wide*Deep;if(In.Num()!=16+N*4&&In.Num()!=20+N*4)return false;
    const float Base=In.Num()==20+N*4?*reinterpret_cast<const float*>(In.GetData()+16+N*4):0;
    High.SetNumUninitialized(N);const int16* H=reinterpret_cast<const int16*>(In.GetData()+16);for(int32 I=0;I<N;++I)High[I]=H[I]>-32000?Base+H[I]/8.f:-1e5f;
    Free=TArray<uint8>(In.GetData()+16+N*2,N);Tight=TArray<uint8>(In.GetData()+16+N*3,N);
    return true;
}
int32 FLakePaths::Beside(FVector2D At) const
{
    int32 Best=-1;float Near=1e9;
    for(int32 V=-6;V<=6;++V)for(int32 U=-6;U<=6;++U)
    {
        const int32 I=Cell(At+FVector2D(U,V)*Side);if(I<0||!Free[I])continue;
        const float D=U*U+V*V+Tight[I]*.5f;if(D<Near){Near=D;Best=I;}
    }
    return Best;
}
bool FLakePaths::Straight(int32 A,int32 B) const
{
    const FVector2D P(A%Wide,A/Wide),Q(B%Wide,B/Wide);const int32 N=FMath::Max(1,FMath::CeilToInt(FVector2D::Distance(P,Q)*2.5f));float Was=High[A];
    for(int32 K=0;K<=N;++K)
    {
        const FVector2D M=FMath::Lerp(P,Q,float(K)/N);const int32 I=FMath::RoundToInt(M.Y)*Wide+FMath::RoundToInt(M.X);
        if(!Free[I]||Tight[I]||FMath::Abs(High[I]-Was)>StepUp*100)return false;
        Was=High[I];
    }
    return true;
}
TArray<FVector2D> FLakePaths::Find(FVector2D From,FVector2D To) const
{
    const int32 A=Beside(From),B=Beside(To);if(A<0||B<0)return {};
    struct FOpen{float Cost;int32 At;bool operator<(const FOpen& O) const{return Cost<O.Cost;}};
    TArray<FOpen> Heap;TArray<float> Cost;TArray<int32> Before;Cost.Init(1e9,Free.Num());Before.Init(-1,Free.Num());
    const auto Guess=[&](int32 I){return FVector2D::Distance(FVector2D(I%Wide,I/Wide),FVector2D(B%Wide,B/Wide));};
    Cost[A]=0;Heap.HeapPush({float(Guess(A)),A});
    while(Heap.Num())
    {
        FOpen N;Heap.HeapPop(N,EAllowShrinking::No);if(N.At==B)break;
        if(N.Cost>Cost[N.At]+Guess(N.At)+.01f)continue;
        const int32 X=N.At%Wide,Y=N.At/Wide;
        for(int32 V=-1;V<=1;++V)for(int32 U=-1;U<=1;++U)
        {
            if(!U&&!V)continue;
            const int32 P=X+U,Q=Y+V;if(P<0||Q<0||P>=Wide||Q>=Deep)continue;
            const int32 J=Q*Wide+P;if(!Free[J]||FMath::Abs(High[J]-High[N.At])>StepUp*100)continue;
            if(U&&V&&(!Free[Y*Wide+P]||!Free[Q*Wide+X]))continue;
            const float C=Cost[N.At]+(U&&V?1.414f:1)*(1+.9f*Tight[J]);
            if(C<Cost[J]){Cost[J]=C;Before[J]=N.At;Heap.HeapPush({C+float(Guess(J)),J});}
        }
    }
    if(Before[B]<0&&A!=B)return {};
    TArray<int32> Cells;for(int32 I=B;I>=0;I=Before[I])Cells.Add(I);Algo::Reverse(Cells);
    TArray<FVector2D> Way;
    for(int32 K=0;K<Cells.Num();)
    {
        const int32 I=Cells[K];Way.Add(Low+FVector2D(I%Wide+.5f,I/Wide+.5f)*Side);
        int32 L=K+1;while(L+1<Cells.Num()&&L-K<60&&Straight(I,Cells[L+1]))++L;K=L;
    }
    if(Free[Cell(To)>=0?Cell(To):B])Way.Last()=To;
    return Way;
}

#include "LakeCraft.inl"
#include "LakeFabric.inl"
#if !UE_BUILD_SHIPPING
#include "LakeBasketQA.inl"
#include "LakeLinenQA.inl"
#endif

// Keep baked stride and sleeve shapes as the distant or missing-pattern
// fallback. The live mesh takes over after the leader finalizes its pose.
namespace
{
    struct FLakeSleeveSample
    {
        FName Name;
        FVector2D Aim;
        float Weight=0;
    };
    struct FLakeDrape
    {
        TUniquePtr<LakeFabric::Garment> Fabric;
        TWeakObjectPtr<USkeletalMeshComponent> Leader,Shirt;
        TArray<FLakeSleeveSample> Samples[2];
        FName StepName[12];
        float Stride=0,Phase=0,Last=-1,ReportAt=1;
        int32 Reports=0;
        bool bProbe=false,bFirstStep=false,bFirstReach=false;

        void Update()
        {
            USkeletalMeshComponent* B=Leader.Get();
            USkeletalMeshComponent* T=Shirt.Get();
            if(!B||!T||!T->IsRegistered()||!B->GetWorld()||!B->GetOwner()||B->GetOwner()->IsHidden())return;
            const float Now=B->GetWorld()->GetTimeSeconds();
            const float Dt=Last<0?.033f:FMath::Clamp(Now-Last,0.f,.15f);
            if(Dt<=0)
            {
                // The animation instance can be replaced after the normal
                // skeletal tick. Rebind the shirt to the final pose in that
                // same frame without integrating another tick of physics.
                if(Fabric&&B->GetOwner()->ActorHasTag(TEXT("LakePlayer")))
                    Fabric->Retarget(B,bProbe);
                return;
            }
            Last=Now;
            if(Fabric&&Fabric->Update(B,T,Now,Dt,bProbe))return;
            float Motion=0;
            if(const ULakeIdle* Idle=Cast<ULakeIdle>(B->GetAnimInstance()))
            {
                Motion=FMath::Clamp(Idle->ClothStride,0.f,1.f);
                if(Motion>0)Phase=FMath::Frac(FMath::Max(Idle->ClothPhase,0.f));
            }
            else if(UAnimSingleNodeInstance* Single=B->GetSingleNodeInstance())
            {
                if(const UAnimationAsset* Anim=Single->GetCurrentAsset())
                {
                    const FString Clip=Anim->GetName();
                    // Four one-second strides per walk clip. Run was recorded
                    // independently, so use its own cycle with a softer hem.
                    if(Clip.EndsWith(TEXT("_Walk"))||Clip.EndsWith(TEXT("_Carry")))
                    {
                        Phase=FMath::Frac(Single->GetCurrentTime());
                        Motion=Clip.EndsWith(TEXT("_Carry"))?.73f:1.f;
                    }
                    else if(Clip.EndsWith(TEXT("_Run")))
                    {
                        // Eight footfalls (four full strides) in the 2.5 s run.
                        Phase=FMath::Frac(4.f*Single->GetCurrentTime()/FMath::Max(.01f,Anim->GetPlayLength()));
                        Motion=.52f;
                    }
                }
            }
            Stride+=(Motion-Stride)*(1.f-FMath::Exp(-Dt*(Motion>Stride?19.f:11.f)));
            const float Frame=12.f*Phase;
            const int32 K=FMath::Min(11,int32(Frame));
            const float Part=Frame-K;
            for(int32 I=0;I<12;++I)
                T->SetMorphTarget(StepName[I],Stride*(I==K?1.f-Part:I==(K+1)%12?Part:0.f));

            // Work in leader component space. The hanging sleeve participates
            // in normalization but has no delta. Fade out the reach samples as
            // the stride takes over, as it already includes the swinging arms.
            static const FName ArmBones[2][2]={{TEXT("upperarm_l"),TEXT("lowerarm_l")},{TEXT("upperarm_r"),TEXT("lowerarm_r")}};
            float MaxSleeve=0;
            for(int32 S=0;S<2;++S)
            {
                const FVector D=(B->GetBoneLocation(ArmBones[S][1],EBoneSpaces::ComponentSpace)-
                    B->GetBoneLocation(ArmBones[S][0],EBoneSpaces::ComponentSpace)).GetSafeNormal();
                const FVector2D Aim(FMath::Atan2(D.Y,-D.Z),D.X*(S?-1.:1.));
                const auto Near=[Aim](FVector2D P){return 1./FMath::Square(((P-Aim)*FVector2D(1.,1.2)).SizeSquared()+.004);};
                double Sum=Near(FVector2D(0.,.12));
                for(const auto& Sample:Samples[S])Sum+=Near(Sample.Aim);
                for(auto& Sample:Samples[S])
                {
                    const float Goal=float(Near(Sample.Aim)/Sum);
                    Sample.Weight+=(Goal-Sample.Weight)*(1.f-FMath::Exp(-Dt*21.f));
                    const float W=Sample.Weight*(1.f-Stride);
                    T->SetMorphTarget(Sample.Name,W>.001f?W:0.f);
                    MaxSleeve=FMath::Max(MaxSleeve,W);
                }
            }
            if(bProbe&&Reports<6&&(Now>=ReportAt||(!bFirstStep&&Stride>.75f)||(!bFirstReach&&MaxSleeve>.44f)))
            {
                ++Reports;ReportAt=Now+4.8f;
                bFirstStep|=Stride>.75f;bFirstReach|=MaxSleeve>.44f;
                float Rendered=0;
                for(float W:T->MorphTargetWeights)Rendered=FMath::Max(W,Rendered);
                UE_LOG(LogTemp,Display,TEXT("LAKE cloth actor=%s leader=%s player=%d tunic=%s sleeves=%d/%d stride=%.3f step=%d weight=%.3f reach=%.3f followerPeak=%.3f"),
                    *B->GetOwner()->GetName(),*GetNameSafe(B->GetSkeletalMeshAsset()),int32(B->GetOwner()->ActorHasTag(TEXT("LakePlayer"))),
                    *GetNameSafe(T->GetSkeletalMeshAsset()),Samples[0].Num(),Samples[1].Num(),Stride,K,T->GetMorphTarget(StepName[K]),MaxSleeve,Rendered);
            }
        }
    };
}

void LakeDress(USkeletalMeshComponent* Body,USkeletalMeshComponent* Tunic)
{
    if(!Body||!Tunic||!FApp::CanEverRender())return;
    const USkeletalMesh* Mesh=Tunic->GetSkeletalMeshAsset();
    if(!Mesh)return;
    auto Drape=MakeShared<FLakeDrape>();
    Drape->Leader=Body;Drape->Shirt=Tunic;
    Drape->Fabric=MakeUnique<LakeFabric::Garment>();
    if(!Drape->Fabric->Init(Body,Mesh))Drape->Fabric.Reset();
    Drape->bProbe=FParse::Param(FCommandLine::Get(),TEXT("LakeMotionTest"));
    for(int32 I=0;I<12;++I)Drape->StepName[I]=FName(*FString::Printf(TEXT("Step%02d"),I));
    for(const auto& M:Mesh->GetMorphTargets())
    {
        TArray<FString> P;
        if(M&&M->GetName().StartsWith(TEXT("Reach"))&&M->GetName().ParseIntoArray(P,TEXT("_"))==3)
            Drape->Samples[P[0].EndsWith(TEXT("R"))?1:0].Add({M->GetFName(),FVector2D(FCString::Atod(*P[1]),FCString::Atod(*P[2]))/100.});
    }
    if(Mesh->GetMorphTargets().Num()<12)
    {
        if(Drape->bProbe)UE_LOG(LogTemp,Warning,TEXT("LAKE cloth missing stride targets on %s"),*Mesh->GetName());
        return;
    }
    Body->RegisterOnBoneTransformsFinalizedDelegate(FOnBoneTransformsFinalizedMultiCast::FDelegate::CreateLambda([Drape]{Drape->Update();}));
}

// ---- people ----
bool FLakePerson::Make(UWorld* World,const FString& Who,const TCHAR* Dress,bool bSoldier,TArray<const TCHAR*> More)
{
    this->Kind=Who;
    bFreeHands=!bSoldier;
    const FString Path0=FString::Printf(TEXT("/Game/MetaHumans/%s/BP_%s"),*Who,*Who);
    if(!FPackageName::DoesPackageExist(Path0)){UE_LOG(LogTemp,Error,TEXT("NIGHT %s is not in this build"),*Who);return false;}
    UClass* Class=LoadClass<AActor>(nullptr,*(Path0+TEXT(".BP_")+Who+TEXT("_C")));
    More.Insert(TEXT("Walk"),0);More.Insert(TEXT("Idle"),0);
    for(const TCHAR* Name:More)
        if(UAnimSequence* Clip=LoadObject<UAnimSequence>(nullptr,*FString::Printf(TEXT("/Game/FirstCatch/Villagers/A_%s_%s.A_%s_%s"),*Who,Name,*Who,Name)))Moves.Add(Name,TStrongObjectPtr<UAnimSequence>(Clip));
        else UE_LOG(LogTemp,Error,TEXT("NIGHT %s has no move %s"),*Who,Name);
    if(!Class||!Moves.Contains(TEXT("Idle"))||!Moves.Contains(TEXT("Walk")))return false;
    FActorSpawnParameters How;How.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    AActor* A=World->SpawnActor<AActor>(Class,FTransform::Identity,How);
    if(!A)return false;
    Actor=A;A->SetActorEnableCollision(false);PersonId=int32(A->GetUniqueID());
    TInlineComponentArray<USkeletalMeshComponent*> Meshes(A);
    USkeletalMeshComponent* Face=nullptr;
    for(USkeletalMeshComponent* M:Meshes)if(M->GetSkeletalMeshAsset()){if(M->GetBoneIndex(TEXT("FACIAL_C_Jaw"))<0)Body=M;else Face=M;}
    if(!Body.IsValid())return false;
    // The card version of the hair starts at the second detail level, as in the main game.
    if(ULODSyncComponent* Detail=A->FindComponentByClass<ULODSyncComponent>())Detail->MinLOD=1;
    if(IConsoleVariable* Cards=IConsoleManager::Get().FindConsoleVariable(TEXT("r.HairStrands.UseCardsInsteadOfStrands")))Cards->Set(1);
    TInlineComponentArray<UPrimitiveComponent*> Drawn(A);
    for(UPrimitiveComponent* P:Drawn)if(const FObjectPropertyBase* Hair=FindFProperty<FObjectPropertyBase>(P->GetClass(),TEXT("GroomAsset")))
    {
        if(!Hair->GetObjectPropertyValue_InContainer(P)||(bSoldier&&P->GetName().StartsWith(TEXT("Hair")))){P->DestroyComponent();continue;}
        // Keep strand cards and their colour, suppressing harsh shadows cast by
        // the eyebrow cards across the cornea under a low sun.
        P->SetVisibleInRayTracing(false);
        if(P->GetName().StartsWith(TEXT("Eye")))P->SetCastShadow(false);
    }
    for(const TCHAR* Part:{TEXT("Tunic"),TEXT("Belt"),TEXT("Sandals"),TEXT("Veil")})
    {
        const FString Path=FString::Printf(TEXT("/Game/FirstCatch/Villagers/SKM_%s_%s"),*Who,Part);
        USkeletalMesh* Mesh=FPackageName::DoesPackageExist(Path)?LoadObject<USkeletalMesh>(nullptr,*FString::Printf(TEXT("%s.SKM_%s_%s"),*Path,*Who,Part)):nullptr;
        if(!Mesh)continue;
        USkeletalMeshComponent* C=NewObject<USkeletalMeshComponent>(A);
        C->SetSkeletalMeshAsset(Mesh);C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        C->SetupAttachment(Body.Get());C->RegisterComponent();C->SetLeaderPoseComponent(Body.Get(),true);
        if(Dress&&!FCString::Strcmp(Part,TEXT("Tunic")))
            if(UMaterialInterface* Cloth=LoadObject<UMaterialInterface>(nullptr,*FString::Printf(TEXT("/Game/FirstCatch/Villagers/M_%sLinen.M_%sLinen"),Dress,Dress)))C->SetMaterial(0,Cloth);
        if(!FCString::Strcmp(Part,TEXT("Tunic")))LakeDress(Body.Get(),C);
    }
    if(Face)
    {
        if(FApp::CanEverRender())
        {
            // Let RigLogic deform the face and animated skin normals. Do not
            // override roughness maps, the eyes or the wet line on the lids.
            for(int32 I=0;I<Face->GetNumMaterials();++I)
            {
                UMaterialInterface* Base=Face->GetMaterial(I);
                if(Base&&Base->GetName().Contains(TEXT("Face_Skin_Baked")))
                    if(auto* Skin=Face->CreateDynamicMaterialInstance(I,Base))
                    {
                        Skin->SetScalarParameterValue(TEXT("Roughness Global Offset Post-Bake"),.026f+.021f*FResidentTurn::Vary(PersonId,3));
                        if(bPlayer)
                        {
                            Skin->SetVectorParameterValue(TEXT("Basecolor Global Multiply Post-Bake"),FLinearColor(.955f,.925f,.895f));
                            Skin->SetScalarParameterValue(TEXT("Roughness Global Offset Post-Bake"),.032f);
                            Skin->SetScalarParameterValue(TEXT("Specular Global Multiply Post-Bake"),.90f);
                            Skin->SetScalarParameterValue(TEXT("Scatter Distance Global Multiply Post-Bake"),.88f);
                            Skin->SetScalarParameterValue(TEXT("Normal Global Strength Post-Bake"),1.32f);
                            Skin->SetScalarParameterValue(TEXT("Micro Skin Normal Strength"),1.28f);
                            Skin->SetScalarParameterValue(TEXT("Micro Skin Cavity Specular Multiply"),.38f);
                        }
                    }
            }
            Face->SetLeaderPoseComponent(nullptr,true);
            Face->SetAnimInstanceClass(ULakeFacial::StaticClass());
            Face->SetDisablePostProcessBlueprint(false);
            Face->AddTickPrerequisiteComponent(Body.Get());
            Face->VisibilityBasedAnimTickOption=EVisibilityBasedAnimTickOption::OnlyTickPoseWhenRendered;
            Expression=Cast<ULakeFacial>(Face->GetAnimInstance());
            if(Expression.IsValid())
            {
                Expression->Body=Body;
                Expression->Seed=float(FResidentTurn::Vary(PersonId,17));
                Expression->StartBlink();
                // The opening family use their base clothes. Later scenes
                // replace this fallback with the specific Ink role in Bring.
                if(!bSoldier)Speaker(Dress?FName(Dress):Who==TEXT("Salter")?FName(TEXT("hanan")):
                    Who==TEXT("Clerk")?FName(TEXT("eleazar")):Who==TEXT("Cook")?FName(TEXT("ezra")):
                    Who==TEXT("Widow")?FName(TEXT("salome")):FName(*Who));
            }
        }
        if(!Expression.IsValid())Face->SetLeaderPoseComponent(Body.Get(),true);
    }
    Act(TEXT("Idle"));
    Body->VisibilityBasedAnimTickOption=EVisibilityBasedAnimTickOption::OnlyTickPoseWhenRendered;
    if(bSoldier)
    {
        Wear(TEXT("Helmet"),TEXT("head"),{0,1.5,6.5});Wear(TEXT("Corselet"),TEXT("spine_04"),{0,-2.5f,0});
        if(!Moves.Contains(TEXT("Ride")))Wear(TEXT("Sword"),TEXT("pelvis"),{19,2,4});      // it would hang through the horse
        Wear(TEXT("Shield"),TEXT("lowerarm_l"),{9,3,-8});
    }
    return true;
}
UStaticMeshComponent* FLakePerson::Wear(const TCHAR* Piece,const TCHAR* Bone,const FVector& At,const FVector& From)
{
    // Set square to the man as he stands idle, however the joint itself is turned.
    if(!Body.IsValid()||!Actor.IsValid())return nullptr;
    if(!FCString::Strnicmp(Bone,TEXT("hand_"),5))
    {
        bFreeHands=false;
        if(auto* Idle=Cast<ULakeIdle>(Body->GetAnimInstance()))Idle->bFree=false;
    }
    Body->TickAnimation(0,false);Body->RefreshBoneTransforms();
    const FTransform Joint=Body->GetSocketTransform(Bone,RTS_Component);
    UStaticMeshComponent* C=NewObject<UStaticMeshComponent>(Actor.Get());
    C->SetStaticMesh(LakeKit(Piece));C->SetCollisionEnabled(ECollisionEnabled::NoCollision);C->bAffectDistanceFieldLighting=false;
    C->SetupAttachment(Body.Get(),Bone);C->SetRelativeTransform(FTransform(FQuat::Identity,Joint.GetLocation()+At).GetRelativeTransform(Joint));C->RegisterComponent();
    if(!FCString::Strcmp(Piece,TEXT("Torch")))Torch=C;
    return C;
}
FVector FLakePerson::Tip() const
{
    if(!Torch.IsValid())return Feet()+FVector(0,0,196);
    Torch->SetWorldRotation(FRotator(-12,Yaw(),27));return Torch->GetComponentTransform().TransformPosition(FVector(0,0,64));
}
void FLakePerson::Act(FName Move,bool bLoop)
{
    if(bLaden)Move=Move==TEXT("Walk")?TEXT("Carry"):Move==TEXT("Idle")?TEXT("Hold"):Move;
    if(Doing==Move||!Body.IsValid())return;
    const TStrongObjectPtr<UAnimSequence>* Clip=Moves.Find(Move);if(!Clip)return;
    if(!bLoop){if(Move==TEXT("Punch"))LakeHear(Body.Get(),TEXT("Swish"),Feet()+FVector(0,0,120),.7f);else if(Move==TEXT("Hit"))LakeHear(Body.Get(),TEXT("Blow"),Feet()+FVector(0,0,120));else if(Move==TEXT("Fall"))LakeHear(Body.Get(),TEXT("Fall"),Feet());}
    Doing=Move;
    if(!bPlayer)
    {
        // Seated residents and story actors share the same lap constraint.
        // Re-evaluate it when the actor rises or is reused in another scene.
        static const FName Bench(TEXT("LakeStoryBench"));
        if(Move==TEXT("Sit"))Body->ComponentTags.AddUnique(Bench);
        else Body->ComponentTags.Remove(Bench);
    }
    if(bLoop&&Move==TEXT("Idle")&&!bPlayer&&Expression.IsValid()&&!Actor->ActorHasTag(TEXT("LakePlayer")))
    {
        Body->SetAnimInstanceClass(ULakeIdle::StaticClass());
        if(auto* Idle=Cast<ULakeIdle>(Body->GetAnimInstance()))
        {
            Idle->Clip=Clip->Get();Idle->Face=Expression;Idle->Person=PersonId;
            Idle->Time=Clip->Get()->GetPlayLength()*FResidentTurn::Vary(PersonId,++Starts);
            Idle->bFree=bFreeHands;
            return;
        }
    }
    Body->PlayAnimation(Clip->Get(),bLoop);
    Body->SetPlayRate(1);
    if(bLoop&&(Move==TEXT("Idle")||Move==TEXT("Hold")||Move==TEXT("Sit")))
    {
        Body->SetPosition(Clip->Get()->GetPlayLength()*float(FResidentTurn::Vary(PersonId,++Starts)),false);
        Body->SetPlayRate(.91f+.18f*float(FResidentTurn::Vary(PersonId,Starts+31)));
    }
}
void FLakePerson::Speaker(FName Role){if(Expression.IsValid())Expression->Role=Role;}
float FLakePerson::TurnTo(float Heading,float Dt,bool bMoving)
{
    const double Current=FMath::DegreesToRadians(double(Yaw()));
    if(!Pivot.Ready||FMath::Abs(FResidentTurn::Wrap(Current-Pivot.Yaw))>.01)Pivot.Reset(Current);
    Pivot.Advance(PersonId,FMath::DegreesToRadians(double(Heading)),Dt,bMoving);
    if(Expression.IsValid())
    {
        Expression->LastLook=Actor->GetWorld()->GetTimeSeconds();
        auto* Idle=Body.IsValid()?Cast<ULakeIdle>(Body->GetAnimInstance()):nullptr;
        Expression->Look=float(FMath::Clamp(Pivot.Head*(Idle?.15:.38)+Pivot.Eye,-.26,.26));
        if(Idle)
        {
            Idle->Mark=Expression->LastLook;
            Idle->Ribs=float(Pivot.Ribs);Idle->Head=float(Pivot.Head);
            Idle->Support=float(Pivot.Shift);Idle->Drop=float(Pivot.Drop);
            Idle->Load[0]=float(Pivot.Left);Idle->Load[1]=float(Pivot.Right);
            for(int I=0;I<2;++I)
            {
                const double S=I?1.:-1.;
                Idle->Plant[I]=FVector(-Pivot.PlantY,Pivot.PlantX+S*Pivot.Swing,0.);
            }
        }
    }
    return float(FMath::RadiansToDegrees(Pivot.Yaw));
}
void FLakePerson::Hide(bool bHidden){if(Actor.IsValid())Actor->SetActorHiddenInGame(bHidden);}
bool FLakePerson::Shown() const {return Actor.IsValid()&&!Actor->IsHidden();}
FVector FLakePerson::Feet() const {return Actor.IsValid()?Actor->GetActorLocation():FVector::ZeroVector;}
float FLakePerson::Yaw() const {return Actor.IsValid()?Actor->GetActorRotation().Yaw+90:0;}
void FLakePerson::Face(const FVector& At,float Dt)
{
    if(!Actor.IsValid())return;
    const FVector Offset=At-Feet();if(Offset.SizeSquared2D()<1.)return;
    Actor->SetActorRotation(FRotator(0,TurnTo(Offset.Rotation().Yaw,Dt,false)-90,0));
}
bool FLakePerson::Travel(const ALakeMission& Of,const FLakePaths& Paths,FVector2D To,float Speed,float Dt,bool bRun)
{
    if(FVector2D::Distance(To,Bound)>.8f){Bound=To;Way=Paths.Find(Of.Metres(Feet()),To);if(!Way.Num()){UE_LOG(LogTemp,Warning,TEXT("NIGHT no way for %s to %.1f,%.1f"),*Kind,To.X,To.Y);Way.Add(To);}}
    while(Way.Num()>1&&FVector2D::Distance(Of.Metres(Feet()),Way[0])<.35f)Way.RemoveAt(0);
    return Go(FVector(Of.Town(Way[0]),0),Speed,Dt,Way.Num()>1?4:14,bRun)&&Way.Num()==1;
}
void FLakePerson::Stand(const FVector& Feet,float Yaw,const FQuat& Lean)
{
    // He faces +Y, and his soles are 1.3 cm thick.
    if(Actor.IsValid())Actor->SetActorLocationAndRotation(Feet+FVector(0,0,1.3),Lean*FQuat(FRotator(0,Yaw-90,0)));
}
void FLakePerson::Lie(const FVector& Middle,const FVector& HeadWay,const FVector& Up)
{
    if(!Actor.IsValid())return;
    if(Body.IsValid())
    {
        if(Cast<ULakeIdle>(Body->GetAnimInstance())&&Moves.Contains(TEXT("Idle")))
            Body->PlayAnimation(Moves.FindChecked(TEXT("Idle")).Get(),true);
        Body->SetPlayRate(0);
    }
    Actor->SetActorLocationAndRotation(Middle-HeadWay.GetSafeNormal()*92,FRotationMatrix::MakeFromYZ(Up,HeadWay).ToQuat());
}
bool FLakePerson::Go(const FVector& To,float Pace,float Dt,float Reach,bool bRun)
{
    AActor* A=Actor.Get();if(!A)return true;
    FVector At=A->GetActorLocation();const FVector2D Gap(To.X-At.X,To.Y-At.Y);
    const bool bThere=Gap.Size()<Reach;
    if(bThere){if(Reach>=10)Act(TEXT("Idle"));return true;}
    const float Heading=FMath::RadiansToDegrees(FMath::Atan2(Gap.Y,Gap.X));
    const float Facing=TurnTo(Heading,Dt,true);
    Pace*=float(LakeStepScale(FMath::DegreesToRadians(double(Heading-Facing))));
    Act(Pace<4?TEXT("Idle"):bRun&&Moves.Contains(TEXT("Run"))?TEXT("Run"):TEXT("Walk"));
    if(Pace<4){A->SetActorRotation(FRotator(0,Facing-90,0));return false;}
    const FVector2D Move=Gap.GetSafeNormal()*FMath::Min(Pace*Dt,float(Gap.Size()));At.X+=Move.X;At.Y+=Move.Y;
    FHitResult Hit;FCollisionQueryParams Skip;Skip.AddIgnoredActor(A);
    if(const APlayerController* PC=A->GetWorld()->GetFirstPlayerController())Skip.AddIgnoredActor(PC->GetPawn());
    if(A->GetWorld()->LineTraceSingleByChannel(Hit,At+FVector(0,0,70),At-FVector(0,0,300),ECC_Pawn,Skip)&&!Hit.bStartPenetrating)At.Z=FMath::FInterpTo(At.Z,Hit.ImpactPoint.Z,Dt,12);
    const float Size=FMath::Max(.4f,float(A->GetActorScale3D().Z));
    const bool Sprint=Doing==TEXT("Run");
    if(Body.IsValid()&&Pace>0)Body->SetPlayRate(FMath::Clamp(Pace/((Sprint?370.f:140.f)*Size),.03f,1.95f));
    const float StepCm=(Sprint?128.f:74.f)*Size;
    if((Trod+=float(Move.Size()))>StepCm){Trod=FMath::Fmod(Trod,StepCm);if(Shown())LakeHear(A,Cast<ULandscapeHeightfieldCollisionComponent>(Hit.GetComponent())?TEXT("StepDirt"):TEXT("StepStone"),At,Sprint?.8f:.5f);}
    A->SetActorLocationAndRotation(At,FRotator(0,Facing-90,0));
    return false;
}


// ---- making the scene ----
ALakeMission::ALakeMission()
{
    PrimaryActorTick.bCanEverTick=true;PrimaryActorTick.TickGroup=TG_PostPhysics;
    RootComponent=CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}
UStaticMeshComponent* ALakeMission::Piece(const TCHAR* Name,USceneComponent* On,const FTransform& At)
{
    UStaticMesh* Mesh=LakeKit(Name);
    if(!Mesh)UE_LOG(LogTemp,Error,TEXT("NIGHT no piece called %s"),Name);
    UStaticMeshComponent* C=NewObject<UStaticMeshComponent>(this);
    C->SetMobility(EComponentMobility::Movable);C->SetStaticMesh(Mesh);C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    C->bAffectDistanceFieldLighting=false;          // it never lies still, and each move would redo that part of the map
    C->SetupAttachment(On);C->SetRelativeTransform(At);C->RegisterComponent();
    return C;
}
UDynamicMeshComponent* ALakeMission::Sheet(const FLakeSheet& From,const TCHAR* Material,USceneComponent* On)
{
    using namespace UE::Geometry;
    FDynamicMesh3 Mesh;Mesh.EnableAttributes();
    FDynamicMeshUVOverlay* UV=Mesh.Attributes()->PrimaryUV();
    for(int32 I=0;I<From.P.Num();++I){Mesh.AppendVertex(From.P[I]);UV->AppendElement(From.UV[I]);}
    for(const FIntVector& T:From.T){const int32 Id=Mesh.AppendTriangle(T.X,T.Y,T.Z);if(Id>=0)UV->SetTriangle(Id,FIndex3i(T.X,T.Y,T.Z));}
    FMeshNormals::InitializeOverlayToPerVertexNormals(Mesh.Attributes()->PrimaryNormals(),false);
    UDynamicMeshComponent* C=NewObject<UDynamicMeshComponent>(this);
    C->SetMobility(EComponentMobility::Movable);C->SetCollisionEnabled(ECollisionEnabled::NoCollision);C->SetCastShadow(false);C->bAffectDistanceFieldLighting=false;
    C->SetMeshDrawPath(EDynamicMeshDrawPath::StaticDraw);
    C->SetupAttachment(On);C->SetMesh(MoveTemp(Mesh));C->RegisterComponent();
    UMaterialInterface* Look=LoadObject<UMaterialInterface>(nullptr,*FString::Printf(TEXT("/Game/Story/%s.%s"),Material,Material));
    if(!Look){UE_LOG(LogTemp,Error,TEXT("NIGHT no material called %s"),Material);return C;}
    C->SetMaterial(0,UMaterialInstanceDynamic::Create(Look,this));
    return C;
}
UDynamicMeshComponent* ALakeMission::Card3(const TCHAR* Material,float Size,USceneComponent* On,const FVector& At)
{
    FLakeSheet S;const float H=Size/2;
    S.Quad(S.Add({0,-H,-H},0,1),S.Add({0,-H,H},0,0),S.Add({0,H,H},1,0),S.Add({0,H,-H},1,1));
    UDynamicMeshComponent* C=Sheet(S,Material,On);C->SetRelativeLocation(At);Cards.Add(C);
    return C;
}
FVector2D ALakeMission::Town(float A,float B)
{
    return FVector2D(112230+100*(A*TownCos-B*TownSin),58190+100*(-A*TownSin-B*TownCos));
}
FVector2D ALakeMission::Metres(const FVector& At)
{
    const double X=(At.X-112230)/100,Y=(At.Y-58190)/100;return FVector2D(X*TownCos-Y*TownSin,-X*TownSin-Y*TownCos);
}
FVector ALakeMission::Ground(FVector2D At) const
{
    float Earth=0;
    for(TActorIterator<ALandscapeProxy> It(GetWorld());It;++It)
        if(IsLakePlaySurface(**It))if(const TOptional<float> Z=It->GetHeightAtLocation(FVector(At,0))){Earth=*Z;break;}
    Earth=FMath::Max(Earth,Perch);
    FHitResult Hit;FCollisionQueryParams Skip;if(Me)Skip.AddIgnoredActor(Me);
    // From just above head height, so a roof is never taken for the floor.
    GetWorld()->LineTraceSingleByChannel(Hit,FVector(At,Earth+260),FVector(At,Earth-300),ECC_Pawn,Skip);
    return FVector(At,Hit.bBlockingHit?Hit.ImpactPoint.Z:Earth);
}
bool ALakeMission::Tested(){return FParse::Param(FCommandLine::Get(),TEXT("LakeNight"))||FParse::Param(FCommandLine::Get(),TEXT("LakeMorning"))||FParse::Param(FCommandLine::Get(),TEXT("LakePenny"))||FParse::Param(FCommandLine::Get(),TEXT("LakeSalt"))||FParse::Param(FCommandLine::Get(),TEXT("LakeLines"))||FParse::Param(FCommandLine::Get(),TEXT("LakeLaw"))||FParse::Param(FCommandLine::Get(),TEXT("LakeAsked"))||FParse::Param(FCommandLine::Get(),TEXT("LakeSight"))||FParse::Param(FCommandLine::Get(),TEXT("LakeTaxes"))||FParse::Param(FCommandLine::Get(),TEXT("LakeTown"))||FString(FCommandLine::Get()).Contains(TEXT("LakePlay="))||!Opening().IsEmpty();}
bool ALakeMission::SetUp()
{
    bAuto=Tested();bPictures=bAuto&&FApp::CanEverRender();
    Me=Cast<ALakeWalker>(GetWorld()->GetFirstPlayerController()?GetWorld()->GetFirstPlayerController()->GetPawn():nullptr);
    if(!Story)Story=NewObject<ULakeStory>(GetWorld());
    if(!Me){UE_LOG(LogTemp,Error,TEXT("NIGHT no player"));return false;}
#if !UE_BUILD_SHIPPING
    if(!FirstBasketQA::Route().IsEmpty() && FParse::Param(FCommandLine::Get(),TEXT("LakeLinenTest")))
        LakeFabric::CheckLinen(GetWorld());
#endif
    for(TActorIterator<ADirectionalLight> It(GetWorld());It;++It)Sun=Cast<UDirectionalLightComponent>(It->GetLightComponent());
    for(TActorIterator<ASkyLight> It(GetWorld());It;++It)Sky=It->GetLightComponent();
    for(TActorIterator<APostProcessVolume> It(GetWorld());It;++It)Eye=*It;
    return true;
}
void ALakeMission::Shine(float Dt)
{
    Now=Now.Toward(Want,1-FMath::Exp(-Ease*Dt));
    if(Sun){const FRotator WantRot(Now.SunPitch,Now.SunYaw,0);if(!Sun->GetComponentRotation().Equals(WantRot,.002f))Sun->SetWorldRotation(WantRot);const bool bWantShadow=Now.SunPitch<3;if(Sun->CastShadows!=bWantShadow)Sun->SetCastShadows(bWantShadow);const bool bWantVis=Now.SunPitch<16;if(Sun->IsVisible()!=bWantVis)Sun->SetVisibility(bWantVis);}
    // Apply just one profile. Switching specular scale twice rebuilt the sun proxy every frame.
    if(!LakeCraft::Light(Me,Sun,Sky,Eye,Now))
    {
        if(Sun)
        {
            if(FMath::Abs(Sun->Intensity-Now.Sun)>.005f*FMath::Max(1.f,Sun->Intensity))Sun->SetIntensity(Now.Sun);
            // Broaden the reflection lobes at grazing angles on the single-layer lake.
            const float Grazing=1.f-FMath::SmoothStep(4.f,38.f,-Now.SunPitch);
            const float Broad=Me&&Me->bNatural?1.f:0.f;
            const float WantAngle=.535f+Broad*(.22f+.37f*Grazing);
            const float WantSpec=1.f-Broad*(.14f+.29f*Grazing);
            if(FMath::Abs(Sun->LightSourceAngle-WantAngle)>.002f)Sun->SetLightSourceAngle(WantAngle);
            if(FMath::Abs(Sun->SpecularScale-WantSpec)>.002f)Sun->SetSpecularScale(WantSpec);
        }
        if(Sky){const float WantSky=Now.Sky*(Me&&Me->bNatural?1.1f:1.f);if(FMath::Abs(Sky->Intensity-WantSky)>.005f*FMath::Max(1.f,Sky->Intensity))Sky->SetIntensity(WantSky);}
        if(Eye)Eye->Settings.AutoExposureBias=Now.Bias-(Me&&Me->bNatural&&Now.SunPitch<0?.15f:0.f);
    }
    // Town play uses the same four wave trains as the mission boats. The
    // zero-size anchor places the mesh without punching a boat into the water.
    if(FApp::CanEverRender()&&LakeCraft::Quality()&&Me&&IsA<ATownDay>())
    {
        const FVector2D Quay=Town(-83,12);
        const bool Near=FVector2D::DistSquared(Quay,FVector2D(Me->GetActorLocation()))<FMath::Square(13800.);
        if(Near&&!Swell)
        {
            MakeWater();
            UE_LOG(LogTemp,Display,TEXT("LAKE craft harbour swell surfaces=%d"),Sea.Num());
        }
        if(Swell)
        {
            FLakeHull Anchor;Anchor.Pos=FVector(Quay,0);Anchor.Size=0;
            Now.Swell=Want.Swell+.093f*LakeCraft::Rain(GetWorld());
            Water({&Anchor},Near);
        }
    }
    if(FApp::CanEverRender()&&GFrameCounter%6==0)
    {
        for(TActorIterator<AVolumetricCloud> It(GetWorld());It;++It)
        if(auto* SkyBank=It->FindComponentByClass<UVolumetricCloudComponent>())
        if(auto* Bank=Cast<UMaterialInstanceDynamic>(SkyBank->GetMaterial()))
        {
            Bank->SetScalarParameterValue(TEXT("WindOffsetKm"),GetWorld()->GetTimeSeconds()*.0028f);
            const float Front=FMath::Max(Now.Rain,LakeCraft::Rain(GetWorld()));
            Bank->SetScalarParameterValue(TEXT("RainFront"),Front);
            Bank->SetScalarParameterValue(TEXT("OpticalDensity"),.034f+.028f*Front);
            Bank->SetScalarParameterValue(TEXT("EdgeTurbulence"),1.13f+.68f*Front);
        }
    }
    if(!StarDome)return;
    const FVector From=Me->GetEye()->GetComponentLocation();
    if(FMath::Abs(Moon->Intensity-Now.Moon)>.002f)Moon->SetIntensity(Now.Moon);const bool bMoonVis=Now.Moon>.01f;if(Moon->IsVisible()!=bMoonVis)Moon->SetVisibility(bMoonVis);
    const bool bStarVis=Now.Stars>.01f;if(StarDome->IsVisible()!=bStarVis)StarDome->SetVisibility(bStarVis);StarDome->SetWorldLocation(FVector(From.X,From.Y,-20000));if(UMaterialInstanceDynamic* M=Cast<UMaterialInstanceDynamic>(StarDome->GetMaterial(0)))M->SetScalarParameterValue(TEXT("Amount"),Now.Stars);
}
void ALakeMission::MakeNight()
{
    Moon=NewObject<UDirectionalLightComponent>(this);
    Moon->SetMobility(EComponentMobility::Movable);Moon->SetAtmosphereSunLight(true);Moon->SetAtmosphereSunLightIndex(1);
    Moon->SetAtmosphereSunDiskColorScale(FLinearColor(.03f,.036f,.045f));Moon->SetLightColor(FLinearColor(.60f,.76f,1));
    Moon->SetIntensity(0);Moon->SetWorldRotation(FRotator(-31,-42,0));Moon->SetLightSourceAngle(1.1f);Moon->RegisterComponent();
    FLakeSheet Dome;
    for(int32 R=0;R<=12;++R)for(int32 K=0;K<=32;++K){const float A=2*PI*K/32,B=PI/2*R/12;Dome.Add(FVector(FMath::Cos(A)*FMath::Cos(B),FMath::Sin(A)*FMath::Cos(B),FMath::Sin(B))*900000,K/32.f,R/12.f);}
    for(int32 R=0;R<12;++R)for(int32 K=0;K<32;++K)Dome.Quad(R*33+K,R*33+K+1,(R+1)*33+K+1,(R+1)*33+K);
    StarDome=Sheet(Dome,TEXT("M_Stars"),RootComponent);
}
float ALakeMission::Sees(const FVector& Eyes,float Yaw,const FVector& Man,float Far,float Wide) const
{
    const FVector D=Man-Eyes;const float Dist=D.Size2D();
    if(Dist>Far||FMath::Abs(FMath::FindDeltaAngleDegrees(Yaw,D.Rotation().Yaw))>(Dist<220?100:Wide))return 0;
    FHitResult Hit;FCollisionQueryParams Skip;Skip.AddIgnoredActor(Me);
    // Some calls check the player's view of someone else. Only adjust the
    // silhouette and visibility when the target is the crouched player.
    const bool Low=Me&&Me->bIsCrouched&&FVector::DistSquared2D(Man,Me->GetActorLocation())<100.;
    if(GetWorld()->LineTraceSingleByChannel(Hit,Eyes,Man+FVector(0,0,Low?23:35),ECC_Pawn,Skip))return 0;
    float Visibility=FMath::Clamp(1.15f-Dist/Far,.2f,1.f);
    if(Low)
    {
        Visibility*=1.f-.32f*FMath::SmoothStep(160.f,700.f,Dist);
        if(GetWorld()->LineTraceTestByChannel(Eyes,Man,ECC_Pawn,Skip))Visibility*=.42f;
    }
    return Visibility;
}
void ALakeMission::Timing()
{
    const double Ms=FApp::GetDeltaTime()*1000;if(Ms<150&&In>1){Sum+=Ms;Gpu+=FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles());Drawn+=FPlatformTime::ToMilliseconds(GRenderThreadTime);Worst=FMath::Max(Worst,Ms);++Frames;}
}
void ALakeMission::Report(const TCHAR* StageName)
{
    if(Frames)UE_LOG(LogTemp,Display,TEXT("NIGHT stage %s took %.0f s fps=%.1f worst=%.1f card=%.1f render=%.1f"),StageName,In,1000*Frames/Sum,Worst,Gpu/Frames,Drawn/Frames);
    Sum=Worst=Gpu=Drawn=0;Frames=0;
}
void ALakeMission::Shot(const TCHAR* Name){if(bPictures)FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("night%02d_%s.png"),Shots++,Name),true,false);}
void ALakeMission::Look(const FVector& At){if(AController* C=Me->GetController())C->SetControlRotation((At-Me->GetEye()->GetComponentLocation()).Rotation());}
void ALakeMission::Place(FVector2D Metres,const FVector& LookAt)
{
    const FVector To=Spot(Metres)+FVector(0,0,95);Me->TeleportTo(To,FRotator::ZeroRotator);
    if(AController* C=Me->GetController())C->SetControlRotation((LookAt-To-FVector(0,0,72)).Rotation());
}

bool ALakeMission::Near(const FVector& P,float Reach) const {return FVector::Dist2D(Me->GetActorLocation(),P)<Reach;}
ALakeMission::FHands ALakeMission::Read(float Dt)
{
    FHands H;APlayerController* PC=Cast<APlayerController>(Me->GetController());if(!PC)return H;
    if(bAuto)
    {
        // With -LakeKeys the test presses the player's own keys, and what they do is read back below.
        static const bool bKeys=FParse::Param(FCommandLine::Get(),TEXT("LakeKeys"));
        const FHands A=Auto(Dt);if(!bKeys)return A;
        const auto Set=[PC](const FKey& K,bool bOn){if(PC->IsInputKeyDown(K)!=bOn)PC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),K,bOn?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));};
        const bool bTap=GFrameCounter%2==0;
        Set(EKeys::E,A.bHold||(A.bUse&&bTap));Set(EKeys::W,A.Pull>0);Set(EKeys::A,(A.bLeft&&bTap)||A.Turn<-.5f);Set(EKeys::D,(A.bRight&&bTap)||A.Turn>.5f);
        Set(EKeys::One,A.Pick==0&&bTap);Set(EKeys::Two,A.Pick==1&&bTap);Set(EKeys::Three,A.Pick==2&&bTap);Set(EKeys::Four,A.Pick==3&&bTap);
        Set(EKeys::S,A.bBack&&bTap);Set(EKeys::RightMouseButton,A.bGuard);Set(EKeys::LeftMouseButton,A.bStrike&&bTap);
    }
    const auto Down=[PC](const FKey& K){return PC->IsInputKeyDown(K);};
    const auto Hit=[PC](const FKey& K){return PC->WasInputKeyJustPressed(K);};
    H.bUse=Hit(EKeys::E);H.bHold=Down(EKeys::E)||Down(EKeys::LeftMouseButton);H.bLeft=Hit(EKeys::A);H.bRight=Hit(EKeys::D);
    H.Pull=float(Down(EKeys::W))-.6f*float(Down(EKeys::S));H.Turn=float(Down(EKeys::D))-float(Down(EKeys::A));H.bNext=Hit(EKeys::Enter);
    H.bBack=Hit(EKeys::S);H.bStrike=Hit(EKeys::LeftMouseButton);H.bGuard=Down(EKeys::RightMouseButton);
    const FKey Numbers[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,EKeys::Six};
    for(int32 I=0;I<6;++I)if(Hit(Numbers[I]))H.Pick=I;
    // Leave the physical interact button alone when a conversation has no options.
    // No auto-selection on timeout. Long lists keep explicit numerical shortcuts.
    if(!bAuto&&Story&&!Story->Choices.IsEmpty()&&!IsA<ALakeTitle>())
    {
        const FKey Keys[]={EKeys::E,EKeys::Q,EKeys::F,EKeys::C,EKeys::G,EKeys::X};
        for(int32 I=0;I<FMath::Min(6,Story->Choices.Num());++I)if(Hit(Keys[I]))H.Pick=I;
        H.bUse=false;H.bHold=false;
    }
    return H;
}
bool ALakeMission::Asks(const FHands& H,const TCHAR* Say,float Seconds,float Dt)
{
    Prompt=Say;Meter=H.bHold?Meter+Dt/Seconds:FMath::Max(0.f,Meter-Dt);Bar=Meter;BarLow=BarHigh=0;return Meter>=1;
}
void ALakeMission::Drive(FVector2D To,const TFunction<bool(const FVector& Way,const FVector& Next)>& Halt)
{
    const FVector Here=Me->GetActorLocation();const FVector2D At=Metres(Here);
    if(Stood>2.5f&&FVector2D::Distance(To,AutoTo)<=.5f)
    {
        FHitResult Hit;FCollisionQueryParams Skip;Skip.AddIgnoredActor(Me);const FVector Way=AutoWay.Num()?(FVector(Town(AutoWay[0]),Here.Z)-Here).GetSafeNormal2D():FVector::ZeroVector;
        const bool bHit=GetWorld()->SweepSingleByChannel(Hit,Here+FVector(0,0,12),Here+FVector(0,0,12)+Way*70,FQuat::Identity,ECC_Pawn,FCollisionShape::MakeCapsule(30,72),Skip);
        UE_LOG(LogTemp,Display,TEXT("NIGHT the player stands still at %.1f,%.1f on the way to %.1f,%.1f, %d to go, against %s"),At.X,At.Y,To.X,To.Y,AutoWay.Num(),bHit?*(GetNameSafe(Hit.GetActor())+TEXT(" ")+GetNameSafe(Hit.GetComponent())):TEXT("nothing"));
    }
    if(FVector2D::Distance(To,AutoTo)>.5f||Stood>2.5f){AutoTo=To;AutoWay=Paths.Find(At,To);Stood=0;if(!AutoWay.Num()){UE_LOG(LogTemp,Error,TEXT("NIGHT the player has no way from %.1f,%.1f to %.1f,%.1f"),At.X,At.Y,To.X,To.Y);AutoWay.Add(To);}}
    while(AutoWay.Num()>1&&FVector2D::Distance(At,AutoWay[0])<.55f)AutoWay.RemoveAt(0);
    const FVector Next=FVector(Town(AutoWay[0]),Here.Z);const FVector Way=(Next-Here).GetSafeNormal2D();
    if(Halt&&Halt(Way,Next)){Gaze=Next+FVector(0,0,30);return;}
    if(FVector2D::Distance(At,To)>.3f)Me->AddMovementInput(Way);
    Stood=FVector::Dist2D(Here,AutoWas)<1?Stood+GetWorld()->GetDeltaSeconds():0;AutoWas=Here;
    Gaze=Next+FVector(0,0,40);
}

// ---- a fight with an oar ----
bool ALakeMission::Strikes(const FHands& H,const FVector& At,float& Gap,bool& bFacing,float Dt)
{
    const FVector Mine=Me->GetActorLocation();
    Gap=FVector::Dist2D(Mine,At);bFacing=FMath::Abs(FMath::FindDeltaAngleDegrees(Me->GetControlRotation().Yaw,(At-Mine).Rotation().Yaw))<38;
    Swing=FMath::Max(0.f,Swing-Dt);Beat-=Dt;
    const bool bStrikes=(H.bStrike||H.bUse)&&Swing<=0&&!H.bGuard;
    const float S=Swing>0?FMath::Sin(PI*Swing/.5f):0;
    Paddle->SetRelativeLocationAndRotation(H.bGuard?FVector(52,4,-12):FVector(48+22*S,26-20*S,-34+16*S),H.bGuard?FRotator(4,80,0):FRotator(62-70*S,-18-30*S,0));
    if(bStrikes){Swing=.5f;LakeHear(this,TEXT("Swish"),FVector::ZeroVector,.8f);}
    return bStrikes;
}
void ALakeMission::Blows(FLakePerson& Him,const FHands& H,bool bStrikes,float Gap,bool bFacing,float Dt)
{
    const FVector Mine=Me->GetActorLocation();
    GaugeName=TEXT("Strength");Prompt=TEXT("Left mouse   Strike     Hold right mouse   Guard");Him.Face(Mine,Dt);
    if(Phase==1)                                 // closing in
    {
        if(Gap>235)Him.Go(FVector(Mine.X,Mine.Y,0),170,Dt,215);else Him.Act(TEXT("Idle"));
        if(Beat<=0&&Gap<260){Phase=2;Beat=.46f;Him.Act(TEXT("Idle"));Him.Act(TEXT("Punch"),false);}
    }
    else if(Phase==2)                            // the blow is on its way
    {
        if(Beat<=0)
        {
            Phase=3;Beat=1.0f;
            if(H.bGuard&&bFacing){Beat=1.7f;LakeHear(this,TEXT("Clack"));Hint=TEXT("Now, while he is open");HintLeft=1.4f;}
            else if(Gap<285){Gauge=FMath::Max(0.f,Gauge-.34f);Dark=.75f;UE_LOG(LogTemp,Display,TEXT("NIGHT he lands a blow"));}
        }
    }
    else if(Beat<=0){Phase=1;Beat=FMath::FRandRange(.5f,1.1f);}
    if(bStrikes&&Gap<295&&bFacing)
    {
        if(Phase==3){--His;++Landed;Him.Act(TEXT("Idle"));Him.Act(TEXT("Hit"),false);Beat=FMath::Max(Beat,.7f);}
        else{Hint=Parries;HintLeft=1.2f;}
    }
    Bar=His/3.f;BarLow=BarHigh=0;
}

// ---- the lake ----
void ALakeMission::MakeWater()
{
    FLakeSheet S;constexpr int32 Rings=66,Spokes=120;
    S.Add(FVector::ZeroVector,0,0);
    for(int32 R=1;R<=Rings;++R)for(int32 K=0;K<Spokes;++K)
    {
        const float A=2*PI*K/Spokes,D=12000*FMath::Pow(float(R)/Rings,1.65f);S.Add({D*FMath::Cos(A),D*FMath::Sin(A),0},D/100,A);
    }
    const auto At=[](int32 R,int32 K){return 1+(R-1)*Spokes+K%Spokes;};
    for(int32 K=0;K<Spokes;++K)S.T.Add({0,At(1,K+1),At(1,K)});
    for(int32 R=1;R<Rings;++R)for(int32 K=0;K<Spokes;++K)S.Quad(At(R,K),At(R,K+1),At(R+1,K+1),At(R+1,K));
    Swell=Sheet(S,TEXT("M_LakeSwell"),RootComponent);Swell->SetBoundsScale(1.2f);
    Sea.Add(Cast<UMaterialInstanceDynamic>(Swell->GetMaterial(0)));
    for(TActorIterator<AStaticMeshActor> It(GetWorld());It;++It)
        if(UMaterialInterface* M=It->GetStaticMeshComponent()->GetMaterial(0))if(M->GetBaseMaterial()->GetName()==TEXT("M_LakeWater"))Sea.Add(It->GetStaticMeshComponent()->CreateDynamicMaterialInstance(0));
}
FVector ALakeMission::Wave(const FVector2D& At) const
{
    // Height in cm at one place, with the slope along x and y.
    const FVector2D P((At.X-90000)/100,(At.Y-70000)/100);FVector Out3=FVector::ZeroVector;
    for(const FSwell& S:Swells)
    {
        const float K=2*PI/S.Long,A=FMath::DegreesToRadians(S.Turn),X=FMath::Cos(A),Y=FMath::Sin(A),W=.9f*FMath::Sqrt(9.81f*K);
        const float F=K*(X*P.X+Y*P.Y)-W*Clock+S.Phase;Out3.Z+=100*Now.Swell*S.High*FMath::Sin(F);
        const float D=Now.Swell*S.High*K*FMath::Cos(F);Out3.X+=D*X;Out3.Y+=D*Y;
    }
    return Out3;
}
void ALakeMission::Float(FLakeHull& B,float Dt)
{
    const FVector F=B.Way(),R(-F.Y,F.X,0);const float Long=290*B.Size,Wide=95*B.Size;
    const auto High=[this](const FVector& P){return float(Wave(FVector2D(P)).Z);};
    const float Bow=High(B.Pos+F*Long),Aft=High(B.Pos-F*Long),Port=High(B.Pos-R*Wide),Star=High(B.Pos+R*Wide);
    B.Heave=FMath::FInterpTo(B.Heave,(Bow+Aft+Port+Star)/4,Dt,7);B.Pitch=FMath::FInterpTo(B.Pitch,FMath::RadiansToDegrees(FMath::Atan2(Bow-Aft,2*Long)),Dt,5);
    B.Roll=FMath::FInterpTo(B.Roll,FMath::RadiansToDegrees(FMath::Atan2(Port-Star,2*Wide))*.55f+B.Spin*.08f,Dt,4);
    B.Root->SetWorldLocationAndRotation(FVector(B.Pos.X,B.Pos.Y,B.Heave),FRotator(B.Pitch,B.Head,B.Roll));
}
void ALakeMission::Oar(UStaticMeshComponent* C,const FLakeHull& B,float Hand,float Power,float Stroke)
{
    const float K=B.Size<1?.70f:1,Dip=8+Power*7*FMath::Cos(Stroke),Swung=Power*22*FMath::Sin(Stroke);
    C->SetRelativeLocationAndRotation(B.Size<1?FVector(-46,Hand*74,64):FVector(-190,Hand*102,76),FRotator(-Dip,Hand*(90-Swung),0));C->SetRelativeScale3D(FVector(K));
}
void ALakeMission::Water(const TArray<const FLakeHull*>& Boats,bool bNear)
{
    static const FName Names[]={TEXT("Boat"),TEXT("Boat1"),TEXT("Boat2")};
    Swell->SetVisibility(bNear);Swell->SetWorldLocation(FVector(Boats[0]->Pos.X,Boats[0]->Pos.Y,0));
    FLinearColor Sizes(0,0,0,0);for(int32 I=0;I<Boats.Num();++I)Sizes.Component(I)=Boats[I]->Size;
    for(UMaterialInstanceDynamic* M:Sea)if(M)
    {
        for(int32 I=0;I<Boats.Num();++I){const FLakeHull& B=*Boats[I];const FVector Way=B.Way();M->SetVectorParameterValue(Names[I],FLinearColor(B.Pos.X,B.Pos.Y,Way.X,Way.Y));}
        // Close to the planks in a calm, wider when she pitches.
        M->SetVectorParameterValue(TEXT("Sizes"),Sizes);M->SetVectorParameterValue(TEXT("Line"),FMath::Lerp(FLinearColor(.912f,3.551f,3.101f,1.135f),FLinearColor(1.02f,3.75f,2.6f,.72f),FMath::Clamp((Now.Swell-.08f)*4,0.f,1.f)));
        M->SetScalarParameterValue(TEXT("Hole"),bNear?11900:0);M->SetScalarParameterValue(TEXT("Swell"),Now.Swell);M->SetScalarParameterValue(TEXT("Clock"),Clock);
    }
}
void ALakeMission::EndPlay(const EEndPlayReason::Type Why)
{
    for(UMaterialInstanceDynamic* M:Sea)if(M){M->SetScalarParameterValue(TEXT("Hole"),0);M->SetVectorParameterValue(TEXT("Boat"),FLinearColor(0,0,1,0));}
    Super::EndPlay(Why);
}
