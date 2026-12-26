#include "BorrowedTime.h"
#include "LakeRegion.h"
#include "LakeStory.h"
#include "Townsfolk.h"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/PlayerController.h"

namespace
{
    // Metres on the lake map. The awning, the table and the stools are in the map itself.
    const FVector2D HisM(1060.3,137.5),MineM(1057.9,136.5),TableM(1059,137.5);
}
void ABorrowedTime::Begins()
{
    Holds(TEXT("Purse"),FTransform(FRotator(0,40,0),FVector(56,13,-25)));
}
void ABorrowedTime::Arrange()
{
    Light=TownSky(10.5f);const FVector2D Side=Map(HisM.X,HisM.Y),Mine=Map(MineM.X,MineM.Y),On=Map(TableM.X,TableM.Y);
    Set(TEXT("Stool"),Side,Mine);Set(TEXT("Stool"),Mine,Side);FLakePerson& I=Bring(TEXT("ishmael"),TEXT("Cook"),TEXT("Pallu"),Side,Mine,{TEXT("Sit")});Sits(I,Side,Mine);
    Set(TEXT("Ledger"),On+(Side-On)*.25f,Side,63);Set(TEXT("MoneyBox"),Map(1059.3,137.9),Mine,62);
    Put(Mine,I.Feet()+FVector(0,0,112));Me->bSeated=true;Down=46;Says(TEXT("Ishmael's table, in the square at Chorazin"));
}
void ABorrowedTime::Play(const FHands& H,float Dt)
{
    if(Phase==0&&In>1.3f){Phase=1;Story->Begin(TEXT("bt_offer"),{});bQuiet=false;ShotAt=In+1.5f;}
    if(Phase==1&&Story->Words.Contains(TEXT("Your mark")))
    {
        // The sheet, and the pen beside it.
        Phase=2;const FVector2D On=Map(TableM.X,TableM.Y),Mine=Map(MineM.X,MineM.Y);Set(TEXT("Record"),On+(Mine-On)*.22f,Mine,64);
    }
    if(Phase==2&&(Story->Words.Contains(TEXT("A pleasure"))||Story->Words.Contains(TEXT("every man signs"))))Shows(TEXT("Purse"),true);
    if(Phase>=1&&Rested(2.4f)){bRefused=Story->Number(TEXT("bt_borrowed"))==0;Shows(TEXT("Purse"),false);Ends(11.2f,bRefused?TEXT("His table is always there"):nullptr);}
}
FString ABorrowedTime::Outcome() const {return FString::Printf(TEXT("borrowed %d"),Story->Number(TEXT("bt_borrowed")));}
void ABorrowedTime::Plays(FHands& H,float Dt){Eyes(TEXT("ishmael"));if(Story->Words.Contains(TEXT("Your mark")))Gaze=Spot(Map(TableM.X,TableM.Y))+FVector(0,0,78);}
