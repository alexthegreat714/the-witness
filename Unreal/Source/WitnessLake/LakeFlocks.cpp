#include "LakeFlocks.h"
#include "LakeSound.h"
#include "Townsfolk.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Dom/JsonObject.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

namespace
{
    // The same numbers as in LakeFolds.cpp and Tools/sheep_kit.py, goat_kit.py and ox_kit.py.
    struct FKind{const TCHAR* Name;float Tall,Arm,Thigh,Side;FVector Neck,Tail;float Bows,Belly;};
    const FKind Kinds[]={{TEXT("Sheep"),.46f,20,-27,10,{30,0,60},{-40,0,58},64,31},{TEXT("Goat"),.53f,20,-27,8,{30,0,66},{-38,0,66},80,29},{TEXT("Ox"),.80f,40,-49.6f,13.6f,{51.2,0,90.4},{-77.6,0,112},78,50}};
    const TCHAR* const Names[]={TEXT("Body"),TEXT("Neck"),TEXT("Tail"),TEXT("Arm"),TEXT("Shin"),TEXT("Thigh"),TEXT("Hock")};
    constexpr int32 Each=UE_ARRAY_COUNT(Names);
    constexpr float Near=13000,Dawn=5.9f,Dusk=18.4f;
}
void FLakeFlocks::Read(UWorld& World)
{
    FString Text;TSharedPtr<FJsonValue> All;Tries=0;
    if(!FFileHelper::LoadFileToString(Text,*(FPaths::ProjectContentDir()/TEXT("Town/flocks.json")))||!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text),All)){UE_LOG(LogTemp,Error,TEXT("TOWN the flocks are not in this build"));return;}
    TArray<TSharedPtr<FJsonValue>> Herds=All->AsArray();TSharedPtr<FJsonObject> More;if(FFileHelper::LoadFileToString(Text,*(FPaths::ProjectContentDir()/TEXT("Town/fields.json")))&&FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text),More))Herds.Append(More->GetArrayField(TEXT("herds")));
    AActor* Of=World.SpawnActor<AActor>();USceneComponent* Root=NewObject<USceneComponent>(Of);Root->SetMobility(EComponentMobility::Movable);Of->SetRootComponent(Root);Root->RegisterComponent();
    for(const FKind& K:Kinds)for(const TCHAR* Part:Names)
    {
        UInstancedStaticMeshComponent* C=NewObject<UInstancedStaticMeshComponent>(Of);C->SetMobility(EComponentMobility::Movable);C->SetStaticMesh(LakeKit(*(FString(K.Name)+Part)));C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        C->bAffectDistanceFieldLighting=false;C->bAffectDynamicIndirectLighting=false;C->SetCullDistances(42000,48000);C->SetNumCustomDataFloats(1);C->SetupAttachment(Root);C->RegisterComponent();C->CheckPSOPrecachingAndBoostPriority(EPSOPrecachePriority::Highest);C->SetVisibility(false);Parts.Add(C);
    }
    int32 Many[UE_ARRAY_COUNT(Kinds)]={};FRandomStream R(9173),N(77);
    for(const auto& V:Herds)
    {
        const auto& O=V->AsObject();FFlock& F=Flocks.AddDefaulted_GetRef();for(const auto& Q:O->GetArrayField(TEXT("way")))F.Way.Add(FVector2D(Q->AsArray()[0]->AsNumber(),Q->AsArray()[1]->AsNumber()));
        F.First=Is.Num();F.Side=R.FRandRange(0,2*PI);const int32 Of0=O->GetIntegerField(TEXT("sheep")),Goats=Of0+O->GetIntegerField(TEXT("goats"));int32 Cattle=0;O->TryGetNumberField(TEXT("cattle"),Cattle);const int32 Whole=Goats+Cattle;F.Many=Whole;
        for(int32 I=0;I<Whole;++I)
        {
            FOne& One=Is.AddDefaulted_GetRef();One.Kind=I<Of0?0:I<Goats?1:2;One.Id=Many[One.Kind]++;One.Size=(R.FRand()<.13f?.62f:1)*R.FRandRange(.92f,1.06f);One.Rhythm=R.FRandRange(0,2*PI);One.Late=R.FRandRange(0,.11f);One.Yaw=R.FRandRange(0,360);
        }
        // At every stop each has its own place, none on top of another.
        for(int32 S=0;S<Stops;++S)for(int32 I=0;I<Whole;++I)
        {
            FVector2D Best=FVector2D::ZeroVector;double Room=-1;
            for(int32 Try=0;Try<14;++Try)
            {
                const float A=R.FRandRange(0,2*PI),D=FMath::Sqrt(R.FRand())*(Cattle?260:175)*FMath::Sqrt(float(Whole));const FVector2D P(D*FMath::Cos(A),D*FMath::Sin(A)*.7f);double Gap=1e9;
                for(int32 J=0;J<I;++J)Gap=FMath::Min(Gap,FVector2D::Distance(P,Is[F.First+J].Off[S]));if(Gap>Room){Room=Gap;Best=P;}if(Gap>(Cattle?380:210))break;
            }
            Is[F.First+I].Off[S]=Best;
        }
        // And at night one round the fire.
        const TArray<TSharedPtr<FJsonValue>>* Fire;if((F.bFire=O->TryGetArrayField(TEXT("fire"),Fire)))F.Fire=FVector2D((*Fire)[0]->AsNumber(),(*Fire)[1]->AsNumber());
        for(int32 I=0;I<Whole;++I)
        {
            FVector2D& P=Is[F.First+I].Off[Stops];double Room=-1;
            for(int32 Try=0;Try<24;++Try){const float A=N.FRandRange(0,2*PI),D=370+72*FMath::Sqrt(float(Whole))*FMath::Sqrt(N.FRand());const FVector2D Q(D*FMath::Cos(A),D*FMath::Sin(A));double Gap=1e9;for(int32 J=0;J<I;++J)Gap=FMath::Min(Gap,FVector2D::Distance(Q,Is[F.First+J].Off[Stops]));if(Gap>Room){Room=Gap;P=Q;}if(Gap>125)break;}
        }
    }
    for(int32 K=0;K<UE_ARRAY_COUNT(Kinds);++K)for(int32 P=0;P<Each;++P){TArray<FTransform> T;T.Init(FTransform(FQuat::Identity,FVector(0,0,-100000)),Many[K]*(P<3?1:2));Parts[K*Each+P]->AddInstances(T,false,true);}
    // Each has its own coat: M_TownFur reads the number.
    for(const FOne& One:Is){float Coat=FRandomStream(One.Id*7919+13).FRand();if(One.Kind==2)Coat=Coat<.45f?Coat:Coat<.80f?.76f+(Coat-.45f)*.38f:.91f+(Coat-.80f)*.4f;Coat+=One.Kind;for(int32 P=0;P<Each;++P)for(int32 S=0;S<(P<3?1:2);++S)Parts[One.Kind*Each+P]->SetCustomDataValue(P<3?One.Id:One.Id*2+S,0,Coat);}
    UE_LOG(LogTemp,Display,TEXT("TOWN %d sheep, goats and cattle in %d flocks and herds"),Is.Num(),Flocks.Num());
}
FVector2D FLakeFlocks::Where(const FFlock& F,float Late,const FVector2D* Off) const
{
    if(F.bFire&&(Hour>Dusk+4*Late||Hour<Dawn+2*Late))return F.Fire+(Off?Off[Stops]:FVector2D::ZeroVector);
    const float U=FMath::Clamp((Hour-Dawn)/(Dusk-Dawn),0.f,.9999f)*Stops;const int32 To=int32(U),From=FMath::Max(0,To-1);
    const float A=FMath::Clamp((U-To-Late)/.3f,0.f,1.f);
    return FMath::Lerp(F.Way[From]+(Off?Off[From]:FVector2D::ZeroVector),F.Way[To]+(Off?Off[To]:FVector2D::ZeroVector),A);
}
void FLakeFlocks::Ground(UWorld& World,FOne& One) const
{
    FHitResult Hit;const float From=One.bStood?One.At.Z+130:30000;
    if(!World.LineTraceSingleByChannel(Hit,FVector(One.At.X,One.At.Y,From),FVector(One.At.X,One.At.Y,One.bStood?One.At.Z-300:-500),ECC_Visibility)||Hit.bStartPenetrating){One.bStood=false;return;}
    One.At.Z=Hit.ImpactPoint.Z;const FVector N=Hit.ImpactNormal,H=FRotator(0,One.Yaw,0).Vector();One.bStood=true;
    if(N.Z>.7f)One.Pitch=FMath::RadiansToDegrees(FMath::Atan2(-(N|H),N.Z));
}
void FLakeFlocks::Pose(FOne& One,bool bLegs)
{
    const FKind& K=Kinds[One.Kind];const float R=One.Rhythm;const int32 P=One.Kind*Each;const float L=One.Lies;const FTransform Body(FRotator(One.Pitch,One.Yaw,0),One.At-FVector(0,0,K.Belly*One.Size*L),FVector(One.Size));
    const auto Put=[&](int32 Part,int32 Id,const FTransform& T){Parts[P+Part]->UpdateInstanceTransform(Id,T,true,false,true);Moved.Add(P+Part);};
    const FRotator Neck(-(K.Bows+2.5f*FMath::Sin(Clock*4.7f+R))*One.Down+3*FMath::Sin(Clock*.7f+R),(4+15*(1-One.Down))*FMath::Sin(Clock*.37f+2*R),0),Tail(-4,10*FMath::Sin(Clock*1.1f+R)*(1+FMath::Max(0.f,FMath::Sin(Clock*.29f+R))),0);
    Put(1,One.Id,FTransform(Neck,K.Neck)*Body);Put(2,One.Id,FTransform(Tail,K.Tail)*Body);if(!bLegs)return;
    // Lying down it folds the lower legs back under the upper ones, which go as far forward as keeps the knees off the ground.
    const auto Bent=[](float C){return FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(C,0.f,1.f)));};const float Knee=Bent((87*K.Tall-K.Belly-5)/(42*K.Tall)),Hock=13+Bent((98*K.Tall-K.Belly-5)/(46.7f*K.Tall));
    Put(0,One.Id,Body);const float Swing=(One.Pace>150?27:19)*FMath::Min(1.f,One.Pace/45);
    for(int32 S=0;S<2;++S)
    {
        // A walk: left hind, left fore, right hind, right fore. The lower leg folds while the foot is in the air.
        const float Y=(S?1:-1)*K.Side,F=One.Stride+S*PI+.5f*PI,H=One.Stride+S*PI;const auto Fold=[&](float A){return Swing*1.5f*FMath::Max(0.f,FMath::Cos(A));};
        const FTransform Arm(FRotator(Swing*FMath::Sin(F)+Knee*L,0,0),FVector(K.Arm,Y,87*K.Tall)),Thigh(FRotator(Swing*.85f*FMath::Sin(H)+Hock*L,0,0),FVector(K.Thigh,Y,98*K.Tall));
        Put(3,One.Id*2+S,Arm*Body);Put(4,One.Id*2+S,FTransform(FRotator(-Fold(F)-(Knee+87)*L,0,0),FVector(1.4f,0,-42)*K.Tall)*Arm*Body);
        Put(5,One.Id*2+S,Thigh*Body);Put(6,One.Id*2+S,FTransform(FRotator(Fold(H)*.7f-(Hock+86)*L,0,0),FVector(-10.5f,0,-45.5f)*K.Tall)*Thigh*Body);
    }
}
void FLakeFlocks::Herd(UWorld& World,const FVector& Eye,float Dt)
{
    int32 Best=-1;double Gap=bOut?1.1e4:0;
    for(int32 I=0;I<Flocks.Num();++I)if(const double D=FVector2D::Distance(Where(Flocks[I],.05f,nullptr),FVector2D(Eye));D<Gap){Gap=D;Best=I;}
    if(Best<0){if(With>=0){Man.Hide(true);With=-1;}return;}
    const auto Beside=[&]{const FFlock& F=Flocks[Best];return Where(F,.02f,nullptr)+FVector2D(FMath::Cos(F.Side),FMath::Sin(F.Side))*(190*FMath::Sqrt(float(F.Many))+120);};
    const FVector2D To=Beside();
    if(With!=Best)
    {
        if(!Man.Actor.IsValid())
        {
            if(!Man.Make(&World,TEXT("Salter"),TEXT("Elder"))){Flocks.Reset();return;}
            UStaticMeshComponent* C=NewObject<UStaticMeshComponent>(Man.Actor.Get());C->SetMobility(EComponentMobility::Movable);C->SetStaticMesh(LakeKit(TEXT("Staff")));C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            C->SetupAttachment(Man.Actor->GetRootComponent());C->SetRelativeLocation(FVector(-33,20,0));C->RegisterComponent();Staff=C;
        }
        FHitResult Hit;if(!World.LineTraceSingleByChannel(Hit,FVector(To,30000),FVector(To,-500),ECC_Visibility))return;
        With=Best;Man.Hide(false);Man.Doing=NAME_None;Man.Act(TEXT("Idle"));Man.Stand(Hit.ImpactPoint,FMath::RadiansToDegrees(Flocks[Best].Side)+180);bManGoes=false;
    }
    const double Off=FVector2D::Distance(FVector2D(Man.Feet()),To);if(Off>260)bManGoes=true;
    if(bManGoes)bManGoes=!Man.Go(FVector(To,Man.Feet().Z),Off>900?150:88,Dt,40);
    else{Man.Act(TEXT("Idle"));Man.Face(FVector::Dist2D(Eye,Man.Feet())<420?Eye:FVector(Where(Flocks[Best],.05f,nullptr),0),Dt);}
    if(UStaticMeshComponent* C=Staff.Get()){const float A=bManGoes?9*FMath::Sin(Clock*4.4f):0;C->SetRelativeLocationAndRotation(FVector(-33,20-1.2f*A,0),FRotator(0,0,A));}
}
void FLakeFlocks::Tick(UWorld& World,const FVector& Eye,float Dt)
{
    if(!Flocks.Num()){if(Tries<=0||(Wait-=Dt)>0)return;Wait=1;--Tries;for(TActorIterator<ALakeMission> It(&World);It;++It){Read(World);break;}return;}
    Clock+=Dt;
    if((Look-=Dt)<=0)
    {
        Look=.2f;bool bNow=false;for(TActorIterator<ATownsfolk> It(&World);It;++It){Hour=It->Hour;bNow=Hour>Dawn&&Hour<Dusk;break;}
        if(bNow!=bOut||!bTold)
        {
            // Those that have no fire to lie by are taken home at dusk.
            bOut=bNow;bTold=true;for(auto& C:Parts)C->SetVisibility(true);if(!bOut&&With>=0){Man.Hide(true);With=-1;}
            for(const FFlock& F:Flocks)if(!F.bFire)for(int32 I=F.First;I<F.First+F.Many;++I){FOne& One=Is[I];One.bStood=false;if(!bOut){One.At.Z=-100000;Pose(One,true);}}
            UE_LOG(LogTemp,Display,TEXT("TOWN the flocks are %s at %.1f"),bOut?TEXT("out"):TEXT("in"),Hour);
        }
    }
    if(!bTold)return;
    // The engine leaves a kind of beast out until the shaders of its coat are ready.
    if(!bDrawn&&Clock>1){bDrawn=!Parts.ContainsByPredicate([](const auto& C){return C->IsPSOPrecaching();});if(bDrawn)UE_LOG(LogTemp,Display,TEXT("TOWN the flocks' coats are ready after %.0f s"),Clock);}
    // Those far off are set down where they have got to, one flock after another.
    if((Far-=Dt)<=0)
    {
        Far=.2f;Next=(Next+1)%Flocks.Num();const FFlock& F=Flocks[Next];const double D=FVector2D::Distance(Where(F,.05f,nullptr),FVector2D(Eye));
        if(D>Near&&D<60000&&(bOut||F.bFire))for(int32 I=F.First;I<F.First+F.Many;++I){FOne& One=Is[I];const FVector2D P=Where(F,One.Late,One.Off);if(One.bStood&&FVector2D::Distance(P,FVector2D(One.At))<40)continue;One.At.X=P.X;One.At.Y=P.Y;One.Pace=0;One.Push=FVector2D::ZeroVector;One.Lies=bOut?0:1;Ground(World,One);if(One.bStood)Pose(One,true);}
    }
    for(const FFlock& F:Flocks)
    {
        if(!bOut&&!F.bFire||FVector2D::Distance(Where(F,.05f,nullptr),FVector2D(Eye))>Near)continue;
        for(int32 I=F.First;I<F.First+F.Many;++I)
        {
            FOne& One=Is[I];const bool bWent=One.bGoes;if(!One.bStood){const FVector2D P=Where(F,One.Late,One.Off);One.At=FVector(P,0);One.Pace=0;One.Lies=bOut?0:1;Ground(World,One);if(!One.bStood)continue;Pose(One,true);continue;}
            const FVector2D From(One.At-Eye);const double Close=From.Size();const bool bShy=Close<(One.Kind==2||!bOut?210:430)&&FMath::Abs(One.At.Z-Eye.Z)<500;
            One.Push=bShy?One.Push+From/FMath::Max(Close,1.)*330*Dt:One.Push*FMath::Max(0.f,1-Dt*.35f);
            const FVector2D Gap=Where(F,One.Late,One.Off)+One.Push.GetClampedToMaxSize(900)-FVector2D(One.At);const double Off=Gap.Size();
            One.bGoes=One.bGoes?Off>22:Off>(bShy?40:115);const float Heading=FMath::RadiansToDegrees(FMath::Atan2(Gap.Y,Gap.X)),Turn=One.bGoes?FMath::FindDeltaAngleDegrees(One.Yaw,Heading):0;
            const float Lay=One.Lies;One.Lies=FMath::FInterpConstantTo(Lay,!bOut&&!One.bGoes&&One.Pace<3?1:0,Dt,bShy?1.6f:.35f+.2f*FMath::Sin(One.Rhythm));if(Lay<.05f)One.Yaw+=FMath::Clamp(Turn,-(bShy?320:130)*Dt,(bShy?320:130)*Dt);
            const float Want=One.bGoes&&One.Lies<.05f?FMath::Clamp(float(Off)*.8f,38.f,bShy?One.Kind==2?120.f:290.f:Off>500?170.f:88.f)*FMath::Clamp(1.25f-FMath::Abs(Turn)/70,0.f,1.f):0;One.Pace=FMath::FInterpTo(One.Pace,Want,Dt,5);
            if(One.Pace>2){const FVector Step=FRotator(0,One.Yaw,0).Vector()*FMath::Min(double(One.Pace*Dt),Off);One.At.X+=Step.X;One.At.Y+=Step.Y;One.Stride+=One.Pace*Dt/((One.Pace>150?88:62)*One.Size*Kinds[One.Kind].Tall/.46f)*2*PI;Ground(World,One);if(!One.bStood)continue;}
            const float R=One.Rhythm,Up=FMath::Sin(Clock*(.43f+.07f*FMath::Cos(R))+R)+.47f*FMath::Sin(Clock*.83f+3*R);
            One.Down=FMath::FInterpTo(One.Down,One.Pace>12?.12f:!bOut?(FMath::Sin(R*7)>.2f?.16f:.62f):1-FMath::SmoothStep(.35f,.95f,Up),Dt,2.6f);
            const bool bLegs=One.Pace>2||bWent||Lay!=One.Lies;if(bLegs||Close<4500)Pose(One,bLegs);
        }
        if((Cry-=Dt)<0){const FOne& One=Is[F.First+FMath::RandHelper(F.Many)];Cry=One.Kind==2||!bOut?FMath::FRandRange(11.f,32.f):FMath::FRandRange(2.5f,9.f);if(FVector::Dist(One.At,Eye)<5000)LakeHear(&World,Kinds[One.Kind].Name,One.At+FVector(0,0,50),.7f);}
    }
    Herd(World,Eye,Dt);
    for(const int32 I:Moved)Parts[I]->MarkRenderInstancesDirty();Moved.Reset();
}
