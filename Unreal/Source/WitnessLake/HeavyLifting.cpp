#include "HeavyLifting.h"
#include "LakeTerrain.h"
#include "EngineUtils.h"
#include "LakeRegion.h"
#include "LakeStory.h"
#include "LakeContact.h"
#include "LakeStoryMotion.inl"
#include "Animation/AnimSequence.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Townsfolk.h"
#include "Camera/CameraComponent.h"
#include "Components/DynamicMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace
{
    enum{Site,RopeGoes,Lane,Healer,Night};
    // In town metres. The stones lie on the street outside the east door, and some inside; the hoist stands at the west wall.
    const FVector2D Pile(10.2,34.4),Heap(4.6,34.9),Stack(-3.5,36.6),HoistAt(-2.9,39.3),Under(-4.05,39.3),Rigger(-3.95,40.55),Foreman(-1.6,40.9),DoorAt(8.1,38.1),Gate(-35.2,60.8),
        Mat(-38.34,83.22),Yoh(-38.6,84.15),By(-38.25,82.05),Yard(-38.7,79.2),HanBed(-27.45,16.04),HanBy(-27.2,14.75);
    constexpr float Head=475,Top=385;          // how high the rope leaves the hoist, and how high the knot goes
    const FLakeMood Forenoon=LakeMood(-38,214,8.4f,0,2,.6f,0,0,.05f,.10f);
}
void AHeavyLifting::Begins()
{
    Away={TEXT("S1 Hanan"),TEXT("S9 Asher"),TEXT("E3 Obed")};
    Stone=Piece(TEXT("CarryStone"),RootComponent,FTransform::Identity);Block=Piece(TEXT("HoistBlock"),RootComponent,FTransform::Identity);Rope=Piece(TEXT("TowLine"),RootComponent,FTransform::Identity);
    Board=Piece(TEXT("SiteBoard"),RootComponent,FTransform::Identity);Splint=Piece(TEXT("Splint"),RootComponent,FTransform::Identity);for(UStaticMeshComponent* C:{Stone.Get(),Block.Get(),Rope.Get(),Board.Get(),Splint.Get()})C->SetVisibility(false);
}
void AHeavyLifting::Arrange()
{
    for(UStaticMeshComponent* C:{Block.Get(),Rope.Get(),Board.Get(),Splint.Get()})C->SetVisibility(false);
    switch(Stage)
    {
    case Site:
        {
            Light=Forenoon;Away.Add(TEXT("S1 Miriam"));Crowd(true,9.7f);
            Set(TEXT("Hoist"),HoistAt,HoistAt-FVector2D(5,0),0,true);Block->SetVisibility(true);Rope->SetVisibility(true);High=108;Knot=Spot(Under);
            // A low course under each working block gives the two carriers
            // room to approach the long axis from opposite ends. Align the
            // original prop as well as its movable twin, before interaction.
            // Bed the outside pile in the sloping dirt. The second load
            // is inside on the raised synagogue floor. Use the actual
            // floor, not the underlying landscape, for both its stones.
            auto Bed=[this](FVector2D At,FVector2D Face)
            {
                const FVector On=Spot(At);
                if(At.X<8.)return On;
                const FVector X=FRotator(0,YawTo(At,Face),0).Vector();
                const FVector Y=FVector::CrossProduct(FVector::UpVector,X);
                for(TActorIterator<ALandscapeProxy> It(GetWorld());It;++It)
                {
                    if(!IsLakePlaySurface(**It))continue;
                    const auto Height=It->GetHeightAtLocation(On);
                    if(!Height.IsSet())continue;
                    double Z=*Height;
                    for(int A:{-1,1})for(int B:{-1,1})
                        if(const auto Corner=It->GetHeightAtLocation(On+X*(24.*A)+Y*(13.*B)))
                            Z=FMath::Min(Z,double(*Corner));
                    // Keep both courses level and bed their edges in the dirt.
                    const double Foot=FMath::Clamp(Z-1.5,On.Z-8.,On.Z);
                    if(Flag(TEXT("LakeContactAudit")))UE_LOG(LogTemp,Display,TEXT("LAKE stone seat %.1f,%.1f trace=%.2f surface=%.2f foot=%.2f"),At.X,At.Y,On.Z,double(*Height),Foot);
                    return FVector(On.X,On.Y,Foot);
                }
                return On;
            };
            for(int I=0;I<2;++I)
            {
                const FVector2D At=I?Heap:Pile;
                const FVector2D End=At-(I?FVector2D(.6,1.3):FVector2D(1.7,1.5));
                const FVector Foot=Bed(At,End);
                Set(TEXT("CarryStone"),At,End)->SetWorldLocation(Foot+FVector(0,0,15.5));
                auto* Upper=Set(TEXT("CarryStone"),At,End);
                Upper->SetWorldLocation(Foot+FVector(0,0,46.5));
                Upper->ComponentTags.Add(I?TEXT("Second"):TEXT("First"));
                // The approach to the first block is also the carriers'
                // path out. Keep spare stone on the far side of the pile.
                const FVector2D Spare=At+FVector2D(-1.32,1.20);
                const FVector2D Across=Spare+FVector2D(.63,-.28);
                Set(TEXT("CarryStone"),Spare,Across)->SetWorldLocation(Bed(Spare,Across)+FVector(0,0,15.5));
            }
            FLakePerson& H=Bring(TEXT("hanan"),TEXT("Salter"),nullptr,Pile+FVector2D(-.95,-.5),Pile+FVector2D(1.8,1),{TEXT("Carry"),TEXT("Hold"),TEXT("Fall"),TEXT("Sit")});H.bLaden=false;
            Bring(TEXT("asher"),TEXT("Cook"),TEXT("Gidon"),Foreman,Under);Bring(TEXT("obed"),TEXT("Salter"),TEXT("Villager"),Rigger,Under,{TEXT("Fall"),TEXT("Carry"),TEXT("Hold")});
            if(ALakeThrong* T=Throng()){T->Keep(Spot({-2.55,40.55}),YawTo({-2.55,40.55},HoistAt),0,31);T->Keep(Spot({-2.45,38.0}),YawTo({-2.45,38.0},HoistAt),0,38);T->Keep(Spot({1.9,43.4}),YawTo({1.9,43.4},{0,45}),0,52);T->Keep(Spot({5.4,41.2}),YawTo({5.4,41.2},{4,38}),0,57);}
            Put(Pile+FVector2D(1.7,1.5),Spot(Pile+FVector2D(-.9,-.4))+FVector(0,0,125));Loads=0;bBears=false;Says(TEXT("The dry summer, a year later"),TEXT("Help your father with the stone"));
        }
        break;
    case Lane:
        {
            Crowd(true,10.3f);if(ALakeThrong* T=Throng())for(int32 I=0;I<5;++I)T->Keep(Spot(DoorAt+FVector2D(-1.6-I%2*1.1,-1.9+I*.95)),YawTo(DoorAt+FVector2D(-2,0),DoorAt+FVector2D(3,1)),0,60+I);
            const TArray<FVector2D> Way=Curve(Paths.Find(DoorAt+FVector2D(1.9,.3),Gate));Line.Reset();float Over=0;
            for(int32 I=0;I+1<Way.Num();++I){const float Far=FVector2D::Distance(Way[I],Way[I+1]);for(;Over<Far;Over+=.5f)Line.Add(Spot(FMath::Lerp(Way[I],Way[I+1],Over/Far)));Over-=Far;}
            for(int32 Go=0;Go<3;++Go){TArray<FVector> Even=Line;for(int32 I=1;I+1<Line.Num();++I)Even[I].Z=(Line[I-1].Z+2*Line[I].Z+Line[I+1].Z)/4;Line=Even;}
            UE_LOG(LogTemp,Display,TEXT("NIGHT the way to Yohana's is %.0f m"),Line.Num()*.5f);if(Line.Num()<20){UE_LOG(LogTemp,Error,TEXT("NIGHT no way to Yohana's"));Line.Reset();for(int32 I=0;I<40;++I)Line.Add(Spot(FMath::Lerp(DoorAt+FVector2D(1.9,.3),Gate,I/39.f)));}
            S=7;Pace=0;Call=1.5f;Barks=0;Board->SetVisibility(true);for(const TCHAR* N:{TEXT("asher"),TEXT("obed")}){FLakePerson* P=Who(N);P->Hide(false);P->bLaden=true;P->Doing=NAME_None;P->Act(TEXT("Idle"));}
            Who(TEXT("hanan"))->Hide(false);Street0(FHands(),0);const FVector Back=Line[1];Put(Metres(Back),Line[9]+FVector(0,0,95));Me->Burden=.44f;Says(nullptr,TEXT("Carry him to Old Yohana's house"));
        }
        break;
    case Healer:
        {
            Light=LakeMood(-50,240,8.4f,0,2.1f,.9f,0,0,.05f,.1f);
            FLakePerson& H=*Who(TEXT("hanan"));H.Hide(false);H.Doing=NAME_None;H.Act(TEXT("Idle"));H.Lie(Spot(Mat)+FVector(0,0,13),FVector(Town(Mat+FVector2D(-1,.16))-Town(Mat),0),FVector::UpVector);
            FLakePerson& Y=Bring(TEXT("yohana"),TEXT("Widow"),TEXT("Elder"),Yoh,Mat,{TEXT("Kneel")});Y.Act(TEXT("Kneel"));Y.Stand(Spot(Yoh)-FVector(0,0,Knees),YawTo(Yoh,Mat+FVector2D(.4,0)));
            Bring(TEXT("miriam"),TEXT("Miriam"),nullptr,Yard,By).Hide(true);Glow(Spot({-39.7,83.9})+FVector(0,0,112),6,11,false);Set(TEXT("Lamp"),{-39.7,83.9},Mat,105);Set(TEXT("Bowls"),{-37.9,84.0},Mat);
            Me->bSeated=true;Down=52;Put(By,Spot(Mat+FVector2D(-.5,.1))+FVector(0,0,45));Says(TEXT("Old Yohana's house"));
        }
        break;
    case Night:
        {
            Crowd(true,21.6f);Light=TownSky(21.6f);FLakePerson& H=*Who(TEXT("hanan"));H.Hide(false);H.Doing=NAME_None;H.Act(TEXT("Idle"));const FVector Way=FRotator(0,63.7f,0).Vector();
            H.Lie(Spot(HanBed)+FVector(0,0,13),Way,FVector::UpVector);Splint->SetVisibility(true);Splint->SetWorldLocationAndRotation(Spot(HanBed)-Way*60+FVector(0,0,15)+FRotator(0,63.7f+90,0).Vector()*11,FRotator(0,63.7f,0));
            const FVector2D L=HanBed+FVector2D(-1.3,.3);Lamp(L,HanBed,9,true);Me->bSeated=true;Down=66;Put(HanBy,Spot(HanBed)+Way*60+FVector(0,0,28));Says(TEXT("That night"));
        }
        break;
    }
}
// The prop is 62 x 37 x 31 cm. Both actors solve against the same
// transform. The rear carrier must never push the leader around by looking.
void AHeavyLifting::ShareLoad(FLakePerson& Dad,const FTransform& Slab,float Effort,float Bend,float Dt)
{
    Me->BearLoad(Bear,Bend);
    auto Pad=[&](int Sign,int Side)
    {
        return Slab.TransformPosition(FVector(25*Sign,18.6*Side,-6));
    };
    Me->GuideHands(Pad(-1,-1),Pad(-1,1),Effort);
    auto* Mesh=Dad.Body.Get();
    if(!Mesh||!FApp::CanEverRender()||!Dad.Moves.Contains(TEXT("Idle")))return;
    const bool Change=!Cast<ULakeContact>(Mesh->GetAnimInstance());
    if(Change)Mesh->SetAnimInstanceClass(ULakeContact::StaticClass());
    auto* Instance=Cast<ULakeContact>(Mesh->GetAnimInstance());
    if(!Instance)return;
    Dad.Doing=TEXT("TeamLift");
    Instance->Clip=Dad.Moves.FindChecked(TEXT("Idle")).Get();
    if(auto* Walk=Dad.Moves.Find(TEXT("Walk")))Instance->Walking=Walk->Get();
    auto& T=Instance->Target;
    T=FLakeContact();T.bRest=true;T.bGuided=true;T.Grip=Effort;
    static const bool Probe=Flag(TEXT("LakeContactAudit"));
    T.bAudit=Probe;
    T.Stride.Grounded=true;T.Stride.Low=Bend;
    // He backs up, keeping his toes and chest toward the other carrier.
    Moving=FMath::FInterpTo(Moving,FMath::Clamp(Speed/100.f,0.f,1.f),Dt,10.f);
    WalkCycle=FMath::Fmod(WalkCycle+Dt*Speed/148.f,4.f);
    T.Stride.Move=Moving;T.Stride.Cycle=3.999f-WalkCycle;
    for(int Side=0;Side<2;++Side)
    {
        const double Sign=Side?-1.:1.;
        T.Palm[Side]=Mesh->GetComponentTransform().InverseTransformPosition(Pad(1,Side?-1:1));
        T.PadNormal[Side]=FVector(-Sign,0,.30).GetSafeNormal();
        T.FingerWay[Side]=FVector(-Sign*.14,1,-.18-1.65*Bend).GetSafeNormal();
        T.HandWeight[Side]=Effort;
    }
    if(Change){Mesh->TickAnimation(0.f,false);Mesh->RefreshBoneTransforms();}
}

