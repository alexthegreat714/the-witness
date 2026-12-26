#include "TwoOrThreeWitnesses.h"
#include "LakeRegion.h"
#include "LakeStory.h"
#include "Townsfolk.h"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/PlayerController.h"

namespace
{
    enum{Court,Boatyard,Night,Yard,AtDoor,Hurt,Hearing};
    // In town metres: Yoezer's courtyard, the boats on the shore, and Tobi's house with its gate to the south.
    const FVector2D Shade(-48.2,42.3),Hull(133.6,7.6),Works(131.4,9.4),DoorAt(105.58,34.5),Inner(106.4,36.5),OldBed(107.7,38.1),Outside(105.6,31.6),GateIn(107,23.6),GateOut(107.2,19.5);
    const TCHAR* Three[]={TEXT("shobal"),TEXT("second"),TEXT("third")};
    const FLakeMood Late=LakeMood(24,12,6,.34f,1.1f,-1.2f,1,0,.05f,0);
}
void ATwoOrThreeWitnesses::Begins()
{
    for(const TCHAR* N:{TEXT("S3 Yoezer"),TEXT("H9 Tobi")})Away.Add(N);
}
void ATwoOrThreeWitnesses::Arrange()
{
    Leaf=nullptr;Bolt=nullptr;
    const auto Old=[&](FVector2D At,FVector2D Faces)->FLakePerson&{return Bring(TEXT("tobi"),TEXT("Cook"),TEXT("Elder"),At,Faces,{TEXT("Sit"),TEXT("Kneel")});};
    const auto Judge=[&]{FLakePerson& Y=Bring(TEXT("yoezer"),TEXT("Clerk"),TEXT("Yoezer"),Shade,Shade+FVector2D(3,-1.6),{TEXT("Sit")});Set(TEXT("Stool"),Shade,Shade+FVector2D(3,-1.6));Sits(Y,Shade,Shade+FVector2D(3,-1.6));};
    const auto Men=[&]
    {
        for(int32 I=0;I<3;++I)
        {
            const bool bNew=!Who(Three[I]);FLakePerson& P=Bring(Three[I],I?TEXT("Salter"):TEXT("Clerk"),I==2?TEXT("Villager"):TEXT("Rags"),GateOut+FVector2D(1.1*(I-1),-.8*I),Outside,I?TArray<const TCHAR*>{TEXT("Run"),TEXT("Punch"),TEXT("Hit"),TEXT("Fall")}:TArray<const TCHAR*>{TEXT("Run"),TEXT("Punch"),TEXT("Hit")});
            if(bNew){P.Wear(TEXT("RagHood"),TEXT("head"),{0,1.5,6.5});P.Wear(TEXT("Club"),TEXT("hand_r"),{0,8,-6});}
        }
    };
    switch(Stage)
    {
    case Court:Crowd(true,9.4f);Light=TownSky(9.4f);Judge();Put(Shade+FVector2D(4.4,-2.2),Who(TEXT("yoezer"))->Feet()+FVector(0,0,115));Says(TEXT("Yoezer's courtyard, in the morning"));break;
    case Boatyard:
        {
            Crowd(true,16.4f);Light=TownSky(16.4f);FLakePerson& T=Old(Works,Hull);T.Act(TEXT("Kneel"));T.Stand(Spot(Works)-FVector(0,0,Knees),YawTo(Works,Hull));Set(TEXT("BasketEmpty"),Works+FVector2D(-1.1,-.3),Hull);Set(TEXT("Roller"),Works+FVector2D(-.6,1.5),Hull+FVector2D(4,2));
            Put({117,15},T.Feet()+FVector(0,0,130));Says(TEXT("The boats, that afternoon"),TEXT("Find someone who saw Abiud. The men who work on the shore see everything"));
        }
        break;
    case Night:
        {
            Crowd(true,23.4f);Light=Late;Lamp(Inner+FVector2D(-1.6,1.5),DoorAt,5,true);Set(TEXT("MatReed"),OldBed,OldBed+FVector2D(1,0));FLakePerson& T=Old(OldBed,DoorAt);Sits(T,OldBed,DoorAt);Men();for(const TCHAR* N:Three)Who(N)->Hide(true);
            Put(Inner+FVector2D(-.3,.2),FVector(Town(DoorAt),Spot(Inner).Z+110));bLeaves=false;Says(TEXT("Tobi's house, in the middle of the night"),TEXT("Keep awake"));
        }
        break;
    case Hurt:
        {
            Crowd(true,1.2f);Light=Late;Lamp(Inner+FVector2D(-1.6,1.5),DoorAt,5,true);FLakePerson& T=Old(OldBed,DoorAt);T.Act(TEXT("Kneel"));T.Stand(Spot(OldBed)-FVector(0,0,Knees),YawTo(OldBed,Inner));T.Wear(TEXT("ArmRag"),TEXT("lowerarm_r"),{0,0,0});Set(TEXT("StoneJar"),OldBed+FVector2D(-.9,-.7),DoorAt);Set(TEXT("Shards"),OldBed+FVector2D(-1.5,-1),DoorAt);
            Put(Inner,T.Feet()+FVector(0,0,120));Says(TEXT("They are gone, and too late"));
        }
        break;
    case Hearing:
        {
            Crowd(true,8.3f);Light=TownSky(8.3f);Judge();FLakePerson& E=Bring(TEXT("elder"),TEXT("Salter"),TEXT("Elder"),Shade+FVector2D(.7,-2.3),Shade+FVector2D(3.4,-2),{TEXT("Sit")});Set(TEXT("Stool"),Shade+FVector2D(.7,-2.3),Shade);Sits(E,Shade+FVector2D(.7,-2.3),Shade+FVector2D(4,-1.6));
            FLakePerson& O=Bring(TEXT("other"),TEXT("Widow"),TEXT("Pedaiah"),Shade+FVector2D(1.3,1.7),Shade+FVector2D(3.6,-.4),{TEXT("Sit")});Stands(O,Shade+FVector2D(1.3,2.1),Shade+FVector2D(3.6,-.8));
            Old(Shade+FVector2D(3.3,-.4),Shade);Put(Shade+FVector2D(4.6,-2.6),Spot(Shade)+FVector(0,0,130));Says(TEXT("Yoezer's courtyard, before the elders"));
        }
        break;
    }
}
void ATwoOrThreeWitnesses::Comes(float Dt)
{
    // Across the yard, and up to the door.
    for(int32 I=0;I<3;++I)
    {
        FLakePerson& P=*Who(Three[I]);if(!P.Shown())P.Hide(false);
        const FVector2D To=bLeaves?GateOut+FVector2D(1.4*(I-1),-2):Outside+FVector2D(1.5*(I-1),I==0?.5:-.9);if(Walks(P,To,bLeaves?250:140,Dt,false)){if(bLeaves)P.Hide(true);else{P.Act(TEXT("Idle"));P.Face(Spot(DoorAt),Dt);}}
    }
}
void ATwoOrThreeWitnesses::Bars(const FHands& H,float Dt)
{
    // Three men against one door. Leaning on it all the time wears him out.
    const bool bLeans=H.bHold&&Breath>.02f&&Gap(Metres(Shut.GetLocation()))<2.6f;Breath=FMath::Clamp(Breath+(bLeans?-.30f:.34f)*Dt,0.f,1.f);Heave-=Dt;Jolt=FMath::Max(0.f,Jolt-3*Dt);
    if(Heave<=0)
    {
        ++Heaves;Heave=FMath::FRandRange(2.7f,3.7f);Jolt=1;Holdout-=bLeans?.035f:.25f;Dark=FMath::Max(Dark,bLeans?.12f:.4f);if(!bLeans){Hint=TEXT("The bar is splitting");HintLeft=1.6f;}UE_LOG(LogTemp,Display,TEXT("NIGHT heave %d, the door has %.2f left"),Heaves,Holdout);
        Who(Three[Heaves%2])->Act(TEXT("Idle"));Who(Three[Heaves%2])->Act(TEXT("Punch"),false);
    }
    else if(Heave<.95f){Hint=TEXT("They are running at it");HintLeft=.2f;}
    if(Leaf.IsValid())Leaf->SetWorldTransform(FTransform(FRotator(0,2.4f*Jolt*FMath::Sin(Clock*55),0),FVector::ZeroVector)*Shut);
    Goal=TEXT("Hold the door until they give up");Prompt=TEXT("Hold E   Lean on the door when they run at it");GaugeName=TEXT("The door");Gauge=FMath::Max(Holdout,.01f);Bar=Breath;BarLow=BarHigh=0;
}
void ATwoOrThreeWitnesses::Play(const FHands& H,float Dt)
{
    switch(Stage)
    {
    case Court:if(Tells(TEXT("tw_yoezer"),1.2f))Enter(Boatyard);break;
    case Boatyard:
        {
            FLakePerson& T=*Who(TEXT("tobi"));const float D=FVector::Dist2D(T.Feet(),Here);
            if(Phase==0)
            {
                // He leans into the plane and back.
                T.Stand(Spot(Works)-FVector(0,0,Knees)+T.Actor->GetActorForwardVector()*(9*FMath::Sin(Clock*2.6f)),YawTo(Works,Hull));
                if(D<330){Phase=1;Story->Begin(TEXT("tw_witness"),{});bQuiet=false;Goal.Reset();ShotAt=In+1.6f;}
            }
            else
            {
                if(Phase==1&&(Story->Words.Contains(TEXT("how many children"))||(bPicked&&Story->Picked.Contains(TEXT("stay with you"))))){Phase=2;Stands(T,Works,Works+FVector2D(-1,.6));}
                if(Phase==1&&Story->Speaker!=TEXT("tobi"))T.Stand(Spot(Works)-FVector(0,0,Knees)+T.Actor->GetActorForwardVector()*(9*FMath::Sin(Clock*2.6f)),T.Yaw());
                if(Phase==2)T.Face(Here,Dt);if(Rested(1.4f))Enter(Night);
            }
        }
        break;
    case Night:
        {
            if(Phase==0&&In>4.2f){Phase=1;Hint=TEXT("Footsteps in the yard");HintLeft=3;Goal.Reset();}
            if(Phase>=1)Comes(Dt);
            if(Phase==1&&In>11){Phase=2;Story->Begin(TEXT("tw_night"),{TEXT("...Another night"),TEXT("The fisherman's boy")});bQuiet=false;ShotAt=In+1;}
            if(Phase==2&&bPicked)
            {
                const FString& P=Story->Picked;Way=P.Contains(TEXT("Step out"))?TEXT("out"):P.Contains(TEXT("bar the door"))?TEXT("barred"):TEXT("loud");Phase=3;After=0;
                if(Way==TEXT("out")){Dark=1;for(int32 I=0;I<3;++I)Stands(*Who(Three[I]),Outside+FVector2D(1.7*(I-1),I?-2.2:-1.5),DoorAt);Put(DoorAt+FVector2D(.2,-1.5),Who(Three[0])->Feet()+FVector(0,0,140));Arm(TEXT("Club"));Street({GateOut,{96,20}});}
                if(Way==TEXT("barred"))
                {
                    const FVector A=FVector(Town(DoorAt),Spot(Inner).Z);const float Yaw=YawTo(FVector2D(104.76,34.29),FVector2D(105.58,34.5));Shut=FTransform(FRotator(0,Yaw,0),A-FRotator(0,Yaw,0).Vector()*47.5f);Leaf=Piece(TEXT("Door"),RootComponent,Shut);Leaf->SetCollisionProfileName(TEXT("BlockAll"));Props.Add(Leaf.Get());
                    UStaticMeshComponent* B=Piece(TEXT("Staff"),Leaf.Get(),FTransform(FRotator(-90,0,0),FVector(-32,9,104),FVector(1.6f,1.6f,.96f)));Bolt=B;Props.Add(B);Dark=1;Holdout=Breath=1;Heave=3.2f;Heaves=0;Jolt=0;Goes(AtDoor);
                }
            }
            if(Phase==3&&Way==TEXT("out")){if(Story->Holding(TEXT("The fisherman's boy"))){if((After+=Dt)>.5f){Story->Go();bQuiet=false;}}else if(Rested(.5f)){Foes={FLakeFoe(Three[0],4),FLakeFoe(Three[1],3),FLakeFoe(Three[2],3)};for(FLakeFoe& G:Foes)G.Runs=GateOut+FVector2D(0,-3);Downs=0;Goes(Yard);}}
            if(Phase==3&&Way==TEXT("loud"))
            {
                // One lamp after another.
                if(Story->Holding(TEXT("...Another night"))&&(After+=Dt)>1.2f)
                {
                    Phase=4;After=0;Street({GateOut,{96,20},{118,20},{91,11.4}});const FVector2D Lit(107.4,21.4);FLakePerson& N=Bring(TEXT("neighbor"),TEXT("Salter"),TEXT("Neighbor"),Lit,Outside);if(!N.Torch.IsValid())N.Wear(TEXT("Torch"),TEXT("hand_r"),{0,5,0});Brand(TEXT("neighbor"),22,true);Stands(Bring(TEXT("second_neighbor"),TEXT("Widow"),TEXT("Neighbor"),Lit+FVector2D(-1.2,-.4),Outside),Lit+FVector2D(-1.2,-.4),Outside);ShotAt=In+1.2f;
                }
            }
            if(Phase==4){for(const TCHAR* N:{TEXT("shobal"),TEXT("second")})Who(N)->Face(Spot(GateOut),Dt);if((After+=Dt)>2.4f){Phase=5;Story->Go();bQuiet=false;}}
            if(Phase==5&&Rested(.4f)){bLeaves=true;if(!Who(TEXT("third"))->Shown()||In>70)Enter(Hearing);}
        }
        break;
    case Yard:
        if(Brawl(H,Foes,Dt,nullptr,1)&&Phase==0){Phase=1;After=0;Disarm();}
        if(Phase==0&&Downs>0){Phase=2;Disarm();Way=TEXT("hurt");Enter(Hurt);}
        if(Phase==1&&(After+=Dt)>3.4f)Enter(Hearing);
        break;
    case AtDoor:
        Comes(Dt);if(bLeaves){Goal.Reset();if((After+=Dt)>5)Enter(Hearing);break;}
        Bars(H,Dt);
        if(Holdout<=0){Way=TEXT("hurt");Dark=1;UE_LOG(LogTemp,Display,TEXT("NIGHT the door gives way after %.0f s"),In);Enter(Hurt);}
        else if(In>34){bLeaves=true;After=0;Hint=TEXT("They have had enough");HintLeft=3;UE_LOG(LogTemp,Display,TEXT("NIGHT the door has held, %.2f left"),Holdout);}
        break;
    case Hurt:if(Tells(TEXT("tw_witness_hurt"),1))Enter(Hearing);break;
    case Hearing:
        {
            FLakePerson& T=*Who(TEXT("tobi"));T.Face(Spot(Shade),Dt);if(Phase==0&&In>1.4f){Phase=1;Story->Begin(TEXT("tw_hearing"),{});bQuiet=false;ShotAt=In+1.6f;}
            if(Phase==1&&Rested(2.4f))Ends(9.5f);
        }
        break;
    }
}
FString ATwoOrThreeWitnesses::Outcome() const {return FString::Printf(TEXT("%s, vouched %d, witness safe %d, struck %d"),*Way,Story->Is(TEXT("tw_vouched")),Story->Is(TEXT("tw_witness_safe")),Blows0);}

