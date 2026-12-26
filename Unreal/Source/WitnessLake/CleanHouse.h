#pragma once
#include "CoreMinimal.h"
#include "LakeScene.h"
#include "CleanHouse.generated.h"

/** The blades under the old winepress, moved in one night before the soldiers come for them. */
UCLASS()
class ACleanHouse : public ALakeScene
{
    GENERATED_BODY()
protected:
    virtual const TCHAR* Title() const override {return TEXT("Clean House");}
    virtual TArray<const TCHAR*> Names() const override {return {TEXT("Booth"),TEXT("Shore"),TEXT("Winepress"),TEXT("Sweep"),TEXT("Evening")};}
    virtual void Begins() override;
    virtual void Arrange() override;
    virtual void Play(const FHands& H,float Dt) override;
    virtual void Plays(FHands& H,float Dt) override;
    virtual FString Outcome() const override;
private:
    void Moves(const FHands& H,float Dt);
    void Mutters(int32 Which);
    void Loads(int32 Many);
    FLakeBeast Ass;
    TArray<TWeakObjectPtr<UStaticMeshComponent>> Heap,Slung;
    int32 Loaded=0,Leg=0,Seen0=0,Put0=0,Brays=0,Hole=-1;
    float Bray=0,Rests=0,Pull=0,Ears=0;
    bool bLeads=false,bLow=false,bNear=false;
};
