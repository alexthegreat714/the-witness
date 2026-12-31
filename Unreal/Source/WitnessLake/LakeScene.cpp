#include "LakeScene.h"
#include "DayJob.h"
#include "LakeSound.h"
#include "Townsfolk.h"
#include "LakeRegion.h"
#include "LakeStory.h"
#include "LakeBasketQA.inl"
#include "LakeStoryMotion.inl"
#include "Animation/AnimSequenceTransformProviderData.h"
#include "Camera/CameraComponent.h"
#include "Components/DynamicMeshComponent.h"
#include "Components/InstancedSkinnedMeshComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Dom/JsonObject.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

namespace
{
    constexpr float Stool=43,Natural=140,Hip=90;            // how far a man comes down to sit, the pace the walk was recorded at, and how high his hips are
    constexpr float Ass=.80f;                               // a donkey beside a horse
    FString Word(const TCHAR* Name){FString V;FParse::Value(FCommandLine::Get(),Name,V,false);return V.TrimQuotes();}
}
int32 LakeAct(const ULakeStory& Story){return Story.Past.Contains(TEXT("Halfway There"))?2:1;}
void LakeSteed(FLakeHorse& H,AActor* Of,bool bDonkey)
{
    H.Rhythm=float(Of->GetComponents().Num()%37)*2.399963f;
    USceneComponent* R=NewObject<USceneComponent>(Of);R->SetMobility(EComponentMobility::Movable);R->SetupAttachment(Of->GetRootComponent());R->RegisterComponent();H.Root=R;
    const auto Limb=[&](const TCHAR* Part,USceneComponent* To,const FVector& At)
    {
        UStaticMeshComponent* C=NewObject<UStaticMeshComponent>(Of);C->SetMobility(EComponentMobility::Movable);C->SetStaticMesh(LakeKit(*(FString(bDonkey?TEXT("Donkey"):TEXT("Horse"))+Part)));
        C->SetCollisionEnabled(ECollisionEnabled::NoCollision);C->bAffectDistanceFieldLighting=false;C->SetupAttachment(To);C->SetRelativeLocation(At);C->RegisterComponent();return C;
    };
    // A donkey's parts are cut to its own size already, and its joints are nearer together.
    const float K=bDonkey?Ass:1;Limb(TEXT("Body"),R,FVector::ZeroVector);H.Neck=Limb(TEXT("Neck"),R,FVector(52,0,118)*K);H.Tail=Limb(TEXT("Tail"),R,FVector(bDonkey?-79:-86,0,112)*K);
    for(int32 I=0;I<4;++I)
    {
        const bool bFront=I<2;const float S=I%2?1:-1;
        H.Upper[I]=Limb(bFront?TEXT("Arm"):TEXT("Thigh"),R,(bFront?FVector(44,S*15,87):FVector(-58,S*15,98))*K);H.Lower[I]=Limb(bFront?TEXT("Shin"):TEXT("Hock"),H.Upper[I].Get(),(bFront?FVector(1.4,0,-42):FVector(-10.5,0,-45.5))*K);
    }
}

// ---- a crowd on the road ----
ALakeThrong::ALakeThrong()
{
    PrimaryActorTick.bCanEverTick=true;PrimaryActorTick.TickGroup=TG_PostPhysics;RootComponent=CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}
