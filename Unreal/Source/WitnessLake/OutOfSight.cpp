#include "OutOfSight.h"
#include "Townsfolk.h"
#include "LakeRegion.h"
#include "LakeStory.h"
#include "Camera/CameraComponent.h"
#include "Components/DynamicMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"

namespace
{
    // Town metres, but for the camp, which is in metres on the lake map.
    const FVector2D Bed(-17.4,10.6),InGate(-21.4,12.3),OutGate(-21.4,18.6),Nook(54.2,18),RoadOut(128,10);
    const TCHAR* StageName[]={TEXT("House"),TEXT("Lanes"),TEXT("Road"),TEXT("Camp"),TEXT("Torches"),TEXT("Leaving"),TEXT("Days"),TEXT("Done")};
    constexpr float Stool=43;                                   // how far a man comes down to sit
    constexpr float Load=.42f;                                  // how fast he goes with a man in his arms
    bool Given(const TCHAR* Name){return FParse::Param(FCommandLine::Get(),Name);}
    FString Plan(const TCHAR* Name,const TCHAR* Usual){FString V=Usual;FParse::Value(FCommandLine::Get(),Name,V);return V;}
}

// ---- setting the scenes ----
FVector2D AOutOfSight::Stands() const {return Metres(Me->GetActorLocation());}
UStaticMeshComponent* AOutOfSight::Set(const TCHAR* Name,FVector2D At,FVector2D Faces,float Up)
{
    UStaticMeshComponent* C=Piece(Name,RootComponent,FTransform(FRotator(0,YawTo(At,Faces),0),Spot(At)+FVector(0,0,Up)));Props.Add(C);return C;
}
void AOutOfSight::Glow(const FVector& At,float Candelas,float Size,bool bShadow)
{
    UPointLightComponent* L=NewObject<UPointLightComponent>(this);L->SetMobility(EComponentMobility::Movable);L->SetupAttachment(RootComponent);L->SetWorldLocation(At+FVector(0,0,Size));L->SetCastShadows(bShadow);
    L->SetIntensityUnits(ELightUnits::Candelas);L->SetIntensity(Candelas);L->SetAttenuationRadius(1400);L->SetSourceRadius(4);L->SetLightColor(FColor(255,146,70));L->RegisterComponent();
    Lamps.Add(L);Burn.Add(Candelas);Flames.Add(Card3(TEXT("M_Glow"),Size,RootComponent,At+FVector(0,0,Size*.5f)));
}
void AOutOfSight::Put(FVector2D At,const FVector& LookAt)
{
    const FVector To=Spot(At)+FVector(0,0,95);Me->TeleportTo(To,FRotator::ZeroRotator,false,true);Me->GetCharacterMovement()->StopMovementImmediately();
    if(AController* C=Me->GetController())C->SetControlRotation((LookAt-To-FVector(0,0,72)).Rotation());
}
void AOutOfSight::Sits(FLakePerson& P,FVector2D At,FVector2D Faces,FVector2D Level)
{
    P.Hide(false);if(P.Body.IsValid())P.Body->SetPlayRate(1);P.Doing=NAME_None;P.Act(TEXT("Sit"));P.Stand(FVector(Town(At),Spot(Level).Z-Stool),YawTo(At,Faces));
}
void AOutOfSight::Stands(FLakePerson& P,FVector2D At,FVector2D Faces)
{
    P.Hide(false);P.Doing=NAME_None;P.Act(TEXT("Idle"));P.Stand(Spot(At),YawTo(At,Faces));P.Bound=FVector2D(1e9,1e9);
}
void AOutOfSight::Lays(FVector2D At,FVector2D Feet)
{
    const FVector Down=Spot(At),Way=(FVector(Town(Feet),0)-FVector(Town(At),0)).GetSafeNormal();
    Set(TEXT("MatReed"),At,At+FVector2D(-(Feet-At).Y,(Feet-At).X));Ezra.Hide(false);Ezra.Lie(Down+FVector(0,0,13),-Way,FVector::UpVector);
    Props.Add(Piece(TEXT("Blanket"),RootComponent,FTransform(Way.Rotation(),Down+FVector(0,0,2))));
}
void AOutOfSight::Lift(bool bUp){bCarry=bUp;Me->Burden=bUp?Load:1;}
void AOutOfSight::BeginPlay()
{
    Super::BeginPlay();
    if(!SetUp()){Destroy();return;}
    MakeNight();
    if(!Paths.Load(FPaths::ProjectContentDir()/TEXT("Town/capernaum.walk")))UE_LOG(LogTemp,Error,TEXT("NIGHT no walking map"));
    if(bAuto)
    {
        // What he has done before, for the test.
        const FString Tablet=Plan(TEXT("LakeTablet="),TEXT("kept"));if(Tablet==TEXT("given"))Story->Mark(TEXT("gave_menahem_tablet"),true);else if(Tablet==TEXT("sold"))Story->Set(TEXT("nq_choice"),TEXT("sold"));
        if(Given(TEXT("LakeTouched")))Story->Mark(TEXT("touched_yose"),true);
        Story->Pace=bPictures?2.6f:9;
    }
    Folk=GetWorld()->SpawnActor<ATownsfolk>();
    for(const TCHAR* Name:{TEXT("S1 Tamar"),TEXT("S1 Hanan")})Folk->Gone.Add(Name);
    if(!Story->Past.Contains(TEXT("Worth Its Salt"))||Story->Is(TEXT("eleazar_marked")))Folk->Gone.Add(TEXT("S1 Eleazar"));
    if(!Folk->Open(*this)){Folk->Destroy();Folk=nullptr;}

    Hanan.Make(GetWorld(),TEXT("Salter"));Ezra.Make(GetWorld(),TEXT("Cook"),nullptr,false,{TEXT("Sit")});
    Yose.Make(GetWorld(),TEXT("Clerk"),TEXT("Yose"));Eliab.Make(GetWorld(),TEXT("Salter"),TEXT("Eliab"),false,{TEXT("Sit")});Other.Make(GetWorld(),TEXT("Cook"),TEXT("Rags"),false,{TEXT("Sit")});
    for(FLakePerson* P:{&Yose,&Eliab,&Other})
    {
        // The hood goes over his head, and his hair would come through it.
        TInlineComponentArray<UActorComponent*> Parts;if(P->Actor.IsValid())P->Actor->GetComponents(Parts);for(UActorComponent* C:Parts)if(C->GetName().StartsWith(TEXT("Hair")))C->DestroyComponent();
        P->Wear(TEXT("RagHood"),TEXT("head"),{0,1.5,6.5});P->Hide(true);
    }
    for(int32 I=0;I<5;++I)
    {
        Men[I].P.Make(GetWorld(),I%2?TEXT("Salter"):TEXT("Clerk"),TEXT("Soldier"),true,{TEXT("Punch")});Men[I].Torch=Men[I].P.Wear(TEXT("Torch"),TEXT("hand_r"),{0,5,0});
        UPointLightComponent* L=NewObject<UPointLightComponent>(this);L->SetMobility(EComponentMobility::Movable);L->SetupAttachment(RootComponent);L->SetIntensityUnits(ELightUnits::Candelas);L->SetIntensity(0);L->SetAttenuationRadius(1500);
        L->SetSourceRadius(5);L->SetLightColor(FColor(255,146,70));L->SetCastShadows(false);L->RegisterComponent();Torches.Add(L);
        UDynamicMeshComponent* F=Card3(TEXT("M_Glow"),62,RootComponent,FVector(0,0,-9000));F->SetRelativeScale3D(FVector(1,1,1.7f));Burning.Add(F);
    }
    Dark=1;Enter(EStage::House);
}
void AOutOfSight::Post(int32 Who,TArray<FStop> Stops,int32 First)
{
    FBearer& G=Men[Who];Orders(Who,MoveTemp(Stops));G.At=First;G.bThere=true;Stands(G.P,G.Stops[First].At,G.Stops[First].Looks);
}
void AOutOfSight::Orders(int32 Who,TArray<FStop> Stops)
{
    FBearer& G=Men[Who];G.Stops=MoveTemp(Stops);G.At=0;G.Rest=G.Wary=0;G.bThere=G.bBangs=false;G.P.Bound=FVector2D(1e9,1e9);
}
void AOutOfSight::Arrange()
{
    for(UStaticMeshComponent* C:Props)if(C)C->DestroyComponent();
    for(UPointLightComponent* L:Lamps)if(L)L->DestroyComponent();
    for(UDynamicMeshComponent* F:Flames)if(F){Cards.Remove(F);F->DestroyComponent();}
    Props.Reset();Lamps.Reset();Flames.Reset();Burn.Reset();Seen=0;
    const FVector2D Fire=Map(1449.4,432.0),Bench=Map(1450.9,433.8),Level=Map(1450.9,433.0),Side=Map(1453.7,430.4),Mat=Map(1447.2,432.2);
    switch(Stage)
    {
    case EStage::House:case EStage::Lanes:
        {
            // They come along the street from the west, door by door, and the rest are at the other doors in the lower town.
            Post(0,{{{-43.4,33.6},{-43.4,36}},{{-34,26.5},{-26,26}},{{-18.2,27},{-18.2,30}},{{-21.2,20.2},{-21.4,16}},{{-21.4,14.4},{-20,10}}});
            Post(1,{{{-41.8,32.6},{-43.4,36}},{{-32.6,25.4},{-24,25}},{{-16.8,25.8},{-18.2,30}},{{-19.6,20},{-21.4,16}},{{-21.2,17.4},{-20,10}}});
            Post(2,{{{27,21.5},{27,24}},{{15,22},{4,31}},{{15,10},{15,0}},{{15,22},{4,31}}},0);
            Post(3,{{{68,10.8},{68,14}},{{56,8},{57,0}},{{56,-10},{50,-18}},{{75,-4},{82,-2}},{{88,12.4},{89,8}}},bHalf?3:0);
            Post(4,{{{107,19.5},{107,24}},{{86,19.2},{86,23}},{{104,6},{99,4}},{{104,-6},{108,-14}}},bHalf?1:0);
            if(Folk)Folk->Jump(20.2f);
            Now=Want=TownSky(Stage==EStage::House?19.15f:19.75f);
            Glow(Spot({24.9,6.4}),5,12,false);Set(TEXT("Lamp"),{24.9,6.4},{26,6.4});Glow(Spot({47,13})+FVector(0,0,7),5,12,false);Set(TEXT("Lamp"),{47,13},{48,13});Glow(Spot({91,11.4})+FVector(0,0,7),5,12,false);Set(TEXT("Lamp"),{91,11.4},{92,11.4});
            Stands(Hanan,InGate,OutGate);
            const FVector2D Shelf(-15.6,10.2);Set(TEXT("Stool"),Shelf,Bed);Set(TEXT("Lamp"),Shelf,Bed,45);Glow(Spot(Shelf)+FVector(0,0,52),8,13,true);
            if(Stage==EStage::House)
            {
                Lays(Bed,Bed+FVector2D(0,-1));Put({-19.6,8.9},(Hanan.Feet()+FVector(0,0,150)));Story->Begin(TEXT("os_house"),{});
            }
            else
            {
                Lift(true);const FVector2D From=bHalf?Nook:FVector2D(-21.2,13.6);Put(From,Spot(From)+FVector(Town(From+(bHalf?FVector2D(0,-5):FVector2D(0,5)))-Town(From),150));if(!bHalf)Stands(Hanan,{-22,10.8},InGate);
            }
        }
        break;
    case EStage::Road:
        {
            // Two hundred metres farther on, where the shore road comes to the rocks.
            for(AActor* A:{Hanan.Actor.Get(),Men[2].P.Actor.Get(),Men[3].P.Actor.Get(),Men[4].P.Actor.Get()})if(A)A->Destroy();if(Folk){Folk->Destroy();Folk=nullptr;}
            if(!bHalf){Paths=FLakePaths();FBox2D Box(ForceInit);for(const FVector2D& Q:{Map(1350,402),Map(1350,446),Map(1470,402),Map(1470,440)})Box+=Q;Paths.Build(GetWorld(),*this,Box.Min,Box.Max);bHalf=true;}
            const auto Along=[](float Off){TArray<FStop> S;for(const FVector2D& Q:{Map(1386,433.5+Off),Map(1404,428+Off),Map(1413,424+Off),Map(1420,418+Off),Map(1429,411.5+Off),Map(1436,410+Off)})S.Add({Q,Map(1449.4,432)});return S;};
            Post(0,Along(0));Post(1,Along(1.3f));Stands(Men[0].P,Map(1362,439),Map(1386,433));Stands(Men[1].P,Map(1360,440.2),Map(1386,433));Men[0].bThere=Men[1].bThere=false;
            Now=Want=TownSky(20.4f);Set(TEXT("Campfire"),Fire,Bench);Glow(Spot(Fire)+FVector(0,0,8),20,34,true);
            Sits(Eliab,Bench,Fire,Level);Set(TEXT("Stool"),Side,Fire);Sits(Other,Side,Fire,Side);Stands(Yose,Map(1450.6,430.0),Fire);
            Lift(true);Put(Map(1401,429),Spot(Map(1449,430))+FVector(0,0,120));
        }
        break;
    case EStage::Days:
        {
            for(AActor* A:{Men[0].P.Actor.Get(),Men[1].P.Actor.Get(),Other.Actor.Get()})if(A)A->Destroy();Now=Want=TownSky(16.7f);Lift(false);
            Set(TEXT("Campfire"),Fire,Bench);Glow(Spot(Fire)+FVector(0,0,8),9,26,false);Set(TEXT("Stool"),Side,Fire);Sits(Eliab,Side,Fire,Side);
            Sits(Ezra,Bench,Fire,Level);Stands(Yose,Map(1452.4,430.6),Bench);Put(Map(1449.2,419.5),Ezra.Feet()+FVector(0,0,115));
        }
        break;
    default:break;
    }
}

