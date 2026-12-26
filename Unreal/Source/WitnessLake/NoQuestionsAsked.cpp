#include "NoQuestionsAsked.h"
#include "Townsfolk.h"
#include "LakeRegion.h"
#include "LakeStory.h"
#include "Camera/CameraComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/DynamicMeshComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Misc/CommandLine.h"
#include "EngineUtils.h"

namespace
{
    // Map metres: x east, y south. The lamp on the Hippos jetty is the first light, and the buyer's lamp in the cove is the second.
    const FVector2D PushedOff(1676,558),Drawn(1673.4,549.4),Jetty(1877,2037.6),CoveLands(1903.8,2078),BuyerLamp(1915.9,2078.2),CrossFrom(1775,2005);
    const FVector Bench(-165,0,30);
    const TCHAR* StageName[]={TEXT("Out"),TEXT("Cross"),TEXT("Cove"),TEXT("Home"),TEXT("Done")};
    constexpr float Stool=43,Hears=62,Sees3=30,Quiet=205;      // how far a man comes down to sit; how near the jetty the oars are heard and the boat is seen, in metres; and how fast is too loud
    const FLakeMood Moonless=LakeMood(24,12,6,.13f,.9f,-1.75f,1,0,.06f,0),Dawn=LakeMood(4,172,6,.10f,1.4f,-.9f,.35f,0,.04f,0);
    FString Plan(const TCHAR* Name,const TCHAR* Usual){FString V=Usual;FParse::Value(FCommandLine::Get(),Name,V);return V;}
    UStaticMeshComponent* Put3(AActor* On,USceneComponent* To,const TCHAR* Name,const FTransform& At)
    {
        UStaticMeshComponent* C=NewObject<UStaticMeshComponent>(On);C->SetMobility(EComponentMobility::Movable);C->SetStaticMesh(LakeKit(Name));C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        C->SetupAttachment(To);C->SetRelativeTransform(At);C->RegisterComponent();return C;
    }
}

