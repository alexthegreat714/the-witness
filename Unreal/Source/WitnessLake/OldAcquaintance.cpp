#include "OldAcquaintance.h"
#include "LakeRegion.h"
#include "LakeStory.h"
#include "Townsfolk.h"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/PlayerController.h"

namespace
{
    enum{Market,Grove,Knives,Down0};
    // In town metres. The figs are on the market street; the old olives stand on the hill north-west of the houses.
    const FVector2D Figs(-79.4,31.0),FigStall(-78.2,27.7),Sees0(-85.6,33.4),Wood(-184,238);
    const FVector2D Round[]={{-6,-9},{5,-5},{7,5},{-2,9},{-9,2}};
    const FVector2D Streets[]={{-70,34},{-52,47},{-49,70},{-60,74},{-86,71}};
}
void AOldAcquaintance::Begins()
{
    Holds(TEXT("RecordRolled"),FTransform(FRotator(-10,95,0),FVector(42,2,-13)));
}
void AOldAcquaintance::Arrange()
{
    FLakePerson& K=Bring(TEXT("kastor"),TEXT("Salter"),TEXT("Rags"),Figs,FigStall,{TEXT("Run"),TEXT("Punch"),TEXT("Hit"),TEXT("Fall"),TEXT("Kneel"),TEXT("Sit")});
    switch(Stage)
    {
    case Market:
        Crowd(true,11.2f);Light=TownSky(11.2f);Set(TEXT("BasketFigs"),FigStall+FVector2D(-1.4,1.7),Figs);Trail.Reset();Walked=Watched=0;Looks=0;Put(Sees0,K.Feet()+FVector(0,0,140));Last=Stands();Says(TEXT("The market, toward noon"));
        break;
    case Grove:
        {
            Light=TownSky(20.4f);Chart({812,428},{878,496});
            const FVector2D W=Wood;for(const FVector2D& R:Round)if(!Paths.Open(W+R))UE_LOG(LogTemp,Display,TEXT("NIGHT a tree stands at %.0f,%.0f"),R.X,R.Y);
            Leg=0;Rests=0;Notice=0;bBehind=false;Stands(K,W+Round[0],W+Round[1]);Put(W+FVector2D(13,-14),K.Feet()+FVector(0,0,120));Says(TEXT("The olive trees above the town, after dark"),TEXT("He has lost sight of you. Get behind him"));ShotAt=2.2f;
        }
        break;
    }
}
void AOldAcquaintance::Followed(float Dt)
{
    // He keeps to the way the player went, some distance back, and has business of his own whenever he is looked at.
    FLakePerson& K=*Who(TEXT("kastor"));const FVector2D At=Stands();const float Step0=FVector2D::Distance(At,Last);if(Step0>1){Walked+=Step0;Last=At;Trail.Add(At);}
    const float Back=Gap(Metres(K.Feet()));const FVector To=K.Feet()+FVector(0,0,150)-Me->GetEye()->GetComponentLocation();
    const bool bLooks=(To.GetSafeNormal()|Me->GetControlRotation().Vector())>.90f&&Sees(Me->GetEye()->GetComponentLocation(),Me->GetControlRotation().Yaw,K.Feet()+FVector(0,0,110),3200,40)>0;
    if(bLooks&&Back<26)Watched+=Dt;else Watched=0;
    if(Watched>.5f&&FVector2D::Distance(At,LookedAt)>16){LookedAt=At;++Looks;Hint=Looks==1?TEXT("There he is again"):TEXT("Still there");HintLeft=3;UE_LOG(LogTemp,Display,TEXT("NIGHT he sees him behind him, %.0f m back, after %.0f m"),Back,Walked);}
    const float Room=bLooks?13:9;while(Trail.Num()>1&&FVector2D::Distance(Trail[0],At)>Room&&FVector2D::Distance(Metres(K.Feet()),Trail[0])<1.2f)Trail.RemoveAt(0);
    if((bLooks&&Back<20)||Back<Room||!Trail.Num()){K.Act(TEXT("Idle"));if(bLooks){const float Away0=(K.Feet()-Here).Rotation().Yaw+70;K.Face(K.Feet()+FRotator(0,Away0,0).Vector()*200,Dt);}}
    else Walks(K,Trail[0],Back>18?260:165,Dt);
}
void AOldAcquaintance::Prowls(const FHands& H,float Dt)
{
    FLakePerson& K=*Who(TEXT("kastor"));const FVector2D To=Wood+Round[Leg%5];
    if(Rests>0){Rests-=Dt;K.Act(TEXT("Idle"));const float Turn=K.Yaw()+34*FMath::Sin(Clock*1.7f)*Dt*2;K.Face(K.Feet()+FRotator(0,Turn,0).Vector()*200,Dt);}
    else if(Walks(K,To,105,Dt)){++Leg;Rests=2.6f;}
    const bool bSeen=Noticed({&K},1500,52,Dt,1.2f);const FVector D=Here-K.Feet();const bool bBack=FMath::Abs(FMath::FindDeltaAngleDegrees(K.Yaw(),D.Rotation().Yaw))>95;
    if(D.Size2D()<230&&bBack){Prompt=TEXT("E   Take him from behind");if(H.bUse){bBehind=true;Dark=FMath::Max(Dark,.5f);}}
    if(bBehind||bSeen)
    {
        Gauge=0;UE_LOG(LogTemp,Display,TEXT("NIGHT %s after %.0f s"),bBehind?TEXT("he has him from behind"):TEXT("the man has found him"),In);Goes(Knives);
        Story->Begin(TEXT("oa_grove"),{TEXT("Enough. Enough"),TEXT("Go on. Read it")});bQuiet=false;ShotAt=2;
    }
}
void AOldAcquaintance::Play(const FHands& H,float Dt)
{
    FLakePerson& K=*Who(TEXT("kastor"));
    switch(Stage)
    {
    case Market:
        if(Phase==0){K.Face(Spot(FigStall),Dt);if(In>1.4f){Phase=1;Story->Begin(TEXT("oa_notice"),{});bQuiet=false;}}
        else
        {
            if(In>4)Followed(Dt);
            Goal=Looks<2?TEXT("Walk through the town, and look back"):TEXT("He is still there. Go on, and let him follow");
            if(Looks>=2){After+=Dt;if(After>4){Hint.Reset();Enter(Grove);}}
        }
        break;
    case Grove:Prowls(H,Dt);break;
    case Knives:
        {
            const bool bFights=Story->Holding(TEXT("Enough. Enough"));
            if(Phase==0)
            {
                K.Act(TEXT("Idle"));K.Face(Here,Dt);if(!bFights)break;
                Phase=1;Foes={FLakeFoe(TEXT("kastor"),bBehind?3:4)};if(!bTold){bTold=true;if(UStaticMeshComponent* C=K.Wear(TEXT("Knife"),TEXT("hand_r"),{0,8,-9}))C->SetWorldRotation(FRotator(-70,0,0));}
                Arm(TEXT("Knife"));Goal=TEXT("Take the knife off him");UE_LOG(LogTemp,Display,TEXT("NIGHT the knives are out"));break;
            }
            if(Phase==1&&Brawl(H,Foes,Dt)){Phase=2;After=0;Hidden=Metres(K.Feet());UE_LOG(LogTemp,Display,TEXT("NIGHT he is beaten, struck %d, down %d"),Blows0,Downs);}
            if(Phase==2&&(After+=Dt)>1.8f)
            {
                Dark=FMath::Max(Dark,.7f);K.Doing=NAME_None;K.Act(TEXT("Kneel"));K.Stand(Spot(Hidden)-FVector(0,0,Knees),(Here-K.Feet()).Rotation().Yaw);Disarm();Goes(Down0);Story->Go();ShotAt=1.6f;
            }
        }
        break;
    case Down0:
        {
            const FString& P=Story->Picked;
            if(Story->Holding(TEXT("Go on. Read it")))Story->Go();
            if(bPicked&&P.Contains(TEXT("Search his cloak"))){LiftFrom(TEXT("RecordRolled"),FTransform(K.Feet()+FVector(0,0,36)));Rests=7;ShotAt=In+1.2f;}
            if((Rests-=Dt)<0&&Has(TEXT("RecordRolled")))Shows(TEXT("RecordRolled"),false);
            if(Phase==0)
            {
                K.Face(Here,Dt);if(!bPicked)break;
                if(P.Contains(TEXT("Kill him"))){Phase=1;After=0;Arm(TEXT("Knife"));}
                else if(P.Contains(TEXT("Tie him"))){Phase=3;After=0;Dark=1;K.Doing=NAME_None;K.Act(TEXT("Sit"));K.Stand(Spot(Hidden)-FVector(0,0,43),(Here-K.Feet()).Rotation().Yaw);const FVector B=Spot(Hidden);UStaticMeshComponent* C=Set(TEXT("Splint"),Hidden,Hidden+FVector2D(1,0),52,false,1.5f);C->SetWorldRotation(FRotator(0,K.Yaw(),0));}
                else if(P.Contains(TEXT("Go back to Scythopolis"))){Phase=4;After=0;K.Stand(Spot(Hidden),K.Yaw());K.Act(TEXT("Idle"));}
            }
            else if(Phase==1)
            {
                // He goes for the knife in the grass, and it has to be finished.
                Goal=TEXT("He is reaching for the knife");Prompt=TEXT("E   Finish it");K.Face(Here,Dt);After+=Dt;
                if(H.bUse||H.bStrike||After>5){Phase=2;After=0;Swing=.5f;Dark=.85f;K.Stand(Spot(Hidden),K.Yaw());K.Act(TEXT("Fall"),false);Goal.Reset();UE_LOG(LogTemp,Display,TEXT("NIGHT he kills him"));}
            }
            else if(Phase==2){Gauge=0;if((After+=Dt)>1.2f)Disarm();if(After>5.5f)Ends(7.5f);}
            else if(Phase==3){if(Rested(1.8f))Ends(7.5f);}
            else if(Phase==4){if(!bQuiet)K.Face(Here,Dt);else{Walks(K,Wood+FVector2D(18,-20),150,Dt);if((After+=Dt)>5)Ends(7.5f);}}
        }
        break;
    }
}
FString AOldAcquaintance::Outcome() const {return FString::Printf(TEXT("%s, %s, struck %d, down %d"),*Story->Text(TEXT("oa_follower")),bBehind?TEXT("from behind"):TEXT("found out"),Blows0,Downs);}

