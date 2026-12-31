#include "LastPenny.h"
#include "Townsfolk.h"
#include "LakeRegion.h"
#include "LakeStoryMotion.inl"
#include "LakeStory.h"
#include "Townsfolk.h"
#include "Camera/CameraComponent.h"
#include "Components/DynamicMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Misc/CommandLine.h"

namespace
{
    // Town metres: along the shore, then inland.
    const FVector2D Mooring(-21,-19.5f),SkiffAt(-26.6f,-18.2f),SkiffFrom(-25.6f,-15.2f),Meets(-19.2f,-6.7f),
        PedaiahAt(-20.0f,-9.9f),HananAt(-17.3f,-8.8f),EleazarAt(-21.6f,-9.1f),GuardsAt[2]={{-18.5f,-10.6f},{-21.2f,-10.9f}},Shouts(-20.8f,-10.6f),Flight(-58,-6.4f),
        Stands(-19.0f,-6.9f),Steward(-20.2f,-10.0f),Beside[2]={{-21.9f,-9.5f},{-18.9f,-11.0f}},Mother(-17.2f,-9.9f),Child(-16.5f,-9.4f),Father(-14.9f,-8.2f),Lane(-11,9),
        TableAt(-25.9f,14.9f),Street(-20.9f,20.6f);
    // The way they tow the boat: out from the shore, then west.
    const FVector2D Course[]={{-22,-60},{-34,-120},{-75,-185},{-150,-240},{-260,-290}};
    const TCHAR* StageName[]={TEXT("Wait"),TEXT("Harbor"),TEXT("Beaten"),TEXT("Knife"),TEXT("Cut"),TEXT("Brawl"),TEXT("Skiff"),TEXT("Row"),TEXT("Save"),TEXT("Shore"),TEXT("Led"),TEXT("Meal"),TEXT("Done")};
    constexpr float Seaward=61,Line=1010,HisTime=30,Stool=43;      // the last: how far a man comes down to sit
    const FLakeMood Afternoon=LakeMood(-26,-32,7.5f,0,2,.5f,0,0,.07f,0),Late=LakeMood(-11,-14,6.5f,0,1.9f,.35f,0,0,.06f,0),Night=LakeMood(24,12,6,0,.9f,-.9f,0,0,.05f,0),Morning=LakeMood(-17,190,7.5f,0,2,.45f,0,0,.05f,0);
    bool Given(const TCHAR* Name){return FParse::Param(FCommandLine::Get(),Name);}
    FString Plan(const TCHAR* Name,const TCHAR* Usual){FString V=Usual;FParse::Value(FCommandLine::Get(),Name,V);return V;}
    float Slide(float A,float B,float X){return FMath::SmoothStep(A,B,X);}
}

// ---- making the scene ----
void ALastPenny::BeginPlay()
{
    Super::BeginPlay();
    if(!SetUp()){Destroy();return;}
    Paths.Build(GetWorld(),*this,FVector2D(-72,-19),FVector2D(46,62));
    MakeWater();
    const auto Afloat=[this](FLakeHull& B,const TCHAR* Name,FVector2D At,float Size)
    {
        USceneComponent* R=NewObject<USceneComponent>(this);R->SetMobility(EComponentMobility::Movable);R->SetupAttachment(RootComponent);R->RegisterComponent();
        B.Root=R;B.Pos=FVector(Town(At),0);B.Head=Seaward;B.Size=Size;Piece(Name,R,FTransform::Identity);
    };
    Afloat(Skiff,TEXT("Skiff"),SkiffAt,.62f);Afloat(Ours,TEXT("BoatMoored"),Mooring,1);Afloat(Tow,TEXT("Skiff"),Mooring,.62f);
    Tow.Pos=Ours.Pos+Ours.Way()*Line;LastHead=Seaward;
    for(FLakeHull* B:{&Skiff,&Tow})for(int32 I=0;I<2;++I)Oars.Add(Piece(TEXT("Oar"),B->Root.Get(),FTransform::Identity));
    Rope=Piece(TEXT("TowLine"),RootComponent,FTransform::Identity);
    Nets=Piece(TEXT("NetHeap"),Ours.Root.Get(),FTransform(FRotator(0,8,0),FVector(90,0,-13),FVector(.8f,.95f,1.25f)));
    Armful=Piece(TEXT("NetArmful"),RootComponent,FTransform::Identity);Armful->SetVisibility(false);
    Piece(TEXT("SternLocker"),Ours.Root.Get(),FTransform(FVector(-326,0,66)));Board=Piece(TEXT("SternBoard"),Ours.Root.Get(),FTransform(FVector(-326,0,68)));
    Purse=Piece(TEXT("Purse"),Ours.Root.Get(),FTransform(FRotator(0,30,0),FVector(-306,5,42),FVector(1.35f)));Purse->SetVisibility(false);

    Hanan.Make(GetWorld(),TEXT("Salter"),nullptr,false,{TEXT("Run"),TEXT("Sit")});Eleazar.Make(GetWorld(),TEXT("Clerk"),nullptr,false,{TEXT("Run"),TEXT("Punch"),TEXT("Hit"),TEXT("Sit")});
    Pedaiah.Make(GetWorld(),TEXT("Cook"),TEXT("Pedaiah"));Miriam.Make(GetWorld(),TEXT("Miriam"),nullptr,false,{TEXT("Sit")});
    Sister.Make(GetWorld(),TEXT("Miriam"),TEXT("Tamar"),false,{TEXT("Run")});if(Sister.Actor.IsValid())Sister.Actor->SetActorScale3D(FVector(.68f));
    Rower.Make(GetWorld(),TEXT("Cook"),TEXT("Neighbor"),false,{TEXT("Sit")});
    Guards[0].Make(GetWorld(),TEXT("Salter"),TEXT("Soldier"),true,{TEXT("Run"),TEXT("Punch"),TEXT("Hit"),TEXT("Fall")});
    Guards[1].Make(GetWorld(),TEXT("Clerk"),TEXT("Soldier"),true,{TEXT("Run"),TEXT("Punch"),TEXT("Hit")});
    Miriam.Hide(true);Sister.Hide(true);
    Rolled=Pedaiah.Wear(TEXT("RecordRolled"),TEXT("hand_l"),{0,6,-7});Sheath=Eleazar.Wear(TEXT("Knife"),TEXT("pelvis"),{-15,9,6});Blade=Eleazar.Wear(TEXT("Knife"),TEXT("hand_r"),{0,8,-9});
    if(Sheath)Sheath->SetRelativeRotation(FRotator(-70,60,0));
    if(Blade){Blade->SetWorldRotation(FRotator(12,90,0));Blade->SetVisibility(false);}

    USceneComponent* Sight=Me->GetEye();
    Record=Piece(TEXT("Record"),Sight,FTransform(FRotator(0,180,0),FVector(46,-5,-3)));Coins=Piece(TEXT("Purse"),Sight,FTransform(FRotator(0,40,0),FVector(52,11,-25)));
    Paddle=Piece(TEXT("Oar"),Sight,FTransform(FRotator(62,-18,0),FVector(48,26,-34),FVector(.40f)));
    for(UStaticMeshComponent* C:{Record.Get(),Coins.Get(),Paddle.Get()}){C->SetVisibility(false);C->SetCastShadow(false);}

    const FVector Center(Town(Meets),0);
    const auto Put=[&](FLakePerson& P,FVector2D At){const FVector F=Spot(At);P.Stand(F,(Center-F).Rotation().Yaw);};
    Put(Hanan,HananAt);Put(Eleazar,EleazarAt);Put(Pedaiah,PedaiahAt);Put(Guards[0],GuardsAt[0]);Put(Guards[1],GuardsAt[1]);
    if(bAuto)Story->Pace=bPictures?2.6f:9;
    // A capture ends the previous chapter before noon. A successful rescue
    // instead includes the next morning's conversation with the soldier.
    Place(FVector2D(-11,-5),Center+FVector(0,0,120));
    Now=Want=Afternoon;Ease=.5f;
    Card=Story->Is(TEXT("ezra_alive"))?TEXT("That afternoon"):TEXT("The following afternoon");CardLeft=2.4f;
    Folk=GetWorld()->SpawnActor<ATownsfolk>();for(const TCHAR* Name:{TEXT("S1 Hanan"),TEXT("S1 Miriam"),TEXT("S1 Eleazar"),TEXT("S1 Tamar"),TEXT("W1 Pedaiah")})Folk->Gone.Add(Name);
    if(!Folk->Open(*this)){Folk->Destroy();Folk=nullptr;}else{Folk->Clear(Meets,11);Folk->Jump(15);}
    Enter(EStage::Wait);
}

