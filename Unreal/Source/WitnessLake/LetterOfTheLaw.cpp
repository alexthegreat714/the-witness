#include "LetterOfTheLaw.h"
#include "Townsfolk.h"
#include "LakeRegion.h"
#include "LakeStory.h"
#include "Camera/CameraComponent.h"
#include "Components/DynamicMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"

namespace
{
    // Town metres. The potter's wheel is under the reed awning by the kilns, and the men come out of the ropemaker's gate.
    const FVector2D WheelAt(107.0,80.3),PotterAt(107.72,80.3),GateOut(59.6,71.5),GateIn(59.4,74.2),Yard(-43.5,39.4),YardGate(-43.4,37.3),BenchAt(-48.75,48.5),Away(92,76.6);
    const FVector2D Blocks[]={{61.0,69.2},{60.8,70.2},{59.8,69.7}};
    const FVector2D SideStreet(70,45);
    const TCHAR* StageName[]={TEXT("Road"),TEXT("Yard"),TEXT("Walk"),TEXT("Ambush"),TEXT("Fight"),TEXT("Hearing"),TEXT("Lost"),TEXT("Done")};
    constexpr float Stool=43;                                   // how far a man comes down to sit
    bool Given(const TCHAR* Name){return FParse::Param(FCommandLine::Get(),Name);}
    FString Plan(const TCHAR* Name,const TCHAR* Usual){FString V=Usual;FParse::Value(FCommandLine::Get(),Name,V);return V;}
}

