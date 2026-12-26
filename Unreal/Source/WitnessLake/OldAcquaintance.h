#pragma once
#include "CoreMinimal.h"
#include "LakeScene.h"
#include "OldAcquaintance.generated.h"

/** The same man behind him all day. He leads him up to the olives at dusk, comes round behind him, and finds out who pays him. */
UCLASS()
class AOldAcquaintance : public ALakeScene
{
    GENERATED_BODY()
protected:
    virtual const TCHAR* Title() const override {return TEXT("Old Acquaintance");}
    virtual TArray<const TCHAR*> Names() const override {return {TEXT("Market"),TEXT("Grove"),TEXT("Knives"),TEXT("Down")};}
    virtual void Begins() override;
    virtual void Arrange() override;
    virtual void Play(const FHands& H,float Dt) override;
    virtual void Plays(FHands& H,float Dt) override;
    virtual FString Outcome() const override;
private:
    void Followed(float Dt);
    void Prowls(const FHands& H,float Dt);
    TArray<FVector2D> Trail;
    TArray<FLakeFoe> Foes;
    FVector2D Last=FVector2D::ZeroVector,LookedAt=FVector2D(1e9,1e9),Hidden=FVector2D::ZeroVector;
    float Walked=0,Watched=0,Rests=0;
    int32 Looks=0,Leg=0;
    bool bBehind=false,bTold=false;
};