// ---- the order of things ----
void ALastPenny::Enter(EStage To)
{
    Report(StageName[int32(Stage)]);
    Stage=To;In=0;bDone=bSet=false;Meter=0;Bar=-1;Prompt.Reset();ShotAt=2;Phase=0;After=0;
    switch(To)
    {
    case EStage::Wait:Goal=TEXT("Avtalion's men are at the harbor with your father. Go down to the family's boat when you are ready");break;
    case EStage::Harbor:Goal=TEXT("Stand with your father");ShotAt=3;break;
    case EStage::Beaten:Goal.Reset();ShotAt=1.6f;break;
    case EStage::Knife:Goal=TEXT("Eleazar's hand goes to the knife in his belt");bLeaves=true;ShotAt=.6f;break;
    case EStage::Cut:Goal.Reset();ShotAt=-1;break;
    case EStage::Brawl:Goal=TEXT("Fight beside your brother");GaugeName=TEXT("Strength");Gauge=1;His=3;Phase=1;Beat=1.4f;ShotAt=3;Paddle->SetVisibility(true);if(Blade)Blade->SetVisibility(true);if(Sheath)Sheath->SetVisibility(false);break;
    case EStage::Skiff:
        Goal=TEXT("They are towing the boat away. Take the skiff and go after it");Gauge=0;Paddle->SetVisibility(false);ShotAt=3;
        if(Story->Is(TEXT("joined_eleazar"))||Story->Text(TEXT("m3_stance"))==TEXT("resist")){Card=TEXT("You are wanted in Capernaum.");CardLeft=4;Story->Wanted.FindOrAdd(TEXT("antipas"))++;}
        break;
    case EStage::Row:Goal=TEXT("Row after the boat");ShotAt=9;break;
    case EStage::Save:Goal=TEXT("You can't hold her. Save one thing: your grandfather's nets, or what is hidden under the stern board");Left=HisTime;ShotAt=3.4f;break;
    case EStage::Shore:Goal.Reset();ShotAt=5;break;
    case EStage::Led:Goal.Reset();ShotAt=5;break;
    case EStage::Meal:Goal.Reset();ShotAt=6;break;
    case EStage::Done:Goal.Reset();ShotAt=-1;break;
    }
    UE_LOG(LogTemp,Display,TEXT("NIGHT enters %s"),StageName[int32(To)]);
}
bool ALastPenny::Marked() const {return Story->Is(TEXT("eleazar_marked"));}
void ALastPenny::Shows(UStaticMeshComponent* What,float Seconds)
{
    if(Shown)Shown->SetVisibility(false);
    Shown=What;ShowLeft=Seconds;Shown->SetVisibility(true);
}
void ALastPenny::Give(const FString& Which)
{
    // Back to the shore with what he saved, or with nothing.
    Saved=Which;UE_LOG(LogTemp,Display,TEXT("NIGHT saved from the boat: %s"),Which.IsEmpty()?TEXT("nothing"):*Which);
}
FVector ALastPenny::Reach(int32 What) const {return Ours.At().TransformPosition(What?FVector(-305,0,62):FVector(90,0,8));}
void ALastPenny::Sit(FLakePerson& P,FVector2D At,FVector2D Looks)
{
    const FVector F=Spot(At);P.Doing=NAME_None;P.Act(TEXT("Sit"));P.Stand(F-FVector(0,0,Stool),(FVector(Town(Looks),0)-FVector(F.X,F.Y,0)).Rotation().Yaw);
}
void ALastPenny::Supper()
{
    // That night, in the family's room: the four of them, and her empty place.
    bSet=true;Now=Want=Night;if(Folk){Folk->Destroy();Folk=nullptr;}
    for(FLakePerson* P:{&Pedaiah,&Sister,&Rower,&Guards[0],&Guards[1]})P->Hide(true);
    for(FLakePerson* P:{&Hanan,&Eleazar,&Miriam})P->Hide(false);
    if(Blade)Blade->SetVisibility(false);if(Sheath)Sheath->SetVisibility(false);
    const FVector T=Spot(TableAt);const float Along=(FVector(Town(1,0)-Town(0,0),0)).Rotation().Yaw;
    Table=Piece(TEXT("Supper"),RootComponent,FTransform(FRotator(0,Along,0),T));
    const FVector2D HananSits=TableAt+FVector2D(1.40f,0),EleazarSits=TableAt-FVector2D(1.40f,0),MiriamSits=TableAt+FVector2D(-.38f,1.0f),HerPlace=TableAt+FVector2D(.40f,1.0f),MySeat=TableAt-FVector2D(0,.92f);
    for(const FVector2D& P:{HananSits,EleazarSits,MiriamSits,HerPlace,MySeat})House.Add(Piece(TEXT("Stool"),RootComponent,FTransform(FRotator(0,Along+(FMath::Abs(P.X-TableAt.X)>1?90:0),0),Spot(P))));
    Sit(Hanan,HananSits,TableAt);Sit(Eleazar,EleazarSits,TableAt);Sit(Miriam,MiriamSits,MiriamSits-FVector2D(0,1));
    // Cloaks over their knees against the cold.
    for(const TCHAR* Name:{TEXT("LapWool"),TEXT("LapWool"),TEXT("LapBlue")})Laps.Add(Piece(Name,RootComponent,FTransform::Identity));
    House.Append(Laps);
    for(const FVector& P:{FVector(62,0,36.5f),FVector(-62,3,36.5f),FVector(-40,-25,36.5f),FVector(3,28,36.5f)})House.Add(Piece(TEXT("BowlFull"),Table,FTransform(FRotator(0,P.X,0),P)));
    HerBowl=Piece(TEXT("BowlFull"),Table,FTransform(FVector(-14,-24,36.5f)));Bowl=BowlTo=0;
    Lamp=NewObject<UPointLightComponent>(this);Lamp->SetMobility(EComponentMobility::Movable);Lamp->SetupAttachment(Table);Lamp->SetRelativeLocation({6,0,66});
    Lamp->SetIntensityUnits(ELightUnits::Candelas);Lamp->SetIntensity(9);Lamp->SetAttenuationRadius(1100);Lamp->SetSourceRadius(3);Lamp->SetLightColor(FColor(255,158,82));Lamp->RegisterComponent();
    Flame=Card3(TEXT("M_Glow"),20,Table,{5,0,55});
    bAboard=false;Me->bSeated=true;Me->SetActorEnableCollision(false);Me->GetCharacterMovement()->SetMovementMode(MOVE_None);
    Me->SetActorLocation(Spot(MySeat)+FVector(0,0,88-Stool));Look(T+FVector(0,0,78));
    Story->Go();Story->bOver=false;
}

