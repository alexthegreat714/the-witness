#include "DeathAndTaxes.h"
#include "Townsfolk.h"
#include "LakeRegion.h"
#include "LakeStory.h"
#include "Camera/CameraComponent.h"
#include "Components/DynamicMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"

namespace
{
    // Town metres. The road under the ridge is in metres on the lake map.
    const FVector2D Bed(-17.4,10.6),InGate(-21.4,12.3),OutGate(-21.4,18.6),Yard(-18.4,4.6),GateAt(-58.3,75.2),Court(-58.3,83.4),Shutter(-92.1,70.4),YairAt(-92.1,67.3),Sill(-92.12,68.27);
    const FVector2D JettyEnd(-84.2,5.5),JettyRoot(-84.2,18),Stall(-88.4,31.2),Booth(-166.9,58.8);
    const FVector2D Rock(710.4,706.6),WhiteStone(721.7,727.4),Mound(712,748);
    const TCHAR* StageName[]={TEXT("Shore"),TEXT("Night"),TEXT("Gate"),TEXT("Window"),TEXT("Morning"),TEXT("Ridge"),TEXT("Ambush"),TEXT("Ledger"),TEXT("Rider"),TEXT("Empty"),TEXT("Harbor"),TEXT("Warned"),TEXT("Evening"),TEXT("Home"),TEXT("Booth"),TEXT("Done")};
    constexpr float Stool=43;                                   // how far a man comes down to sit
    constexpr float Apart0=8.5f;                                // from one cart to the next, in metres
    constexpr float Tall=1.1f;                                  // a mule beside a horse
    constexpr float Hub=56;                                     // a cart wheel's radius
    const TCHAR* BoothLine=TEXT("The fisherman's elder son");const TCHAR* RunLine=TEXT("Dositheos has your name");
    // Where each guard walks: metres ahead of the first cart, and to the right of the road.
    const FVector2D Posts[]={{5.2,-.9},{6.0,.9},{-1.2,-1.9},{-8.0,1.9},{-10.2,-1.9},{-16.6,1.9},{-29.4,-.8},{-30.4,.9}};
    // Where Menahem and his men lie, and which way they look, on the lake map.
    const FVector2D Lairs[][2]={{{717.4,715.8},{.66,.74}},{{722.3,709.6},{.88,.48}},{{725.0,704.6},{.84,.54}}};
    bool Given(const TCHAR* Name){return FParse::Param(FCommandLine::Get(),Name);}
    FString Plan(const TCHAR* Name,const TCHAR* Usual){FString V=Usual;FParse::Value(FCommandLine::Get(),Name,V);return V;}
}

// ---- setting the scenes ----
FVector2D ADeathAndTaxes::Stands() const {return Metres(Me->GetActorLocation());}
void ADeathAndTaxes::Bring(const TCHAR* Name,const TCHAR* Body,const TCHAR* Dress,FVector2D At,FVector2D Faces,TArray<const TCHAR*> More,bool bSoldier)
{
    FLakePerson& P=People.FindOrAdd(Name);if(!P.Actor.IsValid())P.Make(GetWorld(),Body,Dress,bSoldier,MoveTemp(More));Stands(P,At,Faces);
}
void ADeathAndTaxes::Stands(FLakePerson& P,FVector2D At,FVector2D Faces)
{
    P.Hide(false);P.Doing=NAME_None;P.Act(TEXT("Idle"));P.Stand(Spot(At),YawTo(At,Faces));P.Bound=FVector2D(1e9,1e9);
}
void ADeathAndTaxes::Sits(FLakePerson& P,FVector2D At,FVector2D Faces)
{
    P.Hide(false);P.Doing=NAME_None;P.Act(TEXT("Sit"));P.Stand(Spot(At)-FVector(0,0,Stool),YawTo(At,Faces));
}
UStaticMeshComponent* ADeathAndTaxes::Set(const TCHAR* Name,FVector2D At,FVector2D Faces,float Up,bool bSolid)
{
    UStaticMeshComponent* C=Piece(Name,RootComponent,FTransform(FRotator(0,YawTo(At,Faces),0),Spot(At)+FVector(0,0,Up)));if(bSolid)C->SetCollisionProfileName(TEXT("BlockAll"));Props.Add(C);return C;
}
void ADeathAndTaxes::Glow(const FVector& At,float Candelas,float Size,bool bShadow)
{
    UPointLightComponent* L=NewObject<UPointLightComponent>(this);L->SetMobility(EComponentMobility::Movable);L->SetupAttachment(RootComponent);L->SetWorldLocation(At+FVector(0,0,Size));L->SetCastShadows(bShadow);
    L->SetIntensityUnits(ELightUnits::Candelas);L->SetIntensity(Candelas);L->SetAttenuationRadius(1400);L->SetSourceRadius(4);L->SetLightColor(FColor(255,146,70));L->RegisterComponent();
    Lamps.Add(L);Burn.Add(Candelas);Flames.Add(Card3(TEXT("M_Glow"),Size,RootComponent,At+FVector(0,0,Size*.5f)));
}
void ADeathAndTaxes::Lamp(FVector2D At,FVector2D Faces,float Candelas,bool bShadow)
{
    Set(TEXT("Stool"),At,Faces);Set(TEXT("Lamp"),At,Faces,38);Glow(Spot(At)+FVector(0,0,45),Candelas,13,bShadow);
}
void ADeathAndTaxes::Street(std::initializer_list<FVector2D> Places)
{
    if(!Folk||!Folk->Lamps.Num())return;
    TSet<int32> Lit;
    for(const FVector2D& Q:Places)
    {
        int32 Best=0;for(int32 I=1;I<Folk->Lamps.Num();++I)if(FVector2D::Distance(Metres(Folk->Lamps[I]),Q)<FVector2D::Distance(Metres(Folk->Lamps[Best]),Q))Best=I;
        if(!Lit.Contains(Best)){Lit.Add(Best);Glow(Folk->Lamps[Best]-FVector(0,0,8),7,16,false);}
    }
}
void ADeathAndTaxes::Put(FVector2D At,const FVector& LookAt)
{
    const FVector To=Spot(At)+FVector(0,0,95);Me->TeleportTo(To,FRotator::ZeroRotator,false,true);Me->GetCharacterMovement()->StopMovementImmediately();
    if(AController* C=Me->GetController())C->SetControlRotation((LookAt-To-FVector(0,0,72)).Rotation());
}
void ADeathAndTaxes::Crowd(bool bOn,float Hour)
{
    if(!bOn){if(Folk){Folk->Destroy();Folk=nullptr;}return;}
    if(!Folk)
    {
        // Those who have a part in this are not also about their day.
        Folk=GetWorld()->SpawnActor<ATownsfolk>();
        for(const TCHAR* Name:{TEXT("S1 Tamar"),TEXT("S1 Hanan"),TEXT("S1 Eleazar"),TEXT("W1 Avtalion"),TEXT("W1 Yair"),TEXT("S3 Yoezer")})Folk->Gone.Add(Name);
        if(Story->Past.Contains(TEXT("By the Letter of the Law"))&&!Story->Is(TEXT("bb_witness_alive")))Folk->Gone.Add(TEXT("X2 Zakkai"));
        if(!Folk->Open(*this)){Folk->Destroy();Folk=nullptr;return;}
    }
    Folk->Jump(Hour);
}
UDynamicMeshComponent* ADeathAndTaxes::Plume(const TCHAR* Material,float Wide,float High,const FVector& Foot,float Amount)
{
    // Smoke starts a quarter of the way across its sheet, and leans over the rest.
    const float A=-Wide*(FCString::Strcmp(Material,TEXT("M_Smoke"))==0?.26f:.5f);FLakeSheet S;
    S.Quad(S.Add({0,A,0},0,1),S.Add({0,A,High},0,0),S.Add({0,A+Wide,High},1,0),S.Add({0,A+Wide,0},1,1));
    UDynamicMeshComponent* C=Sheet(S,Material,RootComponent);C->SetWorldLocation(Foot);Plumes.Add(C);
    if(UMaterialInstanceDynamic* M=Cast<UMaterialInstanceDynamic>(C->GetMaterial(0)))M->SetScalarParameterValue(TEXT("Amount"),Amount);
    return C;
}
void ADeathAndTaxes::Steed(FLakeHorse& H,bool bMule)
{
    USceneComponent* R=NewObject<USceneComponent>(this);R->SetMobility(EComponentMobility::Movable);R->SetupAttachment(RootComponent);R->RegisterComponent();H.Root=R;
    const auto Limb=[&](const TCHAR* Horse,const TCHAR* Donkey,USceneComponent* To,const FVector& At){return Piece(bMule?Donkey:Horse,To,FTransform(At));};
    Limb(TEXT("HorseBody"),TEXT("DonkeyBody"),R,FVector::ZeroVector);
    // A donkey's parts are cut to its own size already, and its joints are nearer together.
    const float K=bMule?.80f:1;H.Neck=Limb(TEXT("HorseNeck"),TEXT("DonkeyNeck"),R,FVector(52,0,118)*K);H.Tail=Limb(TEXT("HorseTail"),TEXT("DonkeyTail"),R,FVector(bMule?-79:-86,0,112)*K);
    for(int32 I=0;I<4;++I)
    {
        const bool bFront=I<2;const float S=I%2?1:-1;
        H.Upper[I]=Limb(bFront?TEXT("HorseArm"):TEXT("HorseThigh"),bFront?TEXT("DonkeyArm"):TEXT("DonkeyThigh"),R,(bFront?FVector(44,S*15,87):FVector(-58,S*15,98))*K);
        H.Lower[I]=Limb(bFront?TEXT("HorseShin"):TEXT("HorseHock"),bFront?TEXT("DonkeyShin"):TEXT("DonkeyHock"),H.Upper[I].Get(),(bFront?FVector(1.4,0,-42):FVector(-10.5,0,-45.5))*K);
    }
    if(bMule)R->SetRelativeScale3D(FVector(Tall/.80f));
}
void ADeathAndTaxes::BeginPlay()
{
    Super::BeginPlay();
    if(!SetUp()){Destroy();return;}
    MakeNight();
    if(bAuto)
    {
        // What he has done before, for the test.
        if(Plan(TEXT("LakeRoad="),TEXT("ride"))==TEXT("misdirect"))Story->Past.Add(TEXT("Between the Lines"));
        Story->Pace=bPictures?2.6f:9;
    }
    USceneComponent* Sight=Me->GetEye();
    Paddle=Piece(TEXT("Club"),Sight,FTransform(FRotator(62,-18,0),FVector(48,26,-34)));Basket=Piece(TEXT("BasketFish"),Sight,FTransform(FRotator(-6,15,0),FVector(52,0,-52)));Scrolls=Piece(TEXT("ScrollArmful"),Sight,FTransform(FRotator(6,0,0),FVector(47,0,-33)));
    for(UStaticMeshComponent* C:{Paddle.Get(),Basket.Get(),Scrolls.Get()}){C->SetVisibility(false,true);C->SetCastShadow(false);}
    Dark=1;Enter(EStage::Shore);
}

