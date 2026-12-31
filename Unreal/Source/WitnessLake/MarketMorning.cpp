#include "MarketMorning.h"
#include "LakeSound.h"
#include "LastPenny.h"
#include "LakeRegion.h"
#include "LakeStoryMotion.inl"
#include "LakeStory.h"
#include "Townsfolk.h"
#include "Camera/CameraComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Misc/CommandLine.h"

namespace
{
    // Town metres: along the shore, then inland.
    const FVector2D BoatAt(-21,-12.4),Sorting(-17.4,-8.2),HananSorts(-15.4,-9.6),CookFrom(-52,12),CookStops(-19.4,-8.0),WellAt(24.5,47),SalomeAt(22.2,45.3),AtWell(21.2,48.2),
        ShedDoor(-36,-10.6),ShedBed(-35.4,-4.5),BySoldier(-36.3,-4.7),StairFoot(-13.4,7.4),StairTop(-13.4,13.4),RoofSpot(-16.2,15.1),BoatSide(-57.4,9.4),SisterAt(-20.4,9.6),InStreet(-20.9,21.6),
        FishAt(-16.6,-7.3),CartAt(14.6,30.5),RacksAt(-22.4,-7.3),JarsAt(-36,-3.9);
    const TCHAR* StageName[]={TEXT("Wait"),TEXT("Sort"),TEXT("Cook"),TEXT("Well"),TEXT("Riders"),TEXT("Home"),TEXT("Shed"),TEXT("Roof"),TEXT("Move"),TEXT("Divert"),TEXT("Search"),TEXT("Fight"),TEXT("Fail"),TEXT("Night"),TEXT("Morning"),TEXT("Done")};
    // The catch as it comes out of the basket: 0 big, 1 small, 2 without scales.
    const int32 Haul[]={0,1,0,2,1,0,1,2,0,1};
    constexpr float Range=2300,Half=34;             // how far a soldier picks out a man, and how wide he looks
    const FLakeMood Sunrise=LakeMood(-5,172,6,0,1.8f,-.1f,0,0,.05f,0),Early=LakeMood(-17,190,7.5f,0,2,.45f,0,0,.05f,0),Forenoon=LakeMood(-34,205,8,0,2,.6f,0,0,.05f,0);
    bool Given(const TCHAR* Name){return FParse::Param(FCommandLine::Get(),Name);}
    FString Plan(const TCHAR* Name,const TCHAR* Usual){FString V=Usual;FParse::Value(FCommandLine::Get(),Name,V);return V;}
}

// ---- making the scene ----
void AMarketMorning::MakeHorse(FLakeHorse& H)
{
    USceneComponent* R=NewObject<USceneComponent>(this);R->SetMobility(EComponentMobility::Movable);R->SetupAttachment(RootComponent);R->RegisterComponent();H.Root=R;
    Piece(TEXT("HorseBody"),R,FTransform::Identity);
    H.Neck=Piece(TEXT("HorseNeck"),R,FTransform(FVector(52,0,118)));H.Tail=Piece(TEXT("HorseTail"),R,FTransform(FVector(-86,0,112)));
    for(int32 I=0;I<4;++I)
    {
        const bool bFront=I<2;const float S=I%2?1:-1;
        H.Upper[I]=Piece(bFront?TEXT("HorseArm"):TEXT("HorseThigh"),R,FTransform(bFront?FVector(44,S*15,87):FVector(-58,S*15,98)));
        H.Lower[I]=Piece(bFront?TEXT("HorseShin"):TEXT("HorseHock"),H.Upper[I].Get(),FTransform(bFront?FVector(1.4,0,-42):FVector(-10.5,0,-45.5)));
    }
}
void AMarketMorning::BeginPlay()
{
    Super::BeginPlay();
    if(!SetUp()){Destroy();return;}
    Paths.Build(GetWorld(),*this,FVector2D(-72,-19),FVector2D(46,62));
    Boat=NewObject<USceneComponent>(this);Boat->SetMobility(EComponentMobility::Movable);Boat->SetupAttachment(RootComponent);Boat->RegisterComponent();
    Boat->SetWorldLocationAndRotation(FVector(Town(BoatAt),34),FRotator(2.5f,61+180,3));Piece(TEXT("BoatMoored"),Boat,FTransform::Identity);

    Hanan.Make(GetWorld(),TEXT("Salter"),nullptr,false,{TEXT("Fall")});Eleazar.Make(GetWorld(),TEXT("Clerk"));Ezra.Make(GetWorld(),TEXT("Cook"));
    Phoebus.Make(GetWorld(),TEXT("Cook"),TEXT("Phoebus"));Salome.Make(GetWorld(),TEXT("Widow"));Miriam.Make(GetWorld(),TEXT("Miriam"));
    Sister.Make(GetWorld(),TEXT("Miriam"),TEXT("Tamar"),false,{TEXT("Run")});if(Sister.Actor.IsValid())Sister.Actor->SetActorScale3D(FVector(.68f));
    Neighbors[0].Name=TEXT("Salome");Neighbors[1].Name=TEXT("A neighbor");Neighbors[1].Who.Make(GetWorld(),TEXT("Widow"),TEXT("Neighbor"));
    const TCHAR* Men[]={TEXT("Cook"),TEXT("Clerk"),TEXT("Salter")};
    for(int32 I=0;I<3;++I)
    {
        FLakeGuard& G=Guards[I];G.bMounted=I<2;
        if(I<2)G.Man.Make(GetWorld(),Men[I],TEXT("Soldier"),true,{TEXT("Ride"),TEXT("Run")});else G.Man.Make(GetWorld(),Men[I],TEXT("Soldier"),true,{TEXT("Run"),TEXT("Punch"),TEXT("Hit"),TEXT("Fall")});
        if(G.bMounted){MakeHorse(G.Horse);G.Horse.Rhythm=I*2.399963f;G.Horse.Root->SetVisibility(false,true);}
    }
    for(FLakePerson* P:{&Eleazar,&Ezra,&Phoebus,&Salome,&Miriam,&Sister,&Neighbors[1].Who,&Guards[0].Man,&Guards[1].Man,&Guards[2].Man})P->Hide(true);

    // The potter's cart, up by the synagogue.
    const FVector C=Spot(CartAt);Cart=Piece(TEXT("Cart"),RootComponent,FTransform(FRotator(0,150,0),C));
    for(int32 I=0;I<7;++I)Pots.Add(Piece(I%3?TEXT("Jar"):TEXT("JarDark"),Cart,FTransform(FRotator(0,50*I,0),FVector(-62+I%4*40,I<4?-28:26,62),FVector(.72f))));
    Shards=Piece(TEXT("Shards"),RootComponent,FTransform(FRotator(0,20,0),C+FVector(70,70,2),FVector(1.5f)));Shards->SetVisibility(false);
    Paddle=Piece(TEXT("Oar"),Me->GetEye(),FTransform(FRotator(62,-18,0),FVector(48,26,-34),FVector(.40f)));Paddle->SetVisibility(false);

    const FVector H=Spot(HananSorts);Hanan.Stand(H,(Spot(Sorting)-H).Rotation().Yaw);
    if(bAuto)Story->Pace=bPictures?2.6f:9;
    Place(FVector2D(-12,-7.6f),FVector(Town(BoatAt),60));
    Now=Want=Sunrise;Card=TEXT("Dawn on the shore");CardLeft=2.2f;
    Folk=GetWorld()->SpawnActor<ATownsfolk>();for(const TCHAR* Name:{TEXT("S1 Hanan"),TEXT("S1 Miriam"),TEXT("S1 Eleazar"),TEXT("S1 Tamar"),TEXT("S6 Salome"),TEXT("X6 Phoebus")})Folk->Gone.Add(Name);
    if(!Folk->Open(*this)){Folk->Destroy();Folk=nullptr;}else{Folk->Clear(BoatAt,7);Folk->Jump(6.2f);}
    Enter(EStage::Wait);
}