void ALastPenny::Play(const FHands& H,float Dt)
{
    Prompt.Reset();Bar=-1;
    const FVector Here=Me->GetActorLocation();
    const bool bPicked=Story->Picked!=Was;Was=Story->Picked;
    const auto Said=[&](const TCHAR* Part){return bPicked&&Was.Contains(Part);};
    switch(Stage)
    {
    case EStage::Wait:
        if(Near(FVector(Town(Meets),0),520)&&In>1.5f)
        {
            Prompt=TEXT("E   Stand beside Hanan");
            if(H.bUse)
            {
                if(!Story->Begin(TEXT("m3_harbor"),{TEXT("Stop, stop! He's a boy"),TEXT("My arm! He cut me"),TEXT("Run! Run!"),TEXT("My son! Don't lose your life")})){Destroy();return;}
                Enter(EStage::Harbor);
            }
        }
        break;
    case EStage::Harbor:
        if(Said(TEXT("Show me where"))){Shows(Record,7/Story->Pace+1.5f);ShotAt=In+1.6f;}
        if(Said(TEXT("Whose mark")))Shows(Record,5/Story->Pace+1.5f);
        if(Said(TEXT("everything we have"))){Shows(Coins,6/Story->Pace+1);ShotAt=In+1.2f;}
        if(Said(TEXT("Get your hands off")))bRush=true;
        if(Story->Holding(TEXT("Stop, stop! He's a boy")))Enter(EStage::Beaten);
        else if(Story->Choices.Num()&&Story->Choices[0].Contains(TEXT("Eleazar, no")))Enter(EStage::Knife);
        break;
    case EStage::Beaten:
        // Two blows, and he is on the ground.
        if(Phase==0){Me->bSeated=true;if(FVector::Dist2D(Guards[0].Feet(),Here)<150||In>5){Phase=1;After=0;Guards[0].Act(TEXT("Idle"));Guards[0].Act(TEXT("Punch"),false);}}
        else if(Phase==1&&(After+=Dt)>.42f){Phase=2;After=0;Dark=.95f;Falls=1;UE_LOG(LogTemp,Display,TEXT("NIGHT beaten down"));}
        else if(Phase==2&&(After+=Dt)>1.3f){Phase=3;After=0;Dark=.85f;Guards[0].Act(TEXT("Idle"));Guards[0].Act(TEXT("Punch"),false);}
        else if(Phase==3&&(After+=Dt)>1.4f){Phase=4;Story->Go();}
        if(Phase==4&&Story->Choices.Num()){bRush=false;Enter(EStage::Knife);}
        break;
    case EStage::Knife:
        Falls=0;if(Fallen<.05f)Me->bSeated=false;
        if(Story->Holding(TEXT("My arm! He cut me")))Enter(EStage::Cut);
        else if(Story->Holding(TEXT("Run! Run!")))Enter(EStage::Brawl);
        else if(Story->Holding(TEXT("My son! Don't lose your life")))Enter(EStage::Skiff);
        break;
    case EStage::Cut:
        if(Story->Holding(TEXT("My son! Don't lose your life")))Enter(EStage::Skiff);
        break;
    case EStage::Brawl:
        if(!bDone)
        {
            float Gap;bool bFacing;const bool bStrikes=Strikes(H,Guards[0].Feet(),Gap,bFacing,Dt);
            Blows(Guards[0],H,bStrikes,Gap,bFacing,Dt);
            if(His<=0){bDone=true;Guards[0].Act(TEXT("Fall"),false);UE_LOG(LogTemp,Display,TEXT("NIGHT he goes down"));}
            else if(Gauge<=.02f){bDone=bFloored=true;Falls=1;Me->bSeated=true;UE_LOG(LogTemp,Display,TEXT("NIGHT the player goes down"));}
            else if(In>60)bDone=true;
            if(bDone){After=0;Bar=-1;Prompt.Reset();Goal.Reset();Paddle->SetVisibility(false);Gauge=0;}
        }
        else if((After+=Dt)>1.2f&&Story->Holding(TEXT("Run! Run!"))){Story->Go();bFlees=true;}
        if(Story->Holding(TEXT("My son! Don't lose your life")))Enter(EStage::Skiff);
        break;
    case EStage::Skiff:
        Falls=0;if(Fallen<.05f)Me->bSeated=false;
        if(Phase==1||FVector::Dist2D(Here,Skiff.Pos)<340)
        {
            Prompt=TEXT("E   Take the skiff");
            if(Phase==1||H.bUse)
            {
                Phase=1;Prompt.Reset();Fade=1;
                Me->ConsumeMovementInputVector();Me->GetCharacterMovement()->StopMovementImmediately();
                if(Dark<.999f)break;
                bAboard=true;Me->bSeated=true;Me->SetActorEnableCollision(false);Me->GetCharacterMovement()->SetMovementMode(MOVE_None);LastHead=Skiff.Head;
                if(AController* C=Me->GetController())C->SetControlRotation(FRotator(-5,Skiff.Head,0));
                // By the time he has pushed off they are well out.
                for(int32 I=0;I<400&&FVector::Dist2D(Skiff.Pos,Ours.Pos)<4800;++I)Haul(190,.25f);
                Story->Go();Enter(EStage::Row);
            }
        }
        else if(In>100){Hint=TEXT("The boat is gone. You saved nothing");HintLeft=5;Give(TEXT(""));Enter(EStage::Shore);}
        break;
    case EStage::Row:
        {
            const float Far=FVector::Dist2D(Skiff.Pos,Ours.Pos)/100;
            Goal=FString::Printf(TEXT("Row after the boat. She is %d paces ahead"),FMath::RoundToInt(Far/.75f));
            if(bAuto&&int32(In/8)!=int32((In-Dt)/8))UE_LOG(LogTemp,Display,TEXT("NIGHT chase %.0f s: %.0f m behind, skiff %.0f,%.0f at %.0f cm/s heading %.0f, boat %.0f,%.0f at %.0f"),In,Far,Metres(Skiff.Pos).X,Metres(Skiff.Pos).Y,Skiff.Speed,Skiff.Head,Metres(Ours.Pos).X,Metres(Ours.Pos).Y,Tow.Speed);
            if(In<12)Prompt=TEXT("W   Pull     A D   Steer");
            const FVector Q=Ours.At().InverseTransformPosition(Skiff.Pos);
            if(FMath::Abs(Q.Y)<460&&FMath::Abs(Q.X+60)<430){Prompt=TEXT("E   Catch hold of her rail");if(H.bUse){Side=Q.Y>=0?1:-1;bHeld=true;Enter(EStage::Save);break;}}
            if(In>170||Leg>=UE_ARRAY_COUNT(Course)-1){Hint=TEXT("They are too far ahead. The boat is gone, and everything in her");HintLeft=6;Give(TEXT(""));Enter(EStage::Shore);}
        }
        break;
    case EStage::Save:
        if(!bDone)
        {
            // Whichever he looks at. There is time for one.
            GaugeName=TEXT("Time");Left-=Dt;Gauge=FMath::Max(.02f,Left/HisTime);
            const FVector Eyes=Me->GetEye()->GetComponentLocation(),Way=Me->GetControlRotation().Vector();
            float Best=.80f;int32 What=-1;for(int32 I=0;I<2;++I){const float D=FVector::DotProduct((Reach(I)-Eyes).GetSafeNormal(),Way);if(D>Best){Best=D;What=I;}}
            if(In>1.6f&&What>=0)
            {
                Prompt=What?TEXT("Hold E   Prise up the stern board"):TEXT("Hold E   Haul in the nets");
                if(H.bHold)Got[What]+=Dt/(What?6.5f:7.5f);Bar=Got[What];BarLow=BarHigh=0;Lunge=H.bHold?What+1:0;
            }
            else{Lunge=0;Prompt=TEXT("Nets lie amidships. The stern board is behind you, toward her stern");}
            if(Got[0]>=1||Got[1]>=1||Left<=0)
            {
                bDone=true;After=0;Lunge=0;ShotAt=In+1.2f;Prompt.Reset();Bar=-1;Gauge=0;Goal.Reset();Give(Got[0]>=1?TEXT("nets"):Got[1]>=1?TEXT("savings"):TEXT(""));
                Hint=Saved.IsEmpty()?TEXT("They beat your hand off the rail with an oar. You saved nothing"):TEXT("They beat your hand off the rail with an oar. That is all you will save");HintLeft=4.5f;
                if(Saved==TEXT("savings"))Purse->AttachToComponent(RootComponent,FAttachmentTransformRules::KeepWorldTransform);
                Nets->SetVisibility(Saved!=TEXT("nets"));Armful->SetVisibility(Saved==TEXT("nets"));Armful->AttachToComponent(Skiff.Root.Get(),FAttachmentTransformRules::KeepWorldTransform);
            }
        }
        else if((After+=Dt)>1.4f){bHeld=false;if(After>6)Enter(EStage::Shore);}
        break;
    case EStage::Shore:
        if(In<2.4f){Fade=1;break;}
        if(!bSet)
        {
            // Back on the shore, with his mother and sister come down from the house.
            bSet=true;bAboard=bHeld=bFlees=false;Now=Want=Late;if(Folk)Folk->Jump(16.6f);Me->SetActorEnableCollision(true);Me->GetCharacterMovement()->SetMovementMode(MOVE_Walking);Me->bSeated=true;Fallen=Falls=0;
            Ours.Pos=Tow.Pos=FVector(Town(-300,-300),0);Skiff.Pos=FVector(Town(SkiffAt),0);Skiff.Head=Seaward+180;Skiff.Speed=Skiff.Spin=0;Rower.Hide(true);
            if(Purse)Purse->SetVisibility(Saved==TEXT("savings"));
            Armful->SetVisibility(false);
            if(Saved==TEXT("nets")){Nets->SetVisibility(true);Nets->AttachToComponent(RootComponent,FAttachmentTransformRules::KeepWorldTransform);Nets->SetWorldTransform(FTransform(FRotator(0,70,0),Spot(Stands+FVector2D(1.0f,-3.4f)),FVector(.95f)));}
            const FVector Eyes(Town(Stands),0);const auto Put=[&](FLakePerson& P,FVector2D At){const FVector F=Spot(At);P.Hide(false);P.Doing=NAME_None;P.Act(TEXT("Idle"));P.Bound=FVector2D(1e9,1e9);P.Stand(F,(Eyes-F).Rotation().Yaw);};
            Put(Hanan,Father);Put(Miriam,Mother);Put(Sister,Child);Put(Pedaiah,Steward);Put(Guards[0],Beside[0]);Put(Guards[1],Beside[1]);
            if(Marked())Eleazar.Hide(true);else Put(Eleazar,Father+FVector2D(-.3f,1.8f));
            if(Sheath)Sheath->SetVisibility(true);if(Blade)Blade->SetVisibility(false);
            Place(Stands,Spot(FVector2D(-18.6f,-11))+FVector(0,0,120));
            Story->Begin(Saved==TEXT("nets")?TEXT("m3_saved_nets"):Saved==TEXT("savings")?TEXT("m3_saved_savings"):TEXT("m3_tamar"),{TEXT("The boat covers part of it"),TEXT("You'll come for me?"),TEXT("We'll work it off")});
        }
        if(Story->Holding(TEXT("The boat covers part of it"))&&(After+=Dt)>1.6f){Story->Go();if(Purse)Purse->SetVisibility(false);}
        if(Story->Holding(TEXT("You'll come for me?")))
        {
            if(Phase==0){Phase=1;ShotAt=In+1.6f;}
            if(FVector::Dist2D(Sister.Feet(),Here)<100){Story->Go();ShotAt=In+1;}
        }
        if(Story->Holding(TEXT("We'll work it off")))Enter(EStage::Led);
        break;
    case EStage::Led:
        if(In>13)Fade=1;
        if(In>15.4f)Enter(EStage::Meal);
        break;
    case EStage::Meal:
        if(In<.8f){Fade=1;break;}
        if(!bSet){Fade=1;Supper();Story->Held.Reset();Card=TEXT("That night");CardLeft=3;Phase=0;break;}
        // She sets out a bowl for Tamar, then stops, and puts it back.
        if(Phase==0){BowlTo=In>4.2f&&In<8?1:0;if(In>10)Phase=1;}
        if(Said(TEXT("Put Tamar's bowl"))){BowlTo=1;Hint=TEXT("Your mother looks at the bowl for a long time. She leaves it there.");HintLeft=5;ShotAt=In+2;}
        if(Said(TEXT("Whatever it takes"))){Hint=TEXT("Your mother takes your hand.");HintLeft=4;}
        if(Said(TEXT("That's all I know"))){Hint=TEXT("Nobody answers. Your father nods.");HintLeft=4;}
        if(Phase==1&&Story->bOver&&(After+=Dt)>3)Enter(EStage::Done);
        break;
    case EStage::Done:
        if(!bSet)
        {
            bSet=true;Card=TEXT("To the Last Penny");CardLeft=6;
            const int32* Named=Story->Wanted.Find(TEXT("antipas"));
            UE_LOG(LogTemp,Display,TEXT("NIGHT finished: lines %d, clues %d, trust in Hanan %d, in Eleazar %d, in Miriam %d, stance %s, saved %s, Eleazar %s, joined %d, wanted %d, knew of the second bond %d, Ezra %s"),Story->Lines,Story->Journal.Num(),Story->Number(TEXT("trust_hanan")),
                Story->Number(TEXT("trust_eleazar")),Story->Number(TEXT("trust_miriam")),*Story->Text(TEXT("m3_stance")),Story->Text(TEXT("saved_from_boat")).IsEmpty()?TEXT("nothing"):*Story->Text(TEXT("saved_from_boat")),Marked()?TEXT("marked"):TEXT("unmarked"),
                Story->Is(TEXT("joined_eleazar")),Named?*Named:0,Story->Is(TEXT("m3_knew_paper")),Story->Is(TEXT("ezra_alive"))?TEXT("lives"):TEXT("taken"));
        }
        if(In<2.7f)Fade=1;
        else if(Phase==0)
        {
            // The world opens.
            for(FLakePerson* P:{&Hanan,&Eleazar,&Pedaiah,&Miriam,&Sister,&Rower,&Guards[0],&Guards[1]})if(P->Actor.IsValid())P->Actor->Destroy();
            Me->SetActorEnableCollision(true);Me->GetCharacterMovement()->SetMovementMode(MOVE_Walking);Me->bSeated=false;
            Place(Street,FVector(Town(-10,24),420));
            UE_LOG(LogTemp,Display,TEXT("NIGHT the world opens at %.1f,%.1f"),Metres(Me->GetActorLocation()).X,Metres(Me->GetActorLocation()).Y);
            ATownDay* Next=GetWorld()->SpawnActorDeferred<ATownDay>(ATownDay::StaticClass(),FTransform::Identity);
            Next->Story=Story;Next->bAfter=true;Next->FinishSpawning(FTransform::Identity);Destroy();return;
        }
        break;
    }
}