// ---- the road, and what comes along it ----
void ADeathAndTaxes::MakeRoad()
{
    if(Road.Num())return;
    TArray<FVector2D> Line;
    for(TActorIterator<ALakeRoad> It(GetWorld());It;++It)if(It->RoadName==TEXT("Shore road"))
    {
        int32 A=0,B=0;const FVector2D From(80160,68610),To(66260,79620);const TArray<FVector>& P=It->Points;
        for(int32 I=1;I<P.Num();++I){if(FVector2D::DistSquared(FVector2D(P[I]),From)<FVector2D::DistSquared(FVector2D(P[A]),From))A=I;if(FVector2D::DistSquared(FVector2D(P[I]),To)<FVector2D::DistSquared(FVector2D(P[B]),To))B=I;}
        for(int32 I=A;I!=B;I+=B>A?1:-1)Line.Add(FVector2D(P[I]));Line.Add(FVector2D(P[B]));
    }
    if(Line.Num()<3){UE_LOG(LogTemp,Error,TEXT("NIGHT no road under the ridge"));Line={{80160,68610},{75100,70150},{71880,72410},{66260,79620}};}
    // Round the corners off, then a point to every metre.
    for(int32 Go=0;Go<3;++Go)
    {
        TArray<FVector2D> Soft;Soft.Add(Line[0]);for(int32 I=0;I+1<Line.Num();++I){Soft.Add(FMath::Lerp(Line[I],Line[I+1],.25));Soft.Add(FMath::Lerp(Line[I],Line[I+1],.75));}Soft.Add(Line.Last());Line=MoveTemp(Soft);
    }
    float Over=0;
    for(int32 I=0;I+1<Line.Num();++I)
    {
        const float Far=FVector2D::Distance(Line[I],Line[I+1]);
        for(;Over<Far;Over+=100)Road.Add(Ground(FMath::Lerp(Line[I],Line[I+1],Over/Far)));
        Over-=Far;
    }
    // A wheel does not feel every stone.
    TArray<FVector> Even=Road;for(int32 I=1;I+1<Road.Num();++I)Even[I].Z=(Road[I-1].Z+2*Road[I].Z+Road[I+1].Z)/4;Road=MoveTemp(Even);
    Stone=Along(FVector(WhiteStone*100,0));
    UE_LOG(LogTemp,Display,TEXT("NIGHT the road is %d m, the white stone at %.0f m, %.1f m to the side"),Road.Num(),Stone,FVector::Dist2D(On(Stone),FVector(WhiteStone*100,0))/100);
}
FVector ADeathAndTaxes::On(float S) const
{
    const float At=FMath::Clamp(S,0.f,Road.Num()-1.01f);const int32 I=int32(At);return FMath::Lerp(Road[I],Road[I+1],At-I);
}
float ADeathAndTaxes::Along(const FVector& P) const
{
    int32 Best=0;for(int32 I=1;I<Road.Num();++I)if(FVector::DistSquared2D(Road[I],P)<FVector::DistSquared2D(Road[Best],P))Best=I;return Best;
}
void ADeathAndTaxes::MakeConvoy()
{
    struct FGoods{int32 Cart;const TCHAR* What;float X,Y,Yaw,Size;};
    const FGoods Goods[]={{0,TEXT("Sacks"),52,-8,15,1.1f},{0,TEXT("Sacks"),-48,10,200,1.1f},{0,TEXT("BasketGrain"),4,38,0,1},{1,TEXT("RecordChest"),18,0,0,1},{1,TEXT("Sacks"),-68,0,95,1},{2,TEXT("Amphora"),-70,-28,0,.85f},{2,TEXT("Amphora"),-70,26,40,.85f},
        {2,TEXT("Amphora"),-24,-30,80,.85f},{2,TEXT("Amphora"),-22,28,120,.85f},{2,TEXT("Sacks"),52,0,80,1.1f},{3,TEXT("BasketGrain"),70,-30,0,1.1f},{3,TEXT("BasketGrain"),68,30,0,1.1f},{3,TEXT("Sacks"),-20,-8,10,1.2f},{3,TEXT("BasketGrain"),-82,20,0,1.1f}};
    for(int32 I=0;I<4;++I)
    {
        FWagon& W=Wagons[I];USceneComponent* R=NewObject<USceneComponent>(this);R->SetMobility(EComponentMobility::Movable);R->SetupAttachment(RootComponent);R->RegisterComponent();W.Root=R;
        W.Bed=Piece(TEXT("TaxCart"),R,FTransform::Identity);W.Bed->SetCollisionProfileName(TEXT("BlockAll"));
        for(int32 K=0;K<2;++K)W.Wheels[K]=Piece(TEXT("CartWheel"),R,FTransform(FVector(0,K?82:-82,Hub)));
        for(const FGoods& G:Goods)if(G.Cart==I)W.Load.Add(Piece(G.What,R,FTransform(FRotator(0,G.Yaw,0),FVector(G.X,G.Y,81),FVector(G.Size))));
        Steed(W.Mule,true);W.Mule.Rhythm=I*2.399963f;W.Dust=Plume(TEXT("M_Dust"),520,250,FVector::ZeroVector,.85f);
    }
    const TArray<const TCHAR*> Falls={TEXT("Run"),TEXT("Punch"),TEXT("Hit"),TEXT("Fall")},Runs={TEXT("Run"),TEXT("Punch"),TEXT("Hit")};
    for(int32 I=0;I<8;++I){FFighter& G=Guards[I];G=FFighter();G.P.Make(GetWorld(),I%2?TEXT("Salter"):TEXT("Clerk"),TEXT("Soldier"),true,I%2?Falls:Runs);G.Off=Posts[I].X;G.Side=Posts[I].Y;}
}
void ADeathAndTaxes::Drives(float Dt)
{
    // The first cart stops when the scrub stands up.
    Pull=FMath::FInterpTo(Pull,Stage==EStage::Ridge&&Phase>0?1.5f:0.f,Dt,Stage==EStage::Ridge?1.2f:5.f);Lead+=Pull*Dt;
    for(int32 I=0;I<4;++I)
    {
        FWagon& W=Wagons[I];if(!W.Root.IsValid())continue;
        W.S=Lead-Apart0*I;FTransform At(Ahead(W.S).Rotation(),On(W.S));
        if(W.bTips&&W.Tip<97)W.Tip=FMath::Min(97.f,W.Tip+Dt*(30+W.Tip*3));
        if(W.Tip>0){const FQuat Q=FRotator(0,0,W.Tip).Quaternion();const FVector Edge(0,95,0);At=FTransform(Q,Edge-Q.RotateVector(Edge))*At;}
        W.Root->SetWorldTransform(At);
        for(const TWeakObjectPtr<UStaticMeshComponent>& K:W.Wheels)if(W.Tip<=0)K->SetRelativeRotation(FRotator(FRotator::NormalizeAxis(-FMath::RadiansToDegrees(W.S*100/Hub)),0,0));
        W.Dust->SetVisibility(Pull>.3f);W.Dust->SetWorldLocation(On(W.S-1.6f)-FVector(0,0,35));
        FLakeHorse& M=W.Mule;if(!M.Root.IsValid()||!M.Root->IsVisible())continue;
        if(W.Free<0){M.Pace=Pull*100;const float Bob=M.Gait(Dt,Clock+I*3,Tall);M.Root->SetWorldLocationAndRotation(On(W.S+2.15f)+FVector(0,0,Bob),Ahead(W.S+2.15f).Rotation());continue;}
        // Cut loose: out from between the shafts, about, and away back along the road.
        W.Free+=Dt;const float Turn=FMath::SmoothStep(0.f,1.3f,W.Free),S=W.S+2.6f-FMath::Max(0.f,W.Free-.7f)*4.8f;if(S<2||W.Free>16){M.Root->SetVisibility(false,true);continue;}
        const FVector Place0=Beside(S,-2.7f*Turn);M.Pace=420*Turn;const float Bob=M.Gait(Dt,Clock+I*3,Tall);M.Root->SetWorldLocationAndRotation(FVector(Place0.X,Place0.Y,Ground(FVector2D(Place0)).Z+Bob),FRotator(0,Ahead(S).Rotation().Yaw-180*Turn,0));
    }
    if(Stage!=EStage::Ridge)return;
    for(FFighter& G:Guards)
    {
        const FVector To=Beside(Lead+G.Off,G.Side);G.P.Act(Pull>.5f?TEXT("Walk"):TEXT("Idle"));G.P.Stand(Ground(FVector2D(To)),Ahead(Lead+G.Off).Rotation().Yaw);
    }
}
void ADeathAndTaxes::Rebels()
{
    const TArray<const TCHAR*> Moves={TEXT("Sit"),TEXT("Run"),TEXT("Punch"),TEXT("Hit")},Others={TEXT("Run"),TEXT("Punch"),TEXT("Hit")};
    if(!Band[0].P.Actor.IsValid())
    {
        Band[0].P.Make(GetWorld(),TEXT("Clerk"),nullptr,false,Moves);Band[0].P.Wear(TEXT("Knife"),TEXT("pelvis"),{-15,9,6});
        Band[1].P.Make(GetWorld(),TEXT("Cook"),TEXT("Menahem"),false,{TEXT("Run")});Band[1].P.Wear(TEXT("Sword"),TEXT("hand_r"),{0,4,0});
        Band[2].P.Make(GetWorld(),TEXT("Salter"),TEXT("Rebel"),false,Others);Band[3].P.Make(GetWorld(),TEXT("Clerk"),TEXT("Avner"),false,Others);for(int32 I:{2,3})Band[I].P.Wear(TEXT("Club"),TEXT("hand_r"),{0,4,0});
    }
    // Eleazar sits against the rock beside him. The others lie on their faces behind the scrub.
    const FVector2D At=Map(709.0,707.7);Sits(Band[0].P,At,Map(WhiteStone.X,WhiteStone.Y));
    for(int32 I=1;I<4;++I)
    {
        const FVector2D *Q=Lairs[I-1],Fore=Q[0]+Q[1]*.8,Hind=Q[0]-Q[1]*.8;const FVector A=Spot(Map(Fore.X,Fore.Y)),B=Spot(Map(Hind.X,Hind.Y));
        Band[I].P.Hide(false);Band[I].P.Doing=NAME_None;Band[I].P.Act(TEXT("Idle"));Band[I].P.Lie((A+B)/2+FVector(0,0,16),A-B,-FVector::UpVector);
    }
}
void ADeathAndTaxes::Arrange()
{
    for(UStaticMeshComponent* C:Props)if(C)C->DestroyComponent();
    for(UPointLightComponent* L:Lamps)if(L)L->DestroyComponent();
    for(UDynamicMeshComponent* F:Flames)if(F){Cards.Remove(F);F->DestroyComponent();}
    for(UDynamicMeshComponent* F:Plumes)if(F)F->DestroyComponent();
    if(Pyre)Pyre->DestroyComponent();if(HandLamp)HandLamp->DestroyComponent();Pyre=nullptr;HandLamp=nullptr;Chest=nullptr;HandFlame=-1;
    Props.Reset();Lamps.Reset();Flames.Reset();Burn.Reset();Plumes.Reset();for(auto& P:People)P.Value.Hide(true);
    Me->bSeated=false;Me->Burden=1;Down=Low=0;bHolds=false;Loads=0;for(UStaticMeshComponent* C:{Paddle.Get(),Basket.Get(),Scrolls.Get()})C->SetVisibility(false,true);
    // What was on the road stays there, out of sight of the town.
    for(FWagon& W:Wagons){if(W.Root.IsValid()){TArray<USceneComponent*> Parts;W.Root->GetChildrenComponents(true,Parts);for(USceneComponent* C:Parts)C->DestroyComponent();W.Root->DestroyComponent();}if(W.Mule.Root.IsValid()){TArray<USceneComponent*> Parts;W.Mule.Root->GetChildrenComponents(true,Parts);for(USceneComponent* C:Parts)C->DestroyComponent();W.Mule.Root->DestroyComponent();}W=FWagon();}
    if(Mount.Root.IsValid()){TArray<USceneComponent*> Parts;Mount.Root->GetChildrenComponents(true,Parts);for(USceneComponent* C:Parts)C->DestroyComponent();Mount.Root->DestroyComponent();Mount=FLakeHorse();}
    const bool bHills=Stage==EStage::Ridge||Stage==EStage::Empty;
    if(bHills)Crowd(false);
    else
    {
        for(FFighter& F:Band)if(F.P.Actor.IsValid())F.P.Actor->Destroy();for(FFighter& F:Guards)if(F.P.Actor.IsValid())F.P.Actor->Destroy();
        if(!bTown){Paths=FLakePaths();if(!Paths.Load(FPaths::ProjectContentDir()/TEXT("Town/capernaum.walk")))UE_LOG(LogTemp,Error,TEXT("NIGHT no walking map"));bTown=true;}
    }
    const FVector Lake(FVector(Town(Shore()+FVector2D(0,-60)),0));
    const auto Seat=[&](FVector2D At){Set(TEXT("Boulder1"),At,At+FVector2D(0,-1));};
    const auto House=[&]{Lamp({-15.2,8.2},Yard,9,true);Street({{-30,24},{-14,22}});};
    switch(Stage)
    {
    case EStage::Shore:
        Crowd(true,18.6f);Now=Want=TownSky(18.7f);Bring(TEXT("eleazar"),TEXT("Clerk"),nullptr,Shore(),Shore()+FVector2D(1.5,-1),{TEXT("Sit")});People[TEXT("eleazar")].Wear(TEXT("Knife"),TEXT("pelvis"),{-15,9,6});
        Seat(Shore());Sits(People[TEXT("eleazar")],Shore(),Shore()+FVector2D(1.5,-1));Seat(Shore()+FVector2D(1.9,.3));Me->bSeated=true;Down=Low=46;Put(Shore()+FVector2D(1.9,.3),Spot(Shore())+FVector(0,0,115));
        break;
    case EStage::Night:
        Crowd(true,21.5f);Now=Want=TownSky(21.5f);Street({{-30,24},{-14,22},{-38,38},{-50,56},{-66,60},{-80,44},{-100,58}});
        Lamp({-15.2,8.2},Yard,7,false);Set(TEXT("Lamp"),{-56.2,76.2},{-56.2,70},0);Glow(Spot({-56.2,76.2})+FVector(0,0,7),12,14,false);
        if(Story->Past.Contains(TEXT("Between the Lines")))
        {
            // Yair works late, and the light shows through the shutter.
            Set(TEXT("Stool"),YairAt,YairAt+FVector2D(0,-1));Set(TEXT("WritingTable"),YairAt+FVector2D(0,-.75),YairAt+FVector2D(0,-3));Set(TEXT("Lamp"),YairAt+FVector2D(.3,-.7),YairAt,62);Glow(Spot(YairAt+FVector2D(.3,-.7))+FVector(0,0,69),16,13,false);
            Bring(TEXT("yair"),TEXT("Clerk"),TEXT("Yair"),YairAt,YairAt+FVector2D(0,-1),{TEXT("Sit")});Sits(People[TEXT("yair")],YairAt,YairAt+FVector2D(0,-1));
        }
        Put(Shore()+FVector2D(1.6,1.6),Spot({-11,10})+FVector(0,0,160));
        break;
    case EStage::Gate:
        Bring(TEXT("servant"),TEXT("Clerk"),TEXT("Slave"),{-60.4,84.6},Court);Bring(TEXT("avtalion"),TEXT("Salter"),TEXT("Yair"),{-58.6,91},Court);
        HandLamp=Piece(TEXT("Lamp"),RootComponent,FTransform::Identity);HandFlame=Lamps.Num();Glow(FVector::ZeroVector,4.5f,13,true);Glow(Spot({-56.2,76.2})+FVector(0,0,7),12,14,false);Street({{-66,90},{-52,90}});
        Put(Court,Spot({-58.6,91})+FVector(0,0,150));
        break;
    case EStage::Window:
        Set(TEXT("Stool"),YairAt,YairAt+FVector2D(0,-1));Set(TEXT("WritingTable"),YairAt+FVector2D(0,-.75),YairAt+FVector2D(0,-3));Set(TEXT("Lamp"),YairAt+FVector2D(.3,-.7),YairAt,62);Glow(Spot(YairAt+FVector2D(.3,-.7))+FVector(0,0,69),16,13,true);
        Set(TEXT("Stool"),Sill,Shutter);Glow(Spot(Sill+FVector2D(-.22,.36))+FVector(0,0,168),2.6f,.1f,false);
        Bring(TEXT("yair"),TEXT("Clerk"),TEXT("Yair"),YairAt,YairAt+FVector2D(0,-1),{TEXT("Sit")});Sits(People[TEXT("yair")],YairAt,YairAt+FVector2D(0,-1));
        Me->bSeated=true;Put({-92.15,70.05},Spot(Sill)+FVector(0,0,195));
        break;
    case EStage::Morning:
        Crowd(true,7.1f);Now=Want=TownSky(7.1f);Bring(TEXT("boatman"),TEXT("Cook"),TEXT("Pallu"),JettyRoot,JettyRoot+FVector2D(-1,6));Put(Bed+FVector2D(-1.2,-1.6),Spot(InGate)+FVector(0,0,150));
        break;
    case EStage::Ridge:case EStage::Empty:
        {
            const bool bComes=Stage==EStage::Ridge;MakeRoad();if(bComes)MakeConvoy();
            // The carts stand where they should be stopped while the ground is looked over, so that nobody walks through them after.
            Lead=Stone;Pull=0;Drives(0);FBox2D Box(ForceInit);for(const FVector2D& Q:{Map(694,692),Map(694,744),Map(812,678),Map(764,744)})Box+=Q;Paths=FLakePaths();Paths.Build(GetWorld(),*this,Box.Min,Box.Max);bTown=false;
            Lead=34;Drives(0);Rebels();Now=Want=TownSky(bComes?11.2f:12.6f);
            if(bComes)
            {
                Steed(Mount,false);Bring(TEXT("dositheos"),TEXT("Cook"),TEXT("Dositheos"),Map(Mound.X,Mound.Y),Map(725,715),{TEXT("Ride"),TEXT("Sit")});
                const FVector Up=Spot(Map(Mound.X,Mound.Y));Mount.Root->SetWorldLocationAndRotation(Up,FRotator(0,(FVector(72500,71500,0)-FVector(Up.X,Up.Y,0)).Rotation().Yaw,0));Mount.Root->SetVisibility(false,true);People[TEXT("dositheos")].Hide(true);
            }
            else{const FVector2D At=Map(712.2,708.6);Stands(Band[1].P,At,Map(WhiteStone.X,WhiteStone.Y));Band[1].P.Act(TEXT("Idle"));}
            Me->bSeated=true;Down=Low=88;Put(Map(Rock.X,Rock.Y),FVector(75000,69900,On(Stone-40).Z));
        }
        break;
    case EStage::Harbor:case EStage::Warned:
        Crowd(true,12.1f);Now=Want=TownSky(12.1f);Bring(TEXT("townsman"),TEXT("Salter"),TEXT("Villager"),{-90.6,33.0},Stall);Bring(TEXT("townswoman"),TEXT("Widow"),TEXT("Neighbor"),{-86.4,33.2},Stall);
        for(int32 I=0;I<3;++I)Set(TEXT("BasketFish"),JettyEnd+FVector2D(I%2?.55:-.5,-.9-.6*I),JettyEnd);
        if(Stage==EStage::Warned){Stands(People[TEXT("townsman")],{-99,32},Stall);bHolds=true;Basket->SetVisibility(true,true);Me->Burden=.75f;}
        Put(JettyEnd+FVector2D(0,1.2),Spot(JettyRoot)+FVector(0,0,140));
        break;
    case EStage::Evening:
        if(Story->Text(TEXT("dt_choice"))==TEXT("misdirect"))
        {
            Crowd(true,18.6f);Now=Want=TownSky(18.6f);Seat(Shore());Seat(Shore()+FVector2D(1.9,.3));Bring(TEXT("yair"),TEXT("Clerk"),TEXT("Yair"),{-3.5,-13},Shore(),{TEXT("Sit")});
            Me->bSeated=true;Down=Low=46;Put(Shore(),Lake);
        }
        else
        {
            Crowd(true,17.9f);Now=Want=TownSky(18.1f);Bring(TEXT("yoezer"),TEXT("Clerk"),TEXT("Yoezer"),{-98,32},Stall,{TEXT("Sit")});for(int32 I=0;I<3;++I)Set(TEXT("BasketFish"),Stall+FVector2D(-.7+.6*I,-1.3),Stall);
            Put(Stall,Spot(JettyRoot)+FVector(0,0,100));
        }
        break;
    case EStage::Home:
        {
            Crowd(true,20.6f);Now=Want=TownSky(20.6f);House();const FString Way=Story->Text(TEXT("dt_choice"));
            Bring(TEXT("eleazar"),TEXT("Clerk"),nullptr,Way==TEXT("ride")?FVector2D(-19.9,6.4):OutGate,Yard,{TEXT("Sit")});
            if(Way==TEXT("ride"))Bring(TEXT("hanan"),TEXT("Salter"),nullptr,{-16.7,6.6},Yard);
            if(Way==TEXT("warn")){static TWeakObjectPtr<AActor> Bound0;if(FLakePerson& E=People[TEXT("eleazar")];Bound0!=E.Actor){Bound0=E.Actor;E.Wear(TEXT("ArmRag"),TEXT("lowerarm_l"),{0,0,-12});}}
            Put(Yard,Way==TEXT("ride")?People[TEXT("hanan")].Feet()+FVector(0,0,150):Spot(InGate)+FVector(0,0,150));
        }
        break;
    case EStage::Booth:
        Crowd(true,7.8f);Now=Want=TownSky(7.8f);Bring(TEXT("dositheos"),TEXT("Cook"),TEXT("Dositheos"),Booth,Booth+FVector2D(-3,-2),{TEXT("Ride"),TEXT("Sit")});People[TEXT("dositheos")].Wear(TEXT("Tablet"),TEXT("hand_l"),{0,8,4});
        Bring(TEXT("officer"),TEXT("Salter"),TEXT("Soldier"),Booth+FVector2D(1.7,-1.6),Booth,{TEXT("Run")},true);Stands(People[TEXT("dositheos")],Booth+FVector2D(1.2,-3.0),Booth+FVector2D(1.7,-1.6));
        Bring(TEXT("eleazar"),TEXT("Clerk"),nullptr,Yard,InGate,{TEXT("Sit")});Put({-146,59.5},Spot(Booth)+FVector(0,0,150));
        break;
    default:break;
    }
}

