#pragma once
#include "CoreMinimal.h"
#include "LakeScene.h"
#include "BehindClosedDoors.generated.h"

/** An hour with Tamar in the tax farmer's kitchen yard, what he hears under a window on the way out, and Abiud taken at dawn. */
UCLASS()
class ABehindClosedDoors : public ALakeScene
{
    GENERATED_BODY()
protected:
    virtual const TCHAR* Title() const override {return TEXT("Behind Closed Doors");}
    virtual TArray<const TCHAR*> Names() const override {return {TEXT("Gate"),TEXT("Yard"),TEXT("Window"),TEXT("Dawn"),TEXT("Refused")};}
    virtual void Begins() override;
    virtual void Arrange() override;
    virtual void Play(const FHands& H,float Dt) override;
    virtual void Plays(FHands& H,float Dt) override;
    virtual FString Outcome() const override;
private:
    void Water(const FHands& H,float Dt);
    void Taken(const FHands& H,float Dt);
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Full;
    int32 Poured=0,Step=0;
    float Sips=0;
    bool bJar=false,bWater=false,bIn=false;
};