bool ALakeThrong::Open()
{
    // They look as the townspeople do, but are not the same people.
    FString Text;TSharedPtr<FJsonObject> All;
    if(!FFileHelper::LoadFileToString(Text,*(FPaths::ProjectContentDir()/TEXT("Town/capernaum.json")))||!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text),All)){UE_LOG(LogTemp,Error,TEXT("NIGHT no crowd in this build"));return false;}
    for(const TSharedPtr<FJsonValue>& V:All->GetArrayField(TEXT("people")))
    {
        FLook L;const TSharedPtr<FJsonObject> O=V->AsObject();L.Kind=O->GetIntegerField(TEXT("kind"));L.Size=O->GetNumberField(TEXT("size"));for(const TSharedPtr<FJsonValue>& X:O->GetArrayField(TEXT("looks")))L.Dye.Add(X->AsNumber());Looks.Add(MoveTemp(L));
    }
    for(int32 K=0;K<5;++K)
    {
        UInstancedSkinnedMeshComponent* B=nullptr;UAnimSequenceTransformProviderDataInstance* L=nullptr;float H=0;if(!LakeBody(this,K,B,L,H))return false;
        Bodies.Add(B);Limbs.Add(L);Hips.Add(H);
    }
    const auto Goods=[this](const TCHAR* Name){UInstancedStaticMeshComponent* C=NewObject<UInstancedStaticMeshComponent>(this);C->SetMobility(EComponentMobility::Movable);C->SetStaticMesh(LakeKit(Name));C->SetCollisionEnabled(ECollisionEnabled::NoCollision);C->bAffectDistanceFieldLighting=false;C->SetupAttachment(RootComponent);C->RegisterComponent();return C;};
    Staffs=Goods(TEXT("Staff"));Packs=Goods(TEXT("Bundle"));return true;
}
void ALakeThrong::Clear()
{
    for(FOne& P:People){Bodies[P.Kind]->RemoveInstance(P.Id);Limbs[P.Kind]->DeallocateTrack(P.Track);}
    People.Reset();Lines.Reset();Shun.Reset();if(Staffs)Staffs->ClearInstances();if(Packs)Packs->ClearInstances();Way=1;
}
ALakeThrong::FOne& ALakeThrong::Make(int32 Seed)
{
    FRandomStream R(Seed*7919+13);const FLook& L=Looks[R.RandHelper(Looks.Num())];
    FOne& P=People.AddDefaulted_GetRef();P.Kind=L.Kind;P.Size=L.Size;P.Track=Limbs[P.Kind]->AllocateTrack();P.Id=Bodies[P.Kind]->AddInstance(FTransform(FVector(0,0,-90000)),P.Track,true);
    Bodies[P.Kind]->SetCustomData(P.Id,TConstArrayView<float>(L.Dye));P.bStaff=P.Size>.9f&&P.Kind!=1&&R.FRand()<.45f;P.bPack=P.Size>.85f&&R.FRand()<.5f;return P;
}
void ALakeThrong::Act(FOne& P,int32 Move,float Rate)
{
    if(P.Doing==Move&&FMath::Abs(P.Pace-Rate)<.22f)return;
    P.Doing=Move;P.Pace=Rate;FAnimSequenceTrackAutoPlayData A;A.SequenceIndex=Move;A.BlendTime=.3f;A.PlayRate=Rate;A.Position=Limbs[P.Kind]->GetSequencePlayLength(Move)*FMath::Frac(P.Track*.37f);Limbs[P.Kind]->SetAutoPlayData(P.Track,0,A);
}
void ALakeThrong::Show(FOne& P,const FTransform& At)
{
    const bool bFar=FVector::DistSquared(At.GetLocation(),P.Now.GetLocation())>90000;Bodies[P.Kind]->SetInstanceTransforms(P.Id,At,bFar?At:P.Now,true);P.Now=At;
}
void ALakeThrong::Stream(const TArray<FVector>& Line,int32 Count,float Wide,TFunction<float(float)> Pace,int32 Seed)
{
    if(Line.Num()<3)return;
    const int32 L=Lines.Add({Line,Pace}),Lanes=FMath::Max(1,FMath::RoundToInt(Wide/1.05f));
    // Where they go slowly they stand closer.
    TArray<float> Time;Time.Add(0);for(int32 I=0;I+1<Line.Num();++I)Time.Add(Time.Last()+1/FMath::Max(.05f,Pace?Pace(I):1.f));
    FRandomStream R(Seed);const int32 Each=FMath::Max(1,Count/Lanes);
    for(int32 I=0;I<Lanes*Each;++I)
    {
        const int32 K=I%Lanes;const float T=Time.Last()*FMath::Clamp((I/Lanes+.5f+.45f*K/Lanes+R.FRandRange(-.22f,.22f))/Each,0.f,.999f);
        int32 S=0;while(S+2<Time.Num()&&Time[S+1]<T)++S;
        FOne& P=Make(Seed+I);P.Line=L;P.S=S+(T-Time[S])/FMath::Max(.01f,Time[S+1]-Time[S]);P.Lane=P.Side=(K-(Lanes-1)*.5f)*1.05f+R.FRandRange(-.16f,.16f);P.Waits=1.22f+.09f*(K*2%Lanes);
    }
}
void ALakeThrong::Keep(const FVector& At,float Yaw,int32 Do,int32 Seed)
{
    FOne& P=Make(Seed);P.bPack=P.bPack&&Do==0;P.bStaff=P.bStaff&&Do==0;
    // Asleep on his back, with his head the way Yaw goes.
    if(Do==3){const FVector Head=FRotator(0,Yaw,0).Vector();Act(P,0,.25f);Show(P,FTransform(FRotationMatrix::MakeFromYZ(FVector::UpVector,Head).ToQuat(),At-Head*88*P.Size+FVector(0,0,13*P.Size),FVector(P.Size)));return;}
    Act(P,Do,.85f+.3f*FMath::Frac(P.Track*.618f));
    Show(P,FTransform(FQuat(FRotator(0,Yaw-90,0)),At+FVector(0,0,Do==2?-(Stool+Hips[P.Kind]*P.Size-Hips[0]):1.3f*P.Size),FVector(P.Size)));
}
void ALakeThrong::Tick(float Dt)
{
    Super::Tick(Dt);Dt=FMath::Min(Dt,.1f);if(!People.Num())return;
    TArray<FTransform> Canes,Loads;
    const APlayerController* PC=GetWorld()->GetFirstPlayerController();TArray<FVector> Round=Shun;if(PC&&PC->GetPawn())Round.Add(PC->GetPawn()->GetActorLocation()-FVector(0,0,88));
    for(FOne& P:People)
    {
        if(P.Line>=0)
        {
            const FLine& L=Lines[P.Line];const int32 N=L.P.Num();
            const int32 I=FMath::Clamp(int32(P.S),0,N-2);const FVector F=(L.P[I+1]-L.P[I]).GetSafeNormal2D()*Way,R(-F.Y,F.X,0),Mid=FMath::Lerp(L.P[I],L.P[I+1],P.S-I);
            float Aside=0,Speed=P.Waits*(L.Pace?L.Pace(P.S):1.f);
            for(const FVector& Q:Round)
            {
                // Round whoever is in the way, or a moment's wait behind him.
                const FVector D=Q-(Mid+R*P.Side*100);if(FMath::Abs(D.Z)>250)continue;
                const float On=D|F,Off=D|R;if(On<-70||On>280||FMath::Abs(Off)>110)continue;
                Aside+=(Off>0?-1:1)*(1.1f-FMath::Abs(Off)/100);if(On>0&&On<95&&FMath::Abs(Off)<55)Speed*=.12f;
            }
            P.Side=FMath::FInterpTo(P.Side,P.Lane+Aside,Dt,1.6f);P.S+=Way*Speed*Dt;if(P.S>N-1.01f)P.S=0;else if(P.S<0)P.S=N-1.02f;
            const FVector At=Mid+R*P.Side*100;const float Rate=Speed*100/(Natural*P.Size);Act(P,Rate>.12f?1:0,Rate>.12f?FMath::Max(.45f,Rate):1);
            const float Turn=FMath::RInterpTo(FRotator(0,P.Now.Rotator().Yaw,0),FRotator(0,F.Rotation().Yaw-90,0),Dt,5).Yaw;Show(P,FTransform(FQuat(FRotator(0,Turn,0)),At+FVector(0,0,1.3f),FVector(P.Size)));
        }
        else Show(P,P.Now);
        if(P.bStaff){const float A=P.Doing==1?9*FMath::Sin(P.S*4.4f+P.Track):0;Canes.Add(FTransform(FRotator(0,0,A),FVector(-33,20-1.2f*A,0))*P.Now);}
        if(P.bPack)Loads.Add(FTransform(FRotator(0,0,-8),FVector(0,-21,130))*P.Now);
    }
    const auto Lay=[](UInstancedStaticMeshComponent* C,const TArray<FTransform>& At)
    {
        if(!C)return;
        if(C->GetInstanceCount()!=At.Num())
        {
            C->ClearInstances();
            if(At.Num())C->AddInstances(At,false,true);
        }
        else if(At.Num()&&C->BatchUpdateInstancesTransforms(0,At,true,false,true))
        {
            // A moving staff or pack needs only its instance buffer updated.
            C->MarkRenderInstancesDirty();
        }
    };
    Lay(Staffs,Canes);Lay(Packs,Loads);
}