// ---- the order of things ----
void AOutOfSight::Enter(EStage To)
{
    Report(StageName[int32(Stage)]);
    if(To==EStage::House||To==EStage::Road||To==EStage::Days){bSet=false;bHalf=false;}
    Stage=To;In=After=0;Phase=0;Bar=-1;Meter=Gauge=Seen=0;Prompt.Reset();Goal.Reset();ShotAt=2.2f;
    switch(To)
    {
    case EStage::House:ShotAt=4;break;
    case EStage::Lanes:Goal=TEXT("Carry Ezra through the lanes, to the road out of the east side of town. Keep out of the soldiers' sight");Want=TownSky(19.75f);Ease=.08f;Calls=5;ShotAt=5;break;
    case EStage::Road:Goal=TEXT("Carry him to the lepers' rocks, by the fire on the shore");Card=TEXT("The Bethsaida road");CardLeft=3.5f;ShotAt=6;break;
    case EStage::Camp:Story->Begin(TEXT("os_camp"),{});ShotAt=4;break;
    case EStage::Torches:
        Me->bSeated=bCrouch=true;Hint=TEXT("Keep still");HintLeft=5;ShotAt=-1;
        // No farther off than the bend in the road by now.
        for(int32 I=0;I<2;++I)if(FVector2D::Distance(Metres(Men[I].P.Feet()),Map(1449.4,432))>28)Stands(Men[I].P,Map(1441,409.3+I*1.2),Map(1450,420));
        Orders(0,{{Map(1445,411),Map(1450,420)},{Map(1452.4,417.8),Map(1449.4,432)}});Orders(1,{{Map(1446,410),Map(1450,420)},{Map(1454.0,417.2),Map(1449.4,432)}});
        break;
    case EStage::Leaving:Me->bSeated=bCrouch=false;Story->Begin(TEXT("os_leaving"),{});ShotAt=3;break;
    case EStage::Days:Goal=TEXT("Sit with Ezra by the fire");Card=TEXT("Some days later");CardLeft=3.5f;ShotAt=5;break;
    case EStage::Done:Me->bSeated=bCrouch=false;ShotAt=-1;break;
    }
    UE_LOG(LogTemp,Display,TEXT("NIGHT enters %s"),StageName[int32(To)]);
}
void AOutOfSight::Play(const FHands& H,float Dt)
{
    Prompt.Reset();Bar=-1;
    if(!bSet){Fade=1;if(Dark<.999f)return;bSet=true;In=0;Arrange();Fade=0;}
    const bool bPicked=Story->Picked!=Was;Was=Story->Picked;
    const auto Said=[&](const TCHAR* Part){return bPicked&&Was.Contains(Part);};
    const bool bQuiet=Story->bOver&&!Story->Choices.Num();const FVector Here=Me->GetActorLocation();
    const FVector2D Fire=Map(1449.4,432.0),Mat=Map(1447.2,432.2);
    // They have him: back to the last safe place, and they look a little less far each time.
    const auto Taken=[&]
    {
        ++Caught;UE_LOG(LogTemp,Display,TEXT("NIGHT they see him at %.1f,%.1f after %.0f s"),Stands().X,Stands().Y,In);
        Card=TEXT("They have seen you. You slip back into the dark and wait.");CardLeft=4;Dark=1;bSet=false;Far=FMath::Max(900.f,Far*.92f);Gauge=0;In=0;
    };
    switch(Stage)
    {
    case EStage::House:
        Hanan.Face(Story->Words.Contains(TEXT("Six doors"))||Story->Words.Contains(TEXT("every house"))?FVector(Town(OutGate),0):Here,Dt);
        if(!bCarry&&(Said(TEXT("Nobody's leaving"))||Said(TEXT("Lift him")))){Lift(true);Dark=.85f;for(UStaticMeshComponent* C:Props)if(C&&C->GetStaticMesh()==LakeKit(TEXT("Blanket")))C->SetVisibility(false);ShotAt=In+1.2f;}
        if(bCarry&&bQuiet&&(After+=Dt)>.3f)Enter(EStage::Lanes);
        break;
    case EStage::Lanes:
        Rounds(Dt,130,true);if(Stage==EStage::Lanes&&Gap(InGate)>1.5f)Hanan.Face(Here,Dt);
        if((Calls-=Dt)<0&&Story->bOver){Calls=22;Story->Begin(TEXT("os_streets"),{});}
        if(!bHalf&&Gap({54.2,13})<4){bHalf=true;UE_LOG(LogTemp,Display,TEXT("NIGHT half way after %.0f s"),In);}
        if(Spotted(Dt)){Taken();break;}
        if(Gap(RoadOut)<5||Stands().X>126)Enter(EStage::Road);
        break;
    case EStage::Road:
        Rounds(Dt,150,false);Yose.Face(Here,Dt);
        if(Spotted(Dt)){Taken();break;}
        if(Gap(Fire)<13)Enter(EStage::Camp);
        break;
    case EStage::Camp:
        {
            Rounds(Dt,150,false);
            // He comes to meet them, as near as he lets himself.
            const FVector D=Here-Yose.Feet();if(D.Size2D()>330&&Phase==0)Yose.Go(Here-D.GetSafeNormal2D()*250,120,Dt,20);else{Yose.Act(TEXT("Idle"));Yose.Face(Here,Dt);}
            if(Said(TEXT("Bring him"))||(bQuiet&&Phase==0)){Phase=1;Goal=TEXT("Lay Ezra down by the fire");}
            if(Phase==1&&Gap(Mat)<2.7f&&Asks(H,TEXT("Hold E   Lay him down"),1.8f,Dt))
            {
                Lift(false);Lays(Mat,Fire);Stands(Yose,Map(1448.2,429.9),Map(1452.6,418));Dark=1;Put(Map(1448.9,430.7),Spot(Map(1453,418))+FVector(0,0,120));Enter(EStage::Torches);
            }
            if(Phase==1&&Gap(Mat)>=2.7f)Meter=0;
        }
        break;
    case EStage::Torches:
        Rounds(Dt,150,false);
        if(Phase==0&&Men[0].bThere&&Men[1].bThere&&Men[0].At==1&&Men[1].At==1){Phase=1;Story->Begin(TEXT("os_soldiers"),{TEXT("Ha! That's the only")});ShotAt=In+1.5f;}
        if(Phase==1&&Story->Speaker==TEXT("eliab")&&Eliab.Doing==TEXT("Sit"))Stands(Eliab,Map(1451.6,432.7),Map(1453,418));
        if(Phase==1&&Story->Holding(TEXT("Ha! That's the only")))
        {
            Phase=2;After=0;ShotAt=In+3;Orders(0,{{Map(1445,410),Map(1430,411)},{Map(1429,411.5),Map(1413,424)},{Map(1413,424),Map(1386,433)},{Map(1386,433.5),Map(1362,439)}});
            Orders(1,{{Map(1446,411),Map(1430,411)},{Map(1429,412.8),Map(1413,424)},{Map(1413,425.3),Map(1386,433)},{Map(1386,434.8),Map(1362,439)}});
        }
        if(Phase==2&&(After+=Dt)>6.5f){Phase=3;After=0;Story->Go();}
        if(Phase==3&&bQuiet&&(After+=Dt)>1.2f)Enter(EStage::Leaving);
        break;
    case EStage::Leaving:
        {
            Rounds(Dt,150,false);const FVector D=Here-Yose.Feet();if(D.Size2D()>270)Yose.Go(Here-D.GetSafeNormal2D()*215,110,Dt,20);else{Yose.Act(TEXT("Idle"));Yose.Face(Here,Dt);}
            if(bQuiet&&(After+=Dt)>1.8f)Enter(EStage::Days);
        }
        break;
    case EStage::Days:
        Yose.Face(Here,Dt);
        if(Phase==0&&Near(Ezra.Feet(),420))
        {
            Prompt=TEXT("E   Sit down by him");
            if(H.bUse||(bAuto&&In>2)){Phase=1;Goal.Reset();Me->bSeated=bCrouch=true;Story->Begin(TEXT("os_ezra"),{});ShotAt=In+2.5f;}
        }
        if(Phase==1&&bQuiet&&(After+=Dt)>2)Enter(EStage::Done);
        break;
    case EStage::Done:
        Fade=1;
        if(Phase==0&&Dark>.999f)
        {
            Phase=1;In=0;Card=TEXT("Out of Sight");CardLeft=5;
            UE_LOG(LogTemp,Display,TEXT("NIGHT finished: lines %d, clues %d, seen %d times, Ezra %s"),Story->Lines,Story->Journal.Num(),Caught,Story->Is(TEXT("os_ezra_with_yose"))?TEXT("is with Yose"):TEXT("is nowhere"));
        }
        if(Phase==1&&In>5)
        {
            for(FBearer& G:Men)if(G.P.Actor.IsValid())G.P.Actor->Destroy();
            for(FLakePerson* P:{&Hanan,&Ezra,&Yose,&Eliab,&Other})if(P->Actor.IsValid())P->Actor->Destroy();
            if(Folk)Folk->Destroy();
            Me->GetEye()->SetRelativeLocation(FVector(0,0,72));Story->Past.Add(TEXT("Out of Sight"));Story->Words.Reset();
            Place(FVector2D(12,24),Spot(FVector2D(40,14))+FVector(0,0,150));UE_LOG(LogTemp,Display,TEXT("NIGHT the world opens at %.1f,%.1f"),Stands().X,Stands().Y);
            ATownDay* Next=GetWorld()->SpawnActorDeferred<ATownDay>(ATownDay::StaticClass(),FTransform::Identity);Next->Story=Story;Next->bAfter=true;Next->FinishSpawning(FTransform::Identity);Destroy();return;
        }
        break;
    }
}