void AOldAcquaintance::Plays(FHands& H,float Dt)
{
    FLakePerson& K=*Who(TEXT("kastor"));static const bool bLoud=Flag(TEXT("LakeLoud"));
    switch(Stage)
    {
    case Market:
        {
            if(Phase==0||In<4){Gaze=K.Feet()+FVector(0,0,140);break;}
            // He walks on, and every so often turns round.
            if(Walked>18*(Looks+1)&&FVector2D::Distance(Stands(),LookedAt)>16.5f&&Gap(Metres(K.Feet()))<25&&Sees(Me->GetEye()->GetComponentLocation(),Me->GetControlRotation().Yaw,K.Feet()+FVector(0,0,110),3200,181)>0){Gaze=K.Feet()+FVector(0,0,140);break;}
            static int32 I=0;if(I<4&&Gap(Streets[I])<1.5f)++I;Drive(Streets[I]);
        }
        break;
    case Grove:
        {
            if(bLoud){const FVector To=K.Feet();Gaze=To+FVector(0,0,130);Me->AddMovementInput((To-Here).GetSafeNormal2D());break;}
            const FVector Back=K.Feet()-FRotator(0,K.Yaw(),0).Vector()*150;const float D=FVector::Dist2D(K.Feet(),Here);const bool bBack=FMath::Abs(FMath::FindDeltaAngleDegrees(K.Yaw(),(Here-K.Feet()).Rotation().Yaw))>80;
            // Behind him while he walks, and still while he looks round.
            if(bBack||D>1600){if(FVector::Dist2D(Back,Here)>70)Drive(Metres(Back));Gaze=K.Feet()+FVector(0,0,130);}
            H.bUse=D<225&&bBack&&Beats();
        }
        break;
    case Knives:if(Phase==1)Boxes(H,Foes);else Gaze=K.Feet()+FVector(0,0,Phase==2?40:148);break;
    case Down0:Gaze=Has(TEXT("RecordRolled"))?Me->GetEye()->GetComponentLocation()+FRotator(-14,K.Yaw()+180,0).Vector()*200:K.Feet()+FVector(0,0,Phase==2?25:Phase==4?140:Phase==3?95:150);H.bUse=Phase==1&&After>1.2f&&Beats();break;
    }
}