// ---- a mission from beginning to end ----
bool ALakeScene::Flag(const TCHAR* Name){return FParse::Param(FCommandLine::Get(),Name);}
FString ALakeScene::Plan(const TCHAR* Name,const TCHAR* Usual){const FString V=Word(Name);return V.IsEmpty()?FString(Usual):V;}
void ALakeScene::BeginPlay()
{
    Super::BeginPlay();
    if(!SetUp()){Destroy();return;}
    MakeNight();if(bAuto&&!Story->Lines)Story->Pace=bPictures?2.6f:9;
    Dark=1;Now=Want=Light;Begins();if(Stage<0)Enter(0);
}
void ALakeScene::Enter(int32 To)
{
    if(Stage>=0)Report(Names()[Stage]);
    Prompt.Reset();HintLeft=0;
    Card.Reset();CardLeft=0;bSet=false;Stage=To;In=After=0;Phase=0;Bar=-1;Meter=Gauge=0;ShotAt=3;Goal.Reset();UE_LOG(LogTemp,Display,TEXT("NIGHT enters %s"),Names()[To]);
}
void ALakeScene::Goes(int32 To)
{
    Report(Names()[Stage]);Stage=To;In=After=0;Phase=0;Bar=-1;Meter=Gauge=0;ShotAt=3;Goal.Reset();UE_LOG(LogTemp,Display,TEXT("NIGHT goes on to %s"),Names()[To]);
}
bool ALakeScene::Tells(const TCHAR* Knot,float At,TArray<FString> Waits)
{
    if(Phase==0&&In>At){Phase=1;After=0;Story->Begin(Knot,Waits);bQuiet=false;}
    return Phase>=1&&Rested(1.4f);
}
bool ALakeScene::Rested(float Seconds){if(!bQuiet)After=0;else After+=Tock;return bQuiet&&After>Seconds;}
void ALakeScene::Ends(float Hour,const TCHAR* Last,const TCHAR* Then){if(bEnds)return;Report(Names()[Stage]);Card.Reset();CardLeft=0;bEnds=true;Opens=Hour;Last0=Last?Last:Title();Then0=Then?Then:TEXT("");In=0;Phase=0;Goal.Reset();ShotAt=-1;}
void ALakeScene::Tick(float Dt)
{
    Super::Tick(Dt);
    if(!Me||Stage<0)return;
    Dt=FMath::Min(Dt,.1f);Tock=Dt;Clock+=Dt;In+=Dt;CardLeft-=Dt;HintLeft-=Dt;Timing();Fade=0;Here=Me->GetActorLocation();
    // A key which closed the previous exchange cannot pick up an object
    // or advance the next line while the destination is still obscured.
    const bool bInteractive=bSet&&!bEnds&&Dark<.6f;
    FHands H=bInteractive?Read(Dt):FHands{};
#if !UE_BUILD_SHIPPING
    if(bInteractive&&IsA<ADayJob>()&&FirstBasketQA::Route()==TEXT("earn"))H=Auto(Dt);
#endif
    if(bInteractive)
    {
        if(H.Pick>=0)Story->Pick(H.Pick);
        Story->Tick(Dt,H.bNext);
    }
    bPicked=Story->Picked!=Was;Was=Story->Picked;bQuiet=Story->bOver&&!Story->Choices.Num();Prompt.Reset();Bar=-1;
    if(bEnds)
    {
        Fade=1;
        if(Phase==0&&Dark>.999f)
        {
            // Keep the destination if the errand finished on foot. A boat, a staged
            // camera or an airborne ending falls back to the last safe checkpoint.
            if(!bAuto&&!Me->bSeated&&!Me->bSwims&&Me->GetActorEnableCollision()&&Me->GetCharacterMovement()->IsMovingOnGround())
                Story->RememberPlace(Me);
            if(IsA<ADayJob>()&&!bRefused&&Story->LastWork!=Story->Number(TEXT("day")))
            {
                Story->LastWork=Story->Number(TEXT("day"));
                Story->Strength=FMath::Clamp(Story->Strength+1,15,100);
            }
            Phase=1;In=0;Clears();Card=Last0;CardLeft=Last0==Title()?0.f:FMath::Clamp(1.25f+.034f*Last0.Len(),1.75f,5.f);
            // Deliver the mission name over the returning street rather than
            // holding on black after ordinary jobs. Keep explicit story cards.
            if(CardLeft<=0&&Then0.IsEmpty()&&!bRefused)Then0=Last0;
            UE_LOG(LogTemp,Display,TEXT("NIGHT finished: %s, lines %d, clues %d"),*Outcome(),Story->Lines,Story->Journal.Num());
        }
        if(Phase==1&&CardLeft<=0)
        {
            for(auto& P:People)if(P.Value.Actor.IsValid())P.Value.Actor->Destroy();
            for(auto& C:Held)if(C.Value)C.Value->DestroyComponent();if(Paddle)Paddle->DestroyComponent();if(Folk)Folk->Destroy();if(Host)Host->Destroy();
            Me->GetEye()->SetRelativeLocation(FVector(0,0,72));if(!bRefused)Story->Past.Add(Title());Story->Words.Reset();
            if(bAuto||!Story->RestorePlace(Me))Place(FVector2D(12,24),Spot(FVector2D(40,14))+FVector(0,0,150));
            UE_LOG(LogTemp,Display,TEXT("NIGHT the world opens at %.1f,%.1f"),Stands().X,Stands().Y);
            ATownDay* Next=GetWorld()->SpawnActorDeferred<ATownDay>(ATownDay::StaticClass(),FTransform::Identity);Next->Story=Story;Next->bAfter=true;Next->Opens=Opens;Next->Heading=Then0;Next->FinishSpawning(FTransform::Identity);Destroy();return;
        }
    }
    else if(!bSet)
    {
        Fade=1;if(Dark>.999f){bSet=true;In=0;Fade=0;Clears();const bool bWas=Folk!=nullptr;bFolk=false;Arrange();if(bWas&&!bFolk)Crowd(false);Now=Want=Light;
            // Settle the lens at seated or reclining eye level while the
            // cut is still covered. Do not fall from standing eye height.
            Low0=Down;Me->SettleSceneHeading();
        }
    }
    else
    {
        Play(H,Dt);
        // Haul sets the base speed every frame. Leave the exhausted state alone.
        if(!bAuto&&IsA<ADayJob>()&&FMath::IsNearlyEqual(Me->Burden,.52f)&&Story->Text(TEXT("job"))==TEXT("haul"))
            Me->Burden=FMath::Clamp(.52f+(Story->Strength-55)*.004f,.38f,.68f);
        if(bSet&&!bEnds)Want=Light;else Fade=1;
    }
    if(!IsValid(this)||IsActorBeingDestroyed())return;
    if(!MovingProp.IsEmpty())FollowHands(Dt);
    if(Fleet.Num())Sails(Dt);
    if(Folk)Folk->Hour=FMath::Fmod(Folk->Hour+Dt*ATownsfolk::Pace,24.f);
    Low0=FMath::FInterpTo(Low0,Down,Dt,3);Me->GetEye()->SetRelativeLocation(FVector(0,0,72-Low0+Lift));
    Lights();Shine(Dt);
    if(!bSet||bEnds||Dark>=.6f)
    {
        Prompt.Reset();Bar=-1;
        if(Dark>=.6f&&Me->GetCharacterMovement()->IsMovingOnGround())
        {
            Me->ConsumeMovementInputVector();Me->GetCharacterMovement()->StopMovementImmediately();
        }
    }
    else if(HintLeft>0&&Story->Choices.Num()==0)Prompt=Prompt.IsEmpty()?Hint:Hint+TEXT("          ")+Prompt;
    Dark=FMath::FInterpConstantTo(Dark,Fade,Dt,.9f);
    if(ShotAt>0&&In>ShotAt&&bSet&&!bEnds){ShotAt=-1;Shot(Names()[Stage]);}
}
ALakeScene::FHands ALakeScene::Auto(float Dt)
{
    FHands H;AController* C=Me->GetController();if(!C||!bSet||bEnds||Dark>=.6f)return H;
    bBeat=int32(In*5)!=int32((In-Dt)*5);
    static const bool bBrief=Flag(TEXT("LakeBrief"));static const int32 Which=FCString::Atoi(*Plan(TEXT("LakePick="),TEXT("0")));
    static const TArray<FString> Say=[]{TArray<FString> A;Word(TEXT("LakeSay=")).ParseIntoArray(A,TEXT("|"));return A;}();
    if(Story->Choices.Num()&&bBeat&&int32(In*5)%(bPictures?8:2)==0)
    {
        H.Pick=bBrief?Story->Choices.Num()-1:FMath::Min(Which,Story->Choices.Num()-1);
        for(const FString& W:Say)if(const int32 I=Story->Choices.IndexOfByPredicate([&](const FString& S){return S.Contains(W);});I>=0){H.Pick=I;break;}
    }
    Plays(H,Dt);
    if(!Gaze.IsZero()){FRotator To=(Gaze-Me->GetEye()->GetComponentLocation()).Rotation();To.Pitch=FMath::Clamp(To.Pitch,-52.f,45.f);C->SetControlRotation(FMath::RInterpTo(C->GetControlRotation(),To,Dt,6));}
    if(In>240){UE_LOG(LogTemp,Error,TEXT("NIGHT stuck in %s at %.1f,%.1f, phase %d, to do: %s, prompt: %s, waits: %s"),Names()[Stage],Stands().X,Stands().Y,Phase,*Goal,*Prompt,*Story->Words.Left(40));FPlatformMisc::RequestExit(false);In=-1e6;}
    return H;
}
void ALakeScene::Eyes(const TCHAR* Name,float Up)
{
    const FLakePerson* P=Who(*Story->Speaker);if(!P||!P->Shown())P=Name?Who(Name):nullptr;if(!P)return;
    const float Size=P->Actor.IsValid()?P->Actor->GetActorScale3D().Z:1;Gaze=P->Feet()+FVector(0,0,(P->Doing==TEXT("Sit")?118:Up)*Size);
}

