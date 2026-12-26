#pragma once
#include "CoreMinimal.h"
#include "LakeScene.h"
#include "NoQuestionsAsked.h"
#include "DryRun.generated.h"

/** Twenty sacks of grain for Hippos, and Herod's boat out on the lake. */
UCLASS()
class ADryRun : public ALakeScene
{
    GENERATED_BODY()
protected:
    virtual const TCHAR* Title() const override {return TEXT("Dry Run");}
    virtual TArray<const TCHAR*> Names() const override {return {TEXT("Landing"),TEXT("Crossing"),TEXT("Dumped"),TEXT("Drifted"),TEXT("Decoy"),TEXT("Hippos")};}
    virtual void Begins() override;
    virtual void Arrange() override;
    virtual void Play(const FHands& H,float Dt) override;
    virtual void Plays(FHands& H,float Dt) override;
    virtual FString Outcome() const override;
private:
    void Loads(const FHands& H,float Dt);
    void Crews(float Dt);
    void Fails(const TCHAR* Why);
    void Lantern(float Dt);
    void Away0(float Dt,float Pace);
    float Off() const {return FVector::Dist2D(Patrol.Hull.Pos,Ship?Ship->Hull.Pos:Flat.Hull.Pos)/100;}
    FReedLanding Bed;
    FLakeBoat Flat,Patrol,Skiff;
    TArray<TWeakObjectPtr<UStaticMeshComponent>> Sacks;
    TWeakObjectPtr<UPointLightComponent> Lit;
    TWeakObjectPtr<UDynamicMeshComponent> Flare;
    FString Way;
    float Heavy=2,Lead=0,Pull0=0;
    int32 Borne=0,Dumped=0,Caught0=0;
    bool bSack=false;
};
