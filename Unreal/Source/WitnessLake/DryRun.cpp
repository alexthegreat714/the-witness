#include "DryRun.h"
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
    enum{Landing,Crossing,Dump,Drift,Decoy,Hippos};
    // Map metres: x east, y south.
    const FVector2D HeapM(1669.3,539.3),BoatM(1674.2,551.6),EdgeM(1673.8,547.2),GidonM(1672.6,543.4),MidM(1770,1380),AimM(1850,1990),CoveM(1903.8,2078),MineM(1912.4,2076.6),BuyerM(1916.3,2076.9);
    const FVector Bench(-165,0,30);
    constexpr int32 Mine0=4;
    const FLakeMood Moonless=LakeMood(24,12,6,.13f,.9f,-1.75f,1,0,.06f,0);
    FVector2D M(const FVector2D& P){return ALakeMission::Metres(FVector(P.X*100,P.Y*100,0));}
}
void ADryRun::Begins()
{
    Bed.Make(this,*this,true);MakeBoat(Flat,TEXT("FlatBoat"),.8f);MakeBoat(Patrol,TEXT("BoatMoored"),1);MakeBoat(Skiff,TEXT("Skiff"),.62f);
    for(int32 I=0;I<6;++I)Sacks.Add(Piece(TEXT("Sacks"),Flat.Hull.Root.Get(),FTransform(FRotator(0,30+75*I,0),FVector(60+34*(I/2),I%2?22:-22,-14+4*(I/2)),FVector(.62f))));
    Holds(TEXT("Sacks"),FTransform(FRotator(0,20,12),FVector(46,24,-30),FVector(.5f)));Holds(TEXT("Purse"),FTransform(FRotator(0,40,0),FVector(56,13,-25)));
}
void ADryRun::Arrange()
{
    Lit=nullptr;Flare=nullptr;Bed.Show(Stage==Landing,false);if(Bed.Load.IsValid())Bed.Load->SetVisibility(Stage==Landing);
    FLakePerson& G=Bring(TEXT("gidon"),TEXT("Salter"),TEXT("Gidon"),M(GidonM),M(EdgeM),{TEXT("Sit"),TEXT("Run")});G.Hide(false);
    switch(Stage)
    {
    case Landing:
        Light=Moonless;Chart({1652,528},{1698,556});Borne=0;bSack=false;Stands(G,M(GidonM),M({1668,538}));SetBoat(Flat,M(BoatM),M({1676,580}));Flat.bShipped=true;for(auto& S:Sacks)if(S.IsValid())S->SetVisibility(false);
        for(int32 I=0;I<4;++I)Set(TEXT("Sacks"),M(HeapM+FVector2D(-.5+.9*(I%2),-.4+.7*(I/2))),M(HeapM+FVector2D(1+I,3)),0,false,.62f)->ComponentTags.Add(*FString::FromInt(I));
        Put(M({1666.6,543.4}),Spot(M(GidonM))+FVector(0,0,135));Says(TEXT("The reeds, on a night with no moon"));
        break;
    case Crossing:
        {
            Light=Moonless;for(auto& S:Sacks)if(S.IsValid())S->SetVisibility(true);SetBoat(Flat,M(MidM),M(AimM));Flat.bShipped=false;SetBoat(Patrol,M({1862,1392}),M({1790,1470}));Patrol.bOut=false;Patrol.Hull.Root->SetVisibility(false,true);Embark(Flat,Bench);Heavy=1.9f;Lead=Pull0=0;Dumped=0;Way.Reset();
            for(const TCHAR* N:{TEXT("soldier"),TEXT("second"),TEXT("third")})Bring(N,N[1]=='o'?TEXT("Salter"):TEXT("Clerk"),TEXT("Soldier"),M(GidonM),M(EdgeM),{TEXT("Sit")},1,true).Hide(true);
            Says(Caught0?TEXT("The lake, the next dark night"):TEXT("Halfway to Hippos"),TEXT("Row for the far shore"));ShotAt=6;
        }
        break;
    case Hippos:
        {
            Light=Moonless;Chart({1896,2062},{1928,2092});SetBoat(Flat,M(CoveM),M({1890,2078}));Flat.bShipped=true;const int32 Left=Dumped?4:6;for(int32 I=0;I<Sacks.Num();++I)if(Sacks[I].IsValid())Sacks[I]->SetVisibility(false);
            for(int32 I=0;I<Left;++I)Set(TEXT("Sacks"),M({1914.6+.95*(I%3),2079.4+.7*(I/3)}),M({1914.6+.95*(I%3)+1,2082.+I}),0,false,.75f);
            Bring(TEXT("demetrios"),TEXT("Cook"),TEXT("Zimri"),M(BuyerM),M(MineM));Stands(G,M({1913.2,2078.4}),M(BuyerM));Bring(TEXT("porter"),TEXT("Clerk"),TEXT("Slave"),M({1918.4,2079.8}),M({1915.4,2079.6}),{TEXT("Carry"),TEXT("Hold")}).bLaden=true;
            Set(TEXT("Stool"),M({1917.6,2078.3}),M(MineM));Set(TEXT("ShutterLamp"),M({1917.6,2078.3}),M(MineM),45);Glow(Spot(M({1917.2,2078.1}))+FVector(0,0,62),9,16,true);
            for(const FVector2D& P:{FVector2D(1911.6,2070.6),{1915.2,2069.4},{1919.4,2070.8},{1922.2,2075.2},{1922.6,2081},{1918.6,2085.6},{1913.4,2086.8}})Set(int32(P.X)%2?TEXT("Boulder1"):TEXT("Boulder0"),M(P),M(P+FVector2D(1,.4*FMath::Fmod(P.X,3))),-26,false,2.4f);
            Put(M(MineM),Spot(M(BuyerM))+FVector(0,0,135));Says(TEXT("The cove under Hippos"));
        }
        break;
    }
}
void ADryRun::Loads(const FHands& H,float Dt)
{
    const FVector2D Heap=M(HeapM),Boat=M(EdgeM);
    if(!bSack){Goal=FString::Printf(TEXT("Load the boat: %d of %d"),Borne,Mine0);if(Gap(Heap)<2.8f){Prompt=TEXT("E   Shoulder a sack");if(H.bUse){bSack=true;Shows(TEXT("Sacks"),true,.55f);for(UStaticMeshComponent* C:Props)if(C->ComponentHasTag(*FString::FromInt(Borne)))C->SetVisibility(false);}}}
    else{Goal=TEXT("Down to the boat with it");if(Gap(Boat)<2.2f){Prompt=TEXT("E   Lay it in the boat");if(H.bUse){bSack=false;Shows(TEXT("Sacks"),false);if(Sacks[Borne].IsValid())Sacks[Borne]->SetVisibility(true);++Borne;UE_LOG(LogTemp,Display,TEXT("NIGHT sack %d is in the boat after %.0f s"),Borne,In);if(Borne==Mine0)Enter(Crossing);}}}
}
void ADryRun::Crews(float Dt)
{
    if(!Flat.bOut||Stage==Hippos||Stage==Landing)return;
    FLakePerson& G=*Who(TEXT("gidon"));Aboard(G,Flat,{190,40,26.5},Story->Words.IsEmpty()||Stage>Crossing?18:165);
    if(Bed.Crew[0].Actor.IsValid())Aboard(Bed.Crew[0],Flat,{35,-46,26.5},180);
    if(Patrol.bOut){Aboard(*Who(TEXT("soldier")),Patrol,{250,0,30},0);Aboard(*Who(TEXT("second")),Patrol,{-150,0,26},0);Aboard(*Who(TEXT("third")),Patrol,{60,20,26},90);}
}
void ADryRun::Lantern(float Dt)
{
    if(!Patrol.bOut)return;
    if(!Lit.IsValid()){Glow(Patrol.Hull.Pos,42,26,false);Lit=Lamps.Last();Flare=Flames.Last();Lit->SetAttenuationRadius(2600);}
    const FVector At=Patrol.Hull.At().TransformPosition(FVector(385,0,210));Lit->SetWorldLocation(At);if(Flare.IsValid()){Flare->SetWorldLocation(At);Flare->SetWorldScale3D(FVector(FMath::Clamp(Off()/14,1.f,6.f)));}
}
void ADryRun::Fails(const TCHAR* Why){++Caught0;UE_LOG(LogTemp,Display,TEXT("NIGHT the patrol has them: %s, %.0f m, %.0f s"),Why,Off(),In);Enter(Crossing);Hint=FString(Why)+TEXT(" They took every sack out of her");HintLeft=6;}
void ADryRun::Away0(float Dt,float Pace)
{
    // Herod's boat comes on after whoever is in front of her.
    const FVector To=(Ship?Ship->Hull.Pos:Flat.Hull.Pos);Steers(Patrol,Metres(To),Pace,Dt);
}
void ADryRun::Play(const FHands& H,float Dt)
{
    FLakePerson& G=*Who(TEXT("gidon"));
    switch(Stage)
    {
    case Landing:
        if(Phase==0&&In>1.3f){Phase=1;Story->Begin(TEXT("dr_gidon"),{});bQuiet=false;ShotAt=In+1.5f;}
        if(Phase==1){G.Face(Here,Dt);if(Rested(1)){if(Story->Picked.Contains(TEXT("Not this time"))){bRefused=true;Ends(6.5f,TEXT("Another night, then"));}else Phase=2;}}
        if(Phase==2)Loads(H,Dt);
        break;
    case Crossing:
        {
            const bool bTalk=Phase==1;Rows(Flat,bTalk?0:H.Pull,bTalk?0:H.Turn,Dt,Heavy);
            if(Phase==0)
            {
                if(In<9)Prompt=TEXT("W   Pull     A D   Steer");
                if(In>13){Phase=1;const FVector F=Flat.Hull.Way(),R(-F.Y,F.X,0),P=Flat.Hull.Pos+F*7600-R*5200,T=Flat.Hull.Pos+F*2600+R*5200;SetBoat(Patrol,Metres(P),Metres(T));Story->Begin(TEXT("dr_crossing"),{});bQuiet=false;Goal.Reset();ShotAt=In+3;UE_LOG(LogTemp,Display,TEXT("NIGHT a lamp on the water, %.0f m off"),Off());}
                break;
            }
            // She comes across their bow, and takes her time.
            Patrol.Hull.Speed=FMath::FInterpTo(Patrol.Hull.Speed,Off()<38?20:110,Dt,1);Patrol.Hull.Pos+=Patrol.Hull.Way()*Patrol.Hull.Speed*Dt;Patrol.Power=.6f;Patrol.Stroke+=Dt*1.7f;
            if(bPicked){const FString& P=Story->Picked;Way=P.Contains(TEXT("Dump"))?TEXT("dumped"):P.Contains(TEXT("drift"))?TEXT("drifted"):TEXT("decoy");}
            if(!Way.IsEmpty()&&Rested(.5f))
            {
                Goes(Way==TEXT("dumped")?Dump:Way==TEXT("drifted")?Drift:Decoy);Lead=0;
                if(Stage==Decoy){Dark=1;const FVector F=Flat.Hull.Way(),R(-F.Y,F.X,0);SetBoat(Skiff,Metres(Flat.Hull.Pos+R*230),Metres(Flat.Hull.Pos+R*230-F*1000));Disembark();Embark(Skiff,{-95,0,32});}
            }
        }
        break;
    case Dump:
        Rows(Flat,Dumped<4?0:H.Pull,Dumped<4?0:H.Turn,Dt,Heavy);Away0(Dt,Dumped<4?70:178);
        if(Dumped<4)
        {
            Goal=FString::Printf(TEXT("Heave the sacks over the side: %d of 4"),Dumped);Prompt=TEXT("Hold E   Heave it over");if(H.bHold)Pull0+=Dt/1.1f;Bar=Pull0;BarLow=BarHigh=0;
            if(Pull0>=1){Pull0=0;++Dumped;if(Sacks[6-Dumped].IsValid())Sacks[6-Dumped]->SetVisibility(false);Heavy-=.16f;Dark=FMath::Max(Dark,.25f);if(Dumped==4){Lead=0;UE_LOG(LogTemp,Display,TEXT("NIGHT four sacks are in the lake after %.0f s"),In);}}
        }
        else{Lead+=Dt;Goal=TEXT("Row! Keep ahead of their lamp");if(Lead<6)Prompt=TEXT("W   Pull     A D   Steer");if(Lead>34&&Off()>26)Enter(Hippos);}
        if(Off()<11)Fails(TEXT("They came alongside."));
        break;
    case Drift:
        {
            // Every oar stroke is heard. She passes a boat's length off, and goes on.
            const bool bOars=FMath::Abs(H.Pull)+FMath::Abs(H.Turn)>.1f;Flat.bShipped=!bOars;Rows(Flat,H.Pull,H.Turn,Dt,Heavy);Goal=TEXT("Oars in. Do not touch them");
            const FVector F=Patrol.Hull.Way();const float Along=(Flat.Hull.Pos-Patrol.Hull.Pos)|F;
            if(Lead<1){Lead+=Dt*.02f;const FVector Side0=FRotator(0,Patrol.Hull.Head+90,0).Vector();const float Across=(Flat.Hull.Pos-Patrol.Hull.Pos)|Side0;if(Along>0)Patrol.Hull.Pos+=Side0*FMath::Clamp(Across-FMath::Sign(Across)*1150,-95.f,95.f)*Dt;}
            Patrol.Hull.Speed=FMath::FInterpTo(Patrol.Hull.Speed,125,Dt,1);Patrol.Hull.Pos+=F*Patrol.Hull.Speed*Dt;Patrol.Power=.7f;Patrol.Stroke+=Dt*1.8f;
            Notice=FMath::Clamp(Notice+(bOars?.55f:-.12f)*Dt,0.f,1.f);GaugeName=TEXT("Heard");Gauge=Notice;if(Phase==0&&Off()<17){Phase=1;ShotAt=In+.3f;UE_LOG(LogTemp,Display,TEXT("NIGHT she passes %.0f m off"),Off());}
            if(Notice>=1){Notice=0;Fails(TEXT("They heard the oars."));break;}
            if(Along<-4500||In>75){Gauge=0;Enter(Hippos);}
        }
        break;
    case Decoy:
        {
            Rows(Skiff,H.Pull,H.Turn,Dt);const float Gap0=Off();Lead+=Gap0<95?Dt:-Dt*.5f;Away0(Dt,FMath::Clamp(150+Gap0*2.2f,170.f,262.f));Goal=Gap0>70?TEXT("Not so fast. Let them see you"):Gap0<24?TEXT("Pull! They are close"):TEXT("Lead them off, away from the others");
            if(In<7)Prompt=TEXT("W   Pull     A D   Steer");if(Gap0<8){Fails(TEXT("They ran the skiff down."));break;}
            if(Lead>38){UE_LOG(LogTemp,Display,TEXT("NIGHT he has led them %.0f m from the grain"),FVector::Dist2D(Patrol.Hull.Pos,Flat.Hull.Pos)/100);Enter(Hippos);}
        }
        break;
    case Hippos:
        if(FLakePerson* D=Who(TEXT("demetrios")))D->Face(Story->Speaker==TEXT("gidon")?G.Feet():Here,Dt);
        G.Face(Story->Speaker==TEXT("gidon")&&!Story->Words.Contains(TEXT("Your share"))?Who(TEXT("demetrios"))->Feet():Here,Dt);
        if(Phase==0&&In>1.4f){Phase=1;Story->Begin(TEXT("dr_hippos"),{});bQuiet=false;ShotAt=In+2;}
        if(Phase==1&&Story->Words.Contains(TEXT("Your share")))Shows(TEXT("Purse"),true);
        if(Phase==1&&Rested(2)){Shows(TEXT("Purse"),false);Ends(6.2f);}
        break;
    }
    if(!bEnds&&Ship){Crews(Dt);Lantern(Dt);}
    if(bEnds)Bed.Leave();
}
FString ADryRun::Outcome() const {return FString::Printf(TEXT("%s, caught %d"),bRefused?TEXT("said no"):*Story->Text(TEXT("dr_way")),Caught0);}

