#include "OneNightOnly.h"
#include "LakeRegion.h"
#include "LakeStory.h"
#include "LakeStoryMotion.inl"
#include "Townsfolk.h"
#include "Camera/CameraComponent.h"
#include "Components/DynamicMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/PlayerController.h"

namespace
{
    enum{Evening,Smoke,Raid,Records,Counting,Lane,Wall,Escape,Rocks,Harbor,Rowing,Informs,Dawn};
    // In town metres: the storehouse with its two rooms, the lane behind it, Avtalion's house, and the jetty.
    const FVector2D Shore(-42.4,-5.6),Home(-21.4,18.6),Store(-95,62),GateAt(-96.6,55.2),RoomDoor(-92.15,64.6),Rack(-94.85,66.15),Private(-97.85,64.6),Back(-98.2,70.5),HisWall(-58.35,76.9),HisGate(-58.4,82),Kitchen(-60.4,86.6),HerDoor(-65.1,85.9),
        LaneEnd(-112,50.6),Away0(-13,46.6),Foot(-66.2,14.6),JettyEnd(-66.2,-.1),BoatAt(-63.2,-3.2),Beach(-44,-13),TanYard(180.4,58.2),Bed(64.4,115.7),HerStool(63.0,115.4),Threshold0(62.8,112.0),Shade(-48.2,42.3);
    const FVector2D Crew[]={{-103.2,57.6},{-104.3,59.2},{-103.6,61}},RocksM(1450.6,430);
    const FVector Bench(-150,0,32);
    const FLakeMood Moonlit=LakeMood(24,12,6,.4f,1.2f,-1.1f,1,0,.05f,0),Dusk=TownSky(18.75f);
    bool Any(const ULakeStory& S,std::initializer_list<const TCHAR*> Of){for(const TCHAR* K:Of)if(S.Past.Contains(K))return true;return false;}
}
void AOneNightOnly::Begins()
{
    for(const TCHAR* N:{TEXT("W1 Yair"),TEXT("W1 Shelamzion"),TEXT("W1 Gedaliah"),TEXT("W1 Pedaiah"),TEXT("H15 Pashhur"),TEXT("S3 Yoezer"),TEXT("E1 Shiphrah"),TEXT("E1 Natan"),TEXT("X3 Judah")})Away.Add(N);
    bLaw=Any(*Story,{TEXT("By the Letter of the Law"),TEXT("Between the Lines"),TEXT("Fair Share"),TEXT("Two or Three Witnesses")});bOut=Any(*Story,{TEXT("Out of Sight"),TEXT("Nobody Home")});
    Story->RememberInformer();
    Informer=Story->Informer;
    if(Story->BoatHome())Story->Mark(TEXT("on_boat_taken"),true);
    else MakeBoat(Ours,TEXT("BoatMoored"),1);
    Holds(TEXT("Torch"),FTransform(FRotator(12,-8,0),FVector(52,24,-44)));Holds(TEXT("RecordChest"),FTransform(FRotator(0,90,0),FVector(62,0,-58),FVector(.8f)));
}
FLakePerson& AOneNightOnly::Eleazar(FVector2D At,FVector2D Faces)
{
    const bool bNew=!Who(TEXT("eleazar"));FLakePerson& E=Bring(TEXT("eleazar"),TEXT("Clerk"),nullptr,At,Faces,{TEXT("Run"),TEXT("Punch"),TEXT("Hit"),TEXT("Sit"),TEXT("Kneel")});if(bNew)E.Wear(TEXT("Knife"),TEXT("pelvis"),{-15,9,6});return E;
}
FLakePerson& AOneNightOnly::Tamar(FVector2D At,FVector2D Faces){return Bring(TEXT("tamar"),TEXT("Miriam"),TEXT("Tamar"),At,Faces,{TEXT("Run"),TEXT("Sit"),TEXT("Kneel")},.72f);}
void AOneNightOnly::Burns(const FVector& Foot0,float Wide,float High,float Candelas)
{
    for(int32 I=0;I<3;++I)Plume(TEXT("M_Flame"),Wide*(1-.16f*I),High*(1-.2f*I),Foot0+FVector((I-1)*Wide*.32f,(I%2?.22f:-.12f)*Wide,-6),I*.37f);
    Glow(Foot0+FVector(0,0,High*.45f),Candelas,Wide*.9f,true);
}
void AOneNightOnly::Blaze()
{
    const FVector F=Spot(Store+FVector2D(3,-5));Burns(F+FVector(0,0,320),420,560,900);Lamps.Last()->SetAttenuationRadius(5200);Plume(TEXT("M_Smoke"),2600,7600,F+FVector(0,0,300),.10f);
}
void AOneNightOnly::Runs(std::initializer_list<FVector2D> Line,int32 Count,float Wide)
{
    TArray<FVector> P;const TArray<FVector2D> L(Line);for(int32 I=0;I+1<L.Num();++I){const int32 N=FMath::Max(1,FMath::RoundToInt(FVector2D::Distance(L[I],L[I+1])));for(int32 K=0;K<N;++K)P.Add(Spot(FMath::Lerp(L[I],L[I+1],double(K)/N)));}
    if(ALakeThrong* T=Throng())T->Stream(P,Count,Wide,[](float){return 2.1f;},61);
}
void AOneNightOnly::Shouts(int32 Which){Story->Count(TEXT("on_line"),Which);Story->Begin(TEXT("on_shout"),{});}
void AOneNightOnly::Arrange()
{
    const TCHAR* Names0[]={TEXT("menahem"),TEXT("avner")};
    switch(Stage)
    {
    case Evening:
        {
            Crowd(true,18.7f);Light=TownSky(18.7f);FLakePerson& E=Eleazar(Shore,Shore+FVector2D(-2,-3));E.Act(TEXT("Kneel"));E.Stand(Spot(Shore)-FVector(0,0,Knees),YawTo(Shore,Shore+FVector2D(-1.4,-2)));
            Put(Shore+FVector2D(-3.6,2.2),E.Feet()+FVector(0,0,110));Says(TEXT("The shore, at evening"));
        }
        break;
    case Smoke:
        {
            Crowd(true,1.4f);Light=Moonlit;Blaze();Runs({{-24,18.8},{-36,18.8},{-45.6,24.8},{-55.2,34.4},{-62,41.6},{-79,42},{-88.8,43.4},{-96,50.6},{-108,50.4},{-120,50}},30,2.1f);
            Eleazar(Crew[0],Crew[0]+FVector2D(3,-6));Bring(TEXT("menahem"),TEXT("Cook"),TEXT("Menahem"),Crew[1],Crew[0]+FVector2D(3,-6),{TEXT("Run")});Bring(TEXT("avner"),TEXT("Salter"),TEXT("Avner"),Crew[2],Crew[0]+FVector2D(3,-6),{TEXT("Run"),TEXT("Punch"),TEXT("Hit"),TEXT("Fall")});
            if(bLaw){Bring(TEXT("yair"),TEXT("Clerk"),TEXT("Yair"),Back,Back+FVector2D(-4,1),{TEXT("Run")});UStaticMeshComponent* D=Set(TEXT("Door"),Back+FVector2D(.05,-.98),Back+FVector2D(.05,4));D->SetWorldRotation(FRotator(0,YawTo(Back,Back+FVector2D(1,.2)),0));Lamp(Back+FVector2D(1.2,-.3),Back,3,false);}
            Street({HisWall,{-45,30},{-70,42}});Glow(Spot(HisWall)+FVector(0,0,230),9,18,false);Put(Home,Spot(Store)+FVector(0,0,900));Says(TEXT("The second watch"),TEXT("There is the smoke"));ShotAt=2.4f;
        }
        break;
    case Raid:
        {
            Crowd(true,1.6f);Light=Moonlit;Said=0;Beaten=0;
            // The barley store at the end of the yard is already alight.
            const FVector F=Spot(Store+FVector2D(4,-5.2));Set(TEXT("StrawHeap"),Store+FVector2D(4,-5.2),Store,0,true,1.1f);Burns(F+FVector(0,0,40),230,330,60);Burns(F+FVector(-90,130,60),160,240,24);Plume(TEXT("M_Smoke"),1100,2600,F+FVector(0,0,120),.12f);
            Set(TEXT("ScrollRack"),Rack,Rack+FVector2D(1,0),5,true);Set(TEXT("BasketScrolls"),{-90.72,66.05},Rack,5);Set(TEXT("RecordChest"),{-90.9,67.6},{-93,67.6},5,true);Set(TEXT("RecordChest"),{-92.1,68.2},{-92.1,66},5,true);Set(TEXT("ShutterLamp"),{-90.6,65.2},Rack,120);Glow(Spot({-90.9,65.4})+FVector(0,0,130),5,12,false);
            FLakePerson& E=Eleazar(Store+FVector2D(-3.4,.4),GateAt);Bring(TEXT("menahem"),TEXT("Cook"),TEXT("Menahem"),GateAt+FVector2D(.2,2.6),GateAt,{TEXT("Run")});Bring(TEXT("avner"),TEXT("Salter"),TEXT("Avner"),Store+FVector2D(-2.8,-2.8),RoomDoor,{TEXT("Run"),TEXT("Punch"),TEXT("Hit"),TEXT("Fall")});
            Bring(TEXT("gedaliah"),TEXT("Salter"),TEXT("Gedaliah"),Store+FVector2D(2.2,.4),Store+FVector2D(-4,0),{TEXT("Run"),TEXT("Punch"),TEXT("Hit"),TEXT("Fall")},1.04f);Bring(TEXT("guard"),TEXT("Clerk"),TEXT("Pallu"),Store+FVector2D(3,-1.6),Store+FVector2D(-4,0),{TEXT("Run"),TEXT("Punch"),TEXT("Hit"),TEXT("Kneel")});
            Bring(TEXT("drunk"),TEXT("Salter"),TEXT("Zimri"),Store+FVector2D(1.4,-3.4),Store+FVector2D(-4,0),{TEXT("Run"),TEXT("Punch"),TEXT("Hit"),TEXT("Fall")});Bring(TEXT("drunk2"),TEXT("Clerk"),TEXT("Villager"),Store+FVector2D(3.6,1.4),Store+FVector2D(-4,0),{TEXT("Run"),TEXT("Punch"),TEXT("Hit"),TEXT("Kneel")});Set(TEXT("Amphora"),Store+FVector2D(2.6,-3.9),Store);Set(TEXT("Bowl"),Store+FVector2D(1.9,-4.0),Store);
            Foes={FLakeFoe(TEXT("gedaliah"),4),FLakeFoe(TEXT("guard"),3),FLakeFoe(TEXT("drunk"),1),FLakeFoe(TEXT("drunk2"),1)};Foes[2].Beat=2.4f;Foes[3].Beat=2.8f;Friends={FLakeFoe(TEXT("eleazar"),6),FLakeFoe(TEXT("avner"),5)};
            Arm(TEXT("Club"));Put(Store+FVector2D(-4.2,-1.2),Who(TEXT("gedaliah"))->Feet()+FVector(0,0,130));Says(TEXT("Over the wall"),TEXT("Get the guards out of the way"));ShotAt=2.6f;
        }
        break;
    case Counting:
        {
            // The little room on the other side of the wall, where nobody but his father comes.
            Light=Moonlit;Breath=1;Set(TEXT("RecordChest"),{-96.6,66.3},{-99,66.6},2);Set(TEXT("ScrollRack"),{-100,66.4},{-97,66.4},2,true);Set(TEXT("Stool"),{-97.2,68.2},Private);Lamp({-99.6,68.4},Private,4,true);
            const FVector F=Spot(Private+FVector2D(.3,-3.4));Burns(F,190,300,70);for(int32 I=0;I<3;++I)Plume(TEXT("M_Smoke"),520+160*I,430,Spot({-98.6+1.1*I,65.7+.5*I})+FVector(0,0,60+30*I),.16f+.04f*I);
            Bring(TEXT("yair"),TEXT("Clerk"),TEXT("Yair"),{-99.0,67.4},{-96.6,66.3},{TEXT("Run"),TEXT("Kneel")});Put({-98.2,68.3},Spot({-96.8,66.2})+FVector(0,0,60));Says(TEXT("His father's private room"),TEXT("Take up the chest with the true accounts"));ShotAt=2;
        }
        break;
    case Lane:
        {
            Crowd(true,1.8f);Light=Moonlit;Blaze();Runs({{-60,71.4},{-79,71},{-94,71.2},{-102.4,69},{-102.6,54.4},{-108,50}},16,1.1f);Bring(TEXT("yair"),TEXT("Clerk"),TEXT("Yair"),Back+FVector2D(-1.4,.7),LaneEnd,{TEXT("Run")});
            Put(Back+FVector2D(.3,.4),Spot(LaneEnd)+FVector(0,0,130));Me->Burden=.62f;Says(TEXT("Behind the storehouse"),TEXT("Carry it out past the men with the water, to the end of the lane"));ShotAt=3;
            LiftFrom(TEXT("RecordChest"),FTransform(FRotator(0,Me->CarryYaw(),0),Me->GetActorLocation(),FVector(.8f)),.62f);
        }
        break;
    case Wall:
        {
            Crowd(true,1.6f);Light=Moonlit;Blaze();FLakePerson& W=Bring(TEXT("shelamzion"),TEXT("Widow"),TEXT("Slave"),Kitchen,Kitchen+FVector2D(-3,-2),{});if(!bTorch){W.Wear(TEXT("Lamp"),TEXT("hand_r"),{0,8,-2});bTorch=true;}Glow(W.Feet()+FVector(0,0,112),5,12,true);
            FLakePerson& T=Tamar(HerDoor+FVector2D(-1.3,0),Kitchen);T.Hide(true);Put({-63.6,84.2},W.Feet()+FVector(0,0,140));Says(TEXT("Avtalion's courtyard"));ShotAt=2;
        }
        break;
    case Rocks:
        {
            Light=Moonlit;Chart({1420,400},{1470,440});const FVector2D At=Map(RocksM.X,RocksM.Y);const bool bNew=!Who(TEXT("yose"));FLakePerson& Y=Bring(TEXT("yose"),TEXT("Clerk"),TEXT("Yose"),At,Map(1440,424));if(bNew)Y.Wear(TEXT("RagHood"),TEXT("head"),{0,1.5,6.5});Lamp(At+FVector2D(.9,.5),Map(1440,424),3,true);
            Put(Map(1438,427.6),Y.Feet()+FVector(0,0,140));Trod.Reset();if(!bCarries)Tamar(Metres(Me->GetActorLocation())+FVector2D(-1.1,.3),At);Says(TEXT("The Bethsaida road, before dawn"),TEXT("Take her to Yose"));ShotAt=4;
        }
        break;
    case Harbor:
        {
            Crowd(true,3.2f);Light=Moonlit;Blaze();SetBoat(Ours,BoatAt,BoatAt+FVector2D(0,-10));Ours.bShipped=true;Bring(TEXT("pashhur"),TEXT("Salter"),TEXT("Zimri"),JettyEnd,Foot,{TEXT("Run"),TEXT("Hit"),TEXT("Sit")}).bLaden=false;Over=0;bSplash=false;
            Put(Foot,Ours.Hull.Pos+FVector(0,0,40));Says(TEXT("The harbor, with everybody at the fire"),TEXT("There she is. Go out along the jetty"));ShotAt=2.5f;
        }
        break;
    case Informs:
        {
            Light=Moonlit;Crowd(true,3.8f);Disembark();
            if(Informer==TEXT("shiphrah"))
            {
                FLakePerson& P=Bring(*Informer,TEXT("Widow"),TEXT("Neighbor"),HerStool,Bed,{TEXT("Sit")});Sits(P,HerStool,Bed);Set(TEXT("Stool"),HerStool,Bed);Set(TEXT("MatRed"),Bed,Bed+FVector2D(1,0));FLakePerson& B=Bring(TEXT("natan"),TEXT("Salter"),TEXT("Villager"),Bed,HerStool,{},.98f);B.Lie(Spot(Bed)+FVector(0,0,13),Spot(Bed+FVector2D(1,0))-Spot(Bed),FVector::UpVector);
                Set(TEXT("Blanket"),Bed+FVector2D(-.35,0),Bed+FVector2D(1,0),16);Lamp(Bed+FVector2D(-1.0,.9),HerStool,2.4f,true);Put(Threshold0,P.Feet()+FVector(0,0,110));Says(TEXT("Shiphrah's house, the same night"));
            }
            else
            {
                FLakePerson& P=Bring(*Informer,TEXT("Salter"),TEXT("Pallu"),TanYard,TanYard+FVector2D(1.4,-1),{TEXT("Run"),TEXT("Kneel"),TEXT("Fall"),TEXT("Hit")});P.Act(TEXT("Kneel"));P.Stand(Spot(TanYard)-FVector(0,0,Knees),YawTo(TanYard,TanYard+FVector2D(1.4,-1)));Set(TEXT("Sacks"),TanYard+FVector2D(1.0,-.7),TanYard,0,false,.55f);
                Set(TEXT("DyedCloth"),TanYard+FVector2D(-2.5,5.2),TanYard);Set(TEXT("DyedCloth"),TanYard+FVector2D(3.8,-3.2),TanYard);Set(TEXT("Vat0"),TanYard+FVector2D(3.4,3),TanYard);Set(TEXT("Vat1"),TanYard+FVector2D(4.6,1.2),TanYard);Lamp(TanYard+FVector2D(1.9,.7),TanYard,6,true);
                Put(TanYard+FVector2D(-9.5,.2),P.Feet()+FVector(0,0,120));Says(TEXT("The tanner's yard, the same night"),TEXT("There is a lamp lit among the hides"));
            }
            bKills=false;ShotAt=4;
        }
        break;
    case Dawn:
        {
            Crowd(true,5.7f);Light=TownSky(5.75f);FLakePerson& J=Bring(TEXT("yoezer"),TEXT("Clerk"),TEXT("Yoezer"),Shade,Shade+FVector2D(3,-1.6),{TEXT("Sit")});Bring(TEXT("yair"),TEXT("Clerk"),TEXT("Yair"),Shade+FVector2D(2.3,.5),Shade,{TEXT("Sit")});Set(TEXT("RecordChest"),Shade+FVector2D(1.2,-.9),Shade+FVector2D(3,-1.6));
            Put(Shade+FVector2D(3.3,-2.2),J.Feet()+FVector(0,0,140));Says(TEXT("Yoezer's courtyard, at dawn"));
        }
        break;
    }
}
void AOneNightOnly::Sister(float Dt)
{
    // In his arms, or by the hand a step behind him.
    FLakePerson& T=*Who(TEXT("tamar"));T.Hide(false);
    if(bCarries)
    {
        // Move Tamar with the carrier's torso, including the lowering
        // when he ducks. Free look should not swing her through a wall.
        FTransform Arms=LakeStoryMotion::Cradle(*Me);
        Arms.AddToTranslation(FVector(0,0,-FMath::Min(Down,30.f)));
        T.Act(TEXT("Idle"));
        LakeStoryMotion::Bear(*Me,T,Arms,1.f);
        return;
    }
    if(!Trod.Num()||FVector2D::Distance(Trod.Last(),Metres(Here))>.3f)Trod.Add(Metres(Here));
    const int32 K=Trod.Num()-5;const FVector To=Spot(K>=0?Trod[K]:Metres(T.Feet()));const float D=FVector::Dist2D(To,T.Feet());if(D>1100)T.Stand(To,T.Yaw());else if(D>45)T.Go(To,FMath::Clamp(D*2.4f,110.f,520.f),Dt,15,D>130);else{T.Act(TEXT("Idle"));T.Face(Here,Dt);}
}
void AOneNightOnly::Sleeper(float Dt)
{
    // Pashhur, on his back between the ribs until somebody wakes him.
    FLakePerson& P=*Who(TEXT("pashhur"));const FTransform B=Ours.Hull.At();
    if(Phase>=4)return;
    if(Phase==3)
    {
        Over+=Dt;const float K=FMath::Clamp(Over/1.0f,0.f,1.f);P.Doing=NAME_None;P.Act(TEXT("Hit"),false);P.Stand(B.TransformPosition(FVector(40,-20-215*K,-12+95*FMath::Sin(PI*K)-190*K*K)),P.Yaw(),FRotator(-70*K,0,0).Quaternion());
        if(K>=1&&!bSplash){bSplash=true;Plume(TEXT("M_Smoke"),220,200,FVector(P.Feet().X,P.Feet().Y,-5),.04f);}if(Over>1.5f){P.Hide(true);Phase=4;}
        return;
    }
    P.Act(TEXT("Idle"));P.Lie(B.TransformPosition({55,0,6}),B.TransformVector({1,0,.05}),B.TransformVector({0,0,1}));
}
void AOneNightOnly::Play(const FHands& H,float Dt)
{
    const int32 AfterRaid=Story->BoatHome()?Informs:Harbor;
    switch(Stage)
    {
    case Evening:Tells(TEXT("on_evening"),1.2f);if(Phase>0&&Rested(1)){UE_LOG(LogTemp,Display,TEXT("NIGHT the evening is over"));Enter(Smoke);}break;
    case Smoke:
        {
            if(Phase==0)
            {
                if(In>7)Goal=TEXT("The storehouse is on fire, and the whole town is running");if(In>80)Goal=TEXT("Eleazar is waiting beside the storehouse wall");
                for(const TCHAR* N:{TEXT("eleazar"),TEXT("menahem"),TEXT("avner")})if(Gap(Crew[0])<9)Who(N)->Face(Here,Dt);
                if(Gap(Crew[0])<3.4f){Prompt=TEXT("E   Go over the wall with them");if(H.bUse){Story->Set(TEXT("a2_road"),TEXT("outlaw"));Enter(Raid);}}
                else if(bLaw&&Gap(Back)<3){Who(TEXT("yair"))->Face(Here,Dt);Prompt=TEXT("E   Talk to Yair");if(H.bUse){Phase=1;Goal.Reset();Story->Begin(TEXT("on_yair"),{});bQuiet=false;ShotAt=In+1.4f;}}
                else if(bOut&&Gap(HisWall)<2.6f){Prompt=TEXT("E   Go over the courtyard wall");if(H.bUse)Enter(Wall);}
                else if(bLaw&&Gap(Back)<16){Hint=TEXT("Yair is at the little door behind the storehouse");HintLeft=1;}
                else if(bOut&&Gap(HisWall)<14){Hint=TEXT("Every man in Avtalion's house has gone to the fire");HintLeft=1;}
            }
            else{Who(TEXT("yair"))->Face(Here,Dt);if(Rested(.5f))Enter(Counting);}
        }
        break;
    case Raid:
        {
            if(Phase==0&&In>.7f){Phase=1;Story->Begin(TEXT("on_raid"),{});bQuiet=false;}
            Who(TEXT("menahem"))->Face(Spot(GateAt),Dt);if(Said<2&&In>4+7*Said&&Story->bOver)Shouts(Said++);
            if(Phase==1&&In>1.6f&&Brawl(H,Foes,Dt,&Friends,1)){Phase=2;After=0;Disarm();Goal=TEXT("The records room is the door on the right");UE_LOG(LogTemp,Display,TEXT("NIGHT the yard is theirs after %.0f s, struck %d, down %d"),In,Blows0,Downs);}
            if(Phase==2)
            {
                FLakePerson& E=*Who(TEXT("eleazar"));if(Walks(E,Rack+FVector2D(1.5,.7),230,Dt,true))E.Face(Here,Dt);FLakePerson& V=*Who(TEXT("avner"));if(Walks(V,GateAt+FVector2D(-1.2,3.4),200,Dt))V.Face(Spot(GateAt),Dt);
                if(Gap(RoomDoor+FVector2D(.2,1.1))<1.5f){Goes(Records);Goal.Reset();Story->Begin(TEXT("on_raid_records"),{TEXT("Burn! Burn")});bQuiet=false;ShotAt=1.8f;}
            }
        }
        break;
    case Records:
        {
            FLakePerson& E=*Who(TEXT("eleazar"));if(Phase<2)E.Face(Here,Dt);
            if(bPicked){Phase=1;After=0;if(!Story->Picked.Contains(TEXT("Hesitate")))Shows(TEXT("Torch"),true);}
            if(Phase==1)
            {
                After+=Dt;const bool bHas=Has(TEXT("Torch"));Goal=bHas?TEXT("Put the fire to the shelves"):TEXT("Take the torch from him, or let him do it");
                if(!bHas&&Gap(Metres(E.Feet()))<2.6f){Prompt=TEXT("E   Take the torch");if(H.bUse){Shows(TEXT("Torch"),true);Meter=0;}}
                else if(bHas&&Gap(Rack)<2.6f&&Asks(H,TEXT("Hold E   Put the fire to them"),1.4f,Dt)){Phase=2;bLit=true;UE_LOG(LogTemp,Display,TEXT("NIGHT he burns the records"));}
                if(!bHas&&After>11){Phase=2;UE_LOG(LogTemp,Display,TEXT("NIGHT Eleazar takes the torch back"));Hint=TEXT("Eleazar puts it to them himself. Half the shelves have not caught when they come");HintLeft=5;}
                if(Phase==2)
                {
                    After=0;Shows(TEXT("Torch"),false);Bar=-1;Meter=0;Goal=TEXT("Get out, by the gate");Story->Go();Story->Mark(TEXT("on_records_burned"),bLit);const FVector F=Spot(Rack);Burns(F+FVector(0,0,70),150,230,46);if(bLit){Burns(Spot({-91.4,67.9})+FVector(0,0,40),170,240,34);}
                    for(int32 I=0;I<2;++I)Plume(TEXT("M_Smoke"),420,320,F+FVector(60*I,40,150),.12f);ShotAt=In+1;Said=0;
                }
            }
            if(Phase==2)
            {
                After+=Dt;Story->Mark(TEXT("on_records_burned"),bLit);if(After>2)Walks(E,GateAt+FVector2D(-.8,-4),260,Dt,true);if(After>3.2f&&!Said&&Story->bOver){Said=1;Shouts(2);}
                if(Gap(GateAt)<1.9f&&After>1.5f)Enter(AfterRaid);
            }
        }
        break;
    case Counting:
        {
            FLakePerson& Y=*Who(TEXT("yair"));Y.Face(Here,Dt);GaugeName=TEXT("Breath");Breath-=Dt/42;Gauge=FMath::Max(.01f,Breath);
            if(Breath<=0){Breath=.7f;Dark=1;Put({-98.2,68.4},Spot({-96.8,66.2})+FVector(0,0,60));Hint=TEXT("Yair pulls you back to the door, coughing");HintLeft=4;Meter=0;}
            if(Phase==0&&Gap({-96.9,66.6})<1.9f&&Asks(H,TEXT("Hold E   Lift the chest"),1.6f,Dt))
            {
                Phase=1;Bar=-1;Meter=0;
                FTransform Origin(Spot({-96.6,66.3}));
                for(auto& P:Props)if(P&&FVector::Dist2D(P->GetComponentLocation(),Origin.GetLocation())<30)
                {
                    Origin=P->GetComponentTransform();P->SetVisibility(false);break;
                }
                LiftFrom(TEXT("RecordChest"),Origin,.62f);Goal=TEXT("Out again, by the little door");
            }
            if(Phase==1&&Gap({-98.2,68.4})<1.0f){Gauge=0;UE_LOG(LogTemp,Display,TEXT("NIGHT the true accounts are out, breath %.2f"),Breath);Enter(Lane);}
        }
        break;
    case Lane:
        {
            FLakePerson& Y=*Who(TEXT("yair"));const FVector B=Here-Me->GetActorForwardVector()*150;if(FVector::Dist2D(Y.Feet(),B)>120)Walks(Y,Metres(B),300,Dt,FVector::Dist2D(Y.Feet(),B)>400);else{Y.Act(TEXT("Idle"));Y.Face(Here,Dt);}
            if(In>6&&In<10){Hint=TEXT("Nobody looks twice at a man carrying something away from a fire");HintLeft=1;}
            if(Gap(LaneEnd)<2.6f)
            {
                UStaticMeshComponent* Chest=Set(TEXT("RecordChest"),LaneEnd,Back,2,false,.8f);
                LowerTo(TEXT("RecordChest"),Chest->GetComponentTransform(),Chest);
                UE_LOG(LogTemp,Display,TEXT("NIGHT the chest is away"));Hint=TEXT("Yair will wait with it at Yoezer's wall until you come");HintLeft=6;Enter(AfterRaid);
            }
        }
        break;
    case Wall:
        {
            FLakePerson &W=*Who(TEXT("shelamzion")),&T=*Who(TEXT("tamar"));
            if(Phase==0&&(Gap(Kitchen)<3.6f||In>9)){Phase=1;Story->Begin(TEXT("on_tamar"),{TEXT("Is it a fire")});bQuiet=false;}
            if(Phase<4)W.Face(Here,Dt);
            if(Phase==1&&Story->Holding(TEXT("Is it a fire"))){Phase=2;Goal=TEXT("Find Tamar. The women sleep behind the door on the left");T.Hide(false);}
            if(Phase==2&&Gap(HerDoor)<4.2f){if(Walks(T,HerDoor+FVector2D(1.1,.2),170,Dt)||FVector::Dist2D(T.Feet(),Here)<230){Phase=3;Goal.Reset();Story->Go();ShotAt=In+1.4f;}}
            if(Phase==3)
            {
                T.Act(TEXT("Idle"));T.Face(Here,Dt);if(bPicked&&!Story->Picked.Contains(TEXT("Find Tamar"))){bCarries=Story->Picked.Contains(TEXT("Pick her up"));Phase=4;}
            }
            if(Phase==4)
            {
                // She turns her back, so that she will not see which way they go.
                Sister(Dt);W.Face(Spot(Kitchen+FVector2D(4,8)),Dt);if(Rested(.4f)){Goes(Escape);Trod.Reset();Notice=0;Goal=TEXT("Out by the gate, and east through the lanes to the end of the town");ShotAt=8;for(int32 I=0;I<2;++I){const TCHAR* N=I?TEXT("servant"):TEXT("pedaiah");FLakePerson& P=Bring(N,I?TEXT("Clerk"):TEXT("Cook"),I?TEXT("Rags"):TEXT("Pedaiah"),FVector2D(-30+1.2*I,60.4),HisWall,{TEXT("Run")});if(!I&&!P.Torch.IsValid())P.Wear(TEXT("Torch"),TEXT("hand_r"),{0,5,0});}Brand(TEXT("pedaiah"),26,true);Said=0;}
            }
        }
        break;
    case Escape:
        {
            Sister(Dt);bLow=H.bGuard;Down=FMath::FInterpTo(Down,bLow?86.f:0.f,Dt,7);Me->Burden=(bCarries?.72f:1)*(bLow?.45f:1);if(In<8)Prompt=TEXT("Hold the right button   Get down");
            // The steward and a servant, coming home for more jars, and going again.
            static const FVector2D Beat0[]={{-45,63},{-57.6,74.4},{-46,63.4},{-30,60},{-20,50},{-30,60}};FLakePerson &P=*Who(TEXT("pedaiah")),&Q=*Who(TEXT("servant"));if(Walks(P,Beat0[Said],150,Dt))Said=(Said+1)%UE_ARRAY_COUNT(Beat0);
            const FVector B=P.Feet()-FRotator(0,P.Yaw(),0).Vector()*120;if(FVector::Dist2D(Q.Feet(),B)>50)Walks(Q,Metres(B),180,Dt);else Q.Act(TEXT("Idle"));const FVector L=P.Feet()+FVector(0,0,205);Lamps.Last()->SetWorldLocation(L);Flames.Last()->SetWorldLocation(L-FVector(0,0,10));
            TArray<FLakePerson*> By;for(FLakePerson* E:{&P,&Q}){const float D=FVector::Dist2D(E->Feet(),Here);if(!bLow||D<380)By.Add(E);}
            if(Noticed(By,bLow?1300:2100,44,Dt,1.7f))
            {
                bLost=true;Story->Mark(TEXT("on_tamar_out"),false);UE_LOG(LogTemp,Display,TEXT("NIGHT they take her back, after %.0f s, he at %.1f,%.1f, they at %.1f,%.1f, low %d"),In,Stands().X,Stands().Y,Metres(P.Feet()).X,Metres(P.Feet()).Y,bLow);Hint=TEXT("\"That's the master's girl!\" They have her out of your hands before you can turn");HintLeft=6;Down=0;Me->Burden=1;Gauge=0;Who(TEXT("tamar"))->Hide(true);Enter(AfterRaid);break;
            }
            if(Gap(Away0)<3.4f){Gauge=0;Down=0;UE_LOG(LogTemp,Display,TEXT("NIGHT she is out of the town after %.0f s, seen %.2f"),In,Notice);Me->Burden=1;Enter(Rocks);}
        }
        break;
    case Rocks:
        {
            Sister(Dt);if(bCarries)Me->Burden=.72f;Who(TEXT("yose"))->Face(Here,Dt);if(Phase==0&&Gap(Map(RocksM.X,RocksM.Y))<6.4f){Phase=1;Goal.Reset();Story->Begin(TEXT("on_yose_hides"),{});bQuiet=false;ShotAt=In+1.5f;}
            if(Phase==1&&Rested(1.6f)){Me->Burden=1;Who(TEXT("tamar"))->Hide(true);Enter(AfterRaid);}
        }
        break;
    case Harbor:
        {
            Sleeper(Dt);
            if(Phase==0)
            {
                const float D=FVector::Dist2D(Here,Ours.Hull.Pos)/100;if(D<8)Goal=TEXT("One of Avtalion's crew is asleep in her");
                if(D<5.4f){Phase=1;Goal.Reset();Story->Begin(TEXT("on_boat"),{TEXT("She leaks. She always")});bQuiet=false;ShotAt=In+1.2f;}
                if(In>150){UE_LOG(LogTemp,Display,TEXT("NIGHT the boat is left"));Hint=TEXT("They are coming back from the fire. The harbor is full of men again");HintLeft=6;Ours.bOut=false;Ours.Hull.Root->SetVisibility(false,true);Enter(Informs);}
            }
            if(Phase==1&&bPicked)
            {
                Beaten=Story->Picked.Contains(TEXT("Wake"))?1:Story->Picked.Contains(TEXT("Throw"))?2:0;After=0;Phase=Beaten==1?2:Beaten==2?3:1;if(Beaten==0)Phase=5;
            }
            if(Phase==2&&Story->Holding(TEXT("She leaks. She always")))
            {
                // He scrambles out on the boards and is gone.
                FLakePerson& P=*Who(TEXT("pashhur"));P.Doing=NAME_None;P.Act(TEXT("Idle"));P.Stand(Spot(JettyEnd+FVector2D(0,1.4)),YawTo(JettyEnd,Foot));Dark=FMath::Max(Dark,.5f);Phase=6;After=0;
            }
            if(Phase==6&&(Walks(*Who(TEXT("pashhur")),Foot+FVector2D(4,7),380,Dt,true)||(After+=Dt)>3))Phase=5;
            if(Phase==4)Phase=5;
            if(Phase==5){Phase=7;After=0;}
            if(Phase==7)
            {
                // Step down to the gunwale before changing viewpoint and
                // make the actual seat transfer under the covered frame.
                After+=Dt;Prompt.Reset();
                Down=28.f*FMath::SmoothStep(.04f,.52f,After);
                Fade=1.f;
                if(Dark<.999f)break;
                if(Story->Holding(TEXT("She leaks. She always")))Story->Go();
                Down=0;Embark(Ours,Bench);Ours.bShipped=false;const int32 Way=Beaten;Goes(Rowing);Phase=Way==0?0:4;Over=0;bSplash=false;Goal=TEXT("Row her home, round to your own beach");Prompt.Reset();ShotAt=3;if(Way==1)Who(TEXT("pashhur"))->Hide(false);UE_LOG(LogTemp,Display,TEXT("NIGHT he has the boat"));
            }
        }
        break;
    case Rowing:
        {
            if(In<9)Prompt=TEXT("W   Pull     A D   Steer");Rows(Ours,H.Pull,H.Turn,Dt,1.35f);if(Beaten==0)Sleeper(Dt);
            const float Off=FVector2D::Distance(Metres(Ours.Hull.Pos),BoatAt);
            if(Beaten==0&&Phase==0&&Off>8.5f){Phase=3;Over=0;Hint=TEXT("He wakes, sees the water all round him, and goes over the side yelling");HintLeft=4;ShotAt=In+.5f;}
            if(Beaten==1&&Phase==4){FLakePerson& P=*Who(TEXT("pashhur"));if(Walks(P,Foot+FVector2D(8,12),380,Dt,true))P.Hide(true);}
            if(FVector2D::Distance(Metres(Ours.Hull.Pos),Beach)<6.5f&&Story->bOver){Story->Mark(TEXT("on_boat_taken"),true);UE_LOG(LogTemp,Display,TEXT("NIGHT the boat is home after %.0f s"),In);Enter(Informs);}
        }
        break;
    case Informs:
        {
            FLakePerson& P=*Who(*Informer);const bool bHer=Informer==TEXT("shiphrah");
            if(Phase==0&&(FVector::Dist2D(P.Feet(),Here)<(bHer?260:370)||(bHer&&In>8))){Phase=1;Goal.Reset();Story->Begin(TEXT("on_informer"),{});bQuiet=false;ShotAt=In+1.6f;After=0;}
            if(Phase==1)
            {
                // He goes on packing till he is spoken to.
                if(!bHer&&bPicked&&P.Doing==TEXT("Kneel")){P.Act(TEXT("Idle"));P.Stand(Spot(TanYard),P.Yaw());}if(P.Doing!=TEXT("Kneel")&&P.Doing!=TEXT("Sit"))P.Face(Here,Dt);
                if(bPicked&&Story->Picked.Contains(TEXT("Kill him"))){Phase=3;After=0;Arm(TEXT("Knife"));Goal.Reset();}
                else if(Rested(1.2f)){Phase=2;After=0;}
            }
            if(Phase==2)
            {
                const FString C=Story->Text(TEXT("on_informer_choice"));After+=Dt;
                if(!bHer&&(C==TEXT("exiled")||C==TEXT("eleazar")))Walks(P,TanYard+(C==TEXT("exiled")?FVector2D(14,3):FVector2D(-16,-5)),150,Dt);
                if(After>(bHer||C==TEXT("forgiven")||C==TEXT("elders")?2.4f:4.5f)){if(Story->Text(TEXT("a2_road"))==TEXT("law"))Enter(Dawn);else Ends(6.4f);}
            }
            if(Phase==3)
            {
                // He does not lift a hand.
                P.Face(Here,Dt);Gauge=0;Prompt=TEXT("Left mouse   Strike");float Far=0;bool bFacing=false;const bool bStrikes=Strikes(H,P.Feet(),Far,bFacing,Dt);
                if((After+=Dt)>.6f&&bStrikes&&bFacing&&Far<280){Phase=4;After=0;Dark=.6f;Prompt.Reset();P.Act(TEXT("Fall"),false);UE_LOG(LogTemp,Display,TEXT("NIGHT he kills him"));ShotAt=In+1.6f;}
            }
            if(Phase==4){Gauge=0;if((After+=Dt)>1.4f)Disarm();if(After>7){if(Story->Text(TEXT("a2_road"))==TEXT("law"))Enter(Dawn);else Ends(6.4f);}}
        }
        break;
    case Dawn:Tells(TEXT("on_yoezer_dawn"),1.4f);Who(TEXT("yoezer"))->Face(Phase?Here:Spot(Shade+FVector2D(1.2,-.9)),Dt);Who(TEXT("yair"))->Face(Spot(Shade),Dt);if(Phase>0&&Rested(2))Ends(6.6f);break;
    }
}
FString AOneNightOnly::Outcome() const
{
    return FString::Printf(TEXT("%s, records %d, accounts %d, tamar %d, boat %d, informer %s %s, struck %d, down %d"),*Story->Text(TEXT("a2_road")),Story->Is(TEXT("on_records_burned")),Story->Is(TEXT("on_true_accounts")),Story->Is(TEXT("on_tamar_out")),Story->Is(TEXT("on_boat_taken")),*Informer,*Story->Text(TEXT("on_informer_choice")),Blows0,Downs);
}