// ---- the landing ----
void FReedLanding::Make(AActor* On,const ALakeMission& Of,bool bMen)
{
    const auto At=[&Of](double X,double Y){return Of.Ground(FVector2D(X,Y)*100);};
    const auto Root=[On](const FVector& To,float Yaw){USceneComponent* R=NewObject<USceneComponent>(On);R->SetMobility(EComponentMobility::Movable);R->SetupAttachment(On->GetRootComponent());R->SetWorldLocationAndRotation(To,FRotator(0,Yaw,0));R->RegisterComponent();return R;};
    UInstancedStaticMeshComponent* Bed=NewObject<UInstancedStaticMeshComponent>(On);Bed->SetStaticMesh(LakeKit(TEXT("Reeds")));Bed->SetCollisionEnabled(ECollisionEnabled::NoCollision);Bed->SetupAttachment(On->GetRootComponent());Bed->RegisterComponent();
    FRandomStream R(31);
    for(int32 I=0;I<420&&Bed->GetInstanceCount()<120;++I)
    {
        const double X=R.FRandRange(1650,1698),Y=R.FRandRange(526,568);
        // The lane the boat uses, and the trodden place where they stand.
        if((FMath::Abs(X-1675)<4.2&&Y>543)||FVector2D::Distance({X,Y},{1671,541})<6.5||(X<1674&&X>1666&&Y<541))continue;
        const FVector G=At(X,Y);if(G.Z<-75||G.Z>38)continue;
        Bed->AddInstance(FTransform(FRotator(0,R.FRandRange(0,360),0),G-FVector(0,0,8),FVector(R.FRandRange(.9f,1.5f))),true);
    }
    if(!bMen)return;
    // Drawn up on the mud.
    USceneComponent* B=Root(FVector(Drawn*100,FMath::Max(24.,At(Drawn.X,Drawn.Y).Z+22)),-88);Boat=B;Put3(On,B,TEXT("FlatBoat"),FTransform::Identity);
    for(int32 I=0;I<2;++I)Put3(On,B,TEXT("Oar"),FTransform(FRotator(0,2-4*I,0),FVector(-20,I?34:-34,34),FVector(.8f)));
    Put3(On,B,TEXT("Sacks"),FTransform(FRotator(0,20,0),FVector(110,0,-14),FVector(.55f)));
    constexpr float Tall=.92f;USceneComponent* M=Root(At(1667.4,541.6),-35);Mule=M;
    const auto Limb=[&](const TCHAR* Name,USceneComponent* To,const FVector& P){return Put3(On,To,Name,FTransform(FRotator::ZeroRotator,P*Tall,FVector(To==M?Tall:1)));};
    Limb(TEXT("DonkeyBody"),M,FVector::ZeroVector);Limb(TEXT("DonkeyNeck"),M,{52,0,118})->SetRelativeRotation(FRotator(-26,8,0));Limb(TEXT("DonkeyTail"),M,{-86,0,112});
    for(int32 I=0;I<4;++I)
    {
        const bool bFront=I<2;const float S=I%2?1:-1;UStaticMeshComponent* Leg=Limb(bFront?TEXT("DonkeyArm"):TEXT("DonkeyThigh"),M,bFront?FVector(44,S*15,87):FVector(-58,S*15,98));
        Put3(On,Leg,bFront?TEXT("DonkeyShin"):TEXT("DonkeyHock"),FTransform(bFront?FVector(1.4,0,-42):FVector(-10.5,0,-45.5)));
    }
    Load=Put3(On,M,TEXT("DonkeyLoad"),FTransform(FRotator::ZeroRotator,FVector::ZeroVector,FVector(Tall)));
    // The lamp stands shut to the lake.
    const FVector Lit=At(1671.2,542.5);USceneComponent* L=Root(Lit,-70);Light=L;Put3(On,L,TEXT("ShutterLamp"),FTransform::Identity);
    UPointLightComponent* C=NewObject<UPointLightComponent>(On);C->SetMobility(EComponentMobility::Movable);C->SetupAttachment(L);C->SetRelativeLocation({52,0,62});C->SetIntensityUnits(ELightUnits::Candelas);C->SetIntensity(3.4f);
    C->SetAttenuationRadius(1100);C->SetSourceRadius(3);C->SetLightColor(FColor(255,150,76));C->RegisterComponent();
    const TCHAR *Bodies[]={TEXT("Clerk"),TEXT("Cook"),TEXT("Salter")},*Cloths[]={TEXT("Pallu"),TEXT("Avner"),TEXT("Rebel")};
    const FVector Feet[]={At(1674.9,545.0),At(1668.6,543.0),At(1670.7,545.4)};const float Yaws[]={-120,-150,60};
    for(int32 I=0;I<3;++I)
    {
        TArray<const TCHAR*> More{TEXT("Sit")};if(!I)More.Add(TEXT("Row"));
        if(Crew[I].Make(On->GetWorld(),Bodies[I],Cloths[I],false,More))Crew[I].Stand(Feet[I],Yaws[I]);
    }
}
void FReedLanding::Show(bool bOn,bool bBoat)
{
    for(FLakePerson& P:Crew)P.Hide(!bOn);
    for(USceneComponent* C:{Mule.Get(),Light.Get()})if(C)C->SetVisibility(bOn,true);if(Boat.IsValid())Boat->SetVisibility(bOn&&bBoat,true);
}
void FReedLanding::Leave(){for(FLakePerson& P:Crew)if(P.Actor.IsValid())P.Actor->Destroy();}

