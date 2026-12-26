#include "HalfwayThere.h"
#include "LakeRegion.h"
#include "LakeStory.h"
#include "Townsfolk.h"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"

namespace
{
    enum{Start,OnRoad,Rest,Ford,InRiver,Bank,Farewell,Climb};
    // On the lake map, in metres.
    const FVector2D Gate(958,605),Bend(838,696),Tree(1140.5,2868.5),Fire(1146.6,2867.4),FordAt(1258,2990),East(1283,3004),Cairn(1327,3014.5);
    const FVector2D Stream0[]={{1259.9,2977.6},{1257.8,2989.4},{1256.6,2995.3},{1255.2,3001.2},{1253.6,3007},{1251.8,3012.7},{1249.6,3018.3},{1247.3,3023.9},{1244.8,3029.4},{1242.1,3034.8},{1239.1,3040},{1235.9,3045.1},{1232.4,3050},{1228.7,3054.7},{1224.9,3059.3},{1220.9,3063.9},{1217,3068.4},{1213,3072.9}};
    constexpr float Child=.68f,Gone=29,Clings=24.f;          // how long the girl can be reached, and where the fallen tree lies
    const FLakeMood Dawn=LakeMood(-12,186,7,0,1.9f,.35f,0,0,.05f,.1f),Noon=LakeMood(-52,262,8.4f,0,2,.6f,0,0,.06f,.05f),Later=LakeMood(-38,318,8,0,2,.5f,0,0,.06f,.08f),Low=LakeMood(-20,340,7.4f,0,2,.42f,0,0,.06f,.12f);
}
void AHalfwayThere::Begins()
{
    Away={TEXT("U8 Shemaiah"),TEXT("U8 Rivkah"),TEXT("U8 Avi")};
    for(const FVector2D& P:Stream0)Flood.Add(FVector(P*100,0));
    Avi.Name=TEXT("avi");Girl.Name=TEXT("girl");MakeBeast(Ass,TEXT("DonkeyPots"));
}
FVector AHalfwayThere::Down0(float D,float Side) const
{
    D=FMath::Clamp(D,0.f,92.f);float Left=D*100;int32 I=1;
    for(;I+2<Flood.Num();++I){const float L=FVector::Dist2D(Flood[I],Flood[I+1]);if(Left<L)break;Left-=L;}
    const FVector F=(Flood[I+1]-Flood[I]).GetSafeNormal2D();return Flood[I]+F*Left+FVector(-F.Y,F.X,0)*Side*100;
}
float AHalfwayThere::Along(const FVector& At) const
{
    float Best=1e9,Out=0,Sum0=0;
    for(int32 I=1;I+1<Flood.Num();++I)
    {
        const FVector A=Flood[I],B=Flood[I+1];const float L=FVector::Dist2D(A,B),T=FMath::Clamp(float((FVector2D(At-A)|FVector2D(B-A))/(L*L)),0.f,1.f),D=FVector::Dist2D(At,FMath::Lerp(A,B,T));
        if(D<Best){Best=D;Out=(Sum0+T*L)/100;}Sum0+=L;
    }
    return Out;
}
FVector AHalfwayThere::Runs(const FVector& At) const {const float D=Along(At);return (Down0(D+2)-Down0(D-2)).GetSafeNormal2D();}

