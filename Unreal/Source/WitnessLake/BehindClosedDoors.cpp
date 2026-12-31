#include "BehindClosedDoors.h"
#include "LakeRegion.h"
#include "LakeStory.h"
#include "Townsfolk.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"

namespace
{
    enum{Gate,Yard,Window,Dawn,Refused};
    // In town metres. The gate and the slot window look out on the lane; the kitchen is the near corner of the yard.
    const FVector2D GateAt(-58.35,77.3),Outside(-58.3,74.9),Keeper(-58.0,76.1),Passage(-58.4,82.0),Cistern(-57.2,96.6),Watch(-55.6,93.6),Pots(-59.7,85.5),PotAt(-59.15,85.95),SlotAt(-54,77.3),Under(-54.1,75.9),Steer(-57.1,74.6),
        Jars[4]={{-49.6,96.3},{-48.6,96.3},{-47.6,96.3},{-46.6,97.0}},Abiuds(59.6,71.5),Taken0(57.7,69.6),Ropes(60.9,70.2);
}
void ABehindClosedDoors::Begins(){Away={TEXT("W1 Shelamzion"),TEXT("W1 Avtalion"),TEXT("W1 Gedaliah"),TEXT("W1 Pedaiah"),TEXT("W1 Yair"),TEXT("S1 Hanan")};Holds(TEXT("Jar"),FTransform(FRotator(0,20,0),FVector(52,9,-52),FVector(.62f)));}
void ABehindClosedDoors::Arrange()
{
    switch(Stage)
    {
    case Gate:
        {
            Crowd(true,14.6f);Light=TownSky(14.6f);Full.Reset();Bring(TEXT("shelamzion"),TEXT("Widow"),TEXT("Slave"),Keeper,Outside);
            Bring(TEXT("tamar"),TEXT("Miriam"),TEXT("Tamar"),Pots,PotAt,{TEXT("Kneel"),TEXT("Run")},.72f);Set(TEXT("Cookpot"),PotAt,Pots);Set(TEXT("Bowls"),PotAt+FVector2D(.75,-.15),Pots);
            Full.Add(Set(TEXT("Well"),Cistern,Watch,0,true));for(const FVector2D& J:Jars)Full.Add(Set(TEXT("StoneJar"),J,Cistern,0,true));Put(Outside+FVector2D(-.2,-1),Spot(Keeper)+FVector(0,0,140));Says(TEXT("The tax farmer's gate"));
        }
        break;
    case Dawn:
        {
            Away.Add(TEXT("E2 Abiud"));Away.Add(TEXT("E2 Hodiah"));Away.Add(TEXT("S6 Salome"));Crowd(true,5.6f);Light=TownSky(5.75f);
            Bring(TEXT("abiud"),TEXT("Salter"),TEXT("Rags"),Abiuds+FVector2D(-.2,1.6),Abiuds+FVector2D(-1,-3),{TEXT("Hang"),TEXT("Fall")});Bring(TEXT("hodiah"),TEXT("Miriam"),TEXT("Neighbor"),Abiuds+FVector2D(.4,2.6),Abiuds,{TEXT("Run"),TEXT("Kneel")});
            const FVector2D Guard[]={Abiuds+FVector2D(-.95,1.2),Abiuds+FVector2D(.5,1.2),Taken0+FVector2D(-1.9,-1.1)};const TCHAR* Of[]={TEXT("soldier"),TEXT("second"),TEXT("third")};
            for(int32 I=0;I<3;++I)Bring(Of[I],TEXT("Salter"),TEXT("Soldier"),Guard[I],Guard[I]+(I<2?FVector2D(0,-3):FVector2D(3,.4)),{},1.02f,true);
            Bring(TEXT("salome"),TEXT("Widow"),nullptr,{54.5,68.6},Taken0);Bring(TEXT("townsman"),TEXT("Salter"),TEXT("Villager"),{62.8,69.0},Taken0);
            if(ALakeThrong* T=Throng()){const FVector2D Lookers[]={{53.4,69.6},{53.9,70.6},{55.6,68.3},{63.7,69.9},{64.4,68.9},{62.1,68.2},{65.3,70.4},{51.9,69.0}};int32 I=0;for(const FVector2D& L:Lookers)T->Keep(Spot(L),YawTo(L,Taken0),0,70+I++);}
            Set(TEXT("Torch"),{55.9,71.0},Taken0,150);Lamp({56.3,70.9},Taken0,14,false);Step=0;Put({58.9,68.2},Spot(Abiuds)+FVector(0,0,130));Says(TEXT("Before sunrise, two days later"));
        }
        break;
    case Refused:
        {
            Crowd(true,16.4f);Light=TownSky(16.4f);Bring(TEXT("shelamzion"),TEXT("Widow"),TEXT("Slave"),GateAt+FVector2D(.1,-.35),Outside);
            UStaticMeshComponent* D=Set(TEXT("Door"),GateAt+FVector2D(-.48,.05),GateAt+FVector2D(.2,.9));D->SetWorldRotation(FRotator(0,YawTo(GateAt,GateAt+FVector2D(1,.55)),0));Put(Outside+FVector2D(.3,-.2),Spot(GateAt)+FVector(0,0,138));Says(TEXT("That afternoon"));
        }
        break;
    }
}
void ABehindClosedDoors::Water(const FHands& H,float Dt)
{
    if(Poured>=4||Full.Num()!=5)return;
    UStaticMeshComponent* Jug=Held.FindChecked(TEXT("Jar")).Get();
    // Use the actual base of the pottery. Spot() here hits the top of
    // its collision a second time. Keep this jug through all four trips.
    const FVector Source=Full[bJar?Poured+1:0]->GetComponentLocation();
    const FVector Way=(Source-Here).GetSafeNormal2D();
    const double GapCm=FVector::Dist2D(Source,Here);
    const double Rim=bJar?0.:93.;
    const bool Near=GapCm<(bJar?190.:240.);
    Goal=bJar?FString(TEXT("Pour it into the next stone jar, round the corner of the yard")):
        FString::Printf(TEXT("Fill the big water jars: %d of 4"),Poured);
    const bool Working=Near&&H.bHold&&!Me->bRiding&&!Me->bSwims;
    const TCHAR* Action=bJar?TEXT("Hold E   Pour"):TEXT("Hold E   Draw water");
    if(Near)Prompt=Action;
    // Approach on foot. Keep the camera independent of the turn. Let go
    // of the input to disengage, including part-way through alignment.
    const float Aim=Way.Rotation().Yaw;
    if(Working)
    {
        Me->BearLoad(Aim,0.f);
        Me->ConsumeMovementInputVector();
        if(GapCm>Rim+(bJar?76.:68.))
        {
            Me->AddMovementInput(Way,.29f);
            if(Meter<=0.f)Prompt=TEXT("Hold E   Step closer");
        }
        else Me->GetCharacterMovement()->StopMovementImmediately();
    }
    const float Yaw=Me->CarryYaw();
    const bool Aligned=!Me->bShoulder||FMath::Abs(FMath::FindDeltaAngleDegrees(Yaw,Aim))<18.f;
    const bool Reachable=GapCm<=Rim+(bJar?80.:72.);
    const float Seconds=bJar?1.26f:1.1f;
    if(Working&&Reachable&&(Aligned||!FApp::CanEverRender()))
        Meter=FMath::Min(1.f,Meter+Dt/Seconds);
    else Meter=FMath::Max(0.f,Meter-Dt*1.7f);
    if(Meter>0||Working){Bar=Meter;BarLow=BarHigh=0;}
    const float T=Meter;
    // Keep both palms on the same piece of pottery while walking, lifting
    // and tipping. The model's handles are on local X, 20 cm from centre.
    const FRotator Facing(0,Me->bShoulder?Yaw:Working?Aim:Yaw,0);
    const FVector Front=Facing.Vector(),Right=Facing.RotateVector(FVector::RightVector);
    const bool First=!bJar&&Poured==0;
    const double Radius=12.7; // 20.5 cm scaled to the 62% jug
    const double Turn=FMath::SmoothStep(.08f,.49f,T)*(1.f-FMath::SmoothStep(.69f,.98f,T));
    FVector Centre=Here+Front*40.+FVector(0,0,12);
    double Tilt=0.;
    float Grip=1.f;
    if(!bJar)
    {
        // The near edge of the well is within arm's reach. The former
        // transfer started out of reach in mid-air over the far bucket.
        const FVector Curb=Source-Way*Rim+FVector(0,0,94);
        const float Raise=FMath::SmoothStep(.26f,.89f,T);
        const double Draw=First?1.-Raise:Turn;
        Centre=FMath::Lerp(Centre,Curb,Draw);
        Centre.Z+=4.*Draw*(1.-Draw)*8.;
        if(First)Grip=FMath::SmoothStep(.02f,.31f,T);
        else Tilt=22.*Turn;
    }
    else
    {
        // The lip swings forward around a point between the palms. During
        // the pour the hands stay beside the belly, not at the destination.
        Tilt=112.*Turn;
        const double Reach=FMath::Clamp(GapCm-20.,34.,49.);
        Centre+=Front*((Reach-40.)*Turn)+FVector(0,0,12.*Turn);
    }
    const double Drop=(bJar&&Poured==3)?FMath::SmoothStep(.80f,1.f,T):0.;
    // The final jug stays beside the large jar instead of following the
    // player into the kitchen or vanishing as the task completes.
    if(Drop>0.)
    {
        const FVector Rest=Source-Way*41.+Right*31.+FVector(0,0,22);
        Centre=FMath::Lerp(Centre,Rest,Drop);
        Me->BearLoad(Aim,float(Drop)*.84f);
    }
    // Tilt about the carrier's lateral axis (local X on the vessel).
    const FQuat Tilted=FQuat(Right,FMath::DegreesToRadians(Tilt))*FRotator(0.,Facing.Yaw+90.,0.).Quaternion();
    const FVector Origin=Centre-Tilted.RotateVector(FVector(0,0,22.));
    if(!Jug->IsVisible()&&(Working||!First))
    {
        Jug->DetachFromComponent(FDetachmentTransformRules::KeepWorldTransform);
        Jug->SetVisibility(true,true);
    }
    if(Jug->IsVisible())
    {
        // Leave the first jug resting on the curb when the player backs off.
        if(!First||Working||Meter>0)
            Jug->SetWorldTransform(FTransform(Tilted,Origin,FVector(.62)));
        Me->GuideHands(Centre-Right*Radius,Centre+Right*Radius,Grip);
        if(Flag(TEXT("LakeContactAudit"))&&T>0)
            UE_LOG(LogTemp,Display,TEXT("LAKE jug trip=%d pour=%d hold=%.2f tilt=%.1f span=%.1f range=%.1f"),Poured,bJar,T,Tilt,Radius*2.,GapCm);
    }
    if(T<1.f)return;
    Meter=0;Bar=-1;
    if(!bJar){bJar=true;Me->Burden=.78f;return;}
    bJar=false;Me->Burden=.93f;
    if(++Poured<4)return;
    Me->Burden=1;
    Story->Go();Goal=TEXT("");UE_LOG(LogTemp,Display,TEXT("NIGHT the jars are full after %.0f s"),In);
}
void ABehindClosedDoors::Taken(const FHands& H,float Dt)
{
    FLakePerson &A=*Who(TEXT("abiud")),&W=*Who(TEXT("hodiah")),&S1=*Who(TEXT("soldier")),&S2=*Who(TEXT("second")),&S3=*Who(TEXT("third"));
    if(In>.5f)Step=FMath::Max(Step,1);
    if(Step>=1&&Step<3)
    {
        // Out through his own gate between two of them, and down on his knees in the street.
        const FVector2D To=Taken0;const bool bHere=A.Go(Spot(To),120,Dt,12);const FVector F=A.Actor->GetActorRotation().Vector().RotateAngleAxis(90,FVector::UpVector),R=FVector(-F.Y,F.X,0);
        for(FLakePerson* P:{&S1,&S2}){const float Side=P==&S1?-1:1;P->Go(A.Feet()+R*Side*58-F*14,bHere?90:175,Dt,14);if(bHere)P->Face(A.Feet()+F*200,Dt);}
        if(Step==1&&(bHere||In>6)){Step=2;Story->Begin(TEXT("bcd_dawn"),{TEXT("Who told them? Who"),TEXT("No visits. Not until")});bQuiet=false;}
        if(Step==2&&Story->Holding(TEXT("Who told them? Who"))&&W.Go(Spot(Ropes),330,Dt,14,true)){Step=3;Story->Go();}
    }
    if(Step>=3)
    {
        // They take him off down the lane, and she stays on the ground until somebody lifts her.
        const FVector2D Off[]={{50,69.6},{40,69.4}};const int32 K=FMath::Clamp(int32(Sips),0,1);if(In>0&&(Sips<2)){Sips=FMath::Max(Sips,0.f);if(A.Go(Spot(Off[K]),128,Dt,30))Sips+=1;}else A.Hide(true);
        const FVector F=(Spot(Off[K])-A.Feet()).GetSafeNormal2D(),R(-F.Y,F.X,0);if(A.Shown()){S1.Go(A.Feet()-R*58-F*10,190,Dt,14);S2.Go(A.Feet()+R*58-F*10,190,Dt,14);S3.Go(A.Feet()-F*190,190,Dt,20);}else{S1.Hide(true);S2.Hide(true);S3.Hide(true);}
        if(Step==3){W.Act(TEXT("Kneel"));W.Stand(Spot(Ropes)-FVector(0,0,Knees),YawTo(Ropes,Taken0));if(bPicked&&Story->Picked.Contains(TEXT("wife up"))){Step=4;W.Stand(Spot(Ropes),YawTo(Ropes,Stands()));W.Act(TEXT("Idle"));}}
        else W.Face(Here,Dt);
        if(Story->Speaker==TEXT("salome")||Story->Speaker==TEXT("townsman"))if(FLakePerson* P=Who(*Story->Speaker))P->Face(Here,Dt);
    }
    else S3.Face(A.Feet(),Dt);
}
void ABehindClosedDoors::Play(const FHands& H,float Dt)
{
    FLakePerson* S=Who(TEXT("shelamzion"));FLakePerson* T=Who(TEXT("tamar"));
    switch(Stage)
    {
    case Gate:
        if(Phase==0&&In>1.2f){Phase=1;Story->Begin(TEXT("bcd_gate"),{TEXT("Good. Not long"),TEXT("You came! Shelamzion"),TEXT("Ten years of service")});bQuiet=false;}
        if(T->Doing!=TEXT("Kneel")){T->Act(TEXT("Kneel"));T->Stand(Spot(Pots)-FVector(0,0,Knees*.72f),YawTo(Pots,PotAt));}
        if(Phase==1&&Story->Holding(TEXT("You came! Shelamzion"))){Goes(Yard);break;}
        if(Phase>=1&&Story->Holding(TEXT("Good. Not long")))
        {
            if(!bIn){Goal=TEXT("Follow her to the cistern");const bool bBehind=bJar||Poured||Gap(Metres(S->Feet()))<6.5f;if(bBehind?Walks(*S,Watch,185,Dt):(S->Act(TEXT("Idle")),S->Face(Here,Dt),false))bIn=true;if(Poured<4&&(bJar||Poured||Gap(Cistern)<4))Water(H,Dt);}
            else{S->Face(Here,Dt);if(Poured<4)Water(H,Dt);}
        }
        else S->Face(Here,Dt);
        break;
    case Yard:
        S->Face(Here,Dt);
        if(Phase==0)
        {
            Goal=TEXT("Find Tamar in the kitchen yard");if(Gap(Pots)<7||(Gap(Passage)<2.5f&&Stands().Y>82))
            {
                Phase=1;Story->Go();T->Stand(Spot(Pots),T->Yaw());T->Act(TEXT("Idle"));UE_LOG(LogTemp,Display,TEXT("NIGHT Tamar sees him"));
            }
        }
        if(Phase==1)
        {
            // She runs up to him, and stays by him.
            Goal=TEXT("");const FVector F=(Here-T->Feet()).GetSafeNormal2D();if(FVector::Dist2D(T->Feet(),Here)>125&&!bWater)T->Go(Here-F*100,300,Dt,14,true);else{bWater=true;T->Act(TEXT("Idle"));T->Face(Here,Dt);if(FVector::Dist2D(T->Feet(),Here)>260)bWater=false;}
            if(Story->Holding(TEXT("Ten years of service"))){Phase=2;Goal=TEXT("Leave by the gate");}
        }
        if(Phase==2)
        {
            Goal=TEXT("Leave by the gate");if(Walks(*T,Pots,150*.8f,Dt)&&T->Doing!=TEXT("Kneel")){T->Act(TEXT("Kneel"));T->Stand(Spot(Pots)-FVector(0,0,Knees*.72f),YawTo(Pots,PotAt));}
            if(Stands().Y<76.4f){Goes(Window);Stands(*S,Passage,GateAt);}
        }
        break;
    case Window:
        if(T->Doing!=TEXT("Kneel")){T->Act(TEXT("Kneel"));T->Stand(Spot(Pots)-FVector(0,0,Knees*.72f),YawTo(Pots,PotAt));}
        if(Phase==0)
        {
            // Voices, from the slot beside the gate.
            Goal=TEXT("Voices, from the high window beside the gate. Go closer");if(Gap(Under)<1.9f){Phase=1;Goal=TEXT("");Story->Begin(TEXT("bcd_overhear"),{TEXT("Not here. Not like"),TEXT("Abiud! What")});bQuiet=false;UE_LOG(LogTemp,Display,TEXT("NIGHT under the window"));}
        }
        if(Phase==1&&Story->Holding(TEXT("Not here. Not like"))){const FVector F=(S->Feet()-Here).GetSafeNormal2D();if(S->Go(Here+F*95,240,Dt,14)){Phase=2;Story->Go();}}
        if(Phase==2){S->Face(Here,Dt);if(Story->Holding(TEXT("Abiud! What")))Phase=3;}
        if(Phase==3){After+=Dt;Walks(*S,Passage,170,Dt);if(After>2.2f)Enter(Dawn);}
        break;
    case Dawn:Taken(H,Dt);if(Step>=3&&Story->Holding(TEXT("No visits. Not until"))){After+=Dt;if(After>2)Enter(Refused);}break;
    case Refused:
        S->Face(Here,Dt);if(Phase==0&&In>1.8f){Phase=1;Story->Begin(TEXT("bcd_door"),{});bQuiet=false;}
        if(Phase==1&&Rested(1.2f)){Phase=2;In=0;S->Hide(true);}
        if(Phase==2&&In>1)Ends(16.6f);
        break;
    }
}
FString ABehindClosedDoors::Outcome() const {return FString::Printf(TEXT("%s, heard the price %d"),Poured?TEXT("carried water"):TEXT("let straight in"),Story->Is(TEXT("bcd_heard_price")));}