// ---- setting the scenes ----
UPointLightComponent* ANoQuestionsAsked::Lantern(USceneComponent* To,const FVector& At,float Candelas,float Reach,float Glow)
{
    UPointLightComponent* L=NewObject<UPointLightComponent>(this);L->SetMobility(EComponentMobility::Movable);L->SetupAttachment(To);L->SetWorldLocation(At);L->SetIntensityUnits(ELightUnits::Candelas);L->SetIntensity(Candelas);
    L->SetAttenuationRadius(Reach);L->SetSourceRadius(3);L->SetLightColor(FColor(255,150,76));L->RegisterComponent();Lamps.Add(L);Burn.Add(Candelas);if(Glow>0)Card3(TEXT("M_Glow"),Glow,RootComponent,At);return L;
}
void ANoQuestionsAsked::Sits(FLakePerson& P,FVector2D At,FVector2D Faces){P.Act(TEXT("Sit"));P.Stand(On(At)-FVector(0,0,Stool),Toward(At,Faces));}
void ANoQuestionsAsked::BeginPlay()
{
    Super::BeginPlay();
    if(!SetUp()){Destroy();return;}
    MakeNight();Moon->SetAtmosphereSunDiskColorScale(FLinearColor::Black);Moon->SetSpecularScale(0);
    MakeWater();Reeds.Make(this,*this);
    Hull=NewObject<USceneComponent>(this);Hull->SetMobility(EComponentMobility::Movable);Hull->SetupAttachment(RootComponent);Hull->RegisterComponent();Ship.Root=Hull;Ship.Size=.8f;
    Piece(TEXT("FlatBoat"),Hull,FTransform::Identity);Piece(TEXT("Sacks"),Hull,FTransform(FRotator(0,20,0),FVector(112,6,-14),FVector(.5f)));Piece(TEXT("Amphora"),Hull,FTransform(FRotator(0,80,86),FVector(108,-44,2),FVector(.7f)));
    for(int32 I=0;I<3;++I){Oars.Add(Piece(I<2?TEXT("Oar"):TEXT("Sweep"),Hull,FTransform::Identity));Piece(TEXT("OarRag"),Oars[I],FTransform::Identity);}

    // The cove: rocks on either side, so the lamp shows only to the water.
    Beach=NewObject<USceneComponent>(this);Beach->SetMobility(EComponentMobility::Movable);Beach->SetupAttachment(RootComponent);Beach->RegisterComponent();
    const struct{double X,Y;float Size,Yaw;int32 Kind;} Rocks[]={{1911.6,2070.6,2.1f,20,0},{1915.2,2069.4,2.6f,140,1},{1919.4,2070.8,2.9f,250,0},{1922.2,2075.2,2.4f,60,1},{1922.6,2081,2.7f,190,0},{1918.6,2085.6,2.8f,310,1},{1913.4,2086.8,2.3f,95,0},{1909.4,2087.6,1.6f,15,1},{1908.8,2069.8,1.3f,200,1}};
    for(const auto& Q:Rocks)Piece(Q.Kind?TEXT("Boulder1"):TEXT("Boulder0"),Beach,FTransform(FRotator(0,Q.Yaw,0),On({Q.X,Q.Y})-FVector(0,0,12*Q.Size),FVector(Q.Size)));
    const FVector Top=On(BuyerLamp);Piece(TEXT("Stool"),Beach,FTransform(Top));Piece(TEXT("ShutterLamp"),Beach,FTransform(FRotator(0,180,0),Top+FVector(14,0,45)));Piece(TEXT("Stool"),Beach,FTransform(On({1917.5,2079.2})));
    Read3=Piece(TEXT("Tablet"),Beach,FTransform(FRotator(-62,0,0),Top+FVector(-13,0,54)));Read3->SetVisibility(false);
    Lantern(RootComponent,Top+FVector(-46,0,112),6,1500,0);Second=Card3(TEXT("M_Glow"),34,RootComponent,Top+FVector(2,0,59));
    // Hippos: the lamp at the end of its jetty, and windows on the ridge above.
    const FVector Post(Jetty*100,250);Piece(TEXT("Lamp"),RootComponent,FTransform(FRotator::ZeroRotator,Post,FVector(1.6f)));Lantern(RootComponent,Post+FVector(0,0,22),22,2600,0);First=Card3(TEXT("M_Glow"),150,RootComponent,Post+FVector(0,0,22));
    for(const FVector& W:{FVector(1896,1989,4),FVector(1896,2004,3.4),FVector(1899,1975,4.2),FVector(2061,1997,57),FVector(2072,1981,58),FVector(2074,1941,57.6),FVector(2079,1958,58.4),FVector(2083,1984,57.2),FVector(2096,1946,58),FVector(2103,1990,58.6),FVector(2111,2011,57),FVector(2114,1968,59)})Card3(TEXT("M_Glow"),W.Z>20?150:80,RootComponent,W*100);

    Gidon.Make(GetWorld(),TEXT("Salter"),TEXT("Gidon"),false,{TEXT("Sit")});Zimri.Make(GetWorld(),TEXT("Cook"),TEXT("Zimri"));Slave.Make(GetWorld(),TEXT("Clerk"),TEXT("Slave"),false,{TEXT("Sit")});
    if(UStaticMeshComponent* Box=Slave.Wear(TEXT("MoneyBox"),TEXT("pelvis"),{0,39,10})){Box->SetRelativeScale3D(FVector(1.1f));Box->AddLocalRotation(FRotator(0,180,0));}
    USceneComponent* Sight=Me->GetEye();
    Tablet=Piece(TEXT("Tablet"),Sight,FTransform(FRotator(-18,186,0),FVector(44,3,-15)));Coins=Piece(TEXT("Purse"),Sight,FTransform(FRotator(0,40,0),FVector(56,13,-25)));
    for(UStaticMeshComponent* C:{Tablet.Get(),Coins.Get()}){C->SetVisibility(false);C->SetCastShadow(false);}
    if(bAuto)Story->Pace=bPictures?2.6f:9;
    Dark=1;Enter(EStage::Out);
}
void ANoQuestionsAsked::Ashore(FVector2D At,const FVector& LookAt)
{
    bAboard=false;Me->SetActorEnableCollision(true);Me->GetCharacterMovement()->SetMovementMode(MOVE_Walking);Me->bSeated=true;
    const FVector To=On(At)+FVector(0,0,95);Me->TeleportTo(To,FRotator::ZeroRotator,false,true);Me->GetCharacterMovement()->StopMovementImmediately();
    if(AController* C=Me->GetController())C->SetControlRotation((LookAt-To-FVector(0,0,72)).Rotation());
}
void ANoQuestionsAsked::Moored(bool bBack)
{
    // It would hide the second light.
    if(!Boats)
        for(TActorIterator<AActor> It(GetWorld());It&&!Boats;++It)
        {
            TInlineComponentArray<UInstancedStaticMeshComponent*> All(*It);
            for(UInstancedStaticMeshComponent* C:All)if(C->GetStaticMesh()==LakeKit(TEXT("BoatSail")))
                for(int32 I=0;I<C->GetInstanceCount();++I)if(FTransform T;C->GetInstanceTransform(I,T,true)&&FVector::Dist2D(T.GetLocation(),FVector(185000,206000,0))<1500){Boats=C;Which=I;Berth=T;}
        }
    if(!Boats){UE_LOG(LogTemp,Error,TEXT("NIGHT found no boat off the cove"));return;}
    FTransform To=Berth;if(!bBack)To.AddToTranslation(FVector(0,0,-6000));Boats->UpdateInstanceTransform(Which,To,true,true,true);
}
void ANoQuestionsAsked::Arrange()
{
    Ship.Speed=Ship.Spin=Heard=Loud=0;Leg=0;bHushed=bSaid=false;Gauge=0;
    const bool bRows=Stage==EStage::Out||Stage==EStage::Cross;const auto Lies=[this](FVector2D At,float Yaw){Ship.Pos=FVector(At*100,0);Ship.Head=LastHead=Yaw;};
    Reeds.Show(Stage==EStage::Out||Stage==EStage::Home,false);if(Reeds.Load.IsValid())Reeds.Load->SetVisibility(Stage==EStage::Home);
    Gidon.Hide(false);Reeds.Crew[0].Hide(false);Zimri.Hide(Stage!=EStage::Cove);Slave.Hide(Stage!=EStage::Cove);Beach->SetVisibility(Stage==EStage::Cross||Stage==EStage::Cove,true);Read3->SetVisibility(false);
    if(Stage==EStage::Cross||Stage==EStage::Home)Moored(Stage==EStage::Home);
    if(bRows)
    {
        Now=Want=Moonless;Lies(Stage==EStage::Out?PushedOff:CrossFrom,Stage==EStage::Out?96:23);bAboard=true;Me->bSeated=true;Me->SetActorEnableCollision(false);Me->GetCharacterMovement()->DisableMovement();
        if(AController* C=Me->GetController())C->SetControlRotation(FRotator(-4,Ship.Head,0));
        Gidon.Act(TEXT("Sit"));Reeds.Crew[0].Act(TEXT("Row"));if(Reeds.Crew[0].Body.IsValid())Reeds.Crew[0].Body->SetPlayRate(0);
    }
    else if(Stage==EStage::Cove)
    {
        Now=Want=Moonless;Lies(CoveLands,0);Reeds.Crew[0].Act(TEXT("Sit"));const FVector2D Mine(1913.5,2077.5),Buyer(1916.3,2076.9);
        Zimri.Stand(On(Buyer),Toward(Buyer,Mine));Sits(Slave,{1917.5,2079.2},Mine);Gidon.Act(TEXT("Idle"));Gidon.Stand(On({1914.1,2079.5}),Toward({1914.1,2079.5},Buyer));
        Ashore(Mine,On(Buyer)+FVector(0,0,135));Tablet->SetVisibility(true);Story->Begin(TEXT("nq_buyer"),{TEXT("Where did you get this"),TEXT("The lake takes its share")});
    }
    else if(Stage==EStage::Home)
    {
        Now=Want=Dawn;Lies({1675,552.6},-88);const FVector2D Mine(1674.2,542.7),Waits=Meeting();
        Gidon.Act(TEXT("Idle"));Gidon.Stand(On(Waits),Toward(Waits,Mine));Reeds.Crew[0].Act(TEXT("Idle"));Reeds.Crew[0].Stand(On({1674.9,546.6}),Toward({1674.9,546.6},{1670,544}));
        Ashore(Mine,On(Waits)+FVector(0,0,140));Story->Begin(TEXT("nq_home"),{});
    }
}

