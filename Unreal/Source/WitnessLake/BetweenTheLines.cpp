#include "BetweenTheLines.h"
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

namespace
{
    const FVector2D Gate(1.6,6.0),Door(-2.85,-2.6),Desk(-2.9,-4.98),Seat(-2.9,-6.08),Table(-2.9,-5.55),Window(-2.85,-7.2),Fetch[]={{-1.15,-4.15},{-3.65,-4.05},{-1.15,-4.15}};
    // The boards that creak: from the door inward, on the left, the left and the right. records_kit.py holds the same three.
    const FBox2D Creaky[]={{{-4.5,-3.7},{-2.5,-3.4}},{{-4.5,-4.6},{-3.0,-4.3}},{{-2.55,-4.9},{-1.15,-4.6}}};
    const TCHAR* StageName[]={TEXT("Yard"),TEXT("Work"),TEXT("Hush"),TEXT("Last"),TEXT("Leave"),TEXT("Woken"),TEXT("Done")};
    constexpr float Stool=43,Soft=170;                          // how far a man comes down to sit, and the speed above which his steps are heard
    const FLakeMood Night=LakeMood(24,12,6,.4f,1.2f,-1.1f,1,0,.06f,0),Predawn=LakeMood(9,170,6,.2f,1.3f,-1.0f,.6f,0,.05f,0);
    bool Given(const TCHAR* Name){return FParse::Param(FCommandLine::Get(),Name);}
    FString Plan(const TCHAR* Name,const TCHAR* Usual){FString V=Usual;FParse::Value(FCommandLine::Get(),Name,V);return V;}
}

