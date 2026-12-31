#include "DrinksAreOnMe.h"
#include "LakeRegion.h"
#include "LakeStory.h"
#include "Townsfolk.h"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/PlayerController.h"

namespace
{
    enum{Harbor,OnRoad,Inn,Flight,List};
    // The wine stall in town metres; the inn on the lake map, as river_plan and the town builder set it out.
    const FVector2D Stall(-90.6,17.2),Nik(-91.4,18.6),Guest(-89.0,18.9);
    const FVector2D GateM(587.9,1724.3),DoorM(573.6,1717.5),BedM(575.45,1714.75),HeadM(575.45,1713.75),YardGap(613.6,1725.4),OutM(637,1722);
    const FLakeMood NearDark=LakeMood(-1,358,5,0,1.7f,-.45f,.08f,0,.05f,.1f);
    const FString Mover[]={TEXT("nikanor"),TEXT("guest1"),TEXT("guest2")};
}
void ADrinksAreOnMe::Begins()
{
    Holds(TEXT("RecordRolled"),FTransform(FRotator(-10,95,0),FVector(42,2,-13)));Holds(TEXT("Purse"),FTransform(FRotator(0,30,0),FVector(46,-16,-30),FVector(1.9f)));
}
void ADrinksAreOnMe::Arrange()
{
    switch(Stage)
    {
    case Harbor:
        {
            Crowd(true,17.4f);Light=TownSky(17.4f);Set(TEXT("Table"),Stall,Nik,0,true);Set(TEXT("AwningRed"),Stall,Stall+FVector2D(0,-5));Set(TEXT("Amphora"),Stall+FVector2D(-1.9,-.9),Nik);Set(TEXT("Amphora"),Stall+FVector2D(-1.5,-1.3),Nik);Set(TEXT("Pithos"),Stall+FVector2D(1.9,-1.1),Nik);
            Set(TEXT("Bowls"),Stall+FVector2D(.2,.1),Nik,74);Set(TEXT("Jar"),Stall+FVector2D(-.35,.15),Nik,74,false,.55f);for(const FVector2D& P:{Nik,Guest,Stall+FVector2D(1.6,.3)})Set(TEXT("Stool"),P,Stall);
            Sits(Bring(TEXT("nikanor"),TEXT("Clerk"),TEXT("Phoebus"),Nik,Guest,{TEXT("Sit"),TEXT("Run"),TEXT("Punch")}),Nik,Guest+FVector2D(-.4,1));Sits(Bring(TEXT("guest1"),TEXT("Cook"),TEXT("Villager"),Nik,Guest,{TEXT("Sit"),TEXT("Run")}),Stall+FVector2D(1.6,.3),Nik);
            Put(Guest+FVector2D(.5,1.7),Spot(Nik)+FVector(0,0,112));Says(TEXT("The harbor, late in the day"));
        }
        break;
    case OnRoad:
        {
            Light=NearDark;Line=Road(TEXT("Shore road"),{598,1645},{640,1688});const TArray<FVector> Lane=Road(TEXT("Inn lane"),{640,1688},{611,1727});Line.Append(Lane);
            if(Line.Num()<40){UE_LOG(LogTemp,Error,TEXT("NIGHT the road to the inn is too short"));Enter(Inn);return;}
            if(ALakeThrong* T=Throng())T->Stream(Road(TEXT("Shore road"),{560,1592},{760,1802}),16,3.4f,nullptr,77);
            S=20;Turns=14;Glance=0;Barks=0;Notice=0;FLakePerson& N=*Who(TEXT("nikanor"));N.Hide(false);N.Doing=NAME_None;N.Act(TEXT("Walk"));N.Stand(Line[20],(Line[21]-Line[20]).Rotation().Yaw);
            Put(Metres(Line[1]),Line[20]+FVector(0,0,140));Says(TEXT("The Tiberias road, at dusk"),TEXT("Follow him, and keep well back"));
        }
        break;
    case Inn:
        {
            Light=LakeMood(24,12,6,.34f,1.1f,-1.2f,1,0,.05f,0);Chart({556,1700},{622,1745});Sleepers.Reset();
            // They lie in rows in the court, and in the big room, with a way between them for whoever has to go out at night.
            const auto Lies0=[&](double X,double Y,double HX,double HY,int32 Seed){FSleeper Q;Q.Middle=FVector2D(X,Y);Q.Head=FVector2D(HX,HY).GetSafeNormal();Sleepers.Add(Q);const FVector2D M=Map(X,Y),E=Map(X+HX,Y+HY);Set(TEXT("MatReed"),M,E);if(ALakeThrong* T=Throng())T->Keep(Spot(M),YawTo(M,E),3,Seed);};
            int32 K=300;for(double X:{579.0,577.3,575.9})Lies0(X,1721.6,0,-1,K++);for(double X:{581.2,579.6,577.9,576.2,574.6})Lies0(X,1727.0,0,1,K++);
            Lies0(573.0,1724.6,0,-1,K++);Lies0(571.2,1723.2,-1,.2,K++);Lies0(572.2,1720.9,1,-.1,K++);Lies0(575.6,1719.0,1,0,K++);Lies0(568.4,1726.6,0,1,K++);Lies0(566.9,1723.9,0,1,K++);
            Lies0(571.35,1714.4,0,-1,K++);Lies0(572.75,1714.6,0,-1,K++);Lies0(571.9,1716.7,-1,0,K++);
            FLakePerson& N=*Who(TEXT("nikanor"));N.Hide(false);N.Doing=NAME_None;N.Act(TEXT("Idle"));N.Lie(Spot(Map(BedM.X,BedM.Y))+FVector(0,0,13),Spot(Map(HeadM.X,HeadM.Y))-Spot(Map(BedM.X,BedM.Y)),FVector::UpVector);Set(TEXT("MatBlue"),Map(BedM.X,BedM.Y),Map(HeadM.X,HeadM.Y));
            Set(TEXT("Purse"),Map(HeadM.X,HeadM.Y-.12),Map(BedM.X,BedM.Y),2,false,2.3f)->ComponentTags.Add(TEXT("Satchel"));
            Lamp(Map(577.2,1718.3),Map(575,1722),7,true);Lamp(Map(574.6,1713.1),Map(574,1715),4,false);
            bHas=bWoke=false;Notice=0;Pulls=0;Stir=5;Me->Burden=.36f;Put(Map(586.4,1724.4),Spot(Map(577,1723))+FVector(0,0,60));Says(TEXT("The inn at the crossroads, past midnight"),TEXT("Find him among the sleepers, and wake nobody"));ShotAt=2.4f;
        }
        break;
    case List:
        {
            Light=LakeMood(24,12,6,.5f,1.2f,-.9f,1,0,.05f,0);const FVector2D At=Map(OutM.X,OutM.Y);Set(TEXT("Boulder1"),At+FVector2D(-1.3,.8),At);Put(At,Spot(At+FVector2D(5,2))+FVector(0,0,60));Me->bSeated=true;Down=50;
            Shows(TEXT("RecordRolled"),true);Says(TEXT("Behind the hill, by the light of the moon"));
        }
        break;
    }
}
void ADrinksAreOnMe::Follows(const FHands& H,float Dt)
{
    FLakePerson& N=*Who(TEXT("nikanor"));const float End=Line.Num()-3;const int32 I=FMath::Clamp(int32(S),0,Line.Num()-2);const FVector At=FMath::Lerp(Line[I],Line[I+1],S-I),F=(Line[I+1]-Line[I]).GetSafeNormal2D();const float Far=FVector::Dist2D(At,Here)/100;
    Turns-=Dt;Glance-=Dt;
    if(Turns<0){Turns=FMath::FRandRange(11.f,16.f);Glance=3.6f;Hint=TEXT("He is slowing down");HintLeft=1.4f;}
    const bool bLooks=Glance>0&&Glance<2.6f;
    if(Glance>0){N.Act(TEXT("Idle"));if(bLooks)N.Face(N.Feet()-F*300,Dt);}
    else{S=FMath::Min(S+1.38f*Dt*(Far>38?.45f:1),End);N.Act(TEXT("Walk"));if(N.Body.IsValid())N.Body->SetPlayRate(Far>38?.5f:1);N.Stand(At,FMath::FixedTurn(N.Yaw(),F.Rotation().Yaw,220*Dt));}
    // He sees little in this light: a man who stands still some way off is one more traveler.
    const float V=Me->GetVelocity().Size2D();const bool bStill=V<40;TArray<FLakePerson*> By;if(bLooks&&(Far<11||!bStill))By.Add(&N);
    if(Noticed(By,3000,60,Dt,1.1f)||Far<4.5f)
    {
        ++Seen0;Notice=0;Glance=0;Turns=9;Dark=1;const int32 B=FMath::Max(1,I-20);Put(Metres(Line[B]),At+FVector(0,0,140));Hint=TEXT("He looked straight at you. You let him go on ahead");HintLeft=4;UE_LOG(LogTemp,Display,TEXT("NIGHT he has seen him, %.0f m off, at %.0f of %.0f"),Far,S,End);
    }
    Goal=Far>42?TEXT("You are losing him"):TEXT("Follow him, and keep well back");
    if(bQuiet&&((Barks==0&&S>42)||(Barks==1&&S>End-30))){++Barks;Story->Begin(TEXT("dam_road"),{});}
    if(S>=End){UE_LOG(LogTemp,Display,TEXT("NIGHT he goes in at the inn after %.0f s, seen %d"),In,Seen0);Enter(Inn);}
}
void ADrinksAreOnMe::Wakes()
{
    bWoke=true;++Touched;UE_LOG(LogTemp,Display,TEXT("NIGHT he is awake after %.0f s, the satchel %d"),In,bHas);Dark=FMath::Max(Dark,.6f);
    if(!bHas)
    {
        bHas=true;
        // The emergency escape can start across the room. Keep the existing
        // story award, but never sweep a bag through a row of sleeping guests.
        FTransform Satchel(Here+FVector(0,0,-17));
        for(UStaticMeshComponent* C:Props)if(C->ComponentHasTag(TEXT("Satchel")))
        {
            if(FVector::Dist2D(C->GetComponentLocation(),Here)<190)Satchel=C->GetComponentTransform();
            C->SetVisibility(false);
        }
        LiftFrom(TEXT("Purse"),Satchel);
    }
    Goes(Flight);Story->Begin(TEXT("dam_woken"),{});bQuiet=false;Me->Burden=1;Strength=1;Goal=TEXT("Run! Out by the gate, and away into the dark");
    FLakePerson& N=*Who(TEXT("nikanor"));Stands(N,Map(575.0,1715.9),Metres(Here));N.Act(TEXT("Run"));
    FLakePerson& A=Bring(TEXT("guest1"),TEXT("Cook"),TEXT("Villager"),Map(578.4,1719.7),Metres(Here),{TEXT("Sit"),TEXT("Run")});FLakePerson& B=Bring(TEXT("guest2"),TEXT("Salter"),TEXT("Neighbor"),Map(570.4,1725.2),Metres(Here),{TEXT("Run")});A.Act(TEXT("Idle"));B.Act(TEXT("Idle"));
}
void ADrinksAreOnMe::Creeps(const FHands& H,float Dt)
{
    FLakePerson& N=*Who(TEXT("nikanor"));const FVector2D At(Here.X/100,Here.Y/100);
    // A foot against a sleeper, or a quick step on the stones.
    float Most=0;const float V=Me->GetVelocity().Size2D();if(V>205)Most=.65f;else if(V>140)Most=.09f;
    for(const FSleeper& Q:Sleepers){const FVector2D D=At-Q.Middle;const double T=FMath::Clamp(D|Q.Head,-.75,.85);if((D-Q.Head*T).Size()<.40&&V>15){Most=FMath::Max(Most,.75f);}}
    Stir-=Dt;const bool bStirs=Stir<1.5f;if(Stir<0){Stir=FMath::FRandRange(3.4f,5.2f);}
    const bool bBy=FVector2D::Distance(At,HeadM)<1.9f;
    if(!bHas)
    {
        Goal=bBy?TEXT("Ease the satchel out from under his head"):TEXT("Find him among the sleepers, and wake nobody");
        if(bBy)
        {
            Prompt=bStirs?TEXT("He stirs. Let go"):TEXT("Hold E   Ease it out");
            if(H.bHold){if(bStirs)Most=FMath::Max(Most,1.15f);else Pulls+=Dt/5.5f;}
            Bar=Pulls;BarLow=BarHigh=0;if(Pulls>.35f&&Phase==0&&bStirs){Phase=1;Story->Begin(TEXT("dam_inn"),{});}
            if(Pulls>=1)
            {
                bHas=true;
                FTransform Satchel(Here+FVector(0,0,-17));
                for(UStaticMeshComponent* C:Props)if(C->ComponentHasTag(TEXT("Satchel")))
                {
                    Satchel=C->GetComponentTransform();C->SetVisibility(false);
                }
                LiftFrom(TEXT("Purse"),Satchel);
                UE_LOG(LogTemp,Display,TEXT("NIGHT he has the satchel after %.0f s"),In);ShotAt=In+.6f;
            }
        }
    }
    else{Goal=TEXT("Get out by the gate as quietly as you came");if(At.X>588.8){UE_LOG(LogTemp,Display,TEXT("NIGHT he is out, and nobody woke"));Enter(List);return;}}
    Notice=FMath::Clamp(Notice+(Most>0?Most:-.20f)*Dt,0.f,1.f);GaugeName=TEXT("Noise");Gauge=Notice;if(Notice>=1)Wakes();
    // He breathes, and turns his head when he stirs.
    if(!bWoke&&N.Body.IsValid())N.Body->SetPlayRate(bStirs?.8f:0);
}
void ADrinksAreOnMe::Flees(const FHands& H,float Dt)
{
    const FVector2D At(Here.X/100,Here.Y/100);Strength=FMath::Min(1.f,Strength+.03f*Dt);GaugeName=TEXT("Strength");Gauge=Strength;if(Floored>0&&(Floored-=Dt)<=0){Me->bSeated=false;Down=0;}
    // One clock for the group. Three pursuers must not get three
    // damage ticks per step or catch him again before he's upright.
    if(Floored<=0)After=FMath::Max(0.f,After-Dt);
    for(int32 I=0;I<3;++I)
    {
        FLakePerson& P=*Who(*Mover[I]);if(In<.9f+.5f*I){P.Face(Here,Dt);continue;}
        const float D=FVector::Dist2D(P.Feet(),Here);
        if(Floored>0&&D<420){P.Act(TEXT("Idle"));P.Face(Here,Dt);}else if(D>95)Walks(P,Stands(),I?395:350,Dt,true);
        else{P.Act(TEXT("Idle"));P.Face(Here,Dt);if(Floored<=0&&After<=0&&FMath::Abs(FMath::FindDeltaAngleDegrees(float(P.Yaw()),float((Here-P.Feet()).Rotation().Yaw)))<56.f){After=1.6f;Strength-=.36f;Dark=.22f;UE_LOG(LogTemp,Display,TEXT("NIGHT %s has hold of him"),*Mover[I]);}}
    }
    if(Strength<=0){Strength=.7f;Floored=2.4f;Me->bSeated=true;Down=62;Dark=.96f;Hint=TEXT("You tear yourself loose. Get up and run");HintLeft=3;++Downs;After=2.6f;}
    if(At.X>YardGap.X+3||(At.X>592&&In>45)){UE_LOG(LogTemp,Display,TEXT("NIGHT he is away into the dark after %.0f s"),In);Enter(List);}
}
void ADrinksAreOnMe::Play(const FHands& H,float Dt)
{
    switch(Stage)
    {
    case Harbor:if(Tells(TEXT("dam_harbor"),1.4f))Enter(OnRoad);break;
    case OnRoad:Follows(H,Dt);break;
    case Inn:Creeps(H,Dt);break;
    case Flight:Flees(H,Dt);break;
    case List:if(Tells(TEXT("dam_list"),1.4f)){Shows(TEXT("RecordRolled"),false);if(After>2.4f)Ends(7.5f);}break;
    }
}
FString ADrinksAreOnMe::Outcome() const {return FString::Printf(TEXT("%s, seen on the road %d, down %d, %s"),bWoke?TEXT("woke him"):TEXT("nobody woke"),Seen0,Downs,*Story->Picked.Left(20));}