void AHalfwayThere::Arrange()
{
    const FVector2D GateT=Map(Gate.X,Gate.Y);
    switch(Stage)
    {
    case Start:
        {
            Light=Dawn;Crowd(true,6.6f);
            // From the last houses out along the lake, and everyone who can go is going.
            Line=Road(TEXT("Shore road"),{1010,612},{720,690});
            if(ALakeThrong* T=Throng())T->Stream(Line,95,4.4f,nullptr,11);
            Bring(TEXT("shemaiah"),TEXT("Cook"),nullptr,GateT+FVector2D(-1.2,3.8),GateT);Bring(TEXT("rivkah"),TEXT("Miriam"),nullptr,GateT+FVector2D(.4,4.6),GateT,{TEXT("Sit")});
            Bring(TEXT("avi"),TEXT("Clerk"),TEXT("Villager"),GateT+FVector2D(1.5,3.9),GateT,{TEXT("Sit"),TEXT("Hang")},Child);SetBeast(Ass,GateT+FVector2D(-3.2,4.9),GateT+FVector2D(-9,3));
            Put(GateT+FVector2D(1.6,.4),Spot(GateT+FVector2D(-.4,4))+FVector(0,0,125));Says(TEXT("The week before Passover"),TEXT("Talk with the potter's family"));
        }
        break;
    case Rest:
        {
            // Under the trees the eye opens wide, so the day outside is held back.
            Light=LakeMood(-52,262,7.4f,0,1.5f,-.55f,0,0,.06f,.05f);const TArray<FVector> Way=Road(TEXT("Shore road"),{1100,2790},{1225,2954});if(ALakeThrong* T=Throng()){T->Stream(Way,80,4.4f,nullptr,29);
                // Others have stopped too.
                for(int32 I=0;I<9;++I){const FVector2D At=FVector2D(1127,2873)+FVector2D(I%3*3.1-(I/3)*1.2,I/3*3.4+I%2*.8);T->Keep(Ground(At*100),I*73.f,I%4==3?0:2,400+I);}}
            const FVector2D F=Map(Fire.X,Fire.Y),T0=Map(Tree.X,Tree.Y);
            Set(TEXT("MatReed"),F+FVector2D(-1.5,1.0),F);Set(TEXT("BasketBread"),F+FVector2D(-1.2,.2),F);Set(TEXT("Jar"),F+FVector2D(-2.5,.4),F);
            Sits(Bring(TEXT("shemaiah"),TEXT("Cook"),nullptr,F,T0,{TEXT("Sit")}),F+FVector2D(-.3,2.0),F);Sits(*Who(TEXT("rivkah")),F+FVector2D(-2.0,1.5),F);Sits(*Who(TEXT("avi")),F+FVector2D(-2.3,-.6),F);
            Set(TEXT("Stool"),F+FVector2D(-.3,2.0),F);Set(TEXT("Stool"),F+FVector2D(-2.0,1.5),F);Set(TEXT("Stool"),F+FVector2D(-2.3,-.6),F,0,false,Child);
            SetBeast(Ass,T0+FVector2D(1.6,1.4),T0+FVector2D(6,3));Glow(Spot(F)+FVector(0,0,8),1.5f,18,false);
            Put(F+FVector2D(1.6,-1.4),Spot(F+FVector2D(-1.6,1))+FVector(0,0,95));Says(TEXT("Past Tiberias, down the west shore"),TEXT("Eat with them, and rest"));
        }
        break;
    case Ford:
        {
            Light=Later;Line=Road(TEXT("Shore road"),{1166,2882},{1208,2942});Line.Append(Road(TEXT("Pilgrims' road"),{1210,2944},{1440,3037}));
            // Where they come to the water they stand and push.
            Edge=0;for(int32 I=0;I<Line.Num();++I)if(FVector2D::Distance(FVector2D(Line[I]),FordAt*100)<FVector2D::Distance(FVector2D(Line[Edge]),FordAt*100))Edge=I;
            const float E=Edge;if(ALakeThrong* T=Throng())T->Stream(Line,170,5.6f,[E](float At){const float D=At-E;return D<-34||D>26?1.f:D<-13?FMath::Lerp(1.f,.22f,(D+34)/21):D<13?.30f:FMath::Lerp(.35f,1.f,(D-13)/13);},53);
            S=E-46;Call=2;bWaits=false;Barks=0;
            for(const TCHAR* N:{TEXT("shemaiah"),TEXT("rivkah"),TEXT("avi")})if(FLakePerson* P=Who(N)){P->Hide(false);P->Doing=NAME_None;P->Act(TEXT("Walk"));}
            FLakePerson& G=Bring(TEXT("girl"),TEXT("Miriam"),TEXT("Neighbor"),Map(1290,3010),Map(1291,3010),{TEXT("Sit")},Child-.06f);G.Hide(true);
            FLakePerson& M=Bring(TEXT("mahlah"),TEXT("Widow"),TEXT("Tamar"),Map(1290,3010),Map(1291,3010),{TEXT("Sit")});M.Hide(true);
            Family(0,0);SetBeast(Ass,Metres(Line[int32(S)-3]),Metres(Line[int32(S)]));
            Put(Metres(Line[int32(S)-7]),Line[int32(S)+4]+FVector(0,0,130));Says(TEXT("The Jordan ford"),TEXT("Get the family across the river"));
        }
        break;
    case Bank:
        {
            Light=Later;const FString How=Story->Text(TEXT("ht_pulled_out"));const FVector2D E=Map(East.X,East.Y);const bool bAvi=How!=TEXT("girl"),bGirl=Girl.Is==Ashore;
            if(ALakeThrong* T=Throng()){T->Stream(Line,60,4.4f,[](float){return .8f;},71);for(int32 I=0;I<11;++I){const float A=I*.52f-.6f;T->Keep(Ground((East+FVector2D(6.5*FMath::Cos(A)+1,5.2*FMath::Sin(A)-1))*100),FMath::RadiansToDegrees(A)+180,0,700+I);}}
            const FVector2D Boy=E+FVector2D(-.8,1.4),Lass=E+FVector2D(2.6,2.2);
            Sits(*Who(TEXT("avi")),Boy,E+FVector2D(1,-3),0);Set(TEXT("Boulder1"),Boy,E,-16,false,.8f);
            Stands(*Who(TEXT("rivkah")),Boy+FVector2D(.75,.35),Boy);Stands(*Who(TEXT("shemaiah")),Boy+FVector2D(-1.2,.5),Boy);SetBeast(Ass,E+FVector2D(-4.6,3.4),E+FVector2D(-9,5));
            FLakePerson *G=Who(TEXT("girl")),*M=Who(TEXT("mahlah"));
            if(bGirl){Sits(*G,Lass,E+FVector2D(1,-3));Set(TEXT("Boulder1"),Lass,E,-16,false,.7f);Stands(*M,Lass+FVector2D(.7,.3),Lass);}
            else
            {
                // Downstream, on the bank, and far enough off.
                const FVector2D Far(1262,3047);G->Hide(true);M->Hide(false);M->Doing=NAME_None;M->Act(TEXT("Sit"));M->Stand(Ground(Far*100)-FVector(0,0,62),-140);
                UStaticMeshComponent* C=Set(TEXT("Blanket"),Map(Far.X-1.1,Far.Y-.6),Map(Far.X-3,Far.Y-.2),4);C->SetWorldScale3D(FVector(.7f,.45f,1.3f));
                if(ALakeThrong* T=Throng())for(int32 I=0;I<5;++I)T->Keep(Ground((Far+FVector2D(1.8*FMath::Cos(I*1.1+.4),1.8*FMath::Sin(I*1.1+.4)))*100),I*63+200.f,0,820+I);
            }
            const FVector2D To=bAvi?Boy:Lass;Put(To+FVector2D(-.6,-3.1),Spot(To)+FVector(0,0,95));Says(nullptr,TEXT(""));
        }
        break;
    case Farewell:
        {
            Light=Low;const FVector2D C=Map(Cairn.X,Cairn.Y);Line=Road(TEXT("Pilgrims' road"),{1290,3009},{1690,3017});
            if(ALakeThrong* T=Throng())T->Stream(Line,150,4.4f,nullptr,97);
            Stands(*Who(TEXT("shemaiah")),C+FVector2D(-1.1,1.2),C+FVector2D(.4,-1.4));Stands(*Who(TEXT("rivkah")),C+FVector2D(.3,1.7),C+FVector2D(.4,-1.4));Stands(*Who(TEXT("avi")),C+FVector2D(1.3,.9),C+FVector2D(.4,-1.4));
            SetBeast(Ass,C+FVector2D(-3.1,2.4),C+FVector2D(-8,6));for(const TCHAR* N:{TEXT("girl"),TEXT("mahlah")})if(FLakePerson* P=Who(N))P->Hide(true);
            Put(C+FVector2D(.4,-1.6),Spot(C+FVector2D(-.2,1.4))+FVector(0,0,130));Says(TEXT("Where the road turns for Jerusalem"),TEXT(""));Kneels=0;
        }
        break;
    }
}
void AHalfwayThere::Family(float Dt,float Pace)
{
    // In front of him on the road, two and two, with the donkey behind.
    S=FMath::Min(S+Pace*Dt/100,Line.Num()-4.f);const auto On=[&](float At,float Side)
    {
        At=FMath::Clamp(At,0.f,Line.Num()-2.01f);const int32 I=int32(At);const FVector F=(Line[I+1]-Line[I]).GetSafeNormal2D();return FMath::Lerp(Line[I],Line[I+1],At-I)+FVector(-F.Y,F.X,0)*Side*100;
    };
    const struct{const TCHAR* Name;float Back,Side;} Row[]={{TEXT("shemaiah"),0,-.55f},{TEXT("rivkah"),1.0f,.75f},{TEXT("avi"),.1f,.35f}};
    if(Host)Host->Shun.Reset();
    for(const auto& R:Row)
    {
        FLakePerson* P=Who(R.Name);if(!P||!P->Shown())continue;
        const float Hop=R.Name==Row[2].Name?.25f*FMath::Sin(Clock*.7f):0;const FVector To=On(S-R.Back,R.Side+Hop),Next=On(S-R.Back+1,R.Side+Hop);
        const bool bMoves=Pace>8;P->Act(bMoves?TEXT("Walk"):TEXT("Idle"));if(bMoves&&P->Body.IsValid())P->Body->SetPlayRate(FMath::Clamp(Pace/(140*float(P->Actor->GetActorScale3D().Z)),.45f,1.8f));
        if(bMoves||Dt==0)P->Stand(To,Dt==0?(Next-To).Rotation().Yaw:FMath::FixedTurn(P->Yaw(),(Next-To).Rotation().Yaw,200*Dt));else P->Face(Here,Dt);
        if(Host)Host->Shun.Add(To);
    }
    Leads(Ass,Who(TEXT("shemaiah")),Dt);if(Host&&Ass.Horse.Root.IsValid())Host->Shun.Add(Ass.Horse.Root->GetComponentLocation());
}
void AHalfwayThere::Play(const FHands& H,float Dt)
{
    const auto Fellows=[&]{for(const TCHAR* N:{TEXT("shemaiah"),TEXT("rivkah"),TEXT("avi")})if(FLakePerson* P=Who(N);P&&P->Doing!=TEXT("Sit"))P->Face(Here,Dt);};
    switch(Stage)
    {
    case Start:
        Fellows();Leads(Ass,nullptr,Dt);if(Host)Host->Shun={Who(TEXT("shemaiah"))->Feet(),Who(TEXT("rivkah"))->Feet(),Who(TEXT("avi"))->Feet()};
        if(Tells(TEXT("ht_start"),1.8f))
        {
            Goes(OnRoad);Says(nullptr,TEXT("Walk with them along the lake"));Story->Words.Reset();S=0;for(int32 I=0;I<Line.Num();++I)if(FVector::Dist2D(Line[I],Gate.X*FVector(100,0,0)+Gate.Y*FVector(0,100,0))<FVector::Dist2D(Line[int32(S)],Gate.X*FVector(100,0,0)+Gate.Y*FVector(0,100,0)))S=I;
            S+=3;Call=5;Kneels=S;
        }
        break;
    case OnRoad:
        {
            const FVector Head=Who(TEXT("shemaiah"))->Feet();const float Far=FVector::Dist2D(Head,Here)/100;const bool bAhead=FVector2D(Here-Head).Dot(FVector2D(Line[FMath::Min(int32(S)+2,Line.Num()-1)]-Line[int32(S)]))>0;
            bWaits=Far>(bWaits?9.f:15.f)&&!bAhead;Deep=FMath::FInterpTo(Deep,bWaits?0:138,Dt,2.4f);
            // They fall in from the side of the road.
            if(In<4){for(const TCHAR* N:{TEXT("shemaiah"),TEXT("rivkah"),TEXT("avi")})if(FLakePerson* P=Who(N)){const float Back=N==FString(TEXT("rivkah"))?1:0,Side=N==FString(TEXT("shemaiah"))?-.55f:N==FString(TEXT("rivkah"))?.75f:.35f;const int32 I=int32(S);const FVector F=(Line[I+1]-Line[I]).GetSafeNormal2D();P->Go(Line[I]-F*Back*100+FVector(-F.Y,F.X,0)*Side*100,138,Dt);}Leads(Ass,Who(TEXT("shemaiah")),Dt);Deep=0;}
            else Family(Dt,Deep);
            if(bWaits)Prompt=TEXT("They are waiting for you");
            if((Call-=Dt)<0&&Barks<5&&bQuiet){++Barks;Call=9.5f;Story->Begin(TEXT("ht_road"),{});}
            if(S-Kneels>92&&bQuiet&&(Barks>=4||In>90))Enter(Rest);
        }
        break;
    case Rest:
        Leads(Ass,nullptr,Dt);if(Phase==0&&In>2.4f){Phase=1;Story->Begin(TEXT("ht_rest"),{});bQuiet=false;}
        if(bPicked&&Story->Picked.Contains(TEXT("Sit down beside"))){Me->bSeated=true;Down=44;const FVector2D F=Map(Fire.X,Fire.Y);Put(F+FVector2D(-1.15,2.05),Spot(F+FVector2D(-2,1.5))+FVector(0,0,95));Dark=.7f;}
        if(bPicked&&Story->Picked.Contains(TEXT("back on the road"))){Me->bSeated=false;Down=0;}
        if(Phase==1&&Rested(.6f))Enter(Ford);
        break;
    case Ford:
        {
            const float To=Edge-4.5f,Far=FVector::Dist2D(Who(TEXT("shemaiah"))->Feet(),Here)/100;bWaits=Far>(bWaits?8.f:13.f);
            const float D=S-Edge,Want0=bWaits||(Phase>=1&&S>To)?0:D<-30?150:D<-14?95:55;Deep=FMath::FInterpTo(Deep,Want0,Dt,2);Family(Dt,Deep);if(bWaits)Prompt=TEXT("They are waiting for you");
            if(Phase==0&&D>-24){Phase=1;Story->Begin(TEXT("ht_ford"),{TEXT("Hold the donkey"),TEXT("Avi! AVI!")});Goal=TEXT("Stay close to them");}
            if(Phase==1&&S>=To-1&&Story->Holding(TEXT("Hold the donkey"))){Phase=2;After=0;Story->Go();Ass.Shy=1.5f;ShotAt=In+.8f;}
            if(Phase==2){After+=Dt;if(After>1.6f&&After-Dt<=1.6f)Ass.Shy=1.5f;Leads(Ass,nullptr,0);if(After>2.6f&&Story->Holding(TEXT("Avi! AVI!")))
            {
                // The crowd goes over sideways, and two children with it.
                Story->Go();Avi.Is=Girl.Is=Adrift;Avi.S=1;Girl.S=-1.5f;Avi.At=Down0(1.5f,2.2f);Girl.At=Down0(0,-3.2f);
                FLakePerson *A=Who(TEXT("avi")),*G=Who(TEXT("girl"));G->Hide(false);for(FLakePerson* P:{A,G}){P->Doing=NAME_None;P->Act(P==A?TEXT("Hang"):TEXT("Idle"));}
                Me->bSwims=true;Kneels=0;Goes(InRiver);Goal=TEXT("Get the children out of the river");Call=0;ShotAt=1.6f;UE_LOG(LogTemp,Display,TEXT("NIGHT two children go into the river"));
            }}
        }
        break;
    case InRiver:River(H,Dt);break;
    case Bank:
        Leads(Ass,nullptr,Dt);
        if(Story->Text(TEXT("ht_pulled_out"))==TEXT("none"))
        {
            // The old compiled dialogue assumes the player made a rescue.
            if(Phase==0&&In>1.2f)
            {
                Phase=1;
                Hint=TEXT("Avi's father lifts him from the river.");
                HintLeft=4;
                Story->Journal.AddUnique(TEXT("His father reached Avi. The girl was swept away."));
            }
            if(In>6.5f)Enter(Farewell);
        }
        else if(Tells(TEXT("ht_after_ford"),1.2f)){if(Phase==1){Phase=2;In=0;}if(In>2.5f)Enter(Farewell);}
        break;
    case Farewell:
        if(bPicked&&(Story->Picked.Contains(TEXT("Keep the extra"))||Story->Picked.Contains(TEXT("Take the coins"))))
        {
            const int32 Pay=Story->Picked.Contains(TEXT("Keep the extra"))?32:48;
            Story->Count(TEXT("purse"),Story->Number(TEXT("purse"))+Pay);
            Hint=Pay==32?TEXT("Two denarii"):TEXT("Three denarii");HintLeft=3;
        }
        Fellows();Leads(Ass,nullptr,Dt);if(Host)Host->Shun={Who(TEXT("shemaiah"))->Feet(),Who(TEXT("rivkah"))->Feet(),Who(TEXT("avi"))->Feet()};
        if(Tells(TEXT("ht_turning_back"),2)){Goes(Climb);Goal=TEXT("Watch them go");Story->Words.Reset();S=0;for(int32 I=0;I<Line.Num();++I)if(FVector::Dist2D(Line[I],Here)<FVector::Dist2D(Line[int32(S)],Here))S=I;S+=5;Deep=0;Kneels=0;ShotAt=9;}
        break;
    case Climb:
        {
            // The day goes over them while he stands there: three times it skips ahead.
            if(In<3.2f){for(const TCHAR* N:{TEXT("shemaiah"),TEXT("rivkah"),TEXT("avi")})if(FLakePerson* P=Who(N)){const float Side=N==FString(TEXT("shemaiah"))?-.55f:N==FString(TEXT("rivkah"))?.75f:.35f;const int32 I=int32(S);const FVector F=(Line[I+1]-Line[I]).GetSafeNormal2D();P->Go(Line[I]+FVector(-F.Y,F.X,0)*Side*100,140,Dt);}Leads(Ass,Who(TEXT("shemaiah")),Dt);break;}
            Deep=FMath::FInterpTo(Deep,140,Dt,2);Family(Dt,Deep);
            const float Beats0[]={12,21,30};if(Phase<3&&In>Beats0[Phase]){Fade=1;if(Dark>.97f){static const float Ahead[]={42,95,175};S=FMath::Min(S+Ahead[Phase],Line.Num()-12.f);++Phase;Family(0,0);Ass.Trail.Reset();SetBeast(Ass,Metres(Line[int32(S)-3]),Metres(Line[int32(S)]));Deep=140;Light=Low.Toward(LakeMood(-6,352,6,0,1.9f,-.15f,0,0,.05f,.2f),Phase/3.f);Now=Light;ShotAt=In+4;}}
            if(H.bNext&&In>6)In=FMath::Max(In,Phase<3?Beats0[Phase]:39);
            if(In>39){Story->Count(TEXT("act"),2);Ends(7.5f,TEXT("End of Act 1"),TEXT("A year later"));}
        }
        break;
    }
}
void AHalfwayThere::River(const FHands& H,float Dt)
{
    // The water has him by the chest: slow going, and always down the stream. His eyes stay above it.
    const float Bed=Here.Z-88,Wet=FMath::Clamp((-Bed-45)/90,0.f,1.f);Me->Burden=FMath::Lerp(1.f,.62f,Wet);Lift=FMath::Max(0.f,24-(Bed+160));
    if(Wet>.02f)Me->AddActorWorldOffset(Runs(Here)*118*Wet*Dt,true);
    // The road formation would reset the parents and a child already ashore every frame.
    Leads(Ass,nullptr,Dt);FLakePerson *A=Who(TEXT("avi")),*G=Who(TEXT("girl")),*Man=Who(TEXT("shemaiah")),*Wife=Who(TEXT("rivkah")),*M=Who(TEXT("mahlah"));
    const float Bob=5*FMath::Sin(Clock*2.6f);
    // The boy is carried onto the fallen tree, and holds on. The girl has nothing to hold on to.
    if(Avi.Is==Adrift){Avi.S=FMath::Min(Avi.S+(Avi.S<Clings-4?3.f:1.1f)*Dt,Clings);Avi.At=Down0(Avi.S,FMath::Lerp(2.2f,1.2f,Avi.S/Clings));}
    if(Girl.Is==Adrift){Girl.S+=(In<3?4.2f:1.5f)*Dt;Girl.At=Down0(Girl.S,-1.6f+1.1f*FMath::Sin(In*.5f));if(In>Gone){Girl.Is=Lost;G->Hide(true);UE_LOG(LogTemp,Display,TEXT("NIGHT the river takes the girl, %.0f m down"),Girl.S);}}
    const FRotator Yaw(0,Me->GetControlRotation().Yaw,0);const FVector Arms=Here+Yaw.RotateVector({62,0,FMath::Max(-2.f,float(-Here.Z+16))});
    FChild* Holds0=nullptr;for(FChild* C:{&Avi,&Girl})if(C->Is==InArms)Holds0=C;
    for(FChild* C:{&Avi,&Girl})
    {
        FLakePerson* P=C==&Avi?A:G;const float Size=P->Actor->GetActorScale3D().Z;const FVector Flow=Runs(C->At);
        if(C->Is==Adrift)
        {
            const bool bHangs=C==&Avi&&Avi.S>=Clings-1;const FVector Face=bHangs?(Ground(FVector2D(124260,301250))-C->At):-Flow;
            P->Stand(FVector(C->At.X,C->At.Y,(bHangs?-126:-133)*Size+Bob),Face.Rotation().Yaw+(bHangs?0:35*FMath::Sin(Clock*.9f)),FQuat(FRotator(bHangs?-14:-24,0,9*FMath::Sin(Clock*1.7f))));
            const float Far=FVector::Dist2D(C->At,Here);if(Far>175||Holds0)continue;
            const FChild& Other=C==&Avi?Girl:Avi;
            if(Other.Is==Adrift&&FVector::Dist2D(Other.At,Here)<Far)continue;
            Prompt=C==&Avi?TEXT("E   Take hold of Avi"):TEXT("E   Take hold of the girl");
            if(H.bUse){C->Is=InArms;Holds0=C;CarryStart=In;Stood=0;Dark=FMath::Max(Dark,.45f);UE_LOG(LogTemp,Display,TEXT("NIGHT he has hold of %s after %.0f s, %.0f m down"),C->Name,In,Along(C->At));Shot(TEXT("Hold"));}
        }
        if(C->Is==InArms)
        {
            // Against his shoulder, with the head out of the water. On dry ground he sets the child down.
            C->At=Arms;P->Act(C==&Avi?TEXT("Hang"):TEXT("Idle"));P->Lie(Arms,Yaw.RotateVector({.12f,-1,.42f}),FVector(-Yaw.Vector().X*.35f,-Yaw.Vector().Y*.35f,1));Prompt=TEXT("Carry the child to the bank");
            Stood=Bed>20&&Me->GetCharacterMovement()->IsMovingOnGround()?Stood+Dt:0;
            // A carrier can get pinned against the fallen tree. Let the pilgrims finish
            // the crossing if called, or intervene after a long struggle. A child must
            // already have been reached by the player. The other child's clock continues.
            const float CarryTime=In-CarryStart;
            if(CarryTime>8)Prompt=TEXT("E   Call the pilgrims for help");
            const bool bHelp=Stood<=.35f&&((CarryTime>8&&H.bUse)||CarryTime>22);
            if(bHelp)
            {
                const FVector Landing=Down0(Along(Here),-16);
                Put(Metres(Landing),C==&Girl?Avi.At:Girl.At);
                Here=Me->GetActorLocation();
                Hint=TEXT("The pilgrims pull you both ashore");HintLeft=3;Dark=1;Lift=0;
                UE_LOG(LogTemp,Display,TEXT("NIGHT pilgrims helped the carrier of %s after %.1f s"),C->Name,CarryTime);
            }
            if(Stood>.35f||bHelp)
            {
                C->Is=Ashore;const FVector2D At=Metres(Here+Yaw.Vector()*85);Sits(*P,At,Stands());C->At=P->Feet();Dark=FMath::Max(Dark,.5f);Stood=0;UE_LOG(LogTemp,Display,TEXT("NIGHT %s is on the bank after %.0f s"),C->Name,In);
                if(C==&Avi){Stands(*Wife,At+FVector2D(.8,.3),At);}
            }
        }
    }
    // His father goes in after him along the tree, if nobody else does.
    if(Avi.Is==Adrift&&!Holds0&&In>(Girl.Is==Adrift?31.f:Girl.Is==Ashore?37.f:30.f))
    {
        const FVector Reach=Ground(FVector2D(124330,301240));if(Man->Go(Reach,330,Dt,30,true)||In>46){Avi.Is=Ashore;Kneels=1;Sits(*A,Map(1239.6,3013.6),Map(1242,3010));Stands(*Man,Map(1240.4,3012.4),Map(1239.6,3013.6));UE_LOG(LogTemp,Display,TEXT("NIGHT his father pulls Avi out"));}
    }
    else if(Avi.Is==Adrift){Man->Go(Ground(FVector2D(124020,300720)),In<2?0:260,Dt,40,true);Wife->Go(Ground(FVector2D(123900,300500)),In<2?0:240,Dt,40);}
    if(In>2&&M->Actor.IsValid()&&!M->Shown()){Stands(*M,Map(1238.6,3001),Map(1255,3010));}
    if(Host&&Phase==0){Phase=1;Host->Shun.Reset();}
    if(Bed>5&&!Holds0&&Avi.Is!=Adrift&&Girl.Is!=Adrift)Stood+=Dt;else if(!Holds0)Stood=0;
    if(Avi.Is!=Adrift&&Girl.Is!=Adrift&&!Holds0&&(Stood>1.3f||In>75))
    {
        const bool bBoy=!Kneels,bLass=Girl.Is==Ashore;
        const TCHAR* How=bBoy?(bLass?TEXT("both"):TEXT("avi")):(bLass?TEXT("girl"):TEXT("none"));
        Story->Set(TEXT("ht_pulled_out"),How);
        UE_LOG(LogTemp,Display,TEXT("NIGHT out of the river after %.0f s: %s"),In,How);Lift=0;Me->bSwims=false;Me->Burden=1;Enter(Bank);
    }
}
FString AHalfwayThere::Outcome() const {return FString::Printf(TEXT("%s, act %d"),*Story->Text(TEXT("ht_pulled_out")),Story->Number(TEXT("act")));}

