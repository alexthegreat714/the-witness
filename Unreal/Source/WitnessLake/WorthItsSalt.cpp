#include "WorthItsSalt.h"
#include "Townsfolk.h"
#include "LakeRegion.h"
#include "LakeStory.h"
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
    // Everything here is in map metres: east, then south.
    // The last of the track below Arbel, then the ledge along the cliff to the third cave, with its height.
    const FVector ClimbWay[]={{308.7,1378.8,38.4},{308.6,1382.5,40.0},{308.4,1386.4,41.9},{306.7,1389.4,43.5},{303.9,1390.6,44.8},
        {302.05,1388.80,45.39},{299.76,1385.94,45.39},{297.42,1382.93,46.06},{294.85,1379.83,47.34},{292.07,1376.58,49.06},{289.02,1372.98,50.91},{285.13,1369.12,52.53},{279.66,1366.14,53.45},{273.44,1365.63,53.67},{268.16,1366.99,53.81},{263.75,1368.48,53.93},{259.44,1369.54,54.00},
        {254.99,1370.52,53.95},{250.53,1371.74,53.79},{246.23,1373.41,53.55},{242.21,1375.62,53.26},{238.54,1378.20,52.97},{235.11,1380.86,52.71},{231.78,1383.46,52.48},{228.48,1386.07,52.30},{225.30,1388.84,52.13},{222.31,1391.74,51.98},{220.3,1395.5,51.9}};
    constexpr int32 Mouth=UE_ARRAY_COUNT(ClimbWay)-1;
    const FVector2D MagdalaFrom(473.4,1262),JetherAt(469.6,1281.6),AvnerGate(439.35,1304.3),NymphaAt(436.0,1302.8),ShedDoor(469.4,1333.4),ShedYard(467.3,1332.2),SacksAt(461.9,1329.95),AvnerUp(462.95,1331.3),
        FootAt(327.2,1355.7),Cross(693,1733),WestGate(769.3,1819.6),Inward(.33,.944),SosiasAt(768.3,1817.2),OtherAt(771.4,1816.8),JarsAt(765.4,1812.8),IgalAt(757.2,1853.2),Back(738.5,1853.6),ShevaAt(745.5,1854.7),Vats(752.2,1853.2),Lane(767.5,1853),Hills(690,1875);
    const TArray<FVector2D> Shore={{655.1,1701.8},{663.8,1705.8},{672.4,1710.0},{682.3,1710.8},{690.2,1716.5},{697.4,1723.4},{704.5,1730.5},{711.8,1737.2},{719.8,1742.5},{727.2,1749.2},{734.3,1756.3},{741.4,1763.4},{748.3,1770.6},{753.9,1778.6},{755.9,1788.4},{758.0,1797.8},{763.0,1806.0},{767.6,1815.2}};
    const TCHAR* StageName[]={TEXT("Climb"),TEXT("Cave"),TEXT("Magdala"),TEXT("Shed"),TEXT("Knife"),TEXT("Foot"),TEXT("Hill"),TEXT("Gate"),TEXT("Dyers"),TEXT("Chase"),TEXT("Caught"),TEXT("Return"),TEXT("Ledge"),TEXT("Done")};
    constexpr float Stool=43,Small=.80f,Daylight=130;      // how far a man comes down to sit, the donkey beside a horse, and seconds until dark at the vats
    const FLakeMood Forenoon=LakeMood(-34,205,8,0,2,.6f,0,0,.05f,0),Dusk=LakeMood(-3,354,6,0,1.9f,-.35f,0,0,.05f,0),Night=LakeMood(24,12,6,.4f,1.2f,-1.1f,1,0,.06f,0),Early=LakeMood(-17,190,7.5f,0,2,.45f,0,0,.05f,0),
        Noon=LakeMood(-50,240,8.5f,0,2,.6f,0,0,.06f,0),Late=LakeMood(-9,350,6.5f,0,1.9f,.2f,0,0,.05f,0);
    bool Given(const TCHAR* Name){return FParse::Param(FCommandLine::Get(),Name);}
    FString Plan(const TCHAR* Name,const TCHAR* Usual){FString V=Usual;FParse::Value(FCommandLine::Get(),Name,V);return V;}
    FVector Step3(int32 I){return ClimbWay[I]*100;}
}

FVector AWorthItsSalt::In3(float Deep,float Right){return FVector(220.3+.643*Deep-.766*Right,1395.5+.766*Deep+.643*Right,51.9)*100;}
float AWorthItsSalt::Gap(FVector2D Map) const {return FVector2D::Distance(FVector2D(Me->GetActorLocation()),Map*100);}
void AWorthItsSalt::BeginPlay()
{
    Super::BeginPlay();
    if(!SetUp()){Destroy();return;}
    MakeNight();
    USceneComponent* R=NewObject<USceneComponent>(this);R->SetMobility(EComponentMobility::Movable);R->SetupAttachment(RootComponent);R->RegisterComponent();Donkey.Root=R;
    const auto Limb=[this](const TCHAR* Name,USceneComponent* To,const FVector& At){return Piece(Name,To,FTransform(At*Small));};
    Limb(TEXT("DonkeyBody"),R,FVector::ZeroVector);Donkey.Neck=Limb(TEXT("DonkeyNeck"),R,{52,0,118});Donkey.Tail=Limb(TEXT("DonkeyTail"),R,{-86,0,112});
    for(int32 I=0;I<4;++I)
    {
        const bool bFront=I<2;const float S=I%2?1:-1;
        Donkey.Upper[I]=Limb(bFront?TEXT("DonkeyArm"):TEXT("DonkeyThigh"),R,bFront?FVector(44,S*15,87):FVector(-58,S*15,98));
        Donkey.Lower[I]=Limb(bFront?TEXT("DonkeyShin"):TEXT("DonkeyHock"),Donkey.Upper[I].Get(),bFront?FVector(1.4,0,-42):FVector(-10.5,0,-45.5));
    }
    Pack=Piece(TEXT("DonkeyLoad"),R,FTransform::Identity);Rope=Piece(TEXT("TowLine"),RootComponent,FTransform::Identity);R->SetVisibility(false,true);Rope->SetVisibility(false);

    USceneComponent* Sight=Me->GetEye();
    Tablet=Piece(TEXT("Tablet"),Sight,FTransform(FRotator(-18,186,0),FVector(40,3,-9)));Knife=Piece(TEXT("Knife"),Sight,FTransform(FRotator(18,-62,0),FVector(44,9,-15),FVector(1.2f)));Coins=Piece(TEXT("Purse"),Sight,FTransform(FRotator(0,40,0),FVector(52,11,-25)));
    Skin=Piece(TEXT("Waterskin"),Sight,FTransform(FRotator(24,-5,0),FVector(34,17,-38)));Paddle=Piece(TEXT("Knife"),Sight,FTransform(FRotator(62,-18,0),FVector(48,26,-34),FVector(1.5f)));
    for(UStaticMeshComponent* C:{Tablet.Get(),Knife.Get(),Coins.Get(),Skin.Get(),Paddle.Get()}){C->SetVisibility(false);C->SetCastShadow(false);}
    if(bAuto)Story->Pace=bPictures?2.6f:9;
    Dark=1;Enter(EStage::Climb);
}