// ---- setting the scenes ----
FVector2D ALetterOfTheLaw::Stands() const {return Metres(Me->GetActorLocation());}
UStaticMeshComponent* ALetterOfTheLaw::Set(const TCHAR* Name,FVector2D At,FVector2D Faces,bool bSolid,float Up)
{
    UStaticMeshComponent* C=Piece(Name,RootComponent,FTransform(FRotator(0,YawTo(At,Faces),0),Spot(At)+FVector(0,0,Up)));if(bSolid)C->SetCollisionProfileName(TEXT("BlockAll"));Props.Add(C);return C;
}
void ALetterOfTheLaw::Lamp(FVector2D At,float Up,float Candelas)
{
    const FVector To=Spot(At)+FVector(0,0,Up);Set(TEXT("Lamp"),At,At+FVector2D(1,0),false,Up);
    UPointLightComponent* L=NewObject<UPointLightComponent>(this);L->SetMobility(EComponentMobility::Movable);L->SetupAttachment(RootComponent);L->SetWorldLocation(To+FVector(0,0,16));
    L->SetIntensityUnits(ELightUnits::Candelas);L->SetIntensity(Candelas);L->SetAttenuationRadius(1200);L->SetSourceRadius(3);L->SetLightColor(FColor(255,150,76));L->RegisterComponent();
    Lamps.Add(L);Burn.Add(Candelas);Flames.Add(Card3(TEXT("M_Glow"),14,RootComponent,To+FVector(0,0,7)));
}
void ALetterOfTheLaw::Put(FVector2D At,const FVector& LookAt)
{
    const FVector To=Spot(At)+FVector(0,0,95);Me->TeleportTo(To,FRotator::ZeroRotator,false,true);Me->GetCharacterMovement()->StopMovementImmediately();
    if(AController* C=Me->GetController())C->SetControlRotation((LookAt-To-FVector(0,0,72)).Rotation());
}
FVector2D ALetterOfTheLaw::Beside(FVector2D At,float Off,float Turn) const
{
    for(int32 I=0;I<12;++I)
    {
        const float A=FMath::DegreesToRadians(Turn+30*(I%2?-(I+1)/2:I/2));const FVector2D Way(FMath::Cos(A),FMath::Sin(A));
        if(Paths.Open(At+Way*Off)&&Paths.Open(At+Way*Off*.5f))return At+Way*Off;
    }
    return At+FVector2D(Off,0);
}
void ALetterOfTheLaw::Sits(FLakePerson& P,FVector2D At,FVector2D Faces){P.Hide(false);P.Doing=NAME_None;P.Act(TEXT("Sit"));P.Stand(Spot(At)-FVector(0,0,Stool),YawTo(At,Faces));}
void ALetterOfTheLaw::BeginPlay()
{
    Super::BeginPlay();
    if(!SetUp()){Destroy();return;}
    MakeNight();
    if(!Paths.Load(FPaths::ProjectContentDir()/TEXT("Town/capernaum.walk")))UE_LOG(LogTemp,Error,TEXT("NIGHT no walking map"));
    Folk=GetWorld()->SpawnActor<ATownsfolk>();
    for(const TCHAR* Name:{TEXT("S1 Tamar"),TEXT("S3 Yoezer"),TEXT("X2 Zakkai"),TEXT("W1 Gedaliah")})Folk->Gone.Add(Name);
    if(!Story->Past.Contains(TEXT("Worth Its Salt"))||Story->Is(TEXT("eleazar_marked")))Folk->Gone.Add(TEXT("S1 Eleazar"));
    if(!Folk->Open(*this)){Folk->Destroy();Folk=nullptr;}

    Yoezer.P.Make(GetWorld(),TEXT("Clerk"),TEXT("Yoezer"),false,{TEXT("Sit")});Zakkai.P.Make(GetWorld(),TEXT("Cook"),TEXT("Zakkai"),false,{TEXT("Sit"),TEXT("Run")});
    Elders[0].P.Make(GetWorld(),TEXT("Salter"),TEXT("Elder"),false,{TEXT("Sit")});Elders[1].P.Make(GetWorld(),TEXT("Cook"),TEXT("Villager"),false,{TEXT("Sit")});
    Men[0].P.Make(GetWorld(),TEXT("Clerk"),TEXT("Rebel"),false,{TEXT("Run"),TEXT("Punch"),TEXT("Hit")});Men[1].P.Make(GetWorld(),TEXT("Clerk"),TEXT("Avner"),false,{TEXT("Run"),TEXT("Punch"),TEXT("Hit")});
    Men[2].P.Make(GetWorld(),TEXT("Salter"),TEXT("Gedaliah"),false,{TEXT("Run"),TEXT("Punch"),TEXT("Hit"),TEXT("Fall")});Men[2].His=3;
    for(FRunner& R:Men)if(UStaticMeshComponent* C=R.P.Wear(TEXT("Club"),TEXT("hand_r"),{0,8,-9}))C->SetWorldRotation(FRotator(0,0,180));
    for(FRunner* R:{&Zakkai,&Elders[0],&Elders[1],&Men[0],&Men[1],&Men[2]})R->P.Hide(true);

    USceneComponent* Sight=Me->GetEye();
    // A stick from the ropemaker's woodpile, held the way the other fights hold an oar.
    Paddle=Piece(TEXT("Club"),Sight,FTransform(FRotator(62,-18,0),FVector(48,26,-34)));Paddle->SetStaticMesh(nullptr);
    UStaticMeshComponent* Stick=Piece(TEXT("Club"),Paddle,FTransform(FRotator(-90,0,0),FVector::ZeroVector,FVector(1.15f)));Stick->SetCastShadow(false);Paddle->SetVisibility(false,true);
    Coins=Piece(TEXT("Purse"),Sight,FTransform(FRotator(0,40,0),FVector(52,11,-19)));Coins->SetCastShadow(false);Coins->SetVisibility(false);
    Parries=TEXT("He takes it on his club");
    if(bAuto)Story->Pace=bPictures?2.6f:9;
    Dark=1;Enter(EStage::Road);
}
void ALetterOfTheLaw::Arrange()
{
    for(UStaticMeshComponent* C:Props)if(C)C->DestroyComponent();
    for(UPointLightComponent* L:Lamps)if(L)L->DestroyComponent();
    for(UDynamicMeshComponent* F:Flames)if(F){Cards.Remove(F);F->DestroyComponent();}
    Props.Reset();Lamps.Reset();Flames.Reset();Burn.Reset();Wheel=Pot=nullptr;
    const auto Hour=[this](float People,float Light){if(Folk)Folk->Jump(People);Now=Want=TownSky(Light);};
    const FVector2D East(1,0);
    switch(Stage)
    {
    case EStage::Road:
        {
            Hour(14.6f,14.6f);Set(TEXT("Stool"),Shade(),Shade()+East);Sits(Yoezer.P,Shade(),Shade()+FVector2D(3,-2));
            // The potter at his wheel, with what he has thrown drying beside him.
            Wheel=Set(TEXT("WheelHead"),WheelAt,WheelAt-East);Pot=Set(TEXT("RawPot"),WheelAt,WheelAt-East,false,64);Set(TEXT("WheelStand"),WheelAt,WheelAt-East,true);
            Set(TEXT("PotBoard"),WheelAt+FVector2D(.3,-1.9),WheelAt+FVector2D(.3,-3),true);Set(TEXT("Stool"),PotterAt,WheelAt);Sits(Zakkai.P,PotterAt,WheelAt);
            Put(Shade()+FVector2D(3.2,-1.6),Spot(YardGate)+FVector(0,0,120));
        }
        break;
    case EStage::Walk:
        Hour(19.3f,18.35f);Yoezer.P.Hide(true);Zakkai.P.Doing=NAME_None;Zakkai.P.Act(TEXT("Idle"));Zakkai.P.Stand(Spot({105.2,79.6}),YawTo({105.2,79.6},{103,79}));
        Set(TEXT("WheelHead"),WheelAt,WheelAt-East);Set(TEXT("WheelStand"),WheelAt,WheelAt-East,true);Set(TEXT("PotBoard"),WheelAt+FVector2D(.3,-1.9),WheelAt+FVector2D(.3,-3),true);
        Put({103.6,79.2},Spot({99,78.5})+FVector(0,0,140));break;
    case EStage::Hearing:
        {
            Hour(20.4f,19.6f);for(FRunner& R:Men)R.P.Hide(true);
            Sits(Yoezer.P,BenchAt,BenchAt+East);Sits(Elders[0].P,BenchAt+FVector2D(0,-.85),BenchAt+FVector2D(3,-.4));Sits(Elders[1].P,BenchAt+FVector2D(0,.85),BenchAt+FVector2D(3,.4));
            Set(TEXT("Stool"),BenchAt+FVector2D(.35,-1.75),BenchAt);Lamp(BenchAt+FVector2D(.35,-1.75),45,7);Set(TEXT("Stool"),BenchAt+FVector2D(.35,1.75),BenchAt);Lamp(BenchAt+FVector2D(.35,1.75),45,7);Set(TEXT("Stool"),YardGate+FVector2D(-1.7,.1),YardGate);Lamp(YardGate+FVector2D(-1.7,.1),45,6);
            // The solid things last, or whatever is set down after them stands on top.
            Set(TEXT("ElderBench"),BenchAt,BenchAt+FVector2D(0,1),true);
            Zakkai.P.Hide(false);Zakkai.P.Doing=NAME_None;Zakkai.P.Act(TEXT("Idle"));Zakkai.P.Stand(Spot(BenchAt+FVector2D(2.1,.95)),YawTo(BenchAt+FVector2D(2.1,.95),BenchAt));
            Put(BenchAt+FVector2D(2.75,-.35),Spot(BenchAt)+FVector(0,0,105));Story->Begin(TEXT("bb_hearing"),{TEXT("You did this properly")});
        }
        break;
    case EStage::Lost:
        {
            Hour(20.4f,19.3f);for(FRunner& R:Men)R.P.Hide(true);
            const FVector2D Old=Beside(Fell,1.35f,200),Mine=Beside(Fell,2.1f,20);const FVector Down=Spot(Fell);
            Zakkai.P.Hide(false);Zakkai.P.Lie(Down+FVector(0,0,13),FVector(Town(Fell+FVector2D(1,0))-Town(Fell),0),FVector::UpVector);
            Yoezer.P.Hide(false);Yoezer.P.Doing=NAME_None;Yoezer.P.Act(TEXT("Idle"));Yoezer.P.Stand(Spot(Old),YawTo(Old,Mine));Lamp(Beside(Fell,.95f,150),0,3.5f);
            Put(Mine,(Down+Spot(Old)+FVector(0,0,150))/2);Story->Begin(TEXT("bb_witness_lost"),{});
        }
        break;
    default:break;
    }
}