// ---- the order of things ----
void ANoQuestionsAsked::Enter(EStage To)
{
    Report(StageName[int32(Stage)]);Stage=To;In=After=0;Phase=0;Bar=-1;Meter=0;Prompt.Reset();bSet=false;ShotAt=2.2f;
    switch(To)
    {
    case EStage::Out:Goal=TEXT("Row out of the reeds, onto the lake");ShotAt=8;break;
    case EStage::Cross:Goal=TEXT("Row past the harbor, to the second light");if(!Fails){Card=TEXT("Past midnight");CardLeft=3;}ShotAt=18;break;
    case EStage::Cove:Goal.Reset();break;
    case EStage::Home:Goal.Reset();Card=TEXT("Before dawn");CardLeft=3;ShotAt=4;break;
    case EStage::Done:Goal.Reset();bSet=true;ShotAt=-1;break;
    }
    if(!Story->Words.IsEmpty())Story->Words.Reset();
    UE_LOG(LogTemp,Display,TEXT("NIGHT enters %s"),StageName[int32(To)]);
}
void ANoQuestionsAsked::Caught(const TCHAR* Why)
{
    ++Fails;UE_LOG(LogTemp,Display,TEXT("NIGHT the harbor wakes: %s, %.0f m from the jetty at %.0f cm/s"),Why,Off(Jetty),Ship.Speed);
    Enter(EStage::Cross);Card=FString(Why)+TEXT(" Gidon takes her out, and in again.");CardLeft=4;
}
void ANoQuestionsAsked::Play(const FHands& H,float Dt)
{
    Prompt.Reset();
    if(!bSet){Fade=1;if(Dark<.999f)return;bSet=true;In=0;Arrange();Fade=0;}
    const bool bQuiet=Story->bOver&&!Story->Choices.Num();
    switch(Stage)
    {
    case EStage::Out:
        if(In<14)Prompt=TEXT("W   Pull     A D   Steer");
        if(!bSaid&&In>7){bSaid=true;Story->Bark(TEXT("pallu"),TEXT("\"No moon, no patrol. Herod's men don't like rowing blind.\""));}
        if(Off(PushedOff)>62&&In>12)Enter(EStage::Cross);
        break;
    case EStage::Cross:
        {
            const float Far=Off(Jetty);
            if(!bSaid&&In>3){bSaid=true;Story->Bark(TEXT("pallu"),TEXT("\"Hippos lights. Steer for the second one, not the first.\""));}
            // Oars pulled hard are heard from the jetty, and a boat that comes too near is seen.
            Loud=FMath::FInterpTo(Loud,FMath::Clamp(FMath::Abs(Ship.Speed)/300+(FMath::Abs(H.Turn)>.5f?.05f:0),0.f,1.f),Dt,3);
            const bool bNear=Far<Hears;if(bNear&&!bHushed){bHushed=true;ShotAt=In+5;Story->Bark(TEXT("gidon"),TEXT("\"Quiet. Sound carries on still water.\""));}
            Heard=FMath::Clamp(Heard+(bNear&&FMath::Abs(Ship.Speed)>Quiet?Dt/3.2f*(1+(Hears-Far)/Hears):-Dt*.25f),0.f,1.f);
            GaugeName=TEXT("Heard");Gauge=bNear||Heard>0?FMath::Max(Heard,.01f):0;if(bNear)Prompt=Heard>.05f?TEXT("Let go of W, and glide"):TEXT("Short pulls, close to the harbor");
            if(Far<Sees3){Caught(TEXT("They saw the boat from the jetty."));break;}
            if(Heard>=1){Caught(TEXT("They heard the oars from the jetty."));break;}
            if(Off(CoveLands)<9){Gauge=0;Enter(EStage::Cove);}
        }
        break;
    case EStage::Cove:
        // He reads it by the lamp for a long time, and says nothing of what it says.
        if(Story->Holding(TEXT("Where did you get this"))){After+=Dt;if(After>1)Tablet->SetVisibility(false),Read3->SetVisibility(true);if(After>(bAuto&&!bPictures?1.6f:5.5f)){After=0;Story->Go();}}
        if(Story->Holding(TEXT("The lake takes its share"))){After+=Dt;Coins->SetVisibility(true);if(Phase==0){Phase=1;ShotAt=In+1;}if(After>(bAuto&&!bPictures?.6f:2.2f)){After=0;Story->Go();}}
        if(In>2&&bQuiet&&Story->Held.IsEmpty()&&(After+=Dt)>2){Coins->SetVisibility(false);Enter(EStage::Home);}
        break;
    case EStage::Home:
        if(In>2&&bQuiet&&(After+=Dt)>2)Enter(EStage::Done);
        break;
    case EStage::Done:
        Fade=1;
        if(Phase==0&&Dark>.999f)
        {
            Phase=1;In=0;Card=TEXT("No Questions Asked");CardLeft=5;
            UE_LOG(LogTemp,Display,TEXT("NIGHT finished: lines %d, clues %d, chose %s, told the buyer %d, caught %d"),Story->Lines,Story->Journal.Num(),*Story->Text(TEXT("nq_choice")),Story->Is(TEXT("nq_told_buyer"))?1:0,Fails);
        }
        if(Phase==1&&In>5)
        {
            Reeds.Leave();for(FLakePerson* P:{&Gidon,&Zimri,&Slave})if(P->Actor.IsValid())P->Actor->Destroy();
            Tablet->DestroyComponent();Coins->DestroyComponent();Story->Past.Add(TEXT("No Questions Asked"));Story->Words.Reset();
            Me->bSeated=false;Me->SetActorEnableCollision(true);Me->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
            Place(FVector2D(12,24),Spot(FVector2D(40,14))+FVector(0,0,150));UE_LOG(LogTemp,Display,TEXT("NIGHT the world opens at %.1f,%.1f"),Metres(Me->GetActorLocation()).X,Metres(Me->GetActorLocation()).Y);
            ATownDay* Next=GetWorld()->SpawnActorDeferred<ATownDay>(ATownDay::StaticClass(),FTransform::Identity);Next->Story=Story;Next->bAfter=true;Next->FinishSpawning(FTransform::Identity);Destroy();return;
        }
        break;
    }
}

