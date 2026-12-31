#pragma once
#include "CoreMinimal.h"
#include "LakeScene.h"
#include "LakeFacial.h"
#include "HarvestIsPast.generated.h"

/** A private family pose. Keep the scene clock and bones off each other's threads. */
UCLASS(Transient,NotBlueprintable)
class UHarvestPose : public ULakeIdle
{
    GENERATED_BODY()
public:
    bool bResting=false;
    float Breath=0,Effort=0;
protected:
    virtual FAnimInstanceProxy* CreateAnimInstanceProxy() override;
};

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
    float Close=0,Rising=-1,Attempt=0;
};