// ---- places ----
FVector2D ALakeScene::Stands() const {return Metres(Me->GetActorLocation());}
void ALakeScene::Clears()
{
    MovingProp.Reset();PropMatch.Reset();bLoweringProp=false;
    for(UStaticMeshComponent* C:Props)if(C)C->DestroyComponent();
    for(UPointLightComponent* L:Lamps)if(L)L->DestroyComponent();
    for(UDynamicMeshComponent* F:Flames)if(F){Cards.Remove(F);F->DestroyComponent();}
    for(UDynamicMeshComponent* F:Plumes)if(F)F->DestroyComponent();
    Props.Reset();Lamps.Reset();Flames.Reset();Plumes.Reset();Burn.Reset();Brands.Reset();for(auto& P:People)P.Value.Hide(true);for(auto& C:Held)if(C.Value)C.Value->SetVisibility(false,true);
    for(FLakeBeast* B:Beasts)if(B->Horse.Root.IsValid())B->Horse.Root->SetVisibility(false,true);
    Disembark();for(FLakeBoat* B:Fleet){B->bOut=false;B->Hull.Root->SetVisibility(false,true);}
    if(Host)Host->Clear();Me->bSeated=Me->bSwims=false;Me->Burden=1;Down=Low0=Lift=0;Gaze=FVector::ZeroVector;AutoTo=FVector2D(1e9,1e9);
    if(!bTown){Paths=FLakePaths();if(!Paths.Load(FPaths::ProjectContentDir()/TEXT("Town/capernaum.walk")))UE_LOG(LogTemp,Error,TEXT("NIGHT no walking map"));bTown=true;}
}
void ALakeScene::Chart(FVector2D Low,FVector2D High)
{
    FVector2D A(1e9,1e9),B(-1e9,-1e9);for(int32 K=0;K<4;++K){const FVector2D P=Map(K&1?High.X:Low.X,K&2?High.Y:Low.Y);A=FVector2D::Min(A,P);B=FVector2D::Max(B,P);}
    Paths=FLakePaths();Paths.Build(GetWorld(),*this,A,B);bTown=false;
}
void ALakeScene::Put(FVector2D At,const FVector& LookAt)
{
    const FVector To=Spot(At)+FVector(0,0,95);Me->TeleportTo(To,FRotator::ZeroRotator,false,true);Me->GetCharacterMovement()->StopMovementImmediately();
    if(AController* C=Me->GetController())C->SetControlRotation((LookAt-To-FVector(0,0,72)).Rotation());
    // The tests say so when a wall stands between him and what he is meant to see.
    if(bAuto){const FVector Eyes=To+FVector(0,0,72);FHitResult Hit;FCollisionQueryParams Skip;Skip.AddIgnoredActor(Me);const float Far=FVector::Dist(Eyes,LookAt);if(GetWorld()->LineTraceSingleByChannel(Hit,Eyes,LookAt,ECC_Pawn,Skip)&&Hit.Distance<Far-130)UE_LOG(LogTemp,Display,TEXT("NIGHT a wall %.1f m off hides what is %.1f m off: %s, at %.1f %.1f"),Hit.Distance/100,Far/100,Hit.GetComponent()?*Hit.GetComponent()->GetName():TEXT("?"),At.X,At.Y);}
}
TArray<FVector2D> ALakeScene::Curve(TArray<FVector2D> Line)
{
    for(int32 Go=0;Go<3&&Line.Num()>2;++Go)
    {
        TArray<FVector2D> Soft;Soft.Add(Line[0]);for(int32 I=0;I+1<Line.Num();++I){Soft.Add(FMath::Lerp(Line[I],Line[I+1],.25));Soft.Add(FMath::Lerp(Line[I],Line[I+1],.75));}Soft.Add(Line.Last());Line=MoveTemp(Soft);
    }
    return Line;
}
TArray<FVector> ALakeScene::Road(const TCHAR* Name,FVector2D From,FVector2D To) const
{
    TArray<FVector2D> Line;From*=100;To*=100;
    for(TActorIterator<ALakeRoad> It(GetWorld());It;++It)if(It->RoadName==Name)
    {
        int32 A=0,B=0;const TArray<FVector>& P=It->Points;const auto Off=[&](int32 I,FVector2D Q){return FVector2D::DistSquared(FVector2D(P[I]),Q);};
        for(int32 I=1;I<P.Num();++I){if(Off(I,From)<Off(A,From))A=I;if(Off(I,To)<Off(B,To))B=I;}
        for(int32 I=A;I!=B;I+=B>A?1:-1)Line.Add(FVector2D(P[I]));Line.Add(FVector2D(P[B]));
    }
    TArray<FVector> Out;if(Line.Num()<3){UE_LOG(LogTemp,Error,TEXT("NIGHT no road called %s there"),Name);return Out;}
    Line=Curve(Line);float Over=0;
    for(int32 I=0;I+1<Line.Num();++I){const float Far=FVector2D::Distance(Line[I],Line[I+1]);for(;Over<Far;Over+=100)Out.Add(Ground(FMath::Lerp(Line[I],Line[I+1],Over/Far)));Over-=Far;}
    TArray<FVector> Even=Out;for(int32 I=1;I+1<Out.Num();++I)Even[I].Z=(Out[I-1].Z+2*Out[I].Z+Out[I+1].Z)/4;return Even;
}