// ---- setting the scenes ----
FLakePerson& AWorthItsSalt::Bring(const TCHAR* Name,const TCHAR* Body,const TCHAR* Dress,const FVector& Feet,const FVector& Looks,TArray<const TCHAR*> More,bool bSoldier)
{
    FLakePerson& P=People.Add(Name);P.Make(GetWorld(),Body,Dress,bSoldier,MoveTemp(More));P.Stand(Feet,(Looks-Feet).Rotation().Yaw);return P;
}
UStaticMeshComponent* AWorthItsSalt::Set(const TCHAR* Name,const FVector& At,float Yaw,float Size)
{
    UStaticMeshComponent* C=Piece(Name,RootComponent,FTransform(FRotator(0,Yaw,0),At,FVector(Size)));Props.Add(C);return C;
}
void AWorthItsSalt::Light(const FVector& At,float Candelas,float Glow)
{
    UPointLightComponent* L=NewObject<UPointLightComponent>(this);L->SetMobility(EComponentMobility::Movable);L->SetupAttachment(RootComponent);L->SetWorldLocation(At);
    L->SetIntensityUnits(ELightUnits::Candelas);L->SetIntensity(Candelas);L->SetAttenuationRadius(1200);L->SetSourceRadius(4);L->SetLightColor(FColor(255,150,76));L->RegisterComponent();
    Lamps.Add(L);Burn.Add(Candelas);Flames.Add(Card3(TEXT("M_Glow"),Glow,RootComponent,At));
}
void AWorthItsSalt::Put(const FVector& Feet,const FVector& LookAt)
{
    const FVector To=Feet+FVector(0,0,95);Me->TeleportTo(To,FRotator::ZeroRotator,false,true);Me->GetCharacterMovement()->StopMovementImmediately();
    if(AController* C=Me->GetController())C->SetControlRotation((LookAt-To-FVector(0,0,72)).Rotation());
}
void AWorthItsSalt::Walkable(FVector2D Low,FVector2D High)
{
    FBox2D Box(ForceInit);for(const FVector2D& P:{Low,High,FVector2D(Low.X,High.Y),FVector2D(High.X,Low.Y)})Box+=M(P);
    Paths=FLakePaths();Paths.Build(GetWorld(),*this,Box.Min,Box.Max);
}
void AWorthItsSalt::Cliff(bool bEvening)
{
    const FVector Fire(22230,139800,5190),Door=In3(0,0);
    FLakePerson& Brother=Bring(TEXT("eleazar"),TEXT("Clerk"),nullptr,bEvening?In3(1.7f,-1.7f):Step3(1),bEvening?Fire:Step3(0));Brother.Wear(TEXT("Knife"),TEXT("pelvis"),{-15,9,6});
    Bring(TEXT("menahem"),TEXT("Cook"),TEXT("Menahem"),In3(4.3f,-1.3f),Door).Wear(TEXT("Sword"),TEXT("pelvis"),{19,2,4});
    FLakePerson& One=Bring(TEXT("rebel"),TEXT("Salter"),TEXT("Rebel"),In3(2.4f,1.5f)-FVector(0,0,Stool),Fire,{TEXT("Sit")});One.Act(TEXT("Sit"));Busy.Add(TEXT("rebel"));
    Bring(TEXT("rebel2"),TEXT("Clerk"),TEXT("Rebel"),In3(5.9f,1.6f),Door).Wear(TEXT("Knife"),TEXT("pelvis"),{-15,9,6});
    Light(Fire+FVector(0,0,34),bEvening?34:26,75);
}
void AWorthItsSalt::City()
{
    Walkable({690,1803},{785,1890});
    // The hill first: three men, and two who sit below them.
    const FVector Road=On({703,1723});const TCHAR* Bodies[]={TEXT("Clerk"),TEXT("Salter"),TEXT("Cook")};const TCHAR* Names[]={TEXT("dead"),TEXT("kenaz"),TEXT("dead2")};
    for(int32 I=0;I<3;++I)
    {
        const FVector F=On(Cross+FVector2D(2.6,2.6)*(I-1)+FVector2D(I==1?.8:0,I==1?-.8:0));const float Yaw=(Road-F).Rotation().Yaw+(I-1)*7;const FVector Way=FRotator(0,Yaw,0).Vector();
        Set(TEXT("Cross"),F-FVector(0,0,8),Yaw-90);
        FLakePerson& P=Bring(Names[I],Bodies[I],TEXT("Villager"),F,Road,{TEXT("Hang")});P.Act(TEXT("Hang"));P.Stand(F+FVector(0,0,67)+Way*13,Yaw);if(I!=1&&P.Body.IsValid())P.Body->SetPlayRate(0);Busy.Add(Names[I]);
    }
    const FVector Dice=On({697.0,1729.6});Set(TEXT("Stool"),Dice,20);
    for(int32 I=0;I<2;++I)
    {
        const FVector F=On(FVector2D(697.0,1729.6)+FVector2D(.75,.75)*(I?1:-1));Set(TEXT("Stool"),F,45);
        FLakePerson& P=Bring(I?TEXT("soldier2"):TEXT("soldier"),I?TEXT("Clerk"):TEXT("Salter"),TEXT("Soldier"),F-FVector(0,0,Stool),Dice,{TEXT("Sit")},true);P.Act(TEXT("Sit"));Busy.Add(I?TEXT("soldier2"):TEXT("soldier"));
    }
    // The gate.
    const FVector Up=On({764,1807});
    Bring(TEXT("sosias"),TEXT("Salter"),TEXT("Soldier"),On(SosiasAt),Up,{TEXT("Run"),TEXT("Punch")},true);Bring(TEXT("guard"),TEXT("Clerk"),TEXT("Soldier"),On(OtherAt),Up,{TEXT("Run"),TEXT("Punch")},true);
    const FVector J=On(JarsAt);Bring(TEXT("heber"),TEXT("Cook"),TEXT("Neighbor"),On(JarsAt+FVector2D(-1.3,.9)),J);
    Wares.Reset();for(int32 I=0;I<6;++I)Wares.Add(Set(I%3?TEXT("Jar"):TEXT("JarDark"),On(JarsAt+FVector2D((I%3)*.44-.4,(I/3)*.46-.2)),I*57));
    UStaticMeshComponent* Broken=Set(TEXT("Shards"),J+FVector(10,0,2),20,1.5f);Broken->SetVisibility(false);Wares.Add(Broken);
    // Inside.
    Bring(TEXT("igal"),TEXT("Clerk"),TEXT("Igal"),On(IgalAt),On(Lane),{TEXT("Run")});Bring(TEXT("sheva"),TEXT("Widow"),nullptr,On(ShevaAt),On(Back));Bring(TEXT("dositheos"),TEXT("Cook"),TEXT("Dositheos"),On(Lane),On(Back));
    for(const TCHAR* Name:{TEXT("sosias"),TEXT("guard"),TEXT("heber"),TEXT("igal"),TEXT("sheva"),TEXT("dositheos")})Who(Name)->Hide(true);
}
void AWorthItsSalt::Arrange()
{
    for(auto& P:People)if(P.Value.Actor.IsValid())P.Value.Actor->Destroy();
    People.Reset();Busy.Reset();
    for(UStaticMeshComponent* C:Props)if(C)C->DestroyComponent();
    for(UPointLightComponent* L:Lamps)if(L)L->DestroyComponent();
    for(UDynamicMeshComponent* F:Flames)if(F){Cards.Remove(F);F->DestroyComponent();}
    Props.Reset();Lamps.Reset();Flames.Reset();Burn.Reset();Wares.Reset();Blades=nullptr;
    Donkey.Root->SetVisibility(false,true);Rope->SetVisibility(false);bLeads=bLoose=false;Trail.Reset();Me->bSeated=false;
    const auto Stands=[this](FVector2D At,FVector2D Looks,bool bLoaded){Donkey.Root->SetWorldLocationAndRotation(On(At),FRotator(0,FMath::RadiansToDegrees(FMath::Atan2(Looks.Y-At.Y,Looks.X-At.X)),0));Donkey.Root->SetVisibility(true,true);Pack->SetVisibility(bLoaded);};
    switch(Stage)
    {
    case EStage::Climb:
        Now=Want=Forenoon;Cliff(false);Reached=0;Leg=2;Busy.Add(TEXT("eleazar"));Put(Step3(0),Step3(2)+FVector(0,0,150));Story->Begin(TEXT("ws_climb"),{});break;
    case EStage::Magdala:
        {
            Now=Want=Dusk;Walkable({425,1255},{482,1356});Card=TEXT("Magdala, at dusk");CardLeft=3.5f;
            const FVector N=On(NymphaAt),J=On(JetherAt);
            Bring(TEXT("jether"),TEXT("Cook"),TEXT("Villager"),J,On(MagdalaFrom));
            Bring(TEXT("nympha"),TEXT("Miriam"),TEXT("Widow"),N,On(AvnerGate));Bring(TEXT("apphia"),TEXT("Miriam"),TEXT("Tamar"),On(NymphaAt+FVector2D(-.9,1.0)),N);Bring(TEXT("matrona"),TEXT("Miriam"),TEXT("Neighbor"),On(NymphaAt+FVector2D(.2,-1.2)),N);
            if(AActor* A=Who(TEXT("apphia"))->Actor.Get())A->SetActorScale3D(FVector(.62f));if(AActor* A=Who(TEXT("matrona"))->Actor.Get())A->SetActorScale3D(FVector(.52f));
            const FVector L=On({463.9,1333.6});Set(TEXT("Lamp"),L,30);Light(L+FVector(0,0,11),16,16);
            Put(On(MagdalaFrom),J+FVector(0,0,120));
        }
        break;
    case EStage::Shed:
        {
            Now=Want=Night;const FVector L=On({463.9,1333.6});Set(TEXT("Lamp"),L,30);Light(L+FVector(0,0,11),16,16);
            FLakePerson& A=Bring(TEXT("avner"),TEXT("Salter"),TEXT("Avner"),On(AvnerUp),L,{TEXT("Run"),TEXT("Punch"),TEXT("Hit"),TEXT("Fall")});
            A.Lie(FVector(SacksAt*100,On(AvnerUp).Z+70),FVector(.34,-.94,0),FVector::UpVector);Busy.Add(TEXT("avner"));bWoken=false;
            Put(On(ShedYard),On(AvnerUp)+FVector(0,0,90));
        }
        break;
    case EStage::Foot:
        {
            Now=Want=Early;Card=TEXT("Below Arbel, in the morning");CardLeft=3.5f;const FVector F=On(FootAt);Stands({322.4,1355.8},{322.9,1352.5},false);
            Bring(TEXT("menahem"),TEXT("Cook"),TEXT("Menahem"),On({324.6,1354.0}),F).Wear(TEXT("Sword"),TEXT("pelvis"),{19,2,4});Bring(TEXT("eleazar"),TEXT("Clerk"),nullptr,On({325.4,1357.4}),F).Wear(TEXT("Knife"),TEXT("pelvis"),{-15,9,6});
            const FVector B=On({324.5,1356.0});Bring(TEXT("rebel"),TEXT("Salter"),TEXT("Rebel"),On({323.4,1356.9}),B);Bring(TEXT("rebel2"),TEXT("Clerk"),TEXT("Rebel"),On({320.4,1354.4}),F);Busy.Add(TEXT("rebel"));
            Blades=Set(TEXT("Blades"),B,25);Set(TEXT("BasketFish"),On({323.8,1355.6}),0);Set(TEXT("BasketFish"),On({324.0,1356.6}),60);Put(F,On({324.3,1354.6})+FVector(0,0,150));
            Story->Begin(TEXT("ws_report"),{});
        }
        break;
    case EStage::Hill:
        Now=Want=Noon;Card=TEXT("The road below Tiberias");CardLeft=3.5f;City();Stands({652.6,1699.6},{655.1,1701.8},true);Rope->SetVisibility(true);bLeads=true;Put(On(Shore[0]),On(Shore[2])+FVector(0,0,150));break;
    case EStage::Return:
        Now=Want=Late;Card=TEXT("Arbel, that evening");CardLeft=3.5f;Cliff(true);Put(In3(1.0f,0),Who(TEXT("menahem"))->Feet()+FVector(0,0,150));Reached=Mouth;Story->Begin(TEXT("ws_return"),{TEXT("You won't sleep tonight"),TEXT("You did all right")});break;
    default:break;
    }
}