// ---- the order of things ----
void ALetterOfTheLaw::Enter(EStage To)
{
    Report(StageName[int32(Stage)]);
    const bool bCuts=To==EStage::Road||To==EStage::Hearing||To==EStage::Lost||(To==EStage::Walk&&!bMet);
    Stage=To;In=After=0;Phase=0;Bar=-1;Meter=0;Prompt.Reset();ShotAt=2.2f;if(bCuts)bSet=false;
    switch(To)
    {
    case EStage::Road:Goal=TEXT("Find Zakkai the potter, by the kilns at the east edge of town");ShotAt=5;break;
    case EStage::Yard:Goal.Reset();Story->Begin(TEXT("bb_witness"),{});break;
    case EStage::Walk:Goal=TEXT("Walk Zakkai through the lanes to Yoezer's courtyard");if(!bMet){Card=TEXT("Dusk");CardLeft=3;ShotAt=5;}break;
    case EStage::Ambush:
        // They come out through the gate one after another.
        Goal.Reset();Me->bSeated=true;for(int32 I=0;I<3;++I){Men[I].P.Hide(false);Men[I].P.Stand(Spot(Lair[0]+Lair[1]*((2-I)*.75-.75)),YawTo(Lair[0],Stops[2]));Men[I].Way.Reset();Men[I].Look=0;Men[I].Beat=(2-I)*.6f;}
        break;
    case EStage::Fight:
        Me->bSeated=false;Life=Strength=1;Goal=TEXT("Keep them off Zakkai, and get him to the courtyard");Paddle->SetVisibility(true,true);ShotAt=3;
        for(int32 I=0;I<3;++I){Men[I].Phase=1;Men[I].Beat=.4f+I*.5f;Men[I].bOnMe=I==0;}
        break;
    case EStage::Hearing:case EStage::Lost:Goal.Reset();Me->bSeated=false;Gauge=0;Paddle->SetVisibility(false,true);ShotAt=3;break;
    case EStage::Done:Goal.Reset();ShotAt=-1;break;
    }
    UE_LOG(LogTemp,Display,TEXT("NIGHT enters %s"),StageName[int32(To)]);
}
void ALetterOfTheLaw::Play(const FHands& H,float Dt)
{
    Prompt.Reset();Bar=-1;
    if(!bSet){Fade=1;if(Dark<.999f)return;bSet=true;In=0;Arrange();Fade=0;}
    const bool bPicked=Story->Picked!=Was;Was=Story->Picked;
    const auto Said=[&](const TCHAR* Part){return bPicked&&Was.Contains(Part);};
    const bool bQuiet=Story->bOver&&!Story->Choices.Num();
    switch(Stage)
    {
    case EStage::Road:
        if(Gap(WheelAt)<3.6f)Enter(EStage::Yard);
        break;
    case EStage::Yard:
        if(Story->Words.Contains(TEXT("daughter's next")))bStops=true;
        if(bQuiet&&!Story->Text(TEXT("bb_how_persuaded")).IsEmpty())
        {
            bStops=true;if((After+=Dt)>1.6f){UE_LOG(LogTemp,Display,TEXT("NIGHT Zakkai comes, by %s"),*Story->Text(TEXT("bb_how_persuaded")));Enter(EStage::Walk);}
        }
        break;
    case EStage::Walk:
        Follow(Dt);
        // They wait for the potter, not for the man who runs on without him.
        if(!bMet&&FVector2D::Distance(Metres(Zakkai.P.Feet()),Stands())<5)
        {
            if(Stands().X<66.5f&&Gap(GateOut)<8.5f){bMet=true;Lair[0]=GateIn;Lair[1]={0,1};for(int32 I=0;I<3;++I)Stops[I]=Blocks[I];Enter(EStage::Ambush);break;}
            if(Stands().X<54){bMet=true;Intercept();Enter(EStage::Ambush);break;}
        }
        if(!bMet&&In<14)Prompt=TEXT("Hold left Alt   Walk with him");
        // Paid off, they go back in the way they came.
        if(Story->Is(TEXT("bb_paid_off")))for(int32 I=0;I<3;++I)if(Men[I].P.Shown()&&Chase(Men[I],Lair[0]+Lair[1]*(I*.8),130,Dt,60))Men[I].P.Hide(true);
        if(Gap(Yard)<3.2f&&FVector2D::Distance(Metres(Zakkai.P.Feet()),Yard)<4)Enter(EStage::Hearing);
        break;
    case EStage::Ambush:
        for(int32 I=0;I<3;++I)if((Men[I].Beat-=Dt)<0&&(Men[I].Phase==1||Chase(Men[I],Stops[I],Lair[0]==GateIn?150:330,Dt,Lair[0]==GateIn?25:60))){Men[I].Phase=1;Men[I].P.Face(Me->GetActorLocation(),Dt);}
        Zakkai.P.Act(TEXT("Idle"));Zakkai.P.Face(Men[2].P.Feet(),Dt);
        if(Phase==0&&In>2.4f&&(Gap(Metres(Men[2].P.Feet()))<7||In>9)){Phase=1;Story->Begin(TEXT("bb_ambush"),{});ShotAt=In+1.5f;}
        if(Said(TEXT("handful of coins"))){CoinsLeft=4;Coins->SetVisibility(true);ShotAt=In+1;}
        if(Phase==1&&bQuiet&&(After+=Dt)>.6f)
        {
            if(Story->Is(TEXT("bb_paid_off"))){Me->bSeated=false;for(FRunner& R:Men)R.Way.Reset();Enter(EStage::Walk);}
            else Enter(EStage::Fight);
        }
        break;
    case EStage::Fight:
        Fight(H,Dt);
        break;
    case EStage::Hearing:
        if(!bLeads&&Story->Holding(TEXT("You did this properly")))
        {
            bLeads=true;After=0;Yoezer.P.Doing=NAME_None;Yoezer.P.Act(TEXT("Idle"));Yoezer.P.Stand(Spot(BenchAt+FVector2D(.75,0)),YawTo(BenchAt,YardGate));Yoezer.Way.Reset();Goal=TEXT("Walk to the gate with Yoezer");
        }
        if(bLeads)
        {
            const bool bThere=Chase(Yoezer,YardGate+FVector2D(-.7,.9),125,Dt,40);if(bThere)Yoezer.P.Face(Me->GetActorLocation(),Dt);
            if(bThere&&!Story->Held.IsEmpty()&&Gap(YardGate)<3.2f){Story->Go();Goal.Reset();ShotAt=In+1.5f;}
            if(Story->Held.IsEmpty()&&bQuiet&&(After+=Dt)>2.5f)Enter(EStage::Done);
        }
        break;
    case EStage::Lost:
        if(In>1&&bQuiet&&(After+=Dt)>2.5f)Enter(EStage::Done);
        break;
    case EStage::Done:
        Fade=1;
        if(Phase==0&&Dark>.999f)
        {
            Phase=1;In=0;Card=TEXT("By the Letter of the Law");CardLeft=5;
            const FString How=Story->Text(TEXT("bb_how_persuaded"));
            UE_LOG(LogTemp,Display,TEXT("NIGHT finished: lines %d, clues %d, persuaded by %s, paid %d, Zakkai %s with %.2f left, blows landed %d, taken %d, knocked down %d"),Story->Lines,Story->Journal.Num(),*How,Story->Is(TEXT("bb_paid_off"))?1:0,Story->Is(TEXT("bb_witness_alive"))?TEXT("lives"):TEXT("dies"),Life,Landed,Blow,Downs);
        }
        if(Phase==1&&In>5)
        {
            for(FRunner* R:{&Yoezer,&Zakkai,&Elders[0],&Elders[1],&Men[0],&Men[1],&Men[2]})if(R->P.Actor.IsValid())R->P.Actor->Destroy();
            TArray<USceneComponent*> Held;Paddle->GetChildrenComponents(true,Held);for(USceneComponent* C:Held)C->DestroyComponent();
            Paddle->DestroyComponent();Coins->DestroyComponent();if(Folk)Folk->Destroy();
            Story->Past.Add(TEXT("By the Letter of the Law"));Story->Words.Reset();
            Place(FVector2D(12,24),Spot(FVector2D(40,14))+FVector(0,0,150));UE_LOG(LogTemp,Display,TEXT("NIGHT the world opens at %.1f,%.1f"),Stands().X,Stands().Y);
            ATownDay* Next=GetWorld()->SpawnActorDeferred<ATownDay>(ATownDay::StaticClass(),FTransform::Identity);Next->Story=Story;Next->bAfter=true;Next->FinishSpawning(FTransform::Identity);Destroy();return;
        }
        break;
    }
}
bool ALetterOfTheLaw::Chase(FRunner& R,FVector2D To,float Speed,float Dt,float Reach,bool bRun)
{
    const FVector2D At=Metres(R.P.Feet());const float Far=FVector2D::Distance(At,To);
    if(Far*100<Reach){R.P.Act(TEXT("Idle"));R.Look=0;return true;}
    if((R.Look-=Dt)<=0||!R.Way.Num()){R.Look=.6f;R.Way.Reset();if(Far>1.6f)R.Way=Paths.Find(At,To);if(!R.Way.Num())R.Way.Add(To);}
    while(R.Way.Num()>1&&FVector2D::Distance(At,R.Way[0])<.45f)R.Way.RemoveAt(0);
    if(R.Way.Num()==1&&FVector2D::Distance(At,R.Way[0])<.12f){R.P.Act(TEXT("Idle"));R.Look=0;return Far*100<Reach+45;}
    R.P.Go(FVector(Town(R.Way[0]),0),Speed,Dt,4,bRun);return false;
}
void ALetterOfTheLaw::Follow(float Dt)
{
    // Behind the player, and on his far side from whoever is nearest.
    const FVector2D Mine=Stands(),His0=Metres(Zakkai.P.Feet());FVector2D To=Mine;float Reach=215,Near=1e9;const FRunner* Foe=nullptr;
    if(Stage==EStage::Fight)for(const FRunner& R:Men)if(!R.bOut){const float D=FVector2D::Distance(Metres(R.P.Feet()),His0);if(D<Near){Near=D;Foe=&R;}}
    if(Foe&&Near<7){const FVector2D Behind=Mine+(Mine-Metres(Foe->P.Feet())).GetSafeNormal()*1.5f;if(Paths.Open(Behind)){To=Behind;Reach=45;}}
    const float Far=FVector2D::Distance(His0,Mine);const bool bRun=Far>4.5f||(Foe&&Near<7);
    if(Chase(Zakkai,To,bRun?285:Far>3?190:150,Dt,Reach,bRun))Zakkai.P.Face(Foe?Foe->P.Feet():Me->GetActorLocation(),Dt);
}
void ALetterOfTheLaw::Intercept()
{
    // On the way he is going, or behind him when he is nearly there.
    const FVector2D Mine=Stands();TArray<FVector2D> Way=Paths.Find(Mine,Yard);
    const auto Along=[&](float Left0){FVector2D At=Mine;for(const FVector2D& Q:Way){const float D=FVector2D::Distance(At,Q);if(D>=Left0)return At+(Q-At)*(Left0/D);Left0-=D;At=Q;}return At;};
    const auto Long=[&]{float Sum0=0;FVector2D At=Mine;for(const FVector2D& Q:Way){Sum0+=FVector2D::Distance(At,Q);At=Q;}return Sum0;};
    if(Long()<20)Way=Paths.Find(Mine,GateOut);
    const FVector2D Stop=Along(4.5f),Ahead=(Along(5.5f)-Stop).GetSafeNormal(),Side(-Ahead.Y,Ahead.X);
    const FVector2D Off[]={Side*.95f+Ahead*.4f,Side*-.95f+Ahead*.4f,FVector2D::ZeroVector};for(int32 I=0;I<3;++I)Stops[I]=Paths.Open(Stop+Off[I])?Stop+Off[I]:Along(5.6f+I*.9f);
    // The nearest place he cannot see.
    float Hid=22;for(float D=9;D<22;D+=1){FHitResult Hit;if(GetWorld()->LineTraceSingleByChannel(Hit,Me->GetEye()->GetComponentLocation(),Spot(Along(D))+FVector(0,0,150),ECC_Visibility,FCollisionQueryParams(NAME_None,false,Me))){Hid=D+1;break;}}
    Lair[0]=Along(Hid);Lair[1]=(Along(Hid+1.2f)-Lair[0]).GetSafeNormal();
    UE_LOG(LogTemp,Display,TEXT("NIGHT they cut him off at %.1f,%.1f, from %.1f,%.1f, %.0f m along"),Stop.X,Stop.Y,Lair[0].X,Lair[0].Y,Hid);
}
void ALetterOfTheLaw::Apart(float Dt)
{
    FRunner* All[]={&Zakkai,&Men[0],&Men[1],&Men[2]};const FVector Mine=Me->GetActorLocation();
    for(FRunner* R:All)
    {
        if(R->bOut||!R->P.Shown())continue;
        const FVector At=R->P.Feet();FVector Push=FVector::ZeroVector;
        const auto From=[&](const FVector& Q,float Room){const FVector D=(At-Q).GetSafeNormal2D();const float Near=FVector::Dist2D(At,Q);if(Near<Room)Push+=(D.IsNearlyZero()?FVector(1,0,0):D)*(Room-Near);};
        From(Mine,R==&Zakkai?80:105);for(FRunner* Q:All)if(Q!=R&&!Q->bOut&&Q->P.Shown())From(Q->P.Feet(),70);
        if(Push.IsNearlyZero())continue;
        // Along the wall, when there is no room straight back.
        for(const FVector& Way:{Push,FVector(-Push.Y,Push.X,0),FVector(Push.Y,-Push.X,0)})
            if(const FVector To=At+Way*FMath::Min(1.f,Dt*9);Paths.Open(Metres(To+Way.GetSafeNormal2D()*20))){R->P.Actor->SetActorLocation(To);break;}
    }
}
void ALetterOfTheLaw::Fight(const FHands& H,float Dt)
{
    const FVector Mine=Me->GetActorLocation();const FVector2D Here=Stands(),Potter=Metres(Zakkai.P.Feet());
    GaugeName=TEXT("Zakkai");Gauge=FMath::Max(Life,.01f);Prompt=TEXT("Left mouse   Strike     Hold right mouse   Guard");Floored-=Dt;if(Floored<=0&&Me->bSeated)Me->bSeated=false;
    Follow(Dt);
    // The one he is looking at is the one he strikes.
    int32 Aim=0;float Best=1e9;int32 Left=0;bool bTaken=false;for(const FRunner& R:Men)bTaken|=!R.bOut&&R.bOnMe;
    for(int32 I=0;I<3;++I)
    {
        if(Men[I].bOut)continue;
        ++Left;const FVector To=Men[I].P.Feet()-Mine;const float S=To.Size2D()+4*FMath::Abs(FMath::FindDeltaAngleDegrees(Me->GetControlRotation().Yaw,To.Rotation().Yaw));if(S<Best){Best=S;Aim=I;}
    }
    float Far;bool bFacing;FHands Mine0=H;if(Floored>0)Mine0=FHands();const bool bStrikes=Strikes(Mine0,Men[Aim].P.Feet(),Far,bFacing,Dt)&&Floored<=0;
    for(int32 I=0;I<3;++I)
    {
        FRunner& R=Men[I];
        if(R.bOut){if(I<2&&R.P.Shown()&&(Chase(R,Away,350,Dt,120,true)||(R.Beat-=Dt)<0))R.P.Hide(true);continue;}
        const FVector Feet=R.P.Feet();const FVector2D At=Metres(Feet);const float ToMe=FVector::Dist2D(Feet,Mine),ToHim=FVector::Dist2D(Feet,Zakkai.P.Feet());
        // Gedaliah lets the others go first.
        if(I==2&&Left==3&&In<16){if(ToHim>650)Chase(R,Potter,250,Dt,600,true);else{R.P.Act(TEXT("Idle"));R.P.Face(Mine,Dt);}}
        else
        {
            R.Beat-=Dt;const float Reach=R.bOnMe?215:150,Gap0=R.bOnMe?ToMe:ToHim;
            if(R.Phase==1)
            {
                if(!R.bOnMe&&Zakkai.P.Doing!=TEXT("Idle"))R.Beat=FMath::Min(R.Beat,.12f);            // no waiting for one who runs
                // They have come for the potter. One who has been struck, or stands face to face with the player, turns on him.
                if(!R.bOnMe&&!bTaken&&Floored<=0&&ToMe<170&&ToHim>200)R.bOnMe=bTaken=true;
                if(R.bOnMe&&ToMe>520)R.bOnMe=false;
                if(Chase(R,R.bOnMe?Here:Potter,Gap0>320?400:210,Dt,Reach,Gap0>320)){R.P.Face(R.bOnMe?Mine:Zakkai.P.Feet(),Dt);if(R.Beat<=0){R.Phase=2;R.Beat=.5f;R.P.Act(TEXT("Punch"),false);}}
            }
            else if(R.Phase==2)
            {
                R.P.Face(R.bOnMe?Mine:Zakkai.P.Feet(),Dt);
                if(R.Beat<=0)
                {
                    R.Phase=3;R.Beat=1.2f;const bool bSeen=FMath::Abs(FMath::FindDeltaAngleDegrees(Me->GetControlRotation().Yaw,(Feet-Mine).Rotation().Yaw))<45;
                    if(!R.bOnMe){if(ToHim<330){Life-=.13f;Hint=TEXT("They are beating Zakkai");HintLeft=1.4f;UE_LOG(LogTemp,Display,TEXT("NIGHT Zakkai is struck, %.2f left"),Life);}}
                    else if(H.bGuard&&bSeen&&Floored<=0){R.Beat=1.8f;Hint=TEXT("Now, while he is open");HintLeft=1.4f;}
                    else if(ToMe<285){++Blow;Strength-=.25f;Dark=.7f;UE_LOG(LogTemp,Display,TEXT("NIGHT the player is struck, %.2f left"),Strength);}
                }
            }
            else if(R.Beat<=0){R.Phase=1;R.Beat=FMath::FRandRange(.4f,1.f);R.P.Act(TEXT("Idle"));if(R.bOnMe&&FMath::FRand()<.4f)R.bOnMe=false;}
        }
        if(I==Aim&&bStrikes&&Far<295&&bFacing)
        {
            if(R.Phase==3||!R.bOnMe)
            {
                // It turns him on the player, and he has his guard up again before a second blow.
                --R.His;++Landed;R.Phase=1;R.Beat=.55f;R.bOnMe=true;R.P.Act(TEXT("Idle"));
                if(R.His>0)R.P.Act(TEXT("Hit"),false);
                else
                {
                    R.bOut=true;R.Beat=5;R.Way.Reset();R.Look=0;if(I==2)R.P.Act(TEXT("Fall"),false);
                    Hint=I==2?TEXT("Gedaliah goes down"):TEXT("He has had enough");HintLeft=2;UE_LOG(LogTemp,Display,TEXT("NIGHT man %d is out of it after %.0f s"),I,In);
                }
            }
            else{Hint=Parries;HintLeft=1.2f;}
        }
    }
    Apart(Dt);
    for(const FRunner& R:Men)if(!R.bOut&&&R==&Men[Aim]&&Far<420){Bar=R.His/(Aim==2?3.f:2.f);BarLow=BarHigh=0;}
    if(Strength<=0)
    {
        ++Downs;Strength=.75f;Floored=3;Me->bSeated=true;Dark=.96f;Hint=TEXT("You are on your knees. Get up");HintLeft=3;UE_LOG(LogTemp,Display,TEXT("NIGHT the player is knocked down"));
        for(FRunner& R:Men)R.bOnMe=false;
    }
    const auto Ends=[this]{Gauge=0;Bar=-1;Prompt.Reset();Me->bSeated=false;Paddle->SetVisibility(false,true);};
    if(Life<=0){Ends();Fell=Paths.Open(Potter)?Potter:Here;Dark=.9f;UE_LOG(LogTemp,Display,TEXT("NIGHT Zakkai is killed at %.1f,%.1f after %.0f s"),Fell.X,Fell.Y,In);Enter(EStage::Lost);return;}
    if(FVector2D::Distance(Potter,Yard)<4&&Gap(Yard)<5){Ends();UE_LOG(LogTemp,Display,TEXT("NIGHT he reaches the courtyard with %d still after him"),Left);Enter(EStage::Hearing);return;}
    if(!Left){Ends();UE_LOG(LogTemp,Display,TEXT("NIGHT all three are beaten"));Enter(EStage::Walk);Goal=TEXT("Get Zakkai to Yoezer's courtyard");}
}
void ALetterOfTheLaw::Crowd(float Dt)
{
    if(Folk)Folk->Hour=FMath::Fmod(Folk->Hour+Dt*ATownsfolk::Pace,24.f);
    if(Wheel){Spin=FMath::FInterpTo(Spin,bStops?0:430,Dt,bStops?1.1f:3);const FRotator By(0,Spin*Dt,0);Wheel->AddWorldRotation(By);if(Pot)Pot->AddWorldRotation(By);}
    if(CoinsLeft>0&&(CoinsLeft-=Dt)<=0)Coins->SetVisibility(false);
    const FVector From=Me->GetEye()->GetComponentLocation();
    for(int32 I=0;I<Lamps.Num();++I){Lamps[I]->SetIntensity(Burn[I]*(1+.07f*FMath::Sin(Clock*(11.3f+I))+.05f*FMath::Sin(Clock*23.1f+I)));Flames[I]->SetWorldRotation((From-Flames[I]->GetComponentLocation()).Rotation());}
}

