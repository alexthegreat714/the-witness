#include "Engine/AssetManager.h"
#include "Engine/StreamableManager.h"
#include "UObject/ObjectKey.h"

// The instanced trader remains in the crowd until the close actor is ready.
// Keep one streaming handle per local stall, never a callback into a dweller.
namespace LakeTraderStream
{
    static FSoftObjectPath ObjectPath(const FString& Package)
    {
        return FSoftObjectPath(Package+TEXT(".")+FPackageName::GetShortName(Package));
    }
    template<class T> static T* Resident(const FString& Package)
    {
        return Cast<T>(ObjectPath(Package).ResolveObject());
    }

    struct FLook
    {
        TSharedPtr<FStreamableHandle> Ticket;
        FString Dye;
        double Start=0;
        bool bFailed=false;
        bool bArrival=false;

        void Request(const FDweller& D,const TCHAR* Kind,FString Cloth,bool bForeground=false)
        {
            TRACE_CPUPROFILER_EVENT_SCOPE(LakeTrader_Request);
            Start=FPlatformTime::Seconds();
            Dye=MoveTemp(Cloth);
            TArray<FSoftObjectPath> Paths;
            const auto Add=[&Paths](const FString& Package)
            {
                Paths.AddUnique(ObjectPath(Package));
            };
            Add(FString::Printf(TEXT("/Game/FirstCatch/Villagers/SKM_%s_Tunic"),Kind));
            Add(FString::Printf(TEXT("/Game/FirstCatch/Villagers/A_%s_Idle"),Kind));
            Add(FString::Printf(TEXT("/Game/FirstCatch/Villagers/A_%s_Walk"),Kind));
            if(D.Name==TEXT("Chelub"))Add(FString::Printf(TEXT("/Game/FirstCatch/Villagers/A_%s_Sit"),Kind));
            Add(TEXT("/Game/FirstCatch/Villagers/M_AvnerLinen"));
            if(FPackageName::DoesPackageExist(Dye))Add(Dye);
            Add(TEXT("/Game/LakeRegion/Capernaum/SM_Stool"));
            if(D.Work==TEXT("fishmonger"))
            {
                Add(TEXT("/Game/LakeRegion/Capernaum/SM_FishSmall"));
                Add(TEXT("/Game/LakeRegion/Capernaum/SM_SternBoard"));
            }
            else if(D.Work.Contains(TEXT("oil"))||D.Work.Contains(TEXT("wine")))
                Add(TEXT("/Game/LakeRegion/Capernaum/SM_SealedJar"));
            else if(D.Work.Contains(TEXT("grain"))||D.Work==TEXT("potter"))
                Add(TEXT("/Game/LakeRegion/Capernaum/SM_BowlFull"));
            if(!FParse::Param(FCommandLine::Get(),TEXT("LakeSimpleTraders")))
            {
                Add(FString::Printf(TEXT("/Game/MetaHumans/%s/Face/SKM_%s_FaceMesh"),Kind,Kind));
                Add(FString::Printf(TEXT("/Game/MetaHumans/%s/Body/Materials/MI_Body_Baked_VT"),Kind));
                // Nahum borrows fitted cards from two other rigs. Native
                // cards already have a separate asynchronous install path.
                if(D.Name==TEXT("Nahum")&&D.Kind==4)
                {
                    const auto Cards=[&Add](const TCHAR* Donor,const TCHAR* Style)
                    {
                        Add(FString::Printf(TEXT("/Game/MetaHumans/%s/Face/SKM_%s_FaceMesh"),Donor,Donor));
                        Add(FString::Printf(TEXT("/Game/MetaHumans/%s/Grooms/%s_CardsMesh_Group0_LOD0"),Donor,Style));
                        Add(FString::Printf(TEXT("/Game/LakeRegion/People/MI_%s_%s"),Donor,Style));
                    };
                    Cards(TEXT("Salter"),TEXT("Hair_M_Layered"));
                    Cards(TEXT("Cook"),TEXT("Beard_S_Full"));
                    Cards(TEXT("Cook"),TEXT("Mustache_S_Full"));
                    Cards(TEXT("Cook"),TEXT("Eyebrows_M_Unruly"));
                }
            }
            const auto Priority=bForeground?FStreamableManager::AsyncLoadHighPriority:FStreamableManager::DefaultAsyncLoadPriority;
            Ticket=UAssetManager::GetStreamableManager().RequestAsyncLoad(MoveTemp(Paths),FStreamableDelegateWithHandle(),Priority);
            bFailed=!Ticket.IsValid();
            bArrival=bForeground&&!bFailed;
            if(bFailed)UE_LOG(LogTemp,Warning,TEXT("TOWN stream unavailable for %s"),*D.Name);
        }
    };

    // The roster is fixed for the lifetime of ATownsfolk. Key by actor to
    // separate PIE worlds, then by roster index to allow shared names.
    using FRoster=TMap<int32,FLook>;
    static TMap<FObjectKey,FRoster> Rosters;
}