// ---- the boat ----
void ANoQuestionsAsked::Row(const FHands& H,float Dt)
{
    const bool bRows=bAboard&&bSet&&Dark<.9f;const float Pull=bRows?H.Pull:0,Turn=bRows?H.Turn:0;
    Ship.Speed+=(Pull*126-Ship.Speed*(Pull?.42f:.20f))*Dt;Ship.Spin=FMath::FInterpTo(Ship.Spin,Turn*24,Dt,2.2f);Ship.Head+=Ship.Spin*Dt;
    if(bAboard)
    {
        const FVector To=Ship.Pos+Ship.Way()*Ship.Speed*Dt,Bow=To+Ship.Way()*(Ship.Speed>=0?345:-345);FHitResult Hit;FCollisionQueryParams Skip;Skip.AddIgnoredActor(Me);
        if(GetWorld()->LineTraceSingleByChannel(Hit,Bow+FVector(0,0,220),Bow-FVector(0,0,900),ECC_Pawn,Skip)&&Hit.ImpactPoint.Z>-24)Ship.Speed*=-.25f;else Ship.Pos=To;
    }
    const float Power=FMath::Clamp(FMath::Abs(Pull)+FMath::Abs(Turn)*.5f,0.f,1.f);Stroke+=Dt*(Pull<0?-2.6f:2.6f)*Power;
    for(int32 I=0;I<2;++I)
    {
        const float Hand=I?1:-1,Dip=9+Power*7*FMath::Cos(Stroke),Swung=-Power*20*FMath::Sin(Stroke);
        if(bAboard)Oars[I]->SetRelativeLocationAndRotation(FVector(-118,Hand*76,56),FRotator(-Dip,Hand*(90-Swung),0));
        else Oars[I]->SetRelativeLocationAndRotation(FVector(-60,Hand*30,34),FRotator(0,2*Hand,0));
        Oars[I]->SetRelativeScale3D(FVector(.8f));
    }
    // Pallu's hands were posed on the long oar as it moves here, so the two keep one time (villager_act1.py, Row).
    if(bAboard)
    {
        Oars[2]->SetRelativeLocationAndRotation(FVector(1,88,48),FRotator(-(9.5f+4.5f*FMath::Cos(Stroke)),90+7*FMath::Sin(Stroke),0));
        if(USkeletalMeshComponent* Body=Reeds.Crew[0].Body.Get())Body->SetPosition(2.4f*FMath::Frac(Stroke/(2*PI)+100),false);
    }
    else Oars[2]->SetRelativeLocationAndRotation(FVector(-30,48,44),FRotator(0,2,0));
    Float(Ship,Dt);
}
void ANoQuestionsAsked::Seat()
{
    const FTransform B=Ship.At();const FQuat Lean=FRotator(Ship.Pitch,Ship.Head,Ship.Roll).Quaternion()*FRotator(0,Ship.Head,0).Quaternion().Inverse();
    if(bSet&&(bAboard||Stage==EStage::Cove))Reeds.Crew[0].Stand(B.TransformPosition({35,-46,26.5-Stool}),Ship.Head+180,Lean);
    if(!bAboard||!bSet)return;
    const float Turned=FMath::FindDeltaAngleDegrees(LastHead,Ship.Head);LastHead=Ship.Head;
    Me->SetActorLocation(B.TransformPosition(Bench));
    if(AController* C=Me->GetController())
    {
        FRotator R=C->GetControlRotation();R.Yaw+=Turned;const float A=FMath::DegreesToRadians(R.Yaw-Ship.Head);R.Roll=.45f*(Ship.Roll*FMath::Cos(A)-Ship.Pitch*FMath::Sin(A));C->SetControlRotation(R);
    }
    // Pallu rows with his back to the bow. Gidon looks out ahead, and turns round to speak.
    GidonYaw=FMath::FInterpTo(GidonYaw,!Story->Words.IsEmpty()&&Story->Speaker==TEXT("gidon")?165:18,GetWorld()->GetDeltaSeconds(),2.5f);
    Gidon.Stand(B.TransformPosition({190,40,26.5-Stool}),Ship.Head+GidonYaw,Lean);
}
void ANoQuestionsAsked::Lights()
{
    const FVector From=Me->GetEye()->GetComponentLocation();
    for(int32 I=0;I<Lamps.Num();++I)Lamps[I]->SetIntensity(Burn[I]*(1+.07f*FMath::Sin(Clock*(11.3f+I))+.05f*FMath::Sin(Clock*23.1f+I)));
    // A small flame carries a long way over dark water.
    First->SetWorldScale3D(FVector(FMath::Clamp(Off(Jetty)/40,1.f,3.f)));Second->SetWorldScale3D(FVector(Stage==EStage::Cross?FMath::Clamp(Off(BuyerLamp)/14,1.f,10.f):1));
    for(UDynamicMeshComponent* C:Cards)C->SetWorldRotation((From-C->GetComponentLocation()).Rotation());
}