// ---- the order of things ----
void ADeathAndTaxes::Enter(EStage To)
{
    Report(StageName[int32(Stage)]);
    if(To!=EStage::Ambush&&To!=EStage::Ledger&&To!=EStage::Rider&&To!=EStage::Done)bSet=false;
    Stage=To;In=After=0;Phase=0;Bar=-1;Meter=Gauge=0;Prompt.Reset();Goal.Reset();ShotAt=3;CardLeft=4;Card.Reset();
    switch(To)
    {
    case EStage::Shore:Card=TEXT("The shore, at your father's empty mooring");break;
    case EStage::Night:Card=TEXT("Night");Goal=TEXT("The night is yours. Sleep at home, or go where you think you should");break;
    case EStage::Gate:Card=TEXT("Avtalion's courtyard");break;
    case EStage::Window:Card=TEXT("The back of the storehouse");break;
    case EStage::Morning:Card=TEXT("Morning");Goal=TEXT("Eleazar has gone already. The big rock is above the bend in the Tiberias road, out past the west end of town. At the jetties they want hands, as they do every day");break;
    case EStage::Ridge:Card=TEXT("Above the Tiberias road, before midday");ShotAt=-1;Calls=1;break;
    case EStage::Ambush:
        Me->bSeated=false;Down=0;Paddle->SetVisibility(true,true);Goal=TEXT("Get down to the road and help them");Strength=1;Floored=0;Calls=.2f;ShotAt=6;Story->Words.Reset();
        for(int32 I=0;I<8;++I){FFighter& G=Guards[I];G.His=bEarly?4:3;G.Phase=1;G.Beat=.7f+.23f*I;G.Foe=-1;G.P.Act(TEXT("Idle"));}
        for(int32 I=0;I<4;++I){FFighter& B=Band[I];B.Phase=1;B.Beat=.3f*I;B.Foe=-1;B.P.Doing=NAME_None;B.P.Act(TEXT("Idle"));B.P.Stand(Ground(FVector2D(I?B.P.Actor->GetActorLocation()+B.P.Actor->GetActorQuat().GetAxisZ()*92:B.P.Feet())),YawTo(Metres(B.P.Feet()),Map(WhiteStone.X,WhiteStone.Y)));}
        break;
    case EStage::Ledger:
        Paddle->SetVisibility(false,true);ShotAt=5;if(Mount.Root.IsValid()){Mount.Root->SetVisibility(true,true);People[TEXT("dositheos")].Hide(false);People[TEXT("dositheos")].Act(TEXT("Ride"));}
        break;
    case EStage::Rider:Hint=TEXT("Someone is watching from the mound across the road");HintLeft=6;ShotAt=2.5f;break;
    case EStage::Empty:Card=TEXT("Above the Tiberias road, midday");ShotAt=5;break;
    case EStage::Harbor:Card=TEXT("Midday, at the jetties");Goal=TEXT("Carry the catch from the boat up to the stalls");break;
    case EStage::Warned:Card=TEXT("Midday, at the jetties");Goal=TEXT("Carry the catch up to the stalls");break;
    case EStage::Evening:Card=TEXT("That evening");ShotAt=6;break;
    case EStage::Home:Card=TEXT("That night");ShotAt=5;break;
    case EStage::Booth:Card=TEXT("The next morning");Goal=TEXT("Go on up the street, past the customs booth");ShotAt=5;break;
    case EStage::Done:Me->bSeated=false;Down=0;ShotAt=-1;break;
    default:break;
    }
    UE_LOG(LogTemp,Display,TEXT("NIGHT enters %s"),StageName[int32(To)]);
}
void ADeathAndTaxes::Play(const FHands& H,float Dt)
{
    Prompt.Reset();Bar=-1;
    if(!bSet){Fade=1;if(Dark<.999f)return;bSet=true;In=0;Arrange();Fade=0;}
    const bool bPicked=Story->Picked!=Was;Was=Story->Picked;
    const bool bQuiet=Story->bOver&&!Story->Choices.Num();const FVector Here=Me->GetActorLocation();
    const auto Holds=[&](const TCHAR* Line){return Story->Holding(Line);};
    // Something carried in both arms.
    const auto Take=[&](UStaticMeshComponent* What,bool bOn,float Slow){bHolds=bOn;What->SetVisibility(bOn,true);Me->Burden=bOn?Slow:1;};
    switch(Stage)
    {
    case EStage::Shore:
        if(Phase==0){if(In>1.2f){Phase=1;Story->Begin(TEXT("dt_evening"),{});}}
        else if(bQuiet&&(After+=Dt)>1.5f)Enter(EStage::Night);
        break;
    case EStage::Night:
        if(Gap(Bed)<2.3f){if(Asks(H,TEXT("Hold E   Lie down and sleep"),1.2f,Dt))Enter(EStage::Morning);break;}
        Meter=0;
        if(Gap(GateAt)<2.6f){Prompt=TEXT("E   Knock at Avtalion's gate");if(H.bUse)Enter(EStage::Gate);}
        else if(Story->Past.Contains(TEXT("Between the Lines"))&&Gap(Shutter)<2.2f){Prompt=TEXT("E   Whisper through the shutter");if(H.bUse)Enter(EStage::Window);}
        break;
    case EStage::Gate:
        {
            FLakePerson& A=*Who(TEXT("avtalion"));Who(TEXT("servant"))->Face(Here,Dt);
            if(Phase==0){if(A.Travel(*this,Paths,Court+FVector2D(.1,2.3),110,Dt)||In>14){Phase=1;Story->Begin(TEXT("dt_avtalion"),{});ShotAt=In+2;}}
            else{A.Act(TEXT("Idle"));A.Face(Here,Dt);if(bQuiet&&(After+=Dt)>1.4f)Enter(EStage::Warned);}
        }
        break;
    case EStage::Window:
        {
            FLakePerson& Y=*Who(TEXT("yair"));
            if(Phase==0&&In>1.6f){Phase=1;Story->Begin(TEXT("dt_yair"),{});ShotAt=In+4;}
            else if(Phase==1&&Story->Speaker==TEXT("yair")){Phase=2;Stands(Y,Sill,Shutter);Y.Stand(Spot(Sill)+FVector(0,0,Stool),YawTo(Sill,Shutter));}      // the window is over his head; he gets up on a stool
            else if(Phase==2)
            {
                Y.Face(Here,Dt);if(Story->Words.Contains(TEXT("My father never reads"))&&Y.Doing!=TEXT("Sit"))Sits(Y,YairAt,YairAt+FVector2D(0,-1));
                if(bQuiet&&(After+=Dt)>2)Enter(EStage::Empty);
            }
        }
        break;
    case EStage::Morning:
        if(FLakePerson* B=Who(TEXT("boatman"));B&&FVector::Dist2D(B->Feet(),Here)<1200)B->Face(Here,Dt);
        if(Gap(JettyRoot)<4){Prompt=TEXT("E   Take a day's work on the boats");if(H.bUse){Enter(EStage::Harbor);break;}}
        // Past the last houses it is only the road. And if he stays about the town, the day goes by.
        if(Stands().X<-172)Enter(EStage::Ridge);else if(Folk&&Folk->Hour>11.6f)Enter(EStage::Harbor);
        break;
    case EStage::Ridge:
        {
            Drives(Dt);const float Far=Lead-Stone;if(Calls>0&&Far>-9){Calls=0;ShotAt=In;}
            if(Phase==0){if(In>2.5f){Phase=1;Story->Begin(TEXT("dt_ridge"),{});}break;}
            if(Phase==1){if(bQuiet){Phase=2;Goal=TEXT("Whistle when the first cart passes the white stone");}else if(Far<0)break;}
            Prompt=TEXT("E   Whistle");
            if(!H.bUse&&Far<6)break;
            bEarly=Far<-7;bLate=Far>=6;Hint=bEarly?TEXT("Too soon. The guards hear it and close up round the carts"):bLate?TEXT("You wait too long. Eleazar whistles for you"):TEXT("Menahem's men come up out of the scrub");HintLeft=4;
            UE_LOG(LogTemp,Display,TEXT("NIGHT the whistle, with the first cart %.1f m past the stone: %s"),Far,bEarly?TEXT("too soon"):bLate?TEXT("too late"):TEXT("in time"));Enter(EStage::Ambush);
        }
        break;
    case EStage::Ambush:Drives(Dt);Fight(H,Dt);Fire(Dt);break;
    case EStage::Ledger:
        {
            Drives(Dt);Fire(Dt);const FWagon& Cart=Wagons[1];const FVector Side=Beside(Cart.S,3.1f),Pile=Wagons[0].Root->GetComponentLocation();
            FLakePerson &E=Band[0].P,&M=Band[1].P;const FVector2D Stand0=Metres(Beside(Cart.S+1.5f,3.5f)),By=Metres(Beside(Cart.S+3.6f,4.6f));
            if(Chase(Band[1],By,170,Dt,60))M.Face(Phase>1?Pile:Side,Dt);
            for(int32 I:{2,3})if(Chase(Band[I],Metres(Beside(Wagons[2].S+(I-2)*4,3.4f)),150,Dt,70))Band[I].P.Face(Pile,Dt);
            if(Phase==0){if(Chase(Band[0],Stand0,380,Dt,60,true)||In>12){Phase=1;After=0;E.Act(TEXT("Punch"),false);}break;}
            E.Face(Phase>1&&Loads?Pile:Side,Dt);
            if(Phase==1)
            {
                // Two blows on the lid, and it gives.
                if((After+=Dt)>.55f&&Chest&&Chest->GetStaticMesh()!=LakeKit(TEXT("ChestBroken")))Chest->SetStaticMesh(LakeKit(TEXT("ChestBroken")));
                if(After>1.1f){Phase=2;E.Act(TEXT("Idle"));Story->Begin(TEXT("dt_ledger"),{TEXT("Thirty-two denarii. Look")});}
                break;
            }
            if(Phase==2&&Holds(TEXT("Thirty-two denarii. Look")))
            {
                Goal=TEXT("Burn the debt records. Carry them from the chest to the burning cart");
                if(!bHolds&&Near(Side,260)){Prompt=TEXT("E   Take an armful of scrolls");if(H.bUse)Take(Scrolls,true,.8f);}
                else if(bHolds&&Near(Pile,370))
                {
                    Prompt=TEXT("E   Throw them on the fire");
                    if(H.bUse){Take(Scrolls,false,1);++Loads;UE_LOG(LogTemp,Display,TEXT("NIGHT armful %d is on the fire"),Loads);if(Loads==2)ShotAt=In+.6f;if(Loads>=3){Phase=3;After=0;Goal.Reset();Story->Go();}}
                }
            }
            if(Phase==3&&bQuiet&&(After+=Dt)>2)Enter(EStage::Rider);
        }
        break;
    case EStage::Rider:
        {
            Drives(Dt);Fire(Dt);FLakePerson& D=*Who(TEXT("dositheos"));USceneComponent* R=Mount.Root.Get();FVector At=R->GetComponentLocation();
            const float Off=FMath::Abs(FMath::FindDeltaAngleDegrees(Me->GetControlRotation().Yaw,(At-Here).Rotation().Yaw));
            for(int32 I:{0,1})Band[I].P.Face(At,Dt);
            if(Phase==0){After=Off<16?After+Dt:FMath::Max(0.f,After-Dt);if(After>2.2f||In>11){Phase=1;After=0;}}
            else
            {
                // He turns without hurry, and goes down the far side.
                After+=Dt;const float To=FVector(.25f,1,0).Rotation().Yaw,Yaw=FMath::FixedTurn(R->GetComponentRotation().Yaw,To,75*Dt);
                Mount.Pace=FMath::FInterpTo(Mount.Pace,After<1?90.f:300.f,Dt,1.5f);At+=FRotator(0,Yaw,0).Vector()*Mount.Pace*Dt;At.Z=FMath::FInterpTo(At.Z,Ground(FVector2D(At)).Z,Dt,8);R->SetWorldLocationAndRotation(At,FRotator(0,Yaw,0));
                if(After>5.5f){Card=TEXT("Antipas's men want you now.");CardLeft=4;}
                if(After>7.5f)Enter(EStage::Home);
            }
        }
        break;
    case EStage::Empty:
        if(Phase==0){if(In>2){Phase=1;Story->Begin(TEXT("dt_empty_road"),{TEXT("Nothing. Not a cart")});}}
        else if(Phase==1){if(Holds(TEXT("Nothing. Not a cart"))&&(After+=Dt)>3){Phase=2;After=0;}}
        else if(Phase==2)
        {
            // The sun goes over, and nothing comes.
            Fade=1;if(Dark<.999f)break;
            Phase=3;After=0;Now=Want=TownSky(16.3f);Card=TEXT("Hours later");CardLeft=3;Down=Low=0;for(int32 I=0;I<4;++I){const FVector2D At=I==0?Map(711.9,709.3):I==1?Map(714.2,708.4):Map(Lairs[I-1][0].X,Lairs[I-1][0].Y);Stands(Band[I].P,At,Map(Rock.X,Rock.Y));}ShotAt=In+5;
        }
        else if(Phase==3){if((After+=Dt)>2){Phase=4;After=0;Story->Go();}}
        else if(bQuiet&&(After+=Dt)>2)Enter(EStage::Evening);
        break;
    case EStage::Harbor:
        {
            FLakePerson &M=*Who(TEXT("townsman")),&W=*Who(TEXT("townswoman"));const FVector Smoke(72400,71200,0);
            if(bHolds&&Gap(Stall)<2.6f){Prompt=TEXT("E   Set it down");if(H.bUse){Take(Basket,false,1);++Loads;Set(TEXT("BasketFish"),Stall+FVector2D(-.7+.6*Loads,-1.3),Stall);}}
            else if(!bHolds&&Loads<2&&Gap(JettyEnd)<2.8f){Prompt=TEXT("E   Take a basket");if(H.bUse)Take(Basket,true,.75f);}
            if(Phase==0&&Loads==1){Phase=1;After=0;Plume(TEXT("M_Smoke"),6500,15000,Ground(FVector2D(Smoke))-FVector(0,0,300),.05f);}
            if(Phase>=1)
            {
                After+=Dt;if(Plumes.Num())if(UMaterialInstanceDynamic* S=Cast<UMaterialInstanceDynamic>(Plumes[0]->GetMaterial(0)))S->SetScalarParameterValue(TEXT("Amount"),FMath::Clamp(After/7,.05f,1.f));
                if(Phase==1&&After>3){Phase=2;Story->Begin(TEXT("dt_harbor"),{});ShotAt=In+3;}
                M.Face(FVector(Smoke.X,Smoke.Y,0),Dt);W.Face(FVector(Smoke.X,Smoke.Y,0),Dt);
            }
            if(Phase==2&&bQuiet&&Loads>=2)Enter(EStage::Evening);
        }
        break;
    case EStage::Warned:
        {
            FLakePerson &M=*Who(TEXT("townsman")),&W=*Who(TEXT("townswoman"));W.Face(Phase?M.Feet():Here,Dt);
            if(bHolds&&Gap(Stall)<2.6f){Prompt=TEXT("E   Set it down");if(H.bUse){Take(Basket,false,1);Set(TEXT("BasketFish"),Stall+FVector2D(-.1,-1.3),Stall);Goal.Reset();Phase=1;}}
            // He comes running from the west end.
            if(Phase==1){if(M.Travel(*this,Paths,Stall+FVector2D(-1.9,1.5),380,Dt,true)){Phase=2;Story->Begin(TEXT("dt_warned_road"),{});ShotAt=In+2;}}
            else if(Phase==2){M.Act(TEXT("Idle"));M.Face(Here,Dt);if(bQuiet&&(After+=Dt)>2)Enter(EStage::Home);}
        }
        break;
    case EStage::Evening:
        if(FLakePerson* Y=Who(TEXT("yair"));Story->Text(TEXT("dt_choice"))==TEXT("misdirect"))
        {
            const FVector2D Side=Shore()+FVector2D(1.9,.3);
            if(Phase==0){if(Y->Travel(*this,Paths,Side,125,Dt)||In>16){Phase=1;After=0;Sits(*Y,Side,Shore()+FVector2D(.6,-1.6));Story->Begin(TEXT("dt_after_misdirect"),{BoothLine,RunLine});ShotAt=In+3;}}
            else if(Holds(BoothLine)&&(After+=Dt)>3.5f)Enter(EStage::Booth);
        }
        else
        {
            FLakePerson& R=*Who(TEXT("yoezer"));
            if(Phase==0){if(R.Travel(*this,Paths,Stall+FVector2D(-1.9,.9),105,Dt)||In>20){Phase=1;Story->Begin(TEXT("dt_after_stay"),{TEXT("You weren't there."),BoothLine,RunLine});ShotAt=In+2.5f;}}
            else if(Phase==1){R.Act(TEXT("Idle"));R.Face(Here,Dt);if(Holds(TEXT("You weren't there."))){Phase=2;After=0;}}
            else{R.Travel(*this,Paths,{-74,34},105,Dt);if((After+=Dt)>3)Enter(EStage::Home);}
        }
        break;
    case EStage::Home:
        {
            const FString Way=Story->Text(TEXT("dt_choice"));FLakePerson &E=*Who(TEXT("eleazar")),*F=Who(TEXT("hanan"));
            if(Way==TEXT("ride"))
            {
                E.Face(Phase<2?F->Feet():Here,Dt);if(Phase==0&&In>1.5f){Phase=1;Story->Begin(TEXT("dt_after_ride"),{BoothLine,RunLine});}
                if(Phase==1){F->Face(Story->Words.Contains(TEXT("Either of you"))?FVector(Town(InGate),0):E.Feet(),Dt);if(bPicked||Holds(BoothLine)){Phase=2;After=0;}}
                else if(Phase==2){F->Travel(*this,Paths,OutGate+FVector2D(0,2),105,Dt);if(Holds(BoothLine)&&(After+=Dt)>4.5f)Enter(EStage::Booth);}
            }
            else
            {
                if(Phase==0){if(E.Travel(*this,Paths,Yard+FVector2D(-1.3,1.7),95,Dt)||In>16){Phase=1;if(Way==TEXT("warn"))Story->Begin(TEXT("dt_after_warn"),{BoothLine,RunLine});else Story->Go();ShotAt=In+2.5f;}}
                else if(!Holds(BoothLine)){E.Act(TEXT("Idle"));E.Face(Here,Dt);}
                else{E.Travel(*this,Paths,{-15.2,10.6},95,Dt);if((After+=Dt)>3.5f)Enter(EStage::Booth);}
            }
        }
        break;
    case EStage::Booth:
        {
            FLakePerson &D=*Who(TEXT("dositheos")),&O=*Who(TEXT("officer")),&E=*Who(TEXT("eleazar"));
            if(Phase==0){D.Face(O.Feet(),Dt);if(Near(D.Feet(),900)||In>90){Phase=1;Goal.Reset();Story->Go();ShotAt=In+2;}}
            else if(Phase==1)
            {
                // He says it to the officer, and looks at the boy.
                D.Face(Story->Words.Contains(TEXT("Write it down"))?Here:O.Feet(),Dt);
                if(Holds(RunLine)){Phase=2;Goal=TEXT("Run home and find Eleazar");UE_LOG(LogTemp,Display,TEXT("NIGHT he runs to warn his brother"));}
                else if(bQuiet&&(After+=Dt)>1.6f)Enter(EStage::Done);
            }
            else if(Phase==2){E.Face(Here,Dt);if(Near(E.Feet(),380)){Phase=3;After=0;Goal.Reset();Story->Go();ShotAt=In+1.5f;}}
            else{E.Face(Here,Dt);if(bQuiet&&(After+=Dt)>2)Enter(EStage::Done);}
        }
        break;
    case EStage::Done:
        Fade=1;
        if(Phase==0&&Dark>.999f)
        {
            Phase=1;In=0;Card=TEXT("Death and Taxes");CardLeft=5;const int32* Hunted=Story->Wanted.Find(TEXT("antipas"));
            UE_LOG(LogTemp,Display,TEXT("NIGHT finished: %s, lines %d, clues %d, wanted %d, ledger %s, Eleazar %s, struck %d, knocked down %d"),*Story->Text(TEXT("dt_choice")),Story->Lines,Story->Journal.Num(),Hunted?*Hunted:0,Story->Is(TEXT("dt_ledger_burned"))?TEXT("burned"):TEXT("safe"),Story->Is(TEXT("dt_warned_eleazar"))?TEXT("warned"):TEXT("not warned"),Blow,Downs);
        }
        if(Phase==1&&In>5)
        {
            Leaves();Me->GetEye()->SetRelativeLocation(FVector(0,0,72));Me->Burden=1;Story->Past.Add(TEXT("Death and Taxes"));Story->Words.Reset();
            Place(FVector2D(12,24),Spot(FVector2D(40,14))+FVector(0,0,150));UE_LOG(LogTemp,Display,TEXT("NIGHT the world opens at %.1f,%.1f"),Stands().X,Stands().Y);
            ATownDay* Next=GetWorld()->SpawnActorDeferred<ATownDay>(ATownDay::StaticClass(),FTransform::Identity);Next->Story=Story;Next->bAfter=true;Next->FinishSpawning(FTransform::Identity);Destroy();return;
        }
        break;
    }
}
void ADeathAndTaxes::Leaves()
{
    for(auto& P:People)if(P.Value.Actor.IsValid())P.Value.Actor->Destroy();
    for(FFighter& F:Band)if(F.P.Actor.IsValid())F.P.Actor->Destroy();
    for(FFighter& F:Guards)if(F.P.Actor.IsValid())F.P.Actor->Destroy();
    for(UStaticMeshComponent* C:{Paddle.Get(),Basket.Get(),Scrolls.Get()})if(C)C->DestroyComponent();
    if(Folk)Folk->Destroy();
}