void ADrinksAreOnMe::Plays(FHands& H,float Dt)
{
    static const bool bLoud=Flag(TEXT("LakeLoud"));
    switch(Stage)
    {
    case Harbor:Eyes(TEXT("nikanor"),112);break;
    case OnRoad:
        {
            FLakePerson& N=*Who(TEXT("nikanor"));const float Far=FVector::Dist2D(N.Feet(),Here)/100;Gaze=N.Feet()+FVector(0,0,140);
            if(Glance>0&&!bLoud)break;
            int32 Near=0;for(int32 I=1;I<Line.Num();++I)if(FVector::DistSquared2D(Line[I],Here)<FVector::DistSquared2D(Line[Near],Here))Near=I;
            if(Far>(bLoud?6:20))Me->AddMovementInput((Line[FMath::Min(Near+3,Line.Num()-1)]-Here).GetSafeNormal2D(),bLoud?1:Far>26?.7f:.36f);
        }
        break;
    case Inn:
        {
            // By the gaps between the rows, slowly.
            static const FVector2D Way[]={{583.4,1724.4},{577.0,1724.4},{574.3,1722.9},{574.2,1720.1},{573.6,1718.3},{573.75,1716.4},{574.45,1714.6}};static int32 I=0;static bool bOut=false;if(In<.1f){I=0;bOut=false;}
            if(bHas&&!bOut){bOut=true;I=5;}
            const FVector2D At(Here.X/100,Here.Y/100),To=bHas?(I<0?FVector2D(590,1724.3):Way[I]):Way[I];
            if(FVector2D::Distance(At,To)<.3f){if(bHas)--I;else if(I<6)++I;}
            const FVector2D D=(To-At).GetSafeNormal();const bool bThere=!bHas&&I==6&&FVector2D::Distance(At,HeadM)<1.75f;
            if(!bThere)Me->AddMovementInput(FVector(D,0),bLoud?1:.72f);Gaze=bThere?Spot(Map(HeadM.X,HeadM.Y))+FVector(0,0,16):Here+FVector(D*300,-60);H.bHold=bThere&&(bLoud||Stir>1.7f);
        }
        break;
    case Flight:
        {
            static const FVector2D Way[]={{573.6,1717.2},{573.7,1719.2},{574.3,1721.5},{575,1724.4},{583.4,1724.4},{590,1724.3},{600,1727},{613.6,1725.4},{626,1726}};static int32 I=0;if(In<.1f){I=0;float Best=1e9;const FVector2D At(Here.X/100,Here.Y/100);for(int32 K=0;K<9;++K)if(const float Q=FVector2D::Distance(At,Way[K]);Q<Best){Best=Q;I=K;}}
            const FVector2D At(Here.X/100,Here.Y/100);if(FVector2D::Distance(At,Way[I])<.7f&&I<8)++I;const FVector2D D=(Way[I]-At).GetSafeNormal();Me->AddMovementInput(FVector(D,0));Gaze=Here+FVector(D*400,20);
        }
        break;
    case List:Gaze=Me->GetEye()->GetComponentLocation()+FRotator(-16,YawTo(Map(OutM.X,OutM.Y),Map(OutM.X,OutM.Y)+FVector2D(5,2)),0).Vector()*200;break;
    }
}