// ---- the order of things ----
void AWorthItsSalt::Enter(EStage To)
{
    Report(StageName[int32(Stage)]);
    const bool bDark=To==EStage::Climb||To==EStage::Magdala||To==EStage::Shed||To==EStage::Foot||To==EStage::Hill||To==EStage::Return||To==EStage::Done;
    Stage=To;In=After=Seen=0;bSet=!bDark;bDone=false;Meter=0;Bar=-1;Gauge=0;Prompt.Reset();ShotAt=2.5f;Phase=0;Step=0;Me->Burden=1;
    switch(To)
    {
    case EStage::Climb:Goal=TEXT("Follow Eleazar up to the caves");ShotAt=5;break;
    case EStage::Cave:Goal.Reset();Story->Begin(TEXT("ws_menahem"),{});break;
    case EStage::Magdala:Goal=TEXT("Find Avner. He works the salt");break;
    case EStage::Shed:Goal=TEXT("Someone is asleep in there");ShotAt=1.6f;break;
    case EStage::Knife:Goal=TEXT("Avner has drawn his knife");GaugeName=TEXT("Strength");Gauge=1;His=3;Phase=1;Beat=1.2f;Parries=TEXT("He knocks your arm aside");Paddle->SetVisibility(true);if(FLakePerson* A=Who(TEXT("avner")))if(UStaticMeshComponent* B=A->Wear(TEXT("Knife"),TEXT("hand_r"),{0,8,-9}))B->SetWorldRotation(FRotator(12,90,0));break;
    case EStage::Foot:Goal.Reset();break;
    case EStage::Hill:Goal=TEXT("Lead the donkey to Tiberias");ShotAt=3.5f;Me->Burden=.7f;break;
    case EStage::Gate:Goal=TEXT("Take the load through the gate");Me->Burden=.7f;ShotAt=-1;bAsks=false;for(const TCHAR* Name:{TEXT("sosias"),TEXT("guard"),TEXT("heber")})Who(Name)->Hide(false);break;
    case EStage::Dyers:Goal=TEXT("Find the man by the dyers' vats");Me->Burden=.7f;ShotAt=-1;bAsks=bRight=bWrong=bLeft=false;Left=Daylight;for(const TCHAR* Name:{TEXT("igal"),TEXT("sheva")})Who(Name)->Hide(false);break;
    case EStage::Chase:Goal=TEXT("Run. Get out of the city");ShotAt=1.4f;bLeads=false;break;
    case EStage::Caught:Goal.Reset();ShotAt=2.2f;Me->bSeated=true;bLeads=false;break;
    case EStage::Return:Goal.Reset();break;
    case EStage::Ledge:Goal=TEXT("Walk down with Eleazar");Leg=Mouth-1;ShotAt=6;Busy.Add(TEXT("eleazar"));break;
    case EStage::Done:Goal.Reset();ShotAt=-1;break;
    }
    UE_LOG(LogTemp,Display,TEXT("NIGHT enters %s"),StageName[int32(To)]);
}
void AWorthItsSalt::Shows(UStaticMeshComponent* What,float Seconds)
{
    if(Shown)Shown->SetVisibility(false);
    Shown=What;ShowLeft=Seconds;Shown->SetVisibility(true);
}
void AWorthItsSalt::Play(const FHands& H,float Dt)
{
    Prompt.Reset();Bar=-1;
    if(!bSet)
    {
        Fade=1;if(Dark<.999f)return;
        bSet=true;In=0;if(Stage!=EStage::Done)Arrange();
    }
    const FVector Here=Me->GetActorLocation();
    const bool bPicked=Story->Picked!=Was;Was=Story->Picked;
    const auto Said=[&](const TCHAR* Part){return bPicked&&Was.Contains(Part);};
    // Nobody lands on the valley floor. He finds himself back at the last place he had his feet under him.
    if(Stage<=EStage::Cave||Stage==EStage::Return||Stage==EStage::Ledge)
    {
        int32 Best=0;for(int32 I=1;I<=Mouth;++I)if(FVector2D::DistSquared(FVector2D(Here),FVector2D(Step3(I)))<FVector2D::DistSquared(FVector2D(Here),FVector2D(Step3(Best))))Best=I;
        if(Here.Z-88<Step3(Best).Z-420){++Falls;Dark=1;Put(Step3(Reached),Step3(FMath::Clamp(Reached+(Stage==EStage::Ledge?-2:2),0,Mouth))+FVector(0,0,120));Hint=TEXT("You slip, and catch yourself. Keep to the rock");HintLeft=4;UE_LOG(LogTemp,Display,TEXT("NIGHT falls from the ledge near step %d"),Best);}
        else if(FMath::Abs(Here.Z-88-Step3(Best).Z)<120&&FVector2D::Distance(FVector2D(Here),FVector2D(Step3(Best)))<130)Reached=Best;
    }
    switch(Stage)
    {
    case EStage::Climb:
        if(FVector::Dist2D(Here,In3(0,0))<260&&Here.Z>5150){if(Story->Choices.Num())Story->Pick(Story->Choices.Num()-1);if(Story->bOver)Enter(EStage::Cave);}
        break;
    case EStage::Cave:
        if(Said(TEXT("It's yours"))){Shows(Tablet,5/Story->Pace+1);ShotAt=In+1;}
        if(Said(TEXT("Take the knife"))){Shows(Knife,3);ShotAt=In+1;bDone=true;}
        if(bDone&&(After+=Dt)>2.2f)Enter(EStage::Magdala);
        break;
    case EStage::Magdala:
        {
            // His own house, if he looks for it. Nobody tells him.
            if(!bHouse&&Gap(NymphaAt)<430&&Sees(On(NymphaAt)+FVector(0,0,150),(Here-On(NymphaAt)).Rotation().Yaw,Here,600,60)>0){bHouse=true;ShotAt=In+1.2f;Story->Clue=TEXT("Magdala: Avner's house. A wife, and two small daughters. He isn't there.");Story->Journal.Add(Story->Clue);Story->ClueLeft=7;UE_LOG(LogTemp,Display,TEXT("NIGHT finds Avner's house"));}
            if(bAsks)
            {
                if(Gap(JetherAt)>900&&Story->Choices.Num())Story->Pick(Story->Choices.Num()-1);
                if(Story->bOver&&!Story->Choices.Num()){bAsks=false;After=In;}
            }
            else if(Gap(JetherAt)<330&&In>After+1.5f){Prompt=TEXT("E   Ask about Avner");if(H.bUse){bAsks=true;Story->Begin(TEXT("ws_magdala"),{});}}
            if(Story->Journal.ContainsByPredicate([](const FString& J){return J.Contains(TEXT("sleep in the sheds"));}))Goal=TEXT("Look for Avner in the salt sheds by the water. A lamp is burning in the last one");
            if(!bAsks&&Gap(ShedDoor)<260){Prompt=TEXT("E   Wait for dark, then go in");if(H.bUse)Enter(EStage::Shed);}
        }
        break;
    case EStage::Shed:
        {
            FLakePerson* A=Who(TEXT("avner"));if(!A)break;
            if(!bWoken&&Gap(AvnerUp)<430){bWoken=true;After=0;A->Doing=NAME_None;A->Act(TEXT("Idle"));A->Stand(On(AvnerUp),(Here-On(AvnerUp)).Rotation().Yaw);Busy.Remove(TEXT("avner"));Goal.Reset();ShotAt=In+1.5f;Hint=TEXT("The door creaks");HintLeft=1.5f;Story->Begin(TEXT("ws_avner"),{});}
            if(Said(TEXT("Kill him"))){Enter(EStage::Knife);break;}
            if(Said(TEXT("Run. Leave Galilee"))){Phase=1;After=0;}
            if(Said(TEXT("walk out"))){Phase=3;After=0;Goal=TEXT("Leave him there");}
            if(Phase==1&&Story->bOver&&(After+=Dt)>.8f){Phase=2;After=0;Busy.Add(TEXT("avner"));}
            if(Phase==2&&((After+=Dt)>7||!A->Shown()))Enter(EStage::Foot);
            if(Phase==3&&((After+=Dt)>25||Gap(AvnerUp)>620))Enter(EStage::Foot);
        }
        break;
    case EStage::Knife:
        {
            FLakePerson* A=Who(TEXT("avner"));if(!A)break;
            if(!bDone)
            {
                Busy.Add(TEXT("avner"));float Far;bool bFacing;const bool bStrikes=Strikes(H,A->Feet(),Far,bFacing,Dt);Blows(*A,H,bStrikes,Far,bFacing,Dt);
                if(His<=0){bDone=true;Phase=5;A->Act(TEXT("Fall"),false);ShotAt=In+2.2f;UE_LOG(LogTemp,Display,TEXT("NIGHT Avner goes down"));}
                else if(Gauge<=.02f||In>70){bDone=true;Phase=6;Story->Mark(TEXT("ws_killed_informer"),false);Story->Mark(TEXT("ws_spared_avner"),true);Hint=TEXT("He is past you, and gone into the dark");HintLeft=4;UE_LOG(LogTemp,Display,TEXT("NIGHT Avner gets away"));}
                if(bDone){After=0;Bar=-1;Prompt.Reset();Goal.Reset();Paddle->SetVisibility(false);Gauge=0;}
            }
            else if((After+=Dt)>(Phase==5?6.5f:4))Enter(EStage::Foot);
        }
        break;
    case EStage::Foot:
        if(Said(TEXT("I'm ready"))&&Blades){Pack->SetVisibility(true);Blades->SetVisibility(false);ShotAt=In+1.5f;}
        if(In>2&&Story->bOver&&!Story->Choices.Num()&&(After+=Dt)>1)Enter(EStage::Hill);
        break;
    case EStage::Hill:
        if(!bAsks&&Gap(Cross)<1500){bAsks=true;Story->Begin(TEXT("ws_hill"),{TEXT("Waste of water")});ShotAt=In+2.5f;Goal=TEXT("Three men on the hill. One of them lifts his head");}
        if(Story->Holding(TEXT("Waste of water")))
        {
            Goal=TEXT("Hold the waterskin up to him");
            if(FVector::Dist2D(Here,Who(TEXT("kenaz"))->Feet())<330){if(!Skin->IsVisible()){Skin->SetVisibility(true);ShotAt=In+1;}if(Asks(H,TEXT("Hold E   Hold it up to him"),2.2f,Dt)){Story->Go();ShowLeft=3;Shown=Skin;Goal=TEXT("Lead the donkey to Tiberias");UE_LOG(LogTemp,Display,TEXT("NIGHT gives him water"));}}
            else if(Gap(Cross)>3000){Story->Mark(TEXT("ws_gave_water"),false);Story->Held.Reset();Enter(EStage::Gate);break;}
        }
        if(bAsks)
        {
            if(Said(TEXT("Walk on")))Goal=TEXT("Lead the donkey to Tiberias");
            if(Gap(Cross)>2600&&Story->Choices.Num())Story->Pick(Story->Choices.Num()-1);
            if(Story->bOver&&!Story->Choices.Num())Enter(EStage::Gate);
        }
        break;
    case EStage::Gate:
        {
            const FVector2D Off=FVector2D(Here)/100-WestGate;const float Past=FVector2D::DotProduct(Off,Inward),Aside=Off.X*Inward.Y-Off.Y*Inward.X;
            if(!bAsks&&Gap(SosiasAt)<460){bAsks=true;Story->Begin(TEXT("ws_gate"),{});ShotAt=In+2;}
            if(Said(TEXT("Bribe"))){Shows(Coins,3);bPass=true;}
            if(Said(TEXT("Bluff")))bPass=true;
            if(Said(TEXT("Distract"))){bPass=true;Shy();for(int32 I=0;I<Wares.Num();++I)Wares[I]->SetVisibility(I==Wares.Num()-1);ShotAt=In+1;}
            if(Said(TEXT("Go around"))){bAround=true;Goal=TEXT("Go round by the beach, below the end of the wall. Cross while the guard looks the other way");ShotAt=In+4;}
            if(bPass&&bAsks&&Story->bOver)Goal=TEXT("Go on through the gate");
            if(!bPass)
            {
                Watch(Dt);
                if(Past>1&&Past<9&&FMath::Abs(Aside)<3.4f)Seen=1;
                if(Seen>=1){UE_LOG(LogTemp,Display,TEXT("NIGHT the guards stop him at the gate"));Enter(EStage::Caught);break;}
            }
            if(Past>5&&(bPass||Aside>3.4f)){if(Story->Choices.Num())Story->Choices.Reset();UE_LOG(LogTemp,Display,TEXT("NIGHT gets in %s"),bPass?TEXT("through the gate"):TEXT("by the beach"));Enter(EStage::Dyers);}
        }
        break;
    case EStage::Dyers:
        {
            FLakePerson* Igal=Who(TEXT("igal"));const FVector Beast=Donkey.Root->GetComponentLocation();
            if(!bAsks&&FVector::Dist2D(Here,Igal->Feet())<330){bAsks=true;Goal.Reset();ShotAt=In+2;Story->Begin(TEXT("ws_contact"),{TEXT("Blades! He's got blades")});}
            if(Said(TEXT("Then it will keep"))){bRight=true;Goal=TEXT("Follow him round the back");}
            if(Said(TEXT("Yes, from Magdala"))||Said(TEXT("Who's asking"))){bWrong=true;Busy.Add(TEXT("igal"));Busy.Add(TEXT("guard"));Goal=TEXT("He walked away. Leave the load behind his vats while no guard is looking, before dark");Who(TEXT("guard"))->Hide(false);Who(TEXT("guard"))->Stand(On(Lane),180);}
            if(bRight&&Story->Holding(TEXT("Blades! He's got blades")))
            {
                Busy.Add(TEXT("igal"));
                if(Gap(Back)<480&&FVector2D::Distance(FVector2D(Beast),Back*100)<800&&Asks(H,TEXT("Hold E   Lift the baskets down"),2.2f,Dt))
                {
                    Pack->SetVisibility(false);const FVector B=FVector(Beast.X,Beast.Y,0)/100;Set(TEXT("BasketFish"),On(FVector2D(B)+FVector2D(.2,1.1)),0,1.3f);Set(TEXT("BasketFish"),On(FVector2D(B)+FVector2D(-.6,1.2)),70,1.3f);Set(TEXT("Blades"),On(FVector2D(B)+FVector2D(-.2,1.9)),20);
                    Story->Go();Enter(EStage::Chase);break;
                }
            }
            if(bWrong&&!bLeft)
            {
                Left-=Dt;Want=Noon.Toward(Dusk,1-FMath::Clamp(Left/Daylight,0.f,1.f));GaugeName=TEXT("Daylight");Gauge=FMath::Max(.02f,Left/Daylight);
                if(Gap(Vats)<420&&FVector2D::Distance(FVector2D(Beast),Vats*100)<700)
                {
                    const float Eyes=Sees(Who(TEXT("guard"))->Feet()+FVector(0,0,160),Who(TEXT("guard"))->Yaw(),Here,1700,55);Bar=Held;Prompt=Eyes>0?TEXT("The guard is looking this way"):TEXT("Hold E   Hide the load behind the vats");
                    if(H.bHold){Held+=Dt/4;if(Eyes>0)Seen+=Eyes*Dt*1.4f;}else Seen=FMath::Max(0.f,Seen-Dt*.3f);
                    if(Held>=1){bLeft=true;After=0;Pack->SetVisibility(false);Set(TEXT("BasketFish"),On(Vats+FVector2D(1.2,1.6)),0,1.3f);Set(TEXT("BasketFish"),On(Vats+FVector2D(2.0,1.7)),70,1.3f);Gauge=0;Goal.Reset();Hint=TEXT("From a doorway across the lane, the man with stained hands nods");HintLeft=5;UE_LOG(LogTemp,Display,TEXT("NIGHT leaves the load behind the vats"));}
                }
                if(Seen>=1||Left<=0){UE_LOG(LogTemp,Display,TEXT("NIGHT %s"),Left<=0?TEXT("dark falls on the load"):TEXT("the guard sees the blades"));Enter(EStage::Caught);break;}
            }
            if(bLeft&&(After+=Dt)>4)Enter(EStage::Return);
        }
        break;
    case EStage::Chase:
        {
            if(In<6)Prompt=TEXT("Left Shift   Run");
            float Close=1e9;for(const TCHAR* Name:{TEXT("sosias"),TEXT("guard")})Close=FMath::Min(Close,float(FVector::Dist2D(Who(Name)->Feet(),Here)));
            After=In>2&&Close<150?After+Dt:0;
            if(After>.35f){UE_LOG(LogTemp,Display,TEXT("NIGHT the guards run him down"));Enter(EStage::Caught);}
            else if(Gap(Back)>4600&&Close>700){UE_LOG(LogTemp,Display,TEXT("NIGHT gets away over the hill, the nearest guard %.0f m behind"),Close/100);Enter(EStage::Return);}
        }
        break;
    case EStage::Caught:
        if(Phase==0&&In>1.8f)
        {
            Phase=1;Story->Begin(TEXT("ws_fail"),{});FLakePerson* D=Who(TEXT("dositheos"));const float Face=Me->GetControlRotation().Yaw;D->Hide(false);
            for(const float Turn:{12.f,-14.f,38.f,-40.f,70.f,-70.f,110.f,-110.f,180.f}){const FVector At=Here+FRotator(0,Face+Turn,0).Vector()*620;if(Paths.Open(Metres(At))){D->Stand(Ground(FVector2D(At)),(Here-At).Rotation().Yaw);break;}}
            Hint=TEXT("They pull the blades out of the fish. Behind them, a man in a good cloak watches your face. Dositheos");HintLeft=7;ShotAt=In+1.5f;
        }
        if(In>9)Enter(EStage::Return);
        break;
    case EStage::Return:
        if(Said(TEXT("Walk down"))||!Story->Held.IsEmpty())Enter(EStage::Ledge);
        break;
    case EStage::Ledge:
        {
            FLakePerson* E=Who(TEXT("eleazar"));if(!E)break;
            if(Phase==0&&Leg<=Mouth/2)Phase=1;
            if(Phase==1&&FVector::Dist2D(E->Feet(),Here)<420){Phase=2;ShotAt=In+1.5f;Story->Go();}
            if(Phase==2&&Story->bOver&&(After+=Dt)>1.2f){Phase=3;After=0;}
            if(Phase==3&&((After+=Dt)>7||Reached<=5))Enter(EStage::Done);
        }
        break;
    case EStage::Done:
        if(CardLeft<=0&&Phase==0)
        {
            Phase=1;Card=TEXT("Worth Its Salt");CardLeft=5;
            const auto Yes=[this](const TCHAR* V){return Story->Is(V)?1:0;};
            UE_LOG(LogTemp,Display,TEXT("NIGHT finished: lines %d, clues %d, tablet given %d, killed %d, spared %d, lied %d, cover %s, water %d, failed %d, saw the house %d, slips %d, Ezra %s"),Story->Lines,Story->Journal.Num(),Yes(TEXT("gave_menahem_tablet")),Yes(TEXT("ws_killed_informer")),Yes(TEXT("ws_spared_avner")),
                Yes(TEXT("ws_lied_menahem")),*Story->Text(TEXT("ws_cover")),Yes(TEXT("ws_gave_water")),Yes(TEXT("ws_failed")),bHouse,Falls,Story->Is(TEXT("ezra_alive"))?TEXT("lives"):TEXT("taken"));
        }
        Fade=1;
        if(In>5)
        {
            Arrange();Story->Past.Add(TEXT("Worth Its Salt"));Story->Words.Reset();
            Place(M(Meeting()),FVector(Town(-10,24),420));UE_LOG(LogTemp,Display,TEXT("NIGHT the world opens at %.1f,%.1f"),Metres(Me->GetActorLocation()).X,Metres(Me->GetActorLocation()).Y);
            ATownDay* Next=GetWorld()->SpawnActorDeferred<ATownDay>(ATownDay::StaticClass(),FTransform::Identity);Next->Story=Story;Next->bAfter=true;Next->FinishSpawning(FTransform::Identity);Destroy();return;
        }
        break;
    }
}