void AHeavyLifting::Bears(const FHands& H,float Dt)
{
    FLakePerson& A=*Who(TEXT("hanan"));
    const FVector2D From=Loads?Heap:Pile;
    const FVector Lies=Spot(From);
    if(!bBears)
    {
        const bool Ask=Story->Holding(Loads?TEXT("Up! Up!"):TEXT("A year of this"));
        const FVector2D By0=From+(Loads?FVector2D(-.95,-.45):FVector2D(-.95,-.5));
        A.bLaden=false;if(!Walks(A,By0,165,Dt))return;
        A.Face(Ask?Lies:Here,Dt);if(!Ask)return;
        Prompt=TEXT("E   Take the other end");
        if(!H.bUse||FVector::Dist2D(Lies,Here)>=260)return;
        for(UStaticMeshComponent* C:Props)if(C->ComponentHasTag(Loads?TEXT("Second"):TEXT("First")))
        {
            ExchangeStart=C->GetComponentTransform();
            Stone->SetWorldTransform(ExchangeStart);C->SetVisibility(false);Stone->SetVisibility(true);
            break;
        }
        Bear=ExchangeStart.Rotator().Yaw;
        if(((Lies-Here)|ExchangeStart.GetUnitAxis(EAxis::X))<0)
        {
            // Keep Hanan on the end he is already beside.
            Hint=TEXT("Take the end opposite your father");HintLeft=2.f;
            Stone->SetVisibility(false);
            for(UStaticMeshComponent* C:Props)if(C->ComponentHasTag(Loads?TEXT("Second"):TEXT("First")))C->SetVisibility(true);
            return;
        }
        LiftPhase=ELoad::Approach;bBears=true;TransferTime=Speed=Moving=WalkCycle=0;
        Goal=TEXT("Take the weight together");
    }
    TransferTime+=Dt;
    const FVector F=FRotator(0,Bear,0).Vector();
    if(LiftPhase==ELoad::Approach)
    {
        Me->BearLoad(Bear,0);
        const FVector To=Lies-F*62.;
        if(FVector::Dist2D(Here,To)>5&&TransferTime<2.35f)
        {
            Me->ConsumeMovementInputVector();
            Me->AddMovementInput((To-Here).GetSafeNormal2D(),FMath::Clamp(float(FVector::Dist2D(Here,To))*.009f,.11f,.4f));
            A.Face(Lies,Dt);return;
        }
        if(FVector::Dist2D(Here,To)>15)
        {
            // A blocked approach must not lift the stone through an obstacle.
            LiftPhase=ELoad::Free;bBears=false;Stone->SetVisibility(false);
            for(UStaticMeshComponent* C:Props)if(C->ComponentHasTag(Loads?TEXT("Second"):TEXT("First")))C->SetVisibility(true);
            Hint=TEXT("Step closer to the stone");HintLeft=2;return;
        }
        LiftPhase=ELoad::Lift;TransferTime=0;OtherStart=A.Feet();OtherYaw=A.Yaw();
        A.bLaden=true;Me->Burden=.4f;
    }
    const bool Up=LiftPhase==ELoad::Lift,Down0=LiftPhase==ELoad::Lower;
    if(Up||Down0)
    {
        Me->ConsumeMovementInputVector();
        Me->GetCharacterMovement()->StopMovementImmediately();
    }
    else if(Me->GetVelocity().Size2D()>10)Bear=FMath::FixedTurn(Bear,float(Me->GetVelocity().Rotation().Yaw),Dt*110.f);
    const FVector Way=FRotator(0,Bear,0).Vector();
    // The collision capsule has already stepped up before a ray under
    // its centre sees a tread. The near grip follows the carrier's feet.
    const FVector Grounded=Me->GetActorLocation()-FVector(0,0,Me->GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
    constexpr double Span=126.;
    const FVector Man=Ground(FVector2D(Grounded+Way*Span));
    Speed=FMath::FInterpTo(Speed,Me->GetVelocity().Size2D(),Dt,8);
    // Rise with the treads immediately and ease down when backing off.
    const double StepHeight=FMath::Clamp(Man.Z,Grounded.Z-55.,Grounded.Z+55.);
    FVector Leading(Man.X,Man.Y,FMath::Max(StepHeight,FMath::Lerp(A.Feet().Z-1.3,StepHeight,FMath::Min(1.f,Dt*15))));
    if(Up)
    {
        const double Acquire=FMath::SmoothStep(0.,.50,double(TransferTime));
        const FVector Start=Ground(FVector2D(Lies+Way*62.));
        Leading=FMath::Lerp(OtherStart-FVector(0,0,1.3),FMath::Lerp(Start,Leading,
            FMath::SmoothStep(.66,1.58,double(TransferTime))),Acquire);
    }
    A.Stand(Leading,Up?FMath::FixedTurn(OtherYaw,Bear+180,TransferTime*195):Bear+180);
    const double Grade=Leading.Z-Grounded.Z;
    const double Height=103.+.33*FMath::Abs(Grade)+1.1*FMath::Sin(Clock*7)*FMath::Min(1.f,Speed/120);
    const FTransform Carry(FRotator(FMath::RadiansToDegrees(FMath::Atan2(Grade,Span)),Bear,0),
        (Grounded+Leading)*.5+FVector(0,0,Height));
    FTransform Pose=Carry;
    float Effort=1,Bend=0;
    if(Up)
    {
        const float A0=FMath::SmoothStep(.04f,.55f,TransferTime);
        const float Rise=FMath::SmoothStep(.66f,1.58f,TransferTime);
        Bend=.82f*A0*(1-Rise);Effort=FMath::SmoothStep(.11f,.56f,TransferTime);
        Pose.Blend(ExchangeStart,Carry,Rise);
        if(TransferTime>=1.58f){LiftPhase=ELoad::Walk;Goal=TEXT("Carry it to the west wall, by the hoist");}
    }
    if(Down0)
    {
        const float Drop=FMath::SmoothStep(.08f,.88f,TransferTime);
        Bend=Drop*(1-FMath::SmoothStep(.91f,1.4f,TransferTime));Effort=1-FMath::SmoothStep(.91f,1.32f,TransferTime);
        Pose.Blend(ExchangeStart,Destination,Drop);
    }
    Stone->SetWorldTransform(Pose);
    ShareLoad(A,Pose,Effort,Bend,Dt);
    if(Down0)
    {
        if(TransferTime<1.4f)return;
        bBears=false;LiftPhase=ELoad::Free;A.bLaden=false;A.Doing=NAME_None;A.Act(TEXT("Idle"));Me->Burden=1;
        auto* SetDown=Set(TEXT("CarryStone"),Stack,Stack+FVector2D(1,0));
        SetDown->SetWorldTransform(Destination);SetDown->ComponentTags.Add(TEXT("Stacked"));
        Stone->SetVisibility(false);++Loads;
        UE_LOG(LogTemp,Display,TEXT("NIGHT stone %d is at the wall after %.0f s"),Loads,In);
        if(Loads==1){Story->Go();Goal=TEXT("Rest a moment with your father");}
        return;
    }
    if(Up||FVector2D::Distance(Metres(Pose.GetLocation()),Stack)>1.7f)return;
    Prompt=TEXT("E   Set it down");if(!H.bUse)return;
    // Set down between their feet, never slide to a distant stack marker.
    // Supplied stone is a symmetrical block, 62 by 37 by 31 cm.
    FVector Base=Ground(FVector2D(Pose.GetLocation()));
    for(UStaticMeshComponent* C:Props)if(C->ComponentHasTag(TEXT("Stacked"))&&
        FVector::Dist2D(Base,C->GetComponentLocation())<68.)
    {
        const FVector Prior=C->GetComponentLocation();
        if(FVector::Dist2D(Base,Prior)>14.)
        {
            Hint=TEXT("A little farther from the first stone");HintLeft=1.f;return;
        }
        Base.X=Prior.X;Base.Y=Prior.Y;
        Base.Z=Prior.Z+15.5;
    }
    Destination=FTransform(FRotator(0,Bear,0),Base+FVector(0,0,15.5));
    ExchangeStart=Pose;LiftPhase=ELoad::Lower;TransferTime=0;
}
void AHeavyLifting::Hoist(float Dt)
{
    if(!Block->IsVisible())return;
    const FVector Top0=Spot(HoistAt)+FRotator(0,YawTo(HoistAt,HoistAt-FVector2D(5,0)),0).RotateVector({115,0,Head});
    if(Struck<0)
    {
        const float Sway=High>115?3.2f*FMath::Sin(Clock*1.15f):0;Knot=FVector(Top0.X,Top0.Y,Spot(Under).Z+High)+FVector(Sway,Sway*.4f,0);Block->SetWorldLocationAndRotation(Knot,FRotator(Sway*.3f,YawTo(Under,Under+FVector2D(0,1))+Sway*2,0));
        const FVector Run=Knot-Top0;Rope->SetWorldLocationAndRotation(Top0,Run.Rotation());Rope->SetWorldScale3D(FVector(Run.Size()/100,1,1));
    }
}
void AHeavyLifting::Falls(const FHands& H,float Dt)
{
    FLakePerson &A=*Who(TEXT("hanan")),&O=*Who(TEXT("obed")),&F=*Who(TEXT("asher"));const FVector Floor=Spot(Under);
    if(Phase==0)
    {
        // Up it goes, with Obed's hands on it from below.
        High=FMath::Min(High+(In<1?0:26)*Dt,Top);O.Face(Floor,Dt);F.Face(Floor,Dt);A.Face(Floor,Dt);Goal=TEXT("Stand clear of the hoist");
        if(In>.8f&&Story->Holding(TEXT("Up! Up!")))Story->Go();
        if(High>240&&Story->Holding(TEXT("Rope! The rope"))){Phase=1;After=0;Off=High;Story->Go();ShotAt=In+.9f;UE_LOG(LogTemp,Display,TEXT("NIGHT a strand goes"));}
    }
    else if(Phase==1)
    {
        After+=Dt;High=Off-FMath::Min(38.f,After*160)+3*FMath::Sin(After*17)*FMath::Exp(-After*2);Goal=TEXT("Pull Obed clear");
        const bool bNear=FVector::Dist2D(O.Feet(),Here)<330;if(bNear)Prompt=TEXT("E   Pull him clear");
        if((H.bUse&&bNear)||After>4.2f)
        {
            bPulled=H.bUse&&bNear;Phase=2;After=0;Dark=FMath::Max(Dark,.8f);const FVector2D Clear=Rigger+FVector2D(2.6,1.5);O.Stand(Spot(Clear),YawTo(Clear,Rigger)+180);O.Act(TEXT("Fall"),false);
            A.Stand(Spot({-3.75,38.75}),YawTo({-3.75,38.75},Rigger));if(!bNear)Put({-1.9,41.7},Floor+FVector(0,0,90));Speed=0;Rope->SetVisibility(false);Struck=0;UE_LOG(LogTemp,Display,TEXT("NIGHT Obed is out from under it%s"),bPulled?TEXT(""):TEXT(", pulled by his own fright"));
        }
    }
    else if(Phase==2)
    {
        After+=Dt;if(After>.22f){Speed+=980*Dt;High-=Speed*Dt;}
        const float Rest=116;if(High<=Rest)
        {
            High=Rest;Phase=3;After=0;Dust=Plume(TEXT("M_Dust"),420,260,Floor,.9f);ShotAt=In+1.6f;A.Doing=NAME_None;A.Act(TEXT("Idle"));
            A.Lie(Spot({-3.72,38.35})+FVector(0,0,13),FVector(Town({-3.35,37.0})-Town({-3.85,39.2}),0),FVector::UpVector);Dark=FMath::Max(Dark,.35f);Story->Go();Goal=TEXT("Get the stone off him");
        }
        Block->SetWorldLocationAndRotation(FVector(Floor.X,Floor.Y,Floor.Z+High),FRotator(0,YawTo(Under,Under+FVector2D(0,1)),(High<=Rest?11:0)));
    }
    else
    {
        After+=Dt;if(Dust)if(UMaterialInstanceDynamic* M=Cast<UMaterialInstanceDynamic>(Dust->GetMaterial(0)))M->SetScalarParameterValue(TEXT("Amount"),FMath::Max(0.f,.9f-After*.22f));
        F.Face(A.Feet(),Dt);if(After>2.4f&&O.Doing==TEXT("Fall")){O.Doing=NAME_None;O.Act(TEXT("Idle"));}
        if(bPicked&&Story->Picked.Contains(TEXT("shoulder")))bHeaves=true;
        if(Story->Holding(TEXT("He pushed me clear"))&&Struck<1)
        {
            // Everyone gets a hand to it, and it goes over.
            for(FLakePerson* P:{&O,&F}){const FVector2D By0=P==&O?FVector2D(-3.0,39.9):FVector2D(-3.1,39.1);P->Go(Spot(By0),200,Dt,14);if(FVector2D::Distance(Metres(P->Feet()),By0)<.3f)P->Face(Floor,Dt);}
            bool bOver=false;if(bHeaves&&FVector::Dist2D(Here,Floor)<330){bOver=Asks(H,TEXT("Hold E   Lift"),2.4f,Dt);}else if(bHeaves)Prompt=TEXT("Get to the stone");
            if(bOver||(!bHeaves&&After>3.4f)||After>16){Struck=1;Meter=0;Bar=-1;Speed=0;After=20;ShotAt=In+1;UE_LOG(LogTemp,Display,TEXT("NIGHT the stone is off him after %.0f s"),In);}
        }
        if(Struck>=1&&Struck<2)
        {
            Struck=FMath::Min(2.f,Struck+Dt/1.1f);const float K=FMath::SmoothStep(1.f,2.f,Struck);const FVector To=Spot({-4.25,40.75});const float Z=FMath::Lerp(16.f,0.f,K)+26*FMath::Sin(PI*K);
            Block->SetWorldLocationAndRotation(FMath::Lerp(Floor,To,K)+FVector(0,0,100+Z),FRotator(0,YawTo(Under,Under+FVector2D(0,1)),11*(1-K)));if(Struck>=2&&Story->Holding(TEXT("He pushed me clear")))Story->Go();
        }
        if(Struck>=2&&Rested(1.6f))Enter(Lane);
    }
}
void AHeavyLifting::Street0(const FHands& H,float Dt)
{
    // Two men walk in front and he holds the back; the board goes along the lane between them, as fast as he follows.
    const auto On=[&](float M){M=FMath::Clamp(M*2,0.f,Line.Num()-1.01f);const int32 I=int32(M);return FMath::Lerp(Line[I],Line[I+1],M-I);};
    const float Long=Line.Num()*.5f-1;const FVector Fore=On(S),Aft=On(S-2.05f),F=(Fore-Aft).GetSafeNormal(),R=FVector(-F.Y,F.X,0).GetSafeNormal2D();
    const FVector Hold=On(S-2.85f);const float Far=FVector::Dist2D(Hold,Here);const bool bWith=Far<150||FVector2D(Here-Hold).Dot(FVector2D(F))>0;
    Pace=FMath::FInterpTo(Pace,bWith&&S<Long?1.62f:0,Dt,3);S=FMath::Min(S+Pace*Dt,Long);
    const float Bob=1.1f*FMath::Sin(Clock*8.5f)*Pace/1.6f;const FVector Mid=(Fore+Aft)/2+FVector(0,0,86+Bob);Board->SetWorldLocationAndRotation(Mid,FRotationMatrix::MakeFromXZ(-F,FVector::UpVector).Rotator()+FRotator(0,0,Bob*.6f));
    FLakePerson& A=*Who(TEXT("hanan"));A.Act(TEXT("Idle"));A.Lie(Mid+FVector(0,0,18)-F*2,-F,FVector::CrossProduct(R,-F).Z>0?FVector::CrossProduct(R,-F):FVector::CrossProduct(-F,R));
    Splint->SetVisibility(false);
    for(int32 I=0;I<2;++I)
    {
        FLakePerson& P=*Who(I?TEXT("obed"):TEXT("asher"));const FVector To=On(S+.28f)+R*(I?1:-1)*41,Next=On(S+.9f)+R*(I?1:-1)*41;P.Act(Pace>.15f?TEXT("Walk"):TEXT("Idle"));if(Pace>.15f&&P.Body.IsValid())P.Body->SetPlayRate(FMath::Clamp(Pace/1.4f,.4f,1.5f));
        P.Stand(To,Dt>0?FMath::FixedTurn(P.Yaw(),(Next-To).Rotation().Yaw,240*Dt):(Next-To).Rotation().Yaw);
    }
    if(Dt<=0)return;
    if(!bWith)Prompt=TEXT("Keep hold of the board");
    if((Call-=Dt)<0&&Barks<4&&bQuiet){++Barks;Call=7;Story->Begin(TEXT("hl_carry"),{});}
    if(S>=Long-.1f&&bQuiet){UE_LOG(LogTemp,Display,TEXT("NIGHT at Yohana's gate after %.0f s"),In);Me->Burden=1;for(const TCHAR* N:{TEXT("asher"),TEXT("obed")})Who(N)->bLaden=false;Enter(Healer);}
}
void AHeavyLifting::Play(const FHands& H,float Dt)
{
    switch(Stage)
    {
    case Site:
        Hoist(Dt);if(Phase==0&&In>1.6f){Phase=1;Story->Begin(TEXT("hl_site"),{TEXT("A year of this"),TEXT("Up! Up!"),TEXT("Rope! The rope"),TEXT("Abba! ABBA"),TEXT("He pushed me clear")});bQuiet=false;}
        for(const TCHAR* N:{TEXT("asher"),TEXT("obed")})Who(N)->Face(Spot(Under),Dt);
        if(Phase>=1&&Loads<2&&(bBears||Story->Holding(TEXT("A year of this"))||Loads==1))
        {
            // He waits by the wall while there is something to say, then goes for the next one.
            if(Loads==1&&!bBears&&!Story->Holding(TEXT("Up! Up!")))Who(TEXT("hanan"))->Face(Here,Dt);
            else{if(Loads==1&&!bBears)Goal=TEXT("Take the next stone with him");Bears(H,Dt);}
        }
        else if(Phase>=1&&Loads==0)Who(TEXT("hanan"))->Face(Here,Dt);
        if(Loads>=2){Goes(RopeGoes);Struck=-1;bHeaves=false;Off=0;ShotAt=-1;}
        break;
    case RopeGoes:if(Phase<2)Hoist(Dt);Falls(H,Dt);break;
    case Lane:Street0(H,Dt);break;
    case Healer:
        {
            FLakePerson& M=*Who(TEXT("miriam"));if(Phase==0&&In>1.4f){Phase=1;Story->Begin(TEXT("hl_yohana"),{TEXT("Hanan! Hanan, what")});bQuiet=false;}
            if(Phase==1&&Story->Holding(TEXT("Hanan! Hanan, what"))){if(!M.Shown()){M.Hide(false);Stands(M,Yard,By);}if(M.Go(Spot({-37.75,81.95}),210,Dt,14)){Phase=2;Story->Go();}else if(FVector::Dist2D(M.Feet(),Here)<240&&Story->Holding(TEXT("Hanan! Hanan, what")))Story->Go();}
            if(Phase==1&&M.Shown()&&!Story->Holding(TEXT("Hanan! Hanan, what"))&&M.Go(Spot({-37.75,81.95}),210,Dt,14))Phase=2;
            if(Phase==2)M.Face(Spot(Mat)+FVector(0,0,20),Dt);if(Phase>=1&&Rested(1.6f))Enter(Night);
        }
        break;
    case Night:if(Tells(TEXT("hl_night"),1.8f)){if(Phase==1){Phase=2;In=0;}if(In>1.5f)Ends(7.5f);}break;
    }
}
FString AHeavyLifting::Outcome() const {return FString::Printf(TEXT("%s, promised %d"),bPulled?TEXT("pulled clear"):TEXT("jumped clear"),Story->Is(TEXT("hl_promised")));}

void AHeavyLifting::Plays(FHands& H,float Dt)
{
    static const bool bIdle=Flag(TEXT("LakeIdle"));
    switch(Stage)
    {
    case Site:
        if(bBears&&LiftPhase!=ELoad::Walk){Gaze=Stone->GetComponentLocation()+FVector(0,0,34);break;}
        if(bBears){Drive(Stack+FVector2D(.75,Loads?-.89:.89));if(FVector2D::Distance(Stands(),Stack)<2.6f)Look(Spot(Stack)+FVector(0,0,60));H.bUse=Beats()&&(!Loads||Gap(Stack+FVector2D(.75,-.89))<.6f);break;}
        if(Loads==1&&Story->Holding(TEXT("Up! Up!"))){const FVector2D To=Heap+FVector2D(.6,1.3);if(Gap(To)>.6f)Drive(To);else{Gaze=Spot(Heap)+FVector(0,0,30);H.bUse=Beats();}break;}
        Eyes(TEXT("hanan"));H.bUse=Beats()&&Story->Holding(TEXT("A year of this"));break;
    case RopeGoes:
        if(Phase<2){const FVector2D To=Rigger+FVector2D(1.9,.9);if(Gap(To)>.7f)Drive(To);Gaze=Phase?Who(TEXT("obed"))->Feet()+FVector(0,0,120):Knot-FVector(0,0,60);H.bUse=!bIdle&&Phase==1&&After>.9f&&Beats();}
        else{Gaze=Phase==2?Spot(Under)+FVector(0,0,90):Story->Speaker==TEXT("obed")?Who(TEXT("obed"))->Feet()+FVector(0,0,140):Who(TEXT("hanan"))->Actor->GetActorLocation()+FVector(0,0,20);if(bHeaves&&FVector::Dist2D(Here,Spot(Under))>300)Me->AddMovementInput((Spot(Under)-Here).GetSafeNormal2D());H.bHold=bHeaves&&!bIdle;}
        break;
    case Lane:{const float M=FMath::Max(0.f,(S-2.75f)*2);const FVector To=Line[FMath::Min(int32(M),Line.Num()-1)];if(FVector::Dist2D(To,Here)>45)Me->AddMovementInput((To-Here).GetSafeNormal2D());Gaze=Board->GetComponentLocation()+FVector(0,0,34);}break;
    case Healer:Eyes(TEXT("yohana"),112);if(Story->Speaker==TEXT("hanan")||Story->Speaker==TEXT("player"))Gaze=Who(TEXT("hanan"))->Actor->GetActorLocation()+FVector(Town(Mat+FVector2D(-1.6,.2))-Town(Mat),30);else if(Story->Speaker==TEXT("yohana"))Gaze=Spot(Yoh)+FVector(0,0,88);break;
    case Night:Gaze=Spot(HanBed)+FRotator(0,63.7f,0).Vector()*62+FVector(0,0,24);break;
    }
}