void ADryRun::Plays(FHands& H,float Dt)
{
    static const bool bLoud=Flag(TEXT("LakeLoud"));
    const auto Head=[&](const FLakeBoat& B,const FVector& To){const float Off0=FMath::FindDeltaAngleDegrees(B.Hull.Head,(To-B.Hull.Pos).Rotation().Yaw);H.Turn=FMath::Abs(Off0)>5?FMath::Sign(Off0):0;H.Pull=FMath::Abs(Off0)<100?1:.4f;Gaze=B.Hull.Pos+B.Hull.Way()*1500+FVector(0,0,90);};
    switch(Stage)
    {
    case Landing:if(Phase<2)Eyes(TEXT("gidon"));else{const FVector2D To=bSack?M(EdgeM):M(HeapM+FVector2D(.4,1.3));if(Gap(To)>(bSack?1.6f:1.2f))Drive(To);H.bUse=Beats();}break;
    case Crossing:if(Phase==0)Head(Flat,Spot(M(AimM)));else Gaze=Patrol.Hull.Pos+FVector(0,0,150);break;
    case Dump:if(Dumped<4){H.bHold=true;Gaze=Patrol.Hull.Pos+FVector(0,0,150);}else Head(Flat,Flat.Hull.Pos+(Flat.Hull.Pos-Patrol.Hull.Pos)*3);break;
    case Drift:Gaze=Patrol.Hull.Pos+FVector(0,0,150);if(bLoud&&!Caught0)H.Pull=1;break;
    case Decoy:{Head(Skiff,Skiff.Hull.Pos+(Skiff.Hull.Pos-Patrol.Hull.Pos)*3);if(Off()>66)H.Pull=0;if(In>9&&In<13)Gaze=Patrol.Hull.Pos+FVector(0,0,150);}break;
    case Hippos:Eyes(TEXT("demetrios"));if(Story->Speaker==TEXT("gidon"))Eyes(TEXT("gidon"));break;
    }
}
