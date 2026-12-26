#pragma once
#include "CoreMinimal.h"
#include "LakeScene.h"
#include "BorrowedTime.generated.h"

/** Ten or twenty from Ishmael of Chorazin, and a mark under words nobody reads out. */
UCLASS()
class ABorrowedTime : public ALakeScene
{
    GENERATED_BODY()
protected:
    virtual const TCHAR* Title() const override {return TEXT("Borrowed Time");}
    virtual TArray<const TCHAR*> Names() const override {return {TEXT("Table")};}
    virtual void Begins() override;
    virtual void Arrange() override;
    virtual void Play(const FHands& H,float Dt) override;
    virtual void Plays(FHands& H,float Dt) override;
    virtual FString Outcome() const override;
};