void ATwoOrThreeWitnesses::Plays(FHands& H,float Dt)
{
    static const bool bStray=Flag(TEXT("LakeStray"));
    switch(Stage)
    {
    case Court:Eyes(TEXT("yoezer"));break;
    case Boatyard:{const FLakePerson& T=*Who(TEXT("tobi"));Gaze=T.Feet()+FVector(0,0,T.Doing==TEXT("Kneel")?145:150);if(FVector::Dist2D(T.Feet(),Here)>250)Drive(Works+FVector2D(-1.9,1.1));}break;
    case Night:if(Phase<3)Gaze=FVector(Town(DoorAt),Spot(Inner).Z+110);else Eyes(Way==TEXT("loud")&&Phase>=4&&Phase<5?TEXT("neighbor"):TEXT("shobal"));break;
    case Yard:if(bStray){Gaze=Who(Three[0])->Feet()+FVector(0,0,130);}else Boxes(H,Foes);break;
    case AtDoor:Gaze=Shut.GetLocation()+FVector(0,0,115);if(!bLeaves&&Gap(Metres(Shut.GetLocation()))>1.5f)Drive(DoorAt+FVector2D(.3,1.2));H.bHold=!bStray&&Heave<.9f;break;
    case Hurt:Eyes(TEXT("tobi"));break;
    case Hearing:Eyes(TEXT("tobi"));break;
    }
}