// ---- people ----
FLakePerson& ALakeScene::Bring(const TCHAR* Name,const TCHAR* Body,const TCHAR* Dress,FVector2D At,FVector2D Faces,TArray<const TCHAR*> More,float Size,bool bSoldier)
{
    FLakePerson& P=People.FindOrAdd(Name);if(!P.Actor.IsValid()){P.Make(GetWorld(),Body,Dress,bSoldier,MoveTemp(More));if(P.Actor.IsValid())P.Actor->SetActorScale3D(FVector(Size));}
    P.Speaker(Name);
    Stands(P,At,Faces);if(bAuto&&P.Feet().Z<-22)UE_LOG(LogTemp,Display,TEXT("NIGHT %s stands %.0f cm under water, at %.1f %.1f"),Name,-P.Feet().Z,At.X,At.Y);return P;
}
void ALakeScene::Stands(FLakePerson& P,FVector2D At,FVector2D Faces){P.Hide(false);P.Doing=NAME_None;P.Act(TEXT("Idle"));P.Stand(Spot(At),YawTo(At,Faces));P.Bound=FVector2D(1e9,1e9);}
void ALakeScene::Sits(FLakePerson& P,FVector2D At,FVector2D Faces,float Up)
{
    const float Size=P.Actor.IsValid()?P.Actor->GetActorScale3D().Z:1;P.Hide(false);P.Doing=NAME_None;P.Act(TEXT("Sit"));P.Stand(Spot(At)+FVector(0,0,Up-Stool+Hip*(1-Size)),YawTo(At,Faces));P.Bound=FVector2D(1e9,1e9);
}
bool ALakeScene::Walks(FLakePerson& P,FVector2D To,float Speed,float Dt,bool bRun)
{
    // Go already matched the clip rate to the traveled distance on this turn.
    return P.Travel(*this,Paths,To,Speed,Dt,bRun);
}
void ALakeScene::Crowd(bool bOn,float Hour)
{
    if(!bOn){if(Folk){Folk->Destroy();Folk=nullptr;}return;}
    bFolk=true;
    if(!Folk)
    {
        Folk=GetWorld()->SpawnActor<ATownsfolk>();Folk->Without(*Story);Folk->Gone.Append(Away);
        if(!Folk->Open(*this)){Folk->Destroy();Folk=nullptr;return;}
    }
    Folk->Jump(Hour);
}
ALakeThrong* ALakeScene::Throng()
{
    if(!Host){Host=GetWorld()->SpawnActor<ALakeThrong>();if(!Host->Open()){Host->Destroy();Host=nullptr;}}
    return Host;
}

