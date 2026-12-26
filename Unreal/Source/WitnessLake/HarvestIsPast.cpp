#include "HarvestIsPast.h"
#include "LakeRegion.h"
#include "LakeStory.h"
#include "Townsfolk.h"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/PlayerController.h"

namespace
{
    enum{Morning,Shed,Parting};
    // In town metres: the family's table and bed, and the ground behind the salting shed.
    const FVector2D TableAt(-25.9,14.9),HanBed(-27.45,16.04),Behind(-38.6,-.6),From(-33.8,.3);
}
int32 AHarvestIsPast::Pot() const
{
    int32 Sum0=Story->Number(TEXT("pot"))/16;const FString Tablet=Story->Text(TEXT("nq_choice"));
    if(Story->Past.Contains(TEXT("Worth Its Salt")))Sum0+=2;if(Story->Past.Contains(TEXT("Dry Run")))Sum0+=3;if(Tablet==TEXT("sold"))Sum0+=4;else if(Tablet==TEXT("run"))Sum0+=7;
    return Sum0+Story->Number(TEXT("bt_borrowed"));
}
void AHarvestIsPast::Begins()
{
    if(Story->BoatHome())Story->Mark(TEXT("on_boat_taken"),true);
    for(const TCHAR* N:{TEXT("S1 Tamar"),TEXT("S1 Hanan"),TEXT("S1 Miriam"),TEXT("S1 Eleazar")})Away.Add(N);
    // Old Yohana asks two denarii a month, and the summer is three months long.
    bTamar=Story->Is(TEXT("on_tamar_out"))||(Story->Text(TEXT("a2_road"))==TEXT("outlaw")&&Story->Is(TEXT("on_records_burned")));bHanan=Pot()>=6||Story->Text(TEXT("bp_choice"))==TEXT("arbel")||Story->Text(TEXT("bp_choice"))==TEXT("physician");Story->Mark(TEXT("tamar_home"),bTamar);Story->Mark(TEXT("hanan_recovered"),bHanan);
    UE_LOG(LogTemp,Display,TEXT("NIGHT the pot holds %d, Tamar home %d, Hanan %d"),Pot(),bTamar,bHanan);
}
void AHarvestIsPast::Arrange()
{
    switch(Stage)
    {
    case Morning:
        {
            Crowd(true,7.4f);Light=TownSky(7.4f);const FVector2D HerPlace=TableAt+FVector2D(.40,1.0),HanSits=TableAt+FVector2D(1.40,0),Mine=TableAt-FVector2D(.1,.95);
            const float Along=YawTo(TableAt,TableAt+FVector2D(1,0));UStaticMeshComponent* T=Set(TEXT("Supper"),TableAt,TableAt+FVector2D(1,0));T->SetWorldRotation(FRotator(0,Along,0));
            for(const FVector2D& P:{HerPlace,HanSits,Mine})Set(TEXT("Stool"),P,TableAt);
            const FTransform At=T->GetComponentTransform();for(const FVector& P:{FVector(62,0,36.5f),FVector(-40,-25,36.5f),FVector(3,28,36.5f),FVector(-14,-24,36.5f)}){UStaticMeshComponent* C=Set(TEXT("BowlFull"),TableAt,TableAt+FVector2D(1,0));C->SetWorldLocation(At.TransformPosition(P));}
            Glow(At.TransformPosition(FVector(5,0,60)),6,14,true);
            FLakePerson& M=Bring(TEXT("miriam"),TEXT("Miriam"),nullptr,HerPlace+FVector2D(-.75,.35),HerPlace,{TEXT("Sit"),TEXT("Hold")});
            if(bTamar){FLakePerson& S=Bring(TEXT("tamar"),TEXT("Miriam"),TEXT("Tamar"),HerPlace,TableAt,{TEXT("Sit")},.72f);Sits(S,HerPlace,TableAt,-6);}else{Set(TEXT("Stool"),TableAt+FVector2D(-.45,1.05),TableAt);Sits(M,TableAt+FVector2D(-.45,1.05),TableAt);}
            FLakePerson& H=Bring(TEXT("hanan"),TEXT("Salter"),nullptr,HanSits,TableAt,{TEXT("Sit")});if(bHanan)Sits(H,HanSits,TableAt);
            else{const FVector Way=FRotator(0,63.7f,0).Vector();H.Act(TEXT("Idle"));H.Lie(Spot(HanBed)+FVector(0,0,16),Way,FVector::UpVector);Set(TEXT("MatRed"),HanBed,HanBed+FVector2D(1,0));}
            Holds(TEXT("Staff"),FTransform(FVector(0,0,-400)));Put(Mine,Spot(TableAt)+FVector(0,0,82));Me->bSeated=true;Down=43;Says(TEXT("The next morning"));ShotAt=3;
        }
        break;
    case Shed:
        {
            Crowd(true,8.1f);Light=TownSky(8.1f);Me->bSeated=false;Down=0;const bool bNew=!Who(TEXT("eleazar"));FLakePerson& E=Bring(TEXT("eleazar"),TEXT("Clerk"),nullptr,Behind,From,{TEXT("Hold"),TEXT("Run")});if(bNew){E.Wear(TEXT("Knife"),TEXT("pelvis"),{-15,9,6});E.Wear(TEXT("Bundle"),TEXT("spine_03"),{0,30,8});}
            Put(From+FVector2D(3.5,1.2),E.Feet()+FVector(0,0,140));Says(TEXT("Behind the salting shed"),TEXT("Eleazar is waiting"));ShotAt=2.5f;
        }
        break;
    }
}
void AHarvestIsPast::Play(const FHands& H,float Dt)
{
    switch(Stage)
    {
    case Morning:
        {
            Down=43;if(Phase==0&&In>1.6f){Phase=1;Story->Begin(TEXT("hp_morning"),{TEXT("Dositheos has my name")});bQuiet=false;}
            FLakePerson& A=*Who(TEXT("hanan"));
            // He gets himself up on his stick, and stands there.
            if(bHanan&&A.Doing==TEXT("Sit")&&Story->Words.Contains(TEXT("stand at my own table"))){A.Act(TEXT("Idle"));Stands(A,TableAt+FVector2D(1.45,.25),TableAt);UStaticMeshComponent* C=Set(TEXT("Staff"),TableAt+FVector2D(1.25,.62),TableAt);C->SetWorldRotation(FRotator(0,0,4));Dark=FMath::Max(Dark,.35f);}
            if(Phase==1&&Story->Holding(TEXT("Dositheos has my name")))Enter(Shed);
        }
        break;
    case Shed:
        {
            FLakePerson& E=*Who(TEXT("eleazar"));if(Phase<2)E.Face(Here,Dt);
            if(Phase==0&&FVector::Dist2D(E.Feet(),Here)<330){Phase=1;Goal.Reset();Story->Go();bQuiet=false;ShotAt=In+1.5f;}
            if(Phase==1&&bPicked&&Story->Picked.Contains(TEXT("Embrace"))){bHolds=true;Phase=2;Close=0;}
            else if(Phase==1&&bPicked&&Story->Picked.Contains(TEXT("Go, then")))Phase=3;
            if(Phase==2)
            {
                // Two steps, and his arms round him.
                Close+=Dt;Me->Burden=.05f;const FVector To=Here+FRotator(0,(E.Feet()-Here).Rotation().Yaw,0).Vector()*52;if(Close<4.6f){if(FVector::Dist2D(E.Feet(),To)>8)E.Go(To,120,Dt,6);else E.Act(TEXT("Hold"));E.Face(Here,Dt);}else{E.Act(TEXT("Idle"));Me->Burden=1;Phase=3;}
            }
            if(Phase==3&&Rested(.8f)){Goes(Parting);Me->Burden=.35f;ShotAt=4;}
        }
        break;
    case Parting:
        {
            // West along the shore, and up toward Arbel. He does not look back.
            static const FVector2D Way0[]={{-45.4,-3.6},{-50.2,.6},{-58.6,10.2},{-68.2,19.8},{-71.8,29.4},{-90,43},{-120,50}};FLakePerson& E=*Who(TEXT("eleazar"));if(Phase<7&&Walks(E,Way0[Phase],150,Dt))++Phase;
            if(In>17||Phase>5){Me->Burden=1;Ends(8.6f,TEXT("End of Act 2"),TEXT("The harvest is past"));}
        }
        break;
    }
}
FString AHarvestIsPast::Outcome() const {return FString::Printf(TEXT("%s, tamar home %d, hanan recovered %d, boat %d, %s"),*Story->Text(TEXT("a2_road")),bTamar,bHanan,Story->Is(TEXT("on_boat_taken")),bHolds?TEXT("held on"):TEXT("let him go"));}

void AHarvestIsPast::Plays(FHands& H,float Dt)
{
    switch(Stage)
    {
    case Morning:{const FString& S=Story->Speaker;if(S==TEXT("hanan"))Gaze=Who(TEXT("hanan"))->Feet()+FVector(0,0,bHanan?110:40);else if(S==TEXT("tamar")&&bTamar)Gaze=Who(TEXT("tamar"))->Feet()+FVector(0,0,95);else if(S==TEXT("miriam"))Gaze=Who(TEXT("miriam"))->Feet()+FVector(0,0,bTamar?140:100);else Gaze=Spot(TableAt)+FVector(0,0,80);}break;
    case Shed:if(Phase==0)Drive(Metres(Who(TEXT("eleazar"))->Feet())+FVector2D(2.2,.4));Gaze=Who(TEXT("eleazar"))->Feet()+FVector(0,0,150);break;
    case Parting:Gaze=Who(TEXT("eleazar"))->Feet()+FVector(0,0,130);break;
    }
}