// ---- the people ----
FVector ALastPenny::Voice() const
{
    const FString& S=Story->Speaker;if(Story->Words.IsEmpty())return Me->GetActorLocation();
    if(S==TEXT("pedaiah"))return Pedaiah.Feet();if(S==TEXT("hanan"))return Hanan.Feet();if(S==TEXT("eleazar"))return Eleazar.Feet();if(S==TEXT("miriam"))return Miriam.Feet();
    if(S==TEXT("tamar"))return Sister.Feet();if(S==TEXT("soldier"))return Guards[1].Feet();
    return Me->GetActorLocation();
}
void ALastPenny::Listen(FLakePerson& P,float Dt)
{
    const FVector V=Voice();P.Face(FVector::Dist2D(V,P.Feet())<20?Me->GetActorLocation():V,Dt);
}
void ALastPenny::Crowd(float Dt)
{
    const FVector Here=Me->GetActorLocation();
    if((ShowLeft-=Dt)<=0&&Shown){Shown->SetVisibility(false);Shown=nullptr;}
    Bowl=FMath::FInterpTo(Bowl,BowlTo,Dt,2.6f);
    if(HerBowl)HerBowl->SetRelativeLocation(FMath::Lerp(FVector(-14,-24,36.5f),FVector(40,-25,36.5f),Bowl)+FVector(0,0,26*Bowl*(1-Bowl)));
    if(Lamp)Lamp->SetIntensity(9*(1+.07f*FMath::Sin(Clock*11.3f)+.05f*FMath::Sin(Clock*23.1f+1)));
    if(Flame)Flame->SetWorldRotation((Me->GetEye()->GetComponentLocation()-Flame->GetComponentLocation()).Rotation());
    if(Stage==EStage::Meal&&bSet&&In<3)
    {
        // Laid by where the knees are, as each one sits differently.
        const FLakePerson* Who[]={&Hanan,&Eleazar,&Miriam};
        for(int32 I=0;I<Laps.Num();++I)if(const USkeletalMeshComponent* B=Who[I]->Body.Get())
        {
            const FVector L=B->GetSocketLocation(TEXT("calf_l")),R=B->GetSocketLocation(TEXT("calf_r")),Hips=(B->GetSocketLocation(TEXT("thigh_l"))+B->GetSocketLocation(TEXT("thigh_r")))/2,Knees=(L+R)/2,Fore=Knees-Hips;
            Laps[I]->SetWorldTransform(FTransform(FRotator(0,Fore.Rotation().Yaw,0),FVector(Hips.X,Hips.Y,Knees.Z+14.5f-57),FVector((Fore.Size2D()+4)/47,FMath::Max(.9f,FVector::Dist2D(L,R)/34),1)));
            if(bAuto&&int32(In)!=int32(In-Dt))UE_LOG(LogTemp,Display,TEXT("NIGHT lap %d: hips %.0f above the floor, knees %.0f, %.0f forward, %.0f apart, left %.0f higher"),I,Hips.Z-Table->GetComponentLocation().Z,Knees.Z-Table->GetComponentLocation().Z,Fore.Size2D(),FVector::Dist2D(L,R),L.Z-R.Z);
        }
    }
    if(Rower.Shown())Rower.Stand(Tow.At().TransformPosition(FVector(22,0,-6-Stool+3)),Tow.Head+180);Rower.Act(TEXT("Sit"));

    if(Stage<=EStage::Knife)
    {
        for(FLakePerson* P:{&Hanan,&Pedaiah})Listen(*P,Dt);
        if(Stage==EStage::Knife)Eleazar.Face(Guards[1].Feet(),Dt);else Listen(Eleazar,Dt);
        if(Stage==EStage::Beaten&&Phase>=4)Hanan.Go(FVector(Town(Metres(Here)+FVector2D(1.1f,.3f)),0),260,Dt,40,true);
        for(int32 I=0;I<2;++I)
        {
            FLakePerson& G=Guards[I];
            if(bRush&&FVector::Dist2D(G.Feet(),Here)>135){if(Stage!=EStage::Beaten||Phase==0)G.Go(FVector(Here.X,Here.Y,0),330,Dt,130,true);}
            else if(bRush){if(G.Doing==TEXT("Run"))G.Act(TEXT("Idle"));G.Face(Here,Dt);}
            else if(Stage==EStage::Knife&&FVector::Dist2D(G.Feet(),FVector(Town(GuardsAt[I]),0))>60)G.Go(FVector(Town(GuardsAt[I]),0),140,Dt);
            else{if(G.Doing==TEXT("Walk"))G.Act(TEXT("Idle"));Listen(G,Dt);}
        }
    }
    if(Stage==EStage::Cut)
    {
        // He draws, and cuts one of them across the arm before his father can pull him back.
        FLakePerson& G=Guards[1];
        if(Phase==0){if(Blade)Blade->SetVisibility(true);if(Sheath)Sheath->SetVisibility(false);G.Face(Eleazar.Feet(),Dt);if(Eleazar.Go(G.Feet(),330,Dt,92,true)||In>4){Phase=1;After=0;Eleazar.Act(TEXT("Idle"));Eleazar.Act(TEXT("Punch"),false);ShotAt=In+.38f;}}
        else if(Phase==1&&(After+=Dt)>.40f){Phase=2;After=0;G.Act(TEXT("Idle"));G.Act(TEXT("Hit"),false);Story->Go();UE_LOG(LogTemp,Display,TEXT("NIGHT Eleazar cuts him"));}
        else if(Phase==2)
        {
            After+=Dt;Guards[0].Face(Eleazar.Feet(),Dt);
            if(Hanan.Go(Eleazar.Feet(),380,Dt,85,true)&&After>1.4f){Phase=3;bFlees=true;}
        }
    }
    if(Stage==EStage::Brawl&&!bFlees)
    {
        // The other one is Eleazar's.
        FLakePerson& G=Guards[1];
        if(Lunge==0){if(Eleazar.Go(G.Feet(),330,Dt,98,true)||In>3){Lunge=1;Tussle=0;}G.Face(Eleazar.Feet(),Dt);}
        else
        {
            Eleazar.Face(G.Feet(),Dt);G.Face(Eleazar.Feet(),Dt);const float Before=Tussle;Tussle+=Dt;const auto At=[&](float T){const float A=FMath::Fmod(Before,3.4f);return A<T&&A+Dt>=T;};
            const auto Move=[](FLakePerson& P,const TCHAR* M){P.Act(TEXT("Idle"));P.Act(M,false);};
            if(At(.2f))Move(Eleazar,TEXT("Punch"));if(At(.62f))Move(G,TEXT("Hit"));if(At(1.8f))Move(G,TEXT("Punch"));if(At(2.24f))Move(Eleazar,TEXT("Hit"));
        }
        if(FVector::Dist2D(Hanan.Feet(),Here)<260)Hanan.Go(Hanan.Feet()+(Hanan.Feet()-Here).GetSafeNormal2D()*200,200,Dt);else{Hanan.Act(TEXT("Idle"));Hanan.Face(Eleazar.Feet(),Dt);}
        Pedaiah.Face(Here,Dt);if(In<2.5f)Pedaiah.Go(FVector(Town(PedaiahAt+FVector2D(-5.4f,.9f)),0),190,Dt);else Pedaiah.Act(TEXT("Idle"));
    }
    if(bFlees&&Eleazar.Shown())
    {
        // Away along the shore, with one of them behind him.
        FLakePerson& G=Guards[1];
        if(Eleazar.Travel(*this,Paths,Flight,430,Dt,true))Eleazar.Hide(true);
        if(G.Travel(*this,Paths,Flight,300,Dt,true)||!Eleazar.Shown())G.Hide(true);
    }
    if(Stage>=EStage::Skiff&&Stage<=EStage::Save)
    {
        if(FVector::Dist2D(Hanan.Feet(),FVector(Town(Shouts),0))>70)Hanan.Go(FVector(Town(Shouts),0),240,Dt,14,true);else{Hanan.Act(TEXT("Idle"));Hanan.Face(Stage==EStage::Skiff?Ours.Pos:Skiff.Pos,Dt);}
        Pedaiah.Act(TEXT("Idle"));Pedaiah.Face(Ours.Pos,Dt);if(!bFlees)Eleazar.Face(Ours.Pos,Dt);
        for(FLakePerson& G:Guards)if(G.Doing==TEXT("Run")&&!bFlees)G.Act(TEXT("Idle"));
    }
    if(Stage==EStage::Shore&&bSet)
    {
        const bool bTurns=Story->Lines>0&&Story->Speaker==TEXT("pedaiah");
        Pedaiah.Face(bTurns&&Story->Words.Contains(TEXT("The girl"))?Sister.Feet():Voice()==Pedaiah.Feet()?Miriam.Feet():Voice(),Dt);
        for(FLakePerson& G:Guards)G.Face(Miriam.Feet(),Dt);
        if(Story->Speaker==TEXT("miriam")||Story->Speaker==TEXT("pedaiah"))Miriam.Face(Pedaiah.Feet(),Dt);else Miriam.Face(Here,Dt);
        // Once the law has been read out he cannot look at his wife.
        if(Story->Words.Contains(TEXT("Your husband signed it")))After=-100;
        if(After<-50)Hanan.Face(FVector(Town(-10,-60),0),Dt);else Listen(Hanan,Dt);
        if(Eleazar.Shown())Eleazar.Face(Pedaiah.Feet(),Dt);
        if(Phase==0)Sister.Face(Story->Speaker==TEXT("pedaiah")?Pedaiah.Feet():Here,Dt);
        else if(FVector::Dist2D(Sister.Feet(),Here)>84)Sister.Go(FVector(Here.X,Here.Y,0),330,Dt,82,true);
        else{Sister.Act(TEXT("Idle"));Sister.Face(Here,Dt);}
    }
    if(Stage==EStage::Led)
    {
        // They come for her, and walk her up toward his master's house.
        if(Phase==0)
        {
            bool bBoth=true;for(int32 I=0;I<2;++I){const FVector To=Sister.Feet()+FVector(Town(I?.75f:-.75f,-.15f)-Town(0,0),0);bBoth&=Guards[I].Go(To,210,Dt,30);}
            Sister.Face(Here,Dt);if((bBoth&&In>1.5f)||In>4)Phase=1;
        }
        else
        {
            Sister.Travel(*this,Paths,Lane,118,Dt);
            for(int32 I=0;I<2;++I){const FVector To=Sister.Feet()+FRotator(0,Sister.Yaw(),0).RotateVector(FVector(-12,I?62:-62,0));Guards[I].Go(To,150,Dt,8);}
            if(In>5.5f)Pedaiah.Travel(*this,Paths,Lane+FVector2D(.4f,-2),118,Dt);else Pedaiah.Face(Sister.Feet(),Dt);
        }
        if(In>3.2f&&In<6)Miriam.Go(Sister.Feet(),130,Dt,150);else{Miriam.Act(TEXT("Idle"));Miriam.Face(Sister.Feet(),Dt);}
        if(Eleazar.Shown())Eleazar.Face(Sister.Feet(),Dt);
    }
}