// ---- the order of things ----
void AMarketMorning::Enter(EStage To)
{
    Report(StageName[int32(Stage)]);
    Stage=To;In=0;bDone=bSet=false;Meter=0;Bar=-1;Prompt.Reset();ShotAt=2;Phase=0;After=0;Seen=0;
    switch(To)
    {
    case EStage::Wait:Goal=TEXT("When you are ready, go to the family's boat on the shore");ShotAt=1.2f;break;
    case EStage::Sort:Goal=TEXT("Sort the catch");ShotAt=5;Dawn();break;
    case EStage::Cook:Goal=TEXT("Someone is coming along the shore");ShotAt=-1;Me->bSeated=false;break;
    case EStage::Well:
        Goal=TEXT("Your mother needs water. Go up to the well, past the synagogue");bSold=Story->Is(TEXT("sold_to_cook"));ShotAt=6;Want=Early;Ease=.05f;
        Salome.Hide(false);{const FVector S=Spot(SalomeAt);Salome.Stand(S,(Spot(AtWell)-S).Rotation().Yaw);}
        if(bSold)
        {
            bCarriesFish=Story->Picked.Contains(TEXT("carry it up"));
            if(bCarriesFish)Hold(Sold);
            else{Sold->AttachToComponent(Phoebus.Actor.IsValid()?Phoebus.Actor->GetRootComponent():RootComponent.Get(),FAttachmentTransformRules::KeepWorldTransform);Sold->SetRelativeLocationAndRotation(FVector(0,40,92),FRotator::ZeroRotator);}
        }
        break;
    case EStage::Riders:
        Goal=TEXT("Riders are coming down the street");ShotAt=6;if(Folk)Folk->Indoors();
        for(int32 I=0;I<3;++I)Post(I,{I==0?FVector2D(31,60.5f):I==1?FVector2D(28,61):FVector2D(34,61)},true);
        Guards[0].Beat={FVector2D(16.6f,51.5f)};Guards[1].Beat={FVector2D(19.8f,54.5f)};Guards[2].Beat={FVector2D(14.6f,55)};for(FLakeGuard& G:Guards)G.bHurry=true;break;
    case EStage::Home:
        Goal=TEXT("Get home to the salting shed before the soldiers reach your street, and stay out of their sight");Late=110;ShotAt=9;
        Hanan.Hide(false);Eleazar.Hide(false);Ezra.Hide(false);Phoebus.Hide(true);if(Sold)Sold->SetVisibility(false);
        Post(0,{FVector2D(12,24.5f),FVector2D(-9,25.2f)});Post(1,{FVector2D(12,51.5f),FVector2D(-7.5f,51),FVector2D(-8.6f,44)});
        Post(2,{FVector2D(25.6f,21.8f),FVector2D(12,21),FVector2D(-17,27),FVector2D(-6,19.2f),FVector2D(-20.9f,20)});break;
    case EStage::Shed:Goal.Reset();ShotAt=4;break;
    case EStage::Roof:Goal=TEXT("Go up to your mother on the roof. The stair is in the courtyard");ShotAt=7;Miriam.Hide(false);Miriam.Stand(FVector(Town(RoofSpot+FVector2D(-1.4f,.4f)),590),-60);break;
    case EStage::Move:Where=Story->Text(TEXT("hiding_place"))==TEXT("boat")?InBoat:Story->Text(TEXT("hiding_place"))==TEXT("roof")?OnRoof:InShed;Goal=TEXT("Lift him");ShotAt=8;break;
    case EStage::Divert:
        Goal=TEXT("The soldiers are turning into your street. Draw them off: ask Tamar to cry, take them fish from the racks, or knock over the potter's cart by the synagogue");
        Late=80;ShotAt=5;Sister.Hide(false);{const FVector S=Spot(SisterAt);Sister.Stand(S,90);}
        if(!Sold)Sold=Piece(TEXT("BasketFish"),RootComponent,FTransform::Identity);
        Sold->AttachToComponent(RootComponent,FAttachmentTransformRules::KeepWorldTransform);Sold->SetVisibility(true);Sold->SetWorldTransform(FTransform(FRotator::ZeroRotator,Spot(FishAt)));bCarriesFish=false;
        Post(0,{FVector2D(-12.5f,22.4f)});Post(1,{FVector2D(-27,21.6f)});Post(2,{FVector2D(-17.5f,20.8f)});break;
    case EStage::Search:
        bCheck=Where==InShed||bLate||(Where==InBoat&&Witnesses>0);ShotAt=6;
        Goal=bCheck?TEXT("One of them is still looking. Stop him before he finds Ezra"):TEXT("Stay calm until they have gone");
        Post(0,{FVector2D(13,50),FVector2D(22,58)});Post(1,{FVector2D(16,54),FVector2D(26,58)});
        if(!bCheck)Post(2,{FVector2D(12,46),FVector2D(24,58)});
        break;
    case EStage::Fight:Goal=TEXT("His back is turned");His=3;ShotAt=9;Paddle->SetVisibility(true);break;
    case EStage::Fail:case EStage::Night:Goal.Reset();ShotAt=To==EStage::Fail?4:-1;Me->Burden=1;bCarry=false;Gauge=0;Paddle->SetVisibility(false);break;
    case EStage::Morning:Goal=TEXT("Unload the boat");ShotAt=9;break;
    case EStage::Done:Goal.Reset();ShotAt=-1;break;
    }
    UE_LOG(LogTemp,Display,TEXT("NIGHT enters %s"),StageName[int32(To)]);
}
void AMarketMorning::Dawn()
{
    // The catch, two baskets to sort it into, and his father beside him.
    Dark=1;Card.Reset();CardLeft=0;
    Place(Sorting,FVector(Town(Sorting+FVector2D(0,-2.2f)),40));Me->bSeated=true;
    Sold=Piece(TEXT("BasketFish"),RootComponent,FTransform(FRotator::ZeroRotator,Spot(Sorting+FVector2D(0,-1.35f)),FVector(1.25f)));
    for(const float S:{1.f,-1.f})Piece(TEXT("BasketEmpty"),RootComponent,FTransform(FRotator(0,60*S,0),Spot(Sorting+FVector2D(1.05f*S,-1.15f)),FVector(S>0?1.3f:1.1f)));
    Fishes=0;InHand=nullptr;
    Story->Begin(TEXT("m2_sort"),{TEXT("Did he wake up"),TEXT("Fresh from the night"),TEXT("You look like you haven't slept"),TEXT("By order of Dositheos"),TEXT("They're searching! Every"),TEXT("What are you doing up here"),TEXT("Slowly... slowly")});
}
void AMarketMorning::Hold(UStaticMeshComponent* What)
{
    BasketFrom=What->GetComponentTransform();BasketTime=0;bLowering=false;
    What->AttachToComponent(RootComponent,FAttachmentTransformRules::KeepWorldTransform);
    HandBasket=What;
}
void AMarketMorning::LowerBasket(const FTransform& Destination)
{
    if(!HandBasket.IsValid())return;
    BasketRest=Destination;BasketFrom=HandBasket->GetComponentTransform();BasketTime=0;bLowering=true;
}
void AMarketMorning::MoveBasket(float Dt)
{
    UStaticMeshComponent* Item=HandBasket.Get();
    if(!Item)return;
    BasketTime+=Dt;
    const FVector Scale=BasketFrom.GetScale3D();
    const FTransform Grip(FRotator::ZeroRotator,FVector(43,0,-3),Scale);
    const FTransform Target=bLowering?BasketRest:Grip*LakeStoryMotion::Frame(*Me);
    const FTransform Pose=LakeStoryMotion::Transfer(BasketFrom,Target,(BasketTime-.09f)/.64f,bLowering?6.f:16.f);
    Item->SetWorldTransform(Pose);
    const float Support=bLowering?1-LakeStoryMotion::Ease((BasketTime-.2f)/.45f):LakeStoryMotion::Ease(BasketTime/.35f);
    LakeStoryMotion::Support(*Me,Pose.GetLocation()+FVector(0,0,16*Scale.Z),22*Scale.Y,Support);
    if(bLowering&&BasketTime>=.73f)
    {
        bCarriesFish=bLowering=false;HandBasket.Reset();
        if(Stage==EStage::Morning)
        {
            ++Landed;
            UE_LOG(LogTemp,Display,TEXT("NIGHT set down basket %d of 3"),Landed);
        }
    }
}
FTransform AMarketMorning::HidingPose(EPlace To)
{
    if(To==InBoat)return LakeStoryMotion::Litter(FVector(Town(-60,10.4f),94),FRotator(0,261,0).Vector());
    const FVector Centre=To==OnRoof?FVector(Town(RoofSpot+FVector2D(-.2f,1.2f)),606):FVector(Town(-36.62f,-2.12f),105);
    return LakeStoryMotion::Litter(Centre,FVector(Town(1,0)-Town(0,0),0));
}
bool AMarketMorning::Under(const FVector& Man) const
{
    // Inside the shed, or one face among many at the well.
    const FVector2D M=Metres(Man);if(!bCarry&&FVector2D::Distance(M,WellAt)<6.5f)return true;
    return M.X>-38.9f&&M.X<-33.1f&&M.Y>-8.7f&&M.Y<-1.3f;
}
void AMarketMorning::HideHim(EPlace To)
{
    Where=To;bCarry=false;bLaid=true;Me->Burden=1;ShotAt=In+1.5f;
    Story->Set(TEXT("hiding_place"),To==InShed?TEXT("shed"):To==InBoat?TEXT("boat"):TEXT("roof"));
    const FTransform Rest=HidingPose(To);
    LakeStoryMotion::Bear(*Me,Ezra,Rest,0);
    const FVector B=Rest.GetLocation(),Along=Rest.GetUnitAxis(EAxis::Z);
    if(To==InBoat)
    {
        for(const float S:{-55.f,50.f})Cover.Add(Piece(TEXT("NetHeap"),RootComponent,FTransform(FRotator(0,30+S,0),B+Along*S+FVector(0,0,24),FVector(1.05f,1.05f,1.5f))));
    }
    else if(To==OnRoof)
    {
        for(const float S:{-62.f,0.f,62.f})Cover.Add(Piece(TEXT("Flax"),RootComponent,FTransform(FRotator(0,Along.Rotation().Yaw+88+S*.2f,0),B+Along*S+FVector(0,0,8),FVector(.75f,.8f,1.5f))));
    }
    UE_LOG(LogTemp,Display,TEXT("NIGHT hidden in place %d, seen by %d"),int32(To),Witnesses);
}
void AMarketMorning::Sort(const FHands& H,float Dt)
{
    if(!Story->Holding(TEXT("Did he wake up"))&&Fishes==0&&Story->Lines<1)return;
    constexpr int32 All=UE_ARRAY_COUNT(Haul);
    if(Fishes>=All)return;
    const int32 Kind=Haul[Fishes];
    if(!InHand)
    {
        const TCHAR* Names[]={TEXT("FishBig"),TEXT("FishSmall"),TEXT("Catfish")};
        InHand=Piece(Names[Kind],RootComponent,FTransform(FRotator(-10,102,14),Sold->GetComponentLocation()+FVector(0,0,24)));FishLift=0;
    }
    FishLift+=Dt;
    const FTransform From(FRotator(-10,102,14),Sold->GetComponentLocation()+FVector(0,0,24));
    const FTransform ToHand=FTransform(FRotator(-10,102,14),FVector(47,0,17))*LakeStoryMotion::Frame(*Me);
    InHand->SetWorldTransform(LakeStoryMotion::Transfer(From,ToHand,FishLift/.42f,6));
    LakeStoryMotion::Support(*Me,InHand->GetComponentLocation(),10,LakeStoryMotion::Ease(FishLift/.25f));
    if(FishLift<.36f)return;
    Prompt=TEXT("A   Big     D   Small     S   Back in the lake");
    const int32 Way=H.bLeft?0:H.bRight?1:H.bBack?2:-1;if(Way<0)return;
    if(Way!=Kind)
    {
        ++Wrong;
        // His father's words, from the script's own note on this moment.
        if(Kind==2)Story->Bark(TEXT("hanan"),TEXT("\"Not that one. No fins, no scales. Back in the water.\""));
        else{Hint=Way==2?TEXT("That one is good. It has scales"):Kind==1?TEXT("Too small for that basket"):TEXT("Too big for that basket");HintLeft=1.8f;}
        return;
    }
    InHand->DetachFromComponent(FDetachmentTransformRules::KeepWorldTransform);
    const FVector To=Way==2?FVector(Town(-14.5f,-19),-20):Spot(Sorting+FVector2D(Way==0?1.05f:-1.05f,-1.15f))+FVector(FMath::FRandRange(-9.f,9.f),FMath::FRandRange(-9.f,9.f),9+Fishes*1.6f);
    TossFrom.Add(InHand->GetComponentLocation());TossTo.Add(To);TossAt.Add(0);Tossed.Add(InHand);InHand=nullptr;++Fishes;
}
void AMarketMorning::Duel(const FHands& H,float Dt)
{
    FLakeGuard& B=Guards[2];float Gap;bool bFacing;const bool bStrikes=Strikes(H,B.Man.Feet(),Gap,bFacing,Dt);
    if(Phase==0&&His>0)
    {
        // He looks at the hiding place first, with his back to the room.
        if(Gap<230)Prompt=TEXT("E   Knock him out");
        if(bStrikes&&Gap<230&&bFacing){His=0;UE_LOG(LogTemp,Display,TEXT("NIGHT knocked out from behind"));}
        else if(In>5){Phase=1;Beat=1.1f;Goal=TEXT("He has seen you. Put him down before he can shout");}
    }
    else if(His>0)
    {
        Blows(B.Man,H,bStrikes,Gap,bFacing,Dt);
        if(Gauge<=.02f){bFailed=true;Enter(EStage::Fail);return;}
    }
    if(His<=0)
    {
        if(After==0){B.Man.Act(TEXT("Fall"),false);Prompt.Reset();Bar=-1;Gauge=0;Goal.Reset();Card=TEXT("He goes down without a sound. They carry him up the road, to wake there with a sore head.");CardLeft=5;Paddle->SetVisibility(false);}
        After+=Dt;Prompt.Reset();Bar=-1;if(After>5)Enter(EStage::Night);
    }
}
void AMarketMorning::Play(const FHands& H,float Dt)
{
    Prompt.Reset();Bar=-1;
    const FVector Here=Me->GetActorLocation();
    switch(Stage)
    {
    case EStage::Wait:
        if(Phase==0&&Near(FVector(Town(BoatAt),0),480)&&In>1.5f){Prompt=TEXT("E   Sort the catch with Hanan");if(H.bUse)Phase=1;}
        if(Phase==1)
        {
            Prompt.Reset();Fade=1;Me->ConsumeMovementInputVector();Me->GetCharacterMovement()->StopMovementImmediately();
            if(Dark>=.999f)Enter(EStage::Sort);
        }
        break;
    case EStage::Sort:
        if(Dark>.6f)break;
        Sort(H,Dt);
        if(Fishes>=4&&Story->Holding(TEXT("Did he wake up")))Story->Go();
        if(Fishes>=6&&!Phoebus.Shown()){Phoebus.Hide(false);Phoebus.Stand(Spot(CookFrom),-60);}
        if(Fishes>=UE_ARRAY_COUNT(Haul)&&TossAt.Last()>=1&&Story->Holding(TEXT("Fresh from the night")))Enter(EStage::Cook);
        break;
    case EStage::Cook:
        if(Story->Holding(TEXT("Fresh from the night"))&&FVector::Dist2D(Phoebus.Feet(),Here)<360){Story->Go();Goal=TEXT("Talk with the centurion's cook");ShotAt=In+2;}
        if(Story->Holding(TEXT("You look like you haven't slept")))Enter(EStage::Well);
        break;
    case EStage::Well:
        if(Story->Holding(TEXT("You look like you haven't slept"))&&Near(FVector(Town(SalomeAt),0),420))
        {
            Story->Go();Goal=TEXT("Talk with Salome");ShotAt=In+3;
            if(bCarriesFish)
            {
                const FVector At=Spot(Metres(LakeStoryMotion::Frame(*Me).TransformPosition({65,0,0})));
                LowerBasket(FTransform(FRotator::ZeroRotator,At,Sold->GetComponentTransform().GetScale3D()));
                Hint=TEXT("The cook's fish, left by the well");HintLeft=4;
            }
        }
        if(Story->Holding(TEXT("By order of Dositheos")))Enter(EStage::Riders);
        break;
    case EStage::Riders:
        if(Story->Holding(TEXT("By order of Dositheos"))&&FVector::Dist2D(Guards[0].Feet(),FVector(Town(16.6f,51.5f),0))<120){Story->Go();Goal.Reset();ShotAt=In+1.5f;}
        if(Story->Holding(TEXT("They're searching! Every")))Enter(EStage::Home);
        break;
    case EStage::Home:
        // The crowd at the well covers him for the first moments.
        Late-=Dt;Goal=FString::Printf(TEXT("Get home to the salting shed, out of the soldiers' sight. They are at house %d of 5"),FMath::Clamp(5-FMath::FloorToInt(Late/22),1,5));
        Seen=FMath::Clamp(Seen+(In>12&&Watched(Here,false)>0?Watched(Here,false)*1.5f:-.5f)*Dt,0.f,1.f);
        if(Seen>=1)
        {
            ++Caught;Seen=0;Late-=20;Fade=1;Dark=1;Card=TEXT("They stop you and turn out your bag. You have lost time.");CardLeft=4;Place(AtWell,FVector(Town(WellAt),620));
            Post(0,{FVector2D(12,24.5f),FVector2D(-9,25.2f)});Post(1,{FVector2D(-8.6f,44),FVector2D(-7.5f,51),FVector2D(12,51.5f)});AutoTo=FVector2D(1e9,1e9);
            UE_LOG(LogTemp,Display,TEXT("NIGHT stopped on the way home at %.1f,%.1f, %.0f s left"),Metres(Here).X,Metres(Here).Y,Late);
        }
        if(Near(FVector(Town(ShedBed),0),270)&&Metres(Here).Y>-6.2f){Story->Go();Enter(EStage::Shed);}
        else if(Late<=0){bFailed=true;Hint=TEXT("They reached the shed first");HintLeft=5;Enter(EStage::Fail);}
        break;
    case EStage::Shed:
        if(Story->Holding(TEXT("What are you doing up here")))Enter(EStage::Roof);
        else if(Story->Holding(TEXT("Slowly... slowly")))Enter(EStage::Move);
        break;
    case EStage::Roof:
        if(Story->Holding(TEXT("What are you doing up here"))&&FVector::Dist(Here,FVector(Town(RoofSpot),680))<330){Story->Go();Goal=TEXT("Talk with your mother");ShotAt=In+2;}
        if(Story->Holding(TEXT("Slowly... slowly"))){bRefused=Story->Picked.Contains(TEXT("Eleazar wants him"));Enter(EStage::Move);}
        break;
    case EStage::Move:
        if(!bCarry&&!bLaid)
        {
            Goal=Where==InShed?TEXT("Get him behind the jars"):bRefused?TEXT("She will not have him. Go back to the shed and lift him"):Where==InBoat?TEXT("Lift him, and take him to Salome's boat"):TEXT("Go back to the shed and lift him");
            if(Near(FVector(Town(ShedBed),0),230)){Prompt=TEXT("E   Lift him");if(H.bUse){bCarry=true;ManLift=ManLower=0;Me->Burden=.42f;Story->Go();ShotAt=In+4;}}
        }
        else if(bCarry)
        {
            const bool bAny=bRefused;
            Goal=bAny?TEXT("Behind the jars, under the nets in Salome's boat by the west jetty, or up to the roof when she is not looking"):
                Where==InShed?TEXT("Lay him behind the jars"):Where==InBoat?TEXT("Get him to Salome's boat, by the west jetty. Don't let two neighbors see you"):TEXT("Get him up to the roof. Don't let two neighbors see you");
            const bool bShed=Near(FVector(Town(JarsAt),0),170),bBoat=Near(FVector(Town(-60,10.4f),0),340),bRoof=FVector::Dist(Here,FVector(Town(RoofSpot),680))<230;
            if(ManLift<1)Meter=0;
            else if((bAny||Where==InShed)&&bShed){LowerTo=InShed;if(Asks(H,TEXT("Hold E   Hide him behind the jars"),2.2f,Dt))HideHim(InShed);}
            else if((bAny||Where==InBoat)&&bBoat){LowerTo=InBoat;if(Asks(H,TEXT("Hold E   Lay him under the nets"),2.6f,Dt))HideHim(InBoat);}
            else if((bAny||Where==OnRoof)&&bRoof)
            {
                if(bRefused&&Sees(Miriam.Feet()+FVector(0,0,150),Miriam.Yaw(),Here,900,60)>0){Prompt=TEXT("Not while she is looking");if(!bTold){bTold=true;Story->Bark(TEXT("miriam"),TEXT("\"No. Not on my roof.\""));}Meter=0;}
                else{LowerTo=OnRoof;if(Asks(H,TEXT("Hold E   Cover him with the flax"),2.6f,Dt))HideHim(OnRoof);}
            }
            else Meter=0;
            // Soldiers who see it end it. One neighbor is talk; two are a charge.
            if(!Under(Here))
            {
                const float Eyes=Watched(Here,false);Seen=FMath::Clamp(Seen+(Eyes>0?Eyes*1.5f:-.4f)*Dt,0.f,1.f);
                for(FLakeNeighbor& N:Neighbors)
                {
                    const FLakePerson& W=&N==&Neighbors[0]?Salome:N.Who;const float V=Sees(W.Feet()+FVector(0,0,150),W.Yaw(),Here,1500,36);
                    N.Seen=FMath::Clamp(N.Seen+(V>0?V*1.3f:-.4f)*Dt,0.f,1.f);
                    if(N.Seen>=1&&!N.bTold){N.bTold=true;++Witnesses;Card=Witnesses<2?FString::Printf(TEXT("%s saw you. One is only talk."),*N.Name):FString(TEXT("Two have seen him. Two are a charge."));CardLeft=3.4f;UE_LOG(LogTemp,Display,TEXT("NIGHT %s saw him"),*N.Name);}
                }
                if(Seen>=1||Witnesses>=2){bFailed=true;UE_LOG(LogTemp,Display,TEXT("NIGHT found on the way at %.1f,%.1f, seen %.1f witnesses %d"),Metres(Here).X,Metres(Here).Y,Seen,Witnesses);Enter(EStage::Fail);break;}
            }
        }
        if(bLaid&&Story->bOver&&(After+=Dt)>2.4f)Enter(EStage::Divert);
        break;
    case EStage::Divert:
        if(Drawn==Nothing)
        {
            Late-=Dt;Bar=Late/80;BarLow=BarHigh=0;
            if(!bCarriesFish&&FVector::Dist2D(Sister.Feet(),Here)<230){Prompt=TEXT("E   Ask Tamar to cry");if(H.bUse){Drawn=Tamar;Story->Begin(TEXT("m2_divert_tamar"),{TEXT("Imma! I lost my doll")});}}
            else if(!bCarriesFish&&Near(Sold->GetComponentLocation(),190)){Prompt=TEXT("E   Pick up the basket of fish");if(H.bUse){bCarriesFish=true;Hold(Sold);}}
            else if(bCarriesFish&&BasketTime>=.73f&&FVector::Dist2D(Guards[0].Feet(),Here)<430)
            {
                Prompt=TEXT("E   Offer them the fish");
                if(H.bUse)
                {
                    Drawn=Fish;
                    const FVector2D M=Metres(Here+(Guards[0].Feet()-Here).GetSafeNormal2D()*72);
                    LowerBasket(FTransform(FRotator::ZeroRotator,Spot(M)));
                    Story->Begin(TEXT("m2_divert_fish"),{});
                }
            }
            else if(!bCarriesFish&&Near(Cart->GetComponentLocation(),270)){if(Asks(H,TEXT("Hold E   Tip the cart over"),1.3f,Dt)){Drawn=EDraw::Spill;Story->Begin(TEXT("m2_divert_scuffle"),{});for(int32 I=0;I<3;++I){Post(I,{CartAt+(I==0?FVector2D(-3,1.5f):I==1?FVector2D(.5f,3.6f):FVector2D(-1.5f,-2.6f))});Guards[I].bHurry=true;}}}
            else Meter=0;
            if(Late<=0&&Drawn==Nothing)
            {
                if(bCarriesFish)LowerBasket(FTransform(Spot(Metres(LakeStoryMotion::Frame(*Me).TransformPosition({65,0,0})))));
                bLate=true;Hint=TEXT("Nothing has drawn them off");HintLeft=4;Enter(EStage::Search);break;
            }
            if(Drawn!=Nothing){After=0;ShotAt=In+2.4f;Goal.Reset();Bar=-1;Prompt.Reset();UE_LOG(LogTemp,Display,TEXT("NIGHT drawn off by %d with %.0f s left"),int32(Drawn),Late);}
            break;
        }
        if(Drawn==Tamar&&Story->Holding(TEXT("Imma! I lost my doll"))&&Phase==1)Story->Go();
        if(Story->bOver&&(After+=Dt)>(Drawn==EDraw::Spill?5.5f:3))Enter(EStage::Search);
        break;
    case EStage::Search:
        if(!bCheck){if(In>13)Enter(EStage::Night);break;}
        {
            FLakeGuard& B=Guards[2];
            if(Phase<3)break;                        // still on his way
            After+=Dt;
            if(Near(B.Feet(),650)&&FMath::Abs(Here.Z-88-B.Feet().Z)<160){Story->Begin(TEXT("m2_shed_fight"),{});Gauge=1;Enter(EStage::Fight);}
            else if(After>22){bFailed=true;Hint=TEXT("He found him while you were away");HintLeft=5;Enter(EStage::Fail);}
        }
        break;
    case EStage::Fight:Duel(H,Dt);break;
    case EStage::Fail:
        if(In<2.2f){Fade=1;break;}
        if(!bSet)
        {
            bSet=true;Me->bSeated=true;Now=Want=Forenoon;
            for(UStaticMeshComponent* C:Cover)C->SetVisibility(false);
            Hanan.Hide(false);Eleazar.Hide(false);Ezra.Hide(false);Sister.Hide(true);Salome.Hide(true);Neighbors[1].Who.Hide(true);
            const FVector HananAt=Spot({-26.8f,-7.9f});Hanan.Stand(HananAt,20);Hanan.Act(TEXT("Idle"));Eleazar.Stand(Spot({-24.6f,-6.7f}),200);
            Ezra.Lie(Spot({-30.2f,-7.6f})+FVector(0,0,15),FVector(Town(1,.3f)-Town(0,0),0),FVector::UpVector);
            for(int32 I=0;I<3;++I)Post(I,{I==0?FVector2D(-31.4f,-5.2f):I==1?FVector2D(-32.6f,-9.4f):FVector2D(-28.3f,-8.6f)},true);
            Place({-23.2f,-9.3f},HananAt+FVector(0,0,110));Story->Begin(TEXT("m2_fail"),{TEXT("You should have listened")});
        }
        if(Story->Holding(TEXT("You should have listened")))
        {
            // His father is struck down in the street. The blow falls while the screen is dark.
            if(After==0)Hanan.Act(TEXT("Fall"),false);
            After+=Dt;Fade=After<1.6f?1:0;if(After>3.4f)Story->Go();
        }
        if(Story->bOver&&In>6){Me->bSeated=false;Enter(EStage::Done);}
        break;
    case EStage::Night:
        Fade=1;
        if(In>2&&!bSet)
        {
            bSet=true;Card=TEXT("The next morning");CardLeft=3.4f;Now=Want=Early;if(Folk){Folk->Turn(1);Folk->Jump(7);}
            for(FLakePerson* P:{&Hanan,&Eleazar,&Phoebus,&Salome,&Miriam,&Sister,&Neighbors[1].Who,&Guards[0].Man,&Guards[2].Man,&Ezra})P->Hide(true);
            for(int32 I=0;I<2;++I)Guards[I].Horse.Root->SetVisibility(false,true);
            FLakeGuard& A=Guards[1];A.bMounted=false;A.Man.Act(TEXT("Idle"));A.Man.Stand(Spot({4,-13.5f}),180);A.Man.Bound=FVector2D(1e9,1e9);Sold->SetVisibility(false);
            for(int32 I=0;I<3;++I)Unload.Add(Piece(TEXT("BasketFish"),Boat,FTransform(FRotator(0,70*I,0),FVector(130-I*75,I%2?26:-22,-6))));
            Me->TeleportTo(Spot({-18.6f,-9.8f})+FVector(0,0,95),FRotator::ZeroRotator);Look(Boat->GetComponentLocation()+FVector(0,0,50));Landed=0;bCarriesFish=false;
        }
        if(In>3.6f)Enter(EStage::Morning);
        break;
    case EStage::Morning:
        if(Dark>.6f)break;
        if(!bTold||Phase==0){if(FVector::Dist2D(Guards[1].Feet(),Here)<330&&Phase==0){Phase=1;bTold=true;Story->Begin(TEXT("m2_morning"),{});}}
        if(Landed<3)
        {
            UStaticMeshComponent* Next=Unload[Landed];
            if(!bCarriesFish){if(Near(Boat->GetComponentLocation(),420)){Prompt=TEXT("E   Lift out a basket");if(H.bUse){Hold(Next);bCarriesFish=true;}}}
            else if(!bLowering&&BasketTime>=.73f&&Near(FVector(Town(RacksAt),0),240)){Prompt=TEXT("E   Set it down by the racks");if(H.bUse)LowerBasket(FTransform(FRotator(0,50*Landed,0),Spot(RacksAt+FVector2D(Landed*.7f-.6f,-.5f))));}
        }
        else if(Phase==0)Goal=TEXT("Someone is coming along the shore");
        if(Phase==1&&Story->bOver&&Landed==3&&!bCarriesFish&&(After+=Dt)>1)Enter(EStage::Done);
        break;
    case EStage::Done:
        if(!bSet)
        {
            bSet=true;const bool bAlive=Story->Is(TEXT("ezra_alive"));
            Card=bAlive?TEXT("Nothing to See Here"):bFailed?TEXT("They take Ezra, and the tablet."):TEXT("By noon they have taken Ezra, and the tablet.");CardLeft=6;
            UE_LOG(LogTemp,Display,TEXT("NIGHT finished: lines %d, clues %d, trust in Hanan %d, in Eleazar %d, in Miriam %d, suspicion %d, hidden in %s, drawn off by %d, witnesses %d, stopped %d, wrong fish %d, Ezra %s"),Story->Lines,Story->Journal.Num(),Story->Number(TEXT("trust_hanan")),
                Story->Number(TEXT("trust_eleazar")),Story->Number(TEXT("trust_miriam")),Story->Number(TEXT("dositheos_suspicion")),*Story->Text(TEXT("hiding_place")),int32(Drawn),Witnesses,Caught,Wrong,bAlive?TEXT("lives"):TEXT("taken"));
        }
        if(In<3)Fade=1;
        else if(Me&&Phase==0)
        {
            Phase=1;for(FLakePerson* P:{&Hanan,&Eleazar,&Ezra,&Phoebus,&Salome,&Miriam,&Sister,&Neighbors[1].Who,&Guards[0].Man,&Guards[1].Man,&Guards[2].Man})P->Hide(true);
            for(int32 I=0;I<2;++I)Guards[I].Horse.Root->SetVisibility(false,true);
            for(UStaticMeshComponent* C:Cover)C->SetVisibility(false);
            Want=FLakeMood();Me->bSeated=false;
            if(!bAuto||Given(TEXT("LakeBoth")))
            {
                for(FLakePerson* P:{&Hanan,&Eleazar,&Ezra,&Phoebus,&Salome,&Miriam,&Sister,&Neighbors[1].Who,&Guards[0].Man,&Guards[1].Man,&Guards[2].Man})if(P->Actor.IsValid())P->Actor->Destroy();
                ALastPenny* Next=GetWorld()->SpawnActorDeferred<ALastPenny>(ALastPenny::StaticClass(),FTransform::Identity);
                if(Folk)Folk->Destroy();Next->Story=Story;Story->Saves(3,15);Next->FinishSpawning(FTransform::Identity);Destroy();return;
            }
        }
        if(bAuto&&In>7){FPlatformMisc::RequestExit(false);In=-1e6;}
        break;
    }
}

