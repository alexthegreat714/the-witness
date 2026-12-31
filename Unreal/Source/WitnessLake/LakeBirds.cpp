#include "LakeBirds.h"
#include "LakeRegion.h"
#include "MarketMorning.h"
#include "LakeMission.h"
#include "LakeSound.h"
#include "Townsfolk.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Dom/JsonObject.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

namespace
{
    // Where the wing is set on, how long it is to the wrist, how many can be in the air at once, and how far off they are still drawn. Tools/bird_kit.py has the same shapes.
    struct FKind{const TCHAR* Name;FVector Shoulder;float Long;int32 Many;float Far;bool bShade,bStands;};
    const FKind Of[]={{TEXT("Gull"),{4.5f,4,2.5f},21,14,60000,false,false},{TEXT("Stork"),{8,7,5},44,22,0,false,false},{TEXT("Egret"),{4,4,3},23,4,26000,true,true},{TEXT("Dove"),{3,3.8f,2.5f},13,27,11000,true,true},{TEXT("Swallow"),{1.8f,1.4f,.8f},5.5f,12,11000,false,false}};
    const TCHAR* const Parts[]={TEXT("Body"),TEXT("ArmR"),TEXT("HandR"),TEXT("ArmL"),TEXT("HandL")};
    constexpr int32 InFlock=9;
    FVector Bend(const FVector* P,float U){const float V=1-U;return P[0]*(V*V*V)+P[1]*(3*V*V*U)+P[2]*(3*V*U*U)+P[3]*(U*U*U);}
    /** The way it faces, and how it leans into the turn, from where it was a moment ago and will be a moment on. */
    FRotator Leans(const FVector& Before,const FVector& Now,const FVector& After,float Step)
    {
        const FVector V=(After-Before)/(2*Step),A=(After-2*Now+Before)/(Step*Step);FRotator T=V.Rotation();const FVector Side(-FMath::Sin(FMath::DegreesToRadians(T.Yaw)),FMath::Cos(FMath::DegreesToRadians(T.Yaw)),0);
        T.Pitch=FMath::Clamp(T.Pitch,-50.,45.);T.Roll=FMath::Clamp(FMath::RadiansToDegrees(FMath::Atan2(FVector::DotProduct(A,Side),981.)),-58.,58.);return T;
    }
}
void FLakeBirds::Open(UWorld& World)
{
    FString Text;TSharedPtr<FJsonObject> All;bOpen=true;
    if(!LakeKit(TEXT("GullBody"))||!FFileHelper::LoadFileToString(Text,*(FPaths::ProjectContentDir()/TEXT("Town/birds.json")))||!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text),All)||!All)return;
    const auto Spot=[](const TSharedPtr<FJsonValue>& V,int32 From=0){const auto& A=V->AsArray();return FVector(A[From]->AsNumber(),A[From+1]->AsNumber(),A[From+2]->AsNumber());};
    const TPair<EKind,const TCHAR*> Sky[]={{Gull,TEXT("gulls")},{Stork,TEXT("storks")},{Swallow,TEXT("swallows")}};
    for(const auto& S:Sky)for(const auto& V:All->GetArrayField(S.Value))Haunts[S.Key].Places.Add(Spot(V));
    AActor* On=World.SpawnActor<AActor>();USceneComponent* Root=NewObject<USceneComponent>(On);Root->SetMobility(EComponentMobility::Movable);On->SetRootComponent(Root);Root->RegisterComponent();
    const auto Make=[&](const FString& Name,const FKind& K,float Far)
    {
        UInstancedStaticMeshComponent* C=NewObject<UInstancedStaticMeshComponent>(On);C->SetMobility(EComponentMobility::Movable);C->SetStaticMesh(LakeKit(*Name));C->SetCollisionEnabled(ECollisionEnabled::NoCollision);C->SetCastShadow(K.bShade);
        C->bAffectDistanceFieldLighting=false;C->bAffectDynamicIndirectLighting=false;C->SetCanEverAffectNavigation(false);C->SetCullDistances(Far*.9f,Far);C->SetupAttachment(Root);C->RegisterComponent();On->AddInstanceComponent(C);return C;
    };
    TArray<FTransform> None;
    for(int32 K=0;K<Kinds;++K)
    {
        Air[K].SetNum(Of[K].Many);None.Init(FTransform(FQuat::Identity,FVector::ZeroVector,FVector::ZeroVector),Of[K].Many);
        for(const TCHAR* Part:Parts){Wings[K].Add(Make(FString(Of[K].Name)+Part,Of[K],Of[K].Far));Wings[K].Last()->AddInstances(None,false,true);Wings[K].Last()->SetVisibility(false);}
        if(Of[K].bStands)Stands[K]=Make(FString(Of[K].Name)+TEXT("Stand"),Of[K],K==Dove?7500:Of[K].Far);
    }
    TArray<FTransform> Is;
    for(const auto& V:All->GetArrayField(TEXT("stands"))){FWader& W=Egrets.AddDefaulted_GetRef();W.At=Spot(V);W.Yaw=R.FRandRange(0,360);Is.Add(FTransform(FRotator(0,W.Yaw,0),W.At,FVector(R.FRandRange(.92f,1.1f))));}
    Stands[Egret]->AddInstances(Is,false,true);Is.Reset();
    for(const auto& V:All->GetArrayField(TEXT("doves")))
    {
        FFlock& F=Flocks.AddDefaulted_GetRef();F.First=Is.Num();
        for(const auto& B:V->AsArray()){if(F.Down.Num()==InFlock)break;F.Down.Add(Spot(B));F.Roof.Add(Spot(B,3));F.Yaws.Add(R.FRandRange(0,360));F.Mid+=F.Down.Last();Is.Add(FTransform(FRotator(0,F.Yaws.Last(),0),F.Down.Last()));}
        F.Mid/=F.Down.Num();F.Trips.SetNum(F.Down.Num());
    }
    Stands[Dove]->AddInstances(Is,false,true);
    DoveSlots.Init(-1,Of[Dove].Many/InFlock);EgretSlots.Init(-1,Of[Egret].Many);FParse::Value(FCommandLine::Get(),TEXT("LakeFlush="),Flush);
    UE_LOG(LogTemp,Display,TEXT("TOWN %d doves in %d flocks, %d egrets"),Is.Num(),Flocks.Num(),Egrets.Num());
}
void FLakeBirds::Show(EKind K)
{
    // Keep the five scene proxies alive while a flock is in flight. Only
    // transforms change. A hidden flock contributes no transforms or draws.
    const bool bAny=Out>0&&Air[K].ContainsByPredicate([](const FFlier& F){return F.Size>0;});
    if(!bAny)
    {
        for(auto* C:Wings[K])if(C->IsVisible())C->SetVisibility(false);
        return;
    }
    TArray<FTransform,TInlineAllocator<3*InFlock>> Is[UE_ARRAY_COUNT(Parts)];
    const FVector Rest=Air[K][0].At;
    for(const FFlier& F:Air[K])
    {
        if(F.Size<=0){for(auto& P:Is)P.Add(FTransform(FQuat::Identity,Rest,FVector::ZeroVector));continue;}
        const FTransform Body(F.Turn,F.At,FVector(F.Size));Is[0].Add(Body);
        for(const int32 S:{1,-1})
        {
            const FTransform Arm=FTransform(FQuat(FVector::XAxisVector,S*F.Arm),Of[K].Shoulder*FVector(1,S,1))*Body;Is[S>0?1:3].Add(Arm);
            Is[S>0?2:4].Add(FTransform(FQuat(FVector::XAxisVector,S*F.Hand),FVector(0,S*Of[K].Long,0))*Arm);
        }
    }
    for(int32 I=0;I<Wings[K].Num();++I)
    {
        auto* C=Wings[K][I];
        const TArrayView<const FTransform> Poses(Is[I].GetData(),Is[I].Num());
        if(!C->BatchUpdateInstancesTransforms(0,Poses,true,false,false))continue;
        if(!C->IsVisible())C->SetVisibility(true);
        else C->MarkRenderInstancesDirty();
    }
}
void FLakeBirds::Wheel(EKind K,float Dt)
{
    FHaunt& H=Haunts[K];constexpr float Step=.12f;
    for(int32 I=0;I<Air[K].Num();++I)
    {
        FFlier& F=Air[K][I];const float A=I*2.399f,B=FMath::Frac(I*.618f);if(!H.bOut||Out<=0){F.Size=0;continue;}
        const auto At=[&](float T)
        {
            FVector P=H.At+H.Drift*(T-Clock);
            if(K==Gull){const float W=(1300+2200*B),S=I%3==0?-1:1;P+=FVector(W*FMath::Cos(S*T*820/W+A)+420*FMath::Sin(T*.23f+A),.75f*W*FMath::Sin(S*T*820/W+A)+420*FMath::Cos(T*.19f+2*A),560+1050*B+190*FMath::Sin(T*.31f+3*A));}
            else if(K==Stork){const float W=2200+3600*B;P+=FVector(W*FMath::Cos(T*900/W+A)+600*FMath::Sin(T*.05f+A),W*FMath::Sin(T*900/W+A)+600*FMath::Cos(T*.043f+A),5200+6800*FMath::Frac(I*.367f)+500*FMath::Sin(T*.07f+A));}
            else P+=FVector(1500*FMath::Sin(T*.53f+A)+700*FMath::Sin(T*1.13f+2.1f*A),1500*FMath::Sin(T*.47f+1.7f*A)+700*FMath::Cos(T*1.27f+A),860+240*FMath::Sin(T*.61f+A)+120*FMath::Sin(T*1.7f+B*9));
            return P;
        };
        const FVector Now=At(Clock);F.At=Now;F.Turn=Leans(At(Clock-Step),Now,At(Clock+Step),Step);F.Size=(.92f+.16f*B)*Out;
        // They beat for a while and then glide
        const float Beats=K==Gull?FMath::SmoothStep(-.15f,.45f,FMath::Sin(Clock*.55f+A)+.5f*FMath::Sin(Clock*.21f+B*9)):K==Stork?FMath::SmoothStep(.90f,.98f,FMath::Sin(Clock*.11f+A)):FMath::SmoothStep(-.1f,.3f,FMath::Sin(Clock*1.9f+A));
        const float W=Clock*2*PI*(K==Gull?2.9f:K==Stork?1.9f:7.5f)+A,Wide=K==Gull?.55f:K==Stork?.38f:.75f;
        F.Arm=(K==Gull?.20f:K==Stork?.04f:.06f)+Beats*Wide*FMath::Sin(W);F.Hand=(K==Gull?-.26f:K==Stork?.03f:-.05f)+Beats*Wide*.7f*FMath::Sin(W-1.1f);
    }
    Show(K);
}
FLakeBirds::FTrip FLakeBirds::Way(const FVector& From,const FVector& To,const FVector& Off,float Rise,float Pace)
{
    FTrip T;const FVector Side=FVector(-Off.Y,Off.X,0)*R.FRandRange(-.5f,.5f);const float Far=FVector::Dist(From,To);
    T.P[0]=From;T.P[3]=To;T.P[1]=From+(Off+Side)*Rise*1.4f+FVector(0,0,Rise*R.FRandRange(.85f,1.15f));T.P[2]=To+(Off-Side)*Rise*.9f+FVector(0,0,Rise*R.FRandRange(.55f,.8f));
    T.Long=(Far+Rise*1.6f)/Pace*R.FRandRange(.94f,1.08f);T.Beat=R.FRandRange(0,2*PI);return T;
}
bool FLakeBirds::Fly(const FTrip& T,float At,EKind K,FFlier& Is) const
{
    const float U=(At-T.Late)/T.Long;if(U>=1)return false;
    const auto Where=[&](float V){V=FMath::Clamp(V,0.f,1.f);return Bend(T.P,1-FMath::Pow(1-V,1.45f));};
    const float C=FMath::Clamp(U,.025f,.97f),Step=.02f;Is.At=Where(FMath::Max(U,0.f));Is.Turn=Leans(Where(C-Step),Where(C),Where(C+Step),Step*T.Long);Is.Size=1;
    const float Lands=FMath::SmoothStep(.80f,.97f,U);Is.Turn.Pitch=FMath::Lerp(Is.Turn.Pitch,34.,(double)Lands);Is.Turn.Roll*=1-Lands;
    const float W=(At-T.Late)*2*PI*(K==Dove?FMath::Lerp(8.5f,6.2f,FMath::Min(1.f,U*2)):2.7f)+T.Beat,Wide=(K==Dove?.95f:.62f)*(1-.30f*FMath::SmoothStep(.15f,.5f,U));
    const float Glide=K==Dove?FMath::SmoothStep(.45f,.6f,U)*(1-FMath::SmoothStep(.78f,.86f,U)):0;
    Is.Arm=.16f+.35f*Glide+(1-Glide)*Wide*FMath::Sin(W);Is.Hand=-.10f-.1f*Glide+(1-Glide)*Wide*.75f*FMath::Sin(W-1.05f);return true;
}
void FLakeBirds::Doves(UWorld& World,const FVector& Eye,const FVector& Me,float Speed,float Dt)
{
    const auto* Walker=Cast<ALakeWalker>(World.GetFirstPlayerController()?World.GetFirstPlayerController()->GetPawn():nullptr);
    FVector Spill=FVector::ZeroVector;
    for(TActorIterator<ATownDay> Day(&World);Day;++Day)
        if(World.GetTimeSeconds()-Day->ShowerSplashAt<.65){Spill=Day->ShowerSound;break;}
    for(FFlier& F:Air[Dove])F.Size=0;
    bool bMoved=false;const FQuat Flat=FQuat::Identity;
    for(int32 N=0;N<Flocks.Num();++N)
    {
        FFlock& F=Flocks[N];const float Far=FVector::DistSquared(F.Mid,Eye);if(Far>FMath::Square(9000.f)&&F.Slot<0)continue;
        const auto Put=[&](int32 I,const FTransform& T){Stands[Dove]->UpdateInstanceTransform(F.First+I,T,true,false,true);bMoved=true;};
        if(!F.bFound)
        {
            F.bFound=true;const auto Settle=[&](FVector& P,float Over,float Under){FHitResult Hit;if(World.LineTraceSingleByChannel(Hit,P+FVector(0,0,Over),P-FVector(0,0,Under),ECC_Visibility)&&!Hit.bStartPenetrating)P.Z=Hit.ImpactPoint.Z;};
            for(int32 I=0;I<F.Down.Num();++I){Settle(F.Down[I],90,90);Settle(F.Roof[I],160,160);}
        }
        if(F.Slot<0)
        {
            const float Gone=FVector::Dist2D(Me,F.Mid);const bool bLevel=FMath::Abs(Me.Z-F.Mid.Z)<400;bool bGo=false;FVector From=Me;
            if(!F.Up)
            {
                bGo=bLevel&&Gone<330+FMath::Min(Speed,600.f)*.55f||Flush>0&&Clock>Flush;
                if(!bGo&&!Spill.IsZero()&&FVector::DistSquared(F.Mid,Spill)<1100.*1100.)
                {bGo=true;From=Spill;}
                if(!bGo&&Walker&&bLevel)
                {
                    const float Range=FVector::Dist2D(Walker->CallOrigin,F.Mid);
                    const double Age=World.GetTimeSeconds()-Walker->LastCall-Range/34300.;
                    if(Range<1540&&Age>.09&&Age<.55&&
                        !World.LineTraceTestByChannel(Walker->CallOrigin+FVector(0,0,52),F.Mid+FVector(0,0,23),
                        ECC_Visibility,FCollisionQueryParams(SCENE_QUERY_STAT(LakeFlock),false,Walker)))
                    {
                        bGo=true;
                        From=Walker->CallOrigin;
                        UE_LOG(LogTemp,Display,TEXT("LAKE call doves=%d range=%.1f delay=%.2f"),F.Down.Num(),Range,Age);
                    }
                    if(!bGo&&Walker->Calling()&&Walker->Mount&&Walker->Mount->Root.IsValid())
                    {
                        From=Walker->Mount->Root->GetComponentLocation();
                        bGo=FVector::DistSquared2D(From,F.Mid)<FMath::Square(380.);
                    }
                }
                if(!bGo)for(const FVector& P:Near)if(FVector::DistSquared2D(P,F.Mid)<FMath::Square(150.f)&&FMath::Abs(P.Z-F.Mid.Z)<250){bGo=true;From=P;break;}
            }
            else{F.Alone=Gone>1300||!bLevel?F.Alone+Dt:0;bGo=F.Alone>16||Flush>0;if(bGo)for(const FVector& P:Near)if(FVector::DistSquared2D(P,F.Mid)<FMath::Square(400.f)){bGo=false;F.Alone=10;break;}}
            const int32 Slot=bGo?DoveSlots.Find(-1):-1;
            if(Slot>=0)
            {
                DoveSlots[Slot]=N;F.Slot=Slot;F.Clock=F.Alone=0;const FVector Off=(F.Mid-From).GetSafeNormal2D(1,FVector(1,0,0));
                for(int32 I=0;I<F.Trips.Num();++I){F.Trips[I]=F.Up?Way(F.Roof[I],F.Down[I],(F.Mid-F.Roof[I]).GetSafeNormal2D()*.6f,260,620):Way(F.Down[I],F.Roof[I],Off,430,820);F.Trips[I].Late=R.FRandRange(0,F.Up?1.3f:.42f);}
                if(!F.Up)LakeHear(&World,TEXT("Wings"),F.Mid+FVector(0,0,120),.315f);
            }
        }
        if(F.Slot>=0)
        {
            F.Clock+=Dt;bool bAll=true;const TArray<FVector>& To=F.Up?F.Down:F.Roof;const TArray<FVector>& From=F.Up?F.Roof:F.Down;
            for(int32 I=0;I<F.Trips.Num();++I)
            {
                const FTrip& T=F.Trips[I];FFlier& Is=Air[Dove][F.Slot*InFlock+I];
                if(F.Clock<T.Late){bAll=false;Put(I,FTransform(FRotator(0,F.Yaws[I],0),From[I]));continue;}
                if(Fly(T,F.Clock,Dove,Is)){bAll=false;Put(I,FTransform(Flat,From[I],FVector::ZeroVector));F.Yaws[I]=Is.Turn.Yaw;}
                else{Is.Size=0;Put(I,FTransform(FRotator(0,F.Yaws[I],0),To[I]));}
            }
            if(bAll){DoveSlots[F.Slot]=-1;F.Slot=-1;F.Up=!F.Up;}
            continue;
        }
        if(Far>FMath::Square(4500.f))continue;
        for(int32 I=0;I<F.Down.Num();++I)
        {
            // On the ground they go to and fro and peck, and on the roof they only shift and look about
            const float A=F.First*1.3f+I*2.1f,T=Clock;
            if(F.Up){Put(I,FTransform(FRotator(3*FMath::Sin(T*.9f+A),F.Yaws[I]+14*FMath::Sin(T*.31f+A)+6*FMath::Sin(T*1.3f+2*A),0),F.Roof[I]));continue;}
            const FVector2D Go(26*FMath::Sin(T*.17f+A),26*FMath::Cos(T*.13f+2*A)),V(4.42f*FMath::Cos(T*.17f+A),-3.38f*FMath::Sin(T*.13f+2*A));
            const float Pecks=FMath::SmoothStep(-.3f,.3f,FMath::Sin(T*.43f+3*A)),Dip=FMath::Pow(FMath::Max(0.f,FMath::Sin(T*4.3f+A)),2.f)*Pecks;
            Put(I,FTransform(FRotator(-38*Dip+2*FMath::Sin(T*7+A)*(1-Pecks),FMath::RadiansToDegrees(FMath::Atan2(V.Y,V.X)),0),F.Down[I]+FVector(Go,0)));
        }
    }
    if(bMoved)Stands[Dove]->MarkRenderInstancesDirty();
    Show(Dove);
}
void FLakeBirds::Waders(UWorld& World,const FVector& Eye,const FVector& Me,float Dt)
{
    bool bMoved=false;for(FFlier& F:Air[Egret])F.Size=0;
    for(int32 N=0;N<Egrets.Num();++N)
    {
        FWader& W=Egrets[N];const auto Put=[&](float Size){Stands[Egret]->UpdateInstanceTransform(N,FTransform(FRotator(0,W.Yaw,0),W.At,FVector(Size)),true,false,true);bMoved=true;};
        if(W.Slot<0)
        {
            const float Far=FVector::DistSquared(W.At,Me);if(!(Far<FMath::Square(1150.f)||Flush>0&&Clock>Flush&&FVector::DistSquared(W.At,Eye)<FMath::Square(4000.f)))continue;
            const int32 Slot=EgretSlots.Find(-1);if(Slot<0)continue;
            int32 To=-1;float Best=1e9f;for(int32 I=0;I<Egrets.Num();++I){const float D=FVector::Dist(Egrets[I].At,W.At),Off=FVector::Dist(Egrets[I].At,Me);if(I!=N&&D>5000&&Off>5000&&D<30000){const float Like=D*R.FRandRange(.6f,1.6f);if(Like<Best){Best=Like;To=I;}}}
            if(To<0)continue;
            EgretSlots[Slot]=N;W.Slot=Slot;W.Clock=0;const FVector End=Egrets[To].At+FVector(R.FRandRange(-190,190),R.FRandRange(-190,190),0);W.Trip=Way(W.At,End,((W.At-Me).GetSafeNormal2D()+(End-W.At).GetSafeNormal2D()*1.6f).GetSafeNormal2D()*.9f,760,880);
            W.Trip.P[2]=End+(W.At-End).GetSafeNormal2D()*1100+FVector(0,0,520);Put(0);
        }
        W.Clock+=Dt;FFlier& Is=Air[Egret][W.Slot];
        if(Fly(W.Trip,W.Clock,Egret,Is)){W.Yaw=Is.Turn.Yaw;continue;}
        Is.Size=0;W.At=W.Trip.P[3];EgretSlots[W.Slot]=-1;W.Slot=-1;Put(1);
    }
    if(bMoved)Stands[Egret]->MarkRenderInstancesDirty();
    Show(Egret);
}
void FLakeBirds::Tick(UWorld& World,const FVector& Eye,float Dt)
{
    if(!bOpen){Look+=Dt;if(Look<2)return;Look=0;if(TActorIterator<ALakeMission>(&World))Open(World);return;}
    if(!Stands[Dove])return;
    Clock+=Dt;Look-=Dt;const APlayerController* PC=World.GetFirstPlayerController();const APawn* Pawn=PC?PC->GetPawn():nullptr;const FVector Me=Pawn?Pawn->GetActorLocation()-FVector(0,0,90):Eye;const float Speed=Pawn?Pawn->GetVelocity().Size2D():0;
    if(Look<=0)
    {
        Look=.25f;Near.Reset();for(TActorIterator<ALakeMission> It(&World);It;++It){bDay=It->Mood().SunPitch<-1;break;}
        for(TActorIterator<ATownsfolk> It(&World);It;++It)for(const FDweller& D:It->People)if(D.Track>=0&&FVector::DistSquared(D.Now.GetLocation(),Eye)<FMath::Square(5000.f))Near.Add(D.Now.GetLocation());
        const float Reach[]={60000,150000,0,0,16000};
        for(const EKind K:{Gull,Stork,Swallow})
        {
            FHaunt& H=Haunts[K];const FVector* Best=nullptr;float Far=FMath::Square(Reach[K]);for(const FVector& P:H.Places)if(const float D=FVector::DistSquared2D(P,Eye);D<Far){Far=D;Best=&P;}
            if(!Best){if(FVector::DistSquared2D(H.At,Eye)>FMath::Square(Reach[K]*1.2f))H.bOut=false;H.Drift=FVector::ZeroVector;continue;}
            if(!H.bOut||FVector::Dist(H.At,*Best)>90000){H.At=*Best;H.bOut=true;}
            H.Drift=(*Best-H.At).GetClampedToMaxSize(K==Swallow?300:650);
        }
    }
    for(FHaunt& H:Haunts)H.At+=H.Drift*Dt;
    if(Out>=1&&Haunts[Gull].bOut&&(Cry-=Dt)<0){Cry=R.FRandRange(5,17);const FFlier& F=Air[Gull][R.RandHelper(Air[Gull].Num())];if(F.Size>0&&FVector::DistSquared(F.At,Me)<FMath::Square(6000.f))LakeHear(&World,TEXT("Gull"),F.At,1);}
    const bool bWere=Out>0;Out=FMath::FInterpConstantTo(Out,bDay?1.f:0.f,Dt,.25f);if(Out<=0&&!bWere)return;
    for(UInstancedStaticMeshComponent* C:Stands)if(C&&C->IsVisible()!=(Out>0))C->SetVisibility(Out>0);
    for(const EKind K:{Gull,Stork,Swallow})Wheel(K,Dt);
    if(Out>0){Doves(World,Eye,Me,Speed,Dt);Waders(World,Eye,Me,Dt);}
    else{Show(Dove);Show(Egret);} // Clear flights suspended across nightfall.
}
