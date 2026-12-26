#include "NobodyHome.h"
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
    enum{Rocks,House,Night,Hut};
    // The rocks, the road and the hut on the lake map; Abiud's gate in town metres.
    const FVector2D GateAt(59.7,71.6),InGate(59.4,71.9),Mat(61.4,76.2),YoseM(1450.6,430),FromM(1313,448),HutM(1488,418),MouthM(1484.6,418),InsideM(1489,418);
    const FLakeMood Dusk=TownSky(18.75f),Moonlit=LakeMood(24,12,6,.4f,1.2f,-1.1f,1,0,.05f,0),Small=LakeMood(13,168,6,.3f,1.25f,-1.05f,.8f,0,.04f,0);
}
void ANobodyHome::Begins()
{
    for(const TCHAR* N:{TEXT("E2 Hodiah"),TEXT("E2 Ittai"),TEXT("E2 Tirzah"),TEXT("E2 Abiud")})Away.Add(N);
}
void ANobodyHome::Child(FLakePerson& P,FVector2D At,FVector2D Feet)
{
    const FVector Along=(FVector(Town(Feet),0)-FVector(Town(At),0)).GetSafeNormal();P.Hide(false);P.Act(TEXT("Idle"));P.Lie(Spot(At)+FVector(0,0,10),-Along,FVector::UpVector);
}
void ANobodyHome::Arrange()
{
    const auto Yose=[&](FVector2D At,FVector2D Faces)->FLakePerson&{const bool bNew=!Who(TEXT("yose"));FLakePerson& P=Bring(TEXT("yose"),TEXT("Clerk"),TEXT("Yose"),At,Faces);if(bNew)P.Wear(TEXT("RagHood"),TEXT("head"),{0,1.5,6.5});return P;};
    const auto Kin=[&](FVector2D At,FVector2D Faces)
    {
        const bool bNew=!Who(TEXT("hodiah"));FLakePerson& H=Bring(TEXT("hodiah"),TEXT("Miriam"),TEXT("Neighbor"),At,Faces,{TEXT("Run"),TEXT("Sit"),TEXT("Kneel"),TEXT("Carry"),TEXT("Hold")});if(bNew)H.Wear(TEXT("Bundle"),TEXT("spine_03"),{0,30,8});
        Bring(TEXT("ittai"),TEXT("Clerk"),TEXT("Villager"),At+FVector2D(.8,.4),Faces,{TEXT("Run"),TEXT("Sit"),TEXT("Kneel")},.68f);Bring(TEXT("tirzah"),TEXT("Miriam"),TEXT("Rags"),At+FVector2D(-.8,.4),Faces,{TEXT("Sit")},.62f);return &H;
    };
    switch(Stage)
    {
    case Rocks:
        {
            Light=Dusk;Chart({1420,400},{1470,440});const FVector2D At=Map(YoseM.X,YoseM.Y);const FVector2D Fire=Map(1449.4,432);Set(TEXT("Campfire"),Fire,At);Glow(Spot(Fire)+FVector(0,0,8),14,30,true);
            FLakePerson& Y=Yose(At,Map(1446,424));Put(Map(1446.6,425.4),Y.Feet()+FVector(0,0,145));Says(TEXT("The lepers' rocks, at nightfall"));
        }
        break;
    case House:
        {
            Crowd(true,23.6f);Light=Moonlit;Kin(InGate,GateAt+FVector2D(0,-3));Set(TEXT("MatRed"),Mat,Mat+FVector2D(1,0));Child(*Who(TEXT("ittai")),Mat+FVector2D(.1,.3),Mat+FVector2D(1,.3));Child(*Who(TEXT("tirzah")),Mat+FVector2D(.1,-.35),Mat+FVector2D(1,-.35));
            Lamp(Mat+FVector2D(-.9,1.1),GateAt,5,true);Set(TEXT("BasketEmpty"),Mat+FVector2D(-1.2,.2),GateAt,0,false,1.5f);Street({GateAt,{70,69}});
            Put({69,69.4},Spot(InGate)+FVector(0,0,140));Says(TEXT("Abiud's street, past midnight"),TEXT("Knock at Abiud's gate"));
        }
        break;
    case Night:
        {
            Light=Moonlit;Chart({1296,396},{1500,470});Way=Road(TEXT("Shore road"),FromM,{1500,396});Behind=Far=0;Told=0;bComes=bPast=bLow=false;Notice=0;Trod.Reset();
            const FVector2D At=Map(FromM.X,FromM.Y),On=Way.Num()>20?Metres(Way[14]):Map(1328,437);FLakePerson* H=Kin(At+FVector2D(-2,.4),On);H->bLaden=true;Who(TEXT("tirzah"))->Hide(false);
            for(const TCHAR* N:{TEXT("soldier"),TEXT("other")}){const bool bNew=!Who(N);FLakePerson& P=Bring(N,N[0]=='s'?TEXT("Salter"):TEXT("Clerk"),TEXT("Soldier"),At,On,{},1,true);if(bNew&&N[0]=='o')P.Wear(TEXT("Torch"),TEXT("hand_r"),{0,5,0});P.Hide(true);}
            // Somewhere to lie down, on either side.
            FRandomStream R(31);for(int32 I=22;I<Way.Num()-20;I+=17){const FVector F=(Way[I+1]-Way[I]).GetSafeNormal2D();const float S=I%2?1:-1;const FVector2D P=Metres(Way[I]+FVector(-F.Y,F.X,0)*S*R.FRandRange(1000,1300));Set(I%3?TEXT("Boulder0"):TEXT("Boulder1"),P,On,-18,false,R.FRandRange(1.1f,1.6f));Set(TEXT("Shrub"),P+FVector2D(1.5,.5),On,0,false,1.3f);}
            Put(At,Spot(On)+FVector(0,0,130));Me->Burden=.66f;Says(TEXT("The Bethsaida road, before the cocks crow"),TEXT("Take them to the hut past the lepers' rocks"));ShotAt=5;
        }
        break;
    case Hut:
        {
            Light=Small;Chart({1468,404},{1502,434});const FVector2D In0=Map(InsideM.X,InsideM.Y),Mouth=Map(MouthM.X,MouthM.Y),Stone=Map(1477.5,419.5);
            FLakePerson* H=Kin(Map(1487.2,416.9),Mouth);H->bLaden=true;Stands(*Who(TEXT("ittai")),Map(1488,416.2),Mouth);
            Set(TEXT("Boulder1"),Stone,Mouth,-28,false,.8f);Set(TEXT("BasketBread"),Stone,Mouth,24);Set(TEXT("Jar"),Stone+FVector2D(.9,.4),Mouth);Yose(Map(1471,421.5),Mouth);Lamp(Map(1489.9,419.9),Mouth,4,true);
            Put(Map(1486.2,418.6),H->Feet()+FVector(0,0,140));Says(TEXT("The shepherd's hut"));
        }
        break;
    }
}
void ANobodyHome::Family(float Dt)
{
    // They walk where he walked, the boy at his mother's cloak, and the girl asleep in his arms.
    if(!Trod.Num()||FVector2D::Distance(Trod.Last(),Metres(Here))>.35f)Trod.Add(Metres(Here));
    const TCHAR* Call[]={TEXT("hodiah"),TEXT("ittai")};
    for(int32 I=0;I<2;++I)
    {
        FLakePerson& P=*Who(Call[I]);const int32 K=Trod.Num()-1-(I?9:6);const FVector2D To=K>=0?Trod[K]:Metres(P.Feet());const float Off=FVector::Dist2D(Here,P.Feet());const bool bStill=Me->GetVelocity().Size2D()<20;
        if(bLow&&bStill&&Off<650){if(P.Doing!=TEXT("Kneel")){P.bLaden=false;P.Act(TEXT("Kneel"));P.Stand(P.Feet()-FVector(0,0,Knees*P.Actor->GetActorScale3D().Z),P.Yaw());}continue;}
        if(P.Doing==TEXT("Kneel")){P.bLaden=I==0;P.Act(TEXT("Idle"));P.Stand(Spot(Metres(P.Feet())),P.Yaw());}
        if(FVector::Dist2D(FVector(Town(To),0),P.Feet())>55)P.Go(Spot(To),FMath::Clamp(Off*.95f,90.f,360.f),Dt,20,false);else{P.Act(TEXT("Idle"));}
        if(P.Body.IsValid()&&P.Doing!=TEXT("Idle"))P.Body->SetPlayRate(FMath::Clamp(Off*.95f/(140*float(P.Actor->GetActorScale3D().Z)),.6f,1.9f));
    }
    const FRotator Turn(0,Me->GetControlRotation().Yaw,0);Who(TEXT("tirzah"))->Lie(Here+Turn.RotateVector({58,0,26-FMath::Min(Down,30.f)}),Turn.RotateVector({0,1,.14}),FVector(0,0,1));
}
void ANobodyHome::Walk0(const FHands& H,float Dt)
{
    bLow=H.bGuard;Down=FMath::FInterpTo(Down,bLow?86.f:0.f,Dt,7);Me->Burden=bLow?.3f:.66f;
    int32 At=0;for(int32 I=1;I<Way.Num();++I)if(FVector::Dist2D(Way[I],Here)<FVector::Dist2D(Way[At],Here))At=I;
    const float Off=Way.Num()?FVector::Dist2D(Way[At],Here)/100:0;Far=FMath::Max(Far,float(At));
    const auto Speaks=[&](int32 Which){Story->Count(TEXT("nh_line"),Which);Story->Begin(TEXT("nh_move"),{});bQuiet=false;++Told;};
    if(bQuiet&&Told==0&&In>6)Speaks(0);if(bQuiet&&Told==1&&Rested(.5f))Speaks(1);
    FLakePerson &A=*Who(TEXT("soldier")),&B=*Who(TEXT("other"));
    if(!bComes&&Far>46&&bQuiet)
    {
        bComes=true;Behind=FMath::Max(1.f,Far-44);Speaks(2);Hint=TEXT("Get well off the road, and hold the right button to get down");HintLeft=6;ShotAt=In+7;
        const FVector P=Way[int32(Behind)];for(FLakePerson* Q:{&A,&B}){Q->Hide(false);Q->Stand(P,(Way[int32(Behind)+2]-P).Rotation().Yaw);Q->Act(TEXT("Walk"));}Brand(TEXT("other"),26,false);
    }
    const bool bHere=bComes&&!bPast;Goal=bHere?TEXT("Off the road, and down, until they have gone by"):TEXT("Take them to the hut past the lepers' rocks");
    if(bHere)
    {
        Behind+=Dt*2.15f;
        if(Behind>Way.Num()-3||(Behind>Far+38&&Behind>At+38)){bPast=true;A.Hide(true);B.Hide(true);Notice=0;UE_LOG(LogTemp,Display,TEXT("NIGHT the torch has gone by after %.0f s"),In);return;}
        for(int32 I=0;I<2;++I)
        {
            FLakePerson& P=I?B:A;const int32 K=FMath::Clamp(int32(Behind),1,Way.Num()-3);const FVector F=(Way[K+1]-Way[K-1]).GetSafeNormal2D(),Q=FMath::Lerp(Way[K],Way[K+1],Behind-K)+FVector(-F.Y,F.X,0)*(I?55:-55)-F*70*I;
            P.Stand(Ground(FVector2D(Q)),F.Rotation().Yaw);P.Act(TEXT("Walk"));if(P.Body.IsValid())P.Body->SetPlayRate(1.5f);
        }
        const bool bHid=bLow&&Off>7;if(Noticed(bHid?TArray<FLakePerson*>():TArray<FLakePerson*>{&A,&B},2900,48,Dt,1.5f))
        {
            ++Caught;Notice=0;Dark=1;UE_LOG(LogTemp,Display,TEXT("NIGHT the patrol has seen them, %.0f m off the road"),Off);Enter(Night);Hint=TEXT("They saw you. You ran back into the dark with the children, and waited for another chance");HintLeft=6;return;
        }
    }
    const float Left=FVector2D::Distance(Metres(Here),Map(MouthM.X-3,MouthM.Y));if(Left<7&&bPast)Enter(Hut);
    if(bPast&&Told>=3&&Left>60&&HintLeft<=0&&In<Swapped)HintLeft=0;
}
void ANobodyHome::Play(const FHands& H,float Dt)
{
    switch(Stage)
    {
    case Rocks:Who(TEXT("yose"))->Face(Here,Dt);if(Tells(TEXT("nh_yose"),1.2f))Enter(House);break;
    case House:
        {
            FLakePerson& W=*Who(TEXT("hodiah"));
            if(Phase==0)
            {
                W.Hide(true);
                if(Gap(GateAt+FVector2D(0,-1))<2.6f){Prompt=TEXT("E   Knock");if(H.bUse){Phase=1;After=0;Goal.Reset();Stands(W,Metres(FVector(Town(61.2,75),0)),GateAt);}}
            }
            else if(Phase==1){if(Walks(W,InGate,110,Dt)||(After+=Dt)>7){Phase=2;Story->Begin(TEXT("nh_family"),{});bQuiet=false;ShotAt=In+1.6f;}}
            else{W.Act(TEXT("Idle"));W.Face(Here,Dt);if(Rested(1.4f))Enter(Night);}
        }
        break;
    case Night:Walk0(H,Dt);if(bSet)Family(Dt);break;
    case Hut:
        {
            FLakePerson &W=*Who(TEXT("hodiah")),&T=*Who(TEXT("tirzah"));Who(TEXT("yose"))->Face(Here,Dt);
            if(Phase<2){const FRotator Turn(0,Me->GetControlRotation().Yaw,0);T.Lie(Here+Turn.RotateVector({58,0,26}),Turn.RotateVector({0,1,.14}),FVector(0,0,1));Me->Burden=.6f;}
            if(Phase==0&&In>1.4f){Phase=1;Story->Begin(TEXT("nh_camp"),{TEXT("If you didn't give his name")});bQuiet=false;ShotAt=In+1.6f;}
            if(Phase==1&&bPicked)
            {
                // Down on the mat, beside her brother.
                Phase=2;After=0;Me->Burden=1;Dark=.9f;const FVector2D M=Map(1489.4,417.4);Child(T,M,Map(1488.4,417.4));Child(*Who(TEXT("ittai")),Map(1489.4,418.4),Map(1488.4,418.4));Stands(W,Map(1488.2,419.6),Map(1489.4,418));
            }
            if(Phase==2&&Story->Holding(TEXT("If you didn't give his name"))){Goal=TEXT("Go, before it is light");if((After+=Dt)>5||Gap(Map(InsideM.X,InsideM.Y))>6){Phase=3;Goal.Reset();Story->Go();bQuiet=false;ShotAt=In+1;}}
            if(Phase==3&&Rested(2.6f)){W.bLaden=false;Ends(7);}
        }
        break;
    }
}
FString ANobodyHome::Outcome() const {return FString::Printf(TEXT("hidden %d, seen %d"),Story->Is(TEXT("nh_family_hidden")),Caught);}

