#include "CleanHouse.h"
#include "LakeRegion.h"
#include "LakeStory.h"
#include "Townsfolk.h"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/PlayerController.h"

namespace
{
    enum{AtBooth,Shore,Winepress,Sweep,Evening};
    constexpr int32 Many=4;
    // In town metres. The press stands a few steps off the Chorazin road, and the road goes by on its west side.
    const FVector2D BoothAt(-166.9,58.8),Net(-28,-6.2),Press(52,381),Cistern(54.6,378.6),Tether(60.2,374.5),Behind(56.8,383.6),Shed(-32.6,-7.4);
    const FVector2D Holes[]={{93,352},{84,411}};
    const TCHAR* HoleName[]={TEXT("the dry well"),TEXT("the old tower")};
    const FVector2D Beat0[]={{49.5,346},{46,366},{46,384},{49.5,399},{58,413.5}};
    const FLakeMood Moonlit=LakeMood(24,12,6,.4f,1.2f,-1.1f,1,0,.05f,0);
}
void ACleanHouse::Begins()
{
    Holds(TEXT("Blades"),FTransform(FRotator(0,8,0),FVector(62,0,-34)));Away.Add(TEXT("S1 Eleazar"));
}
void ACleanHouse::Arrange()
{
    Phase=0;
    switch(Stage)
    {
    case AtBooth:
        {
            Crowd(true,12.3f);Light=TownSky(12.3f);
            Sits(Bring(TEXT("soldier"),TEXT("Salter"),TEXT("Soldier"),BoothAt,BoothAt,{TEXT("Sit")},1,true),BoothAt+FVector2D(1.9,.4),BoothAt+FVector2D(3.1,-1.2));Sits(Bring(TEXT("other"),TEXT("Clerk"),TEXT("Soldier"),BoothAt,BoothAt,{TEXT("Sit")},1,true),BoothAt+FVector2D(3.3,-1.0),BoothAt+FVector2D(1.9,.4));
            Set(TEXT("Stool"),BoothAt+FVector2D(1.9,.4),BoothAt);Set(TEXT("Stool"),BoothAt+FVector2D(3.3,-1.0),BoothAt);Set(TEXT("AwningLinen"),BoothAt+FVector2D(1.6,1.4),BoothAt+FVector2D(4,-3));
            Put(BoothAt+FVector2D(19,2.5),Spot(BoothAt)+FVector(0,0,130));Says(TEXT("The customs booth, at midday"),TEXT("Go by the booth. The soldiers are talking"));
        }
        break;
    case Shore:
        {
            Crowd(true,18.7f);Light=TownSky(18.7f);FLakePerson& E=Bring(TEXT("eleazar"),TEXT("Clerk"),nullptr,Net,Net+FVector2D(1,-3),{TEXT("Sit")});E.Wear(TEXT("Knife"),TEXT("pelvis"),{-15,9,6});Sits(E,Net,Net+FVector2D(.5,-3));Set(TEXT("NetArmful"),Net+FVector2D(.12,-.75),Net);
            Put(Net+FVector2D(8.5,-1),E.Feet()+FVector(0,0,110));Says(TEXT("The shore, at evening"),TEXT("Eleazar is mending a net by himself"));
        }
        break;
    case Winepress:
        {
            Light=Moonlit;Chart({936,176},{1046,282});Loaded=Leg=Put0=0;Hole=-1;Bray=Rests=Pull=Notice=Ears=0;bLeads=bLow=bNear=false;Heap.Reset();Slung.Reset();
            MakeBeast(Ass);SetBeast(Ass,Tether,Tether+FVector2D(3,-9));
            Set(TEXT("StoneJar"),Cistern+FVector2D(-.9,.7),Press);Set(TEXT("Stones1"),Cistern+FVector2D(.7,.9),Press);
            for(int32 I=0;I<Many;++I)Heap.Add(Set(TEXT("Blades"),Cistern+FVector2D(-.35+.7*(I%2),.28*(I/2)),Cistern+FVector2D(-.35+.7*(I%2),3),5+14*(I/2)));
            Set(TEXT("Well"),Holes[0],Holes[0]+FVector2D(0,-3),0,true);Set(TEXT("FieldTower"),Holes[1]+FVector2D(3.4,2.4),Holes[1],0,true);Set(TEXT("Pithos"),Holes[1],Holes[1]+FVector2D(1,0),-62);
            for(const TCHAR* N:{TEXT("soldier"),TEXT("other")}){FLakePerson& P=Bring(N,N[0]=='s'?TEXT("Salter"):TEXT("Clerk"),TEXT("Soldier"),Beat0[0],Beat0[1],{TEXT("Run")},1,true);if(N[0]=='o'){if(!P.Torch.IsValid())P.Wear(TEXT("Torch"),TEXT("hand_r"),{0,5,0});Brand(N,18,false);}P.Hide(true);}
            Put({66,368},Spot(Press)+FVector(0,0,60));Says(TEXT("The old winepress, in the middle of the night"),TEXT("Bring up the bundles, and load the donkey"));ShotAt=.8f;
        }
        break;
    case Sweep:
        {
            Light=TownSky(6.0f);Ass=FLakeBeast();
            Stands(Bring(TEXT("kallias"),TEXT("Clerk"),TEXT("Phoebus"),{47.2,377.5},Press,{},1,true),{47.2,377.5},Press);
            const TCHAR* Bodies[]={TEXT("Salter"),TEXT("Cook"),TEXT("Clerk"),TEXT("Salter")};const TCHAR* Call[]={TEXT("soldier"),TEXT("other"),TEXT("third"),TEXT("fourth")};
            for(int32 I=0;I<4;++I){FLakePerson& P=Bring(Call[I],Bodies[I],TEXT("Soldier"),Press,Cistern,{TEXT("Kneel"),TEXT("Carry"),TEXT("Hold")},1,true);const FVector2D At=Press+FVector2D(I<2?-1.1+3.4*I:-2.6+7*(I-2),I<2?-2.6:2.9);Stands(P,At,Press);if(I<2){P.Act(TEXT("Kneel"));P.Stand(Spot(At)-FVector(0,0,Knees),P.Yaw());}else P.bLaden=true;}
            for(const FVector2D& P:{FVector2D(-2.2,-3.6),{1.7,-4},{3.9,-1.6},{-3.9,1.2}})Set(TEXT("Stones1"),Press+P,Press);Set(TEXT("CutBlocks"),Press+FVector2D(4.6,3.2),Press);
            const FVector2D Look(75,365);Set(TEXT("Boulder0"),Look+FVector2D(-.2,1.8),Press,-20);Set(TEXT("Shrub"),Look+FVector2D(-1.6,.4),Press);Put(Look,Spot(Press)+FVector(0,0,80));Me->bSeated=true;Down=92;Says(TEXT("First light, on the hill above the road"));
        }
        break;
    case Evening:
        {
            Crowd(true,18.9f);Light=TownSky(18.9f);FLakePerson& E=Bring(TEXT("eleazar"),TEXT("Clerk"),nullptr,Shed+FVector2D(9,.5),Shed);E.Wear(TEXT("Knife"),TEXT("pelvis"),{-15,9,6});Put(Shed,Spot(Shed+FVector2D(6,.5))+FVector(0,0,140));Says(TEXT("Behind the salting shed, that evening"));
        }
        break;
    }
}
void ACleanHouse::Mutters(int32 Which)
{
    if(!bQuiet)return;
    Story->Count(TEXT("ch_line"),Which);Story->Begin(TEXT("ch_cache"),{});bQuiet=false;
}
void ACleanHouse::Loads(int32 Up)
{
    USceneComponent* R=Ass.Horse.Root.Get();if(!R)return;
    while(Slung.Num()<Up)
    {
        const int32 I=Slung.Num();UStaticMeshComponent* C=Set(TEXT("Blades"),Stands(),Stands()+FVector2D(1,0));C->AttachToComponent(R,FAttachmentTransformRules::KeepWorldTransform);C->SetRelativeLocationAndRotation(FVector(I/2?-16:4,I%2?-31:31,82+7*(I/2)),FRotator(0,0,I%2?-14:14));Slung.Add(C);
    }
    for(int32 I=0;I<Slung.Num();++I)if(Slung[I].IsValid())Slung[I]->SetVisibility(I<Up);
}
void ACleanHouse::Moves(const FHands& H,float Dt)
{
    FLakePerson &A=*Who(TEXT("soldier")),&B=*Who(TEXT("other"));const bool bCarries=Has(TEXT("Blades"));const FVector2D Donkey=Ass.Horse.Root.IsValid()?Metres(Ass.Horse.Root->GetComponentLocation()):Tether;
    bLow=H.bGuard;Down=FMath::FInterpTo(Down,bLow?88.f:0.f,Dt,7);Me->Burden=(bLow?.45f:1)*(bCarries?.62f:1);

    // Two men with a torch go up and down the road all night.
    const int32 Turn=Leg/5,I=Leg%5,At=Turn%2?4-I:I;
    if(Rests>0){Rests-=Dt;if(Rests<=0){A.Hide(false);B.Hide(false);Stands(A,Beat0[At],Beat0[2]);Stands(B,Beat0[At]+FVector2D(-1.2,0),Beat0[2]);A.Act(TEXT("Walk"));B.Act(TEXT("Walk"));}}
    else if(!A.Shown())Rests=In<2?15:24;
    else
    {
        if(Ears>0){Ears-=Dt;for(FLakePerson* P:{&A,&B}){P->Act(TEXT("Idle"));P->Face(Spot(Donkey),Dt);}}
        else
        {
            const bool bThere=Walks(A,Beat0[At],150,Dt);Walks(B,Beat0[At]+FVector2D(-1.2,Turn%2?.6:-.6),155,Dt);
            if(bThere){++Leg;if(I==4){A.Hide(true);B.Hide(true);Rests=22;}}
        }
    }
    const float Off=A.Shown()?Gap(Metres(A.Feet())):99;
    if(Off<34&&!bNear&&A.Shown()){bNear=true;Hint=TEXT("A torch on the road. Hold the right button to get down");HintLeft=4;Mutters(2);}
    if(Off>40)bNear=false;

    // The donkey hears them, and wants to say so.
    const bool bBeside=Gap(Donkey)<2.4f,bHush=bBeside&&H.bHold&&!bCarries;const float Theirs=A.Shown()?FVector2D::Distance(Metres(A.Feet()),Donkey):99;
    if(Theirs<30&&Ears<=0)Bray=FMath::Clamp(Bray+(bHush?-.5f:.085f)*Dt,0.f,1.f);else if(Ears<=0)Bray=FMath::Max(0.f,Bray-.1f*Dt);
    if(Bray>.55f&&bQuiet&&bBeside&&Brays==0){++Brays;Mutters(0);}
    if(Bray>=1&&Ears<=0){Bray=0;Ears=5;Ass.Shy=1.5f;++Brays;Hint=TEXT("The donkey brays. They have stopped to listen");HintLeft=3;UE_LOG(LogTemp,Display,TEXT("NIGHT the donkey brays, they are %.0f m off"),Theirs);}

    const bool bFar=bLow&&Off>7.5f;TArray<FLakePerson*> By;if(!bFar&&A.Shown())By={&A,&B};
    if(Noticed(By,Ears>0?3400:2600,Ears>0?70:42,Dt,1.3f))
    {
        ++Seen0;Notice=0;Dark=1;Ears=0;A.Hide(true);B.Hide(true);Leg=(Leg/5+1)*5;Rests=18;UE_LOG(LogTemp,Display,TEXT("NIGHT the patrol has seen him, %.0f m off"),Off);
        Put(Behind+FVector2D(14,6),Spot(Press)+FVector(0,0,60));Hint=TEXT("You ran, and lay in the thorns until they gave up");HintLeft=5;bNear=false;
    }
    if(Bray>.4f){GaugeName=TEXT("The donkey");Gauge=Bray;if(bBeside&&!bCarries&&!bHush)Prompt=TEXT("Hold E   Hush the donkey");}

    if(Loaded<Many)
    {
        Goal=bCarries?TEXT("Tie it on the donkey"):Loaded?*FString::Printf(TEXT("%d more to bring up"),Many-Loaded):TEXT("Bring up the bundles, and load the donkey");
        if(!bCarries&&Gap(Cistern)<1.9f)
        {
            Prompt=TEXT("Hold E   Drag a bundle out");
            if(H.bHold)Pull+=Dt/1.6f;else Pull=0;
            if(Pull>0){Bar=Pull;BarLow=BarHigh=0;}
            if(Pull>=1)
            {
                Pull=0;
                UStaticMeshComponent* Source=Heap.IsValidIndex(Many-1-Loaded)?Heap[Many-1-Loaded].Get():nullptr;
                LiftFrom(TEXT("Blades"),Source?Source->GetComponentTransform():FTransform(Spot(Cistern)));
                if(Source)Source->SetVisibility(false);
                if(Loaded==2)Mutters(1);
            }
        }
        else if(bCarries&&bBeside)
        {
            Prompt=TEXT("E   Tie it on");
            if(H.bUse)
            {
                Loads(++Loaded);
                UStaticMeshComponent* Pack=Slung.IsValidIndex(Loaded-1)?Slung[Loaded-1].Get():nullptr;
                LowerTo(TEXT("Blades"),FTransform(Spot(Donkey)+FVector(0,0,80)),Pack);
                Bray=FMath::Min(1.f,Bray+.12f);
                UE_LOG(LogTemp,Display,TEXT("NIGHT bundle %d is on the donkey after %.0f s"),Loaded,In);
                if(Loaded==Many)ShotAt=In+.5f;
            }
        }
    }
    else if(!bLeads){Goal=TEXT("Take the donkey by the rope");if(bBeside){Prompt=TEXT("E   Lead the donkey");if(H.bUse){bLeads=true;Hint=TEXT("There is a dry well down the slope to the east, and an old tower up the hill");HintLeft=7;}}}
    else
    {
        Goal=TEXT("Hide the blades: down the dry well, or in the pit by the old tower");
        for(int32 K=0;K<2;++K)if(Gap(Holes[K])<3)
        {
            Prompt=TEXT("Hold E   Let them down");if(H.bHold){Pull+=Dt/1.5f;Bar=Pull;BarLow=BarHigh=0;if(Pull>=1){Pull=0;Loads(Many-++Put0);if(Put0==Many){Hole=K;UE_LOG(LogTemp,Display,TEXT("NIGHT the blades are in %s after %.0f s, seen %d, brays %d"),HoleName[K],In,Seen0,Brays);Me->Burden=1;Enter(Sweep);return;}}}
        }
    }
}
void ACleanHouse::Play(const FHands& H,float Dt)
{
    switch(Stage)
    {
    case AtBooth:
        {
            const float D=Gap(BoothAt+FVector2D(2.6,-.3));
            if(Phase==0&&D<8.5f){Phase=1;Story->Begin(TEXT("ch_overhear"),{});bQuiet=false;ShotAt=In+1.5f;Goal=TEXT("Listen, and do not look as if you were");}
            if(D<2.4f){Hint=TEXT("\"Move along.\"");HintLeft=2;}
            if(Phase==1&&Rested(1.6f))Enter(Shore);
        }
        break;
    case Shore:
        {
            FLakePerson& E=*Who(TEXT("eleazar"));
            if(Phase==0){if(Gap(Net)<4){Phase=1;Story->Begin(TEXT("ch_eleazar"),{});bQuiet=false;Goal.Reset();ShotAt=In+1.5f;}}
            else if(Rested(1.4f))Enter(Winepress);
            if(Phase&&Story->Words.Contains(TEXT("Who told you")))E.Face(Here,Dt);
        }
        break;
    case Winepress:Moves(H,Dt);if(Ass.Horse.Root.IsValid())Leads(Ass,nullptr,Dt,bLeads);break;
    case Sweep:
        {
            // They carry the floor away stone by stone.
            const TCHAR* Call[]={TEXT("third"),TEXT("fourth")};for(int32 I=0;I<2;++I){FLakePerson& P=*Who(Call[I]);const FVector2D From=Press+FVector2D(-.6+1.8*I,-2.2),To=Press+FVector2D(I?5.6:-5.2,3.4);const bool bOut=FMath::Fmod(In+3.1f*I,11.f)<5.5f;P.bLaden=bOut;Walks(P,bOut?To:From,120,Dt);}
            if(Phase==0&&In>2.6f){Phase=1;Story->Begin(TEXT("ch_sweep"),{});bQuiet=false;ShotAt=In+1;}
            if(Phase==1&&Rested(2.6f)){Me->bSeated=false;Down=0;Enter(Evening);}
            if(!bQuiet&&Story->Words.Contains(TEXT("Somebody knew")))Who(TEXT("kallias"))->Face(Here,Dt);
        }
        break;
    case Evening:
        {
            FLakePerson& E=*Who(TEXT("eleazar"));if(Phase==0){if(Walks(E,Shed+FVector2D(1.9,.3),130,Dt)||In>14){Phase=1;Story->Begin(TEXT("ch_after"),{});bQuiet=false;ShotAt=In+1.5f;}}else{E.Act(TEXT("Idle"));E.Face(Here,Dt);if(Rested(2))Ends(19.5f);}
        }
        break;
    }
}
FString ACleanHouse::Outcome() const {return FString::Printf(TEXT("hidden in %s, seen %d, brays %d, trust %d"),Hole<0?TEXT("nothing"):HoleName[Hole],Seen0,Brays,Story->Number(TEXT("trust_eleazar")));}

