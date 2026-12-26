#pragma once
#include "CoreMinimal.h"
#include "LakeScene.h"
#include "HalfwayThere.generated.h"

/** The last of Act 1: he sees a potter's family as far as the Jordan with the Passover crowd. At the ford two children go into the river. */
UCLASS()
class AHalfwayThere : public ALakeScene
{
    GENERATED_BODY()
protected:
    virtual const TCHAR* Title() const override {return TEXT("Halfway There");}
    virtual TArray<const TCHAR*> Names() const override {return {TEXT("Start"),TEXT("Road"),TEXT("Rest"),TEXT("Ford"),TEXT("River"),TEXT("After"),TEXT("Farewell"),TEXT("Climb")};}
    virtual void Begins() override;
    virtual void Arrange() override;
    virtual void Play(const FHands& H,float Dt) override;
    virtual void Plays(FHands& H,float Dt) override;
    virtual FString Outcome() const override;
private:
    /** One of the two in the water: where he is, and whether he is afloat, held, on the bank, or lost. */
    struct FChild{const TCHAR* Name;FVector At=FVector::ZeroVector;int32 Is=0;float S=0;};
    enum{Ashore,Adrift,InArms,Lost};
    void Family(float Dt,float Pace);
    void River(const FHands& H,float Dt);
    /** The river's own line, by metres down from the ford, and which way it runs. */
    FVector Down0(float S,float Side=0) const;
    FVector Runs(const FVector& At) const;
    float Along(const FVector& At) const;
    TArray<FVector> Line,Flood;
    FLakeBeast Ass;
    FChild Avi,Girl;
    /** How far along the road the family is, how long until somebody says something, and what the test does. */
    float S=0,Call=3,Deep=0,Kneels=0,CarryStart=0;
    int32 Barks=0,Edge=0;
    bool bWaits=false;
};
