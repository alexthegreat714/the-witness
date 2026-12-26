#include "SleepingDogs.h"
#include "LakeRegion.h"
#include "LakeStory.h"
#include "Townsfolk.h"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/PlayerController.h"

namespace
{
    enum{Money,Tombs,Chase,Hill};
    // In town metres. The oil is sold on the market street, the hides hang at the east end, and the oldest tomb is the middle one.
    const FVector2D Oil(-89.3,26.6),Yard(180.4,58.2),Mouth(52.2,162.9),Rocks(60.6,154.2),Below(33,139),Brow(74,170);
    const FLakeMood Moonlit=LakeMood(24,12,6,.4f,1.2f,-1.1f,1,0,.05f,0);
}
void ASleepingDogs::Begins()
{
    Story->RememberInformer();
    bShiphrah=Story->ShiphrahInformed();Away.Append({TEXT("E1 Shiphrah"),TEXT("W5 Merab"),TEXT("X3 Judah"),TEXT("X3 Zeri")});
}
void ASleepingDogs::Arrange()
{
    const TCHAR* One=bShiphrah?TEXT("shiphrah"):TEXT("judah");FLakePerson& T=bShiphrah?Bring(One,TEXT("Widow"),TEXT("Neighbor"),Oil,Oil+FVector2D(0,-2),{TEXT("Walk")}):Bring(One,TEXT("Salter"),TEXT("Pallu"),Yard,Yard+FVector2D(0,-2),{TEXT("Run")});
    switch(Stage)
    {
    case Money:
        Crowd(true,10.2f);Light=TownSky(10.2f);Found=0;Signs.Reset();
        if(bShiphrah)
        {
            Bring(TEXT("merab"),TEXT("Widow"),TEXT("Elder"),Oil+FVector2D(.3,-2.4),Oil,{TEXT("Sit")});Stands(T,Oil,Oil+FVector2D(.3,-2.4));Set(TEXT("Purse"),Oil+FVector2D(.35,-1.35),Oil,96,false,1.2f);Set(TEXT("Jar"),Oil+FVector2D(-.3,-1.4),Oil,92,false,.6f);
            Set(TEXT("BasketEmpty"),Oil+FVector2D(-.9,.2),Oil);Set(TEXT("LapBlue"),Oil+FVector2D(-.9,.2),Oil,24,false,1);Signs={{Oil+FVector2D(-.9,.2),TEXT("A new shawl. Last month she sold her loom")}};Put(Oil+FVector2D(-7.5,5.5),T.Feet()+FVector(0,0,140));
        }
        else
        {
            Bring(TEXT("zeri"),TEXT("Clerk"),TEXT("Yair"),Yard+FVector2D(1.5,-.5),Yard,{TEXT("Sit")},.95f);Bring(TEXT("tanner"),TEXT("Miriam"),TEXT("Neighbor"),Yard+FVector2D(1.1,.9),Yard,{TEXT("Sit")});Stands(T,Yard,Yard+FVector2D(1.5,-.4));
            MakeBeast(Ass);SetBeast(Ass,Yard+FVector2D(-5.6,2.2),Yard);Set(TEXT("Trough"),Yard+FVector2D(-6.4,.9),Yard);Set(TEXT("DyedCloth"),Yard+FVector2D(-2.5,5.2),Yard);Set(TEXT("Vat0"),Yard+FVector2D(3.4,3),Yard);Set(TEXT("Vat1"),Yard+FVector2D(4.6,1.2),Yard);
            Signs={{Yard+FVector2D(-5.6,2.2),TEXT("A new donkey, young and sleek")},{Yard+FVector2D(-2.5,5.2),TEXT("New hides, more than he can work by winter")}};Put(Yard+FVector2D(-10.5,-3.5),T.Feet()+FVector(0,0,140));
        }
        Says(bShiphrah?TEXT("The market, in the forenoon"):TEXT("The tanner's yard, in the forenoon"),TEXT("Who has new silver this summer? Look about"));
        break;
    case Tombs:
        {
            Light=Moonlit;Ass=FLakeBeast();FLakePerson& A=Bring(TEXT("alkimos"),TEXT("Clerk"),TEXT("Soldier"),{40,176},Mouth,{TEXT("Run"),TEXT("Punch"),TEXT("Hit")});T.Hide(true);A.Hide(true);Phase=0;Hidden=Apart=0;bHeard=bCaught=false;Notice=0;
            Set(TEXT("Boulder1"),Rocks+FVector2D(-1.3,1.5),Mouth,-15,true,1.05f);Set(TEXT("Boulder0"),Rocks+FVector2D(-2.3,-.4),Mouth,-10,true);Set(TEXT("Shrub"),Rocks+FVector2D(.4,2.3),Mouth);Set(TEXT("Lamp"),Mouth+FVector2D(1.1,1.7),Mouth,4);Lamp(Mouth+FVector2D(1.1,1.7),Mouth,3.2f,true);
            Put(Below,Spot(Mouth)+FVector(0,0,120));Says(TEXT("The tombs above the town, late at night"),TEXT("Get in among the rocks below the oldest tomb, where the lamp burns"));
        }
        break;
    case Hill:
        {
            Light=LakeMood(24,12,6,.32f,1.1f,-1.2f,1,0,.04f,0);for(auto& P:People)P.Value.Hide(true);
            // Every house has a lamp in it at this hour.
            for(const FVector2D& L:{FVector2D(-27,17),{-38,60},{-58,86},{8,52},{30,48},{62,90},{20,96},{-80,40},{90,40},{48,20},{120,60},{-12,86}})Glow(Spot(L)+FVector(0,0,210),26,14,false);
            Put(Brow,Spot({0,50})+FVector(0,0,-200));Says(TEXT("The hill above Capernaum"));
        }
        break;
    }
}
void ASleepingDogs::Silver(const FHands& H,float Dt)
{
    FLakePerson& T=*Who(bShiphrah?TEXT("shiphrah"):TEXT("judah"));
    if(Phase==0)
    {
        for(int32 I=0;I<Signs.Num();++I)if(!(Found&1<<I)&&Gap(Signs[I].Key)<2.6f){Prompt=TEXT("E   Look closer");if(H.bUse){Found|=1<<I;Hint=Signs[I].Value;HintLeft=4;UE_LOG(LogTemp,Display,TEXT("NIGHT he finds: %s"),Signs[I].Value);}break;}
        const bool bAll=Found==(1<<Signs.Num())-1;if(bAll)Goal=bShiphrah?TEXT("Stand near, and hear what she pays with"):TEXT("Stand near, and hear what he pays with");
        if(bAll&&HintLeft<1.2f&&Gap(Metres(T.Feet()))<5.5f){Phase=1;Story->Begin(TEXT("sd_money"),{});bQuiet=false;Goal.Reset();ShotAt=In+2.5f;}
    }
    else if(Rested(1.6f))Enter(Tombs);
    if(FLakePerson* O=Who(bShiphrah?TEXT("merab"):TEXT("zeri")))O->Face(T.Feet(),Dt);
}
void ASleepingDogs::Heard()
{
    if(bHeard)return;
    bHeard=true;UE_LOG(LogTemp,Display,TEXT("NIGHT they have heard him after %.0f s"),In);Goes(Chase);Apart=0;Foes={FLakeFoe(TEXT("alkimos"),3)};Foes[0].Runs=FVector2D(30,176);Strength=1;Goal=TEXT("Run! Lose him in the dark");ShotAt=1.2f;
}
void ASleepingDogs::Waits(const FHands& H,float Dt)
{
    FLakePerson &T=*Who(bShiphrah?TEXT("shiphrah"):TEXT("judah")),&A=*Who(TEXT("alkimos"));
    // Down behind the rocks, and still, nobody sees him.
    bHides=Gap(Rocks)<1.35f&&Me->GetVelocity().Size2D()<60;Down=FMath::FInterpTo(Down,bHides?48.f:0.f,Dt,5);
    if(Phase==0){if(bHides)Hidden+=Dt;if(Hidden>2||In>50){Phase=1;A.Hide(false);Stands(A,{40,175},Mouth);A.Act(TEXT("Walk"));Goal=TEXT("Somebody is coming. Keep still");}}
    else if(Phase==1)
    {
        const bool bThere=Walks(A,Mouth,150,Dt);if(bThere)A.Face(T.Shown()?T.Feet():Spot(Below),Dt);
        if(!T.Shown()&&Gap(Metres(A.Feet()))<16){T.Hide(false);Stands(T,{47,141},Mouth);}
        if(T.Shown()&&Walks(T,Mouth+FVector2D(-1.5,-.6),bShiphrah?115:145,Dt)&&bThere){Phase=2;Story->Begin(TEXT("sd_tombs"),{TEXT("Shiphrah. Natan"),TEXT("Judah. All")});bQuiet=false;ShotAt=In+3;Goal=TEXT("Listen");}
    }
    else
    {
        A.Face(T.Feet(),Dt);T.Face(A.Feet(),Dt);
        if(bPicked&&Story->Picked.Contains(TEXT("Back away"))){Heard();return;}
        if(Story->Holding(TEXT("Shiphrah. Natan"))||Story->Holding(TEXT("Judah. All"))){After+=Dt;Goal=TEXT("Wait until they are gone");Walks(A,{40,175},150,Dt);Walks(T,{47,141},130,Dt);if(After>6)Enter(Hill);return;}
    }
    if(Phase>0&&!bHides&&Noticed({&A,T.Shown()?&T:nullptr},1700,70,Dt,1.0f)){Story->Begin(TEXT("sd_heard"),{TEXT("Shiphrah. Natan"),TEXT("Judah. All")});Heard();}
    else if(bHides||Phase==0){Notice=FMath::Max(0.f,Notice-.3f*Dt);GaugeName=TEXT("Noticed");Gauge=Phase?Notice:0;}
}
void ASleepingDogs::Chased(const FHands& H,float Dt)
{
    FLakePerson &T=*Who(bShiphrah?TEXT("shiphrah"):TEXT("judah")),&A=*Who(TEXT("alkimos"));Down=Floored>0?62:FMath::FInterpTo(Down,0.f,Dt,6);
    if(T.Shown()&&Walks(T,{47,141},bShiphrah?150:330,Dt,!bShiphrah))T.Hide(true);
    const float D=FVector::Dist2D(A.Feet(),Here);
    if(!bCaught)
    {
        if(In>1.1f)Walks(A,Stands(),560,Dt,true);else A.Face(Here,Dt);
        if(D<170&&In>1.5f){bCaught=true;Goal=TEXT("Fight free");UE_LOG(LogTemp,Display,TEXT("NIGHT he is caught after %.0f s"),In);}
        const bool bSees=Sees(A.Feet()+FVector(0,0,158),A.Yaw(),Here,2600,80)>0;Apart=D>2300||(D>1100&&!bSees)?Apart+Dt:0;
        if(D>1300)Goal=TEXT("Keep out of his sight");
        if(Apart>2.5f){UE_LOG(LogTemp,Display,TEXT("NIGHT he has lost him after %.0f s, %.0f m off"),In,D/100);Enter(Hill);}
    }
    else if(Brawl(H,Foes,Dt)){if((After+=Dt)>2.2f){UE_LOG(LogTemp,Display,TEXT("NIGHT he has fought free, struck %d, down %d"),Blows0,Downs);Enter(Hill);}}
    else After=0;
}
void ASleepingDogs::Play(const FHands& H,float Dt)
{
    switch(Stage)
    {
    case Money:Silver(H,Dt);break;
    case Tombs:Waits(H,Dt);break;
    case Chase:Chased(H,Dt);break;
    case Hill:
        if(Phase!=9&&In>2){Phase=9;Story->Go();bQuiet=false;ShotAt=In+1.5f;}
        if(Phase==9&&Rested(2.6f))Ends(7.5f);
        break;
    }
}
FString ASleepingDogs::Outcome() const {return FString::Printf(TEXT("%s, %s, struck %d, down %d"),bShiphrah?TEXT("Shiphrah"):TEXT("Judah"),!bHeard?TEXT("unseen"):bCaught?TEXT("caught"):TEXT("got away"),Blows0,Downs);}

