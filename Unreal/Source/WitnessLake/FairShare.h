#pragma once
#include "CoreMinimal.h"
#include "LakeScene.h"
#include "NoQuestionsAsked.h"
#include "FairShare.generated.h"

/** The three baskets that are never written down: the watch in the reeds, and the fight from one boat to the other. */
UCLASS()
class AFairShare : public ALakeScene
{
    GENERATED_BODY()
protected:
    virtual const TCHAR* Title() const override {return TEXT("Fair Share");}
    virtual TArray<const TCHAR*> Names() const override {return {TEXT("Evening"),TEXT("Reeds"),TEXT("Boats"),TEXT("Caught"),TEXT("Yair")};}
    virtual void Begins() override;
    virtual void Arrange() override;
    virtual void Play(const FHands& H,float Dt) override;
    virtual void Plays(FHands& H,float Dt) override;
    virtual FString Outcome() const override;
private:
    void Seats(float Dt);
    void Shouts(int32 Which);
    FReedLanding Bed;
    FLakeBoat Skiff,Ours,Buyer;
    TArray<TWeakObjectPtr<UStaticMeshComponent>> Baskets;
    TArray<FLakeFoe> Foes;
    int32 Tries=0;
    float Over=0,Slide0=0;
    bool bHeld=false,bSwims0=false,bShouted=false;
};
