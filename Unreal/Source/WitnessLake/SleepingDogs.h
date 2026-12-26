#pragma once
#include "CoreMinimal.h"
#include "LakeScene.h"
#include "SleepingDogs.generated.h"

/** Who talked: the new silver in the town, and the two who meet among the tombs at night. */
UCLASS()
class ASleepingDogs : public ALakeScene
{
    GENERATED_BODY()
protected:
    virtual const TCHAR* Title() const override {return TEXT("Sleeping Dogs");}
    virtual TArray<const TCHAR*> Names() const override {return {TEXT("Silver"),TEXT("Tombs"),TEXT("Chase"),TEXT("Hill")};}
    virtual void Begins() override;
    virtual void Arrange() override;
    virtual void Play(const FHands& H,float Dt) override;
    virtual void Plays(FHands& H,float Dt) override;
    virtual FString Outcome() const override;
private:
    void Silver(const FHands& H,float Dt);
    void Waits(const FHands& H,float Dt);
    void Chased(const FHands& H,float Dt);
    void Heard();
    TArray<FLakeFoe> Foes;
    FLakeBeast Ass;
    TArray<TPair<FVector2D,const TCHAR*>> Signs;
    bool bShiphrah=false,bHeard=false,bCaught=false,bHides=false;
    float Hidden=0,Apart=0;
    int32 Found=0;
};
