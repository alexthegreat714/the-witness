#pragma once
#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "LakeSound.generated.h"
class UAudioComponent;class USoundBase;class USoundAttenuation;class ALakeMission;class ALakeWalker;

/** Plays a sound from /Game/Sound by its name, or one of them if there are several of a kind. With no place it is heard close to. */
void LakeHear(const UObject* Of,const TCHAR* Name,const FVector& At=FVector::ZeroVector,float Loud=1);

/** What there is to hear by the lake: the land round him, his own feet, the beasts of the town, and a little music. It watches the mission and is told only of blows and the like. */
UCLASS()
class ULakeSound : public UTickableWorldSubsystem
{
    GENERATED_BODY()
public:
    virtual void Tick(float Dt) override;
    virtual TStatId GetStatId() const override;
    virtual bool DoesSupportWorldType(const EWorldType::Type Type) const override {return Type==EWorldType::Game;}
    void Hear(const TCHAR* Name,const FVector& At,float Loud);
    /** 0 none, 1 half, 2 all of it. Kept with the player's settings. */
    void Turn(int32 To);
    int32 Loudness() const {return Level;}
private:
    USoundBase* Find(const FString& Name);
    /** A loop that eases towards how loud it should be, and stops when it is nothing. */
    void Layer(const TCHAR* Name,float Loud,float Dt,float Ease=.5f,const FVector& At=FVector::ZeroVector);
    void Around(const ALakeMission& M,const ALakeWalker& Me);
    void Feet(const ALakeWalker& Me,float Dt);
    void Beasts(const ALakeMission& M,const FVector& Me,float Dt);
    void Music(const ALakeMission& M,float Dt);
    USoundAttenuation* Falls(float Near,float Far,FName Cue=NAME_None);
    UPROPERTY() TMap<FString,TObjectPtr<USoundBase>> Kept;
    UPROPERTY() TMap<FString,TObjectPtr<UAudioComponent>> Loops;
    UPROPERTY() TMap<FName,TObjectPtr<USoundAttenuation>> Reaches;
    UPROPERTY() TObjectPtr<UAudioComponent> Tune;
    UPROPERTY() TObjectPtr<class UReverbEffect> RoomReverb;
    TMap<FString,float> Is,LastCut;
    TMap<FString,int32> Many;
    TSet<FString> Lacking;
    FVector Shore=FVector::ZeroVector,Fire=FVector::ZeroVector,Brook=FVector::ZeroVector,Last=FVector::ZeroVector;
    float Look=0,Trod=0,Roof=1,Next=70,Fights=0,Sneaks=0,Bar=0,Gauge=0,Clue=0,Busy=0,Rolls=9,Crows=6;
    int32 Folk=0,Options=0,Level=2;
    bool bNight=false,bTown=false,bSet=false,bOverWater=false,bIndoors=false,bReverbOn=false;
    float WaterCover=1.f,WaterCoverGoal=1.f;
    FString Coin;
    /** -LakeTape=file records what is heard, for the tests. */
    FString Tape;float Taped=0;
};