void AHalfwayThere::Plays(FHands& H,float Dt)
{
    static const FString Saves=Plan(TEXT("LakeSave="),TEXT("both"));static const bool bKeeps=!Flag(TEXT("LakeStray"));
    const auto Goes0=[&](const FVector& To,float Pace=1){Me->AddMovementInput((To-Here).GetSafeNormal2D(),Pace);};
    switch(Stage)
    {
    case Start:Eyes(TEXT("shemaiah"));break;
    case OnRoad:
        {
            const FVector To=Who(TEXT("shemaiah"))->Feet();if(FVector::Dist2D(To,Here)>(In<5?520:360)&&(bKeeps||In<10||In>22))Goes0(To,bKeeps?.42f:1);
            Gaze=Line[FMath::Min(int32(S)+14,Line.Num()-1)]+FVector(0,0,120);if(Story->Words.Contains(TEXT("Temple bigger")))Eyes(TEXT("avi"));
        }
        break;
    case Rest:Eyes(TEXT("rivkah"));break;
    case Ford:{const FVector To=Who(TEXT("shemaiah"))->Feet();if(FVector::Dist2D(To,Here)>420)Goes0(To,.6f);Gaze=Phase==2?Ass.Horse.Root->GetComponentLocation()+FVector(0,0,110):Down0(0)+FVector(0,0,90);}break;
    case InRiver:
        {
            const bool bBoy=Saves==TEXT("avi")||Saves==TEXT("both"),bLass=Saves==TEXT("girl")||Saves==TEXT("both");
            FChild* C=nullptr;for(FChild* Q:{&Avi,&Girl})if(Q->Is==InArms)C=Q;
            Gaze=Avi.Is==Adrift?Avi.At:Down0(20);if(In<1.2f)break;
            // The trunk blocks the western bank exactly where Avi clings to it.
            if(C){const FVector Side=Down0(Along(Here),-16);Goes0(Side);Gaze=Here+(Side-Here).GetSafeNormal2D()*600+FVector(0,0,-20);break;}
            FChild* Next=bLass&&Girl.Is==Adrift?&Girl:bBoy&&Avi.Is==Adrift?&Avi:nullptr;
            if(Next){Goes0(Next->At+Runs(Next->At)*60);Gaze=Next->At;H.bUse=FVector::Dist2D(Next->At,Here)<170;}
            else if(Here.Z<108)Goes0(Down0(Along(Here),-16));
        }
        break;
    case Bank:Eyes(Story->Text(TEXT("ht_pulled_out"))==TEXT("girl")?TEXT("mahlah"):TEXT("rivkah"));if(Phase==2&&Story->Text(TEXT("ht_pulled_out"))==TEXT("avi"))Gaze=Ground(FVector2D(126200,304700))+FVector(0,0,60);break;
    case Farewell:Eyes(TEXT("shemaiah"));break;
    case Climb:Gaze=Line[FMath::Min(int32(S)+3,Line.Num()-1)]+FVector(0,0,130);break;
    }
}