// ---- the guards at the gate ----
void AWorthItsSalt::Watch(float Dt)
{
    // One keeps his eyes on the road. The other looks along the beach, and back.
    float Eyes=0;const FVector Here=Me->GetActorLocation();
    if(bAsks&&!bAround)return;
    for(const TCHAR* Name:{TEXT("sosias"),TEXT("guard")}){const FLakePerson* G=Who(Name);if(bAround||Gap(SosiasAt)>420)Eyes=FMath::Max(Eyes,Sees(G->Feet()+FVector(0,0,160),G->Yaw(),Here,1250,42));}
    if(Here.X<77300)Eyes=0;           // on the road he is only a man with a donkey
    Seen=FMath::Clamp(Seen+(Eyes>0?Eyes*1.5f:-.35f)*Dt,0.f,1.f);if(Seen>.02f){GaugeName=TEXT("Seen");Gauge=Seen;}else Gauge=0;
}

// ---- the donkey ----
void AWorthItsSalt::Shy(){ShyLeft=1.5f;}
void AWorthItsSalt::Lead(float Dt)
{
    USceneComponent* R=Donkey.Root.Get();if(!R||!R->IsVisible())return;
    const FLakePerson* Igal=Who(TEXT("igal"));const bool bHis=bLoose&&Igal;
    FVector At=R->GetComponentLocation();float Yaw=R->GetComponentRotation().Yaw;
    if(bLeads||bHis)
    {
        const FVector2D Man(bHis?Igal->Feet():Me->GetActorLocation());
        if(!Trail.Num()||FVector2D::Distance(Trail.Last(),Man)>25)Trail.Add(Man);
        while(Trail.Num()>1&&FVector2D::Distance(Trail[0],FVector2D(At))<40)Trail.RemoveAt(0);
        const float Far=FVector2D::Distance(FVector2D(At),Man),Speed=FMath::Clamp((Far-225)*2.4f,0.f,430.f);
        Donkey.Pace=FMath::FInterpTo(Donkey.Pace,Speed,Dt,4);
        if(Far>225&&Donkey.Pace>3)
        {
            const FVector2D To=Trail[0]-FVector2D(At);const float Want0=FMath::RadiansToDegrees(FMath::Atan2(To.Y,To.X)),Off=FMath::FindDeltaAngleDegrees(Yaw,Want0);
            Yaw+=FMath::Clamp(Off*4,-170.f,170.f)*Dt;const FVector2D Move=To.GetSafeNormal()*FMath::Min(Donkey.Pace*(FMath::Abs(Off)>80?.35f:1)*Dt,float(To.Size()));At.X+=Move.X;At.Y+=Move.Y;
        }
    }
    else Donkey.Pace=FMath::FInterpTo(Donkey.Pace,0,Dt,4);
    const auto Floor=[&](FVector P){FHitResult Hit;FCollisionQueryParams Skip;Skip.AddIgnoredActor(Me);return GetWorld()->LineTraceSingleByChannel(Hit,P+FVector(0,0,120),P-FVector(0,0,300),ECC_Pawn,Skip)&&!Hit.bStartPenetrating?float(Hit.ImpactPoint.Z):float(P.Z);};
    const FVector F=FRotator(0,Yaw,0).Vector();const float Fore=Floor(At+F*35),Hind=Floor(At-F*46);At.Z=FMath::FInterpTo(At.Z,(Fore+Hind)/2,Dt,9);
    ShyLeft=FMath::Max(0.f,ShyLeft-Dt);const float Up=FMath::Sin(PI*FMath::Clamp(ShyLeft/1.5f,0.f,1.f));
    R->SetWorldLocationAndRotation(At+FVector(0,0,9*Up),FRotator(FMath::Clamp(FMath::RadiansToDegrees(FMath::Atan2(Fore-Hind,81.f)),-20.f,20.f)+13*Up,Yaw+22*Up,0));
    Donkey.Gait(Dt,Clock,Small);Pack->SetRelativeLocation(FVector(0,0,1.2f*FMath::Sin(Donkey.Stride*2)*FMath::Clamp(Donkey.Pace/120,0.f,1.f)));
    Rope->SetVisibility(bLeads);if(!bLeads)return;
    const FVector A=Donkey.Neck->GetComponentTransform().TransformPosition(FVector(56,0,16)),B=Me->GetActorLocation()+FRotator(0,Me->GetControlRotation().Yaw,0).RotateVector(FVector(16,24,4)),Run=B-A;
    Rope->SetWorldLocationAndRotation(A,Run.Rotation());Rope->SetWorldScale3D(FVector(Run.Size()/100,.42f,.42f));
}