// ---- things ----
UStaticMeshComponent* ALakeScene::Set(const TCHAR* Name,FVector2D At,FVector2D Faces,float Up,bool bSolid,float Size)
{
    UStaticMeshComponent* C=Piece(Name,RootComponent,FTransform(FRotator(0,YawTo(At,Faces),0),Spot(At)+FVector(0,0,Up),FVector(Size)));if(bSolid)C->SetCollisionProfileName(TEXT("BlockAll"));Props.Add(C);return C;
}
void ALakeScene::Holds(const TCHAR* Name,const FTransform& At)
{
    UStaticMeshComponent* C=Piece(Name,Me->GetEye(),At);C->SetCastShadow(false);C->SetVisibility(false,true);Held.Add(Name,C);
}
void ALakeScene::Shows(const TCHAR* Name,bool bOn,float Slow)
{
    if(!bOn&&MovingProp==Name)
    {
        const FTransform Body=LakeStoryMotion::Frame(*Me);
        FTransform Stow=Held.FindChecked(Name)->GetComponentTransform();
        Stow.SetLocation(Body.TransformPosition({25,12,-20}));
        LowerTo(Name,Stow);return;
    }
    if(const TObjectPtr<UStaticMeshComponent>* C=Held.Find(Name)){if((*C)->IsVisible()!=bOn)LakeHear(this,TEXT("Take"),FVector::ZeroVector,.7f);(*C)->SetVisibility(bOn,true);Me->Burden=bOn?Slow:1;}
}
// Only props with an authored grip call LiftFrom. Weapons, tools and
// first-person inserts keep their own transforms. Has() switches immediately
// on release even as the last half-second of set-down is still visible.
void ALakeScene::LiftFrom(const TCHAR* Name,const FTransform& Start,float Slow)
{
    auto* Slot=Held.Find(Name);if(!Slot||!Slot->Get())return;
    if(!MovingProp.IsEmpty())
    {
        if(auto* Previous=Held.Find(MovingProp))(*Previous)->SetVisibility(false,true);
        if(PropMatch.IsValid())PropMatch->SetVisibility(true);
    }
    MovingProp=Name;PropStart=Start;PropAge=0;bLoweringProp=false;PropMatch.Reset();
    (*Slot)->DetachFromComponent(FDetachmentTransformRules::KeepWorldTransform);
    (*Slot)->SetWorldTransform(Start);Shows(Name,true,Slow);
}
void ALakeScene::LowerTo(const TCHAR* Name,const FTransform& End,UStaticMeshComponent* Match)
{
    if(MovingProp!=Name){Shows(Name,false);return;}
    PropStart=Held.FindChecked(Name)->GetComponentTransform();
    PropEnd=End;PropMatch=Match;if(Match)Match->SetVisibility(false);
    PropAge=0;bLoweringProp=true;Me->Burden=1;
}
void ALakeScene::FollowHands(float Dt)
{
    UStaticMeshComponent* Item=Held.FindChecked(MovingProp);
    PropAge+=Dt;
    const bool Jar=MovingProp==TEXT("Jar"),Chest=MovingProp==TEXT("RecordChest");
    const bool Bundle=MovingProp==TEXT("Blades"),Paper=MovingProp==TEXT("RecordRolled");
    const FTransform Body=LakeStoryMotion::Frame(*Me);
    // The handles sit to either side of the jar's belly. The blade
    // bundle runs along mesh X, the archive chest along mesh Y.
    const float Span=Jar?12.f:Chest?24.f:Bundle?22.f:Paper?10.f:9.f;
    const float Scale=Jar?.62f:Chest?.8f:MovingProp==TEXT("Purse")?1.9f:1.f;
    const float Height=Jar?-11.f:Chest?-7.f:Paper?23.f:7.f;
    const FTransform Carry=FTransform(FRotator(0,Bundle||Paper?90:0,0),
        FVector(Chest||Bundle?46:40,0,Height),FVector(Scale))*Body;
    const float T=FMath::Clamp(PropAge/(bLoweringProp?.54f:.66f),0.f,1.f);
    const FTransform Destination=bLoweringProp?(PropMatch.IsValid()?PropMatch->GetComponentTransform():PropEnd):Carry;
    const FTransform Pose=LakeStoryMotion::Transfer(PropStart,Destination,T,bLoweringProp?8.f:11.f);
    Item->SetWorldTransform(Pose);
    const float Weight=bLoweringProp?1.f-FMath::SmoothStep(.45f,1.f,T):FMath::SmoothStep(0.f,.74f,T);
    LakeStoryMotion::Support(*Me,Pose.GetLocation()+FVector(0,0,Jar?19:Chest?4:0),Span,Weight);
    if(bLoweringProp&&T>=1.f)
    {
        Item->SetVisibility(false,true);if(PropMatch.IsValid())PropMatch->SetVisibility(true);
        LakeHear(this,TEXT("Take"),Pose.GetLocation(),.55f);
        MovingProp.Reset();PropMatch.Reset();bLoweringProp=false;
    }
}
void ALakeScene::Burning(TArray<FVector>& Out) const {for(const auto& F:Flames)if(F&&F->IsVisible())Out.Add(F->GetComponentLocation());}
void ALakeScene::Glow(const FVector& At,float Candelas,float Size,bool bShadow)
{
    UPointLightComponent* L=NewObject<UPointLightComponent>(this);L->SetMobility(EComponentMobility::Movable);L->SetupAttachment(RootComponent);L->SetWorldLocation(At+FVector(0,0,Size));L->SetCastShadows(bShadow);
    L->SetIntensityUnits(ELightUnits::Candelas);L->SetIntensity(Candelas);L->SetAttenuationRadius(1400);L->SetSourceRadius(4);L->SetLightColor(FColor(255,146,70));L->RegisterComponent();
    Lamps.Add(L);Burn.Add(Candelas);Flames.Add(Card3(TEXT("M_Glow"),Size,RootComponent,At+FVector(0,0,Size*.5f)));
}
void ALakeScene::Brand(const TCHAR* Name,float Candelas,bool bShadow){if(const FLakePerson* P=Who(Name)){Glow(P->Tip(),Candelas,62,bShadow);Flames.Last()->SetRelativeScale3D(FVector(1,1,1.7f));Brands.Add(Name,Lamps.Num()-1);}}
void ALakeScene::Lamp(FVector2D At,FVector2D Faces,float Candelas,bool bShadow){Set(TEXT("Stool"),At,Faces);Set(TEXT("Lamp"),At,Faces,38);Glow(Spot(At)+FVector(0,0,45),Candelas,13,bShadow);}
void ALakeScene::Street(std::initializer_list<FVector2D> Places)
{
    if(!Folk||!Folk->Lamps.Num())return;
    TSet<int32> Lit;
    for(const FVector2D& Q:Places)
    {
        int32 Best=0;for(int32 I=1;I<Folk->Lamps.Num();++I)if(FVector2D::Distance(Metres(Folk->Lamps[I]),Q)<FVector2D::Distance(Metres(Folk->Lamps[Best]),Q))Best=I;
        if(!Lit.Contains(Best)){Lit.Add(Best);Glow(Folk->Lamps[Best]-FVector(0,0,8),7,16,false);}
    }
}
UDynamicMeshComponent* ALakeScene::Plume(const TCHAR* Material,float Wide,float High,const FVector& Foot,float Amount)
{
    const float A=-Wide*(FCString::Strcmp(Material,TEXT("M_Smoke"))==0?.26f:.5f);FLakeSheet S;S.Quad(S.Add({0,A,0},0,1),S.Add({0,A,High},0,0),S.Add({0,A+Wide,High},1,0),S.Add({0,A+Wide,0},1,1));
    UDynamicMeshComponent* C=Sheet(S,Material,RootComponent);C->SetWorldLocation(Foot);Plumes.Add(C);if(UMaterialInstanceDynamic* M=Cast<UMaterialInstanceDynamic>(C->GetMaterial(0)))M->SetScalarParameterValue(TEXT("Amount"),Amount);
    return C;
}
void ALakeScene::Lights()
{
    const FVector From=Me->GetEye()->GetComponentLocation();const auto Dance=[this](int32 I){return 1+.09f*FMath::Sin(Clock*(11.3f+I))+.06f*FMath::Sin(Clock*23.1f+I*2);};
    for(auto& P:People)if(P.Value.Torch.IsValid())
    {
        const int32* I=Brands.Find(P.Key);const bool bLit=I&&P.Value.Shown();P.Value.Torch->SetVisibility(bLit);if(!I||!Lamps.IsValidIndex(*I))continue;
        Lamps[*I]->SetVisibility(bLit);Flames[*I]->SetVisibility(bLit);if(!bLit)continue;
        const FVector Tip=P.Value.Tip();Lamps[*I]->SetWorldLocation(Tip+FRotator(0,P.Value.Yaw(),0).RotateVector(FVector(22,16,30)));Flames[*I]->SetWorldLocation(Tip+FVector(0,0,9));
    }
    for(int32 I=0;I<Lamps.Num();++I){Lamps[I]->SetIntensity(Burn[I]*Dance(I+7));Flames[I]->SetWorldRotation((From-Flames[I]->GetComponentLocation()).Rotation());}
    for(UDynamicMeshComponent* P:Plumes)P->SetWorldRotation(FRotator(0,(From-P->GetComponentLocation()).Rotation().Yaw,0));
}
void ALakeScene::MakeBeast(FLakeBeast& B,const TCHAR* Load)
{
    if(B.Horse.Root.IsValid())return;
    LakeSteed(B.Horse,this,true);if(Load)B.Pack=Piece(Load,B.Horse.Root.Get(),FTransform::Identity);B.Rope=Piece(TEXT("TowLine"),RootComponent,FTransform::Identity);B.Rope->SetVisibility(false);Beasts.Add(&B);
}
void ALakeScene::SetBeast(FLakeBeast& B,FVector2D At,FVector2D Faces)
{
    B.Horse.Root->SetWorldLocationAndRotation(Spot(At),FRotator(0,YawTo(At,Faces),0));B.Horse.Root->SetVisibility(true,true);B.Rope->SetVisibility(false);B.Trail.Reset();B.Horse.Pace=0;B.Shy=0;
}
void ALakeScene::Leads(FLakeBeast& B,const FLakePerson* By,float Dt,bool bMe)
{
    USceneComponent* R=B.Horse.Root.Get();if(!R||!R->IsVisible())return;
    FVector At=R->GetComponentLocation();float Yaw=R->GetComponentRotation().Yaw;
    if(By||bMe)
    {
        const FVector2D Man(By?By->Feet():Here);
        if(!B.Trail.Num()||FVector2D::Distance(B.Trail.Last(),Man)>25)B.Trail.Add(Man);
        while(B.Trail.Num()>1&&FVector2D::Distance(B.Trail[0],FVector2D(At))<40)B.Trail.RemoveAt(0);
        const float Far=FVector2D::Distance(FVector2D(At),Man),Speed=FMath::Clamp((Far-205)*2.4f,0.f,430.f);B.Horse.Pace=FMath::FInterpTo(B.Horse.Pace,B.Shy>0?0.f:Speed,Dt,4);
        if(Far>205&&B.Horse.Pace>3)
        {
            const FVector2D To=B.Trail[0]-FVector2D(At);const float Off=FMath::FindDeltaAngleDegrees(Yaw,float(FMath::RadiansToDegrees(FMath::Atan2(To.Y,To.X))));
            Yaw+=FMath::Clamp(Off*4,-170.f,170.f)*Dt;const FVector2D Move=To.GetSafeNormal()*FMath::Min(B.Horse.Pace*(FMath::Abs(Off)>80?.35f:1)*Dt,float(To.Size()));At.X+=Move.X;At.Y+=Move.Y;
        }
    }
    else B.Horse.Pace=FMath::FInterpTo(B.Horse.Pace,0,Dt,4);
    const auto Floor=[&](const FVector& P){FHitResult Hit;FCollisionQueryParams Skip;Skip.AddIgnoredActor(Me);return GetWorld()->LineTraceSingleByChannel(Hit,P+FVector(0,0,120),P-FVector(0,0,300),ECC_Pawn,Skip)&&!Hit.bStartPenetrating?float(Hit.ImpactPoint.Z):float(P.Z);};
    const FVector F=FRotator(0,Yaw,0).Vector();const float Fore=Floor(At+F*35),Hind=Floor(At-F*46);At.Z=FMath::FInterpTo(At.Z,(Fore+Hind)/2,Dt,9);
    B.Shy=FMath::Max(0.f,B.Shy-Dt);const float Up=FMath::Sin(PI*FMath::Clamp(B.Shy/1.5f,0.f,1.f));
    R->SetWorldLocationAndRotation(At+FVector(0,0,9*Up),FRotator(FMath::Clamp(FMath::RadiansToDegrees(FMath::Atan2(Fore-Hind,81.f)),-20.f,20.f)+16*Up,Yaw+22*Up*Dt,0));
    B.Horse.Gait(Dt,Clock,Ass);if(B.Pack.IsValid())B.Pack->SetRelativeLocation(FVector(0,0,1.2f*FMath::Sin(B.Horse.Stride*2)*FMath::Clamp(B.Horse.Pace/120,0.f,1.f)));
    B.Rope->SetVisibility(By||bMe);if(!bMe&&(!By||!By->Body.IsValid()))return;
    const FVector A=B.Horse.Neck->GetComponentTransform().TransformPosition(FVector(56,0,16)),Run=(By?By->Body->GetSocketLocation(TEXT("hand_l")):Here+FVector(0,0,95)+Me->GetActorRightVector()*24)-A;
    B.Rope->SetWorldLocationAndRotation(A,Run.Rotation());B.Rope->SetWorldScale3D(FVector(Run.Size()/100,.42f,.42f));
}