// ---- the test's own player ----
ALakeMission::FHands ANoQuestionsAsked::Auto(float Dt)
{
    FHands H;AController* C=Me->GetController();if(!C||!bSet)return H;
    static const FString Steers=Plan(TEXT("LakeSteer="),TEXT("wide")),Tells=Plan(TEXT("LakeSay="),TEXT("lake"));
    if(Story->Choices.Num()&&int32(In*5)!=int32((In-Dt)*5)&&int32(In*5)%(bPictures?8:2)==0)
    {
        H.Pick=0;for(const TCHAR* W:{Tells==TEXT("true")?TEXT("From a rebel"):Tells==TEXT("price")?TEXT("Does it matter"):TEXT("Out of the lake"),TEXT("Name your price"),Tells==TEXT("true")?TEXT("Maybe I will"):Tells==TEXT("price")?TEXT("Nod and"):TEXT("Once was")})
            if(const int32 I=Story->Choices.IndexOfByPredicate([W](const FString& S){return S.Contains(W);});I>=0)H.Pick=I;
        // Both questions first, when there is someone to watch.
        if(bPictures)if(const int32 I=Story->Choices.IndexOfByPredicate([](const FString& S){return S.Contains(TEXT("Who are you"))||S.Contains(TEXT("What will you do"));});I>=0)H.Pick=I;
    }
    if(bAboard)
    {
        const bool bWrong=Stage==EStage::Cross&&!Fails,bClose=bWrong&&Steers==TEXT("loud");
        const FVector2D WideWay[]={{1818,2070},{1850,2096},CoveLands},NearWay[]={{1832,2014},{1832,2062},{1868,2086},CoveLands};
        const FVector2D To=Stage==EStage::Out?FVector2D(1666,640):bWrong&&Steers==TEXT("harbor")?Jetty:bClose?NearWay[FMath::Min(Leg,3)]:WideWay[FMath::Min(Leg,2)];
        if(Stage==EStage::Cross&&Off(To)<9)++Leg;
        const float Turns=FMath::FindDeltaAngleDegrees(Ship.Head,Toward(FVector2D(Ship.Pos)/100,To));H.Turn=FMath::Abs(Turns)>5?FMath::Sign(Turns):0;
        H.Pull=Stage==EStage::Cross&&!bClose&&Off(Jetty)<Hears+12&&Ship.Speed>165?0:1;
        const bool bSpeaks=!Story->Words.IsEmpty();Gaze=Ship.At().TransformPosition(bSpeaks&&Story->Speaker==TEXT("pallu")?FVector(35,-46,96):bSpeaks?FVector(190,40,96):Stage==EStage::Cross?FVector(3000,0,150):FVector(500,0,60));
        if(bPictures&&Stage==EStage::Cross&&In>13&&In<20)Gaze=FVector((Jetty+BuyerLamp)*50,150);
    }
    else Gaze=Stage==EStage::Cove?(Story->Speaker==TEXT("gidon")?Gidon.Feet()+FVector(0,0,140):Read3->IsVisible()&&Story->Words.IsEmpty()&&!Story->Choices.Num()?On(BuyerLamp)+FVector(0,0,95):Zimri.Feet()+FVector(0,0,128)):Gidon.Feet()+FVector(0,0,135);
    if(!Gaze.IsZero()){FRotator To=(Gaze-Me->GetEye()->GetComponentLocation()).Rotation();To.Pitch=FMath::Clamp(To.Pitch,-52.f,45.f);C->SetControlRotation(FMath::RInterpTo(C->GetControlRotation(),To,Dt,4));}
    if(In>240){UE_LOG(LogTemp,Error,TEXT("NIGHT stuck in %s, the boat at %.1f,%.1f heading %.0f, waiting for '%s'"),StageName[int32(Stage)],Ship.Pos.X/100,Ship.Pos.Y/100,Ship.Head,*Story->Held);FPlatformMisc::RequestExit(false);In=-1e6;}
    return H;
}
void ANoQuestionsAsked::Tick(float Dt)
{
    Super::Tick(Dt);
    if(!Me||!Coins)return;
    Dt=FMath::Min(Dt,.1f);Clock+=Dt;In+=Dt;CardLeft-=Dt;Timing();Fade=0;
    const FHands H=Read(Dt);
    if(H.Pick>=0&&bSet)Story->Pick(H.Pick);
    if(bSet&&Dark<.6f)Story->Tick(Dt,H.bNext);
    Play(H,Dt);
    if(!IsValid(this)||IsActorBeingDestroyed())return;
    Row(H,Dt);Seat();Water({&Ship},true);Shine(Dt);Lights();
    Dark=FMath::FInterpConstantTo(Dark,Fade,Dt,.9f);
    if(ShotAt>0&&In>ShotAt&&bSet){ShotAt=-1;Shot(StageName[int32(Stage)]);}
}