// ---- the test's own player ----
ALetterOfTheLaw::FHands ALetterOfTheLaw::Auto(float Dt)
{
    FHands H;AController* C=Me->GetController();if(!C||!bSet)return H;
    const bool bBeat=int32(In*5)!=int32((In-Dt)*5);
    static const FString Asks0=Plan(TEXT("LakeAsk="),TEXT("protect")),Fights=Plan(TEXT("LakeFight="),TEXT("fight")),Hears=Plan(TEXT("LakeHear="),TEXT("burn"));
    if(Story->Choices.Num()&&bBeat&&int32(In*5)%(bPictures?8:2)==0)
    {
        const TCHAR* Ways[]={Asks0==TEXT("justice")?TEXT("My sister's in his house"):Asks0==TEXT("money")?TEXT("six denarii"):Asks0==TEXT("pride")?TEXT("stay at your wheel"):TEXT("walk you there"),
            Fights==TEXT("pay")?TEXT("handful of coins"):Fights==TEXT("elders")?TEXT("going to the elders"):TEXT("Stay behind me"),Hears==TEXT("swear")?TEXT("Swear it"):Hears==TEXT("nothing")?TEXT("Say nothing"):TEXT("burn every scroll")};
        H.Pick=0;for(const TCHAR* W:Ways)if(const int32 I=Story->Choices.IndexOfByPredicate([W](const FString& S){return S.Contains(W);});I>=0)H.Pick=I;
    }
    switch(Stage)
    {
    case EStage::Road:Drive(WheelAt+FVector2D(-2.7,-.6));break;
    case EStage::Yard:Gaze=In>3&&int32(In/4)%3==2?Spot(WheelAt)+FVector(0,0,60):Zakkai.P.Feet()+FVector(0,0,118);break;
    case EStage::Walk:
        {
            static const FString Street=Plan(TEXT("LakeStreet="),TEXT("low"));static bool bRound=false;
            if(Street==TEXT("ahead")&&!bMet){Drive(Yard);break;}
            if(Street==TEXT("side")&&!bRound){bRound=Gap(SideStreet)<3;Drive(SideStreet,[this](const FVector&,const FVector&){return FVector::Dist2D(Zakkai.P.Feet(),Me->GetActorLocation())>420;});break;}
        }
        Drive(Yard,[this](const FVector&,const FVector&){return FVector::Dist2D(Zakkai.P.Feet(),Me->GetActorLocation())>420;});break;
    case EStage::Ambush:Gaze=Men[2].P.Feet()+FVector(0,0,135);break;
    case EStage::Fight:
        if(Fights==TEXT("run")){Drive(Yard,[this](const FVector&,const FVector&){return FVector::Dist2D(Zakkai.P.Feet(),Me->GetActorLocation())>420;});break;}
        {
            // Whoever is on the potter first, then whoever is nearest.
            const FRunner* To=nullptr;float Best=1e9;for(const FRunner& R:Men)if(!R.bOut){const float D=FVector::Dist2D(R.P.Feet(),Me->GetActorLocation())+(R.bOnMe?150:0)+(&R==&Men[2]?200:0);if(D<Best){Best=D;To=&R;}}
            if(!To)break;
            Gaze=To->P.Feet()+FVector(0,0,125);if(Fights==TEXT("lose"))break;
            const FVector Way=To->P.Feet()-Me->GetActorLocation();if(Way.Size2D()>230)Me->AddMovementInput(Way.GetSafeNormal2D());
            H.bGuard=To->bOnMe&&To->Phase==2;H.bStrike=!H.bGuard&&(To->Phase==3||!To->bOnMe)&&Way.Size2D()<285&&bBeat;
        }
        break;
    case EStage::Hearing:
        if(bLeads){if(Gap(YardGate)>1.6f&&In>3&&FVector::Dist2D(Yoezer.P.Feet(),Me->GetActorLocation())>150)Drive(YardGate+FVector2D(.7,.9));else AutoTo=FVector2D(1e9,1e9);if(Gap(YardGate)<2.2f)Gaze=Yoezer.P.Feet()+FVector(0,0,145);}
        else Gaze=Story->Speaker==TEXT("zakkai")?Zakkai.P.Feet()+FVector(0,0,140):Story->Speaker==TEXT("elder")?Elders[0].P.Feet()+FVector(0,0,118):Yoezer.P.Feet()+FVector(0,0,112);
        break;
    case EStage::Lost:Gaze=int32(In/4)%2?Yoezer.P.Feet()+FVector(0,0,140):Zakkai.P.Feet()+FVector(0,0,20);break;
    default:break;
    }
    if(!Gaze.IsZero()){FRotator To=(Gaze-Me->GetEye()->GetComponentLocation()).Rotation();To.Pitch=FMath::Clamp(To.Pitch,-52.f,45.f);C->SetControlRotation(FMath::RInterpTo(C->GetControlRotation(),To,Dt,Stage==EStage::Fight?9:5));}
    if(In>170){UE_LOG(LogTemp,Error,TEXT("NIGHT stuck in %s at %.1f,%.1f waiting for '%s', Zakkai at %.1f,%.1f"),StageName[int32(Stage)],Stands().X,Stands().Y,*Story->Held,Metres(Zakkai.P.Feet()).X,Metres(Zakkai.P.Feet()).Y);FPlatformMisc::RequestExit(false);In=-1e6;}
    return H;
}
void ALetterOfTheLaw::Tick(float Dt)
{
    Super::Tick(Dt);
    if(!Me||!Coins)return;
    Dt=FMath::Min(Dt,.1f);Clock+=Dt;In+=Dt;CardLeft-=Dt;HintLeft-=Dt;Timing();Fade=0;
    const FHands H=Read(Dt);
    if(H.Pick>=0&&bSet)Story->Pick(H.Pick);
    if(bSet&&Dark<.6f)Story->Tick(Dt,H.bNext);
    Play(H,Dt);
    if(!IsValid(this)||IsActorBeingDestroyed())return;
    Crowd(Dt);Shine(Dt);
    if(HintLeft>0&&Story->Choices.Num()==0)Prompt=Prompt.IsEmpty()?Hint:Hint+TEXT("          ")+Prompt;
    Dark=FMath::FInterpConstantTo(Dark,Fade,Dt,.9f);
    if(ShotAt>0&&In>ShotAt&&bSet){ShotAt=-1;Shot(StageName[int32(Stage)]);}
}
