#include "KnockAtTheDoor.h"
#include "LakeRegion.h"
#include "LakeStory.h"
#include "Townsfolk.h"
#include "Camera/CameraComponent.h"
#include "Components/DynamicMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/PlayerController.h"

namespace
{
    enum{Warned,Streets,Threshold,Lead,Taken,Dawn};
    // In town metres.
    const FVector2D Home(-21.4,18.6),InHome(-21.4,12.3),HisDoor(-57.0,59.4),Outside0(-57.6,55.6),Harbor(-70,13),Jars0(-36.0,-3.2),Nets(-66.5,7.5),Grove(-14,146);
    const FLakeMood Moonlit=LakeMood(24,12,6,.4f,1.2f,-1.1f,1,0,.05f,0);
}
void AKnockAtTheDoor::Begins()
{
    for(const TCHAR* N:{TEXT("W8 Zebulun"),TEXT("W8 Atarah")})Away.Add(N);
    if(!Story->Is(TEXT("sw_warned")))Enter(Streets);
}
void AKnockAtTheDoor::Musters()
{
    Squads.Reset();const TCHAR* Call[]={TEXT("kallias"),TEXT("soldier"),TEXT("second"),TEXT("third"),TEXT("fourth")};
    for(int32 I=0;I<5;++I){FLakePerson& P=Bring(Call[I],I%2?TEXT("Salter"):TEXT("Clerk"),I?TEXT("Soldier"):TEXT("Phoebus"),Harbor,Home,{},1,true);if((I==1||I==3)&&!bTorches)P.Wear(TEXT("Torch"),TEXT("hand_r"),{0,5,0});}
    bTorches=true;
    FSquad A;A.Men={TEXT("kallias"),TEXT("soldier"),TEXT("second")};A.Way={{55,11},{30,11.6},{27,22},{8,24},{-6,28},{-18,32},{-30,40},{-40,48},{-52,52},{-57,57.6}};
    FSquad B;B.Men={TEXT("third"),TEXT("fourth")};B.Way={{-66,72},{-36,71},{-12,73},{12,72},{-12,73},{-36,71}};B.bLoops=true;
    Squads={A,B};
    for(FSquad& Q:Squads){const FVector2D At=Q.Way[0];for(int32 I=0;I<Q.Men.Num();++I)Stands(*Who(Q.Men[I]),At+FVector2D(.9*I,-.7*(I%2)),Q.Way[1]);Brand(Q.Men[Q.Men.Num()==3],26,Q.Men.Num()==3);Q.Lit=Lamps.Num()-1;}
}
void AKnockAtTheDoor::Arrange()
{
    switch(Stage)
    {
    case Warned:
        {
            Crowd(true,18.9f);Light=TownSky(18.9f);Bring(TEXT("ring_soldier"),TEXT("Salter"),TEXT("Villager"),Harbor+FVector2D(12,3),Harbor);Put(Harbor,Spot(Harbor+FVector2D(8,3))+FVector(0,0,140));Says(TEXT("The harbor, at evening"));
        }
        break;
    case Streets:
        {
            Crowd(true,23.7f);Light=Moonlit;Musters();FLakePerson& Z=Bring(TEXT("zebulun"),TEXT("Cook"),TEXT("Zimri"),HisDoor,Outside0,{TEXT("Run"),TEXT("Kneel")});Z.Face(Spot(Outside0),1);Bring(TEXT("atarah"),TEXT("Widow"),TEXT("Neighbor"),HisDoor+FVector2D(1.1,1.0),Outside0,{TEXT("Sit")});
            Notice=0;Hid=-1;bLow=false;Trod.Reset();Put(Home,Spot({10,23})+FVector(0,0,140));Says(TEXT("In the middle of the night"));ShotAt=2.6f;
        }
        break;
    case Taken:
        {
            Crowd(true,.6f);Light=Moonlit;Musters();const FVector2D Out(-58.6,53.2);FLakePerson& Z=Bring(TEXT("zebulun"),TEXT("Cook"),TEXT("Zimri"),Out,Out+FVector2D(-6,-3),{TEXT("Run"),TEXT("Kneel")});Z.Act(TEXT("Kneel"));Z.Stand(Spot(Out)-FVector(0,0,Knees),YawTo(Out,Out+FVector2D(-6,-3)));
            const FVector2D By[]={{1.5,1.2},{-.4,1.0},{.6,-1.0}};const TCHAR* Call[]={TEXT("kallias"),TEXT("soldier"),TEXT("second")};for(int32 I=0;I<3;++I)Stands(*Who(Call[I]),Out+By[I],Out);
            for(const TCHAR* N:{TEXT("third"),TEXT("fourth")})Who(N)->Hide(true);Burn[Squads[1].Lit]=0;Flames[Squads[1].Lit]->SetVisibility(false);
            FLakePerson& W=Bring(TEXT("atarah"),TEXT("Widow"),TEXT("Neighbor"),Out+FVector2D(3.4,2.6),Out,{TEXT("Sit")});W.Face(Z.Feet(),1);Put(Out+FVector2D(-5.8,-3.4),Z.Feet()+FVector(0,0,110));Says(TEXT("In front of Zebulun's house"));
        }
        break;
    case Dawn:
        {
            Crowd(true,5.9f);Light=TownSky(5.95f);const bool bStood=Story->Text(TEXT("kd_choice"))==TEXT("stayed_out");const FVector2D At(-60.4,53.4);FLakePerson& W=Bring(TEXT("atarah"),TEXT("Widow"),TEXT("Neighbor"),At,At+FVector2D(-4,-2),{TEXT("Sit")});if(bStood)Sits(W,At,At+FVector2D(-4,-2));
            if(ALakeThrong* T=Throng()){const FVector2D Doors[][2]={{{-66.2,59.9},{-64,52}},{{-52.4,50.3},{-57,50}},{{-71.5,49.5},{-64,51}},{{-49.4,46.4},{-56,49}},{{-63.6,46.2},{-61,52}}};int32 I=0;for(const auto& D:Doors)T->Keep(Spot(D[0]),YawTo(D[0],D[1]),0,140+I++);}
            Put(At+FVector2D(-11.5,-4.6),W.Feet()+FVector(0,0,110));Says(TEXT("Dawn"),TEXT("Go home"));ShotAt=6;
        }
        break;
    }
}
void AKnockAtTheDoor::Rounds(float Dt,float Pace)
{
    for(FSquad& Q:Squads)
    {
        FLakePerson& L=*Who(Q.Men[0]);
        if(Q.Rest>0){Q.Rest-=Dt;for(const TCHAR* N:Q.Men)Who(N)->Act(TEXT("Idle"));}
        else if(!Q.bDone&&Walks(L,Q.Way[Q.At],Pace,Dt)){if(++Q.At>=Q.Way.Num()){Q.At=0;if(!Q.bLoops){Q.bDone=true;Q.At=Q.Way.Num()-1;}}Q.Rest=Q.bLoops?1.5f:4.5f;}
        for(int32 I=1;I<Q.Men.Num();++I)
        {
            FLakePerson& P=*Who(Q.Men[I]);const FVector B=L.Feet()-FRotator(0,L.Yaw(),0).Vector()*(110*I)+FRotator(0,L.Yaw()+90,0).Vector()*(I%2?70:-50);if(FVector::Dist2D(P.Feet(),B)>60)Walks(P,Metres(B),Pace*1.18f,Dt);else{P.Act(TEXT("Idle"));P.Face(P.Feet()+FRotator(0,L.Yaw(),0).Vector()*300,Dt);}
        }
    }
}
bool AKnockAtTheDoor::Seen(float Dt,const TArray<FLakePerson*>& Too)
{
    TArray<FLakePerson*> By;for(const FSquad& Q:Squads)for(const TCHAR* N:Q.Men)if(FVector::Dist2D(Who(N)->Feet(),Here)>(bLow?900:0)||FVector::Dist2D(Who(N)->Feet(),Here)<350)By.Add(Who(N));
    return Noticed(By,bLow?1500:2600,46,Dt,Too.Num()?1.2f:1.6f);
}
void AKnockAtTheDoor::Follows(float Dt)
{
    // He walks where he is told to walk.
    if(!Trod.Num()||FVector2D::Distance(Trod.Last(),Metres(Here))>.35f)Trod.Add(Metres(Here));
    FLakePerson& Z=*Who(TEXT("zebulun"));const int32 K=Trod.Num()-6;const float Off=FVector::Dist2D(Here,Z.Feet());const bool bStill=Me->GetVelocity().Size2D()<20;
    if(bLow&&bStill&&Off<420){if(Z.Doing!=TEXT("Kneel")){Z.Act(TEXT("Kneel"));Z.Stand(Z.Feet()-FVector(0,0,Knees),Z.Yaw());}return;}
    if(Z.Doing==TEXT("Kneel")){Z.Act(TEXT("Idle"));Z.Stand(Spot(Metres(Z.Feet())),Z.Yaw());}
    const FVector2D To=K>=0?Trod[K]:Metres(Z.Feet());if(FVector::Dist2D(Spot(To),Z.Feet())>50)Z.Go(Spot(To),FMath::Clamp(Off*1.05f,100.f,420.f),Dt,20,Off>420);else Z.Act(TEXT("Idle"));
    if(Off>1400&&K>=0){Z.Stand(Spot(Trod[FMath::Max(0,K-6)]),Z.Yaw());}
}
void AKnockAtTheDoor::Play(const FHands& H,float Dt)
{
    if(Stage>=Streets&&Stage<=Lead){bLow=H.bGuard&&Stage!=Threshold;Down=FMath::FInterpTo(Down,bLow?86.f:0.f,Dt,7);Me->Burden=bLow?.42f:1;}
    switch(Stage)
    {
    case Warned:
        {
            FLakePerson& R=*Who(TEXT("ring_soldier"));
            if(Phase==0){if(Walks(R,Harbor+FVector2D(1.7,.4),150,Dt)||In>16){Phase=1;Story->Begin(TEXT("kd_warning"),{});bQuiet=false;ShotAt=In+1.5f;}}
            else if(!Rested(.6f)){R.Act(TEXT("Idle"));R.Face(Here,Dt);}else{Walks(R,Harbor+FVector2D(18,3),170,Dt);if(After>4)Enter(Streets);}
        }
        break;
    case Streets:
        {
            Rounds(Dt,Phase<2?60:135);
            if(Phase==0&&In>2){Phase=1;Story->Begin(TEXT("kd_night"),{});bQuiet=false;}
            if(Phase==1&&Rested(.4f)){Phase=2;Goal=TEXT("Zebulun lives up the west side of town. Get to him before they do");Hint=TEXT("Hold the right button to get down");HintLeft=5;}
            if(Phase<2)break;
            if(Seen(Dt,{})){++Spotted;Notice=0;Dark=1;UE_LOG(LogTemp,Display,TEXT("NIGHT seen in the street after %.0f s"),In);Put(Home+FVector2D(-7,1.5),Spot(Outside0)+FVector(0,0,120));Hint=TEXT("\"You! Get indoors!\" You went round by the back of the houses");HintLeft=5;}
            if(Gap(HisDoor)<3){Goes(Threshold);Notice=0;Story->Begin(TEXT("kd_zebulun"),{});bQuiet=false;ShotAt=1.6f;break;}
            if(Squads[0].bDone){UE_LOG(LogTemp,Display,TEXT("NIGHT they came to his door first, after %.0f s"),In);Story->Set(TEXT("kd_choice"),TEXT("late"));bTaken=true;Enter(Taken);}
        }
        break;
    case Threshold:
        {
            // They are two streets off for as long as he talks.
            Rounds(Dt,Squads[0].At<8?34:0);FLakePerson& Z=*Who(TEXT("zebulun"));Z.Act(TEXT("Idle"));Z.Face(Here,Dt);Who(TEXT("atarah"))->Face(Here,Dt);
            if(Rested(.7f))
            {
                const FString Choice=Story->Text(TEXT("kd_choice"));if(Choice==TEXT("stayed_out")){Enter(Taken);break;}
                Goes(Lead);Trod.Reset();Places=Choice==TEXT("out")?TArray<FVector2D>{Grove}:TArray<FVector2D>{Jars0,Nets};ShotAt=9;for(FSquad& Q:Squads)Q.Rest=FMath::Min(Q.Rest,1.f);
                if(Choice==TEXT("hid")){Set(TEXT("NetHeap"),Nets,Nets+FVector2D(1,0),0,false,1.4f);Set(TEXT("NetHeap"),Nets+FVector2D(1.2,.4),Nets,0,false,1.2f);}
                // Once the house is empty they search the streets around it.
                Squads[0].Way.Append({{-60,46},{-50,34},{-66,26},{-48,20},{-60,46},{-76,50}});
            }
        }
        break;
    case Lead:
        {
            Rounds(Dt,140);Follows(Dt);const bool bOut=Places.Num()==1;Goal=bOut?TEXT("Take him up to the olive press, and past it. The Chorazin road begins there"):TEXT("Hide him: behind the jars in your salting shed, or under the nets on the beach");
            FLakePerson& Z=*Who(TEXT("zebulun"));if(In<8)Prompt=TEXT("Hold the right button   Get down");
            if(Seen(Dt,{&Z})){++Spotted;bTaken=true;Story->Set(TEXT("kd_choice"),TEXT("caught"));UE_LOG(LogTemp,Display,TEXT("NIGHT they are seen after %.0f s, at %.0f,%.0f"),In,Stands().X,Stands().Y);Enter(Taken);break;}
            for(int32 I=0;I<Places.Num();++I)if(Gap(Places[I])<(bOut?9:2.6f)&&FVector::Dist2D(Z.Feet(),Here)<(bOut?900:560))
            {
                if(bOut){Hid=2;UE_LOG(LogTemp,Display,TEXT("NIGHT he is out of the town after %.0f s"),In);Enter(Dawn);break;}
                Prompt=I?TEXT("E   Pull the nets over him"):TEXT("E   Put him down behind the jars");if(H.bUse){Hid=I;UE_LOG(LogTemp,Display,TEXT("NIGHT he is hidden %s after %.0f s"),I?TEXT("under the nets"):TEXT("behind the jars"),In);Enter(Dawn);break;}
            }
        }
        break;
    case Taken:
        {
            Who(TEXT("kallias"))->Face(Here,Dt);
            if(Phase==0&&In>1.2f){Phase=1;Story->Begin(TEXT("kd_taken"),{});bQuiet=false;ShotAt=In+1;}
            if(Phase==1&&Rested(.8f)){Phase=2;After=0;FLakePerson& Z=*Who(TEXT("zebulun"));Z.Act(TEXT("Idle"));Z.Stand(Spot(Metres(Z.Feet())),Z.Yaw());}
            if(Phase==2)
            {
                // Away down the street between two of them.
                const FVector2D To(-82,44);FLakePerson& Z=*Who(TEXT("zebulun"));Walks(Z,To,115,Dt);const TCHAR* Call[]={TEXT("soldier"),TEXT("second"),TEXT("kallias")};for(int32 I=0;I<3;++I){const FVector R=FRotator(0,Z.Yaw()+90,0).Vector(),B=Z.Feet()+(I<2?R*(I?-85:85):-FRotator(0,Z.Yaw(),0).Vector()*200);FLakePerson& P=*Who(Call[I]);if(FVector::Dist2D(P.Feet(),B)>40)P.Go(B,150,Dt,20);else P.Act(TEXT("Walk"));}
                if((After+=Dt)>6)Enter(Dawn);
            }
        }
        break;
    case Dawn:
        {
            FLakePerson& W=*Who(TEXT("atarah"));const bool bStood=W.Doing==TEXT("Sit");const float D=FVector::Dist2D(W.Feet(),Here);
            if(Phase==0&&(D<(bStood?420:330)||In>60)){Phase=1;After=0;ShotAt=In+1.2f;Goal.Reset();Story->Begin(TEXT("kd_after"),{});bQuiet=false;}
            if(Phase==1)
            {
                // She has hold of his sleeve for a moment, and says nothing.
                if(!bStood){W.Face(Here,Dt);Me->Burden=.12f;}
                if(Rested(bStood?3:3.6f)){Me->Burden=1;Ends(6.6f);}
            }
        }
        break;
    }
}
FString AKnockAtTheDoor::Outcome() const {return FString::Printf(TEXT("%s, %s, seen %d"),*Story->Text(TEXT("kd_choice")),bTaken||Story->Text(TEXT("kd_choice"))==TEXT("stayed_out")?TEXT("taken"):Hid==2?TEXT("out of town"):Hid==1?TEXT("under the nets"):TEXT("behind the jars"),Spotted);}