void ASleepingDogs::Plays(FHands& H,float Dt)
{
    static const bool bLoud=Flag(TEXT("LakeLoud")),bSlow=Flag(TEXT("LakeStray"));FLakePerson& T=*Who(bShiphrah?TEXT("shiphrah"):TEXT("judah"));
    switch(Stage)
    {
    case Money:
        for(int32 I=0;I<Signs.Num();++I)if(!(Found&1<<I)){Gaze=Spot(Signs[I].Key)+FVector(0,0,90);if(Gap(Signs[I].Key)>2.3f)Drive(Signs[I].Key);H.bUse=Gap(Signs[I].Key)<2.5f&&Beats();return;}
        Gaze=T.Feet()+FVector(0,0,140);if(Gap(Metres(T.Feet()))>3.6f)Drive(Metres(T.Feet()));
        break;
    case Tombs:
        if(bLoud&&Phase==2&&In>4)Me->AddMovementInput((Spot(Mouth)-Here).GetSafeNormal2D());
        else if(Gap(Rocks)>.6f)Drive(Rocks);
        if(Gap(Rocks)<2)Gaze=Spot(Mouth)+FVector(0,0,120);
        break;
    case Chase:
        if(bCaught)Boxes(H,Foes);
        else{const FVector2D To=Gap({75,140})>4&&In<8?FVector2D(75,140):FVector2D(95,122);Drive(To);if(!bSlow)Me->AddMovementInput((Spot(To)-Here).GetSafeNormal2D());else if(In>2)Me->GetVelocity();}
        break;
    case Hill:Gaze=Me->GetEye()->GetComponentLocation()+FRotator(-12,YawTo(Brow,{0,40}),0).Vector()*300;break;
    }
}
