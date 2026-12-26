#include "FairShare.h"
#include "LakeRegion.h"
#include "LakeStory.h"
#include "Townsfolk.h"
#include "Camera/CameraComponent.h"
#include "Components/DynamicMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/PlayerController.h"

namespace
{
    enum{Dusk,Reeds,Boats,Caught,Home};
    // The shore in town metres; the reeds and the boats on the lake map.
    const FVector2D Waits(-20.6,-8.9),HideM(1660.5,572.5),MeetM(1691,598),BuyM(1693,602.4),FromM(1588,652),OffM(1850,690);
    const FVector Rowing(-95,0,32),Standing(-6,16,74);
    const FLakeMood Moonlit=LakeMood(24,12,6,.4f,1.2f,-1.1f,1,0,.06f,0);
}
void AFairShare::Begins()
{
    Away.Add(TEXT("W1 Yair"));Away.Add(TEXT("H15 Pashhur"));Bed.Make(this,*this,false);MakeBoat(Skiff,TEXT("Skiff"),.62f);MakeBoat(Ours,TEXT("BoatMoored"),1);MakeBoat(Buyer,TEXT("Skiff"),.62f);
    for(int32 I=0;I<3;++I)Baskets.Add(Piece(TEXT("BasketFish"),Ours.Hull.Root.Get(),FTransform(FRotator(0,40*I,0),FVector(70+62*I,I==1?-30:26,-12))));Holds(TEXT("BasketFish"),FTransform(FRotator(-6,15,0),FVector(56,0,-52)));
}
void AFairShare::Arrange()
{
    switch(Stage)
    {
    case Dusk:
        {
            Crowd(true,18.6f);Light=TownSky(18.6f);FLakePerson& Y=Bring(TEXT("yair"),TEXT("Clerk"),TEXT("Yair"),Waits+FVector2D(9,5),Waits,{TEXT("Run"),TEXT("Sit")});Y.Wear(TEXT("Tablet"),TEXT("hand_l"),{0,6,-7});
            Put(Waits,Spot(Waits+FVector2D(5,3))+FVector(0,0,130));Says(TEXT("The shore, at evening"));
        }
        break;
    case Reeds:
        {
            Light=Moonlit;SetBoat(Ours,Map(FromM.X,FromM.Y),Map(MeetM.X,MeetM.Y));SetBoat(Buyer,Map(BuyM.X,BuyM.Y),Map(BuyM.X+10,BuyM.Y));SetBoat(Skiff,Map(HideM.X,HideM.Y),Map(HideM.X+20,HideM.Y+16));Embark(Skiff,Rowing);Buyer.bShipped=true;
            FRandomStream R(9);for(int32 I=0;I<34;++I){const double A=R.FRandRange(0,2*PI),D=R.FRandRange(2.6f,9);const FVector2D P(HideM.X-1.5+D*FMath::Cos(A),HideM.Y-1.5+D*FMath::Sin(A));if(P.X>HideM.X+1&&P.Y>HideM.Y&&FMath::Abs((P.Y-HideM.Y)-(P.X-HideM.X)*.8)<2.2)continue;const FVector2D Q=Map(P.X,P.Y);UStaticMeshComponent* C=Set(TEXT("Reeds"),Q,Q+FVector2D(FMath::Cos(A),FMath::Sin(A)),0,false,R.FRandRange(1.f,1.4f));FVector L=C->GetComponentLocation();L.Z=FMath::Max(L.Z,-95.);C->SetWorldLocation(L);}
            Bring(TEXT("pashhur"),TEXT("Salter"),TEXT("Zimri"),Waits,Waits,{TEXT("Sit"),TEXT("Punch"),TEXT("Hit"),TEXT("Fall")});Bring(TEXT("crewman"),TEXT("Clerk"),TEXT("Pallu"),Waits,Waits,{TEXT("Sit"),TEXT("Punch"),TEXT("Hit")});Bring(TEXT("mattan"),TEXT("Cook"),TEXT("Elder"),Waits,Waits,{TEXT("Sit")});
            Foes={FLakeFoe(TEXT("crewman"),3),FLakeFoe(TEXT("pashhur"),4)};bHeld=bSwims0=bShouted=false;Over=Slide0=0;for(auto& B:Baskets)if(B.IsValid())B->SetVisibility(true);
            Says(Tries?TEXT("The next night"):TEXT("The reeds, in the night"),TEXT("Keep still in the reeds, and watch"));ShotAt=16;
        }
        break;
    case Home:
        {
            Light=LakeMood(13,168,6,.3f,1.25f,-1.05f,.8f,0,.04f,0);FLakePerson& Y=Bring(TEXT("yair"),TEXT("Clerk"),TEXT("Yair"),Waits,Waits,{TEXT("Run"),TEXT("Sit")});Sits(Y,Waits+FVector2D(2.4,.8),Waits);SetBoat(Skiff,Waits+FVector2D(-1.5,-9),Waits+FVector2D(-2,0));Skiff.bShipped=true;
            Put(Waits+FVector2D(-.4,-1.6),Y.Feet()+FVector(0,0,100));Says(TEXT("The shore, before dawn"));if(Story->Text(TEXT("fs_proof"))==TEXT("baskets"))Shows(TEXT("BasketFish"),true);
        }
        break;
    }
}
void AFairShare::Shouts(int32 Which){Story->Count(TEXT("fs_line"),Which);Story->Begin(TEXT("fs_shout"),{});}
void AFairShare::Seats(float Dt)
{
    // Two in the family's boat, and the buyer in his own.
    const float Turn=FMath::FindDeltaAngleDegrees(Ours.Hull.Head,(Here-Ours.Hull.Pos).Rotation().Yaw);const bool bUp=Stage!=Reeds;
    for(int32 I=0;I<2;++I)
    {
        FLakePerson& P=*Who(*Foes[I].Name);if(Foes[I].bOut&&I==0)continue;
        if(Stage==Caught){if(!bSwims0)Aboard(P,Ours,{-30,-20,4},Turn);continue;}
        if(!bUp)Aboard(P,Ours,I?FVector(-150,0,26):FVector(95,-8,26),I?0:180);
        else Aboard(P,Ours,FVector(I?-70:40,bHeld?-52:-24,-14),Turn,false);
    }
    if(Buyer.bOut)Aboard(*Who(TEXT("mattan")),Buyer,{22,0,-3},Stage==Reeds?-90:180);
}
void AFairShare::Play(const FHands& H,float Dt)
{
    const FVector2D Meets=Map(MeetM.X,MeetM.Y);
    switch(Stage)
    {
    case Dusk:
        {
            FLakePerson& Y=*Who(TEXT("yair"));
            if(Phase==0){if(Walks(Y,Waits+FVector2D(1.7,.9),330,Dt,true)||In>10){Phase=1;Story->Begin(TEXT("fs_yair"),{});bQuiet=false;ShotAt=In+1.5f;}}
            else{Y.Act(TEXT("Idle"));Y.Face(Here,Dt);if(Rested(1.2f))Enter(Reeds);}
        }
        break;
    case Reeds:
        {
            Rows(Skiff,H.Pull,H.Turn,Dt);const bool bThere=Steers(Ours,Meets,170,Dt);if(bThere){Ours.bShipped=true;Ours.Hull.Head+=FMath::FindDeltaAngleDegrees(Ours.Hull.Head,YawTo(Meets,Map(MeetM.X+10,MeetM.Y)))*FMath::Min(1.f,Dt*1.2f);}else Ours.bShipped=false;
            const float Off=FVector::Dist2D(Skiff.Hull.Pos,Ours.Hull.Pos)/100;
            if(Phase==0&&(bThere||In>45)&&(After+=Dt)>.8f){Phase=1;After=0;Story->Begin(TEXT("fs_watch"),{});bQuiet=false;Goal=TEXT("Listen");ShotAt=In+2;}
            if(Phase==1&&Rested(.6f)){Phase=2;After=0;Goal=TEXT("Row in, before they part");}
            if(Phase==2){After+=Dt;if(In<200&&After<9)Prompt=TEXT("W   Pull     A D   Steer");}
            if(Off<15||(Off<24&&Skiff.Hull.Speed>240)){Goes(Boats);Story->Begin(TEXT("fs_fight"),{});bQuiet=false;Buyer.bShipped=false;UE_LOG(LogTemp,Display,TEXT("NIGHT they see him, %.0f m off"),Off);break;}
            if(After>75){++Tries;Hint=TEXT("They have parted, and gone. Tomorrow night they come again");HintLeft=5;Enter(Reeds);}
        }
        break;
    case Boats:
        {
            if(Buyer.bOut&&Steers(Buyer,Map(OffM.X,OffM.Y),230,Dt)){Buyer.bOut=false;Buyer.Hull.Root->SetVisibility(false,true);Who(TEXT("mattan"))->Hide(true);}
            const FVector Q=Ours.Hull.At().InverseTransformPosition(Skiff.Hull.Pos);
            if(!bHeld)
            {
                Rows(Skiff,H.Pull,H.Turn,Dt);Goal=TEXT("Get alongside, and catch hold of her");
                if(FMath::Abs(Q.Y)<470&&FMath::Abs(Q.X)<470){Prompt=TEXT("E   Catch hold of the rail");if(H.bUse){bHeld=true;Skiff.bShipped=true;Seat=Standing;Arm(TEXT("Oar"));if(Paddle)Paddle->SetWorldScale3D(FVector(.40f));Goal=TEXT("Get them off your father's boat");ShotAt=In+2.4f;UE_LOG(LogTemp,Display,TEXT("NIGHT alongside after %.0f s"),In);}}
                break;
            }
            const FVector To=Ours.Hull.Pos-Ours.Hull.Way()*15-FRotator(0,Ours.Hull.Head+90,0).Vector()*185;Skiff.Hull.Pos=FMath::VInterpTo(Skiff.Hull.Pos,To,Dt,2.4f);Skiff.Hull.Head+=FMath::FindDeltaAngleDegrees(Skiff.Hull.Head,Ours.Hull.Head)*FMath::Min(1.f,2.2f*Dt);Skiff.Hull.Speed=Skiff.Hull.Spin=0;Skiff.Power=0;
            Seat.X=FMath::FInterpTo(Seat.X,Foes[0].bOut?-48:46,Dt,3);
            if(!bShouted&&bQuiet){bShouted=true;Shouts(0);}
            FLakeFoe& G=Foes[Foes[0].bOut?1:0];if(!G.bOut&&AtRail(H,G,Dt)&&!Foes[1].bOut){Shouts(1);Hint=TEXT("He is over the side");HintLeft=2;}
            if(Foes[0].bOut&&Over<2.5f)
            {
                // Over the far rail, and away to the reeds.
                Over+=Dt;FLakePerson& P=*Who(TEXT("crewman"));const float K=FMath::Clamp(Over/.9f,0.f,1.f);P.Act(TEXT("Hit"),false);P.Stand(Ours.Hull.At().TransformPosition(FVector(40,-52+230*K,-14+90*FMath::Sin(PI*K)-190*K*K)),P.Yaw(),FRotator(-70*K,0,0).Quaternion());if(Over>1.4f)P.Hide(true);
            }
            if(Foes[1].bOut){Disarm();Goes(Caught);Story->Begin(TEXT("fs_after"),{TEXT("Did it work?")});bQuiet=false;ShotAt=2;Dark=FMath::Max(Dark,.7f);Who(TEXT("pashhur"))->Doing=NAME_None;}
        }
        break;
    case Caught:
        {
            Who(TEXT("crewman"))->Hide(true);
            if(bPicked&&Story->Picked.Contains(TEXT("swim for it"))){bSwims0=true;for(auto& B:Baskets)if(B.IsValid())B->SetVisibility(false);}
            if(bSwims0){Slide0+=Dt;FLakePerson& P=*Who(TEXT("pashhur"));const float K=FMath::Clamp(Slide0/1.1f,0.f,1.f);P.Doing=NAME_None;P.Act(TEXT("Idle"));P.Stand(Ours.Hull.At().TransformPosition(FVector(-30,-20+220*K,-10+80*FMath::Sin(PI*K)-190*K*K)),P.Yaw(),FRotator(-60*K,0,0).Quaternion());if(Slide0>1.4f)P.Hide(true);}
            if(Story->Holding(TEXT("Did it work?"))&&(After+=Dt)>2.2f)Enter(Home);
        }
        break;
    case Home:
        if(Phase==0&&In>1.2f){Phase=1;Story->Go();bQuiet=false;}
        if(Phase==1&&Rested(2.6f)){Shows(TEXT("BasketFish"),false);Ends(6.4f);}
        break;
    }
    if(Stage>=Reeds&&Stage<=Caught&&Ship)Seats(Dt);
}
FString AFairShare::Outcome() const {return FString::Printf(TEXT("proof %s, struck %d, down %d, nights %d"),*Story->Text(TEXT("fs_proof")),Blows0,Downs,Tries+1);}