void AKnockAtTheDoor::Plays(FHands& H,float Dt)
{
    static const bool bStray=Flag(TEXT("LakeStray")),bNets=Flag(TEXT("LakeNets"));
    const auto Hides=[&]
    {
        // Down and still whenever a torch comes near.
        if(bStray)return false;
        for(const FSquad& Q:Squads){const FLakePerson& P=*Who(Q.Men[0]);const float D=FVector::Dist2D(P.Feet(),Here);if(D<1700&&D>350&&FMath::Abs(FMath::FindDeltaAngleDegrees(P.Yaw(),(Here-P.Feet()).Rotation().Yaw))<60){H.bGuard=true;Gaze=P.Feet()+FVector(0,0,130);return true;}}
        return false;
    };
    switch(Stage)
    {
    case Warned:Eyes(TEXT("ring_soldier"));break;
    case Streets:if(Phase<2)Gaze=Spot({10,23})+FVector(0,0,150);else if(!Hides())Drive(HisDoor+FVector2D(-.2,-1.6));break;
    case Threshold:Eyes(TEXT("zebulun"));break;
    case Lead:{const FVector2D To=Places[Places.Num()>1&&bNets?1:0];if(bStray){const FVector T=Who(TEXT("kallias"))->Feet();Gaze=T+FVector(0,0,140);Drive(Metres(T));break;}if(Hides())break;if(Gap(To)>1.9f)Drive(To);else H.bUse=Beats();if(FVector::Dist2D(Who(TEXT("zebulun"))->Feet(),Here)>650)AutoTo=FVector2D(1e9,1e9);}break;
    case Taken:Gaze=Who(TEXT("zebulun"))->Feet()+FVector(0,0,Phase<2?105:140);break;
    case Dawn:{const FLakePerson& W=*Who(TEXT("atarah"));Gaze=W.Feet()+FVector(0,0,W.Doing==TEXT("Sit")?115:145);if(Phase==0)Drive(Metres(W.Feet())+FVector2D(-2.2,-1.1));}break;
    }
}