// ---- the search ----
void AMarketMorning::Post(int32 Who,TArray<FVector2D> Beats,bool bJump)
{
    FLakeGuard& G=Guards[Who];G.Beat=MoveTemp(Beats);G.At=0;G.Rest=0;G.bHurry=false;G.Man.Hide(false);if(G.bMounted)G.Horse.Root->SetVisibility(true,true);
    G.Horse.Bound=G.Man.Bound=FVector2D(1e9,1e9);
    if(bJump)
    {
        const FVector At=Spot(G.Beat[0]);
        if(G.bMounted)G.Horse.Root->SetWorldLocationAndRotation(At,FRotator(0,FVector2D(Town(0,-1)-Town(0,0)).IsZero()?0:(FVector(Town(0,-1)-Town(0,0),0)).Rotation().Yaw,0));
        else{G.Man.Doing=NAME_None;G.Man.Act(TEXT("Idle"));G.Man.Stand(At,FVector(Town(0,-1)-Town(0,0),0).Rotation().Yaw);}
    }
}
float FLakeHorse::Gait(float Dt,float Clock,float Size)
{
    // Feet travel backwards at road speed through support. A shorter stance and
    // diagonal footfalls take over at a trot. Distances are normalized to horse cm.
    const float Speed=Pace/FMath::Max(Size,.12f);
    const float Trot=FMath::SmoothStep(175.f,310.f,Speed);
    const float Walk=FMath::SmoothStep(0.f,55.f,Speed);
    Activity=FMath::FInterpTo(Activity,Walk,Dt,14.f);
    const float Rate=(.52f+.00275f*Speed+.00078f*FMath::Min(Speed,160.f))*(1+.04f*FMath::Sin(Rhythm*3));
    const float Advance=Dt*Rate*Walk;
    const float Before=Stride/(2*PI)+Rhythm/(2*PI);
    Stride+=Advance*(2*PI);
    const float Step=Speed/Rate;
    const float Contact=FMath::Min(.61f-.22f*Trot,56.f/FMath::Max(Step,1.f));
    const float Travel=FMath::Min(56.f,Step*Contact)*Activity;
    const float HalfStep=Travel*.5f;
    const float When[]={.25f*(1-Trot),.5f+.25f*(1-Trot),.5f,0.f};
    const FVector At=Root->GetComponentLocation();
    for(int32 I=0;I<4;++I)
    {
        const bool Front=I<2;
        const float Cycle=Before+When[I]+Advance;
        const float U=Cycle-FMath::FloorToInt(Cycle);
        if(U<Advance&&Root->IsVisible()&&(Trot<.7f||Front))
            LakeHear(Root.Get(),TEXT("Hoof"),At,FMath::Clamp(Size,.12f,1.f)*(.32f+.34f*Trot));
        const float Swing=FMath::Clamp((U-Contact)/(1-Contact),0.f,1.f);
        const float Lift=FMath::Sin(PI*Swing);
        const float X=(Front?2.f:-3.f)+(U<Contact?HalfStep-Travel*U/Contact:
            Travel*(Swing*Swing*(3-2*Swing)-.5f));
        const float Down=(Front?87.f:98.f)-Activity*(6.f+7.f*Trot)*Lift*Lift;
        // Two rigid links from the authored shoulder / hip through the knee to
        // the hoof centre. The front and rear joints bend in opposite directions.
        const float A=Front?42.023f:46.696f,B=Front?47.17f:53.46f;
        const float Dist=FMath::Sqrt(X*X+Down*Down);
        const float Scale=FMath::Max(1.f,Dist/(A+B-.04f));
        const float Reach=Dist/Scale;
        const float Sign=Front?1.f:-1.f;
        const float Turn=FMath::Atan2(X,Down);
        const float First=Turn+Sign*FMath::Acos(FMath::Clamp((A*A+Reach*Reach-B*B)/(2*A*Reach),-1.f,1.f));
        const float Second=Turn-Sign*FMath::Acos(FMath::Clamp((B*B+Reach*Reach-A*A)/(2*B*Reach),-1.f,1.f));
        const float Top=FMath::RadiansToDegrees(First)-(Front?1.909f:-12.995f);
        const float End=FMath::RadiansToDegrees(Second)-(Front?4.865f:7.524f);
        Upper[I]->SetRelativeScale3D(FVector(Scale));
        Upper[I]->SetRelativeRotation(FRotator(Top,0,0));
        Lower[I]->SetRelativeRotation(FRotator(End-Top,0,0));
    }
    // Time and identity only. World coordinates in the sine caused direction-
    // dependent flicker, even on a completely steady walk.
    const float T=Clock+Rhythm*2.14f;
    const float Glance=FMath::SmoothStep(.32f,.91f,FMath::Sin(.63f*T+.53f*FMath::Cos(.86f*T)));
    const float Flick=FMath::SmoothStep(.28f,.93f,FMath::Sin(1.37f*T+FMath::Sin(.35f*T)));
    const float Beat=Stride+Rhythm;
    Neck->SetRelativeRotation(FRotator(1.8f*FMath::Sin(T*1.12f)-4*Glance-3.4f*Activity*FMath::Sin(2*Beat),
        (3+8*Glance)*FMath::Sin(T*.74f),1.6f*FMath::Sin(T*.5f)));
    Tail->SetRelativeRotation(FRotator(-4-5*Flick,4*FMath::Sin(.89f*T),2*FMath::Sin(.5f*T)+
        9*Flick*FMath::Sin(4.4f*T)+2.7f*Activity*FMath::Sin(Beat-.6f)));
    return (.7f+1.8f*Trot)*Activity*(.5f-.5f*FMath::Cos(Beat*2));
}
void AMarketMorning::Ride(FLakeGuard& G,FVector2D To,float Speed,float Dt,bool& bThere)
{
    FLakeHorse& H=G.Horse;USceneComponent* R=H.Root.Get();if(!R)return;
    FVector At=R->GetComponentLocation();float Yaw=R->GetComponentRotation().Yaw,Lean=0;
    if(FVector2D::Distance(To,H.Bound)>.8f){H.Bound=To;H.Way=Paths.Find(Metres(At),To);if(!H.Way.Num())H.Way.Add(To);}
    while(H.Way.Num()>1&&FVector2D::Distance(Metres(At),H.Way[0])<.9f)H.Way.RemoveAt(0);
    const FVector2D Gap=Town(H.Way[0])-FVector2D(At);bThere=H.Way.Num()==1&&Gap.Size()<60;
    H.Pace=FMath::FInterpTo(H.Pace,bThere?0:Speed,Dt,2.2f);
    if(!bThere)
    {
        const float Want0=FMath::RadiansToDegrees(FMath::Atan2(Gap.Y,Gap.X)),Off=FMath::FindDeltaAngleDegrees(Yaw,Want0);
        Yaw+=FMath::Clamp(Off*3.2f,-95.f,95.f)*Dt;Lean=FMath::Abs(Off);
        const FVector2D Move=FVector2D(FRotator(0,Lean>50?Want0:Yaw,0).Vector())*H.Pace*(Lean>70?.25f:1)*Dt;At.X+=Move.X;At.Y+=Move.Y;
    }
    const auto Floor=[&](FVector P){FHitResult Hit;FCollisionQueryParams Skip;Skip.AddIgnoredActor(Me);return GetWorld()->LineTraceSingleByChannel(Hit,P+FVector(0,0,140),P-FVector(0,0,300),ECC_Pawn,Skip)&&!Hit.bStartPenetrating?float(Hit.ImpactPoint.Z):float(P.Z);};
    const FVector F=FRotator(0,Yaw,0).Vector();const float Fore=Floor(At+F*44),Hind=Floor(At-F*58);
    At.Z=FMath::FInterpTo(At.Z,(Fore+Hind)/2,Dt,9);const float Pitch=FMath::Clamp(FMath::RadiansToDegrees(FMath::Atan2(Fore-Hind,102.f)),-18.f,18.f);
    R->SetWorldLocationAndRotation(At,FRotator(Pitch,Yaw,0));const float Bob=H.Gait(Dt,Clock);
    G.Man.Act(TEXT("Ride"));G.Man.Stand(R->GetComponentTransform().TransformPosition(FVector(-5,0,50+Bob)),Yaw);
}
bool AMarketMorning::Move(FLakeGuard& G,FVector2D To,float Dt)
{
    if(G.bMounted){bool bThere=false;Ride(G,To,G.bHurry?380:135,Dt,bThere);return bThere;}
    return G.Man.Travel(*this,Paths,To,G.bHurry?330:135,Dt,G.bHurry);
}
void AMarketMorning::Patrol(FLakeGuard& G,float Dt)
{
    if(!G.Beat.Num())return;
    if(Move(G,G.Beat[G.At],Dt)&&G.Beat.Num()>1&&(G.Rest+=Dt)>4.5f){G.Rest=0;G.At=(G.At+1)%G.Beat.Num();}
}
float AMarketMorning::Watched(const FVector& Man,bool bNeighbors) const
{
    if(Under(Man))return 0;
    float Most=0;
    for(const FLakeGuard& G:Guards)if(G.Man.Shown())Most=FMath::Max(Most,Sees(G.Feet()+FVector(0,0,G.bMounted?235:160),G.Yaw(),Man,Range,Half));
    if(bNeighbors)for(const FLakeNeighbor& N:Neighbors){const FLakePerson& W=&N==&Neighbors[0]?Salome:N.Who;if(W.Shown())Most=FMath::Max(Most,Sees(W.Feet()+FVector(0,0,150),W.Yaw(),Man,1500,36));}
    return Most;
}
void AMarketMorning::Crowd(float Dt)
{
    const FVector Here=Me->GetActorLocation();
    for(int32 I=Tossed.Num()-1;I>=0;--I)
    {
        if(TossAt[I]>=1)continue;
        TossAt[I]=FMath::Min(1.f,TossAt[I]+Dt*(TossTo[I].Z<0?1.1f:2.4f));const float A=TossAt[I];
        Tossed[I]->SetWorldLocation(FMath::Lerp(TossFrom[I],TossTo[I],A)+FVector(0,0,(TossTo[I].Z<0?260:45)*4*A*(1-A)*.5f));Tossed[I]->AddWorldRotation(FRotator(0,240*Dt,0));
        if(A>=1&&TossTo[I].Z<0)Tossed[I]->SetVisibility(false);
    }
    if(Stage<=EStage::Cook)Hanan.Face(Here,Dt);
    if(Phoebus.Shown())
    {
        if(Stage<=EStage::Cook){if(Phoebus.Travel(*this,Paths,CookStops,165,Dt))Phoebus.Face(Here,Dt);}
        else if(Phoebus.Travel(*this,Paths,bSold?FVector2D(24,57):CookFrom,150,Dt))Phoebus.Hide(true);
    }
    if(Stage==EStage::Well||Stage==EStage::Riders)Salome.Face(Stage==EStage::Riders?Guards[0].Feet():Here,Dt);
    if(Stage==EStage::Home&&In<.5f)
    {
        // The family is in the shed, and the neighbors go to where they will be.
        const FVector Bed(Town(ShedBed),0);Ezra.Lie(FVector(Bed.X,Bed.Y,106),FVector(Town(0,1)-Town(0,0),0),FVector::UpVector);
        Hanan.Stand(FVector(Town(-36.35f,-3.95f),92),0);Eleazar.Stand(FVector(Town(-34.5f,-5.55f),92),0);
    }
    if(Stage==EStage::Shed||Stage==EStage::Home||(Stage==EStage::Move&&!bLaid)){Hanan.Face(Here,Dt);Eleazar.Face(Here,Dt);}
    if(Stage==EStage::Shed&&In<.5f)
    {
        const FVector S=Spot({-54.6f,13.2f}),N=Spot({-9.4f,19.6f});Salome.Stand(S,0);Neighbors[1].Who.Hide(false);Neighbors[1].Who.Stand(N,0);
        Neighbors[0].Looks[0]=FVector2D(-46,-6);Neighbors[0].Looks[1]=FVector2D(-52,30);Neighbors[1].Looks[0]=FVector2D(-10.6f,2);Neighbors[1].Looks[1]=FVector2D(8,24);
        // While the family whispers, the soldiers work along the street and the shore.
        Post(0,{FVector2D(-3,24.6f),FVector2D(-46,24)});Post(1,{FVector2D(2,-13.2f),FVector2D(-46,-7.6f)});Post(2,{FVector2D(9,22),FVector2D(18,33),FVector2D(13,44)});
    }
    if(Stage>=EStage::Shed&&Stage<=EStage::Divert)
    {
        // Each looks one way for a while, then the other.
        Turn+=Dt;for(int32 I=0;I<2;++I){FLakePerson& W=I?Neighbors[1].Who:Salome;W.Face(FVector(Town(Neighbors[I].Looks[int32(Turn/7+I*.5f)%2]),0),Dt);}
    }
    if(Miriam.Shown())
    {
        if(Stage==EStage::Roof)Miriam.Face(Here,Dt);
        else if(bRefused){if(int32(Turn/6)%2)Miriam.Face(FVector(Town(-13.4f,11),0),Dt);else Miriam.Face(FVector(Town(-20,30),0),Dt);}
        else Miriam.Face(Here,Dt);
    }
    if(Stage==EStage::Divert)
    {
        if(Drawn==Tamar)
        {
            if(Phase==0&&Story->Holding(TEXT("Imma! I lost my doll"))){if(Sister.Travel(*this,Paths,InStreet,360,Dt,true))Phase=1;}
            else if(Phase==0)Sister.Face(Here,Dt);
            for(FLakeGuard& G:Guards)if(!G.bMounted)G.Man.Face(Sister.Feet(),Dt);
        }
        else Sister.Face(Here,Dt);
        if(Drawn==EDraw::Spill)
        {
            Tip=FMath::Min(1.f,Tip+Dt*1.6f);const FVector C=Spot(CartAt);
            Cart->SetWorldLocationAndRotation(C+FVector(0,0,34*FMath::Sin(PI*.5f*Tip)),FRotator(0,150,-82*Tip*Tip));
            if(Tip>.8f&&!Shards->IsVisible()){Shards->SetVisibility(true);for(UStaticMeshComponent* P:Pots)P->SetVisibility(false);}
        }
    }
    const bool bStill=Stage==EStage::Fight||(Stage==EStage::Search&&bCheck);
    for(int32 I=0;I<3;++I)
    {
        FLakeGuard& G=Guards[I];if(!G.Man.Shown()||(I==2&&bStill)||(I==1&&Stage==EStage::Morning)||(I==2&&Stage==EStage::Divert&&Drawn==Tamar))continue;
        Patrol(G,Dt);
    }
    if(Stage==EStage::Search&&bCheck)
    {
        // The last one goes to look. On the roof he has the stair to climb.
        FLakePerson& B=Guards[2].Man;
        if(Phase==0){if(B.Travel(*this,Paths,Where==InShed?BySoldier:Where==InBoat?BoatSide:StairFoot,190,Dt))Phase=Where==OnRoof?1:3;}
        else if(Phase==1){if(B.Go(FVector(Town(StairTop),0),130,Dt))Phase=2;}
        else if(Phase==2){if(B.Go(FVector(Town(RoofSpot+FVector2D(.7f,0)),0),130,Dt))Phase=3;}
        else B.Face(Where==InShed?FVector(Town(-36.2f,-2),0):Where==InBoat?FVector(Town(-60,10.4f),0):FVector(Town(RoofSpot+FVector2D(-.2f,1.4f)),0),Dt);
    }
    if(Stage==EStage::Morning)
    {
        FLakePerson& A=Guards[1].Man;
        if(In>2&&Phase==0)A.Travel(*this,Paths,Metres(Here),150,Dt);
        else if(Phase==1){A.Act(TEXT("Idle"));A.Face(Here,Dt);}
    }
    if(bCarry)
    {
        ManLift=FMath::Min(1.f,ManLift+Dt);
        ManLower=FMath::FInterpConstantTo(ManLower,FMath::Min(1.f,Meter*1.25f),Dt,1.5f);
        const auto Mat=LakeStoryMotion::Litter(FVector(Town(ShedBed),106),FVector(Town(0,1)-Town(0,0),0));
        const auto InArms=LakeStoryMotion::Transfer(Mat,LakeStoryMotion::Cradle(*Me),ManLift,8);
        const auto Pose=LakeStoryMotion::Transfer(InArms,HidingPose(LowerTo),ManLower,6);
        LakeStoryMotion::Bear(*Me,Ezra,Pose,LakeStoryMotion::Ease(ManLift/.5f)*(1-LakeStoryMotion::Ease((ManLower-.3f)/.65f)));
    }
}