FVector ABetweenTheLines::At(float X,float Y,float Z)
{
    constexpr double C=.87461971,S=-.48480962;return FVector(1009.1529-X*C-Y*S,573.7305-X*S+Y*C,7.99+Z)*100;
}
FVector2D ABetweenTheLines::Stands() const
{
    constexpr double C=.87461971,S=-.48480962;const FVector2D D=FVector2D(Me->GetActorLocation())/100-FVector2D(1009.1529,573.7305);return FVector2D(-(D.X*C+D.Y*S),D.Y*C-D.X*S);
}
UStaticMeshComponent* ABetweenTheLines::Set(const TCHAR* Name,FVector2D P,FVector2D Faces,float Z,bool bSolid)
{
    UStaticMeshComponent* C=Piece(Name,RootComponent,FTransform(FRotator(0,Yaws(Faces),0),At(P,Z)));if(bSolid)C->SetCollisionProfileName(TEXT("BlockAll"));return C;
}
void ABetweenTheLines::Put(const FVector& Feet,const FVector& LookAt)
{
    const FVector To=Feet+FVector(0,0,95);Me->TeleportTo(To,FRotator::ZeroRotator,false,true);Me->GetCharacterMovement()->StopMovementImmediately();
    if(AController* C=Me->GetController())C->SetControlRotation((LookAt-To-FVector(0,0,72)).Rotation());
}
void ABetweenTheLines::LampOn(bool bOn){bLamp=bOn;Light->SetVisibility(bOn);Glow->SetVisibility(bOn);Flame->SetVisibility(bOn);}
void ABetweenTheLines::BeginPlay()
{
    Super::BeginPlay();
    if(!SetUp()){Destroy();return;}
    MakeNight();
    // The room, with the ledger's scrolls in their rack, some more in a basket, and the table under the window.
    Piece(TEXT("RecordsFloor"),RootComponent,FTransform(FRotator(0,-29,0),At(0,0)));
    Set(TEXT("ScrollRack"),{-.15,-4.15},{-1,0},.05,true);Set(TEXT("BasketScrolls"),{-4.28,-4.05},{1,0},.05);Set(TEXT("WritingTable"),Table,{0,1},.06,true);Set(TEXT("Stool"),Seat,{1,0},.06);
    Ledger=Set(TEXT("Ledger"),Table,{0,1},.685);Ledger->SetVisibility(false);
    Yair.Make(GetWorld(),TEXT("Clerk"),TEXT("Yair"),false,{TEXT("Sit")});Yair.Act(TEXT("Sit"));Yair.Stand(At(Seat,.06)-FVector(0,0,Stool),Yaws({0,1}));
    // His father's men, asleep on the other side of the wall.
    Guard.Make(GetWorld(),TEXT("Salter"),TEXT("Gedaliah"));Guard.Lie(At(1.35,-5.15,.16),At(1.35,-6.15)-At(1.35,-5.15),FVector::UpVector);
    Sleeper.Make(GetWorld(),TEXT("Cook"),TEXT("Pedaiah"));Sleeper.Lie(At(4.35,-5.15,.16),At(4.35,-6.15)-At(4.35,-5.15),FVector::UpVector);

    USceneComponent* Sight=Me->GetEye();
    Lamp=Piece(TEXT("Lamp"),Sight,FTransform(FRotator(0,32,0),FVector(46,-20,-20)));Scroll=Piece(TEXT("RecordRolled"),Sight,FTransform(FRotator(8,62,0),FVector(44,17,-21)));
    for(UStaticMeshComponent* C:{Lamp.Get(),Scroll.Get()})C->SetCastShadow(false);
    Scroll->SetVisibility(false);
    Light=NewObject<UPointLightComponent>(this);Light->SetMobility(EComponentMobility::Movable);Light->SetupAttachment(Lamp);Light->SetRelativeLocation(FVector(9,0,9));
    Light->SetIntensityUnits(ELightUnits::Candelas);Light->SetIntensity(6);Light->SetAttenuationRadius(900);Light->SetSourceRadius(2);Light->SetLightColor(FColor(255,150,76));Light->RegisterComponent();
    // So near its own flame the bowl would be nothing but white, so it has a small light to itself.
    Lamp->SetLightingChannels(false,true,false);
    Glow=NewObject<UPointLightComponent>(this);Glow->SetMobility(EComponentMobility::Movable);Glow->SetupAttachment(Lamp);Glow->SetRelativeLocation(FVector(4,0,16));Glow->SetLightingChannels(false,true,false);
    Glow->SetIntensityUnits(ELightUnits::Candelas);Glow->SetIntensity(.07f);Glow->SetAttenuationRadius(60);Glow->SetCastShadows(false);Glow->SetLightColor(FColor(255,170,96));Glow->RegisterComponent();
    Flame=Card3(TEXT("M_Glow"),7,Lamp,FVector(9,0,4));
    if(bAuto)Story->Pace=bPictures?2.6f:9;
    Now=Want=Night;Card=TEXT("Avtalion's storehouse, after the second watch");CardLeft=4;Dark=1;
    Put(At(1.5,5.7),At(-2.2,-2.2,1.2));Enter(EStage::Yard);
}

