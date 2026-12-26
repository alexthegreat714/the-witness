#pragma once
#include "CoreMinimal.h"
#include "LakeScene.h"
#include "DrinksAreOnMe.generated.h"

/** The stranger who buys the wine: after him along the Tiberias road, and his satchel out from under his head at the inn. */
UCLASS()
class ADrinksAreOnMe : public ALakeScene
{
    GENERATED_BODY()
protected:
    virtual const TCHAR* Title() const override {return TEXT("Drinks Are on Me");}
    virtual TArray<const TCHAR*> Names() const override {return {TEXT("Harbor"),TEXT("Road"),TEXT("Inn"),TEXT("Flight"),TEXT("List")};}
    virtual void Begins() override;
    virtual void Arrange() override;
    virtual void Play(const FHands& H,float Dt) override;
    virtual void Plays(FHands& H,float Dt) override;
    virtual FString Outcome() const override;
private:
    void Follows(const FHands& H,float Dt);
    void Creeps(const FHands& H,float Dt);
    void Wakes();
    void Flees(const FHands& H,float Dt);
    struct FSleeper{FVector2D Middle,Head;};
    TArray<FSleeper> Sleepers;
    TArray<FVector> Line;
    float S=0,Turns=0,Glance=0,Stir=0,Pulls=0;
    int32 Barks=0,Touched=0,Seen0=0;
    bool bHas=false,bWoke=false;
};