// ---- the test's own player ----
void AMarketMorning::Walk(FVector2D To,bool bWary)
{
    static const bool bReckless=Given(TEXT("LakeReckless"));
    if(!bWary||bReckless){Drive(To);return;}
    Drive(To,[this](const FVector& Way,const FVector& Next)
    {
        // Waits in cover while anyone would see the next few steps.
        const FVector Here=Me->GetActorLocation();if(Watched(Here,bCarry)>0)return false;
        for(const float D:{250.f,500.f,750.f})if(Watched(Here+Way*D,bCarry)>0)return true;
        return false;
    });
}
AMarketMorning::FHands AMarketMorning::Auto(float Dt)
{
    FHands H;AController* C=Me->GetController();if(!C)return H;
    const FVector Here=Me->GetActorLocation();const FVector2D At=Metres(Here);
    static const FString Hides=Plan(TEXT("LakeHide="),TEXT("shed")),Draws=Plan(TEXT("LakeDraw="),TEXT("fish"));
    static const bool bRefuse=Given(TEXT("LakeRefuse")),bTell=Given(TEXT("LakeTell")),bLose=Given(TEXT("LakeLose"));
    const bool bBeat=int32(In*5)!=int32((In-Dt)*5);
    if(Story->Choices.Num()&&bBeat)
    {
        const TArray<FString>& Say=Story->Choices;H.Pick=Say.Num()>1&&int32(In*5)%3?int32(In*7)%Say.Num():Say.Num()-1;
        for(int32 I=0;I<Say.Num();++I)
        {
            if(Say[I].Contains(Hides==TEXT("boat")?TEXT("Under the nets"):Hides==TEXT("roof")?TEXT("The roof. I'll"):TEXT("Behind the jars")))H.Pick=I;
            if(Say[I].Contains(bRefuse?TEXT("Eleazar wants him"):TEXT("there's a man downstairs")))H.Pick=I;
            if(Say[I].Contains(TEXT("carry it up for you")))H.Pick=I;
            if(Say[I].Contains(bTell?TEXT("My brother brought"):TEXT("Just pilgrims")))H.Pick=I;
        }
    }
    const auto Reach=[&](FVector2D To,float D){return FVector2D::Distance(At,To)<D;};
    const auto Step=[&](FVector2D To){const FVector P(Town(To),Here.Z);Me->AddMovementInput((P-Here).GetSafeNormal2D());Gaze=P+FVector(0,0,45);};
    // The path grid cuts across the edge of the shed step at (-35,-10).
    // Approach the middle of the sill on foot, as in Night Catch. Keep the
    // normal pathfinder and patrol checks on the street outside it.
    const auto IntoShed=[&](FVector2D To,bool bWary)
    {
        const float Across=FMath::Abs(At.X-ShedDoor.X);
        if(Across<1.7f&&At.Y>-11.9f&&At.Y<-6.2f)
        {
            AutoTo=FVector2D(1e9,1e9);Stood=0;
            if(At.Y<-9.6f&&Across>.38f)Step(ShedDoor+FVector2D(0,-.4f));
            else Step(FVector2D(ShedDoor.X,-5.6f));
        }
        else Walk(To,bWary);
    };
    const auto LeavingShed=[&]()
    {
        if(FMath::Abs(At.X-ShedDoor.X)>1.65f||At.Y<=-10.95f||At.Y>-2.8f)return false;
        AutoTo=FVector2D(1e9,1e9);Stood=0;
        Step(ShedDoor+FVector2D(0,-.8f));return true;
    };
    // The stair is not on the walking map, so these take it by hand. True at the end of it.
    const bool bTop=Here.Z>640&&At.Y>12.6f,bStair=!bTop&&FMath::Abs(At.X-StairFoot.X)<.62f&&At.Y>6.9f&&At.Y<13.4f&&Here.Z<700&&Here.Z>340+45*(At.Y-8.2f);
    const auto Climb=[&](bool bWary){if(bTop)return true;if(bStair)Step(StairTop);else Walk(StairFoot,bWary);return false;};
    const auto Descend=[&]{if(bTop){Step(FMath::Abs(At.X-StairFoot.X)<.3f?StairFoot:StairTop);return false;}if(bStair&&Here.Z>360){Step(StairFoot+FVector2D(0,-.8f));return false;}return true;};
    switch(Stage)
    {
    case EStage::Wait:if(In>1)Walk(BoatAt+FVector2D(3.6f,2));Gaze=FVector(Town(BoatAt),90);H.bUse=In>3;break;
    case EStage::Sort:
        Gaze=FVector(Town(Sorting+FVector2D(0,-2.2f)),55);
        if(In>2.5f&&InHand&&bBeat&&int32(In*5)%3==0){const int32 K=Fishes==3&&!Wrong?0:Haul[Fishes];H.bLeft=K==0;H.bRight=K==1;H.bBack=K==2;}
        break;
    case EStage::Cook:Gaze=Phoebus.Feet()+FVector(0,0,145);break;
    case EStage::Well:if(Story->Holding(TEXT("You look like you haven't slept")))Walk(AtWell);else Gaze=Salome.Feet()+FVector(0,0,140);break;
    case EStage::Riders:Gaze=Guards[0].Feet()+FVector(0,0,190);break;
    case EStage::Home:if(!Given(TEXT("LakeDawdle")))IntoShed(ShedBed+FVector2D(.2f,-1.0f),true);break;
    case EStage::Shed:Gaze=(int32(In/3)%2?Hanan:Eleazar).Feet()+FVector(0,0,145);break;
    case EStage::Roof:
        if(!LeavingShed()&&Climb(false)){if(!Reach(RoofSpot,1.2f))Step(RoofSpot);Gaze=Miriam.Feet()+FVector(0,0,140);}
        break;
    case EStage::Move:
        if(bLaid){}
        else if(!bCarry)
        {
            if(Descend())IntoShed(ShedBed+FVector2D(.2f,-1.0f),false);
            H.bUse=Reach(ShedBed,2.1f)&&bBeat;
        }
        else
        {
            if(Where!=InShed&&!bRefused&&LeavingShed())break;
            if(Where==OnRoof&&!bRefused){if(Climb(true)&&!Reach(RoofSpot,.5f))Step(RoofSpot);}
            else Walk(bRefused||Where==InShed?JarsAt+FVector2D(.1f,-.5f):BoatSide,true);
            H.bHold=true;}
        if(bLaid||(bCarry&&Meter>.2f))Gaze=Where==InBoat&&!bRefused?FVector(Town(-60,10.4f),95):Where==OnRoof&&!bRefused?FVector(Town(RoofSpot+FVector2D(-.2f,1.2f)),610):FVector(Town(-36.2f,-2.1f),110);
        break;
    case EStage::Divert:
        if(Drawn!=Nothing){if(FVector::Dist2D(Here,Drawn==EDraw::Spill?Cart->GetComponentLocation():Guards[0].Feet())<430)Me->AddMovementInput((Here-Cart->GetComponentLocation()).GetSafeNormal2D());Gaze=(Drawn==Tamar?Sister.Feet():Drawn==EDraw::Spill?Cart->GetComponentLocation()-FVector(0,0,110):Guards[0].Feet())+FVector(0,0,120);break;}
        if(LeavingShed()||!Descend())break;
        if(Draws==TEXT("tamar")){Walk(SisterAt+FVector2D(.4f,-1.2f));H.bUse=bBeat;}
        else if(Draws==TEXT("cart")){Walk(CartAt+FVector2D(-1.6f,-1.6f));H.bHold=Reach(CartAt,2.5f);}
        else if(Draws==TEXT("fish")){Walk(bCarriesFish?Metres(Guards[0].Feet())+FVector2D(-2.4f,-1.6f):FishAt+FVector2D(.2f,-1));H.bUse=bBeat;}
        break;
    case EStage::Search:
        if(!bCheck)Gaze=Guards[0].Feet()+FVector(0,0,150);
        else if(Where==OnRoof){if(Phase>=2&&Climb(false))Step(RoofSpot);}
        else if(Where==InShed)IntoShed(BySoldier+FVector2D(.4f,-1.5f),false);
        else Walk(BoatSide+FVector2D(1.4f,-1.4f));
        break;
    case EStage::Fight:
        {
            const FVector B=Guards[2].Man.Feet();Gaze=B+FVector(0,0,125);const float Gap=FVector::Dist2D(Here,B);
            if(Gap>(Phase==0?170:265)&&!(Phase==0&&!Given(TEXT("LakeSneak"))))Me->AddMovementInput((B-Here).GetSafeNormal2D());
            if(Phase==0)H.bStrike=Given(TEXT("LakeSneak"))&&Gap<215&&bBeat;
            else if(!bLose){H.bGuard=Phase==2;H.bStrike=Phase==3&&bBeat;}
        }
        break;
    case EStage::Fail:Gaze=(Story->Speaker==TEXT("eleazar")?Eleazar:Hanan).Feet()+FVector(0,0,Story->Speaker==TEXT("eleazar")?145:60);break;
    case EStage::Morning:
        if(Landed<3){Walk(bCarriesFish?RacksAt+FVector2D(.2f,-1.6f):BoatAt+FVector2D(2.6f,1.6f));H.bUse=bBeat;}else Gaze=Guards[1].Feet()+FVector(0,0,150);
        break;
    default:break;
    }
    const FVector From=Here+FVector(0,0,72);
    if(!Gaze.IsZero()){FRotator To=(Gaze-From).Rotation();To.Pitch=FMath::Clamp(To.Pitch,-40.f,40.f);C->SetControlRotation(FMath::RInterpTo(C->GetControlRotation(),To,Dt,5));}
    if(In>260){UE_LOG(LogTemp,Error,TEXT("NIGHT stuck in %s at %.1f,%.1f z %.0f waiting for '%s'"),StageName[int32(Stage)],At.X,At.Y,Here.Z,*Story->Held);FPlatformMisc::RequestExit(false);In=-1e6;}
    return H;
}
void AMarketMorning::Tick(float Dt)
{
    Super::Tick(Dt);
    if(!Me)return;
    Dt=FMath::Min(Dt,.1f);Clock+=Dt;In+=Dt;CardLeft-=Dt;HintLeft-=Dt;
    Timing();Fade=0;if(Folk)Folk->Hour=FMath::Fmod(Folk->Hour+Dt*ATownsfolk::Pace,24.f);
    const FHands H=Read(Dt);
    if(H.Pick>=0)Story->Pick(H.Pick);
    if(Dark<.7f)Story->Tick(Dt,H.bNext);
    Play(H,Dt);
    if(!IsValid(this)||IsActorBeingDestroyed())return;
    MoveBasket(Dt);Crowd(Dt);Shine(Dt);
    if(HintLeft>0&&Story->Choices.Num()==0)Prompt=Prompt.IsEmpty()?Hint:Hint+TEXT("          ")+Prompt;
    if(Stage==EStage::Home||(Stage==EStage::Move&&bCarry)){GaugeName=TEXT("Seen");Gauge=FMath::Max3(Seen,Neighbors[0].bTold?0:Neighbors[0].Seen,Neighbors[1].bTold?0:Neighbors[1].Seen);}
    else if(Stage!=EStage::Fight&&Stage!=EStage::Search)Gauge=0;
    Dark=FMath::FInterpConstantTo(Dark,CardLeft>2.4f&&Stage!=EStage::Fight&&Stage!=EStage::Move&&Stage!=EStage::Night?1:Fade,Dt,.8f);
    if(ShotAt>0&&In>ShotAt){ShotAt=-1;Shot(StageName[int32(Stage)]);}
}