// ---- the people ----
FVector AWorthItsSalt::Voice()
{
    const FLakePerson* P=Story->Words.IsEmpty()?nullptr:People.Find(Story->Speaker);return P&&P->Shown()?P->Feet():Me->GetActorLocation();
}
void AWorthItsSalt::Crowd(float Dt)
{
    const FVector Here=Me->GetActorLocation(),V=Voice();
    if((ShowLeft-=Dt)<=0&&Shown){Shown->SetVisibility(false);Shown=nullptr;}
    for(int32 I=0;I<Lamps.Num();++I){Lamps[I]->SetIntensity(Burn[I]*(1+.08f*FMath::Sin(Clock*11.3f+I)+.05f*FMath::Sin(Clock*23.1f+1)));Flames[I]->SetWorldRotation((Me->GetEye()->GetComponentLocation()-Flames[I]->GetComponentLocation()).Rotation());}
    if(!bSet)return;
    for(auto& P:People)if(P.Value.Shown()&&!Busy.Contains(P.Key))
    {
        const FVector F=P.Value.Feet();if(FVector::Dist2D(F,Here)>1400)continue;
        const FString& N=P.Key;if((N==TEXT("sosias")||N==TEXT("guard"))&&(Stage==EStage::Gate||Stage==EStage::Dyers)&&!(bAsks&&!bAround&&N==TEXT("sosias")))continue;
        P.Value.Face(FVector::Dist2D(V,F)<20?Here:V,Dt);
    }
    FLakePerson* E=Who(TEXT("eleazar"));
    if((Stage==EStage::Climb||Stage==EStage::Ledge)&&E)
    {
        // He goes ahead, and waits whenever his brother drops behind.
        const bool bDown=Stage==EStage::Ledge,bThere=bDown?Leg<0:Leg>Mouth,bHalts=FVector::Dist2D(E->Feet(),Here)>(bDown?520:640)||(bDown&&(Phase==1||Phase==2));
        if(bThere&&!bDown){if(E->Go(In3(1.7f,-1.7f),150,Dt)){Busy.Remove(TEXT("eleazar"));}}
        else if(bThere||bHalts){E->Act(TEXT("Idle"));E->Face(Here,Dt);}
        else if(E->Go(Step3(Leg),Me->GetVelocity().Size2D()>250?215:165,Dt,8))Leg+=bDown?-1:1;
    }
    if(Stage==EStage::Shed&&Phase==2)if(FLakePerson* A=Who(TEXT("avner")))if(A->Travel(*this,Paths,M({466,1351}),430,Dt,true))A->Hide(true);
    if(Stage==EStage::Knife&&Phase==6)if(FLakePerson* A=Who(TEXT("avner")))if(A->Travel(*this,Paths,M({466,1351}),430,Dt,true))A->Hide(true);
    if(Stage==EStage::Foot)if(FLakePerson* R=Who(TEXT("rebel"));R&&Blades)R->Face(Blades->GetComponentLocation(),Dt);
    if(Stage==EStage::Gate)
    {
        const FVector Road=On({763,1805}),Beach=On({781,1815});
        if(!(bAsks&&!bAround))Who(TEXT("sosias"))->Face(Road,Dt);
        Who(TEXT("guard"))->Face(FMath::Fmod(Clock,12.f)<7?Road:Beach,Dt);
    }
    // Those who are far behind him are put away.
    if(Stage>=EStage::Gate&&Stage<=EStage::Caught&&Gap(Cross)>7000)for(const TCHAR* Name:{TEXT("dead"),TEXT("kenaz"),TEXT("dead2"),TEXT("soldier"),TEXT("soldier2")})if(FLakePerson* P=Who(Name))P->Hide(true);
    if(Stage==EStage::Dyers)
    {
        FLakePerson* Igal=Who(TEXT("igal"));
        if(bRight&&Story->Holding(TEXT("Blades! He's got blades"))){if(FVector::Dist2D(Igal->Feet(),Here)<800&&Gap(Back)>150)Igal->Travel(*this,Paths,M(Back+FVector2D(-1.6,.4)),165,Dt);else{Igal->Act(TEXT("Idle"));Igal->Face(Here,Dt);}}
        if(bWrong)
        {
            if(Igal->Shown()&&Igal->Travel(*this,Paths,M({729.5,1853}),140,Dt))Igal->Hide(true);
            // Up the lane, a look round, and back again.
            FLakePerson* G=Who(TEXT("guard"));const FVector2D Ends[]={Lane,{741,1853.4}};
            if(Phase==0){if(G->Travel(*this,Paths,M(Ends[Step%2]),125,Dt)){Phase=1;Swing=4;}}else if((Swing-=Dt)<0){Phase=0;++Step;}
        }
    }
    if(Stage==EStage::Chase||Stage==EStage::Caught)
    {
        FLakePerson* G[]={Who(TEXT("sosias")),Who(TEXT("guard"))};
        if(Stage==EStage::Chase&&Phase==0)
        {
            Phase=1;for(int32 I=0;I<2;++I){Busy.Add(I?TEXT("guard"):TEXT("sosias"));G[I]->Hide(false);if(FVector::Dist2D(G[I]->Feet(),Here)>1000)G[I]->Stand(On(Lane+FVector2D(I*1.5,I*.9-.4)),180);}
            bLoose=true;Trail.Reset();
        }
        for(int32 I=0;I<2;++I)
        {
            G[I]->Hide(false);const float Far=FVector::Dist2D(G[I]->Feet(),Here);
            if(Far>125+I*35){if((Swing-=Dt)<0){Swing=.7f;for(FLakePerson* P:G)P->Bound=FVector2D(1e9,1e9);}G[I]->Travel(*this,Paths,Metres(Here),In<1.2f?0:600,Dt,true);}else{if(G[I]->Doing==TEXT("Run"))G[I]->Act(TEXT("Idle"));G[I]->Face(Here,Dt);}
        }
        if(FLakePerson* Igal=Who(TEXT("igal"));Igal&&bLoose&&Igal->Shown()&&In>.8f&&Igal->Travel(*this,Paths,M({722,1840}),400,Dt,true))Igal->Hide(true);
        if(FLakePerson* S=Who(TEXT("sheva")))S->Face(Here,Dt);
    }
}