void ANobodyHome::Plays(FHands& H,float Dt)
{
    static const bool bStray=Flag(TEXT("LakeStray"));
    switch(Stage)
    {
    case Rocks:Eyes(TEXT("yose"));break;
    case House:if(Phase==0){Gaze=Spot(GateAt)+FVector(0,0,130);if(Gap(GateAt+FVector2D(0,-1))>1.3f)Drive(GateAt+FVector2D(-.1,-1.1));else H.bUse=Beats();}else Eyes(TEXT("hodiah"));break;
    case Night:
        {
            int32 At=0;for(int32 I=1;I<Way.Num();++I)if(FVector::Dist2D(Way[I],Here)<FVector::Dist2D(Way[At],Here))At=I;const FVector F=(Way[FMath::Min(At+1,Way.Num()-1)]-Way[FMath::Max(At-1,0)]).GetSafeNormal2D();
            if(bComes&&!bPast&&!(bStray&&!Caught))
            {
                if(FVector::Dist2D(Way[At],Here)<1000)Drive(Metres(Way[At]+FVector(-F.Y,F.X,0)*1250));else{H.bGuard=true;Gaze=Who(TEXT("other"))->Feet()+FVector(0,0,120);}
            }
            else{const FVector2D To=At<Way.Num()-26&&Metres(Here).X<Metres(Way[Way.Num()-26]).X?Metres(Way[FMath::Min(At+9,Way.Num()-1)]):Map(MouthM.X-3,MouthM.Y);Drive(To);Gaze=Spot(To)+FVector(0,0,120);}
        }
        break;
    case Hut:if(Phase<3&&Phase==2&&Story->Holding(TEXT("If you didn't give his name"))){Drive(Map(1479,419));Gaze=Spot(Map(1479,419))+FVector(0,0,130);}else Eyes(Story->Speaker==TEXT("yose")?TEXT("yose"):TEXT("hodiah"));break;
    }
}