void ABehindClosedDoors::Plays(FHands& H,float Dt)
{
    switch(Stage)
    {
    case Gate:
        if(Story->Holding(TEXT("Good. Not long")))
        {
            if(Poured>=4)break;
            const FVector2D To=bJar?Jars[Poured]+FVector2D(Poured==3?-.8:.2,1.1):Cistern+FVector2D(1.5,-.7);if(Gap(To)>.7f&&Meter<=0.f&&Gap(bJar?Jars[Poured]:Cistern)>(bJar?1.42f:1.9f))Drive(To);else{Gaze=Spot(bJar?Jars[Poured]:Cistern)+FVector(0,0,55);H.bHold=true;}
        }
        else Eyes(TEXT("shelamzion"));
        break;
    case Yard:if(Phase==0){if(Gap(Passage+FVector2D(.4,2.6))>1.2f)Drive(Passage+FVector2D(.4,2.6));}else if(Phase==1)Eyes(TEXT("tamar"),100);else Drive(Outside);break;
    case Window:if(Phase==0){if(Gap(Under)>1.2f)Drive(Under);}else if(Phase==1)Gaze=Story->Picked.Contains(TEXT("look for Tamar"))?Spot(Pots)+FVector(0,0,70):Spot(SlotAt)+FVector(0,0,215);else Eyes(TEXT("shelamzion"));break;
    case Dawn:if(Step<3)Gaze=Who(TEXT("abiud"))->Feet()+FVector(0,0,125);else if(Story->Speaker==TEXT("hodiah")||Story->Speaker==TEXT("player")||Story->Speaker.IsEmpty())Gaze=Who(TEXT("hodiah"))->Feet()+FVector(0,0,Step==3?130:140);else Eyes(TEXT("hodiah"));break;
    case Refused:Eyes(TEXT("shelamzion"));break;
    }
}