// ---- the test's own player ----
void AWorthItsSalt::March(const TArray<FVector2D>& Way)
{
    const FVector Here=Me->GetActorLocation();Step=FMath::Min(Step,Way.Num()-1);while(Step<Way.Num()-1&&Gap(Way[Step])<130)++Step;
    const FVector To(Way[Step]*100,Here.Z);if(Gap(Way[Step])>40)Me->AddMovementInput((To-Here).GetSafeNormal2D());Gaze=To+(To-Here).GetSafeNormal2D()*300+FVector(0,0,40);
}
AWorthItsSalt::FHands AWorthItsSalt::Auto(float Dt)
{
    FHands H;AController* C=Me->GetController();if(!C||!bSet)return H;
    const FVector Here=Me->GetActorLocation();const bool bBeat=int32(In*5)!=int32((In-Dt)*5);
    static const FString Give=Plan(TEXT("LakeTablet="),TEXT("give")),Avner=Plan(TEXT("LakeAvner="),TEXT("run")),Cover=Plan(TEXT("LakeCover="),TEXT("fish")),Gate=Plan(TEXT("LakeGate="),TEXT("bluff")),Phrase=Plan(TEXT("LakePhrase="),TEXT("right"));
    static const bool bWater=Given(TEXT("LakeWater")),bLie=Given(TEXT("LakeLie")),bVisit=Given(TEXT("LakeHouse")),bSlow=Given(TEXT("LakeSlow"));
    if(Story->Choices.Num()&&bBeat&&int32(In*5)%(bPictures?8:2)==0)
    {
        // What was asked for, or else the first thing that has not been said, down to the last.
        const TMap<FString,const TCHAR*> Says={{TEXT("give"),TEXT("It's yours")},{TEXT("keep"),TEXT("staying with me")},{TEXT("earn"),TEXT("Earn it")},{TEXT("kill"),TEXT("Kill him")},{TEXT("run"),TEXT("Run. Leave")},{TEXT("walk"),TEXT("walk out")},
            {TEXT("fish"),TEXT("A fish seller")},{TEXT("salter"),TEXT("A salter's boy")},{TEXT("pilgrim"),TEXT("pilgrim's goods")},{TEXT("driver"),TEXT("Just a donkey driver")},{TEXT("bribe"),TEXT("Bribe")},{TEXT("bluff"),TEXT("Bluff")},{TEXT("distract"),TEXT("Distract")},{TEXT("beach"),TEXT("Go around")},
            {TEXT("right"),TEXT("Then it will keep")},{TEXT("wrong"),TEXT("Yes, from Magdala")}};
        const auto Find=[&](const TCHAR* Part){return Story->Choices.IndexOfByPredicate([Part](const FString& S){return S.Contains(Part);});};
        H.Pick=0;
        for(const FString& P:{Give,Cover,Gate,Phrase})if(const int32 I=Says.Contains(P)?Find(Says[P]):-1;I>=0)H.Pick=I;
        if(const int32 I=Find(bLie?TEXT("It's done."):TEXT("No. I let him go"));I>=0)H.Pick=I;
        if(const int32 I=Find(TEXT("Kill him"));I==0)H.Pick=FMath::Max(0,Find(Says[Avner]));
        if(const int32 I=Find(TEXT("Give him water"));I==0)H.Pick=bWater?0:1;
        if(Stage==EStage::Hill&&Story->Choices.Num()>2)H.Pick=0;
    }
    switch(Stage)
    {
    case EStage::Climb:case EStage::Cave:
        {
            const FLakePerson* E=Who(TEXT("eleazar"));int32 I=FMath::Min(Reached+1,Mouth);const FVector To=Stage==EStage::Cave||Reached>=Mouth?In3(1.2f,0):Step3(I);
            if((Stage==EStage::Cave||FVector::Dist2D(E->Feet(),Here)>240)&&FVector::Dist2D(To,Here)>30)Me->AddMovementInput((To-Here).GetSafeNormal2D(),.6f);
            Gaze=Stage==EStage::Cave?(FVector::Dist2D(Voice(),Here)<50?Who(TEXT("menahem"))->Feet():Voice())+FVector(0,0,145):E->Feet()+FVector(0,0,110);
        }
        break;
    case EStage::Magdala:
        {
            const bool bKnows=Goal.Contains(TEXT("sheds"));
            if(!bKnows){if(Gap(JetherAt)>200)Drive(M(JetherAt+FVector2D(.6,-1.4)));else Gaze=On(JetherAt)+FVector(0,0,145);H.bUse=bBeat&&Gap(JetherAt)<330&&!bAsks;}
            else if(bAsks)Gaze=On(JetherAt)+FVector(0,0,145);
            else if(bVisit&&(!bHouse||ShotAt>0)){if(Gap(NymphaAt)>270)Drive(M(NymphaAt+FVector2D(2.0,.95)));else Gaze=On(NymphaAt)+FVector(0,0,110);}
            else{Drive(M(ShedDoor));H.bUse=bBeat&&Gap(ShedDoor)<260;}
        }
        break;
    case EStage::Shed:
        if(Phase==3)Drive(M(ShedDoor+FVector2D(1.5,.6)));
        else{if(!bWoken||Gap(AvnerUp)>300)Drive(M(AvnerUp+FVector2D(1.9,.6)));if(bWoken&&Who(TEXT("avner")))Gaze=Who(TEXT("avner"))->Feet()+FVector(0,0,140);}
        break;
    case EStage::Knife:
        if(const FLakePerson* A=Who(TEXT("avner")))
        {
            Gaze=A->Feet()+FVector(0,0,bDone&&Phase==5?25:125);if(!bDone&&FVector::Dist2D(Here,A->Feet())>265)Me->AddMovementInput((A->Feet()-Here).GetSafeNormal2D());
            if(!Given(TEXT("LakeLose"))){H.bGuard=Phase==2;H.bStrike=Phase==3&&bBeat;}
        }
        break;
    case EStage::Foot:Gaze=(FVector::Dist2D(Voice(),Here)<50?Who(TEXT("menahem"))->Feet():Voice())+FVector(0,0,140);if(ShotAt>0&&Pack->IsVisible())Gaze=Donkey.Root->GetComponentLocation()+FVector(0,0,85);break;
    case EStage::Hill:
        if(Story->Holding(TEXT("Waste of water"))||Skin->IsVisible()){const FVector K=Who(TEXT("kenaz"))->Feet(),To=K+FRotator(0,Who(TEXT("kenaz"))->Yaw(),0).Vector()*240;if(FVector::Dist2D(To,Here)>70)Me->AddMovementInput((To-Here).GetSafeNormal2D());Gaze=K+FVector(0,0,150);H.bHold=true;}
        else if(!bAsks||Gap(Cross)>1150)March(Shore);
        else{Gaze=On(Cross)+FVector(0,0,190);}
        if(In<5&&!bAsks&&In>2.8f)Gaze=Donkey.Root->GetComponentLocation()+FVector(0,0,90);
        break;
    case EStage::Gate:
        if(bAround)
        {
            const FVector2D Waits(776.5,1799.5),Beside(779.2,1815),Round(779.3,1826);const float T=FMath::Fmod(Clock,12.f);
            if(Phase==0){March({Waits});if(Gap(Waits)<150&&T<.6f&&!bSlow){Phase=1;Step=0;}if(bSlow&&Gap(Waits)<150&&T>6.5f){Phase=1;Step=0;}}else March({Beside,Round});
        }
        else if(bPass&&Story->bOver)Drive(M({771.1,1827}));
        else if(Gap(SosiasAt)>330)March(Shore);
        else Gaze=(ShyLeft>0?On(JarsAt)+FVector(0,0,60):Who(TEXT("sosias"))->Feet()+FVector(0,0,145));
        break;
    case EStage::Dyers:
        if(bRight&&Story->Holding(TEXT("Blades! He's got blades"))){if(Gap(Back)>200)Drive(M(Back));else Gaze=Donkey.Root->GetComponentLocation()+FVector(0,0,80);H.bHold=Gap(Back)<300;}
        else if(bWrong&&!bLeft){if(bSlow)Gaze=On(Vats)+FVector(0,0,60);else if(Gap(Vats)>160)Drive(M(Vats));else Gaze=Who(TEXT("guard"))->Feet()+FVector(0,0,120);H.bHold=!bSlow&&Gap(Vats)<300&&Prompt.Contains(TEXT("Hold E"));}
        else if(!bAsks)Drive(M(IgalAt+FVector2D(2,0)));else Gaze=Who(TEXT("igal"))->Feet()+FVector(0,0,145);
        break;
    case EStage::Chase:if(In<1.6f)Gaze=Who(TEXT("sheva"))->Feet()+FVector(0,0,130);else if(!bSlow){Me->Burden=1.6f;Drive(M(Hills));}else Gaze=Who(TEXT("sosias"))->Feet()+FVector(0,0,130);break;
    case EStage::Caught:Gaze=Phase&&Who(TEXT("dositheos"))?Who(TEXT("dositheos"))->Feet()+FVector(0,0,150):Who(TEXT("sosias"))->Feet()+FVector(0,0,140);break;
    case EStage::Return:Gaze=(FVector::Dist2D(Voice(),Here)<50?Who(TEXT("menahem"))->Feet():Voice())+FVector(0,0,145);break;
    case EStage::Ledge:
        {
            const FLakePerson* E=Who(TEXT("eleazar"));const FVector To=Step3(FMath::Max(Reached-1,0));
            if(FVector::Dist2D(E->Feet(),Here)>260)Me->AddMovementInput((To-Here).GetSafeNormal2D(),.6f);Gaze=E->Feet()+FVector(0,0,130);
        }
        break;
    default:break;
    }
    if(!Gaze.IsZero()){FRotator To=(Gaze-Me->GetEye()->GetComponentLocation()).Rotation();To.Pitch=FMath::Clamp(To.Pitch,-52.f,45.f);C->SetControlRotation(FMath::RInterpTo(C->GetControlRotation(),To,Dt,5));}
    if(In>260){UE_LOG(LogTemp,Error,TEXT("NIGHT stuck in %s at %.1f,%.1f z %.0f waiting for '%s', step %d"),StageName[int32(Stage)],Here.X/100,Here.Y/100,Here.Z,*Story->Held,Step);FPlatformMisc::RequestExit(false);In=-1e6;}
    return H;
}
void AWorthItsSalt::Tick(float Dt)
{
    Super::Tick(Dt);
    if(!Me)return;
    Dt=FMath::Min(Dt,.1f);Clock+=Dt;In+=Dt;CardLeft-=Dt;HintLeft-=Dt;Timing();Fade=0;
    const FHands H=Read(Dt);
    if(H.Pick>=0&&bSet)Story->Pick(H.Pick);
    if(bSet&&(Dark<.6f||Stage==EStage::Done))Story->Tick(Dt,H.bNext);
    Play(H,Dt);
    if(!IsValid(this)||IsActorBeingDestroyed())return;
    Crowd(Dt);Lead(Dt);Shine(Dt);
    if(HintLeft>0&&Story->Choices.Num()==0)Prompt=Prompt.IsEmpty()?Hint:Hint+TEXT("          ")+Prompt;
    Dark=FMath::FInterpConstantTo(Dark,Fade,Dt,.9f);
    if(ShotAt>0&&In>ShotAt&&bSet){ShotAt=-1;Shot(StageName[int32(Stage)]);}
}
