#pragma once
#include "CoreMinimal.h"
#include "LakeScene.h"
#include "HarvestIsPast.generated.h"

/** The morning after the fire: who is at the table, and who goes. */
UCLASS()
class AHarvestIsPast : public ALakeScene
{
    GENERATED_BODY()
protected:
    virtual const TCHAR* Title() const override {return TEXT("The Harvest Is Past");}
    virtual TArray<const TCHAR*> Names() const override {return {TEXT("Morning"),TEXT("Shed"),TEXT("Parting")};}
    virtual void Begins() override;
    virtual void Arrange() override;
    virtual void Play(const FHands& H,float Dt) override;
    virtual void Plays(FHands& H,float Dt) override;
    virtual FString Outcome() const override;
private:
    /** What the family has put by over the summer, in denarii. */
    int32 Pot() const;
    bool bTamar=false,bHanan=false,bHolds=false;
    float Close=0;
};