// ---- the search ----
void AOutOfSight::Rounds(float Dt,float Speed,bool bLoops)
{
    const FVector Here=Me->GetActorLocation();
    for(FBearer& G:Men)
    {
        if(!G.P.Shown()||!G.Stops.Num())continue;
        const bool bHunts=Stage==EStage::Lanes||Stage==EStage::Road;
        if(bHunts&&Sees(G.P.Feet()+FVector(0,0,160),G.P.Yaw(),Here,Far,42)>0)G.Wary=1.6f;
        if((G.Wary-=Dt)>0){G.P.Act(TEXT("Idle"));G.P.Face(Here,Dt);G.P.Bound=FVector2D(1e9,1e9);continue;}
        const FStop& S=G.Stops[G.At];
        if(!G.bThere){G.bThere=G.P.Travel(*this,Paths,S.At,Speed,Dt);if(G.bThere)G.Rest=0;continue;}
        G.P.Face(FVector(Town(S.Looks),0),Dt);G.Rest+=Dt;
        // His fist on the door.
        if(bLoops&&!G.bBangs&&G.Rest>1.2f){G.bBangs=true;G.P.Act(TEXT("Idle"));G.P.Act(TEXT("Punch"),false);}
        if(G.Rest>2.4f)G.P.Act(TEXT("Idle"));
        if(G.Rest>(bLoops?6.f:0.f)&&(bLoops||G.At+1<G.Stops.Num())){G.At=(G.At+1)%G.Stops.Num();G.bThere=G.bBangs=false;G.Rest=0;}
    }
}
float AOutOfSight::Watched(const FVector& Man,float Range) const
{
    float Most=0;for(const FBearer& G:Men)if(G.P.Shown())Most=FMath::Max(Most,Sees(G.P.Feet()+FVector(0,0,160),G.P.Yaw(),Man,Range,42));
    return Most;
}
bool AOutOfSight::Spotted(float Dt)
{
    const float Eyes=Watched(Me->GetActorLocation(),Far);Seen=FMath::Clamp(Seen+(Eyes>0?Eyes*1.3f:-.35f)*Dt,0.f,1.f);
    GaugeName=TEXT("Seen");Gauge=Seen;return Seen>=1;
}
void AOutOfSight::Lights()
{
    const FVector From=Me->GetEye()->GetComponentLocation();const auto Dance=[this](int32 I){return 1+.09f*FMath::Sin(Clock*(11.3f+I))+.06f*FMath::Sin(Clock*23.1f+I*2);};
    int32 Close=-1;float Best=1e9;
    for(int32 I=0;I<5;++I)
    {
        const bool bLit=Men[I].P.Shown()&&Men[I].Torch.IsValid();Torches[I]->SetVisibility(bLit);Burning[I]->SetVisibility(bLit);if(!bLit)continue;
        // Upright, however his arm swings, and leaning out away from his face.
        Men[I].Torch->SetWorldRotation(FRotator(-12,Men[I].P.Yaw(),27));const FVector Tip=Men[I].Torch->GetComponentTransform().TransformPosition(FVector(0,0,64));
        Torches[I]->SetWorldLocation(Tip+FRotator(0,Men[I].P.Yaw(),0).RotateVector(FVector(22,16,30)));Torches[I]->SetIntensity(15*Dance(I));Burning[I]->SetWorldLocationAndRotation(Tip+FVector(0,0,9),(From-Tip).Rotation());
        if(const float D=FVector::Dist(Tip,From);D<Best){Best=D;Close=I;}
    }
    if(Close!=Nearest){for(int32 I=0;I<5;++I)Torches[I]->SetCastShadows(I==Close);Nearest=Close;}
    for(int32 I=0;I<Lamps.Num();++I){Lamps[I]->SetIntensity(Burn[I]*Dance(I+7));Flames[I]->SetWorldRotation((From-Flames[I]->GetComponentLocation()).Rotation());}
}