// ---- the water ----
void ALastPenny::Haul(float Pace,float Dt)
{
    Tow.Speed=FMath::FInterpTo(Tow.Speed,Pace,Dt,.9f);
    if(bLeaves)
    {
        const FVector To(Town(Course[Leg]),0);if(FVector::Dist2D(Tow.Pos,To)<900&&Leg<UE_ARRAY_COUNT(Course)-1)++Leg;
        const float Off=FMath::FindDeltaAngleDegrees(Tow.Head,(To-Tow.Pos).Rotation().Yaw);Tow.Spin=FMath::FInterpTo(Tow.Spin,FMath::Clamp(Off*.6f,-13.f,13.f),Dt,1.5f);Tow.Head+=Tow.Spin*Dt;
    }
    Tow.Pos+=Tow.Way()*Tow.Speed*Dt;
    FVector Lead=Tow.Pos-Ours.Pos;Lead.Z=0;const float Slack=Lead.Size();
    if(Slack>Line){Ours.Pos=Tow.Pos-Lead/Slack*Line;const float Turn=FMath::FindDeltaAngleDegrees(Ours.Head,Lead.Rotation().Yaw);Ours.Spin=Turn*.5f;Ours.Head+=Turn*FMath::Min(1.f,.6f*Dt);}
}
void ALastPenny::Sail(const FHands& H,float Dt)
{
    if(Stage>=EStage::Shore&&bSet){Float(Skiff,Dt);Ours.Root->SetVisibility(false,true);Tow.Root->SetVisibility(false,true);Rope->SetVisibility(false);return;}
    // They pull away while the family stands on the shore, and tire.
    const float Far=FVector::Dist2D(Skiff.Pos,Ours.Pos);
    Haul(!bLeaves?0:bHeld?38:Stage==EStage::Save?330:Stage==EStage::Row?112:FMath::GetMappedRangeValueClamped(FVector2D(4500,8000),FVector2D(190,20),Far),Dt);
    TowStroke+=Dt*2.6f*FMath::Clamp(Tow.Speed/110,0.f,1.6f);for(int32 I=0;I<2;++I)Oar(Oars[2+I],Tow,I?1:-1,FMath::Clamp(Tow.Speed/90,0.f,1.f),TowStroke);

    const bool bRows=bAboard&&Stage==EStage::Row;
    Pull=bRows?H.Pull:0;const float Turn=bRows?H.Turn:0;
    if(bHeld)
    {
        const FVector To=Ours.Pos-Ours.Way()*105+FRotator(0,Ours.Head+90,0).Vector()*Side*207;
        Skiff.Pos=FMath::VInterpTo(Skiff.Pos,To,Dt,2.4f);Skiff.Head+=FMath::FindDeltaAngleDegrees(Skiff.Head,Ours.Head)*FMath::Min(1.f,2.2f*Dt);Skiff.Speed=Ours.Speed;Skiff.Spin=0;
    }
    else
    {
        Skiff.Speed+=(Pull*126-Skiff.Speed*.42f)*Dt;if(!bRows)Skiff.Speed*=FMath::Exp(-.5f*Dt);
        Skiff.Spin=FMath::FInterpTo(Skiff.Spin,Turn*27,Dt,2.4f);Skiff.Head+=Skiff.Spin*Dt;
        if(bAboard)
        {
            FVector To=Skiff.Pos+Skiff.Way()*Skiff.Speed*Dt;const FVector Bow=To+Skiff.Way()*(Skiff.Speed>=0?270:-270);
            FHitResult Hit;FCollisionQueryParams Skip;Skip.AddIgnoredActor(Me);
            if(GetWorld()->LineTraceSingleByChannel(Hit,Bow+FVector(0,0,220),Bow-FVector(0,0,900),ECC_Pawn,Skip)&&Hit.ImpactPoint.Z>-32)Skiff.Speed*=-.25f;
            else
            {
                // Boats do not pass through each other.
                for(const FLakeHull* B:{&Ours,&Tow})
                {
                    FVector Q=FRotator(0,B->Head,0).UnrotateVector(To-B->Pos);const float Wide=207*(B==&Ours?1:.72f);
                    if(FMath::Abs(Q.X)<640*B->Size&&FMath::Abs(Q.Y)<Wide){Q.Y=Q.Y>=0?Wide:-Wide;const FVector Out3=B->Pos+FRotator(0,B->Head,0).RotateVector(Q);To=FMath::Lerp(To,FVector(Out3.X,Out3.Y,To.Z),FMath::Min(1.f,5*Dt));Skiff.Speed*=FMath::Exp(-1.5f*Dt);}
                }
                Skiff.Pos=To;
            }
        }
    }
    const float Power=FMath::Clamp(FMath::Abs(Pull)+FMath::Abs(Turn)*.5f,0.f,1.f);Stroke+=Dt*(Pull<0?-3.2f:3.2f)*Power;
    for(int32 I=0;I<2;++I){Oar(Oars[I],Skiff,I?1:-1,Power,Stroke);if(Stage==EStage::Save)Oars[I]->SetRelativeLocationAndRotation(FVector(10,(I?1:-1)*38,42),FRotator(0,2,0));}
    for(FLakeHull* B:{&Skiff,&Ours,&Tow})Float(*B,Dt);
    const FVector A=Tow.At().TransformPosition(FVector(-262,0,78)),B=Ours.At().TransformPosition(FVector(425,0,104)),Run=B-A;
    Rope->SetWorldLocationAndRotation(A,Run.Rotation());Rope->SetWorldScale3D(FVector(Run.Size()/100,1,1));

    // What he is hauling at.
    if(Stage==EStage::Save&&Saved!=TEXT("nets"))
    {
        // The heap goes down as an armful of it comes over the rail.
        const float G=FMath::Clamp(Got[0],0.f,1.f);const FVector From=Ours.At().TransformPosition(FVector(90,0,24)),To=Skiff.At().TransformPosition(FVector(88,0,30));
        Armful->SetVisibility(!bDone&&G>.05f);Armful->SetWorldLocationAndRotation(FMath::Lerp(From,To,Slide(.2f,1,G))+FVector(0,0,88*Slide(.05f,.4f,G)*(1-Slide(.68f,1,G))),FRotator(0,Skiff.Head,0));
        Nets->SetRelativeScale3D(FVector(.8f-.25f*G,.95f-.35f*G,1.25f-.9f*G));
        const float P=FMath::Clamp(Got[1],0.f,1.f);Board->SetRelativeRotation(FRotator(FMath::Max(0.f,P*96-12+(Lunge==2?2.5f*FMath::Sin(Clock*17):0)),0,0));if(P>.45f)Purse->SetVisibility(true);
    }
}
void ALastPenny::Seat(float Dt)
{
    AController* C=Me->GetController();if(!C)return;
    Fallen=FMath::FInterpConstantTo(Fallen,Falls,Dt,Falls>Fallen?2.6f:.8f);const float Low=Slide(0,1,Fallen);
    if(Low>0||Me->GetEye()->GetRelativeLocation().Z<71.9f)
    {
        Me->GetEye()->SetRelativeLocation(FVector(0,0,72-128*Low));FRotator R=C->GetControlRotation();R.Roll=32*Low;C->SetControlRotation(R);
    }
    if(!bAboard)return;
    const float Turned=FMath::FindDeltaAngleDegrees(LastHead,Skiff.Head);LastHead=Skiff.Head;
    // He sits to row, and stands to reach across.
    static const FVector Bench(-95,0,32);const FVector Up(-8,14*Side,72);
    Swing=FMath::FInterpConstantTo(Swing,Stage==EStage::Save&&bHeld?1:0,Dt,1.1f);
    FVector At=Skiff.At().TransformPosition(FMath::Lerp(Bench,Up,Slide(0,1,Swing)));
    if(Lunge>0&&Stage==EStage::Save)At+=(Reach(Lunge-1)-At).GetSafeNormal2D()*(26+5*FMath::Sin(Clock*5));
    Me->SetActorLocation(FMath::VInterpTo(Me->GetActorLocation(),At,Dt,In<.1f?1000:14));
    FRotator R=C->GetControlRotation();R.Yaw+=Turned;const float A=FMath::DegreesToRadians(R.Yaw-Skiff.Head);R.Roll=.45f*(Skiff.Roll*FMath::Cos(A)-Skiff.Pitch*FMath::Sin(A));C->SetControlRotation(R);
}