// ---- the fight on the road ----
bool ADeathAndTaxes::Chase(FFighter& R,FVector2D To,float Speed,float Dt,float Reach,bool bRun)
{
    const FVector2D At=Metres(R.P.Feet());const float Far=FVector2D::Distance(At,To);
    if(Far*100<Reach){R.P.Act(TEXT("Idle"));R.Look=0;return true;}
    if((R.Look-=Dt)<=0||!R.Way.Num()){R.Look=.6f+FMath::FRand()*.2f;R.Way.Reset();if(Far>1.6f)R.Way=Paths.Find(At,To);if(!R.Way.Num())R.Way.Add(To);}
    while(R.Way.Num()>1&&FVector2D::Distance(At,R.Way[0])<.45f)R.Way.RemoveAt(0);
    if(R.Way.Num()==1&&FVector2D::Distance(At,R.Way[0])<.12f){R.P.Act(TEXT("Idle"));R.Look=0;return Far*100<Reach+45;}
    R.P.Go(FVector(Town(R.Way[0]),0),Speed,Dt,4,bRun);return false;
}
void ADeathAndTaxes::Apart(float Dt)
{
    TArray<FFighter*> All;for(FFighter& F:Band)All.Add(&F);for(FFighter& F:Guards)if(!F.bOut)All.Add(&F);const FVector Mine=Me->GetActorLocation();
    for(FFighter* R:All)
    {
        const FVector At=R->P.Feet();FVector Push=FVector::ZeroVector;
        const auto From=[&](const FVector& Q,float Room){const FVector D=(At-Q).GetSafeNormal2D();const float Close=FVector::Dist2D(At,Q);if(Close<Room)Push+=(D.IsNearlyZero()?FVector(1,0,0):D)*(Room-Close);};
        From(Mine,R<&Band[0]||R>&Band[3]?105:85);for(FFighter* Q:All)if(Q!=R)From(Q->P.Feet(),75);
        // Nobody falls where the chest will lie.
        From(Beside(Wagons[1].S+.2f,3.1f),210);
        if(Push.IsNearlyZero())continue;
        // Along the cart, when there is no room straight back.
        for(const FVector& Way:{Push,FVector(-Push.Y,Push.X,0),FVector(Push.Y,-Push.X,0)})
            if(const FVector To=At+Way*FMath::Min(1.f,Dt*9);Paths.Open(Metres(To+Way.GetSafeNormal2D()*20))){R->P.Actor->SetActorLocation(To);break;}
    }
}
void ADeathAndTaxes::Falls(int32 Guard)
{
    // Some go down, and the rest have had enough and run for it.
    FFighter& G=Guards[Guard];G.bOut=true;G.bOnMe=false;G.Beat=16;G.Way.Reset();G.P.Act(TEXT("Idle"));const bool bDown=G.P.Kind==TEXT("Salter");
    if(bDown)G.P.Act(TEXT("Fall"),false);else G.Off=Along(G.P.Feet())-2;
    UE_LOG(LogTemp,Display,TEXT("NIGHT guard %d %s after %.0f s"),Guard,bDown?TEXT("goes down"):TEXT("runs"),In);
}
void ADeathAndTaxes::Fight(const FHands& H,float Dt)
{
    const FVector Mine=Me->GetActorLocation();const FVector2D Here=Stands();
    Floored-=Dt;if(Floored<=0)Me->bSeated=false;Strength=FMath::Min(1.f,Strength+.025f*Dt);GaugeName=TEXT("Strength");Gauge=FMath::Max(Strength,.01f);
    if(Story->bOver&&(Calls-=Dt)<0){Calls=6;Story->Begin(TEXT("dt_ambush"),{});}
    // The one he is looking at is the one he strikes.
    int32 Aim=-1,OnMe=0;float Best=1e9;Left=0;
    for(int32 I=0;I<8;++I)
    {
        const FFighter& G=Guards[I];if(G.bOut)continue;
        ++Left;OnMe+=G.bOnMe;const FVector To=G.P.Feet()-Mine;const float S=To.Size2D()+4*FMath::Abs(FMath::FindDeltaAngleDegrees(Me->GetControlRotation().Yaw,To.Rotation().Yaw));if(S<Best){Best=S;Aim=I;}
    }
    float Far=1e9;bool bFacing=false;const bool bStrikes=Strikes(Floored>0?FHands():H,Aim>=0?Guards[Aim].P.Feet():Mine+FVector(9999,0,0),Far,bFacing,Dt)&&Floored<=0;
    if(Aim>=0&&Far<700)Prompt=TEXT("Left mouse   Strike     Hold right mouse   Guard");
    // The mules go when Menahem calls for it, the chest cart goes over, and the first cart is set alight.
    if(Wagons[0].Free<0&&(Story->Words.Contains(TEXT("Cut the mules"))||In>9)){for(int32 I=0;I<4;++I)Wagons[I].Free=-.01f;}
    for(int32 I=0;I<4;++I)if(Wagons[I].Free<0&&Wagons[I].Free>-.5f&&In>2+.5f*I)Wagons[I].Free=0;
    if(!Wagons[1].bTips&&(Left<=5||In>25)&&In>4)Wagons[1].bTips=true;
    if(Wagons[1].Tip>=97&&!bSpilt)
    {
        bSpilt=true;const float S=Wagons[1].S;for(const TWeakObjectPtr<UStaticMeshComponent>& C:Wagons[1].Load)if(C.IsValid())C->SetVisibility(false);
        const auto Lay=[&](const TCHAR* Name,float Along0,float Off,float Turn){const FVector To=Beside(S+Along0,Off);UStaticMeshComponent* C=Piece(Name,RootComponent,FTransform(FRotator(0,Ahead(S).Rotation().Yaw+Turn,0),Ground(FVector2D(To))));Props.Add(C);return C;};
        Chest=Lay(TEXT("RecordChest"),.2f,3.1f,90);Lay(TEXT("Sacks"),-1.1f,2.6f,30);Lay(TEXT("Sacks"),-1.9f,3.5f,140);Lay(TEXT("Stones0"),1.4f,2.3f,0);UE_LOG(LogTemp,Display,TEXT("NIGHT the cart is on its side after %.0f s"),In);
    }
    if(!bBurns&&(Left<=3||In>40)&&In>6)bBurns=true;
    // Every man of the band takes on whoever is nearest that nobody else has.
    for(int32 I=0;I<4;++I)
    {
        FFighter& B=Band[I];
        if(B.Foe<0||Guards[B.Foe].bOut)
        {
            B.Foe=-1;float Close=1e9;for(int32 K=0;K<8;++K)if(!Guards[K].bOut){float D=FVector::Dist2D(Guards[K].P.Feet(),B.P.Feet());for(const FFighter& O:Band)if(&O!=&B&&O.Foe==K)D+=700;if(D<Close){Close=D;B.Foe=K;}}
            B.Phase=1;
        }
        if(B.Foe<0){B.P.Act(TEXT("Idle"));continue;}
        FFighter& G=Guards[B.Foe];const float D=FVector::Dist2D(G.P.Feet(),B.P.Feet());B.Beat-=Dt;
        if(B.Phase==1){if(Chase(B,Metres(G.P.Feet()),D>320?410:220,Dt,155,D>320)){B.P.Face(G.P.Feet(),Dt);if(B.Beat<=0){B.Phase=2;B.Beat=.5f;B.P.Act(TEXT("Punch"),false);}}}
        else if(B.Phase==2)
        {
            B.P.Face(G.P.Feet(),Dt);
            if(B.Beat<=0){B.Phase=3;B.Beat=FMath::FRandRange(1.3f,2.2f);if(D<260&&FMath::FRand()<.27f){--G.His;G.Phase=1;G.Beat=.8f;G.P.Act(TEXT("Idle"));if(G.His>0)G.P.Act(TEXT("Hit"),false);else Falls(B.Foe);}}
        }
        else if(B.Beat<=0){B.Phase=1;B.Beat=.2f;B.P.Act(TEXT("Idle"));}
    }
    for(int32 I=0;I<8;++I)
    {
        FFighter& G=Guards[I];
        if(G.bOut)
        {
            if(G.P.Kind==TEXT("Salter")||!G.P.Shown())continue;
            if((G.Beat-=Dt)<0||G.Off<2){G.P.Hide(true);continue;}
            if(FVector::Dist2D(G.P.Feet(),Beside(G.Off,G.Side))<150)G.Off-=3;G.P.Go(Beside(G.Off,G.Side),430,Dt,4,true);continue;
        }
        const FVector Feet=G.P.Feet();const float ToMe=FVector::Dist2D(Feet,Mine);
        // No more than two at a time go for the player, and only once he is among them.
        if(!G.bOnMe&&OnMe<2&&Floored<=0&&ToMe<460&&G.Phase==1){G.bOnMe=true;++OnMe;}
        if(G.bOnMe&&(ToMe>700||Floored>0)){G.bOnMe=false;--OnMe;}
        if(!G.bOnMe){float Close=1e9;for(int32 K=0;K<4;++K)if(const float D=FVector::Dist2D(Band[K].P.Feet(),Feet)+(Band[K].Foe==I?-400:0);D<Close){Close=D;G.Foe=K;}}
        const FVector To=G.bOnMe?Mine:Band[G.Foe].P.Feet();const float Gap0=FVector::Dist2D(Feet,To);G.Beat-=Dt;
        if(G.Phase==1)
        {
            // They hold by the carts until somebody comes at them.
            if(!G.bOnMe&&Gap0>650){G.P.Act(TEXT("Idle"));G.P.Face(To,Dt);continue;}
            if(Chase(G,Metres(To),Gap0>320?380:200,Dt,G.bOnMe?215:155,Gap0>320)){G.P.Face(To,Dt);if(G.Beat<=0){G.Phase=2;G.Beat=.5f;G.P.Act(TEXT("Idle"));G.P.Act(TEXT("Punch"),false);}}
        }
        else if(G.Phase==2)
        {
            G.P.Face(To,Dt);
            if(G.Beat<=0)
            {
                G.Phase=3;G.Beat=1.3f;const bool bSeen=FMath::Abs(FMath::FindDeltaAngleDegrees(Me->GetControlRotation().Yaw,(Feet-Mine).Rotation().Yaw))<45;
                if(!G.bOnMe){FFighter& B=Band[G.Foe];if(Gap0<260&&B.Phase!=2&&FMath::FRand()<.3f){B.Phase=3;B.Beat=.9f;B.P.Act(TEXT("Idle"));B.P.Act(TEXT("Hit"),false);}}
                else if(H.bGuard&&bSeen&&Floored<=0){G.Beat=1.8f;Hint=TEXT("Now, while he is open");HintLeft=1.4f;}
                else if(ToMe<285){++Blow;Strength-=.22f;Dark=.7f;UE_LOG(LogTemp,Display,TEXT("NIGHT the player is struck, %.2f left"),Strength);}
            }
        }
        else if(G.Beat<=0){G.Phase=1;G.Beat=FMath::FRandRange(.5f,1.2f);G.P.Act(TEXT("Idle"));}
        if(I==Aim&&bStrikes&&Far<295&&bFacing)
        {
            if(G.Phase==3||!G.bOnMe)
            {
                --G.His;++Landed;G.Phase=1;G.Beat=.6f;if(!G.bOnMe){G.bOnMe=true;++OnMe;}G.P.Act(TEXT("Idle"));if(G.His>0)G.P.Act(TEXT("Hit"),false);else Falls(I);
            }
            else{Hint=Parries;HintLeft=1.2f;}
        }
    }
    Apart(Dt);
    if(Aim>=0&&!Guards[Aim].bOut&&Far<420){Bar=Guards[Aim].His/(bEarly?4.f:3.f);BarLow=BarHigh=0;}
    if(Strength<=0)
    {
        ++Downs;Strength=.75f;Floored=3;Me->bSeated=true;Dark=.96f;Hint=TEXT("You are on your knees. Get up");HintLeft=3;UE_LOG(LogTemp,Display,TEXT("NIGHT the player is knocked down"));
        for(FFighter& G:Guards)G.bOnMe=false;
    }
    if(!Left&&bSpilt&&(After+=Dt)>1.5f)
    {
        Gauge=0;Bar=-1;Prompt.Reset();Me->bSeated=false;UE_LOG(LogTemp,Display,TEXT("NIGHT the road is theirs after %.0f s, the player landed %d"),In,Landed);bBurns=true;Enter(EStage::Ledger);
    }
}
void ADeathAndTaxes::Fire(float Dt)
{
    if(!bBurns)return;
    const FTransform Cart=Wagons[0].Root->GetComponentTransform();static const FVector Beds[]={{-72,-26,78},{0,22,82},{66,-18,78},{-34,38,74},{40,42,74},{98,6,70}};
    if(!Pyre)
    {
        for(int32 I=0;I<6;++I)Plume(TEXT("M_Flame"),150+22*(I%3),235-18*(I%4),Cart.TransformPosition(Beds[I]),I*.37f);
        Plume(TEXT("M_Smoke"),1500,3800,Cart.TransformPosition(FVector(0,0,150)),.05f);
        Pyre=NewObject<UPointLightComponent>(this);Pyre->SetMobility(EComponentMobility::Movable);Pyre->SetupAttachment(RootComponent);Pyre->SetWorldLocation(Cart.TransformPosition(FVector(0,0,190)));Pyre->SetCastShadows(false);
        Pyre->SetIntensityUnits(ELightUnits::Candelas);Pyre->SetAttenuationRadius(1300);Pyre->SetSourceRadius(40);Pyre->SetLightColor(FColor(255,140,62));Pyre->RegisterComponent();
    }
    // It takes hold slowly, and each armful feeds it.
    Blaze=FMath::Min(.55f+.17f*Loads,Blaze+Dt*.16f);const float Dance=1+.10f*FMath::Sin(Clock*13)+.07f*FMath::Sin(Clock*21);
    // The four sheets of dust came first.
    for(int32 I=0;I<6;++I)Plumes[4+I]->SetRelativeScale3D(FVector(1,1,1)*(.25f+.95f*Blaze)*(1+.07f*FMath::Sin(Clock*(5+I)+I)));
    if(UMaterialInstanceDynamic* S=Cast<UMaterialInstanceDynamic>(Plumes[10]->GetMaterial(0)))S->SetScalarParameterValue(TEXT("Amount"),FMath::Clamp(Blaze*1.15f,0.f,1.f));
    Pyre->SetIntensity(45*Blaze*Dance);
}
void ADeathAndTaxes::Lights(float)
{
    const FVector From=Me->GetEye()->GetComponentLocation();const auto Dance=[this](int32 I){return 1+.09f*FMath::Sin(Clock*(11.3f+I))+.06f*FMath::Sin(Clock*23.1f+I*2);};
    if(FLakePerson* A=Who(TEXT("avtalion"));A&&HandLamp&&HandFlame>=0&&A->Body.IsValid())
    {
        // Level in his hand, whatever the hand does, and the flame clear of his robe.
        const FVector Hand=A->Body->GetSocketLocation(TEXT("hand_r"))+FRotator(0,A->Yaw(),0).RotateVector(FVector(11,2,4));HandLamp->SetWorldLocationAndRotation(Hand,FRotator(0,A->Yaw(),0));
        Lamps[HandFlame]->SetWorldLocation(Hand+FRotator(0,A->Yaw(),0).RotateVector(FVector(34,0,30)));Flames[HandFlame]->SetWorldLocation(Hand+FRotator(0,A->Yaw(),0).RotateVector(FVector(6,0,12)));
    }
    for(int32 I=0;I<Lamps.Num();++I){Lamps[I]->SetIntensity(Burn[I]*Dance(I+7));Flames[I]->SetWorldRotation((From-Flames[I]->GetComponentLocation()).Rotation());}
    for(UDynamicMeshComponent* P:Plumes)P->SetWorldRotation(FRotator(0,(From-P->GetComponentLocation()).Rotation().Yaw,0));
}