// ---- the test's own player ----
AOutOfSight::FHands AOutOfSight::Auto(float Dt)
{
    FHands H;AController* C=Me->GetController();if(!C||!bSet)return H;
    const bool bBeat=int32(In*5)!=int32((In-Dt)*5);const FVector Here=Me->GetActorLocation();
    static const bool bBrief=Given(TEXT("LakeBrief")),bReckless=Given(TEXT("LakeReckless")),bDawdle=Given(TEXT("LakeDawdle"));static const int32 Which=FCString::Atoi(*Plan(TEXT("LakePick="),TEXT("0")));static const FString Street=Plan(TEXT("LakeStreet="),TEXT("lanes"));
    if(Story->Choices.Num()&&bBeat&&int32(In*5)%(bPictures?8:2)==0)H.Pick=bBrief?Story->Choices.Num()-1:FMath::Min(Which,Story->Choices.Num()-1);
    const auto Wary=[&](FVector2D To)
    {
        if(bReckless&&!Caught){Drive(To);return;}
        // Waits in cover while anyone would see the next few steps.
        Drive(To,[&](const FVector& Way,const FVector&){if(Watched(Here,Far)>0)return false;for(const float D:{200.f,450.f,700.f})if(Watched(Here+Way*D,Far+150)>0)return true;return false;});
    };
    switch(Stage)
    {
    case EStage::House:Gaze=Story->Speaker==TEXT("ezra")?(bCarry?Here+Me->GetControlRotation().Vector()*200:Ezra.Actor->GetActorLocation()+FVector(0,0,20)):Hanan.Feet()+FVector(0,0,145);break;
    case EStage::Lanes:
        {
            if(bDawdle&&!Caught){Drive({-21.2,13.6});Gaze=Spot(OutGate)+FVector(0,0,120);break;}
            static const TArray<FVector2D> Shore={{-10.5,14},{-10.5,-6},{8,-13},{14,-18.5},{48,-18},{60,-16},{80,-14},{104,-10}},Lanes={{14.5,20},{14.5,10},{48,9.5},{54.2,14},{78,13.4},{92,14.5}};
            const TArray<FVector2D>& Way=Street==TEXT("shore")?Shore:Lanes;static int32 Next=0,Tries=-1;static bool bGoes=false;
            if(Tries!=Caught){Tries=Caught;Next=0;bGoes=false;while(Next<Way.Num()&&Way[Next].X<Stands().X-1)++Next;}
            if(Next<Way.Num()&&Gap(Way[Next])<1.4f)++Next;
            // In the mouth of the lane, until the one in the street has turned his back to go to the far door.
            const FBearer& G=Men[2];bGoes|=bHalf||Street==TEXT("shore")||(bReckless&&!Caught)||(In>8&&G.At==0&&!G.bThere);if(!bGoes){Drive({-10.6,15.2});if(Gap({-10.6,15.2})<1)Gaze=Spot({4,21})+FVector(0,0,130);break;}
            // And in the alley, until the next one has gone down towards the water.
            const FBearer& Q=Men[3];if(&Way==&Lanes&&Next==4&&Gap(Nook)<9&&!(Q.At==3||(Q.At==2&&Q.bThere))){Drive(Nook);break;}
            Wary(Next<Way.Num()?Way[Next]:RoadOut);
        }
        break;
    case EStage::Road:if(bDawdle&&Caught<2){Gaze=Men[0].P.Feet()+FVector(0,0,150);break;}Drive(Map(1448.3,430.6));break;
    case EStage::Camp:
        if(Phase==1){Drive(Map(1448.3,430.9));if(Gap(Map(1447.2,432.2))<2.6f){H.bHold=true;Gaze=Spot(Map(1447.2,432.2));}}
        else{if(Gap(Map(1449.4,432))>8)Drive(Map(1448.3,430.6));Gaze=Story->Speaker==TEXT("eliab")?Eliab.Feet()+FVector(0,0,115):Yose.Feet()+FVector(0,0,150);}
        break;
    case EStage::Torches:Gaze=Phase==2&&After>1.5f?Men[0].P.Feet()+FVector(0,0,120):Story->Speaker==TEXT("eliab")?Eliab.Feet()+FVector(0,0,150):Story->Speaker==TEXT("yose")?Yose.Feet()+FVector(0,0,150):Men[0].P.Feet()+FVector(0,0,130);break;
    case EStage::Leaving:Gaze=Yose.Feet()+FVector(0,0,150);break;
    case EStage::Days:if(Phase==0)Drive(Map(1449.9,430.6));Gaze=Phase?Ezra.Feet()+FVector(0,0,112):Gaze;break;
    default:break;
    }
    if(!Gaze.IsZero()){FRotator To=(Gaze-Me->GetEye()->GetComponentLocation()).Rotation();To.Pitch=FMath::Clamp(To.Pitch,-52.f,45.f);C->SetControlRotation(FMath::RInterpTo(C->GetControlRotation(),To,Dt,5));}
    if(In>240||Caught>9){UE_LOG(LogTemp,Error,TEXT("NIGHT stuck in %s at %.1f,%.1f, seen %d times"),StageName[int32(Stage)],Stands().X,Stands().Y,Caught);FPlatformMisc::RequestExit(false);In=-1e6;Caught=-1000;}
    return H;
}
void AOutOfSight::Tick(float Dt)
{
    Super::Tick(Dt);
    if(!Me||!Burning.Num())return;
    Dt=FMath::Min(Dt,.1f);Clock+=Dt;In+=Dt;CardLeft-=Dt;HintLeft-=Dt;Timing();Fade=0;
    const FHands H=Read(Dt);
    if(H.Pick>=0&&bSet)Story->Pick(H.Pick);
    if(bSet&&Dark<.6f)Story->Tick(Dt,H.bNext);
    Play(H,Dt);
    if(!IsValid(this)||IsActorBeingDestroyed())return;
    if(Folk)Folk->Hour=FMath::Fmod(Folk->Hour+Dt*ATownsfolk::Pace,24.f);
    if(bCarry&&bSet){const FRotator Yaw(0,Me->GetControlRotation().Yaw,0);Ezra.Lie(Me->GetActorLocation()+Yaw.RotateVector({78,0,28}),Yaw.RotateVector({0,1,.12}),FVector(0,0,1));}
    Low=FMath::FInterpTo(Low,bCrouch?1.f:0.f,Dt,3);Me->GetEye()->SetRelativeLocation(FVector(0,0,72-62*Low));
    Lights();Shine(Dt);
    if(HintLeft>0&&Story->Choices.Num()==0)Prompt=Prompt.IsEmpty()?Hint:Hint+TEXT("          ")+Prompt;
    Dark=FMath::FInterpConstantTo(Dark,Fade,Dt,.9f);
    if(ShotAt>0&&In>ShotAt&&bSet){ShotAt=-1;Shot(StageName[int32(Stage)]);}
}