// ---- the order of things ----
void ABetweenTheLines::Enter(EStage To)
{
    Report(StageName[int32(Stage)]);
    Stage=To;In=After=0;Phase=0;Bar=-1;Meter=0;Prompt.Reset();ShotAt=2.2f;
    switch(To)
    {
    case EStage::Yard:Goal=TEXT("Yair has left the records room open. Go in quietly");ShotAt=3;break;
    case EStage::Work:if(Round==0){Story->Begin(TEXT("btl_storehouse"),{});Hint=TEXT("Through the wall, two men are snoring");HintLeft=5;}else ShotAt=-1;break;
    case EStage::Hush:Goal=TEXT("The snoring has stopped");Story->Begin(TEXT("btl_close_call"),{TEXT("You can light it again")});break;
    case EStage::Last:Goal.Reset();Story->Begin(TEXT("btl_done"),{});break;
    case EStage::Leave:Goal=TEXT("Get out before the sky gets light");Want=Predawn;Ease=.02f;break;
    case EStage::Woken:
        Goal.Reset();Gauge=0;bWoke=true;Scroll->SetVisibility(false);if(Round<3)Story->Set(TEXT("btl_choice"),TEXT(""));      // nothing came of it
        Story->Begin(TEXT("btl_woken"),{TEXT("It's only me"),TEXT("He's carrying my lamp")});break;
    case EStage::Done:Goal.Reset();ShotAt=-1;break;
    }
    UE_LOG(LogTemp,Display,TEXT("NIGHT enters %s, noise %.2f"),StageName[int32(To)],Noise);
}
void ABetweenTheLines::Play(const FHands& H,float Dt)
{
    Prompt.Reset();Bar=-1;
    if(!bSet){if(Dark<.999f){Fade=1;return;}bSet=true;}
    const bool bPicked=Story->Picked!=Was;Was=Story->Picked;
    const auto Said=[&](const TCHAR* Part){return bPicked&&Was.Contains(Part);};
    const bool bAlters=Story->Text(TEXT("btl_choice"))==TEXT("alter");
    Low=FMath::FInterpTo(Low,0,Dt,5);
    switch(Stage)
    {
    case EStage::Yard:
        if(In<9)Prompt=TEXT("Hold left Alt   Walk softly");
        if(Gap(Door)<1.5f)Enter(EStage::Work);
        break;
    case EStage::Work:
        if(Round==0&&In<9&&!bCarry)Prompt=TEXT("Hold left Alt   Walk softly");
        if(Story->Words.Contains(TEXT("turning over")))Still=3;
        if(!bCarry)
        {
            Goal=Round==0?TEXT("Take this year's scroll from the rack"):Round==1?TEXT("Take the next scroll from the basket"):TEXT("Take the last scroll from the rack");
            if(Gap(Fetch[Round])<.8f&&Asks(H,TEXT("Hold E   Ease the scroll out"),1.4f,Dt)){bCarry=true;bWrites=false;Meter=0;Bar=-1;Scroll->SetVisibility(true);ShotAt=In+.6f;UE_LOG(LogTemp,Display,TEXT("NIGHT takes scroll %d, noise %.2f"),Round+1,Noise);}
        }
        else if(!bWrites)
        {
            Goal=TEXT("Take it to Yair");
            if(Gap(Desk)<.7f){Prompt=TEXT("E   Lay it out for him");if(H.bUse||H.bHold){bWrites=true;Meter=0;Scroll->SetVisibility(false);Ledger->SetVisibility(true);Story->Begin(TEXT("btl_lamp"),{});ShotAt=In+2;}}
        }
        else
        {
            Goal=bAlters?TEXT("Hold the lamp for him while he puts the true numbers back"):TEXT("Hold the lamp for him while he copies the columns");
            if(Gap(Desk)<.9f)
            {
                if(H.bHold)Low=1;
                if(Asks(H,TEXT("Hold E   Hold the lamp low"),bPictures||!bAuto?7:3,Dt)&&Story->bOver)
                {
                    UE_LOG(LogTemp,Display,TEXT("NIGHT scroll %d is done, noise %.2f, creaks %d"),Round+1,Noise,Creaks);
                    ++Round;bCarry=bWrites=false;Ledger->SetVisibility(Round==3);Enter(Round==2?EStage::Hush:Round==3?EStage::Last:EStage::Work);
                }
            }
        }
        break;
    case EStage::Hush:
        if(Phase==0)
        {
            if(Said(TEXT("Freeze"))){Phase=1;Goal=TEXT("Keep still");}
            else if(Said(TEXT("Snuff"))){Phase=2;Goal=TEXT("Keep still");LampOn(false);ShotAt=In+1.5f;}
            else if(Said(TEXT("Keep writing"))){Phase=1;Noise+=.2f;Goal=TEXT("Keep still");Low=1;}
            break;
        }
        After+=Dt;
        if(Phase==2&&After>4&&Story->Holding(TEXT("You can light it again")))
        {
            if(!Hint.Contains(TEXT("cough"))){Hint=TEXT("A cough, through the wall. Then the snoring again");HintLeft=4;}
            if(After>6.5f){Story->Go();Prompt=TEXT("E   Light the lamp");Phase=3;}
        }
        if(Phase==3){if(!bLamp){Prompt=TEXT("E   Light the lamp");if(H.bUse)LampOn(true);}else if(Story->bOver)Enter(EStage::Work);}
        if(Phase==1&&Story->bOver&&After>5){Hint=TEXT("The snoring starts again");HintLeft=4;Enter(EStage::Work);}
        break;
    case EStage::Last:
        if(Story->bOver&&!Story->Choices.Num()&&Was.Contains(TEXT("Go.")))Enter(EStage::Leave);
        break;
    case EStage::Leave:
        if(Stands().Y>-2.2f)Goal=TEXT("Go home by the yard gate");
        if(Gap(Gate)<1.4f)Enter(EStage::Done);
        break;
    case EStage::Woken:
        if(Phase==0&&Story->Holding(TEXT("It's only me")))
        {
            // Out under the window, and Yair stays to answer for the light.
            Fade=1;if(Dark<.999f)break;
            LampOn(false);Lamp->SetVisibility(false);const FVector Out=At(-2.6,-9.0);Put(Ground(FVector2D(Out)),At(Window,1.5));Phase=1;After=0;
        }
        else if(Phase==0&&Story->Holding(TEXT("He's carrying my lamp")))
        {
            Phase=2;After=0;Guard.Doing=NAME_None;Guard.Act(TEXT("Idle"));Guard.Stand(At(-2.85,-1.5),Yaws({0,-1}));
            if(UStaticMeshComponent* C=Guard.Wear(TEXT("Club"),TEXT("hand_r"),{0,8,-9}))C->SetWorldRotation(FRotator(0,0,180));
        }
        if(Phase==1&&(After+=Dt)>1.2f&&!Story->Held.IsEmpty()){Story->Go();ShotAt=In+1;}
        if(Phase==2&&Guard.Go(At(-2.75,-3.0,.06),150,Dt)){Phase=3;Guard.Act(TEXT("Idle"));Story->Go();ShotAt=In+1.5f;}
        if(Phase>0&&Phase!=2&&Story->Held.IsEmpty()&&Story->bOver&&!Story->Choices.Num()&&(Beat+=Dt)>2)Enter(EStage::Done);
        break;
    case EStage::Done:
        Fade=1;
        if(Phase==0&&Dark>.999f)
        {
            Phase=1;In=0;Card=TEXT("Between the Lines");CardLeft=5;
            const auto Yes=[this](const TCHAR* V){return Story->Is(V)?1:0;};const FString Did=Story->Text(TEXT("btl_choice"));
            UE_LOG(LogTemp,Display,TEXT("NIGHT finished: lines %d, clues %d, did %s, scrolls %d, creaks %d, loudest %.2f, woke them %d, seen %d, Ezra %s"),Story->Lines,Story->Journal.Num(),Did.IsEmpty()?TEXT("nothing"):*Did,Round,Creaks,Most,Yes(TEXT("btl_woke_guards")),Yes(TEXT("btl_seen")),Story->Is(TEXT("ezra_alive"))?TEXT("lives"):TEXT("taken"));
        }
        if(Phase==1&&In>5)
        {
            for(FLakePerson* P:{&Yair,&Guard,&Sleeper})if(P->Actor.IsValid())P->Actor->Destroy();
            for(UStaticMeshComponent* C:{Lamp.Get(),Scroll.Get()})C->DestroyComponent();
            Light->DestroyComponent();Glow->DestroyComponent();Flame->DestroyComponent();
            Story->Past.Add(TEXT("Between the Lines"));Story->Words.Reset();
            Place(FVector2D(12,24),Spot(FVector2D(40,14))+FVector(0,0,150));UE_LOG(LogTemp,Display,TEXT("NIGHT the world opens at %.1f,%.1f"),Metres(Me->GetActorLocation()).X,Metres(Me->GetActorLocation()).Y);
            ATownDay* Next=GetWorld()->SpawnActorDeferred<ATownDay>(ATownDay::StaticClass(),FTransform::Identity);Next->Story=Story;Next->bAfter=true;Next->FinishSpawning(FTransform::Identity);Destroy();return;
        }
        break;
    }
}
void ABetweenTheLines::Listen(float Dt)
{
    Still-=Dt;
    const FVector2D P=Stands();const float Speed=Me->GetVelocity().Size2D();
    if(Stage==EStage::Yard||Stage>=EStage::Woken||P.Y>-2.5f||P.X>0){Noise=FMath::Max(0.f,Noise-.2f*Dt);Gauge=0;Loose=-1;return;}
    // Every sound carries further while one of them lies awake.
    const bool bHush=Stage==EStage::Hush;const float Carries=bHush||Still>0?2.2f:1;
    int32 On=-1;for(int32 I=0;I<3;++I)if(Creaky[I].IsInside(P))On=I;
    if(Speed<20)Noise-=.16f*Dt;
    else
    {
        Noise+=Speed>Soft?(.35f+(Speed-Soft)/310)*Dt*Carries:bHush?.35f*Dt:-.08f*Dt;
        if(On>=0&&On!=Loose){++Creaks;Noise+=(Speed>Soft?.5f:.28f)*Carries;Hint=TEXT("The board creaks");HintLeft=1.6f;}
    }
    if(Me->GetCharacterMovement()->IsFalling())Noise+=1.2f*Dt;
    Loose=On;Noise=FMath::Max(0.f,Noise);Most=FMath::Max(Most,Noise);GaugeName=TEXT("Noise");Gauge=FMath::Clamp(Noise,.02f,1.f);
    if(Noise>=1){UE_LOG(LogTemp,Display,TEXT("NIGHT wakes them at %.1f,%.1f, scroll %d, creaks %d"),P.X,P.Y,Round+1,Creaks);Enter(EStage::Woken);}
}
void ABetweenTheLines::Crowd(float Dt)
{
    // The lamp goes down to the table while he holds it there.
    Lamp->SetRelativeLocation(FMath::Lerp(FVector(46,-20,-20),FVector(58,-16,-40),Low));
    if(!bLamp)return;
    Light->SetIntensity(6*(1+.07f*FMath::Sin(Clock*11.3f)+.05f*FMath::Sin(Clock*23.1f+1)));Flame->SetWorldRotation((Me->GetEye()->GetComponentLocation()-Flame->GetComponentLocation()).Rotation());
}

