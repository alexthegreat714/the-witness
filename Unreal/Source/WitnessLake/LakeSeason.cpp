#include "LakeSeason.h"
#include "LakeMission.h"
#include "LakeStory.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "EngineUtils.h"
#include "Kismet/KismetMaterialLibrary.h"
#include "Materials/MaterialParameterCollection.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "UObject/UObjectIterator.h"

namespace
{
    // How much of the summer shows on what grows low, by the first letters of its name; the longest that fits. M_TownLeaf reads it as its first custom number. The ground and the far hills take theirs from Season.
    struct FDries{const TCHAR* Name;float How;};
    const FDries Dries[]={{TEXT("SM_Grass"),1},{TEXT("SM_Barley"),1},{TEXT("SM_Weeds"),1},{TEXT("SM_ShrubBurnet"),.85f},{TEXT("SM_ShrubBroom"),.6f},{TEXT("SM_Shrub"),.35f},{TEXT("SM_ShrubOleander"),0},{TEXT("SM_ShrubTamarisk"),0}};
    float Share(const UPrimitiveComponent& C)
    {
        const UStaticMeshComponent* M=Cast<UStaticMeshComponent>(&C);if(!M||!M->GetStaticMesh())return 0;
        const FString Name=M->GetStaticMesh()->GetName();int32 Fits=0;float How=0;
        for(const FDries& D:Dries)if(const int32 N=FCString::Strlen(D.Name);N>Fits&&Name.StartsWith(D.Name)){Fits=N;How=D.How;}
        return How;
    }
}
void FLakeSeason::Tick(UWorld& World,float Dt)
{
    if((Look-=Dt)>0)return;
    Look=1;static const bool bTold=FParse::Param(FCommandLine::Get(),TEXT("LakeSummer"));float Dry=bTold;if(!bTold)for(TActorIterator<ALakeMission> It(&World);It;++It){if(It->Story&&It->Story->Past.Contains(TEXT("Halfway There")))Dry=1;break;}
    if(Dry==Set)return;
    int32 Many=0;Set=Dry;
    if(UMaterialParameterCollection* C=LoadObject<UMaterialParameterCollection>(nullptr,TEXT("/Game/LakeRegion/Season.Season")))UKismetMaterialLibrary::SetScalarParameterValue(&World,C,TEXT("Dry"),Dry);else UE_LOG(LogTemp,Error,TEXT("TOWN the ground knows no season"));
    for(TObjectIterator<UPrimitiveComponent> It;It;++It)if(It->GetWorld()==&World)if(const float How=Share(**It);How>0){It->SetCustomPrimitiveDataFloat(0,Dry*How);++Many;}
    UE_LOG(LogTemp,Display,TEXT("TOWN %s on %d things"),Dry>0?TEXT("summer"):TEXT("spring"),Many);
}
