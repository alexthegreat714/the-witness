#pragma once
#include "CoreMinimal.h"
#include "LakeScene.h"
#include "TwoOrThreeWitnesses.generated.h"

/** An old boatwright who saw the rope-maker in his yard, the men who come for him in the night, and what the elders make of it. */
UCLASS()
class ATwoOrThreeWitnesses : public ALakeScene
{
    GENERATED_BODY()
protected:
    virtual const TCHAR* Title() const override {return TEXT("Two or Three Witnesses");}
    virtual TArray<const TCHAR*> Names() const override {return {TEXT("Court"),TEXT("Boatyard"),TEXT("Night"),TEXT("Yard"),TEXT("Door"),TEXT("Hurt"),TEXT("Hearing")};}
    virtual void Begins() override;
    virtual void Arrange() override;
    virtual void Play(const FHands& H,float Dt) override;
    virtual void Plays(FHands& H,float Dt) override;
    virtual FString Outcome() const override;
private:
    void Comes(float Dt);
    void Bars(const FHands& H,float Dt);
    TArray<FLakeFoe> Foes;
    TWeakObjectPtr<UStaticMeshComponent> Leaf,Bolt;
    FTransform Shut;
    FString Way;
    float Holdout=1,Breath=1,Heave=0,Jolt=0;
    int32 Heaves=0;
    bool bLeaves=false;
};