// ---- the test's own player ----
void ABetweenTheLines::March(const TArray<FVector2D>& Way,float Speed)
{
    // Each leg of the way is walked from its start.
    const int32 Now0=int32(Stage)*100+Round*4+bCarry*2+bWrites;if(Now0!=Leg){Leg=Now0;Step=0;}
    Step=FMath::Min(Step,Way.Num()-1);while(Step<Way.Num()-1&&Gap(Way[Step])<.14f)++Step;
    const FVector Here=Me->GetActorLocation(),To=At(Way[Step],.9f);if(Gap(Way[Step])>.1f)Me->AddMovementInput((To-Here).GetSafeNormal2D(),FMath::Min(Speed,FMath::Max(.12f,Gap(Way[Step])*1.6f)));
    Gaze=To+(To-Here).GetSafeNormal2D()*220+FVector(0,0,20);
}
ABetweenTheLines::FHands ABetweenTheLines::Auto(float Dt)
{
    FHands H;AController* C=Me->GetController();if(!C||!bSet)return H;
    const bool bBeat=int32(In*5)!=int32((In-Dt)*5);
    static const FString Wakes=Plan(TEXT("LakeWake="),TEXT("window")),Hushes=Plan(TEXT("LakeHush="),TEXT("Freeze"));
    static const int32 Loud=FCString::Atoi(*Plan(TEXT("LakeLoud="),TEXT("9")));                        // from which scroll on he stops being careful
    if(Story->Choices.Num()&&bBeat&&int32(In*5)%(bPictures?8:2)==0)
    {
        H.Pick=0;for(const FString& P:{Hushes,FString(Wakes==TEXT("window")?TEXT("Go out the window"):TEXT("Stay, and stand"))})if(const int32 I=Story->Choices.IndexOfByPredicate([&P](const FString& S){return S.Contains(P);});I>=0)H.Pick=I;
    }
    const float Speed=Round>=Loud?1:.32f;
    switch(Stage)
    {
    case EStage::Yard:March({{.2,4.2},{-2.3,3.0},{-2.4,.2},{-2.5,-1.3},{-2.8,-2.1}},.6f);break;
    case EStage::Work:
        if(!bCarry)
        {
            if(Speed>.9f)March({Round?Desk:Door,Round?Fetch[Round]:FVector2D(-2.85,-3.9),Fetch[Round]},1);
            else if(Round==0)March({{-2.85,-2.95},{-2.15,-3.2},{-2.15,-3.95},{-1.9,-4.12},Fetch[0]},Speed);else if(Round==1)March({{-2.78,-4.15},Fetch[1]},Speed);else March({{-2.78,-4.15},{-1.9,-4.12},Fetch[2]},Speed);
            if(Gap(Fetch[Round])<.3f){Gaze=Round==1?At(-4.28,-4.05,.3):At(-.2,-4.15,1.0);H.bHold=true;}
        }
        else if(!bWrites){if(Round==1)March({{-2.78,-4.15},{-2.78,-4.95}},Speed);else March({{-1.9,-4.12},{-2.78,-4.15},{-2.78,-4.95}},Speed);if(Gap(Desk)<.25f)H.bUse=bBeat;}
        else{H.bHold=true;Gaze=In>ShotAt&&int32(In/3)%2?At(Table,.62):At(Seat,1.05);}
        break;
    case EStage::Hush:Gaze=At(Seat,1.05);H.bUse=bBeat&&Phase==3;break;
    case EStage::Last:Gaze=At(Seat,1.05);break;
    case EStage::Leave:March({{-2.78,-4.15},Speed>.9f?FVector2D(-2.8,-3.6):FVector2D(-2.15,-3.95),Speed>.9f?FVector2D(-2.85,-3.2):FVector2D(-2.15,-3.2),{-2.85,-2.95},{-2.6,-2.0},{-2.4,.2},{-2.3,3.0},{.2,4.2},Gate},Stands().Y>-2.3f?.6f:Speed);break;
    case EStage::Woken:Gaze=Phase==1?At(Window,1.5):Phase>=2?Guard.Feet()+FVector(0,0,140):At(0,-4.6,1.3);break;
    default:break;
    }
    if(!Gaze.IsZero()){FRotator To=(Gaze-Me->GetEye()->GetComponentLocation()).Rotation();To.Pitch=FMath::Clamp(To.Pitch,-52.f,45.f);C->SetControlRotation(FMath::RInterpTo(C->GetControlRotation(),To,Dt,5));}
    if(In>150){UE_LOG(LogTemp,Error,TEXT("NIGHT stuck in %s at %.2f,%.2f waiting for '%s', scroll %d, step %d"),StageName[int32(Stage)],Stands().X,Stands().Y,*Story->Held,Round+1,Step);FPlatformMisc::RequestExit(false);In=-1e6;}
    return H;
}
void ABetweenTheLines::Tick(float Dt)
{
    Super::Tick(Dt);
    if(!Me||!Light)return;
    Dt=FMath::Min(Dt,.1f);Clock+=Dt;In+=Dt;CardLeft-=Dt;HintLeft-=Dt;Timing();Fade=0;
    const FHands H=Read(Dt);
    if(H.Pick>=0&&bSet)Story->Pick(H.Pick);
    if(bSet&&Dark<.6f)Story->Tick(Dt,H.bNext);
    Play(H,Dt);
    if(!IsValid(this)||IsActorBeingDestroyed())return;
    Listen(Dt);Crowd(Dt);Shine(Dt);
    if(HintLeft>0&&Story->Choices.Num()==0)Prompt=Prompt.IsEmpty()?Hint:Hint+TEXT("          ")+Prompt;
    Dark=FMath::FInterpConstantTo(Dark,Fade,Dt,.9f);
    if(ShotAt>0&&In>ShotAt&&bSet){ShotAt=-1;Shot(StageName[int32(Stage)]);}
}