void ACleanHouse::Plays(FHands& H,float Dt)
{
    static const bool bTower=Flag(TEXT("LakeTower")),bStray=Flag(TEXT("LakeStray"));
    switch(Stage)
    {
    case AtBooth:Gaze=Who(TEXT("soldier"))->Feet()+FVector(0,0,90);if(Gap(BoothAt)>7)Drive(BoothAt+FVector2D(6.4,-.5));break;
    case Shore:Gaze=Who(TEXT("eleazar"))->Feet()+FVector(0,0,95);if(Gap(Net)>2.6f)Drive(Net+FVector2D(1.9,-1.4));break;
    case Winepress:
        {
            const FLakePerson& A=*Who(TEXT("soldier"));const float Off=A.Shown()?Gap(Metres(A.Feet())):99;const FVector2D Donkey=Metres(Ass.Horse.Root->GetComponentLocation());const bool bCarries=Has(TEXT("Blades"));
            if(!bStray&&Off<(bLeads?20:30)&&A.Shown()){H.bGuard=true;Gaze=A.Feet()+FVector(0,0,100);H.bHold=!bCarries&&Gap(Donkey)<2.4f;return;}
            const FVector2D To=Loaded<Many?(bCarries?Donkey:Cistern):!bLeads?Donkey:Holes[bTower];const float Reach=Loaded<Many&&!bCarries?1.4f:bLeads?2.4f:1.9f;
            Gaze=Spot(To)+FVector(0,0,60);if(Gap(To)>Reach)Drive(To);else{H.bHold=true;H.bUse=Beats();}
        }
        break;
    case Sweep:Gaze=Spot(Press)+FVector(0,0,60);break;
    case Evening:Gaze=Who(TEXT("eleazar"))->Feet()+FVector(0,0,150);break;
    }
}