void AOneNightOnly::Plays(FHands& H,float Dt)
{
    static const FString Road0=Plan(TEXT("LakeRoad="),TEXT("outlaw"));static const bool bStray=Flag(TEXT("LakeStray")),bLeave=Flag(TEXT("LakeLeave"));
    switch(Stage)
    {
    case Evening:Eyes(TEXT("eleazar"),100);break;
    case Smoke:
        if(Phase){Eyes(TEXT("yair"));break;}if(In<4){Gaze=Spot(Store)+FVector(0,0,900);break;}
        {const FVector2D To=Road0==TEXT("law")?Back+FVector2D(-1.7,.1):Road0==TEXT("outcasts")?HisWall+FVector2D(0,-1):Crew[0]+FVector2D(.6,-2.2);if(Gap(To)>1)Drive(To);else H.bUse=Beats();}
        break;
    case Raid:if(Phase==1)Boxes(H,Foes);else Drive(RoomDoor+FVector2D(.3,1.4));break;
    case Records:
        if(Phase==0){Eyes(TEXT("eleazar"));break;}
        if(Phase==1){if(!Has(TEXT("Torch"))){Eyes(TEXT("eleazar"));break;}const FVector2D To=Rack+FVector2D(1.5,-.4);if(Gap(To)>.9f&&Gap(Rack)>2.2f)Drive(To);else{Gaze=Spot(Rack)+FVector(0,0,110);H.bHold=true;}}
        else if(After<2.2f)Gaze=Spot(Rack)+FVector(0,0,120);else Drive(GateAt+FVector2D(0,.2));
        break;
    case Counting:if(Phase==0){if(Gap({-97.3,66.9})>.7f)Drive({-97.3,66.9});else{Gaze=Spot({-96.6,66.3})+FVector(0,0,40);H.bHold=true;}}else Drive({-98.2,68.5});break;
    case Lane:Drive(LaneEnd);break;
    case Wall:if(Phase==0)Drive(Kitchen+FVector2D(-2.2,-1.4));else if(Phase==2)Drive(HerDoor+FVector2D(2.1,.1));else Eyes(Phase>2?TEXT("tamar"):TEXT("shelamzion"),Phase>2?105:145);break;
    case Escape:
        {
            if(bStray){const FVector T=Who(TEXT("pedaiah"))->Feet();Gaze=T+FVector(0,0,140);Drive(Metres(T));break;}
            // He lies low off to one side until they have gone by to the wall, and runs for it behind their backs.
            const FLakePerson& P=*Who(TEXT("pedaiah"));const float D=FVector::Dist2D(P.Feet(),Here),X=Metres(P.Feet()).X;const FVector2D Aim=Shy?Away0:FVector2D(-50.4,74.2);if(X<-55&&Gap(Aim)<1.5f)Shy=1;
            H.bGuard=D<2200&&FMath::Abs(FMath::FindDeltaAngleDegrees(P.Yaw(),(Here-P.Feet()).Rotation().Yaw))<65;if(Gap(Aim)>1&&(D>850||!H.bGuard||Shy==0))Drive(Aim);else Gaze=P.Feet()+FVector(0,0,130);
        }
        break;
    case Rocks:if(Phase==0)Drive(Map(RocksM.X-4.6,RocksM.Y-1.4));else Eyes(TEXT("yose"));break;
    case Harbor:Gaze=Ours.Hull.Pos+FVector(0,0,60);if(Phase==0&&!bLeave)Drive(JettyEnd+FVector2D(.3,0));break;
    case Rowing:
        {
            const FVector To(Town(In<200?Beach+FVector2D(0,-1):Beach),0);const float Off=FMath::FindDeltaAngleDegrees(Ours.Hull.Head,(To-Ours.Hull.Pos).Rotation().Yaw);Gaze=Beaten==0&&Phase==3?Who(TEXT("pashhur"))->Feet()+FVector(0,0,90):To+FVector(0,0,120);
            H.Turn=FMath::Abs(Off)>6?FMath::Sign(Off):0;H.Pull=FMath::Abs(Off)<75?1:.35f;
        }
        break;
    case Informs:{const FLakePerson& P=*Who(*Informer);Gaze=P.Feet()+FVector(0,0,Phase==4?30:P.Doing==TEXT("Kneel")||P.Doing==TEXT("Sit")?105:146);if(Phase==0)Drive(Metres(P.Feet())+(Informer==TEXT("shiphrah")?FVector2D(-.3,-1.7):FVector2D(-2.4,-.9)));if(Phase==3){if(FVector::Dist2D(P.Feet(),Here)>190)Drive(Metres(P.Feet()+(Here-P.Feet()).GetSafeNormal2D()*150));H.bStrike=After>1.5f&&Beats();}}break;
    case Dawn:Eyes(TEXT("yoezer"));break;
    }
}