void AFairShare::Plays(FHands& H,float Dt)
{
    static const bool bIdle=Flag(TEXT("LakeIdle"));
    switch(Stage)
    {
    case Dusk:Eyes(TEXT("yair"));break;
    case Reeds:case Boats:
        if(bHeld){const FLakeFoe& G=Foes[Foes[0].bOut?1:0];Gaze=Who(*G.Name)->Feet()+FVector(0,0,130);H.bGuard=!bIdle&&G.Phase==2;H.bStrike=!H.bGuard&&G.Phase==3&&Beats();break;}
        Gaze=Ours.Hull.Pos+FVector(0,0,90);
        if(Stage==Boats||Phase==2)
        {
            const FVector To=Ours.Hull.Pos-FRotator(0,Ours.Hull.Head+90,0).Vector()*330;const float Off=FMath::FindDeltaAngleDegrees(Skiff.Hull.Head,(To-Skiff.Hull.Pos).Rotation().Yaw);H.Turn=FMath::Abs(Off)>6?FMath::Sign(Off):0;H.Pull=FVector::Dist2D(To,Skiff.Hull.Pos)>250&&FMath::Abs(Off)<70?1:0;H.bUse=Stage==Boats&&Beats();
        }
        break;
    case Caught:Gaze=Who(TEXT("pashhur"))->Feet()+FVector(0,0,bSwims0?60:105);break;
    case Home:Gaze=Who(TEXT("yair"))->Feet()+FVector(0,0,100);break;
    }
}
