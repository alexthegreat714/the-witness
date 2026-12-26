#pragma once
#include "CoreMinimal.h"
#include "LakeScene.h"
#include "OneNightOnly.generated.h"

/** The night of the fire. Where he goes when the smoke goes up is the road he is on, and nobody tells him so. */
UCLASS()
class AOneNightOnly : public ALakeScene
{
    GENERATED_BODY()
protected:
    virtual const TCHAR* Title() const override {return TEXT("One Night Only");}
    virtual TArray<const TCHAR*> Names() const override {return {TEXT("Evening"),TEXT("Smoke"),TEXT("Raid"),TEXT("Records"),TEXT("Counting"),TEXT("Lane"),TEXT("Wall"),TEXT("Escape"),TEXT("Rocks"),TEXT("Harbor"),TEXT("Rowing"),TEXT("Informer"),TEXT("Dawn")};}
    virtual void Begins() override;
    virtual void Arrange() override;
    virtual void Play(const FHands& H,float Dt) override;
    virtual void Plays(FHands& H,float Dt) override;
    virtual FString Outcome() const override;
private:
    FLakePerson& Eleazar(FVector2D At,FVector2D Faces);
    FLakePerson& Tamar(FVector2D At,FVector2D Faces);
    /** Fire at a place, with its light. */
    void Burns(const FVector& Foot,float Wide,float High,float Candelas);
    /** The storehouse burning, seen from the town. */
    void Blaze();
    /** People with water jars, all going one way. */
    void Runs(std::initializer_list<FVector2D> Line,int32 Count,float Wide);
    void Shouts(int32 Which);
    void Sister(float Dt);
    void Sleeper(float Dt);
    FLakeBoat Ours;
    TArray<FLakeFoe> Foes,Friends;
    TArray<FVector2D> Trod;
    FString Informer;
    int32 Said=0,Beaten=0;
    float Breath=1,Over=0;
    bool bLaw=false,bOut=false,bLit=false,bCarries=false,bLow=false,bLost=false,bTorch=false,bKills=false,bSplash=false;
    int32 Shy=0;
};