// ---- the test's own player ----
ADeathAndTaxes::FHands ADeathAndTaxes::Auto(float Dt)
{
    FHands H;AController* C=Me->GetController();if(!C||!bSet)return H;
    const bool bBeat=int32(In*5)!=int32((In-Dt)*5);const FVector Here=Me->GetActorLocation();
    static const bool bBrief=Given(TEXT("LakeBrief")),bIdle=Given(TEXT("LakeIdle")),bCareless=Given(TEXT("LakeCareless"));static const int32 Which=FCString::Atoi(*Plan(TEXT("LakePick="),TEXT("0")));
    static const FString Way=Plan(TEXT("LakeRoad="),TEXT("ride")),When=Plan(TEXT("LakeWhistle="),TEXT("right")),End=Plan(TEXT("LakeEnd="),TEXT("walk"));
    if(Story->Choices.Num()&&bBeat&&int32(In*5)%(bPictures?8:2)==0)
    {
        H.Pick=bBrief?Story->Choices.Num()-1:FMath::Min(Which,Story->Choices.Num()-1);
        if(Stage==EStage::Booth)H.Pick=FMath::Max(0,Story->Choices.IndexOfByPredicate([](const FString& S){return S.Contains(End==TEXT("run")?TEXT("Run to"):TEXT("Walk on"));}));
    }
    const auto Head=[&](const TCHAR* Name,float Up=150){if(const FLakePerson* P=Who(Name))Gaze=P->Feet()+FVector(0,0,Up);};
    switch(Stage)
    {
    case EStage::Shore:Head(TEXT("eleazar"),115);break;
    case EStage::Night:
        {
            const FVector2D To=Way==TEXT("warn")?GateAt:Way==TEXT("misdirect")?Shutter:Bed+FVector2D(-.9,-1);Drive(To);
            if(Gap(To)<1.4f){H.bUse=bBeat;H.bHold=true;}
        }
        break;
    case EStage::Gate:Head(TEXT("avtalion"));break;
    case EStage::Window:Gaze=Spot(Sill)+FVector(0,0,195);break;
    case EStage::Morning:if(Way==TEXT("stay")){if(bIdle){Drive(OutGate);if(Folk&&In>4&&Folk->Hour<11)Folk->Jump(11.55f);}else{Drive(JettyRoot+FVector2D(.4,2.2));H.bUse=bBeat&&Gap(JettyRoot)<3;}}else Drive({-174,53});break;
    case EStage::Ridge:
        Gaze=Phase<2&&Lead<50?On(Lead)+FVector(0,0,120):FVector(WhiteStone*100,On(Stone).Z+80);
        if(Phase==2)H.bUse=bBeat&&When!=TEXT("late")&&Lead>(When==TEXT("early")?0:Stone+.5f);
        break;
    case EStage::Ambush:
        {
            if(bIdle)break;
            const FFighter* To=nullptr;float Best=1e9;for(const FFighter& G:Guards)if(!G.bOut)if(const float D=FVector::Dist2D(G.P.Feet(),Here)-(G.bOnMe?200:0);D<Best){Best=D;To=&G;}
            if(!To)break;
            const FVector Gap1=To->P.Feet()-Here;if(Gap1.Size2D()>900)Drive(Metres(To->P.Feet()));else if(Gap1.Size2D()>230)Me->AddMovementInput(Gap1.GetSafeNormal2D());
            Gaze=To->P.Feet()+FVector(0,0,125);H.bGuard=To->bOnMe&&To->Phase==2&&!bCareless;H.bStrike=!H.bGuard&&(To->Phase==3||!To->bOnMe)&&Gap1.Size2D()<285&&bBeat;
        }
        break;
    case EStage::Ledger:
        {
            const FVector Side=Beside(Wagons[1].S,3.1f),Pile=Wagons[0].Root->GetComponentLocation();
            if(Phase<2||!Story->Holding(TEXT("Thirty-two denarii. Look"))){if(Phase==3)Gaze=Pile+FVector(0,0,130);else{if(FVector::Dist2D(Here,Side)>420)Drive(Metres(Beside(Wagons[1].S+.6f,5.2f)));else Gaze=Story->Speaker==TEXT("menahem")?Band[1].P.Feet()+FVector(0,0,150):Band[0].P.Feet()+FVector(0,0,120);}break;}
            const FVector To=bHolds?Beside(Wagons[0].S-.2f,3.0f):Beside(Wagons[1].S+.4f,4.9f);if(FVector::Dist2D(Here,To)>60)Drive(Metres(To));
            if(FVector::Dist2D(Here,bHolds?Pile:Side)<(bHolds?350:240)){Gaze=(bHolds?Pile:Side)+FVector(0,0,bHolds?110:20);H.bUse=bBeat;}
        }
        break;
    case EStage::Rider:Gaze=Mount.Root->GetComponentLocation()+FVector(0,0,150);break;
    case EStage::Empty:Gaze=Phase<3?(Story->Speaker==TEXT("menahem")?Band[1].P.Feet()+FVector(0,0,150):FVector(75000,69900,On(Stone-40).Z)):(Story->Speaker==TEXT("menahem")?Band[1].P:Band[0].P).Feet()+FVector(0,0,145);break;
    case EStage::Harbor:
        if(Phase>=1&&!(Story->bOver&&!Story->Choices.Num()&&Phase==2)){Gaze=FVector(72400,71200,6500);break;}
        if(Loads<2){Drive(bHolds?Stall:JettyEnd);H.bUse=bBeat&&Gap(bHolds?Stall:JettyEnd)<1.8f;}
        break;
    case EStage::Warned:if(bHolds){Drive(Stall);H.bUse=bBeat&&Gap(Stall)<1.8f;}else Head(Story->Speaker==TEXT("townswoman")&&Phase==2?TEXT("townswoman"):TEXT("townsman"));break;
    case EStage::Evening:if(Way==TEXT("misdirect"))Head(TEXT("yair"),Phase?115:140);else Head(TEXT("yoezer"));break;
    case EStage::Home:Head(Way==TEXT("ride")&&Phase<2&&Story->Speaker!=TEXT("eleazar")?TEXT("hanan"):TEXT("eleazar"));if(Way==TEXT("ride")&&Phase==2)Head(TEXT("hanan"));break;
    case EStage::Booth:if(Phase==0)Drive({-162.5,55.5});else if(Phase==1)Head(TEXT("dositheos"));else if(Phase==2&&Gap(Yard)>2.6f)Drive(Yard);else Head(TEXT("eleazar"));break;
    default:break;
    }
    if(!Gaze.IsZero()){FRotator To=(Gaze-Me->GetEye()->GetComponentLocation()).Rotation();To.Pitch=FMath::Clamp(To.Pitch,-52.f,45.f);C->SetControlRotation(FMath::RInterpTo(C->GetControlRotation(),To,Dt,Stage==EStage::Ambush?9:5));}
    if(In>240){UE_LOG(LogTemp,Error,TEXT("NIGHT stuck in %s at %.1f,%.1f, phase %d"),StageName[int32(Stage)],Stands().X,Stands().Y,Phase);FPlatformMisc::RequestExit(false);In=-1e6;}
    return H;
}
void ADeathAndTaxes::Tick(float Dt)
{
    Super::Tick(Dt);
    if(!Me||!Scrolls)return;
    Dt=FMath::Min(Dt,.1f);Clock+=Dt;In+=Dt;CardLeft-=Dt;HintLeft-=Dt;Timing();Fade=0;
    const FHands H=Read(Dt);
    if(H.Pick>=0&&bSet)Story->Pick(H.Pick);
    if(bSet&&Dark<.6f)Story->Tick(Dt,H.bNext);
    Play(H,Dt);
    if(!IsValid(this)||IsActorBeingDestroyed())return;
    if(Folk)Folk->Hour=FMath::Fmod(Folk->Hour+Dt*ATownsfolk::Pace,24.f);
    Low=FMath::FInterpTo(Low,Down,Dt,3);Me->GetEye()->SetRelativeLocation(FVector(0,0,72-Low));
    Lights(Dt);Shine(Dt);
    if(HintLeft>0&&Story->Choices.Num()==0)Prompt=Prompt.IsEmpty()?Hint:Hint+TEXT("          ")+Prompt;
    Dark=FMath::FInterpConstantTo(Dark,Fade,Dt,.9f);
    if(ShotAt>0&&In>ShotAt&&bSet){ShotAt=-1;Shot(StageName[int32(Stage)]);}
}
