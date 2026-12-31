#pragma once
#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "LakeFolds.generated.h"
class UInstancedStaticMeshComponent;struct FLakeLife;

/** The sheep, goats and donkeys in the pens of all the towns and the flocks on the hills, the birds, the smoke of the ovens, and the time of year. They are only to be seen: nothing runs into them. */
UCLASS()
class ULakeFolds : public UTickableWorldSubsystem
{
    GENERATED_BODY()
public:
    virtual void Tick(float Dt) override;
    virtual TStatId GetStatId() const override;
    virtual bool DoesSupportWorldType(const EWorldType::Type Type) const override {return Type==EWorldType::Game;}
private:
    struct FOne{FTransform At;int32 Kind=0,Id=0;float Rhythm=0,Down=0;};
    void Fill(UStaticMesh* Pen);
    /** For each kind its body, neck, tail, arm, shin, thigh and hock. */
    UPROPERTY() TArray<TObjectPtr<UInstancedStaticMeshComponent>> Parts;
    TArray<FOne> Herd;
    TSharedPtr<FLakeLife> Life;
    float Clock=0,Wait=2;
    int32 Tries=20;
};
