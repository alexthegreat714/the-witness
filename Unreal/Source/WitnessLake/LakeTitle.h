#pragma once
#include "CoreMinimal.h"
#include "LakeMission.h"
#include "LakeTitle.generated.h"

/** What he sees first: the lake before sunrise, and whether to go on from where he was or begin again. */
UCLASS()
class ALakeTitle : public ALakeMission
{
    GENERATED_BODY()
public:
    virtual void BeginPlay() override;
    virtual void Tick(float Dt) override;
    /** While he reads who made what the game stands on. */
    bool bCredits=false;
private:
    void Offers();
    int32 Goes=-1;
    bool bSeen=false;
};
