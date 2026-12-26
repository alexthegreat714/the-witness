#pragma once
#include "CoreMinimal.h"
#include "LakeScene.h"
#include "KnockAtTheDoor.generated.h"

/** The night the soldiers go from house to house with a list, and the carter is on it. */
UCLASS()
class AKnockAtTheDoor : public ALakeScene
{
    GENERATED_BODY()
protected:
    virtual const TCHAR* Title() const override {return TEXT("A Knock at the Door");}
    virtual TArray<const TCHAR*> Names() const override {return {TEXT("Warned"),TEXT("Street"),TEXT("Door"),TEXT("Lead"),TEXT("Taken"),TEXT("Dawn")};}
    virtual void Begins() override;
    virtual void Arrange() override;
    virtual void Play(const FHands& H,float Dt) override;
    virtual void Plays(FHands& H,float Dt) override;
    virtual FString Outcome() const override;
private:
    /** Men with a torch between them, who go from place to place. */
    struct FSquad{TArray<FVector2D> Way;TArray<const TCHAR*> Men;int32 At=0,Lit=-1;float Rest=0;bool bLoops=false,bDone=false;};
    void Musters();
    void Rounds(float Dt,float Pace);
    void Follows(float Dt);
    bool Seen(float Dt,const TArray<FLakePerson*>& Too);
    TArray<FSquad> Squads;
    TArray<FVector2D> Trod;
    TArray<FVector2D> Places;
    int32 Hid=-1,Spotted=0;
    bool bLow=false,bTaken=false,bTorches=false;
};
