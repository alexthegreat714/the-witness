#pragma once
#include "CoreMinimal.h"
#include "LakeScene.h"
#include "NobodyHome.generated.h"

/** A wife and three children, out of the town before the soldiers come for them, to where nobody looks. */
UCLASS()
class ANobodyHome : public ALakeScene
{
    GENERATED_BODY()
protected:
    virtual const TCHAR* Title() const override {return TEXT("Nobody Home");}
    virtual TArray<const TCHAR*> Names() const override {return {TEXT("Rocks"),TEXT("House"),TEXT("Road"),TEXT("Hut")};}
    virtual void Begins() override;
    virtual void Arrange() override;
    virtual void Play(const FHands& H,float Dt) override;
    virtual void Plays(FHands& H,float Dt) override;
    virtual FString Outcome() const override;
private:
    void Family(float Dt);
    void Walk0(const FHands& H,float Dt);
    void Child(FLakePerson& P,FVector2D At,FVector2D Feet);
    TArray<FVector> Way;
    TArray<FVector2D> Trod;
    float Behind=0,Far=0,Swapped=0;
    int32 Told=0,Caught=0;
    bool bComes=false,bPast=false,bLow=false;
};
