#pragma once
#include "CoreMinimal.h"
#include "LakeScene.h"
#include "DayJob.generated.h"

/** A day's work, or a night's, for pay: stone for the synagogue, nets to mend, a place in Nebat's boat, or sacks for Hippos. */
UCLASS()
class ADayJob : public ALakeScene
{
    GENERATED_BODY()
public:
    /** haul, nets, crew or cargo. */
    static bool Knows(const FString& Job){return Job==TEXT("haul")||Job==TEXT("nets")||Job==TEXT("crew")||Job==TEXT("cargo");}
protected:
    virtual const TCHAR* Title() const override;
    virtual TArray<const TCHAR*> Names() const override {return {TEXT("Work"),TEXT("Paid")};}
    virtual void Begins() override;
    virtual void Arrange() override;
    virtual void Play(const FHands& H,float Dt) override;
    virtual void Plays(FHands& H,float Dt) override;
    virtual FString Outcome() const override;
private:
    void Hauls(const FHands& H,float Dt);
    void Mends(const FHands& H,float Dt);
    void Fishes(const FHands& H,float Dt);
    void Ferries(const FHands& H,float Dt);
    /** Said with a sound of his own effort: how the last pull went. */
    void Tell0(const TCHAR* Words){Hint=Words;HintLeft=2.2f;}
    FString Job;
    FLakeBoat Boat,Watch;
    FVector Beacon=FVector::ZeroVector,Post=FVector::ZeroVector;
    TWeakObjectPtr<UPointLightComponent> Lit;
    TWeakObjectPtr<UDynamicMeshComponent> Flare;
    TArray<TWeakObjectPtr<UStaticMeshComponent>> Stock;
    float Breath=0,Pull0=0,Strain=0,Mark=0,Beam=1;
    int32 Done=0,Good=0,Torn=0,Pay=0,Lost=0;
    bool bLoad=false,bSpent=false,bHeld=false;
};