// ---- the test's own player ----
ALastPenny::FHands ALastPenny::Auto(float Dt)
{
    FHands H;AController* C=Me->GetController();if(!C)return H;
    const FVector Here=Me->GetActorLocation();
    static const FString Stance=Plan(TEXT("LakeStance="),TEXT("argue")),Knife=Plan(TEXT("LakeKnife="),TEXT("stop")),Save=Plan(TEXT("LakeSave="),TEXT("nets")),Answer=Plan(TEXT("LakeAnswer="),TEXT("hanan"));
    const bool bBeat=int32(In*5)!=int32((In-Dt)*5);
    if(Story->Choices.Num()&&bBeat&&int32(In*5)%(bPictures?8:2)==0)
    {
        const TMap<FString,const TCHAR*> Says={{TEXT("argue"),TEXT("How is he supposed")},{TEXT("pay"),TEXT("everything we have")},{TEXT("plead"),TEXT("end of the season")},{TEXT("resist"),TEXT("Get your hands off")},
            {TEXT("stop"),TEXT("Eleazar, no")},{TEXT("later"),TEXT("Not with soldiers watching")},{TEXT("silent"),TEXT("Say nothing.")},{TEXT("join"),TEXT("Do it.")},
            {TEXT("hanan"),TEXT("like Abba says")},{TEXT("miriam"),TEXT("Whatever it takes")},{TEXT("eleazar"),TEXT("We take her back")},{TEXT("promise"),TEXT("That's all I know")}};
        H.Pick=0;const bool bKnife=Story->Choices[0].Contains(TEXT("Eleazar, no"));
        for(int32 I=0;I<Story->Choices.Num();++I)for(const FString& P:{Stance,Knife,Answer})
            if(Says.Contains(P)&&Story->Choices[I].Contains(Says[P])&&(P!=TEXT("silent")||bKnife))H.Pick=I;
    }
    const auto Steer=[&](const FVector& To){return FMath::Clamp(FMath::FindDeltaAngleDegrees(Skiff.Head,(To-Skiff.Pos).Rotation().Yaw)/9,-1.f,1.f);};
    switch(Stage)
    {
    case EStage::Wait:if(In>1.5f)Drive(Meets);Gaze=Pedaiah.Feet()+FVector(0,0,145);H.bUse=In>3&&bBeat;break;
    case EStage::Harbor:case EStage::Knife:case EStage::Cut:Gaze=(Stage==EStage::Harbor?(FVector::Dist2D(Voice(),Here)<50?Pedaiah.Feet():Voice()):Eleazar.Feet())+FVector(0,0,Story->Speaker==TEXT("player")?145:145);break;
    case EStage::Beaten:Gaze=(Phase<4?Guards[0]:Hanan).Feet()+FVector(0,0,150);break;
    case EStage::Brawl:
        {
            const FVector B=Guards[0].Feet();Gaze=B+FVector(0,0,125);if(FVector::Dist2D(Here,B)>265)Me->AddMovementInput((B-Here).GetSafeNormal2D());
            if(!Given(TEXT("LakeLose"))){H.bGuard=Phase==2;H.bStrike=Phase==3&&bBeat;}
        }
        break;
    case EStage::Skiff:if(Fallen<.05f&&Save!=TEXT("late")){Drive(SkiffFrom);H.bUse=bBeat;}break;
    case EStage::Row:
        {
            const FVector To=Ours.Pos-Ours.Way()*60+FRotator(0,Ours.Head+90,0).Vector()*330;const bool bClose=FVector::Dist2D(To,Skiff.Pos)<420;
            H.Pull=Save==TEXT("slow")?(In<20?1:0):bClose?.45f:1;H.Turn=bClose?FMath::Clamp(FMath::FindDeltaAngleDegrees(Skiff.Head,Ours.Head)/9,-1.f,1.f):Steer(To);H.bUse=bBeat;
            Gaze=Ours.Pos+FVector(0,0,60);if(In<6)Gaze=In<3?Skiff.At().TransformPosition(FVector(600,0,60)):Hanan.Feet()+FVector(0,0,120);
        }
        break;
    case EStage::Save:Gaze=bDone&&After>1.6f?Tow.Pos+FVector(0,0,80):bDone&&Saved==TEXT("nets")?Skiff.At().TransformPosition(FVector(88,0,30)):Reach(Save==TEXT("savings")?1:0);H.bHold=In>2&&Save!=TEXT("none");break;
    case EStage::Shore:Gaze=Phase?Sister.Feet()+FVector(0,0,95):FVector::Dist2D(Voice(),Here)<50?(FVector(Town(-18.6f,-11),Here.Z+20)):Voice()+FVector(0,0,135);break;
    case EStage::Led:Gaze=Sister.Feet()+FVector(0,0,100);break;
    case EStage::Meal:if(bSet)Gaze=(In<9||Story->Speaker.IsEmpty()||Story->Speaker==TEXT("player")?Table->GetComponentLocation()+FVector(0,0,70):Voice()+FVector(0,0,120));break;
    default:break;
    }
    if(Stage!=EStage::Done||In<4)
    {
        const FVector From=Me->GetEye()->GetComponentLocation();
        if(!Gaze.IsZero()){FRotator To=(Gaze-From).Rotation();To.Pitch=FMath::Clamp(To.Pitch,-52.f,40.f);C->SetControlRotation(FMath::RInterpTo(C->GetControlRotation(),To,Dt,5));}
    }
    if(In>260){UE_LOG(LogTemp,Error,TEXT("NIGHT stuck in %s at %.1f,%.1f z %.0f waiting for '%s'"),StageName[int32(Stage)],Metres(Here).X,Metres(Here).Y,Here.Z,*Story->Held);FPlatformMisc::RequestExit(false);In=-1e6;}
    return H;
}
void ALastPenny::Tick(float Dt)
{
    Super::Tick(Dt);
    if(!Me)return;
    Dt=FMath::Min(Dt,.1f);Clock+=Dt;In+=Dt;CardLeft-=Dt;HintLeft-=Dt;
    Timing();Fade=0;if(Folk)Folk->Hour=FMath::Fmod(Folk->Hour+Dt*ATownsfolk::Pace,24.f);
    const FHands H=Read(Dt);
    if(H.Pick>=0)Story->Pick(H.Pick);
    if(Dark<.7f&&(Stage!=EStage::Meal||Phase>0))Story->Tick(Dt,H.bNext);
    Play(H,Dt);
    if(!IsValid(this)||IsActorBeingDestroyed())return;
    Sail(H,Dt);Seat(Dt);Crowd(Dt);Water({&Skiff,&Ours,&Tow},Stage<EStage::Led&&(bAboard||FVector::Dist2D(Me->GetActorLocation(),Skiff.Pos)<4000));Shine(Dt);
    if(Saved==TEXT("savings")&&Purse->IsVisible()&&(Stage==EStage::Save||Stage==EStage::Shore))
    {
        // Draw the purse clear of the board. At the shore lower it before
        // releasing Hanan's next line, instead of pinning it to the camera.
        const float T=Stage==EStage::Save?After/.82f:1.f;
        const float Lower=Stage==EStage::Shore&&bSet?Slide(.2f,1.55f,After):0.f;
        const FTransform From=FTransform(FRotator(0,30,0),FVector(-306,5,42),FVector(1.35f))*Ours.At();
        const FTransform Grip=FTransform(FRotator(0,40,0),FVector(42-21*Lower,0,18-51*Lower))*LakeStoryMotion::Frame(*Me);
        const auto Pose=T>=1.f?Grip:LakeStoryMotion::Transfer(From,Grip,T,41);
        Purse->SetWorldTransform(Pose);
        LakeStoryMotion::Support(*Me,Pose.GetLocation(),8,Slide(.2f,.65f,T)*(1-Lower));
    }
    if(HintLeft>0&&Story->Choices.Num()==0)Prompt=Prompt.IsEmpty()?Hint:Hint+TEXT("          ")+Prompt;
    Dark=FMath::FInterpConstantTo(Dark,CardLeft>2.4f&&Stage==EStage::Meal?1:Fade,Dt,.8f);
    if(ShotAt>0&&In>ShotAt){ShotAt=-1;Shot(StageName[int32(Stage)]);}
}
